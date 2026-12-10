# Бриф задачі

## Контекст
- **Зміна:** `real-ota-rollback` — після OTA новий образ стає валідним лише після першого кадру від сервера, інакше bootloader повертає попередню версію.
- **Репо і гілка:** `jaam_fusion` — гілка `claude/ota-rollback-a405f4` (поточний worktree).
- **Модель implementer:** Sonnet (усі рішення ухвалено в `design.md`).
- **Зачеплено протокол / OTA / auth?** так, OTA → security-reviewer обов'язковий. Протокол не змінюється.
- **Версії в полі, які не можна зламати:** fusion 5.0.x–5.1.3 і бети (оновлюються на цю версію й мають лишатися попереднім образом для відкату); фабричний флоу `tools/factory/factory_flash.py` + `test_mode`.

## Що прочитати перед початком
- `openspec/changes/real-ota-rollback/design.md`, `specs/ota-rollback/spec.md`
- `src/JaamFusion.cpp` — `onMessageCallback()` (~р. 1038, перевірка типу кадру ~р. 1062), `setup()` (~р. 3708, `initSettings()`)
- `test_mode/test_mode.cpp` — `writeNvsDefaults()` (~р. 337)
- `$PLATFORMIO_CORE_DIR/packages/framework-arduinoespressif32/cores/esp32/esp32-hal-misc.c` р. 204–239 — як `initArduino()` валідує образ

## Скоуп
**Робимо:**
1. `src/JaamFusion.cpp`: `#include <esp_ota_ops.h>`; глобальна `extern "C" bool verifyRollbackLater() { return true; }` з однорядковим коментарем «чому» (без `extern "C"` слабкий C-символ ядра не перевизначається).
2. `src/JaamFusion.cpp`: функція, що викликається в `setup()` одразу після `initSettings()`:
   - відкриває `Preferences` простору `ota`, читає й видаляє ключ `factory`, якщо він є (завжди, незалежно від стану образу);
   - якщо інший слот (`esp_ota_get_next_update_partition(NULL)`) у стані `ESP_OTA_IMG_INVALID` або `ESP_OTA_IMG_ABORTED` — лог `[OTA] Previous update was rolled back`;
   - якщо запущений слот у `ESP_OTA_IMG_PENDING_VERIFY`: при наявному `factory` — одразу валідує (`reason = "factory"`), інакше ставить `otaPendingVerify = true` і пише `[OTA] New image pending verify, waiting for server data`.
3. `src/JaamFusion.cpp`: у `onMessageCallback()` одразу після успішної перевірки типу кадру лише ставиться прапорець «кадр отримано»; у `loop()` одразу після `websocket.poll()` — `if (otaPendingVerify && <кадр отримано>)` валідувати (`reason = "server data"`). Валідація: `esp_ota_mark_app_valid_cancel_rollback()`, лог `[OTA] Image marked valid (<reason>): <esp_err_to_name(err)>`, `otaPendingVerify = false` лише за `ESP_OK`.
4. `test_mode/test_mode.cpp`: у `writeNvsDefaults()` записати `putInt("factory", 1)` в окремий простір `ota` (окремий `Preferences`), з коментарем, навіщо. Не в `storage`: туди без auth пише `/settings/restore`.
5. Записати розміри Flash/RAM до і після для `firmware`, `firmware_esp32s3`, `firmware_esp32c3`, `test_mode_jaam3` у звіт нижче. Розміри «до» вже виміряно: `/tmp/ota-rb/before-*.log`.
6. Коміти: один на логічний крок (прошивка; test_mode). Автор і комітер — `Vladyslav Heneraliuk <vladyslav.heneraliuk@gmail.com>` через `git -c user.name=... -c user.email=...`, без трейлерів співавторства й без згадок Claude Code.

**Не робимо (поза скоупом):**
- запобіжник за часом, зміну `WS_REBOOT_TIME` чи ребутів Wi-Fi;
- зміни `JaamFirmwareUpdate`, протоколу, розмітки, bootloader-а, `platformio.ini`;
- блокування повторного OTA на відкочену версію;
- push і PR.

## Критерії прийняття

