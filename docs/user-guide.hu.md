# MeteoRain 5 – használati útmutató

[Vissza a kezdőlapra](../README.hu.md) · [English](user-guide.en.md)

> A DOCX kézikönyv szerinti működés. Az eltérő PDF-változatot és az ellenőrzendő pontokat a [verziójegyzet](version-notes.md) ismerteti. A tényleges firmware-viselkedés még nincs ellenőrizve.

## 1. Üzembe helyezés

Az ESP RainMaker alkalmazás az eszköz által közzétett kezelőelemeket jeleníti meg, és a felhőn át kommunikál a vezérlővel. A helyi Főprogram ettől elkülönül.

- Telepítsd az ESP RainMaker appot, regisztrálj vagy jelentkezz be.
- Első bekapcsoláskor vagy megfelelő reset után a készülék BLE párosítási módba lép.
- Az Add Device menüben olvasd be az adott eszköz QR-kódját, és szükség esetén add meg a saját PoP-kódját.
- Válaszd ki a Wi-Fi hálózatot, add meg a jelszót. A folyamatos Wi-Fi LED a dokumentáció szerint sikeres csatlakozást jelez.

A nyilvános dokumentációban ne szerepeljen működő eszközhöz tartozó PoP, személyes fiókadat vagy pontos telepítési hely.

## 2. A nyolc kezelőpanel

| Panel | Funkció |
| --- | --- |
| Program | Teljes öntözési ciklus, globális Időeltolás, Főprogram |
| Zóna 1–5 | Kézi indítás, alapidő, Auto Program, utolsó futás |
| Időjárás Auto-Scale | Automatikus időjárási korrekció és előrejelzés |
| Rendszer | Diagnosztikai adatok |

## 3. Program és zónák

A Program Power kapcsolója elindítja vagy megállítja a teljes ciklust. Indításkor a vezérlő kikapcsolja az aktív zónákat, 3 másodpercet vár, majd sorrendben elindítja az engedélyezett zónákat.

- **Időtartam:** zónánként 1–60 perc.
- **Auto Program:** meghatározza, hogy a zóna szerepeljen-e a ciklusban.
- **Időeltolás:** 10–180%, 5 százalékpontos lépések; normál érték 100%.
- **Állapot:** mutatja az aktív zónát és a hátralévő időt.
- **Utolsó futás:** az utolsó indítás időpontja; nem vízátfolyás-mérés.

Példa: 20 perces alapidő 50%-nál 10 perc, 100%-nál 20 perc, 150%-nál 30 perc.

Kézi zónaindítás automatikus ciklus közben leállítja a ciklust. A DOCX szerint kézi indításnál a beállított időtartam után a zóna kikapcsol; a PDF ennek ellenkezőjét írja. Amíg ezt a firmware-ben nem ellenőriztük, kézi öntözést ne hagyj felügyelet nélkül.

## 4. Főprogram és további ütemezések

A Főprogram kapcsolójával engedélyezhető a helyi időzítés. Állítsd be az óra, perc és gyakoriság értékét (1 = naponta, 2 = kétnaponta stb.). A DOCX szerint ez internet nélkül is működik, ha a készülék áram alatt van és érvényes az RTC ideje.

A RainMaker **Schedules** menüjében további egyszeri vagy heti időzítések állíthatók be:

1. Schedules → + → név → OK.
2. Time: válaszd ki az indítás idejét; Repeat: a hét napjait. Ismétlés nélkül egyszeri időzítés.
3. Válaszd ki a Program eszközt és a Power ON műveletet, vagy a kívánt zónát.
4. Csak azokat a további paramétereket jelöld be, amelyeket módosítani szeretnél.
5. DONE → SAVE.

Zónaidő és Auto Program is automatizálható. Ügyelj rá, hogy a Főprogram és a további ütemezések ne ütközzenek; az egyidejű indítás kezelését még ellenőrizni kell.

## 5. Időjárás Auto-Scale

