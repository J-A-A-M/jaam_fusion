# ota-rollback Specification

## Purpose
Визначає, коли новий образ прошивки після OTA вважається робочим, щоб bootloader міг повернути попередній образ, якщо новий не запрацював.

## Requirements

### Requirement: New OTA image is validated by server data
Образ у стані `ESP_OTA_IMG_PENDING_VERIFY` SHALL позначатися валідним лише в `loop()` після того, як від першого валідного бінарного кадру від сервера даних (відомого типу, довжина ≥ заголовка) минуло 30 с, а образ за цей час не перезавантажився. До цього прошивка SHALL NOT викликати `esp_ota_mark_app_valid_cancel_rollback()`, а `initArduino()` SHALL NOT валідувати образ (перевизначено `extern "C" verifyRollbackLater()`).

#### Scenario: Normal update
- **WHEN** після OTA новий образ підключився до сервера й отримав перший кадр відомого типу
- **THEN** через 30 с без падіння образ позначається валідним, у лозі один раз з'являється `[OTA] Image marked valid`, і наступні перезавантаження його не відкочують

#### Scenario: Frame processing crashes
- **WHEN** новий образ отримав кадр (перший або будь-який наступний initial-пакет), але падає під час його обробки раніше ніж за 30 с після першого кадру
- **THEN** образ ще не валідний, і після перезавантаження bootloader повертає попередню версію

#### Scenario: Override is linked
- **WHEN** зібрано `firmware`, `firmware_esp32s3` або `firmware_esp32c3`
- **THEN** `nm firmware.elf` показує сильний символ `T verifyRollbackLater`, а не слабкий `W`

#### Scenario: Validation write fails
- **WHEN** `esp_ota_mark_app_valid_cancel_rollback()` повертає помилку
- **THEN** образ лишається в очікуванні, і спроба повторюється через 30 с, а не на кожній ітерації `loop()`

#### Scenario: Image already valid
- **WHEN** пристрій стартує з образу, який уже валідний або прошитий через serial
- **THEN** прошивка не змінює стан otadata і не пише в лог рядків про валідацію

### Requirement: Update is refused while the image is pending
Поки запущений образ у стані очікування валідації, прошивка SHALL відмовляти в запиті на оновлення (`requestFirmwareUpdate()`), бо запис пішов би в слот із попереднім робочим образом.

#### Scenario: Update requested right after OTA
- **WHEN** користувач запускає оновлення (веб, API порту 81, кнопка) до валідації образу
- **THEN** у лозі `[OTA] Update refused…`, оновлення не починається, слот із попереднім образом не змінюється

### Requirement: Reboot before validation rolls back
Якщо образ у стані `ESP_OTA_IMG_PENDING_VERIFY` перезавантажився до валідації з будь-якої причини, bootloader SHALL завантажити попередній образ.

#### Scenario: Image crashes on start
- **WHEN** новий образ падає (паніка або watchdog) до першого кадру від сервера
- **THEN** після перезавантаження працює попередня версія; якщо вона сама містить цю зміну, у лозі старту є рядок `[OTA] Previous update was rolled back`

#### Scenario: Image cannot reach the server
- **WHEN** новий образ підключився до Wi-Fi, але за `WS_REBOOT_TIME` не отримав жодного кадру
- **THEN** спрацьовує наявне перезавантаження, і пристрій повертається на попередню версію

### Requirement: Factory image is validated at start
Образ, записаний `test_mode` на фабриці, SHALL позначатися валідним на першому старті без очікування сервера. Ознакою є ключ `factory` в окремому NVS-просторі `ota`, який test_mode записує перед OTA. Простір `ota` недоступний для API налаштувань (зокрема `/settings/restore`, що пише довільні ключі в `storage`). Реліз SHALL викликати цю перевірку першою в `setup()` (після `LOG.begin()`) і видаляти ключ на кожному старті, де його знайдено, незалежно від стану образу, але після спроби валідації. `test_mode` SHALL видаляти ключ, якщо OTA не вдалося.

#### Scenario: First power-on at the customer
- **WHEN** фабрика прошила test_mode, той оновив пристрій до релізу, і клієнт уперше вмикає мапу без доступу до сервера
- **THEN** реліз уже валідний, а перезавантаження не повертає test_mode

#### Scenario: Factory OTA failed
- **WHEN** `test_mode` записав ключ, але OTA не вдалося (`FT:OTA ERROR`)
- **THEN** ключ `ota/factory` видалено, і наступне польове оновлення пристрою чекає кадру сервера

#### Scenario: Field update after factory
- **WHEN** пристрій із фабрики пізніше оновлюється через сервер
- **THEN** ключа вже немає, і новий образ чекає кадру від сервера
