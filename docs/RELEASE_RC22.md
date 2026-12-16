# Uncanny Cat Golf PSP · RC22

## English

### Changes

- **Saves are ordinary files again**, in `PSP/GAME/UCG054`, as in RC17/RC18. If you played RC18–RC21, the first launch converts your native save `PSP/SAVEDATA/UCGP00054GAME` into these files once and then leaves it untouched as a backup.
- **Russian translation** now follows the RU Lang Pack mod by chekoopa, Dymkar and shurik_.
- **The game sets 333 MHz itself.** Earlier builds kept the firmware default, often 222 MHz, which made heavy levels much slower.
- **6-08 no longer stutters on the beat:** 25.2 → 27.0 fps on PSP-3000, frames over 50 ms 13 → 1 in 300 frames (about 11 s).
- No freeze as the ball drops into the hole. Fixed the Summer Villa menu button showing garbage after a won hole; smoother title intro.
- Faster chapter 6 animations, fewer memory-card reads, TV video prepared ahead, cheaper drawing. Content, visuals, physics and English/Russian are unchanged.

### Downloads

- **EBOOT**: extract the archive to the memory card root. When updating, extract over the old `PSP/GAME/UCG054`; your progress files stay.
- **100% save**: optional, separate. Launch RC22 once first, back up `PSP/GAME/UCG054`, then copy it over. It uses profile slot 07 and replaces shared unlocks.

The level editor is still very slow on PSP. Heavy chapter 6 levels are still below 30 fps. Details: [changelog](https://github.com/SandstoneDev/UncannyCatGolf-psp/blob/v1.0.3b-psp.085-rc22/CHANGELOG.md), [saves](https://github.com/SandstoneDev/UncannyCatGolf-psp/blob/v1.0.3b-psp.085-rc22/docs/SAVES.md), [validation](https://github.com/SandstoneDev/UncannyCatGolf-psp/blob/v1.0.3b-psp.085-rc22/docs/RC22_AUDIT.md).

## По-русски

### Изменения

- **Сейвы снова обычные файлы** в `PSP/GAME/UCG054`, как в RC17/RC18. Если вы играли в RC18–RC21, первый запуск один раз переносит нативный сейв `PSP/SAVEDATA/UCGP00054GAME` в эти файлы и дальше его не трогает — он остаётся резервной копией.
- **Русский перевод** теперь соответствует моду RU Lang Pack от chekoopa, Dymkar и shurik_.
- **Игра сама ставит 333 МГц.** Прежние версии оставляли частоту прошивки, часто 222 МГц, и тяжёлые уровни шли заметно медленнее.
- **6-08 больше не дёргается в такт:** 25,2 → 27,0 кадра в секунду на PSP-3000, кадров длиннее 50 мс 13 → 1 за 300 кадров (около 11 с).
- Нет замирания, когда мяч падает в лунку. Исправлена кнопка «Летняя дача», которая после выигранной лунки показывала мусор; заставка идёт плавнее.
- Быстрее анимации главы 6, меньше чтений с карты, видео на TV готовится заранее, отрисовка дешевле. Контент, изображение, физика и английский/русский не менялись.

### Загрузки

- **EBOOT**: распаковать архив в корень карты памяти. При обновлении распаковать поверх старой `PSP/GAME/UCG054`; файлы прогресса останутся.
- **Сейв 100%**: необязательный, отдельно. Сначала один раз запустите RC22, сохраните копию `PSP/GAME/UCG054`, затем скопируйте бонус. Он занимает слот профиля 07 и заменяет общие открытия.

Редактор уровней на PSP по-прежнему очень медленный. Тяжёлые уровни главы 6 пока ниже 30 кадров в секунду. Подробнее: [изменения](https://github.com/SandstoneDev/UncannyCatGolf-psp/blob/v1.0.3b-psp.085-rc22/CHANGELOG.ru.md), [сейвы](https://github.com/SandstoneDev/UncannyCatGolf-psp/blob/v1.0.3b-psp.085-rc22/docs/SAVES.md), [проверки](https://github.com/SandstoneDev/UncannyCatGolf-psp/blob/v1.0.3b-psp.085-rc22/docs/RC22_AUDIT.md).
