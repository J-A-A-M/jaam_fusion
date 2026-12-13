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
- [x] `src/JaamFusion.cpp`: `#include <esp_ota_ops.h>`; глобальна `extern "C" bool verifyRollbackLater() { return true; }` з однорядковим коментарем «чому» (без `extern "C"` слабкий C-символ ядра не перевизначається).
- [x] `src/JaamFusion.cpp`: функція, що викликається в `setup()` одразу після `initSettings()`:
   - відкриває `Preferences` простору `ota`, читає й видаляє ключ `factory`, якщо він є (завжди, незалежно від стану образу);
   - якщо інший слот (`esp_ota_get_next_update_partition(NULL)`) у стані `ESP_OTA_IMG_INVALID` або `ESP_OTA_IMG_ABORTED` — лог `[OTA] Previous update was rolled back`;
   - якщо запущений слот у `ESP_OTA_IMG_PENDING_VERIFY`: при наявному `factory` — одразу валідує (`reason = "factory"`), інакше ставить `otaPendingVerify = true` і пише `[OTA] New image pending verify, waiting for server data`.
- [x] `src/JaamFusion.cpp`: у `onMessageCallback()` одразу після успішної перевірки типу кадру лише ставиться прапорець «кадр отримано»; у `loop()` одразу після `websocket.poll()` — `if (otaPendingVerify && <кадр отримано>)` валідувати (`reason = "server data"`). Валідація: `esp_ota_mark_app_valid_cancel_rollback()`, лог `[OTA] Image marked valid (<reason>): <esp_err_to_name(err)>`, `otaPendingVerify = false` лише за `ESP_OK`.
- [x] `test_mode/test_mode.cpp`: у `writeNvsDefaults()` записати `putInt("factory", 1)` в окремий простір `ota` (окремий `Preferences`), з коментарем, навіщо. Не в `storage`: туди без auth пише `/settings/restore`.
- [x] Записати розміри Flash/RAM до і після для `firmware`, `firmware_esp32s3`, `firmware_esp32c3`, `test_mode_jaam3` у звіт нижче. Розміри «до» вже виміряно: `/tmp/ota-rb/before-*.log`.
- [x] Коміти: один на логічний крок (прошивка; test_mode). Автор і комітер — `Vladyslav Heneraliuk <vladyslav.heneraliuk@gmail.com>` через `git -c user.name=... -c user.email=...`, без трейлерів співавторства й без згадок Claude Code.

**Не робимо (поза скоупом):**
- валідацію за самим аптаймом без кадрів сервера, зміну `WS_REBOOT_TIME` чи ребутів Wi-Fi (затримка 30 с після першого кадру — не запобіжник, див. design §1);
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
2. Очікування: на старті `[OTA] New image pending verify, waiting for server data`; `[OTA] Image marked valid` не з'являється, доки не минуло 30 с (`OTA_VERIFY_DELAY_MS`) після першого кадру сервера, а після цього — рівно один раз `[OTA] Image marked valid (server data): ESP_OK`. Якщо валідація настала одразу після першого кадру, тест не пройдено.
3. Перезавантажити плату кнопкою або з веб-інтерфейсу: версія лишається `5.1.4-b91`, рядків `[OTA]` про очікування вже немає.

**В. Немає інтернету після OTA**
1. З базової версії запустити оновлення на `5.1.4-b91` і, щойно прогрес дійде до 100% («Перезавантаження..»), відрізати роутеру WAN (Wi-Fi лишається). Якщо сервер даних (`wshost`) і `update.jaam.net.ua` мають різні адреси, простіше заздалегідь заблокувати на роутері лише адресу сервера даних.
2. Очікування: новий образ стартує, `[OTA] New image pending verify…`, кадрів немає; приблизно через 7 хв (`WS_REBOOT_TIME`) — `WS_REBOOT_TIME exceeded, will reboot`, після ребута — базова версія і `[OTA] Previous update was rolled back`. Повернути WAN: базова версія підключається, оновлення можна повторити.

