/**********************************************************************************
 * - TITLE: 5CH ÖNTÖZÉSVEZÉRLŐ V3 (Tömbösített, optimalizált verzió) + WEATHER AUTO-SCALE
 * - BOARD: ESP32 Dev Module (v3.3.7 !!!)
 * - FW_VERSION = "meteorain5irrigation_v337_260614_DS"
 * - PARTITION SCHEME: RainMaker 4MB NO OTA
 * - FUNKCIÓK:
 * - Force Sync: Induláskor jelenti az Appnak, hogy minden KI van kapcsolva
 * - Safe Boot: Néma indítás (fizikailag is kikapcsolva tartja a reléket)
 * - Auto-Save: Időzítések megőrzése áramszünet esetén
 * - Program logika: Biztonsági késleltetés + Szekvencia
 * - WiFi Jelerősség + Státusz kijelzés
 * - Force Sync & Safe Boot & Auto-Save
 * - NTP time server + RTC
 * - EN = reboot, BOOT = 3-4s Wifi Reset, more than 10s Factory Reset
 * - EXTRA: Open-Meteo alapú automatikus időtartam módosítás (Időjárás API)
 * - OPTIMALIZÁLÁS: MQTT burst limit elkerülése, trickle sync 10s, callbackban nincs felesleges updateAndReport
 **********************************************************************************/

#include "RMaker.h"
#include "WiFi.h"
#include "WiFiProv.h"
#include "RMakerQR.h"
#include <Preferences.h>
#include <Wire.h>
#include "RTClib.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"

#define NUM_ZONES 5
#define OVERLAP_TIME 3000
#define WEATHER_UPDATE_INTERVAL 7200000 // 120 perc

RTC_DS3231 rtc;
bool rtcElerheto = false;

// RTC idejének betöltése az ESP belső órájába. Csak akkor fogadjuk el, ha hihető évszám van benne
void syncTimeFromRTC() {
    if (!rtcElerheto) return;
    DateTime now = rtc.now();
    
    if (now.year() > 2023) {
        struct timeval tv;
        tv.tv_sec = now.unixtime();
        tv.tv_usec = 0;
        settimeofday(&tv, NULL);
        Serial.println("Rendszeridő beállítva RTC-ből!");
    }
}

const char *service_name = "MeteoRain5";
const char *pop = METEORAIN_POP;

// --- HARDVER ÉS ZÓNA BEÁLLÍTÁSOK ---
static uint8_t gpio_reset = 0;
static uint8_t wifiLed = 2;

uint8_t relayPin[NUM_ZONES + 1] = {0, 32, 33, 25, 26, 16};
const char* zoneName[NUM_ZONES + 1] = {"", "Zóna 1", "Zóna 2", "Zóna 3", "Zóna 4", "Zóna 5"};

// Időszinkronizáció beállításai
const char* ntpServer1 = "pool.ntp.org";
const char* ntpServer2 = "time.kfki.hu";
const char* time_zone = "CET-1CEST,M3.5.0,M10.5.0/3";  // téli/nyári időzóna

// --- RAINMAKER ESZKÖZÖK ---
Switch *sys_switch = NULL;
Switch *zones[NUM_ZONES + 1] = {NULL, NULL, NULL, NULL, NULL, NULL};
Switch *weather_switch = NULL;

// Paraméterek
Param *rssiParam = NULL;
Param *statusParam = NULL;
Param *lastRunParam = NULL;
Param *currentTimeParam = NULL;
Param *bootTimeParam = NULL;
Param *volt5VParam = NULL;
Param *seasonParam = NULL;
Param *lastRunZ[NUM_ZONES + 1] = {NULL, NULL, NULL, NULL, NULL, NULL};

// Időjárás paraméterek
Param *weatherInfoParam = NULL;
Device *sys_info = NULL;

// Főprogram paraméterek
Param *mainEnParam = NULL;
Param *mainHourParam = NULL;
Param *mainMinParam = NULL;
Param *mainFreqParam = NULL;

Preferences prefs;

// --- ZÓNA ÉS RENDSZER VÁLTOZÓK ---
int zoneDuration[NUM_ZONES + 1] = {0, 20, 15, 15, 20, 20};
bool zoneEnabled[NUM_ZONES + 1] = {false, true, true, true, true, true};
bool zoneIsOn[NUM_ZONES + 1] = {false, false, false, false, false, false};

unsigned long manualStartTime[NUM_ZONES + 1] = {0};
bool manualTimerActive[NUM_ZONES + 1] = {false};

// Rendszerindítási idő fixálása
bool bootTimeReported = false;
String finalBootTime = "";

// Rendszer állapotok
int timeShiftPct = 100;
bool autoSequenceRunning = false;
bool waitingForStart = false;
unsigned long startDelayTimestamp = 0;
int currentZone = 0;
unsigned long zoneStartTime = 0;
unsigned long calculatedRuntime = 0;
int pendingOffZone = 0;
unsigned long pendingOffStart = 0;
unsigned long lastSliderChangeTime = 0;
bool needToSavePrefs = false;
unsigned long lastWifiConnectTime = 0;

// Időjárás változók
bool weatherAutoEnabled = false;
unsigned long lastWeatherFetch = 0;
unsigned long lastSuccessfulWeatherFetch = 0;
float baseET0 = 5.0;

// Főprogram
bool mainProgramEnabled = false;
int mainProgramHour = 3;
int mainProgramMin = 0;
int mainProgramFreq = 2;       // Alapértelmezett gyakoriság (1 = minden nap)
long lastMainProgramRunDay = 0; // Utolsó futás napja