| # | Критерій | Як перевірити | Хто |
|---|---|---|---|
| 1 | Три релізні env і `test_mode_jaam3` збираються без нових попереджень у змінених файлах | команди нижче, exit 0 | verifier |
| 2 | Flash кожного env зріс не більше ніж на 2 КБ проти «до» | порівняти рядки `Flash:` у `/tmp/ota-rb/before-*.log` і `after-*.log` | verifier |
| 3 | `verifyRollbackLater` перевизначено лише в релізі, повертає `true` і справді заміщує слабкий символ | `grep -rn verifyRollbackLater src test_mode` → один збіг у `src/JaamFusion.cpp`; `nm .pio/build/<env>/firmware.elf \| grep verifyRollbackLater` → `T verifyRollbackLater` (не `W`, не mangled) для трьох релізних env | verifier |
| 4 | `esp_ota_mark_app_valid_cancel_rollback` викликається лише з функції валідації, а та — лише з `loop()` після `websocket.poll()` (за прапорцем, який ставить `onMessageCallback` після перевірки типу) і зі стартової перевірки (гілка `factory`); `otaPendingVerify` скидається лише за `ESP_OK` | `grep -n "esp_ota_mark_app_valid_cancel_rollback\|otaPendingVerify" src/JaamFusion.cpp` + читання коду | verifier |
| 5 | Ключ `factory` у просторі `ota` видаляється на старті безумовно, test_mode пише його в простір `ota`, а не в `storage` | читання коду | verifier |
| 6 | Зламаний образ після OTA повертає попередню версію | кроки ручної перевірки, А | людина |
| 7 | Нормальний образ стає валідним після першого WS-з'єднання й лишається після ребута | кроки ручної перевірки, Б | людина |
| 8 | Без інтернету новий образ відкочується через `WS_REBOOT_TIME`, а старий працює | кроки ручної перевірки, В | людина |
| 9 | Пристрій із фабрики не відкочується на test_mode після вимкнення живлення | кроки ручної перевірки, Г | людина |

## Команди перевірки
```bash
export PATH=$HOME/.platformio/penv/bin:/opt/homebrew/bin:$PATH PLATFORMIO_CORE_DIR=/tmp/pio-fusion
for e in firmware firmware_esp32s3 firmware_esp32c3 test_mode_jaam3; do pio run -e $e > /tmp/ota-rb/after-$e.log 2>&1; echo "$e exit $?"; done
for e in firmware firmware_esp32s3 firmware_esp32c3 test_mode_jaam3; do echo "$e"; grep -E "^(RAM|Flash):" /tmp/ota-rb/before-$e.log /tmp/ota-rb/after-$e.log; done
grep -rn verifyRollbackLater src test_mode
grep -n "esp_ota_mark_app_valid_cancel_rollback\|otaPendingVerify\|\"ota\"\|\"factory\"" src/JaamFusion.cpp test_mode/test_mode.cpp
NM=$(ls $PLATFORMIO_CORE_DIR/packages/toolchain-xtensa-esp32/bin/*-nm | head -1)
for e in firmware firmware_esp32s3 firmware_esp32c3; do echo "$e: $($NM .pio/build/$e/firmware.elf | grep verifyRollbackLater)"; done
```

## Кроки ручної перевірки на платі (власник)

Підготовка: плата fusion (192.168.1.72), serial-монітор 115200. Базова версія — збірка з цієї гілки, прошита через serial (`pio run -e firmware -t upload`), щоб і попередній образ уже вмів писати рядок про відкат. Тестові образи публікуються на сервері оновлень у бета-каналі з версією, вищою за базову (наприклад, `5.1.4-b90`, `-b91`), канал плати — бета, оновлення запускається з веб-інтерфейсу.

**А. Зламаний образ відкочується**
1. Локально, не комітячи, додати `abort();` першим рядком `setup()`, `VERSION=5.1.4-b90`, зібрати й опублікувати в бета-каналі.
2. Оновити плату на `5.1.4-b90`.
3. Очікування: після OTA образ падає й перезавантажується; наступний старт — уже базова версія (`[INIT] Current firmware version` показує базову) і рядок `[OTA] Previous update was rolled back`. Мапа працює, дані надходять.

**Б. Нормальний образ стає валідним**
1. Опублікувати збірку цієї гілки без змін з `VERSION=5.1.4-b91` і оновити плату.
2. Очікування: на старті `[OTA] New image pending verify, waiting for server data`, після підключення до сервера один раз `[OTA] Image marked valid (server data): ESP_OK`.
3. Перезавантажити плату кнопкою або з веб-інтерфейсу: версія лишається `5.1.4-b91`, рядків `[OTA]` про очікування вже немає.

**В. Немає інтернету після OTA**
1. З базової версії запустити оновлення на `5.1.4-b91` і, щойно прогрес дійде до 100% («Перезавантаження..»), відрізати роутеру WAN (Wi-Fi лишається). Якщо сервер даних (`wshost`) і `update.jaam.net.ua` мають різні адреси, простіше заздалегідь заблокувати на роутері лише адресу сервера даних.
2. Очікування: новий образ стартує, `[OTA] New image pending verify…`, кадрів немає; приблизно через 7 хв (`WS_REBOOT_TIME`) — `WS_REBOOT_TIME exceeded, will reboot`, після ребута — базова версія і `[OTA] Previous update was rolled back`. Повернути WAN: базова версія підключається, оновлення можна повторити.

