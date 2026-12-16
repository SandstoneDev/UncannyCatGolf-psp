# Uncanny Cat Golf for PSP

[Русский](README.ru.md) · [RC22 downloads](https://github.com/SandstoneDev/UncannyCatGolf-psp/releases/tag/v1.0.3b-psp.085-rc22) · [Changelog](CHANGELOG.md)

Unofficial PSP port by **SandstoneDev**, based on the original **1.0.3b**. Current build: **0.8.5 / RC22**, with progress saved as ordinary files again and the complete major-mode content inventory.

**The level editor suffers from severe slowdown on PSP and is currently barely usable. It is included as experimental content. Further editor work is deferred.** The main game also has remaining frame/audio stalls; this is not a stable 30/60 FPS or exact-parity claim.

## Included content

- All **113 campaign courses** across seven worlds, the map, results, ranks, profiles and campaign endings.
- Summer Villa, Club Canny, Mystery Phone, the friend/secret quest, costumes, rewards and story routes.
- **Endless Shuffle:** 82 course positions, including 10 unique courses and 72 campaign replays.
- Cat Artist/Copycat, Meowls, Uncanny Dash and Bort Bash; Sound Test with 58 entries.
- Eleven profile modifiers, the separate Peak Hunter mode, first-start introduction and 25 attract demonstrations.
- Experimental level editor and all 14 original ExampleWorld courses, with custom-world loading/saving and playtest.
- English and Russian in the main game; the Russian text and art follow the RU Lang Pack mod (chekoopa.ru-l10n). The editor defaults to English. Other PC Godot mods and FR/JA/RO/BI locales are outside this port's scope.

The content inventory is complete for the listed major modes and course sets. This does **not** mean every natural progression branch, effect or original-PC behavior has been exhaustively verified. See [known issues](docs/KNOWN_ISSUES.md) and [the audit summary](docs/RC22_AUDIT.md).

## Downloads and installation

A PSP set up to run homebrew is required. The current hardware reference is PSP-3000; this release is not qualified for PSP-1000 or every firmware/model combination. RC22 is published as an EBOOT only.

- [EBOOT ZIP](https://github.com/SandstoneDev/UncannyCatGolf-psp/releases/download/v1.0.3b-psp.085-rc22/Uncanny-Cat-Golf-1.0.3b-PSP-085-RC22-EBOOT.zip): extract the included `PSP` directory to the memory-card root. Keep the complete `PSP/GAME/UCG054` folder, including `EBOOT.PBP`, `storage.ucd` and `data`, together. When updating, extract over the existing folder; your progress files in it are not part of the archive and stay.
- [Optional 100% save](https://github.com/SandstoneDev/UncannyCatGolf-psp/releases/download/v1.0.3b-psp.085-rc22/Uncanny-Cat-Golf-1.0.3b-PSP-085-RC22-100-Percent-Save.zip): **separate download**, not in the game archive. Launch RC22 once before installing it, and back up `PSP/GAME/UCG054`: it uses profile slot 07 and replaces shared unlocks. This is a generated unlock save; its README documents the completion markers.
- [SHA-256 checksums](https://github.com/SandstoneDev/UncannyCatGolf-psp/releases/download/v1.0.3b-psp.085-rc22/SHA256SUMS.txt) cover both archives.

Progress is saved as ordinary files in **`PSP/GAME/UCG054`**, beside `EBOOT.PBP`, together with settings, artwork and custom worlds. If you played RC18–RC21, the first launch of RC22 converts your native save `PSP/SAVEDATA/UCGP00054GAME` into these files once and then leaves the native entry untouched as a backup. Read [saves](docs/SAVES.md) before upgrading or downgrading. Older 053 directories are not moved automatically.

## Controls

Use the D-pad for ordinary menus and pause choices; use the stick for precise pointer actions in Paint and the editor. Gameplay aiming is independent of the pointer's screen boundary. Hold ×, aim with the stick or D-pad, then release × to shoot. Existing sensitivity/inversion settings apply.

## Screenshots

| Title | Campaign map | Tutorial |
|---|---|---|
| ![Title](https://raw.githubusercontent.com/SandstoneDev/UncannyCatGolf-psp/v1.0.3b-psp.085-rc22/docs/media/title.png) | ![Map](https://raw.githubusercontent.com/SandstoneDev/UncannyCatGolf-psp/v1.0.3b-psp.085-rc22/docs/media/campaign-map.png) | ![Tutorial](https://raw.githubusercontent.com/SandstoneDev/UncannyCatGolf-psp/v1.0.3b-psp.085-rc22/docs/media/tutorial.png) |

[Build the current Main and Editor from source](https://github.com/SandstoneDev/UncannyCatGolf-psp/blob/v1.0.3b-psp.085-rc22/src/README.md).

## Credits and publication

Original game by **SH2K (SlappyHappy2000), Haze Weathers, mbx8rt, Penny Rigate, greenhead352, and bibizu**. PSP port by **SandstoneDev**. Russian translation: the **RU Lang Pack** mod by **chekoopa, Dymkar and shurik_**, used in the port at its author's request.

Game builds with assets are published with the original developer's permission, as confirmed by the port maintainer. Original assets retain their respective credits and rights; this is not a blanket licence to redistribute them separately.

[Original game and PC downloads](https://slappyhappy2000.itch.io/uncanny-cat-golf) · [Original game Discord](https://discord.gg/bkZM7cUwNq)