**Г. Фабричний флоу (за можливості, на станції)**
1. Прошити плату станцією (`tools/factory/factory_flash.py`) з `test_mode`, зібраним із цієї гілки, дочекатися `FT:OTA OK`.
2. У лозі першого старту релізу: `[OTA] Image marked valid (factory): ESP_OK`.
3. Вимкнути живлення без доступу до сервера, увімкнути: працює реліз, не TEST MODE.

## Повернення після рев'ю PR #109 (зміни після bench А–Г)
- Валідація не одразу після першого кадру, а через `OTA_VERIFY_DELAY_MS` (30 с); `initOtaRollback()` — першим у `setup()`, ключ видаляється після валідації; `otaFail()` у test_mode видаляє `ota/factory`; `requestFirmwareUpdate()` відмовляє, поки образ не валідований (`Update` не викликає `esp_ota_begin()`); у design/spec виправлено формулювання; додано розділ про порядок розгортання фабрики.
- Автотестів на цю зміну немає й не буде: логіка складається з викликів `esp_ota_*` та прапорців, юніт без заміни ESP-IDF не пишеться; покриття — ручні перевірки А–Г.
- Розмір c3: +500 у звіті implementer і +506 у вердикті verifier — актуальним вважати вимір CI/verifier; після цього повернення розміри треба виміряти заново.
- Повторний bench на поточному коді (b2a4199, JAAM 2.1, локальний фейковий сервер, 2026-12-13): **Б пройдено** — `[OTA] New image pending verify` (109.0 с), перший кадр сервера (124.6 с), `[OTA] Image marked valid (server data): ESP_OK` (154.7 с, рівно +30 с, раніше не було). **Г пройдено** — `FT:OTA OK`, `FT:CLEANUP OK`, `[OTA] Image marked valid (factory): ESP_OK`, `5.1.4-b91`; після ребута (таймаут порталу і скидання через serial) версія лишилась `5.1.4-b91`, без `pending` і `rolled back`.
- Не повторювалось на поточному коді: А (образ з `abort()`; код до першого кадру не змінювався), В, відкат ребутом у межах 30 с після першого кадру, відмова `[OTA] Update refused…` у перші ~30 с, Г зі справжньою станцією та вимкненням живлення одразу після `FT:OTA OK` (була плата JAAM 2.1 без станції, перезапуск через serial, а не живлення).

