# MeteoRain 5 – intelligens öntözésvezérlő

**ESP32 alapú, ötcsatornás, időjárásfüggő öntözésvezérlő helyi időzítéssel és ESP RainMaker távoli eléréssel.**

[English README](README.md) · [Részletes magyar használati útmutató](docs/user-guide.hu.md)

![MeteoRain 5 működési blokkdiagram](docs/assets/architecture.svg)

A MeteoRain 5 célja, hogy az öt öntözési zónát külön-külön vagy automatikus sorrendben vezérelje, az öntözési időt pedig az időjáráshoz igazítsa. A DS3231 valós idejű óra és a helyi Főprogram az internetkimaradások alatt is támogatja az időzített működést.

## Főbb képességek

| Funkció | Leírás |
| --- | --- |
| Zónák | 5 önálló relékimenet, zónánkénti engedélyezés |
| Program | Szekvenciális öntözés, dokumentált 3 másodperces kapcsolási szünet |
| Alapidő | 1–60 perc zónánként |
| Időeltolás | 10–180% globális korrekció |
| Időjárás Auto-Scale | Open-Meteo előrejelzés, ET₀ és várható csapadék alapján |
| Főprogram | Helyi óra, perc és gyakoriság |
| Schedules | További RainMaker ütemezések |
| Időkezelés | NTP + elemes DS3231 RTC |
| Safe Boot | Újrainduláskor kikapcsolt relék |
| Adatmegőrzés | Zóna- és főprogram-beállítások helyi tárolása |
| Diagnosztika | Óra, utolsó indítás, RSSI, tápfeszültség, utolsó futás |

## Első lépések

1. Ellenőrizd a [hardverleírást](docs/hardware.md) és a saját kapcsolási rajzodat.
2. Telepítsd az ESP RainMaker alkalmazást, és jelentkezz be.
3. Párosítsd a felprogramozott eszközt a saját QR-kódjával.
4. Állítsd be a zónaidőket 100%-os Időeltolás mellett.
5. Engedélyezd a kívánt zónákat, és próbáld ki a programot felügyelet mellett.
6. Állítsd be a Főprogramot, és igény esetén kapcsold be az időjáráskövetést.

## Dokumentáció

- [Magyar használati útmutató](docs/user-guide.hu.md)
- [Angol használati útmutató](docs/user-guide.en.md)
- [Hardveráttekintés](docs/hardware.md)
- [Firmware és fordítás](firmware/README.md)
- [Verzió- és dokumentációs megjegyzések](docs/version-notes.md)

## Jelenlegi állapot

A repó neve alapján a célverzió V3.3.7 / 260614 DS. Az eredeti leírás tömbösített, optimalizált V3 firmware-t és Weather Auto-Scale funkciót említ. A forráskód és a kapcsolási rajz még nincs feltöltve, így a jelenlegi leírás a használati utasításokon alapul, nem forráskód-ellenőrzésen.

Licenc: [MIT](LICENSE) · © 2026 hollosipeti.