// Debounce MQTT frissítéshez
bool pendingMQTTUpdate = false;
unsigned long lastMQTTUpdateTime = 0;

// --- SEGÉDFÜGGVÉNYEK ---
unsigned long getActualRuntimeMs(int baseMins) {
    if (baseMins <= 0) return 0;
    float multiplier = timeShiftPct / 100.0;
    return (unsigned long)(baseMins * 60UL * 1000UL * multiplier);
}

void relayOff(int z) {
    if (z >= 1 && z <= NUM_ZONES) {
        if (zoneIsOn[z]) {
            zoneIsOn[z] = false;
            manualTimerActive[z] = false;
            digitalWrite(relayPin[z], LOW);
            updateZonePowerReport(z, false);   // <<< AZONNALI FRISSÍTÉS
        }
    }
}

void relayOn(int z) {
    if (z >= 1 && z <= NUM_ZONES) {
        if (!zoneIsOn[z]) { 
            zoneIsOn[z] = true;
            updateZoneLastRun(z);
            digitalWrite(relayPin[z], HIGH);
            updateZonePowerReport(z, true);    // <<< AZONNALI FRISSÍTÉS
        }
    }
}

void updateZonePowerReport(int z, bool state) {
    if (z >= 1 && z <= NUM_ZONES && zones[z] && WiFi.status() == WL_CONNECTED) {
        zones[z]->updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, state);
    }
}

// forceAllOff: csak a reléket kapcsolja, MQTT-t nem küld azonnal
void forceAllOff() {
    for (int i = 1; i <= NUM_ZONES; i++) {
        if (zoneIsOn[i]) {
            relayOff(i);
        }
    }
}

void saveLastRunTime() {
    struct tm timeinfo;
    if(getLocalTime(&timeinfo)){
        char timeStr[32];
        sprintf(timeStr, "%04d.%02d.%02d %02d:%02d", 
                timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
                timeinfo.tm_hour, timeinfo.tm_min);
        // Csak online küldjük el (de csak változás esetén)
        static String lastSent = "";
        if (lastRunParam != NULL && WiFi.status() == WL_CONNECTED && String(timeStr) != lastSent) {
            lastRunParam->updateAndReport(value(timeStr));
            lastSent = timeStr;
        }
        // A mentés viszont mindig lefut
        prefs.begin("irri_data", false);
        prefs.putString("lastrun", timeStr);
        prefs.end();
    }
}

void updateZoneLastRun(int z) {
    if (z < 1 || z > NUM_ZONES) return;
    struct tm timeinfo;
    if(getLocalTime(&timeinfo)){
        char timeStr[32];
        sprintf(timeStr, "%04d.%02d.%02d %02d:%02d", 
                timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
                timeinfo.tm_hour, timeinfo.tm_min);
        char key[4];
        sprintf(key, "lr%d", z); 

        prefs.begin("irri_data", false);
        if (lastRunZ[z]) {
            // Csak akkor küldjük, ha változott
            static String lastSentZ[NUM_ZONES + 1];
            if (WiFi.status() == WL_CONNECTED && String(timeStr) != lastSentZ[z]) {
                lastRunZ[z]->updateAndReport(value(timeStr));
                lastSentZ[z] = timeStr;
            }
            prefs.putString(key, timeStr);
        }
        prefs.end();
    }
}

void updateStatus() {
    if (statusParam != NULL) {
        char statusBuffer[64];
        if (waitingForStart) {
            sprintf(statusBuffer, "Indítás...");
        }
        else if (autoSequenceRunning && currentZone != 0) {
            unsigned long elapsed = millis() - zoneStartTime;
            unsigned long remainingMs = (elapsed < calculatedRuntime) ? (calculatedRuntime - elapsed) : 0;
            int remainingMins = (remainingMs / 1000) / 60;

            if (remainingMins == 0 && remainingMs > 0)
                sprintf(statusBuffer, "%s, <1 perc", zoneName[currentZone]);
            else
                sprintf(statusBuffer, "%s, %dp maradt", zoneName[currentZone], remainingMins);
        }
        else {
            sprintf(statusBuffer, "Program");
        }
        // Csak akkor küldjük, ha változott
        static String lastStatus = "";
        if (WiFi.status() == WL_CONNECTED && String(statusBuffer) != lastStatus) {
            statusParam->updateAndReport(value(statusBuffer));
            lastStatus = statusBuffer;
        }
    }
}

