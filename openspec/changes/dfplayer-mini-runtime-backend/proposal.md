# Proposal

## Why

Гілка `feature/dfplayer-full-support` (відносно `develop`) додає підтримку DF Player Mini поряд із DF Player PRO і перемикає бекенд у рантаймі. Зміна поведінки (джерело звуку, адресація треків, нові налаштування, розкладка пінів) має бути зафіксована в OpenSpec до мерджу (CLAUDE.md: «кожна зміна поведінки → `openspec/changes/<id>/`»).

## What Changes

- Джерело звуку `ss`: `-1` вимкнено, `0` Buzzer, `1` DF Player PRO, `2` DF Player Mini. Компіляційний прапорець `DFPLAYER_PRO_ENABLED` → `DFPLAYER_ENABLED`; нова залежність `dfrobot/DFRobotDFPlayerMini@^1.0.6`.
- Ініціалізується лише обраний бекенд (без fallback на інший). Реініціалізація при зміні `ss`, `DF_RX_PIN`, `DF_TX_PIN` відкладається через `async.setTimeout`, бо блокує: Mini відсутній — до ~9 с, Mini без картки — ще до ~5 с на читання кількості файлів (весь цей час `loop()`, веб і WS не обслуговуються).
- **BREAKING (налаштування в NVS)**: треки адресуються номером файлу на носії (1…N), а не шляхом `/NN.mp3` і не індексом таблиці `TRACKS`. Усі `TRACK_ON_*` мають дефолт `1`; `0` не відтворюється. Збережені старі значення (напр. `18`, `23`) тепер означають номер файлу.
- Нові налаштування: `dfmv` (`DF_MAX_VOLUME`, 0…30, дефолт 15; валідація на діапазон), `tcb`/`tct`/`tua` (треки годинника, тіку, гімну; дефолти 1/2/3). Нові web-параметри `df_max_volume`, `track_on_*`, `track_clock_*`, `track_ua_anthem`.
- Тестове відтворення треку з веб-UI (`requestPlayTestTrack`) замість заглушки.
- **BREAKING (апаратне)**: `DF_RX_PIN_JAAM` 17→16, `DF_TX_PIN_JAAM` 16→17 (дефолтні піни JAAM).
- Buzzer більше не грає при `ss=2` (раніше «Any»); `playMelody` вимагає лише підключеного buzzer.
- `saveInt()` не викликає callback і не пише в NVS, якщо значення не змінилось (стосується всіх int-налаштувань).
- Веб-UI: список «Трек N» (1…`dfTotalFiles`), опції джерела звуку блокуються без відповідних пінів (з автоскиданням на `-1`), поле `df_max_volume` з попередженням про струм, рядок «DF Player» у system-info, поля «Мелодія» (включно з `melody_on_alert_low`) видимі лише для `sound_source==0`.
- Пресетні режими (JAAM 3.0/3.2/3.2R): UI отримує ефективні піни режиму (buzzer 33, DF 16/17) замість збережених `-1`, тож джерело звуку не блокується; після зміни `hardware` значення оновлюються без перезавантаження.
- Документація — у парному PR `jaam_server#96` (`wiki/fusion/hardware/sound/df-player-mini.md`, гілка `docs/fusion-df-player-mini`); `src/web_assets.h` перегенеровано.

## Capabilities

### New Capabilities
- `dfplayer-sound`: вибір і ініціалізація DF Player PRO/Mini, адресація треків за номером, стеля гучності, відображення стану.

### Modified Capabilities

## Impact

- Код: `src/JaamSound.{h,cpp}`, `src/JaamFusion.cpp`, `src/JaamConfig.{h,cpp}`, `src/JaamSettings.cpp`, `src/JaamHardware.h`, `src/JaamWeb.cpp`, `src/JaamUtils.h`, `web/controls.json`, `web/scripts.js`, `platformio.ini`.
- Протокол сервера, OTA, таблиця розділів: не зачеплені. Локальний API (`JaamApi`, контракт із `jaam_ha`): не змінюється.
- Розмір прошивки esp32dev (~80% OTA-слота): нова бібліотека збільшує образ, потрібен замір до/після.
- Поза межами: підтримка одночасно двох модулів, імена треків, перенесення старих значень треків (міграція NVS).
