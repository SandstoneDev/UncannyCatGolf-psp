# Changelog

## 0.8.5 / RC22 · 2026-12-16

### Saves
- Progress is stored again as ordinary files in `PSP/GAME/UCG054`, as in RC17/RC18. The PSP Saved Data Utility is no longer used for progress.
- The first launch converts an RC18–RC21 native save (`PSP/SAVEDATA/UCGP00054GAME`) into these files once, checks every file, and then leaves the native entry untouched as a backup. If the conversion fails, the game keeps using the native save and retries on the next launch. See [saves](docs/SAVES.md).

### Russian
- The Russian translation now follows the RU Lang Pack mod by chekoopa, Dymkar and shurik_: menus, hole sidebars and captions, results, Villa, title and loading screens, credits.

### Performance (measured on PSP-3000)
- The game sets 333 MHz CPU / 166 MHz bus itself. Earlier builds kept the firmware default, often 222 MHz, where 6-08 ran at about 17 fps and the 4-08 crowd at about 20 fps.
- Chapter 6 gloss animations use lossless frame chains instead of re-reading a keyframe for every frame, and animation banks stay in RAM while a hole is played.
- 6-08: the field change on the beat no longer stalls (45–60 ms → 3–4 ms). 25.2 → 27.0 fps; frames longer than 50 ms in 300 frames (about 11 s): 13 → 1.
- Fewer memory-card reads (one read per compressed block, the block directory read once); the HUD and menu TV video is prepared ahead in idle time; fewer graphics state changes, batched sprites, cheaper particles, a lossless 8-bit form for some backgrounds; the graphics chip can finish a frame during the vblank wait.
- No memory-card write in the frame that starts a death, victory or pause sound.
- No freeze as the ball drops into the hole: the frame that scores no longer reads the whole 860 KB results bank from the card (about 0.35 s on PSP-3000); results art is prepared as before.

### Other
- The menu TV plays the original menu clips.
- Fixed the Summer Villa button in the main menu showing garbage after a won hole: the results screen shares its video memory, and the button is now reloaded when the menu returns.
- The title intro is no longer slowed by main-menu art loading in the background; that loading now waits until the intro ends or × is pressed.

Content, visuals, physics and English/Russian are unchanged by these optimizations; the new animation formats decode to the same pixels (checked byte for byte). The editor remains very slow. RC22 is published as an EBOOT only, with a separate optional 100% save. See [validation](docs/RC22_AUDIT.md).

## 0.7.6 / RC21 · 2026-11-27

- Added one native PSP save for all eight profiles and shared progress, used by both ISO and EBOOT.
- Added first-launch import of earlier progress. Existing native data takes priority; old progress files are no longer updated.
- Check saving before HOME exit, game/editor transitions and Builder reward presentation. Fixed native utility startup admission after a process restart.
- Reconstruct eligible last-chapter animation tiles in existing cached scratch memory before copying to VRAM.
- Include the RC18 smiley query and text batching improvements. Content and EN/RU are retained.
- Provide a separate optional native 100% save. Installation replaces the complete shared save.

The editor remains very slow; its optimization is deferred. A paired RC21 hardware speed/audio comparison is pending. See [validation](docs/RC21_AUDIT.md).

## 0.6.9 / RC17 — 2026-11-26 (release)

Published as the regular latest release. The same game archives and checksums are retained; their enclosed documentation records the earlier prerelease audit.

Original game version: 1.0.3b. This update integrates the main content line developed after the public 053 R15 hotfix.

### Added since the public 053 release

- Summer Villa, costumes, Club Canny, Mystery Phone, the friend quest and secret/story routes.
- Cat Artist/Copycat, Meowls, Uncanny Dash and Bort Bash; Sound Test with 58 entries.
- Endless Shuffle with 82 positions (10 unique courses plus 72 campaign replays).
- Eleven profile modifiers and the separate Peak Hunter mode.
- First-start introduction, 25 attract demos and the remaining original settings.
- Experimental level editor, 14 original ExampleWorld courses, custom-world save/load and playtest.
- Offline manual sidecars; English/Russian main game support retained.
- Optional generated 100% all-unlocks save, distributed separately from both game archives.

### Improved across the integrated content builds

- Conservative collision candidate filtering and spawn-owner counting for large moving smiley groups, including 4-8. Actor counts, spawn rules, update order and game simulation were retained.
- Load content when its mode needs it; improve resource/font cache access and avoid frequent diagnostic writes during play.
- D-pad navigation for ordinary menus, pauses and Villa; original pointer for precise actions. Editor/Villa switch between stick pointer and D-pad navigation.
- Original loading prism, selected side borders, transparent text rendering and targeted readability fixes.
- Costume propagation, reward/HUD presentation and remaining original dialogue paths.

### RC17 changes from RC16

- Defer the custom-world catalogue until it is requested instead of parsing it when the editor module starts.
- Use bounded optional metadata/compressed-input windows for glyph reads while retaining the original decoded pixels and glyph-cache policy.
- Use native aiming in custom-level play and editor playtest; shots no longer depend on a clamped mouse pointer. Keep the original terminal-UI pointer behavior.
- Restore original timer size/position and restrained HUD text bounds; modestly enlarge only the smallest labels.
- Persist a navigation checkpoint for both Editing and Playing, with the correct context label.

### Known limitations

**Editor performance on PSP remains severe; it is currently barely usable. Further editor optimization is deferred.** Its inclusion and successful limited functional tests do not imply comfortable hardware use.

Frame/audio stalls remain possible in dense levels, loading/menu transitions and some effects. Fresh RC17 logs confirm a shorter editor-module startup in one uncontrolled comparison, not a whole-game FPS or audio-quality gain. PSP-3000 is the hardware reference; PSP-1000 and every firmware/model combination are not qualified. Firmware HOME behavior and full natural progression coverage remain open.

All 113 original campaign IDs and the listed major content sets are included. Exact Godot behavior/pixel parity and every natural unlock branch have not been fully verified. PC Godot mods and locales outside EN/RU are not supported. The editor defaults to English.
