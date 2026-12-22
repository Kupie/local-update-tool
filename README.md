# Local Update Tool: Game-Key Card Fork

This is a fork of [AlexTech01's Local Update Tool](https://github.com/AlexTech01/local-update-tool) specifically for receiving updates for inserted Switch 2 game-key cards. It works alongside [Game-Key Card Placeholder Installer](https://github.com/Kupie/game-key-card-placeholder-installer): the installer registers the card with NS, then this fork hosts a **Match Version With Local Users** room to receive the matching Patch from another console.

The two apps do different jobs. On the Pokopia card we tested, the console could read the card's Application ID and `control.nacp`, but NS had no Application record for it. The placeholder installer calls `PushApplicationRecord` with the card's real Application metadata key and GameCard storage ID. That gives HOME a blank tile; it does not install a fake base game or copy Control content to SD.

That record alone was not enough to open a room. NS still failed to return local delivery info and Control data for Pokopia. This fork adds an **[Inserted Cart]** entry, treats missing local delivery info as an empty local version, and reads the card's `control.nacp` directly if `nsGetApplicationControlData2` fails. It uses those NACP bytes in memory to describe the room. It does not pass them to NS or install them.

Once the donor joins, the fork validates that the offered content is a Patch for the selected Application. The console's native `RequestReceiveApplication` and `CommitReceiveApplication` services handle the transfer, verification, and install. The card remains required to launch the game.

## Use

1. Download [Game-Key Card Placeholder Installer](https://github.com/Kupie/game-key-card-placeholder-installer/releases/latest) and copy its NRO to `/switch/game-key-card-placeholder-installer/` on the modded Switch 2. Insert the game-key card, run the installer, select the desired Application ID with Left/Right if the card reports more than one, and hold **ZR+A** if that ID does not already have an NS Application record. The blank HOME tile before the update is expected.
2. Download [the latest Local Update Tool release](https://github.com/Kupie/local-update-tool/releases/latest) and copy `local-update-tool.nro` to `/switch/local-update-tool/local-update-tool.nro` on that console's SD card.
3. Open Local Update Tool, press **Y** to refresh if needed, select the matching **[Inserted Cart]** entry (shown as **[Inserted Cart N/M]** on a multi-application card), and press **A** to open the room. The same title ID may also appear as a regular NS entry; choose the card entry.
4. On the console supplying the update, select the same game, press **+**, then choose **Software Update → Match Version With Local Users** and join the room.
5. Press **A** on the modded console to receive and install the Patch. Keep the card inserted to play.

The modded console receives from the donor, not the other way around. The update log is `/switch/local-update-tool/diagnostics.log`; the placeholder installer has its own log at `/switch/game-key-card-placeholder-installer/diagnostics.log`.

> [!WARNING]
> Use this with consoles and games you own. The installer creates a persistent NS record, and the update is installed through the console's native services. If you already have update data you may want to restore, back it up first. Do not share game dumps.

## What we verified

With a Pokopia game-key card inserted, the donor supplied Patch `0400A3A01EE4C800` for Application `0400A3A01EE4C000`. NS received and committed it on SD while retaining the Application reference to the GameCard. No base Application was installed to SD or NAND, and the game booted with the card. NS Control lookup also worked after the Patch commit. The multi-application changes were subsequently built and tested on Switch 2 hardware by their contributor.

The card selector lists up to 16 Application IDs reported by the inserted card. IDs beyond the first 16 are not shown. The donor must offer a matching Patch; the fork does not download the game from the internet. Pokopia's Patch supplied enough content to boot with its card, but that result has not been checked for every game-key-card title.

## Display and diagnostics

Version 1.2.1 renders UTF-8 game titles and console names with the console's shared fonts, with a console-font fallback. It also reports wireless state and clearer room errors. Thanks to [hellmew](https://github.com/hellmew) for the [upstream PR](https://github.com/AlexTech01/local-update-tool/pull/3).

## Build

Install [ounce-devkit](https://github.com/ouncebrew/ounce-devkit), `switch-zlib`, Python 3, and `make`, then run `./build.sh`. The NRO and SD-ready zip appear in `dist/`. This fork retains the upstream [MIT license](LICENSE).