// --- IDŐJÁRÁS FELDOLGOZÓ LOGIKA (ET0 ALAPÚ) ---
void fetchAndApplyWeather() {
    if (WiFi.status() != WL_CONNECTED) return;
    Serial.println("Időjárás adatok lekérése (Open-Meteo Napi ET0)...");
    
    HTTPClient http;
    http.begin("http://api.open-meteo.com/v1/forecast?latitude=" METEORAIN_LATITUDE "&longitude=" METEORAIN_LONGITUDE "&daily=temperature_2m_max,precipitation_sum,et0_fao_evapotranspiration&timezone=Europe/Budapest&forecast_days=1");
    http.setTimeout(5000);
    
    int httpCode = http.GET();
    if (httpCode == HTTP_CODE_OK) {
        String payload = http.getString();
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, payload);
        
        if (error) {
            Serial.println("JSON parse hiba!");
            http.end();
            return;
        }

        float maxTemp = doc["daily"]["temperature_2m_max"][0];
        float precip = doc["daily"]["precipitation_sum"][0];
        float et0 = doc["daily"]["et0_fao_evapotranspiration"][0];

        if (doc["daily"]["temperature_2m_max"][0].isNull() || doc["daily"]["et0_fao_evapotranspiration"][0].isNull()) {
            Serial.println("Hiba: Hiányos időjárás adat! Régi értékek megtartása.");
            http.end();
            return;
        }

        float final_multiplier = (et0 / baseET0) * 100.0;

        if (precip > 8.0) {
            final_multiplier = 20.0; 
        }

        if (final_multiplier < 20.0) final_multiplier = 20.0;
        if (final_multiplier > 150.0) final_multiplier = 150.0;

        int ujErtek = round(final_multiplier / 5.0) * 5;

        if (timeShiftPct != ujErtek) {
            timeShiftPct = ujErtek;
            Serial.printf("Időjárás Auto-Scale: Új ET0 alapú időeltolás: %d%%\n", timeShiftPct);
            if (seasonParam != NULL) seasonParam->updateAndReport(value(timeShiftPct));
            
            needToSavePrefs = true;
            lastSliderChangeTime = millis();
        }

        lastSuccessfulWeatherFetch = millis();

        static float lastMaxTemp = -999;
        static float lastPrecip = -999;
        static float lastET0 = -999;

        if (maxTemp != lastMaxTemp || precip != lastPrecip || et0 != lastET0) {
            char infoBuf[80];
            sprintf(infoBuf, "%.1f°C Max | %.1fmm Eső | ET0: %.1fmm", maxTemp, precip, et0);
            
            if (weatherInfoParam) weatherInfoParam->updateAndReport(value(infoBuf));

            lastMaxTemp = maxTemp;
            lastPrecip = precip;
            lastET0 = et0;
            Serial.println("Időjárás változott (Napi ET0), App frissítve!");
        } else {
            Serial.println("Időjárás előrejelzés változatlan.");
        }

    } else {
        Serial.printf("HTTP lekérési hiba: %d\n", httpCode);
    }
    http.end();
}

// --- SZEKVENCIÁLIS LOGIKA ---
void stopSequence() {
    Serial.println("Program leállítása.");
    autoSequenceRunning = false;
    waitingForStart = false;
    currentZone = 0;
    forceAllOff();
    if (sys_switch != NULL) sys_switch->updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, false);
    updateStatus();
}

int findNextZone(int startZ) {
    for (int z = startZ; z <= NUM_ZONES; z++) {
        if (zoneDuration[z] > 0 && zoneEnabled[z]) return z;
    }
    return -1;
}

void startNextInSequence() {
    int nextIndex = (currentZone == 0) ? findNextZone(1) : findNextZone(currentZone + 1);
    
    if (nextIndex != -1) {
        calculatedRuntime = getActualRuntimeMs(zoneDuration[nextIndex]);
        Serial.printf("Indítás: %s | Idő (ms): %lu\n", zoneName[nextIndex], calculatedRuntime);
        relayOn(nextIndex);
        if (currentZone != 0 && zoneIsOn[currentZone]) {
            pendingOffZone = currentZone;
            pendingOffStart = millis();
        }
        zoneStartTime = millis();
        currentZone = nextIndex;
        updateStatus();
    } else {
        Serial.println("Program vége.");
        if (currentZone != 0) {
            relayOff(currentZone);
        }
        stopSequence();
    }
}

