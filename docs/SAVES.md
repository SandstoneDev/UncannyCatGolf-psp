# Save data / Сохранения

Since RC22 progress is stored again as ordinary files beside the game, in `PSP/GAME/UCG054` (the folder of `EBOOT.PBP`): profiles (`profile-0N.*`), shared unlocks (`world-state.cfg.*`, `gifts.cfg.*`, `costume.cfg.*`, `endless*.cfg.*`, `editor-*.cfg.*`), settings, artwork and custom levels. This is the layout of RC17/RC18. The PSP Saved Data Utility is no longer used for progress.

**Upgrading from RC18–RC21 (native save).** On the first launch RC22 reads the native entry `PSP/SAVEDATA/UCGP00054GAME` and writes every file it holds into `PSP/GAME/UCG054`. Each file is written to a temporary name, compared byte for byte, put in place and compared again; only then is `saves-loose082.flag` written. From then on the native entry is never read or written: it stays on the memory card as a backup. If the conversion fails, no marker is written, the game keeps using the native save as in RC21, and the conversion is retried on the next launch. Without a native entry the ordinary files already are the progress.

**Upgrading from RC17 or earlier.** Nothing to convert: the files in `PSP/GAME/UCG054` are used directly.

**Updating the game.** Extract the new archive over `PSP/GAME/UCG054`. The archive contains no progress, settings or `saves-loose082.flag`, so they stay.

**Going back to RC18–RC21.** Those builds read only the native entry, which RC22 no longer updates: progress made in RC22 is not visible there. Back up `PSP/GAME/UCG054` before switching versions.

**Moving to another memory card.** Copy the whole `PSP/GAME/UCG054` folder. `PSP/SAVEDATA/UCGP00054GAME` is needed only if it has not been converted yet.

The optional 100% save is a separate download of ordinary files for slot 07 and the shared unlocks. Launch RC22 once before installing it, so that a native save is converted first. See its README.

## Русский

Начиная с RC22 прогресс снова хранится обычными файлами рядом с игрой, в `PSP/GAME/UCG054` (папке `EBOOT.PBP`): профили (`profile-0N.*`), общие открытия (`world-state.cfg.*`, `gifts.cfg.*`, `costume.cfg.*`, `endless*.cfg.*`, `editor-*.cfg.*`), настройки, рисунки и свои уровни. Так было в RC17/RC18. Системная утилита сохранений PSP для прогресса больше не используется.

**Обновление с RC18–RC21 (нативный сейв).** При первом запуске RC22 читает нативную запись `PSP/SAVEDATA/UCGP00054GAME` и записывает все её файлы в `PSP/GAME/UCG054`. Каждый файл пишется под временным именем, сверяется побайтно, ставится на место и сверяется ещё раз; только после этого создаётся `saves-loose082.flag`. Дальше нативная запись не читается и не пишется — она остаётся на карте резервной копией. Если перенос не удался, маркер не пишется, игра продолжает работать с нативным сейвом, как RC21, и повторит перенос при следующем запуске. Если нативной записи нет, прогрессом сразу считаются обычные файлы.

**Обновление с RC17 и раньше.** Переносить нечего: файлы в `PSP/GAME/UCG054` используются сразу.

**Обновление игры.** Распакуйте новый архив поверх `PSP/GAME/UCG054`. В архиве нет прогресса, настроек и `saves-loose082.flag`, они остаются.

**Возврат на RC18–RC21.** Эти версии читают только нативную запись, которую RC22 больше не обновляет: прогресс, набранный в RC22, там не появится. Перед сменой версии сохраните копию `PSP/GAME/UCG054`.

**Перенос на другую карту.** Скопируйте всю папку `PSP/GAME/UCG054`. `PSP/SAVEDATA/UCGP00054GAME` нужна, только если перенос ещё не выполнялся.

Необязательный сейв 100% — отдельная загрузка обычных файлов для слота 07 и общих открытий. Перед установкой один раз запустите RC22, чтобы нативный сейв успел перенестись. Подробности — в его README.