**Г. Фабричний флоу (за можливості, на станції)**
1. Прошити плату станцією (`tools/factory/factory_flash.py`) з `test_mode`, зібраним із цієї гілки, дочекатися `FT:OTA OK`.
2. У лозі першого старту релізу: `[OTA] Image marked valid (factory): ESP_OK`.
3. Вимкнути живлення без доступу до сервера, увімкнути: працює реліз, не TEST MODE.

## Відкриті питання (для Opus або власника)
- Немає.

## Звіт implementer (заповнює implementer)
- Коміти: `7b5fdd5` (прошивка, перша версія); `2f3c9af` (test_mode, перша версія); `0f32df7` — OTA rollback: extern C override, validate after frame is handled, key in ota namespace (повернення 1/3: пп. 1–4 зауважень).
- Критерії: 1 — зроблено (4 env exit 0, 0 попереджень); 2 — зроблено (приріст ≤ 544 Б); 3 — зроблено (`extern "C" bool verifyRollbackLater()` один збіг у `src/JaamFusion.cpp`); 4 — зроблено (mark_valid лише в `confirmOtaImage`; її викликають `initOtaRollback` (factory) і `loop()` після `websocket.poll()` за `otaPendingVerify && otaFrameReceived`; прапорець кадру ставить `onMessageCallback` після перевірки типу; `otaPendingVerify` скидається лише за `ESP_OK`); 5 — зроблено (`ota`/`factory` видаляється безумовно; test_mode пише в окремий `Preferences` `ota`); 6–9 ручні, не виконувались.
- nm (override працює, `T` замість `W`):
  - firmware: `401bc7a4 T verifyRollbackLater`
  - firmware_esp32s3: `420e90b8 T verifyRollbackLater`
  - firmware_esp32c3: `42010d18 T verifyRollbackLater`
- Вивід команд: `firmware exit 0`, `firmware_esp32s3 exit 0`, `firmware_esp32c3 exit 0`, `test_mode_jaam3 exit 0`.
- Розмір Flash до → після (RAM без змін):
  - firmware: 1562093 → 1562637 (+544)
  - firmware_esp32s3: 1509349 → 1509869 (+520)
  - firmware_esp32c3: 1558684 → 1559184 (+500)
  - test_mode_jaam3: 1096513 → 1096645 (+132)
- Повернення 2/3: у `loop()` `otaFrameReceived` скидається разом із викликом `confirmOtaImage` (повтор на наступному кадрі при помилці). Перезібрано `firmware`: exit 0, Flash 1562637 (без змін), `T verifyRollbackLater`.
- Не зроблено / ризики: `src/web_assets.h` після збірок повернено через `git checkout`. Якщо NVS недоступний, `isKey` дасть false, і фабричний образ чекатиме кадр від сервера (крайній випадок).

