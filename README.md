# MeteoRain 5 – intelligens öntözésvezérlő

![Arduino ESP32 core](https://img.shields.io/badge/Arduino_ESP32_core-3.3.7-blue) ![Zónák](https://img.shields.io/badge/Zónák-5-168b74) ![Licenc](https://img.shields.io/badge/Licenc-MIT-green)

**Saját fejlesztésű, ESP32 alapú, ötcsatornás öntözésvezérlő, automatikus időjárásfüggő öntözési idővel, helyi ütemezéssel és ESP RainMaker mobilalkalmazással.**

A rendszer a napi meteorológiai előrejelzés alapján igazítja az öntözés időtartamát. A beépített DS3231 valós idejű óra és a helyi Főprogram internetkimaradáskor is lehetővé teszi az automatikus öntözést, amennyiben a készülék áram alatt van, az óra érvényes és a Főprogram engedélyezett.

A dokumentáció alapja az aktuálisan átadott Arduino-forrás: `meteorain5irrigation_v337_260614_DS`. Az alkalmazásban a kód szerint a készülék kezdeti neve **5CH ÖNTÖZÉSVEZÉRLŐ V4DS**.

## Tartalom

[Áttekintés](#főbb-funkciók) · [Hardver](#hardver) · [Telepítés](#firmware-telepítése) · [Párosítás](#üzembe-helyezés) · [Kezelés](#az-alkalmazás-használata) · [Főprogram](#főprogram) · [Időjárás](#időjárás-auto-scale) · [Ütemezés](#további-ütemezések) · [Megosztás](#megosztás-és-eltávolítás) · [Offline működés](#áramszünet-és-hálózatkimaradás) · [Hibakeresés](#hibakeresés)

## Főbb funkciók

| Funkció | Jellemző |
| --- | --- |
| Öntözési zónák | 5 relékimenet, egyenkénti kézi és automata vezérlés |
| Zónaidő | 1–60 perc |
| Kézi indítás | A zóna alapideje után automatikusan leáll |
| Automatikus ciklus | Az engedélyezett zónák egymás után futnak |
| Indítási késleltetés | 3 másodperc, kezdetben minden aktív zóna kikapcsol |
| Zónaváltás | 3 másodperces átfedés |
| Kézi időeltolás | 10–180%, 5 százalékpontos lépésekben |
| Időjárás Auto-Scale | Open-Meteo, ET₀ alapú, 20–150% |
| Főprogram | 00:00–23:59, 1–14 napos gyakoriság |
| További időzítések | ESP RainMaker Schedules |
| Óra | DS3231 RTC + NTP, téli/nyári időszámítás |
| Beállítások | Helyi Flash/NVS (Preferences) |
| Diagnosztika | Óra, utolsó indítás, RSSI, belső tápfeszültség |
| Kapcsolat | Wi-Fi, BLE párosítás, RainMaker felhő |

## Az ESP RainMaker rövid bemutatása

Az [ESP RainMaker](https://rainmaker.espressif.com/) az Espressif okosotthon-platformja. Az ESP32 firmware-ben definiált eszközök és paraméterek automatikusan megjelennek a mobilalkalmazásban. A távoli elérés a RainMaker felhőjén keresztül történik; nincs szükség saját alkalmazás vagy saját szerver fejlesztésére. A távoli vezérléshez működő internetkapcsolat kell, a helyi Főprogram ettől független.

![A rendszer működési blokkdiagramja](images/architecture.svg)

## Hardver

<!-- A fényképek és képernyőképek az images mappába kerülnek. -->
<p align="center"><img src="images/01-vezerlo.webp" width="650" alt="MeteoRain 5 saját tervezésű öntözésvezérlő NYÁK"></p>

A vezérlő saját NYÁK-ja ESP32 fejlesztőmodult, DS3231 RTC modult, öt relét, visszajelző LED-eket és tápellátást tartalmaz. A panelen 24 V bemenet jelölés látható; a belső táp névlegesen 5 V.

### GPIO-kiosztás

| Funkció | GPIO | Aktív állapot |
| --- | ---: | --- |
| Zóna 1 | 32 | HIGH |
| Zóna 2 | 33 | HIGH |
| Zóna 3 | 25 | HIGH |
| Zóna 4 | 26 | HIGH |
| Zóna 5 | 16 | HIGH |
| BOOT / Reset | 0 | LOW, belső felhúzás |
| Wi-Fi LED | 2 | HIGH |
| Tápfeszültség-mérés | 35 | ADC |
| DS3231 | I²C | Wire.begin(), a board alapértelmezett lábai |

**Fontos:** ez nem kapcsolási rajz. A 24 V bemenet AC/DC jellegét, a szelepek bekötését, a reléterhelhetőséget és a védelem kialakítását a saját hardver kapcsolási rajza alapján kell ellenőrizni. A szelepek csatlakoztatása előtt próbáld ki a reléket megfelelő tesztterheléssel. A három másodperces átfedés miatt a tápegységet és a hidraulikát két egyidejűleg aktív zónára is méretezni kell; kézi módban több zóna is bekapcsolható.

## Firmware telepítése

### Arduino IDE beállítások

| Beállítás | Érték |
| --- | --- |
| Board | ESP32 Dev Module |
| ESP32 board package | 3.3.7 (a forrás fejlécében megadott verzió) |
| Partition Scheme | RainMaker 4MB NO OTA |
| Soros monitor | 115200 baud |

Szükséges könyvtárak: az Espressif Arduino-ESP32 csomag RainMaker, WiFi, WiFiProv, RMakerQR, Preferences, Wire és HTTPClient komponensei; továbbá **RTClib** (Adafruit) és **ArduinoJson 7** (a kódban használt JsonDocument API alapján). A külső könyvtárak pontos, kipróbált verziószámai még nincsenek rögzítve.

1. Töltsd le a repót a GitHub **Code → Download ZIP** menüpontjával, vagy klónozd.
2. A [firmware mappában](firmware/meteorain5irrigation_v337_260614_DS/) másold a `config.example.h` fájlt `config.h` néven.
3. Add meg a saját egyedi PoP-kódodat és a kert szélességi/hosszúsági koordinátáját. A példában szereplő koordinátákat ne hagyd változatlanul, ha máshol használod.
4. Nyisd meg a mappával azonos nevű Arduino `.ino` fájlt.
5. Állítsd be a fenti board és partíciós opciókat, válaszd ki a megfelelő soros portot, fordítsd le és töltsd fel.
6. Nyisd meg a soros monitort. Párosításkor a firmware kiírja a BLE QR-kódot.

A helyi `config.h` nincs verziókövetésben. A nyilvános forrás az eredeti vezérlési logikát tartalmazza; kizárólag a telepítési hely és a PoP-kód került külön konfigurációba. A forráskód statikusan át lett nézve, de ebben a környezetben Arduino-fordítás és hardveres próba nem történt.

A megadott **NO OTA** partíciós séma miatt vezetékes feltöltéssel számolj; a mobilappban látható firmware-frissítési menüpont önmagában nem jelent OTA-támogatást.

## Üzembe helyezés

1. Telepítsd az ESP RainMaker alkalmazást, hozz létre fiókot vagy jelentkezz be.
2. Az első bekapcsoláskor vagy megfelelő reset után a vezérlő BLE párosítási üzemmódba lép.
3. Az appban nyomd meg az **Add Device** gombot, majd olvasd be a soros monitoron megjelenő QR-kódot.
4. Ha szükséges, add meg a `config.h`-ban beállított PoP-kódot.
5. Válaszd ki a Wi-Fi hálózatot és add meg a jelszót.
6. A Wi-Fi LED folyamatos világítása a Wi-Fi csatlakozást jelzi, nem önmagában a felhőkapcsolatot.

### Reset és újraindítás

<p align="center"><img src="images/02-reset-gombok.webp" width="400" alt="ESP32 BOOT és EN gomb"></p>

| Gomb | Művelet | Hatás |
| --- | --- | --- |
| BOOT | 3 másodpercnél hosszabb, legfeljebb 10 s | RainMaker Wi-Fi reset |
| BOOT | 10 másodpercnél hosszabb | RainMaker factory reset |
| EN | Rövid nyomás | Újraindítás |

A kód a BOOT gomb felengedésekor értékeli ki a nyomás hosszát, rövid kezdeti késleltetés után. Routercsere esetén a Wi-Fi resetet használd, ne töröld szükségtelenül az eszközt a fiókból. A factory resetnél a saját `irri_data` Preferences névtér teljes törlését a forrás külön nem végzi el; a tényleges visszaállítási hatást ellenőrizni kell.

## Az alkalmazás használata

<p align="center"><img src="images/03-kezdokepernyo.webp" width="320" alt="RainMaker kezdőképernyő"></p>

A RainMaker felületén összesen nyolc eszköz jelenik meg: Program, Zóna 1–5, Időjárás Auto-Scale és Rendszer. A képernyőképek korábbi felületverziókat is bemutatnak; eltérés esetén az itt leírt aktuális forrásértékek az irányadók.

### Program panel

<p align="center"><img src="images/04-program.webp" width="320" alt="Program kezelőpanel"></p>

- **Power:** teljes ciklus indítása és leállítása.
- **Időeltolás:** 10–180%, 5%-os lépések; alapérték 100%.
- **Állapot:** várakozás, indítás, aktív zóna és hátralévő idő.
- **Utolsó futás:** a legutóbbi teljes program indításának időpontja.
- **Főprogram:** helyi időzítés beállításai.

Indításkor a rendszer kikapcsolja az aktív zónákat, három másodpercet vár, majd elindítja az első engedélyezett zónát. A következő zóna megnyitása után az előző még három másodpercig aktív marad. Ez átfedés, nem zónaváltási szünet. A program végén minden aktív kimenet kikapcsol.

A RainMaker Program ON parancsát a készülék az indulást, illetve a Wi-Fi csatlakozást követő első 60 másodpercben blokkolja, hogy csökkentse a beragadt felhőparancsok okozta téves indítás kockázatát. A helyi Főprogram külön logikát használ.

### Zónapanel

<p align="center"><img src="images/05-zona.webp" width="320" alt="Zóna időtartam és engedélyezés"></p>

Mind az öt zóna saját beállítófelülettel rendelkezik.

| Paraméter | Működés |
| --- | --- |
| Power | Kézi indítás / leállítás |
| Időtartam | 1–60 perc alapidő |
| Auto Program | Részvétel az automatikus ciklusban |
| Utolsó futás | A zóna legutóbbi bekapcsolási ideje |

Kézi indításnál a zóna az alapidő letelte után kapcsol ki, **Időeltolás nélkül**. Automatikus program közben érkező zóna Power parancs leállítja a teljes ciklust. Kézi módban több zóna egyidejű bekapcsolását a forrás nem tiltja.

### Gyári alapértékek

| Zóna | Alapidő | Auto Program |
| --- | ---: | --- |
| 1 | 20 perc | BE |
| 2 | 15 perc | BE |
| 3 | 15 perc | BE |
| 4 | 20 perc | BE |
| 5 | 20 perc | BE |

Az automatikus futási idő = alapidő × Időeltolás / 100. Például 20 perc 50%-nál 10 perc, 100%-nál 20 perc, 150%-nál 30 perc. A zónák közötti átfedés ehhez további aktív időt adhat az előző zónának.

## Főprogram

<p align="center"><img src="images/06-foprogram.webp" width="320" alt="A Főprogram beállításai"></p>

A Főprogram a vezérlő saját, helyi időzítője. Nem a RainMaker Schedules funkciótól függ.

| Beállítás | Tartomány | Alapérték |
| --- | --- | --- |
| Főprogram KI/BE | KI / BE | KI |
| Főprogram Óra | 0–23 | 3 |
| Főprogram Perc | 0–59 | 0 |
| Főprogram Gyakoriság (nap) | 1–14 | 2 |

Az 1 minden napot, a 2 kétnaponkénti, a 3 háromnaponkénti öntözést jelent. A vezérlő eltárolja a Főprogram legutóbbi indításának napját. Az indítási feltétel az adott perc **0. másodpercére** vonatkozik; a kód nem tartalmaz külön pótló indítást, ha az időpont áramszünet vagy más elfoglaltság miatt kimarad.

## Időjárás Auto-Scale

<p align="center"><img src="images/07-idoskalazas.webp" width="420" alt="Időjárás Auto-Scale kapcsoló"></p>

Az időjáráskövetés az [Open-Meteo](https://open-meteo.com/) előrejelzését használja, a telepítési hely koordinátái alapján. A firmware a napi maximum-hőmérsékletet, várható csapadékösszeget és FAO referencia-evapotranszspirációt (ET₀) kéri le.

Az ET₀ a referenciafelület várható vízveszteségének becslése; figyelembe veszi többek között a napsugárzást, hőmérsékletet, szelet és páratartalmat. Nem talajnedvesség-mérés.

### Az aktuális algoritmus

1. Alap ET₀: **5,0 mm/nap** (a kódban 4,0–6,0 között írható rejtett RainMaker paraméter).
2. Nyers korrekció = napi ET₀ / Alap ET₀ × 100.
3. Ha a várható csapadék **8 mm-nél több**, a korrekció 20%.
4. Az automatikus korrekció 20–150% közé korlátozott, majd 5%-os lépcsőre kerekített.
5. Az előrejelzés lekérése körülbelül 120 percenként történik.

| Napi ET₀ | Várható eső | Korrekció | 20 perces zóna |
| ---: | ---: | ---: | ---: |
| 2,5 mm | 0 mm | 50% | 10 perc |
| 5,0 mm | 0 mm | 100% | 20 perc |
| 6,5 mm | 0 mm | 130% | 26 perc |
| 8,0 mm | 0 mm | 150% | 30 perc |
| 5,0 mm | 9 mm | 20% | 4 perc |

A csapadék nem milliméterenként csökkenti a szorzót: az aktuális firmware 8 mm feletti küszöböt használ. Ez nem teljes esőtiltás.

### Beállítási javaslat

1. Kapcsold KI az Auto-Scale-t, állítsd az Időeltolást 100%-ra.
2. Határozd meg a zónaidőket egy átlagos meleg nyári napra.
3. Kapcsold BE az Auto-Scale-t.

A kézzel megváltoztatott Időeltolás kikapcsolja az Auto-Scale-t. A hálózat csatlakozása után 50 másodperces stabilizációs idő van. Ha négy órán át nincs sikeres adatlekérés, a kód 100%-os fallback értékre vált; újabb sikeres lekérésnél az automatika folytatódhat. A fallback nem tiltja le az Auto-Scale kapcsolót. Az OFFLINE (100%) feliratot a kód akkor jelenti, ha az érték ténylegesen 100%-ra változik.

## Rendszerpanel

<p align="center"><img src="images/08-rendszer.webp" width="320" alt="Rendszerdiagnosztika"></p>

| Kijelzés | Jelentés |
| --- | --- |
| ESP Pontos idő | A vezérlő helyi órája |
| Utolsó rendszer indítás | A legutóbbi rendszerindítás becsült időpontja |
| WiFi Jel dB | RSSI, a nullához közelebbi negatív érték általában jobb |
| Rendszertáp V | GPIO35 ADC alapján becsült belső 5 V táp |
| Alap ET0 | 4,0–6,0 mm; a normál UI-ban rejtett paraméter |

A feszültségkijelzés a forrásban 2-es osztóarányt és 1,097-es kalibrációs szorzót feltételez. A tényleges feszültséget szükség esetén műszerrel ellenőrizd.

## További ütemezések

A Főprogramon kívül a RainMaker **Schedules** funkciójában további napi, heti és egyszeri időzítések állíthatók be.

<p align="center"><img src="images/09-utesz-lista.webp" width="300" alt="RainMaker ütemezések"></p>

### 1. Új ütemezés

A Schedules menüben nyomd meg a + gombot, nevezd el az időzítést, majd nyomj OK-t.

<p align="center"><img src="images/10-utesz-nev.webp" width="400" alt="Ütemezés elnevezése"></p>

### 2. Időpont és ismétlés

Állítsd be az indítás időpontját és a hét napjait. Ismétlési nap kiválasztása nélkül egyszeri időzítés hozható létre.

<p align="center"><img src="images/11-utesz-ido.webp" width="400" alt="Idő és ismétlés beállítása"></p>

### 3. Művelet kiválasztása

Válaszd ki a Program eszközt, jelöld be a Power mezőt, majd állítsd ON-ra. Az Időeltolásnál ne legyen pipa, kivéve, ha kifejezetten annak módosítása is a cél.

<p align="center"><img src="images/12-utesz-muvelet.webp" width="320" alt="Program ON ütemezése"></p>

Nyomd meg a DONE, majd a SAVE gombot. Zónaidőket és Auto Program kapcsolókat is lehet automatizálni. Az időzítések egyenként engedélyezhetők vagy letilthatók.

<p align="center"><img src="images/13-utesz-tobb.webp" width="400" alt="Több időzítés engedélyezése"></p>

Kerüld a Főprogrammal ütköző, illetve egymást átfedő időzítéseket. A RainMaker Program ON parancsa futó ciklus közben nem indít új ciklust.

## Megosztás és eltávolítás

A második felhasználó telepítse a RainMaker appot, és hozzon létre saját fiókot. A fő felhasználó a készülék információs ikonjával (ⓘ) nyissa meg a Node Details oldalt.

<p align="center"><img src="images/14-eszkozinfo.webp" width="350" alt="Eszközinformáció megnyitása"> <img src="images/15-megosztas.webp" width="260" alt="Add Member kiválasztása"></p>

A **Shared with → Add Member** menüben add meg a meghívott fiókjának e-mail-címét, majd nyomd meg az ADD gombot.

<p align="center"><img src="images/16-meghivo.webp" width="400" alt="Felhasználó meghívása"></p>

A meghívott a Settings menüben fogadja el a meghívást. Ezután a megosztott eszköz vezérlése és beállításai hozzáférhetők számára. Csak megbízható felhasználókkal oszd meg a vezérlést.

<p align="center"><img src="images/19-beallitasok.webp" width="320" alt="A RainMaker beállítások menüje"></p>

Eltávolításhoz a Node Details oldalon válaszd a REMOVE opciót. Új fiókhoz történő párosítás előtt szükség esetén végezz factory resetet.

<p align="center"><img src="images/17-eltavolitas.webp" width="380" alt="Eszköz eltávolítása"></p>

## Áramszünet és hálózatkimaradás

### Safe Boot és adatmegőrzés

A firmware induláskor LOW állapotba állítja a relék GPIO-jait, majd kimenetként konfigurálja őket. A zónaidők, engedélyezések, Időeltolás, főprogram-beállítások és utolsó indítási idők az ESP32 Preferences/Flash tárolójában maradnak meg. A csúszkabeállítások mentése az utolsó módosítás után körülbelül öt másodperccel történik; az ezalatti áramszünet elveszítheti az utolsó módosítást.

### Helyi idő

Induláskor a DS3231 órájából állítható be a rendszeridő, ha az évszám 2023-nál későbbi. NTP szerverek: pool.ntp.org és time.kfki.hu; a beállított időzóna közép-európai, automatikus téli/nyári időszámítással. Az RTC UTC időt tárol. A kód a rendszerórából boot után és naponta 01:00 körül szinkronizálja az RTC-t, Wi-Fi kapcsolat mellett; a sikeres NTP-szinkron külön ellenőrzése nincs megvalósítva.

### Internetkimaradás

<p align="center"><img src="images/18-offline.webp" width="380" alt="RainMaker offline állapot"></p>

- **Áram van, internet nincs:** érvényes RTC idő esetén a helyi Főprogram működhet.
- **Korábban inicializált RainMaker ütemezések:** helyi működésük a RainMaker ütemező állapotától függ; a hálózat nélküli hidegindításkor külön ellenőrzendők.
- **Áramszünet:** a készülék áram nélkül nem vezérel; visszakapcsoláskor nem folytatja automatikusan a megszakadt ciklust.
- **Kapcsolat helyreállása:** a firmware szakaszos állapotjelentésekkel frissíti a RainMaker felületét.
- **Wi-Fi watchdog:** hat óra folyamatos Wi-Fi hiány után újraindítja a készüléket, ha egyetlen zóna sem aktív.
- **Heti újraindítás:** hétfő 00:30-kor, a Wi-Fi-hez kötött percenkénti ciklusban, ha nincs aktív öntözés.

### Állapot-szinkronizáció

A kód egyes állapotokat azonnal jelent, másokat változás esetén. Wi-Fi csatlakozás után 40 másodperces várakozás következik, majd a tartalék szinkronizáció 13 másodpercenként halad egy lépéssel, körülbelül 130 másodperces teljes körrel. A Program és az időjáráskapcsoló állapotát ismételten jelenti; több zónaparamétert csak változáskor küld. Ezért a felület teljes helyreállása nem garantálható minden esetben pontosan két perc alatt. A jelentett reléállapot szoftveres állapot, nem külön mért szelepállás vagy vízátfolyás.

## Hibakeresés

| Jelenség | Ellenőrzés |
| --- | --- |
| Nem indul a Főprogram | Engedélyezés, RTC ideje, gyakoriság, indítási időpont, engedélyezett zónák |
| A Program ON nem működik friss induláskor | Várj az indulást és Wi-Fi csatlakozást követő 60 másodperc elteltéig |
| Rossz időjárási korrekció | Koordináták, Auto-Scale állapota, Open-Meteo elérés, ET₀ |
| Eltérő mobilapp-állapot | Wi-Fi, felhőkapcsolat, tényleges relékimenet; állapotfrissítés |
| Helytelen óra | DS3231, elem, NTP, időzóna |
| Rendellenes tápfeszültség | Ellenőrzés műszerrel, tápellátás és ADC kalibráció |

## Ellenőrzendő műszaki pontok

A forrás áttekintése során azonosított, hardveres próbát igénylő pontok: zónaváltás és kézi többzónás működés; átfedés közben érkező kézi parancsok; időzítés elmulasztott indítási időpontnál; RTC érvényessége és factory reset utáni adatmegőrzés; hálózatkimaradás és állapotszinkron; az Open-Meteo HTTP-lekérés (jelenleg nem TLS); pontos függőségverziók és fordítás. Ezeket a meglévő működési logika módosítása nélkül dokumentáltuk.

## Licenc

A projekt [MIT licenc](LICENSE) alatt érhető el.

**Szerző: hollosipeti / Holly**
