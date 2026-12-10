# CLAUDE.md — jaam_fusion

Прошивка LED-мапи тривог JAAM 5.x. Arduino на PlatformIO (`espressif32@6.13.0`), плати esp32dev (основна), ESP32-S3, ESP32-C3.
Один кооперативний цикл на `J-A-A-M/ArduinoAsync` (`setInterval` у `setup()`), власних FreeRTOS-задач немає.

## Команди

```bash
export PLATFORMIO_CORE_DIR=~/.pio-fusion       # окремо від jaam_touch: там pioarduino, тут espressif32@6.13.0
pio run -e firmware                            # основна збірка (esp32dev)
pio run -e firmware_esp32s3 && pio run -e firmware_esp32c3   # якщо змінено спільний або платформний код
pip install pytest -r tools/factory/requirements.txt
python3 -m pytest tests/test_ws_backoff.py tools/factory -q   # host-тести, як у CI (build.yml); потрібен g++
```

- Прошивка esp32dev займає ~80% слоту OTA (`min_spiffs`, 1 920 KiB; `JAAM_5.1.3.bin` — 1 532 KiB).
  Чому: OTA образу, що не влазить у слот, на полі не пройде.
- Інші env у `platformio.ini` (`test_mode*`, `test_animation`, `test_min_of_silence`, `telnet`) — тестові й заводські, не релізні.
- `tests/test_web_auth.py` потребує живого пристрою (`--ip`). Не запускай його проти чужих IP.
- Плата: skill `jaam-dev:bench`. Заливка dev-збірки й монітор дозволені; стирання flash питає підтвердження; заводська станція (`tools/factory/factory_flash.py`) — лише людина.

## Структура

- `src/JaamFusion.cpp` — уся бізнес-логіка, протокол і стан тривог на глобальних змінних; це hotspot №1. Нові протокольні або чисті функції виноси в окремі заголовки без залежностей від Arduino (як `JaamBackoff.h` + `tests/test_ws_backoff.cpp`) і покривай host-тестом.
  Чому: інакше зміну можна перевірити лише компіляцією.
- `src/Jaam*.{h,cpp}` — обгортки периферії (Led, Display, Sound, Wifi, Web, Api, Settings, FirmwareUpdate).
- **Генеровані** перед кожною збіркою (`tools/pre_build.py`), не правити руками:
  - `src/web_assets.h` — з `web/` (`tools/compress_assets.py`);
  - `src/JaamConfig_Generated.h` — з `data/region_maps.json` (`tools/convert_region_map.py`).
- Feature-прапорці — compile-time `-D *_ENABLED` у `platformio.ini`. Версію (`-D VERSION`) переписує release-workflow; не змінюй її вручну.

## Протокол із сервером

- `ws://ws.jaam.net.ua:80/data_fusion_v1`. Handshake — текстові кадри `chip_id:`, `firmware:<ver>_<id>`, `user_info:{json}`; дані — бінарні кадри `0xA1`–`0xA7`.
- Контракт — `protocol.md` у приватному репо `J-A-A-M/jaam_protocol`; сервер — власник протоколу. Прошивка не вводить нових опкодів чи полів без парної OpenSpec-зміни в `jaam_server`.
- Правила, що вже ламались:
  - Initial `0xA1` містить **лише активні регіони**: заміняй стан, а не мерджи.
    Чому: застарілі тривоги після тихого перепідключення (#104).
  - Хеші в `0xA1` лише порівнюються; не «виправляй» порядок байтів без зміни на сервері.
  - Некоректна довжина кадру, зокрема порожнє тіло, → перепідключення. Сервер може надіслати порожній `0xA3`–`0xA5`; порожнього `0xA1` не шле: «тривог немає» = відсутність `0xA1`.
- Локальний API (WebSocket, JSON, без auth, вимкнений за замовчуванням — `apie`; порт `apip`, за замовчуванням 81, не 80; `src/JaamApi.cpp`) — це контракт із `jaam_ha`. Зміна типу чи поля повідомлення = парний PR у `jaam_ha`.

## OTA і релізи

- OTA: `https://update.jaam.net.ua/[s3/|c3/]<тег>` (Cloudflare Worker `jaam-fusion-proxy` → GitHub Releases, без кешу), `setInsecure()`, без підпису.
  Зараз новий образ стає валідним у ядрі Arduino ще до `setup()` (явного `esp_ota_mark_app_valid*` у `src/` немає), тож образ, що завантажився, але не працює, не відкотиться.
  Не вмикай rollback і не додавай `esp_ota_mark_app_valid*` поза окремою OpenSpec-зміною: непродумана позначка дає цикл відкатів або «цеглу» на наступній OTA.
  Зміна формату URL чи імен bin у релізі = зміна Worker (код поки лише в дашборді Cloudflare) і флешера (`jaam_server/flasher/src/fusion-parts.js`).
  Будь-яка зміна `JaamFirmwareUpdate.cpp` чи таблиці розділів — security-reviewer + перевірка на платі.
- Реліз: `beta_release.yml` / `release.yml` запускає лише людина. **Опублікований реліз одразу стає OTA для поля.**
- Release notes генерує Gemini в CI; `CHANGELOG.md` вручну не ведемо (`db4c015`).

## Як звітувати

Збірка (env + розмір прошивки до і після), host-тести і що перевірено на платі: дія, очікуваний результат, рядок логу.
Чому: регресії Wi-Fi та OTA (#95, #96) видно лише на залізі.

## OpenSpec

Кожна зміна поведінки → `openspec/changes/<id>/`; `openspec archive` — останній коміт у PR перед мерджем.
