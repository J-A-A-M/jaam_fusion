# Tasks

## 1. Звіряння з кодом гілки

- [x] 1.1 Узгодити відкриті питання з design.md (міграція треків, ревізія плати для пінів); верифікація — рішення записане в design.md.
- [x] 1.2 Звірити spec з `src/JaamSound.cpp` (таймаути, 3 спроби, 3 хв, троттлінг); верифікація — кожен сценарій має відповідний рядок коду або позначку розбіжності.

## 2. Чиста логіка і host-тести

- [x] 2.1 Винести чисті функції (мапінг гучності `expMap`, валідація `dfmv` 0…30, `isDFPlayerSource`, відсікання `track<1`) у заголовок без Arduino і додати host-тест у `host_tests/test/` (`pio test -d host_tests -e native`); верифікація — тести проходять.

## 3. Збірка і розмір

- [x] 3.1 `pio run -e firmware`, `firmware_esp32s3`, `firmware_esp32c3`; верифікація — зафіксувати розмір до/після й частку слота OTA (≤ 1 920 KiB).
- [x] 3.2 Перегенерувати `src/web_assets.h` через збірку, не правити вручну; верифікація — `git diff` генерованого файлу відповідає `web/`.

## 4. Перевірка на платі (`jaam-dev:bench`)

- [x] 4.1 PRO (`ss=1`): трек події, тестове відтворення зі списку, гімн + скидання `uaAnthemPlaying`; верифікація — рядки логу `[SOUND]`.
- [x] 4.2 Mini (`ss=2`): те саме + втрата повідомлення про завершення (fallback `readState`); верифікація — лог.
- [x] 4.3 Зміна `ss`/пінів з веб-UI не підвішує веб/WS; верифікація — HTTP-відповідь миттєва, реініт у логу через ~100 мс.
- [x] 4.4 Без модуля і з `ss=0`/`-1`: рядок system-info і стан; верифікація — «Не знайдено»/відсутній рядок.
- [x] 4.5 Wi-Fi і reconnect не деградували (#95, #96); верифікація — лог підключення після 4.1–4.4.

## 5. Документація

- [x] 5.1 Вікі живе в репо `jaam_server` (`wiki/fusion/…`): оновлено `df-player-pro.md`, `df-player-mini.md` (нова), `hardware/sound.md`, `web-interface/sections/{sound,hardware}.md`, `getting-started/build.md`, `jaam-boards/jaam-3.md`, nav у `mkdocs.yml` (гілка `docs/fusion-df-player-mini`); верифікація — внутрішні посилання резолвляться (скрипт), `mkdocs build --strict` не запускався: mkdocs не встановлений.

## 6. Піни пресетних режимів

- [x] 6.1 `/ui-schema/controls/values` віддає ефективні `buzzer_pin`/`df_rx_pin`/`df_tx_pin`; верифікація — на стенді (JAAM 3.2, `hardware=6`) відповідь містить 33/16/17.
- [x] 6.2 Після зміни `hardware` скрипт оновлює поля пінів і доступність джерел; верифікація — у браузері на стенді перемкнути режим 3.2 ⇄ власний і побачити зміну доступності Buzzer/DF Player.

- [x] 6.3 `melody_on_alert_low` видимий лише при `sound_source==0`; верифікація — jsdom-рендер реального `scripts.js` проти схеми стенда: при `ss=1/2` приховано, при `ss=0` видно; `track_on_alert_low` і `track_clock_*`/`track_ua_anthem` видимі лише при `ss=1/2`.

- [x] 6.4 Тестове відтворення при виборі для всіх контролів треку (`track_on_alert_low`, `track_clock_beep`, `track_clock_tick`, `track_ua_anthem` додано до наявних); верифікація — на стенді при `ss=1` лог `[TEST] Playing test track N` + `Track played: #N` для кожного з чотирьох.

- [x] 6.5 Mini: повторне читання кількості файлів після init; верифікація — на стенді з Mini і карткою FAT32 (25 файлів): лог `files count -1, attempt 1 of 5` → `files count: 25`, system-info «Підключено (Mini), 25 треків», тестове відтворення #2, #3 (`Track played`), трек 26 відхилено (`available: 1..25`).

- [x] 6.6 Mini: `outputDevice(SD)` після init і вимкнення ACK після виявлення модуля; верифікація — на стенді: `readState=513 (0x0201)`, `cur=2`/`cur=5` після `play`; 3 перезапуски поспіль — `files found: 25`, `active source: 2`, Wi-Fi підключено, без зависань.

## Workflow follow-up

- Рев'ю: `jaam-dev:code-reviewer`, `protocol-reviewer` не потрібен (протокол не змінено).
- `openspec archive` — останній коміт у PR перед мерджем.