Az Open-Meteo előrejelzéséből a vezérlő a referencia-evapotranszspirációt (ET₀), a várható csapadékot és a napi maximum-hőmérsékletet használja a dokumentáció szerint. Az ET₀ referenciafelület vízveszteségének becslése, nem helyi talajnedvesség-mérés.

1. Kapcsold ki az Auto-Scale-t, állítsd az Időeltolást 100%-ra.
2. Állítsd be a megfelelő alapidőket egy átlagos meleg nyári napra.
3. Kapcsold be az Auto-Scale-t; az Időeltolás automatikusan változik.

Kánikulában és szélben nőhet, hűvös időben és eső előrejelzésekor csökkenhet az idő. A kézikönyv 6 mm feletti várható csapadéknál 10%-os minimumot ír. Ez nem teljes esőtiltás. A kézi Időeltolás-módosítás kikapcsolja az Auto-Scale-t. Tartós adatletöltési hibánál a rendszer 100%-ra vált; helyreálláskor folytatódik a követés. A pontos timeout és ET₀-referencia eltér a két kézikönyvben.

## 6. Áramszünet és internetkimaradás

| Helyzet | Dokumentált működés |
| --- | --- |
| Áramszünet | Az eszköz nem tud vezérelni áram nélkül. |
| Újraindulás | Safe Boot: relék kikapcsolva, beállítások visszatöltve. |
| Internet megszakad működés közben | A már aktivált helyi RainMaker ütemező és az RTC működhet tovább. |
| Újraindulás hálózat nélkül | A helyi Főprogram az RTC alapján működik; a további RainMaker Schedules nem biztosítottak. |
| Kapcsolat helyreáll | Állapot- és utolsó futás adatok szinkronizálása; időjáráskövetés folytatása. |

A DOCX kétpercenkénti állapotjelentést említ élő hálózati kapcsolat esetén. Ez nem igazolja a szelep mechanikus állapotát vagy a víz tényleges áramlását.

## 7. Rendszerpanel

- ESP Pontos idő: a vezérlő órája.
- Utolsó rendszer indítás: az utolsó boot ideje.
- WiFi Jel dB: RSSI, a nullához közelebbi negatív érték általában jobb.
- Rendszertáp V: a belső tápfeszültség kijelzése, névlegesen körülbelül 5 V a kézikönyv szerint.

## 8. Megosztás és eltávolítás

Másik felhasználó saját RainMaker-fiókjával: eszközinformáció (ⓘ) → Shared with → Add Member → e-mail → ADD. A meghívott a Settings menüben fogadja el a meghívást. A megosztott hozzáférés vezérlési jogosultságot ad, ezért csak megbízható felhasználót adj hozzá.

Eltávolítás: eszközinformáció → REMOVE, majd a vezérlő gyári visszaállítása, ha új párosítást szeretnél.

## 9. Gombok és visszaállítás

| Gomb | Idő | Funkció |
| --- | --- | --- |
| BOOT | 3–10 s | Wi-Fi reset, a RainMaker fiókregisztráció megőrzésével a kézikönyv szerint |
| BOOT | 10 s felett | Factory reset, beállítások és regisztráció törlése |
| EN | Rövid megnyomás | Újraindítás a mentett beállítások megtartásával |

Hálózatváltásnál ne töröld az eszközt az appból; gyári visszaállításnál szükség lehet az eltávolítására és újrapárosítására.

## 10. Hibakeresés

- Eltérő appállapot: ellenőrizd a hálózatot és a vezérlő tényleges kimenetét; várd meg az állapotfrissítést.
- Nem indul időzítés: ellenőrizd az órát, a Főprogram és Auto Program engedélyezését, valamint a beállított időpontot.
- Rossz időjárási korrekció: ellenőrizd a telepítési helyet, az előrejelzést és az Auto-Scale állapotát.
- Hibás feszültségkijelzés: mérd meg a tápot műszerrel.

A [hardverleírás](hardware.md) fontos korlátozásokat tartalmaz. Éles használat előtt próbáld ki a relék működését és az offline időzítést felügyelet mellett.
