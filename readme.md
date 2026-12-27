# GTA 6 family-friendly

**Explore the world of GTA VI without the violence.** This story mode mod removes weapons, fights, blood, explosions, adult entertainment, police chases and missions. What is left is a big, sunny open world to drive and wander around in.

**[Download the latest version](https://github.com/Silentfan86/GTA-6-family-friendly/releases/latest)** · [Deutsche Fassung](readme.de.md)

> **This is a beta version.** Most of the mod has been tested in the game, but not everything has been tested extensively yet. Please back up your save files and [report anything that doesn't work](https://github.com/Silentfan86/GTA-6-family-friendly/issues).

> Story mode only. This is an unofficial fan project, not affiliated with or endorsed by Rockstar Games or Take-Two Interactive. You need your own copy of the game. Please keep in mind that the game itself is rated for adults: this mod tones it down a lot, but it cannot guarantee that every scene, line of dialogue or billboard is suitable for children.

## Features

### No violence
- **No weapons:** you can't use, pick up or keep guns, knives, bats or throwables. Characters aren't given any, weapons lying around disappear, and weapon shops don't sell them.
- **Tools and sports gear stay:** hammers, wrenches, shovels, golf clubs, fishing rods, cameras and flashlights remain in the world. You can't hit anyone with them.
- **No fights:** characters don't attack you, fights near you are stopped, and your own punches, kicks and grabs are disabled.
- **No shoving:** anyone who tries to shove or grapple with you is stopped right away.
- **No hostile prompts:** grab, shove, attack, rob, tie up and execute are no longer offered.
- **No explosions:** vehicles, gas pumps and gas tanks don't blow up.
- **No blood:** pools of blood and wounds don't appear.

### No crime story
- **Missions are locked:** an invisible barrier surrounds mission starting points, and conversations that could start a mission are disabled. If a mission starts anyway, the mod remembers the place and locks it from then on.
- **Cutscenes are skipped.** If one can't be skipped during a mission, the screen stays black and silent.
- **No police:** no wanted level, and officers ignore you.
- **Adult venues are closed:** Jack of Hearts, Delights, NINE1NINE, VYB and The Vault can't be entered.

### Relaxed driving
- **Pedestrians can't be run over:** your vehicle passes straight through them.
- **No carjacking:** occupied vehicles are off limits.
- **Parked cars simply open:** no smashed windows, no alarm, no hotwiring.

### Clean loading screens
- **No weapons or nightclubs while loading:** 12 loading screens are replaced by others, and the armed characters on the title screen are hidden. This needs one [extra step](#loading-screens).

### Comfort
- **Always noon with a clear sky**
- **Quiet phone:** no ringing, notifications or incoming calls. You can still use it yourself.
- **Automatic start:** the profile prompt at launch is confirmed for you.
- **Your own barriers:** lock any place you don't want to visit with a single key.

Each feature has its own switch, 23 in total, and all of them are on by default.

## Requirements

- GTA VI, Xbox Series build **1.0.2.1**, running on PC through a compatibility layer
- [ViceHook](https://github.com/0x000NULL/vicehook) 0.14 or newer (`ViceHook.dll` and `ViceMenu.asi`)

**Tested with Vodka (Continued) and Tequila.** Some features rely on this exact game build. On other builds those parts switch themselves off, and the rest may not work correctly.

## Installation

1. Close the game and **back up your save files**.
2. Create a folder called `mods` next to `vodka.exe` (with Tequila: `tequila\mods`).
3. Copy `ViceHook.dll` and `ViceMenu.asi` into it.
4. Download the ZIP file of the [latest version](https://github.com/Silentfan86/GTA-6-family-friendly/releases/latest), unzip it and add `gta-6-family-friendly.asi` and `gta-6-family-friendly.ini`.
5. Start the game as usual.

If everything worked, `mods\ViceHook.log` contains a line with `GTA 6 family-friendly`, the version number and `geladen` (German for "loaded").

> **Your weapons will be deleted.** The mod removes the weapons your characters already own, and this becomes permanent the next time you save. To keep them (locked, but not deleted), set `VorhandeneWaffenLoeschen=0` in the `.ini` file **before** the first start.

### Loading screens

The mod doesn't contain any game files. A small script builds the new loading screens on your PC from your own copy of the game, using vicerpf, which comes with the ViceHook download (folder `vicerpf`).

1. Copy the folder `loading-screens` from the download into your `mods` folder.
2. Copy ViceHook's folder `vicerpf` into `loading-screens`. You can also skip this and drag `vicerpf.exe` into the window when asked.
3. Close the game and double-click `prepare-loading-screens.bat`. It takes about a minute and needs 500 MB of free space for a moment.

The script only reads your game files. It adds the folder `loose\gta-6-family-friendly` and, if it's missing, `vicerpf_mods.dll` to your `mods` folder. To undo it, delete `loose\gta-6-family-friendly`.

### Updating and removing

To update, replace only the `.asi` file. To uninstall, delete the `.asi` file and the folder `loose\gta-6-family-friendly`. Your original game files are never modified.

## Controls

| Key | Action |
|---|---|
| `F4` | Open the menu, then *Plugins > GTA 6 family-friendly* for all switches |
| `Page Up` | Lock the place you are standing at (30 m radius), or remove your own lock when standing at its edge |
| `Page Down` | Show a blacked-out scene anyway |

The menu, messages and log are currently in German. Both keys and the size of the mission barriers can be changed in the `.ini` file.

## Good to know

- Bug reports are welcome. Please attach `ViceHook.log`.
- Without the [loading screens step](#loading-screens), some of the game's loading screens still show weapons or a nightclub.
- The story can't be played with this mod. A finished save works best, because most of the map and activities are already available.
- Time stands still at noon, so in-game days don't pass. Switch this feature off if you need them to.

## Building from source

```sh
pip install ziglang
sh build.sh <path to the SDK folder from the ViceHook release>
```

## Credits

- [ViceHook](https://github.com/0x000NULL/vicehook), including its SDK (MIT License)
- [vicerpf](https://github.com/0x000NULL/vicerpf), which builds the loading screens (MIT License)
- Native function names from the GTA VI NativeDB (CC BY 4.0)
