# Spec Delta

## Purpose

Визначає, коли новий образ прошивки після OTA вважається робочим, щоб bootloader міг повернути попередній образ, якщо новий не запрацював.

## ADDED Requirements

### Requirement: New OTA image is validated by server data
Образ у стані `ESP_OTA_IMG_PENDING_VERIFY` SHALL позначатися валідним лише після того, як перший валідний бінарний кадр від сервера даних (кадр відомого типу, довжина ≥ заголовка) повністю оброблено: валідація відбувається в `loop()` після повернення з `websocket.poll()`, а не в обробнику кадру. До цього моменту прошивка SHALL NOT викликати `esp_ota_mark_app_valid_cancel_rollback()`, а `initArduino()` SHALL NOT валідувати образ (перевизначено `extern "C" verifyRollbackLater()`; у `firmware.elf` символ сильний, `T`). Якщо `esp_ota_mark_app_valid_cancel_rollback()` повернула помилку, образ SHALL лишатися в очікуванні, і спроба повториться на наступному кадрі.

#### Scenario: Normal update
- **WHEN** після OTA новий образ підключився до сервера й отримав initial-пакет `0xA1`
- **THEN** образ позначається валідним, у лозі один раз з'являється `[OTA] Image marked valid`, і наступні перезавантаження його не відкочують

#### Scenario: Frame processing crashes
- **WHEN** новий образ отримав кадр, але падає під час його обробки
- **THEN** образ ще не валідний, і після перезавантаження bootloader повертає попередню версію

#### Scenario: Image already valid
- **WHEN** пристрій стартує з образу, який уже валідний або прошитий через serial
- **THEN** прошивка не змінює стан otadata і не пише в лог рядків про валідацію

### Requirement: Reboot before validation rolls back
Якщо образ у стані `ESP_OTA_IMG_PENDING_VERIFY` перезавантажився до валідації з будь-якої причини, bootloader SHALL завантажити попередній образ.

#### Scenario: Image crashes on start
- **WHEN** новий образ падає (паніка або watchdog) до першого кадру від сервера
- **THEN** після перезавантаження працює попередня версія; якщо вона сама містить цю зміну, у лозі старту є рядок `[OTA] Previous update was rolled back`

#### Scenario: Image cannot reach the server
- **WHEN** новий образ підключився до Wi-Fi, але за `WS_REBOOT_TIME` не отримав жодного кадру
- **THEN** спрацьовує наявне перезавантаження, і пристрій повертається на попередню версію

### Requirement: Factory image is validated at start
Образ, записаний `test_mode` на фабриці, SHALL позначатися валідним на першому старті без очікування сервера. Ознакою є ключ `factory` в окремому NVS-просторі `ota`, який test_mode записує перед OTA. Простір `ota` недоступний для API налаштувань (зокрема `/settings/restore`, що пише довільні ключі в `storage`). Реліз SHALL видаляти цей ключ на кожному старті, де його знайдено, незалежно від стану образу.

#### Scenario: First power-on at the customer
- **WHEN** фабрика прошила test_mode, той оновив пристрій до релізу, і клієнт уперше вмикає мапу без доступу до сервера
- **THEN** реліз уже валідний, а перезавантаження не повертає test_mode

#### Scenario: Field update after factory
- **WHEN** пристрій із фабрики пізніше оновлюється через сервер
- **THEN** ключа вже немає, і новий образ чекає кадру від сервера