// --- RAINMAKER CALLBACK (optimalizált: nincs felesleges updateAndReport)---
void write_callback(Device *device, Param *param, const param_val_t val, void *priv_data, write_ctx_t *ctx) {
    const char *devName = device->getDeviceName();
    const char *parName = param->getParamName();

    // --- 1. PROGRAM ESZKÖZ ---
    if (strcmp(devName, "Program") == 0) {
        if (strcmp(parName, "Power") == 0) {
            bool state = val.val.b;
            static bool startupProtection = true;
            if (startupProtection && millis() > 60000) startupProtection = false;
            
            if (state && !autoSequenceRunning) {
                if (startupProtection || millis() - lastWifiConnectTime < 60000) {
                    Serial.println("VÉDELEM: Hálózat/indulás utáni időzítés blokkolva!");
                    // Vissza kell állítanunk a kapcsoló állapotát false-ra a felhőben
                    param->updateAndReport(value(false));
                    return;
                }            
                Serial.println("Program indítása...");
                saveLastRunTime();
                forceAllOff();
                autoSequenceRunning = true;
                waitingForStart = true;
                startDelayTimestamp = millis();
                currentZone = 0;
                updateStatus();
                if (sys_switch != NULL) 
                    sys_switch->updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, true);
                return;  // <<< AZONNALI FRISSÍTÉS
            } 
            else if (!state && autoSequenceRunning) {
                stopSequence();   // ez már frissíti a kapcsolót false-ra
                return;            
            }
            return;
        }
        else if (strcmp(parName, "Időeltolás") == 0) {
            int nyersErtek = val.val.i;
            int ujErtek = ((nyersErtek + 2) / 5) * 5;
            if (timeShiftPct != ujErtek) {
                timeShiftPct = ujErtek;
                Serial.printf("Időeltolás: %d%%\n", timeShiftPct);
                lastSliderChangeTime = millis();
                needToSavePrefs = true;
                // Debounce MQTT frissítés
                pendingMQTTUpdate = true;
                lastMQTTUpdateTime = millis();
                if (weatherAutoEnabled) {
                    weatherAutoEnabled = false;
                    prefs.begin("irri_data", false); 
                    prefs.putBool("w_auto", false); 
                    prefs.end();
                    if (weather_switch) weather_switch->updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, false);
                    Serial.println("Manuális beavatkozás miatt az Időjárás Auto-Scale kikapcsolt.");
                }
            }
            // Elfogadjuk a változást, automatikus jelentés
            return;
        }
        else if (strcmp(parName, "Főprogram KI/BE") == 0) {
            mainProgramEnabled = val.val.b;
            lastSliderChangeTime = millis(); needToSavePrefs = true;
            pendingMQTTUpdate = true;
            lastMQTTUpdateTime = millis();
            return;
        }
        else if (strcmp(parName, "Főprogram Óra") == 0) {
            mainProgramHour = val.val.i;
            lastSliderChangeTime = millis(); needToSavePrefs = true;
            pendingMQTTUpdate = true;
            lastMQTTUpdateTime = millis();            
            return;
        }
        else if (strcmp(parName, "Főprogram Perc") == 0) {
            mainProgramMin = val.val.i;
            lastSliderChangeTime = millis(); needToSavePrefs = true;
            pendingMQTTUpdate = true;
            lastMQTTUpdateTime = millis();            
            return;
        }
        else if (strcmp(parName, "Főprogram Gyakoriság (nap)") == 0) {
            mainProgramFreq = val.val.i;
            lastSliderChangeTime = millis(); needToSavePrefs = true;
            pendingMQTTUpdate = true;
            lastMQTTUpdateTime = millis();            
            return;
        }
    } 

    // --- 2. RENDSZER ESZKÖZ ---
    else if (strcmp(devName, "Rendszer") == 0) {
        if (strcmp(parName, "Alap ET0") == 0) {
            float ujEt0 = val.val.f;
            if (ujEt0 < 4.0) ujEt0 = 4.0;
            if (ujEt0 > 6.0) ujEt0 = 6.0;
            
            if (baseET0 != ujEt0) {
                baseET0 = ujEt0;
                prefs.begin("irri_data", false);
                prefs.putFloat("base_et0", baseET0);
                prefs.end();
                Serial.printf("Új alap ET0 mentve: %.1f\n", baseET0);
            }
            return;
        }
    }

    // --- 3. IDŐJÁRÁS AUTO-SCALE ---
    else if (strcmp(devName, "Időjárás Auto-Scale") == 0) {
        if (strcmp(parName, "Power") == 0) {
            weatherAutoEnabled = val.val.b;
            prefs.begin("irri_data", false);
            prefs.putBool("w_auto", weatherAutoEnabled);
            prefs.end();
            Serial.printf("Időjárás Auto-Scale: %s\n", weatherAutoEnabled ? "BE" : "KI");
            if (weatherAutoEnabled) lastWeatherFetch = 0;
             // AZONNALI MQTT FRISSÍTÉS
            if (weather_switch != NULL) {
                weather_switch->updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, weatherAutoEnabled);
            }
            return;
        }
    }

    // --- 4. ZÓNÁK KEZELÉSE ---
    else {
        for (int i = 1; i <= NUM_ZONES; i++) {
            if (strcmp(devName, zoneName[i]) == 0) {
                if (strcmp(parName, "Időtartam") == 0) {
                    if (zoneDuration[i] != val.val.i) { 
                        zoneDuration[i] = val.val.i;
                        Serial.printf("%s új ideje: %d perc\n", zoneName[i], zoneDuration[i]);
                        lastSliderChangeTime = millis();
                        needToSavePrefs = true;
                        // Debounce MQTT frissítés
                        pendingMQTTUpdate = true;
                        lastMQTTUpdateTime = millis();
                    }
                    return;
                } 
                else if (strcmp(parName, "Power") == 0) {
                    bool state = val.val.b;
                    if (autoSequenceRunning) stopSequence();
                    if (state && !zoneIsOn[i]) { 
                        relayOn(i);
                        manualStartTime[i] = millis();
                        manualTimerActive[i] = true;
                    } else if (!state && zoneIsOn[i]) { 
                        relayOff(i); 
                    }
                    return;
                } 
                else if (strcmp(parName, "Auto Program") == 0) {
                    if (zoneEnabled[i] != val.val.b) {
                        zoneEnabled[i] = val.val.b;
                        char key[4]; sprintf(key, "e%d", i);
                        prefs.begin("irri_data", false); 
                        prefs.putBool(key, zoneEnabled[i]); 
                        prefs.end();
                        // AZONNALI MQTT FRISSÍTÉS
                        if (zones[i] != NULL) {
                            zones[i]->updateAndReportParam("Auto Program", zoneEnabled[i]);
                        }
                    }
                    return;
                }
                return;
            }
        }
    }
}

// WiFi provisioning events
void sysProvEvent(arduino_event_t *sys_event) {
    switch (sys_event->event_id) {
        case ARDUINO_EVENT_PROV_START:
            Serial.printf("Provisioning: %s\n", service_name);
            printQR(service_name, pop, "ble");
            break;
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            Serial.printf("Wifi Connected!\n");
            digitalWrite(wifiLed, HIGH);
            lastWifiConnectTime = millis();
            break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            digitalWrite(wifiLed, LOW);
            break;
        default:
            break;
    }
}