## Вердикт code-reviewer (заповнює code-reviewer)
ВЕРДИКТ: ПОТРІБНІ ЗМІНИ
Знахідки (від найважливішої):
- [critical] jaam_fusion/src/JaamFusion.cpp:1041 — `bool verifyRollbackLater()` у .cpp має C++-лінкування (`_Z19verifyRollbackLaterv`), а слабка функція в `esp32-hal-misc.c:207` — C-символ `verifyRollbackLater`; спільного `extern "C"`-оголошення в заголовках ядра немає. Перевизначення не підміняє слабку функцію: у `.pio/build/firmware/src/JaamFusion.cpp.o` є `T _Z19verifyRollbackLaterv`, а у `firmware.elf` усіх трьох env лише `W verifyRollbackLater` (esp32: `movi.n a2, 0; retw.n`, тобто `false`). Сценарій: OTA на образ, що падає в `setup()` (крок А) → `initArduino()` уже позначив його VALID до `setup()` → відкату немає, `initOtaRollback()` ніколи не бачить `PENDING_VERIFY`, увесь новий код мертвий. Критерій 3 (grep) цього не ловить. Зробити: `extern "C" bool verifyRollbackLater() { return true; }` і перевірити `nm firmware.elf | grep verifyRollbackLater` → `T`, не `W`, для firmware, firmware_esp32s3, firmware_esp32c3.
- [high] jaam_fusion/src/JaamFusion.cpp:1107 — образ валідується до розбору кадру, а не після. Сценарій (після виправлення першої знахідки): новий образ має помилку в розборі `TYPE_ALERTS_BATCH`, що дає паніку → перший кадр проходить перевірку типу, `esp_ota_mark_app_valid_cancel_rollback()` → паніка в розборі → після ребуту образ уже VALID і падає на кожному кадрі: нескінченний цикл перезавантажень без відкату, потрібна ручна перепрошивка. Саме від цього, за design.md (розд. 1, «розбирає дані»), мав захищати вибір кадру. Зробити: у колбеці лише ставити прапорець «кадр отримано», а `confirmOtaImage()` викликати в `loop()` після `websocket.poll()` (JaamFusion.cpp:3888), тобто коли колбек повернувся без паніки. Це ті самі кілька рядків.
- [low] jaam_fusion/src/JaamFusion.cpp:1046 — `confirmOtaImage()` скидає `otaPendingVerify` навіть тоді, коли `esp_ota_mark_app_valid_cancel_rollback()` повернула помилку. Сценарій: збій запису otadata → робочий образ відкотиться на наступному ребуті. Буває рідко, у лозі видно; можна скидати прапорець лише за `ESP_OK`.
- [low] інформаційно: поки образ у `PENDING_VERIFY`, `esp_ota_begin()` в IDF 4.4 повертає `ESP_ERR_OTA_ROLLBACK_INVALID_STATE`, тож оновлення, запущене з вебу чи API (JaamWeb.cpp:654, JaamApi.cpp:484) до першого кадру, впаде з помилкою HTTPUpdate. Вікно коротке, а `WS_REBOOT_TIME` однаково поверне попередній образ. Варто згадати в design.md, коду це не потребує.
Перевірено без зауважень: фабричний флоу (станція пише `boot_app0` в otadata, test_mode в app0 з станом UNDEFINED, OTA у app1 → NEW → PENDING_VERIFY, `writeNvsDefaults()` перед OTA, простір `factory` окремий від `storage`); `initSettings()` не чистить `storage` на старті (`resetToDefaults()` викликає лише користувач); діагностика відкату через стан іншого слота коректна; ребути WS_REBOOT_TIME і JaamWifi до валідації дають відкат, як і задумано. Зайвого коду немає.
Спрощення (необов'язкові): —
Передати: security-reviewer (OTA; вже працює паралельно)

## Вердикт verifier (заповнює verifier)
ВЕРДИКТ: ПОВЕРНУТО (спроба 2/3) — один дефект у шляху помилки (нижче); критерії 1–5 виконані, виправлення мінімальне.
Критерії:
- [x] 1 — 4 збірки (firmware, s3, c3, test_mode_jaam3) exit 0 (/tmp/ota-rb/verify-*.log), `grep -ci warning` = 0 у кожному.
- [x] 2 — Flash проти before: firmware +544, s3 +520, c3 +500, test_mode_jaam3 +132 Б (усі <= 2 КБ). RAM: firmware +8 Б, s3 +8 Б, c3 і test_mode без змін.
- [x] 3 — `grep -rn verifyRollbackLater src test_mode` -> один збіг (JaamFusion.cpp, `extern "C"`, `return true`). nm firmware.elf: firmware `401bc7a4 T`, s3 `420e90b8 T`, c3 `42010d18 T` (riscv32 nm); не `W`, не mangled.
- [x] 4 — `esp_ota_mark_app_valid_cancel_rollback` лише в `confirmOtaImage`; її викликають `initOtaRollback` (factory) і `loop()` після `websocket.poll()` за `otaPendingVerify && otaFrameReceived`; `otaFrameReceived = true` ставить `onMessageCallback` після перевірки len і типу; `otaPendingVerify = false` лише за `ESP_OK`.
- [x] 5 — `ota`/`factory`: `isKey` + `remove` на старті безумовно (до перевірки стану образу); test_mode пише `putInt("factory",1)` у окремий `Preferences("ota")`, не в `storage`.
- [?] 6–9 — потрібна людина.
Дефект (суперечить spec, вимога «спроба повториться на наступному кадрі»): `otaFrameReceived` ніколи не скидається. Якщо `esp_ota_mark_app_valid_cancel_rollback()` повертає помилку, `otaPendingVerify` лишається true, `otaFrameReceived` лишається true, тож `confirmOtaImage` викликається на кожній ітерації `loop()` (не на наступному кадрі) і щоразу пише `[OTA] Image marked valid (server data): <err>` — спам у лозі й зайві записи/спроби в otadata у щільному циклі. Виправлення: скидати `otaFrameReceived = false` у `loop()` перед/після виклику `confirmOtaImage` (або на початку `confirmOtaImage`); тоді повтор буде на наступному кадрі, як у spec. Альтернатива: змінити spec на «повтор на кожній ітерації», але це гірше через спам.
Автор і трейлери: усі коміти ed9d9d9..67fcd10 — Vladyslav Heneraliuk <vladyslav.heneraliuk@gmail.com>, без Co-Authored-By/Claude (перевірено попередньою спробою; нові 0f32df7 і 67fcd10 перевіряти в code-reviewer не потрібно, але діф змін обмежений src/JaamFusion.cpp, test_mode/test_mode.cpp, openspec).
Поза скоупом: немає; web_assets.h повернуто. Протокол не зачеплено.
Для людини на стенді: кроки А–Г з брифу (особливо А з abort() у setup(), В без інтернету, Г фабрика).
