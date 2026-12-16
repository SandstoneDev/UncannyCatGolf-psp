# RC22 validation

Original game 1.0.3b. PSP port 0.8.5 / RC22. Main and Editor are normal MEMSIZE=1 builds from `src/build.sh` (`VISUAL_TEST=`, `EDITOR_TEST=`); no diagnostic, sweep, probe, auto-win or Media Engine mode is enabled. RC22 is published as an EBOOT only.

## Binaries

| Artifact | SHA-256 |
|---|---|
| Main EBOOT.PBP | `c6742a92921106d401da3a1dfbedcc1fcfd8bec4e5eaa3049e60abbc4ad57a80` |
| Editor EBOOT.PBP (`data/editor`) | `80d30a62e331bb05fb8507229adb0439122c30c5d2ad122f749fa8c907b74c05` |

Two clean builds of the source tree gave identical binaries. Both executables were scanned for local paths, account names and diagnostic markers: none.

## Package

1,022 payload files in `PSP/GAME/UCG054`, listed with sizes and SHA-256 in `manifest.json`: the RC21 file set (1,012 paths, none missing), the nine chapter 6 frame chains `data/world/cosmic-gloss-*.uck` and `data/world/cosmic-gloss-6_08.ucx`. The archive contains no progress, settings, logs, `saves-loose082.flag` or player content. The asset descriptors changed with the Russian storage update; this payload is the one used for every hardware measurement below.

The nine `.uck` chains are byte-identical to the ones verified when they were made (every frame equal to its source bank); their source banks are unchanged by the Russian update. The 6-08 `.ucx` sidecar (cross-cycle deltas for the transitions its metronome makes) was checked by its encoder (912 chain and 456 cross reconstructions identical to the source bank) and by a host test of the runtime reader with O2 and ASAN/UBSAN (114 cross deltas and 798 field switches followed by phase steps, all byte-identical; transitions not in the file and a sidecar of another chain are rejected).

## Saves

Progress is stored as ordinary files in `PSP/GAME/UCG054`. The first launch converts an RC18–RC21 native entry once (temporary file, byte comparison, replace, second comparison), then writes `saves-loose082.flag`; after that the native entry is never read or written. A failed conversion leaves no marker and keeps the RC21 behaviour. This code is unchanged since build 082 (host test on 18 real save files with O2 and ASAN/UBSAN: interruption, retry, idempotence).

Checked with the RC22 EBOOT in PPSSPP:
- existing native entry: `native_loose_exported` with 19 files, progress visible (all three profiles, chapter 6 map, shared unlocks), Russian selected and kept;
- second launch: `native_loose_mode`, the save utility not started, the native entry unchanged (same SHA-256 and date);
- no saves at all: `native_loose_fresh`;
- the optional 100% save: profile 07 loads with 565 prisms and 1,222,803 points.

On a real PSP-3000 the same conversion code exported a native entry of generation 5 (19 files) in the 084ru measurement build.

## Performance (real PSP-3000, 333/166 MHz, measurement builds with the same code)

| 6-08, ordinary frames | RC21-era code (085p) | RC22 code (085z) |
|---|---|---|
| fps | 25.19 | 26.97 |
| frame p95 | 81.0 ms | 39.4 ms |
| frames over 50 ms in 300 | 13 | 1 (the first frame after a hole restart) |
| field change on the beat | 45–60 ms | 3–4 ms |

Menu, 1-01, 4-04 and 4-08 stay at 29.8–30.1 fps. At 222/111 MHz (firmware default) the old code ran 6-08 at 17 fps and 4-08 at 20 fps; RC22 sets 333/166 MHz itself. 6-08 remains limited by the graphics chip (about 32 ms of drawing per frame).

## Fixes from the RC22 hardware runs (build 086)

Three runs on the owner's PSP-3000 (installed over RC21 progress, 333/166 MHz) found two problems in the RC22 candidate and one in earlier releases:

- **Freeze as the ball drops into the hole.** The frame that scored still counted as play, so it loaded the whole 860 KB results bank into memory: 484 ms (run 1) and 908 ms (run 2) on the last gameplay frame. Play state is now sampled after the frame's step and the scoring frame loads nothing; the result screen reads its art from the card as before build 080. Run 3 (final EBOOT): every gameplay frame of 6-18 up to and including the goal under 68 ms, nothing loaded in gameplay. The result screen now has one longer frame when it appears (262 ms reading its art); the other 69 frames are normal.
- **Summer Villa button garbage after a hole.** The villa button page in video memory overlapped the result confetti area (0x154000–0x174000 vs 0xC8000 + 672 KB). Any screen other than Main/Game menu now marks the page stale and Main reloads it. Confirmed fixed by the owner on the PSP.
- **Jerky title intro.** The main-menu prefetch thread read about 3 MB during the 2.4 s intro. It now waits until the intro ends or the player presses a button. First 120 title frames: 74 ms → 50 ms on average.

A 1.4 s frame seen on the title in runs 2 and 3 is the attract demo loading its hole after 15 s without input (original behaviour), followed by the return to the title.

| Real PSP run | EBOOT | Result |
|---|---|---|
| 1 | `aba96b20` (RC22 candidate) | RC21 native save converted: `native_loose_exported`, 19 files, flag written, profiles 01–03 kept; goal freeze 484 ms |
| 2 | `5bb595fc` (+ villa, title) | villa fixed (owner); title smoother; goal freeze 908 ms |
| 3 | `c6742a92` (final) | 6-18 played to the end of the campaign: goal frame normal, no load in gameplay, ending and menus as before |

In PPSSPP the final EBOOT went title → main → game menu → profile → map → 6-18 → pause → main with no errors in the log.

## Pending

- Other chapter 6 rhythm courses do not have `.ucx` sidecars yet.
- The result screen's first frame reads its art from the card (about 0.25 s), as in RC21.

## По-русски

Сборки Main и Editor — обычные (MEMSIZE=1), без диагностических режимов; два чистых билда дали одинаковые двоичные файлы, в них нет локальных путей и служебных строк. В архиве 1 022 файла игры (набор RC21 без пропусков, девять цепочек `.uck` главы 6 и `.ucx` для 6-08), без прогресса, настроек и логов игрока. Цепочки и `.ucx` дают те же пиксели, что исходные банки (проверка кодировщиком и тестом на PC с ASAN/UBSAN).

Сейвы — обычные файлы в `PSP/GAME/UCG054`. В PPSSPP с EBOOT RC22 проверены: перенос нативного сейва (19 файлов, прогресс на месте), повторный запуск без обращения к нативной записи, чистая установка, сейв 100% (565 призм, 1 222 803 очка). На PSP-3000 этот же код переноса уже выгрузил нативный сейв поколения 5.

На PSP-3000 (333 МГц) на 6-08: 25,19 → 26,97 кадра в секунду, кадров длиннее 50 мс 13 → 1, смена поля в такт 45–60 → 3–4 мс; остальные сцены без изменений. По прогонам на PSP исправлено: зависание при попадании мяча в лунку (кадр 484–908 мс из-за загрузки банка результатов 860 КБ, теперь кадр попадания ничего не загружает, экран результатов читает картинку с карты, как до сборки 080; в финальном EBOOT кадры игры до лунки включительно короче 68 мс), мусор на кнопке «Летней дачи» после уровня (пересечение областей видеопамяти, проверено владельцем), рывки заставки (фоновая подгрузка меню ждёт конца заставки, 74 → 50 мс на кадр). Перенос нативного сейва RC21 на PSP: 19 файлов, профили на месте. Остаётся: `.ucx` для других ритм-уровней главы 6; первый кадр экрана результатов читает картинку с карты (~0,25 с), как в RC21.