## Перевірка на стенді (власник, до мерджу)
- [x] А. Зламаний образ (`abort()` у `setup()`) після OTA повертає попередню версію
- [x] Б. Нормальний образ пише `[OTA] Image marked valid (server data): ESP_OK` і лишається після ребута
- [x] В. Без інтернету після OTA — відкат через `WS_REBOOT_TIME`
- [x] Г. Фабричний флоу: `[OTA] Image marked valid (factory)`, після вимкнення живлення не TEST MODE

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
ВЕРДИКТ: МОЖНА МЕРДЖИТИ (повторне рев'ю, 0f32df7 + 5385997)
Знахідки першого рев'ю (1d07ece):
- [critical] перевизначення `verifyRollbackLater` не лінкувалось — закрито: `extern "C"` (JaamFusion.cpp:1041); у свіжих `firmware.elf` firmware, firmware_esp32s3 і firmware_esp32c3 символ `T verifyRollbackLater`, слабкого `W` більше немає.
- [high] образ валідувався до розбору кадру — закрито: у колбеку лише `otaFrameReceived = true` (:1108), `confirmOtaImage()` викликається в `loop()` після повернення з `websocket.poll()` (:3889–3893). Кадр, що дає паніку під час розбору, до валідації не доходить, тож образ відкочується.
- [low] прапорець скидався навіть при помилці — закрито: `otaPendingVerify = false` лише за `ESP_OK` (:1048), а `otaFrameReceived` скидається перед викликом, тож спроба повториться на наступному кадрі, без циклу в кожному `loop()`.
- [low] блокування `esp_ota_begin` у PENDING_VERIFY — задокументовано в design.md (Ризики).
Нові знахідки: немає. Перенесення ключа в простір `ota` / `factory` правильне: простір більше ніде не використовується (grep src, test_mode), не перетинається ні зі `storage` (restore/resetToDefaults), ні з простором станції `factory`, який test_mode стирає після OTA. Ключ видаляється на старті, як і раніше.
Спрощення (необов'язкові): —
Передати: security-reviewer (OTA; переміщення ключа — його знахідка)

## Вердикт verifier (заповнює verifier)
ВЕРДИКТ: ПРИЙНЯТО (спроба 3/3; критерії 1–5; 6–9 потребують людини на стенді)
Критерії:
- [x] 1 — 4 збірки (firmware, s3, c3, test_mode_jaam3) exit 0 (/tmp/ota-rb/verify-*.log), `grep -ci warning` = 0.
- [x] 2 — Flash проти before: firmware +544, s3 +520, c3 +506, test_mode_jaam3 +132 Б (усі <= 2 КБ). RAM: firmware +8, s3 +8, c3 і test_mode без змін.
- [x] 3 — один збіг `src/JaamFusion.cpp:1041` (`extern "C"`, `return true`); nm firmware.elf: firmware `401bc7a4 T`, s3 `420e90b8 T`, c3 `42010d18 T` (riscv32 nm).
- [x] 4 — mark_valid лише в `confirmOtaImage` (:1047); виклики: :1070 (factory, старт) і :3892 (`loop()` після `websocket.poll()`, за `otaPendingVerify && otaFrameReceived`); прапорець ставить `onMessageCallback` (:1108) після перевірки len/типу; `otaPendingVerify = false` лише за ESP_OK (:1048).
- [x] 5 — `ota`/`factory`: isKey+remove безумовно на старті (:1056–1058); test_mode.cpp:341–342 пише в окремий `Preferences("ota")`, не в `storage`.
- [?] 6–9 — потрібна людина.
Дефект попередньої спроби закрито (5385997): `otaFrameReceived = false` скидається в `loop()` перед `confirmOtaImage` (:3891), тож за помилки mark_valid повтор буде на наступному кадрі, а не щоітерації, лог не спамиться; відповідає spec. Інших змін у коді немає (5385997 торкається лише JaamFusion.cpp і tasks.md).
Автор: усі коміти a89aa0a..HEAD — Vladyslav Heneraliuk <vladyslav.heneraliuk@gmail.com>, без Co-Authored-By і згадок Claude. web_assets.h повернуто. Протокол не зачеплено.
Для людини на стенді: кроки А–Г з брифу (А з abort() у setup(), В без інтернету, Г фабричний флоу).

## Вердикт security-reviewer
ВЕРДИКТ: ОК (повторне рев'ю, HEAD 5385997)
- Перше рев'ю: Low — `/settings/restore` (без auth за замовчуванням) пише довільні ключі в NVS `storage`, тож ключ `otafactory` там дозволяв із LAN вимкнути відкат для наступного OTA. Закрито в 0f32df7: ключ перенесено в окремий простір `ota`/`factory`; усі шляхи запису налаштувань (`JaamSettings`, веб, API порту 81) жорстко прив'язані до `storage`, інші записи NVS — лише `wifi_nets` з фіксованими ключами.
- Info: валідація після повернення обробника першого кадру відомого типу, не після успішного розбору тіла — сервер або MITM на `ws://` може провалідувати зламаний образ, але наслідок не гірший за базу (без відкату); шкідливий образ і так може провалідувати себе сам. Посилення — рішення власника.
- Info: примусовий відкат повертає лише версію, що працювала до OTA; downgrade нижче неї неможливий; `esp_ota_mark_app_invalid_rollback_and_reboot` не викликається.
- Info: нові лог-рядки секретів не містять.
- Поза зміною (рішення власника): `update_firmware` на порту 81 без auth + `setInsecure()` + відсутність підпису образу; `restoreSettingsBackup()` пише довільні ключі в `storage` і логує їхні значення.

## Вердикт code-reviewer (коміт b2a4199, перевірка запису `ota/factory` у test_mode)
ВЕРДИКТ: МОЖНА МЕРДЖИТИ
- critical/high/medium немає. `putInt(...) > 0` коректна (0 при збої set/commit); `end()` завжди; `otaFail()` прибирає частковий ключ; OTA не стартує без маркера; станція обробляє `FT:OTA ERROR nvs_factory_key` як довільну причину.
- Low: записи в `storage` у test_mode не перевіряються (існувало до коміту); тесту на нову гілку немає (для test_mode немає unit-інфраструктури).