void setup() {
    Serial.begin(115200);
    Wire.begin();
    Wire.setTimeOut(100);

    if (!rtc.begin()) {
        Serial.println("FIGYELEM: DS3231 RTC nem található, offline időzítés nem fog működni!");
        rtcElerheto = false;
    } else {
        rtcElerheto = true;
        if (rtc.lostPower()) {
            Serial.println("RTC áramszünetet észlelt, elem lemerült? (Idő visszaállt)");
        }
        syncTimeFromRTC();
    }

    configTzTime(time_zone, ntpServer1, ntpServer2);

    pinMode(gpio_reset, INPUT_PULLUP);
    pinMode(wifiLed, OUTPUT);
    digitalWrite(wifiLed, LOW);

    prefs.begin("irri_data", true);
    timeShiftPct = prefs.getInt("shift", 100);
    weatherAutoEnabled = prefs.getBool("w_auto", false);
    baseET0 = prefs.getFloat("base_et0", baseET0);
    
    mainProgramEnabled = prefs.getBool("main_en", false);
    mainProgramHour = prefs.getInt("main_h", 3);
    mainProgramMin = prefs.getInt("main_m", 0);
    mainProgramFreq = prefs.getInt("main_f", 2);
    lastMainProgramRunDay = prefs.getLong("main_last", 0);
    
    for (int i = 1; i <= NUM_ZONES; i++) {
        digitalWrite(relayPin[i], LOW);
        pinMode(relayPin[i], OUTPUT);
        
        char keyDur[4], keyEn[4];
        sprintf(keyDur, "z%d", i); 
        sprintf(keyEn, "e%d", i);
        
        zoneDuration[i] = prefs.getInt(keyDur, zoneDuration[i]);
        zoneEnabled[i] = prefs.getBool(keyEn, true);
    }
    prefs.end();

    Node my_node = RMaker.initNode("5CH ÖNTÖZÉSVEZÉRLŐ V4DS");

    // --- PROGRAM ESZKÖZ ---
    sys_switch = new Switch("Program", NULL);
    seasonParam = new Param("Időeltolás", "esp.param.range", value(timeShiftPct), PROP_FLAG_READ | PROP_FLAG_WRITE);
    seasonParam->addBounds(value(10), value(180), value(5));
    seasonParam->addUIType("esp.ui.slider");
    sys_switch->addParam(*seasonParam);
    
    statusParam = new Param("Állapot", "esp.param.name", value("Program"), PROP_FLAG_READ);
    sys_switch->addParam(*statusParam);

    lastRunParam = new Param("Utolsó futás", "custom.param.text", value("-"), PROP_FLAG_READ);
    sys_switch->addParam(*lastRunParam);
    
    prefs.begin("irri_data", true);
    String savedTime = prefs.getString("lastrun", "Még nem futott");
    prefs.end();
    lastRunParam->updateAndReport(value(savedTime.c_str()));

    Param *statikusSzoveg = new Param(" ", "custom.param.text", value("A FŐPROGRAM BEÁLLÍTÁSAI:"), PROP_FLAG_READ);
    sys_switch->addParam(*statikusSzoveg);

    mainEnParam = new Param("Főprogram KI/BE", "esp.param.toggle", value(mainProgramEnabled), PROP_FLAG_READ | PROP_FLAG_WRITE);
    mainEnParam->addUIType("esp.ui.toggle");
    sys_switch->addParam(*mainEnParam);

    mainHourParam = new Param("Főprogram Óra", "esp.param.range", value(mainProgramHour), PROP_FLAG_READ | PROP_FLAG_WRITE);
    mainHourParam->addBounds(value(0), value(23), value(1));
    mainHourParam->addUIType("esp.ui.slider");
    sys_switch->addParam(*mainHourParam);

    mainMinParam = new Param("Főprogram Perc", "esp.param.range", value(mainProgramMin), PROP_FLAG_READ | PROP_FLAG_WRITE);
    mainMinParam->addBounds(value(0), value(59), value(1));
    mainMinParam->addUIType("esp.ui.slider");
    sys_switch->addParam(*mainMinParam);

    mainFreqParam = new Param("Főprogram Gyakoriság (nap)", "esp.param.range", value(mainProgramFreq), PROP_FLAG_READ | PROP_FLAG_WRITE);
    mainFreqParam->addBounds(value(1), value(14), value(1));
    mainFreqParam->addUIType("esp.ui.slider");
    sys_switch->addParam(*mainFreqParam);

    sys_switch->addCb(write_callback);
    my_node.addDevice(*sys_switch);
    sys_switch->updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, false);

    // --- ZÓNÁK INICIALIZÁLÁSA ---
    for (int i = 1; i <= NUM_ZONES; i++) {
        zones[i] = new Switch(zoneName[i], &relayPin[i]);
        Param *p = new Param("Időtartam", "esp.param.range", value(zoneDuration[i]), PROP_FLAG_READ | PROP_FLAG_WRITE);
        p->addBounds(value(1), value(60), value(1));
        p->addUIType("esp.ui.slider");
        zones[i]->addParam(*p);
        
        Param *en = new Param("Auto Program", "esp.param.toggle", value(zoneEnabled[i]), PROP_FLAG_READ | PROP_FLAG_WRITE);
        en->addUIType("esp.ui.toggle"); 
        zones[i]->addParam(*en);
        
        char keyLr[4];
        sprintf(keyLr, "lr%d", i);
        prefs.begin("irri_data", true);
        String savedRun = prefs.getString(keyLr, "-");
        prefs.end();
        
        lastRunZ[i] = new Param("Utolsó futás", "custom.param.text", value(savedRun.c_str()), PROP_FLAG_READ);
        zones[i]->addParam(*lastRunZ[i]);      
        
        zones[i]->addCb(write_callback);
        my_node.addDevice(*zones[i]);
        
        zones[i]->updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, false);
        zones[i]->updateAndReportParam("Auto Program", zoneEnabled[i]);
        zones[i]->assignPrimaryParam(zones[i]->getParamByName(ESP_RMAKER_DEF_POWER_NAME));
    }

    // --- IDŐJÁRÁS AUTO-SCALE ---
    weather_switch = new Switch("Időjárás Auto-Scale", NULL);
    weatherInfoParam = new Param("Aktuális Időjárás", "custom.param.text", value("-"), PROP_FLAG_READ);
    weather_switch->addParam(*weatherInfoParam);
    weather_switch->addCb(write_callback);
    my_node.addDevice(*weather_switch);
    weather_switch->updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, weatherAutoEnabled);

    // --- RENDSZER ESZKÖZ ---
    sys_info = new Device("Rendszer");
    
    currentTimeParam = new Param("ESP Pontos idő", "custom.param.text", value("-"), PROP_FLAG_READ);
    sys_info->addParam(*currentTimeParam);
    bootTimeParam = new Param("Utolsó rendszer indítás", "custom.param.text", value("Szinkronizálás..."), PROP_FLAG_READ);
    sys_info->addParam(*bootTimeParam);
    rssiParam = new Param("WiFi Jel dB", "esp.param.range", value(0), PROP_FLAG_READ);
    sys_info->addParam(*rssiParam);
    volt5VParam = new Param("Rendszertáp V", "esp.param.number", value(0.0f), PROP_FLAG_READ);
    sys_info->addParam(*volt5VParam);

    Param *baseET0Param = new Param("Alap ET0", "esp.param.number", value(baseET0), PROP_FLAG_READ | PROP_FLAG_WRITE);
    baseET0Param->addBounds(value(4.0f), value(6.0f), value(0.1f));
    baseET0Param->addUIType("esp.ui.hidden");
    sys_info->addParam(*baseET0Param);

    sys_info->addCb(write_callback);
    my_node.addDevice(*sys_info);

    RMaker.enableSchedule();
    RMaker.start();

    WiFi.onEvent(sysProvEvent);
    WiFiProv.beginProvision(NETWORK_PROV_SCHEME_BLE, NETWORK_PROV_SCHEME_HANDLER_FREE_BTDM, NETWORK_PROV_SECURITY_1, pop, service_name);
}

