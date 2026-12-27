# GTA 6 family-friendly

**Die Welt von GTA VI erkunden, ganz ohne Gewalt.** Diese Mod für den Story-Modus entfernt Waffen, Kämpfe, Blut, Explosionen, Verfolgungsjagden mit der Polizei und Missionen. Übrig bleibt eine große, sonnige offene Welt zum Herumfahren und Entdecken.

**[Version 1.0 beta herunterladen](https://github.com/Silentfan86/GTA-6-family-friendly/raw/main/gta-6-family-friendly-1.0-beta.zip)** · [English version](readme.md)

> **Version 1.0 beta.** Das meiste ist im Spiel getestet, aber noch nicht alles ausgiebig. Bitte sichere deine Spielstände und [melde, was nicht funktioniert](https://github.com/Silentfan86/GTA-6-family-friendly/issues).

> Nur für den Story-Modus. Dies ist ein inoffizielles Fanprojekt ohne Verbindung zu Rockstar Games oder Take-Two Interactive. Du brauchst dein eigenes Exemplar des Spiels. Bitte beachte: Das Spiel selbst ist für Erwachsene freigegeben. Die Mod entschärft es deutlich, kann aber nicht garantieren, dass jede Szene, jeder Dialog und jedes Plakat für Kinder geeignet ist.

## Funktionen

### Keine Gewalt
- **Keine Waffen:** Schusswaffen, Messer, Schlag- und Wurfwaffen lassen sich weder benutzen noch aufheben oder behalten. Figuren bekommen keine, herumliegende verschwinden, und Waffenläden verkaufen keine.
- **Werkzeug und Sportgeräte bleiben:** Hammer, Schraubenschlüssel, Schaufel, Golfschläger, Angel, Kamera und Taschenlampe gibt es weiterhin. Zuschlagen kann man damit nicht.
- **Keine Kämpfe:** Figuren greifen dich nicht an, Kämpfe in deiner Nähe werden beendet, eigene Schläge, Tritte und Griffe sind gesperrt.
- **Kein Schubsen:** Wer dich schubsen oder mit dir rangeln will, wird sofort gestoppt.
- **Keine feindseligen Aktionen:** Greifen, Schubsen, Angreifen, Ausrauben, Fesseln und Hinrichten werden nicht mehr angeboten.
- **Keine Explosionen:** Fahrzeuge, Zapfsäulen und Gasflaschen explodieren nicht.
- **Kein Blut:** Blutlachen und Wunden entstehen nicht.

### Keine Verbrecher-Story
- **Missionen sind gesperrt:** Um die Startpunkte liegt eine unsichtbare Sperre, und Gespräche, die eine Mission starten könnten, sind abgeschaltet. Startet doch eine Mission, merkt sich die Mod den Ort und sperrt ihn danach.
- **Zwischensequenzen werden übersprungen.** Geht das während einer Mission nicht, bleibt das Bild schwarz und stumm.
- **Keine Polizei:** Es gibt keine Fahndung, und Polizisten ignorieren dich.
- **Lokale für Erwachsene sind geschlossen:** Jack of Hearts, Delights, NINE1NINE, VYB und The Vault lassen sich nicht betreten.

### Entspannt fahren
- **Fußgänger werden nicht überfahren:** Dein Fahrzeug fährt durch sie hindurch.
- **Kein Autoraub:** Besetzte Fahrzeuge sind tabu.
- **Geparkte Autos gehen einfach auf:** keine eingeschlagene Scheibe, kein Alarm, kein Kurzschließen.

### Saubere Ladebilder
- **Keine Waffen und Nachtclubs beim Laden:** 12 Ladebilder werden durch andere ersetzt, und die bewaffneten Figuren im Titelbild sind ausgeblendet. Dafür ist ein [zusätzlicher Schritt](#ladebilder) nötig.

### Komfort
- **Immer Mittag bei klarem Himmel**
- **Ruhiges Handy:** kein Klingeln, keine Hinweise, keine eingehenden Anrufe. Selbst benutzen geht weiter.
- **Automatischer Start:** Die Profilabfrage beim Start wird für dich bestätigt.
- **Eigene Sperren:** Mit einer Taste sperrst du jeden Ort, den du nicht besuchen möchtest.

Jede Funktion hat einen eigenen Schalter. Es sind 23, und alle sind von Anfang an eingeschaltet.

## Voraussetzungen

- GTA VI, Xbox-Series-Build **1.0.2.1**, auf dem PC über eine Kompatibilitätsschicht
- [ViceHook](https://github.com/0x000NULL/vicehook) 0.14 oder neuer (`ViceHook.dll` und `ViceMenu.asi`)

**Getestet mit Vodka (Continued) und Tequila.** Einige Funktionen sind auf genau diesen Build zugeschnitten. Bei anderen Builds schalten sich diese Teile selbst ab, und der Rest funktioniert möglicherweise nicht richtig.

## Installation

1. Spiel schließen und **die Spielstände sichern**.
2. Neben `vodka.exe` einen Ordner `mods` anlegen (bei Tequila: `tequila\mods`).
3. `ViceHook.dll` und `ViceMenu.asi` hineinkopieren.
4. [gta-6-family-friendly-1.0-beta.zip](https://github.com/Silentfan86/GTA-6-family-friendly/raw/main/gta-6-family-friendly-1.0-beta.zip) herunterladen, entpacken und `gta-6-family-friendly.asi` und `gta-6-family-friendly.ini` dazulegen.
5. Spiel wie gewohnt starten.

Hat alles geklappt, steht in `mods\ViceHook.log` die Zeile `GTA 6 family-friendly 1.0 beta geladen`.

> **Deine Waffen werden gelöscht.** Die Mod entfernt auch die Waffen, die deine Figuren schon haben. Beim nächsten Speichern ist das endgültig. Wer sie behalten will (gesperrt, aber nicht gelöscht), trägt **vor** dem ersten Start `VorhandeneWaffenLoeschen=0` in die `.ini` ein.

### Ladebilder

Die Mod enthält keine Spieldateien. Ein kleines Skript baut die neuen Ladebilder auf deinem PC aus deinem eigenen Spiel. Es nutzt dafür vicerpf, das im Download von ViceHook steckt (Ordner `vicerpf`).

1. Den Ordner `loading-screens` aus dem Download in deinen `mods`-Ordner kopieren.
2. Den Ordner `vicerpf` von ViceHook in `loading-screens` kopieren. Du kannst das auch weglassen und `vicerpf.exe` auf Nachfrage ins Fenster ziehen.
3. Das Spiel schließen und `prepare-loading-screens.bat` doppelklicken. Es dauert etwa eine Minute und braucht kurzzeitig 500 MB freien Platz.

Das Skript liest deine Spieldateien nur. Es legt im `mods`-Ordner den Ordner `loose\gta-6-family-friendly` an und, falls sie fehlt, die Datei `vicerpf_mods.dll`. Rückgängig machst du es, indem du `loose\gta-6-family-friendly` löschst.

### Aktualisieren und entfernen

Zum Aktualisieren nur die `.asi` ersetzen, zum Entfernen die `.asi` und den Ordner `loose\gta-6-family-friendly` löschen. Die Originaldateien des Spiels werden nie verändert.

## Bedienung

| Taste | Wirkung |
|---|---|
| `F4` | Menü öffnen, unter *Plugins > GTA 6 family-friendly* stehen alle Schalter |
| `Bild auf` | Sperrt den Ort, an dem du stehst (30 m Umkreis). Am Rand einer eigenen Sperre entfernt die Taste sie wieder |
| `Bild ab` | Zeigt eine geschwärzte Szene doch an |

Menü, Meldungen und Protokoll sind derzeit auf Deutsch. Beide Tasten und die Größe der Missionssperren lassen sich in der `.ini` ändern.

## Gut zu wissen

- Fehlerberichte sind willkommen, bitte mit `ViceHook.log`.
- Ohne den Schritt [Ladebilder](#ladebilder) zeigen einige Ladebilder des Spiels weiterhin Waffen oder einen Nachtclub.
- Die Story lässt sich mit dieser Mod nicht spielen. Am besten passt ein durchgespielter Spielstand, weil dort das meiste schon verfügbar ist.
- Die Uhr steht auf Mittag, es vergehen also keine Spieltage. Wer sie braucht, schaltet diese Funktion aus.

## Selbst bauen

```sh
pip install ziglang
sh build.sh <Pfad zum SDK-Ordner aus dem ViceHook-Release>
```

## Dank

- [ViceHook](https://github.com/0x000NULL/vicehook) samt SDK (MIT-Lizenz)
- [vicerpf](https://github.com/0x000NULL/vicerpf), das die Ladebilder baut (MIT-Lizenz)
- Namen der Spielfunktionen aus der GTA VI NativeDB (CC BY 4.0)