void loop() {

    // WIFI WATCHDOG
    static unsigned long wifiDisconnectStart = 0;
    if (WiFi.status() != WL_CONNECTED) {
        if (wifiDisconnectStart == 0) wifiDisconnectStart = millis();
        if (millis() - wifiDisconnectStart > 21600000) {
            bool isWatering = false;
            for (int i = 1; i <= NUM_ZONES; i++) {
                if (zoneIsOn[i]) isWatering = true;
            }
            if (!isWatering) {
                Serial.println("Kritikus hiba: 6 órája nincs WiFi. Automatikus hardveres újraindítás!");
                ESP.restart();
            }
        }
    } else {
        wifiDisconnectStart = 0;
    }

    // Reset gomb
    if (digitalRead(gpio_reset) == LOW) {
        Serial.println("Gomb nyomva...");
        delay(100);
        unsigned long st = millis();
        while (digitalRead(gpio_reset) == LOW) {
            delay(50);
        }
        if (millis() - st > 10000) { Serial.println("Factory Reset"); RMakerFactoryReset(2); }
        else if (millis() - st > 3000) { Serial.println("Wifi Reset"); RMakerWiFiReset(2); }
    }

    // --- FŐPROGRAM IDŐZÍTETT INDÍTÁSA ---
    if (mainProgramEnabled && !autoSequenceRunning && !waitingForStart) {
        struct tm timeinfo;
        if (getLocalTime(&timeinfo)) {
            if (timeinfo.tm_year > 123) {
                if (timeinfo.tm_hour == mainProgramHour && timeinfo.tm_min == mainProgramMin && timeinfo.tm_sec == 0) {
                    time_t nowUnix; time(&nowUnix);
                    long currentUnixDay = nowUnix / 86400;
                    
                    if ((currentUnixDay - lastMainProgramRunDay) >= mainProgramFreq) {
                        Serial.println(">>> FŐPROGRAM IDŐZÍTETT INDÍTÁSA!");
                        lastMainProgramRunDay = currentUnixDay;
                        
                        prefs.begin("irri_data", false);
                        prefs.putLong("main_last", lastMainProgramRunDay);
                        prefs.end();
                        
                        saveLastRunTime();
                        forceAllOff();
                        autoSequenceRunning = true;
                        waitingForStart = true;
                        startDelayTimestamp = millis();
                        currentZone = 0;
                        updateStatus();
                        if (sys_switch != NULL) 
                            sys_switch->updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, true);   // <<< AZONNALI FRISSÍTÉS
                    }
                }
            }
        }
    }

    // Biztonsági indítás
    if (waitingForStart) {
        if (millis() - startDelayTimestamp > 3000) {
            waitingForStart = false;
            startNextInSequence();
        }
    }

    // Automata logika
    if (autoSequenceRunning && !waitingForStart && currentZone != 0) {
        if (millis() - zoneStartTime > calculatedRuntime) {
            startNextInSequence();
        }
    }

    // Kösütés védelem
    if (pendingOffZone != 0) {
        if (millis() - pendingOffStart > OVERLAP_TIME) {
            if (zoneIsOn[pendingOffZone]) {
                relayOff(pendingOffZone);
                // MQTT frissítést a trickle végzi
            }
            pendingOffZone = 0;
        }
    }

    // --- IDŐJÁRÁS LEKÉRDEZÉS LOGIKA ---
    if (weatherAutoEnabled) {
        static unsigned long weatherNetStableTime = 0;
        static bool fallbackTriggered = false;
        // 1. Rendes lekérdezés, ha van net
        if (WiFi.status() == WL_CONNECTED) {
            // Ha most csatlakoztunk fel (vagy bootoltunk), elindítjuk az időzítőt
            if (weatherNetStableTime == 0) weatherNetStableTime = millis();
            if (millis() - weatherNetStableTime > 50000) {
                // 50 másodperces stabilizációs késleltetés a WiFi helyreállása után
                if (millis() - lastWeatherFetch > WEATHER_UPDATE_INTERVAL || lastWeatherFetch == 0) {
                    fetchAndApplyWeather();
                    lastWeatherFetch = millis();
                }
            }
        } else {
            // Net szakadás esetén nullázzuk a stabilitási időzítőt
            weatherNetStableTime = 0;
        }

        if (millis() - lastSuccessfulWeatherFetch > 14400000) {
            if (!fallbackTriggered) {
                if (timeShiftPct != 100) {
                    Serial.println(">>> BIZTONSÁGI FALLBACK: 4 órája nincs időjárás adat! Visszaállás 100%-ra.");
                    timeShiftPct = 100;
                    if (seasonParam != NULL) seasonParam->updateAndReport(value(timeShiftPct));
                    if (weatherInfoParam != NULL) weatherInfoParam->updateAndReport(value("OFFLINE (100%)"));
                    needToSavePrefs = true;
                    lastSliderChangeTime = millis();
                }
                fallbackTriggered = true;
            }
        } else {
            fallbackTriggered = false;
        }
    }

    // --- PERCENKÉNTI FRISSÍTÉS (csak RSSI, idő, RTC) ---
    static unsigned long lastMinuteTimer = 0;
    static bool isFirstUpdate = false;

    if (WiFi.status() == WL_CONNECTED && (millis() - lastMinuteTimer > 60000 || isFirstUpdate)) { 
        isFirstUpdate = false;
        struct tm timeinfo;
        bool timeValid = getLocalTime(&timeinfo);

        if (rssiParam != NULL) {
            static int lastRssi = -999;
            int currentRssi = WiFi.RSSI();
            if (abs(currentRssi - lastRssi) >= 3 || lastRssi == -999) {
                rssiParam->updateAndReport(value(currentRssi));
                lastRssi = currentRssi;
            }
        }

        if (currentTimeParam != NULL && timeValid) {
            static int lastReportedMin = -1;
            if (timeinfo.tm_min != lastReportedMin) {
                char timeStr[16];
                sprintf(timeStr, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
                currentTimeParam->updateAndReport(value(timeStr));
                lastReportedMin = timeinfo.tm_min;
            }

            static bool bootTimeLogged = false;
            if (!bootTimeLogged && timeinfo.tm_year > 123) { 
                time_t nowSec = mktime(&timeinfo);
                time_t bootSec = nowSec - (millis() / 1000);
                struct tm bootTimeinfo;
                localtime_r(&bootSec, &bootTimeinfo);

                char bootStr[32];
                sprintf(bootStr, "%04d.%02d.%02d %02d:%02d", 
                        bootTimeinfo.tm_year + 1900, bootTimeinfo.tm_mon + 1, bootTimeinfo.tm_mday,
                        bootTimeinfo.tm_hour, bootTimeinfo.tm_min);
                        
                if (bootTimeParam != NULL) bootTimeParam->updateAndReport(value(bootStr));
                bootTimeLogged = true;
            }

            static int lastSyncDay = -1;
            if (rtcElerheto && timeinfo.tm_year > 123 && (lastSyncDay == -1 || timeinfo.tm_hour == 1) && timeinfo.tm_mday != lastSyncDay) { 
                time_t most;
                time(&most); 
                struct tm *utcIdo = gmtime(&most);
                rtc.adjust(DateTime(utcIdo->tm_year + 1900, utcIdo->tm_mon + 1, utcIdo->tm_mday, utcIdo->tm_hour, utcIdo->tm_min, utcIdo->tm_sec));
                lastSyncDay = timeinfo.tm_mday;
                Serial.println("RTC szinkronizálva az NTP-vel (Boot / Napi).");
            }
        }

        // Heti karbantartási újraindítás
        if (timeValid && timeinfo.tm_wday == 1 && timeinfo.tm_hour == 0 && timeinfo.tm_min == 30) {
            bool isIrrigationActive = autoSequenceRunning;
            for (int i = 1; i <= NUM_ZONES; i++) {
                if (zoneIsOn[i]) isIrrigationActive = true;
            }
            if (!isIrrigationActive) {
                Serial.println(">>> Heti karbantartási újraindítás...");
                prefs.begin("irri_data", false);
                prefs.putInt("shift", timeShiftPct);
                prefs.end();
                delay(1000); 
                ESP.restart();
            } else {
                Serial.println(">>> Heti újraindítás kihagyva: Öntözés folyamatban.");
            }
        }
        
        lastMinuteTimer = millis();
    }

    // --- TRICKLE UI SZINKRONIZÁCIÓ változásellenőrzéssel ---
    static unsigned long trickleTimer = 0;
    static int trickleStep = 0;
    static unsigned long wifiConnectTime = 0;
    static bool wasDisconnected = true;

    if (WiFi.status() == WL_CONNECTED) {
        if (wasDisconnected) {
            wifiConnectTime = millis();
            wasDisconnected = false;
            Serial.println(">>> WiFi felcsatlakozva. 40mp várakozás az MQTT kapcsolat stabilizálódására...");
        }

        if (millis() - wifiConnectTime > 40000) {
            if (millis() - trickleTimer > 13000) {  // 13 másodpercenként egy lépés
                
                switch (trickleStep) {
                    case 0: {
                        // Feszültség (delta ellenőrzéssel)
                        if (volt5VParam != NULL) {
                            static float lastV5 = -1.0;
                            int raw = analogRead(35);
                            float v5 = round(((raw / 4095.0f) * 3.3f * 2.0f * 1.097f) * 100.0f) / 100.0f;
                            if (abs(v5 - lastV5) >= 0.1 || lastV5 < 0) {
                                volt5VParam->updateAndReport(value(v5));
                                lastV5 = v5;
                            }
                        }
                        break;
                    }
                    case 1: {
                        // Rendszer főkapcsoló és Állapot szöveg
                        if (sys_switch != NULL) {
                            sys_switch->updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, autoSequenceRunning);
                        }
                        updateStatus();  // ez már csak változás esetén küld
                        break;
                    }
                    case 2: {
                        // Időjárás automatika állapota
                        if (weather_switch != NULL) {
                            weather_switch->updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, weatherAutoEnabled);
                        }
                        break;
                    }
                    case 3:
                    case 4:
                    case 5:
                    case 6:
                    case 7: {
                        // Zónák (1-től 5-ig)
                        int z = trickleStep - 2; 
                        if (z <= NUM_ZONES && zones[z] != NULL) {

                            // Power állapot frissítése (tartalék szinkron)
                            static bool lastPower[NUM_ZONES + 1] = {false};
                            if (zoneIsOn[z] != lastPower[z]) {
                                zones[z]->updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, zoneIsOn[z]);
                                lastPower[z] = zoneIsOn[z];
                            }

                            // Auto Program frissítése
                            static bool lastEnabled[NUM_ZONES + 1] = {false};
                            if (zoneEnabled[z] != lastEnabled[z]) {
                                zones[z]->updateAndReportParam("Auto Program", zoneEnabled[z]);
                                lastEnabled[z] = zoneEnabled[z];
                            }
                            // Last run csak változás esetén (a updateZoneLastRun már kezeli)
                            char keyLr[4];
                            sprintf(keyLr, "lr%d", z);
                            prefs.begin("irri_data", true); 
                            String savedRun = prefs.getString(keyLr, "-");
                            prefs.end();
                            static String lastSentRun[NUM_ZONES + 1];
                            if (savedRun != lastSentRun[z]) {
                                if (lastRunZ[z] != NULL) lastRunZ[z]->updateAndReport(value(savedRun.c_str()));
                                lastSentRun[z] = savedRun;
                            }
                        }
                        break;
                    }
                    case 8: {
                        // Rendszer utolsó futás
                        if (lastRunParam != NULL) {
                            prefs.begin("irri_data", true);
                            String savedRun = prefs.getString("lastrun", "-");
                            prefs.end();
                            static String lastSentRunSys = "";
                            if (savedRun != lastSentRunSys) {
                                lastRunParam->updateAndReport(value(savedRun.c_str()));
                                lastSentRunSys = savedRun;
                            }
                        }
                        break;
                    }
                    default: {
                        trickleStep = -1; 
                        break;
                    }
                }
                
                trickleStep++;
                trickleTimer = millis();
            }
        }
    } else {
        wasDisconnected = true;
        trickleStep = 0; 
    }

    // --- DEBOUNCE MQTT FRISSÍTÉS (1 másodperc) ---
    if (pendingMQTTUpdate && (millis() - lastMQTTUpdateTime > 1100)) {
    
        // Időeltolás
        if (seasonParam != NULL) {
            seasonParam->updateAndReport(value(timeShiftPct));
        }
    
        // Zóna időtartamok (Switch updateAndReportParam használata)
        for (int i = 1; i <= NUM_ZONES; i++) {
            if (zones[i] != NULL) {
                zones[i]->updateAndReportParam("Időtartam", zoneDuration[i]);
            }
        }
    
        // Főprogram paraméterek
        if (mainEnParam != NULL) mainEnParam->updateAndReport(value(mainProgramEnabled));
        if (mainHourParam != NULL) mainHourParam->updateAndReport(value(mainProgramHour));
        if (mainMinParam != NULL) mainMinParam->updateAndReport(value(mainProgramMin));
        if (mainFreqParam != NULL) mainFreqParam->updateAndReport(value(mainProgramFreq));
    
        pendingMQTTUpdate = false;
        Serial.println("Debounce MQTT frissítések elküldve.");
    }

    // --- KÉSLELTETETT FLASH MENTÉS ---
    if (needToSavePrefs && (millis() - lastSliderChangeTime > 5000)) {
        Serial.println("Késleltetett Flash mentés indítása...");
        prefs.begin("irri_data", false);
        prefs.putInt("shift", timeShiftPct);
        prefs.putBool("main_en", mainProgramEnabled);
        prefs.putInt("main_h", mainProgramHour);
        prefs.putInt("main_m", mainProgramMin);
        prefs.putInt("main_f", mainProgramFreq);
        
        for (int i = 1; i <= NUM_ZONES; i++) {
            char keyDur[4];
            sprintf(keyDur, "z%d", i);
            prefs.putInt(keyDur, zoneDuration[i]);
        }
        prefs.end();
        needToSavePrefs = false;
        Serial.println("Beállítások sikeresen mentve a Flash-be!");
    }

    // --- MANUÁLIS IDŐZÍTŐK ELLENŐRZÉSE ---
    if (!autoSequenceRunning) {
        for (int i = 1; i <= NUM_ZONES; i++) {
            if (manualTimerActive[i] && zoneIsOn[i]) {
                unsigned long durationMs = zoneDuration[i] * 60000UL; 
                if (millis() - manualStartTime[i] >= durationMs) {
                    relayOff(i);
                    Serial.printf("Manuális időzítés lejárt: %s kikapcsolva.\n", zoneName[i]);
                }
            }
        }
    }

    delay(50);
}