# dfplayer-sound Specification

## Purpose
Визначає, як пристрій обирає та ініціалізує DF Player (PRO або Mini), адресує треки та керує гучністю, щоб звукові події працювали на будь-якому підтримуваному модулі.

## Requirements

### Requirement: Runtime sound source selection
Пристрій SHALL підтримувати джерело звуку `-1` (вимкнено), `0` (Buzzer), `1` (DF Player PRO), `2` (DF Player Mini). Звук SHALL відтворюватись лише через обране джерело.

#### Scenario: Buzzer selected
- **WHEN** `ss=0` і задано пін buzzer
- **THEN** мелодії грає buzzer, треки DF Player не відтворюються

#### Scenario: DF source selected
- **WHEN** `ss=1` або `ss=2` і DF-бекенд ініціалізовано
- **THEN** події відтворюють трек через обраний бекенд, buzzer мовчить

#### Scenario: Unsupported source id
- **WHEN** `ss=2` і модуль Mini не відповів
- **THEN** активне джерело стає `-1`, fallback на PRO чи buzzer не виконується

### Requirement: Selected backend only
Пристрій SHALL пробувати ініціалізувати лише бекенд, що відповідає `ss`, і лише коли задані обидва піни `DF_RX_PIN` і `DF_TX_PIN`. До 3 спроб із паузою 1 с між ними (без паузи після останньої). Запити на реініт, що надійшли впритул (зміна `ss`, RX, TX підряд), SHALL згортатись в один. Стан попередньої ініціалізації SHALL скидатись, якщо DF не пробується.

#### Scenario: Buzzer or disabled
- **WHEN** `ss` дорівнює `0` або `-1`
- **THEN** DF Player не опитується, `isDFPlayerEnabled()` повертає false

#### Scenario: Pins removed
- **WHEN** користувач ставить `DF_RX_PIN=-1` при `ss=1`
- **THEN** стан DF скидається, активне джерело стає `-1`

### Requirement: Mini plays from microSD and never blocks on ACK
Після ініціалізації DF Mini пристрій SHALL явно вибрати microSD як пристрій виводу, бо після reset модуль може лишатись на USB і не відтворювати (`play()` без ефекту, стан `0x01xx`). Пристрій SHALL NOT залишати бібліотеку в режимі ACK після виявлення модуля: непрочитане повідомлення модуля в цьому режимі блокує основний цикл назавжди.

#### Scenario: Play after init
- **WHEN** Mini ініціалізовано, а картка містить файли, і викликано відтворення треку 2
- **THEN** модуль повідомляє стан «грає» з SD (`0x0201`) і поточний файл 2

#### Scenario: Unsolicited message pending
- **WHEN** після `begin()` модуль надіслав повідомлення (наприклад «картка онлайн»), яке не прочитано
- **THEN** подальші команди (гучність, кількість файлів, відтворення) виконуються, ініціалізація та основний цикл не зависають

### Requirement: File count read after init
Після успішної ініціалізації DF Mini пристрій SHALL читати кількість файлів із повторами (до 5 спроб із паузою 500 мс), доки не отримає значення >0, бо одразу після reset модуль ще індексує карту й відповідає помилкою. Значення, що не додатне після всіх спроб, SHALL вважатись «немає файлів».

#### Scenario: Count not ready on first read
- **WHEN** перше читання повернуло `-1`, а модуль уже бачить 25 файлів
- **THEN** одне з наступних читань повертає 25, список треків у UI містить 1…25

#### Scenario: Card without files
- **WHEN** усі 5 читань неуспішні
- **THEN** у лог пишеться «no playable files», список треків порожній

### Requirement: Non-blocking reconfiguration
Зміна `ss`, `DF_RX_PIN` або `DF_TX_PIN` SHALL відкладати реініціалізацію звуку (~300 мс, повторні зміни впритул згортаються в один реініт), щоб HTTP-відповідь встигла піти до блокуючого реініту. Зміна `BUZZER_PIN` SHALL NOT повторно ініціалізувати DF Player. Зміна `DF_MAX_VOLUME` SHALL лише перерахувати поточну гучність без реініту UART.

#### Scenario: Source changed from web
- **WHEN** користувач змінює `sound_source` у веб-інтерфейсі
- **THEN** HTTP-відповідь повертається до початку реініту, ініціалізація DF виконується пізніше в основному циклі

#### Scenario: Buzzer pin changed
- **WHEN** змінюється `BUZZER_PIN` при підключеному DF Player
- **THEN** UART DF Player не переініціалізується

### Requirement: Track list limits
Кількість файлів, якій довіряє прошивка, SHALL бути обмежена 50 (`DF_MAX_TRUSTED_FILES_COUNT`); більша кількість обрізається до 50 у списку веб-інтерфейсу. Збережений номер треку 0…50, більший за кількість файлів на носії, SHALL лишатись у списку з позначкою «немає на носії», а не підмінюватись на «Трек 1». Номер треку понад 50 SHALL відхилятись при збереженні, а в списку обрізатись до 50.

#### Scenario: Card with more than 50 files
- **WHEN** на носії 80 файлів
- **THEN** список у веб-інтерфейсі містить треки 1…50

#### Scenario: Saved track out of range
- **WHEN** збережений `track_on_alert=40`, а на носії 25 файлів
- **THEN** значення 40 лишається у списку з позначкою «(немає на носії)»

#### Scenario: Track above the trusted limit
- **WHEN** запит ставить `track_on_alert=60`
- **THEN** значення відхилене, збережене не змінюється

### Requirement: Track addressing by file number
Налаштування треків (`TRACK_ON_*`, `TRACK_CLOCK_BEEP`, `TRACK_CLOCK_TICK`, `TRACK_UA_ANTHEM`) SHALL бути порядковим номером файлу на носії (≥1) і SHALL однаково адресувати той самий файл на PRO та Mini. Значення `<1` SHALL NOT відтворюватись. Дефолти: події — `1`, `tcb`=1, `tct`=2, `tua`=3.

#### Scenario: Track number valid
- **WHEN** подія має `TRACK_ON_ALERT=5`
- **THEN** модуль отримує команду відтворити файл №5

#### Scenario: Track number zero
- **WHEN** збережене значення треку `0`
- **THEN** відтворення пропускається, у лог пишеться причина

#### Scenario: Web track list
- **WHEN** модуль повідомив `N` файлів
- **THEN** список «Трек» у UI містить варіанти 1…N; при `N=0` порожній

### Requirement: Track preview from web
Зміна значення будь-якого контролу вибору треку (`track_on_*`, `track_clock_beep`, `track_clock_tick`, `track_ua_anthem`) у веб-інтерфейсі SHALL відтворювати вибраний трек для перевірки.

#### Scenario: Track changed
- **WHEN** користувач обирає інший трек для події
- **THEN** цей трек відтворюється через активний DF-бекенд

#### Scenario: Clock, tick or anthem track changed
- **WHEN** користувач обирає інший трек для `track_clock_beep`, `track_clock_tick` або `track_ua_anthem`
- **THEN** цей трек відтворюється так само, як для подій

### Requirement: Hardware volume ceiling
`DF_MAX_VOLUME` (`dfmv`) SHALL мати дозволений діапазон 0…30 і дефолт 15; значення поза діапазоном SHALL відхилятись. Гучність 0…100% SHALL мапитись нелінійно (gamma≈2) у діапазон 0…`DF_MAX_VOLUME`. UI SHALL попереджати про ризик перевантаження живлення при збільшенні.

#### Scenario: Out-of-range ceiling
- **WHEN** запит ставить `dfmv=31`
- **THEN** значення відхилене, збережене не змінюється

#### Scenario: Low percentage
- **WHEN** гучність 50% при `dfmv=30`
- **THEN** апаратна гучність ≈ 7 (квадратична шкала), а не 15

### Requirement: Mini RX buffer drained before play
Перед `play()` для Mini пристрій SHALL вичитати непрочитані кадри UART, щоб застарілий `PlayFinished` не завершив новий трек одразу.

#### Scenario: Stale finish message before play
- **WHEN** у буфері UART Mini лежить `PlayFinished` від попереднього треку і запускається новий трек
- **THEN** буфер вичитано до `play()`, новий трек не завершується одразу

### Requirement: Playing-state detection
Пристрій SHALL визначати «грає» для PRO через опитування поточного часу треку (`getCurTime()`) раз на 2 с без блокуючих затримок (трек грає, якщо час змінився; `isPlaying()` бібліотеки не використовувати: усередині `delay(2000)`), для Mini — за повідомленням про завершення, періодичним `readState()` (зайнятість — лише молодший байт відповіді: `0x0201` = грає з SD) та жорстким тайм-аутом 3 хв. Прапорець гімну (`uaAnthemPlaying`) SHALL скидатись лише коли активне джерело не відтворює.

#### Scenario: Mini finish message lost
- **WHEN** повідомлення про завершення треку не прийшло
- **THEN** стан скидається за `readState()` або після 3 хв

### Requirement: DF Player status in system info
System-info SHALL показувати рядок «DF Player» лише після спроби ініціалізації: «Підключено (PRO|Mini), N треків» або «Не знайдено».

#### Scenario: Not attempted
- **WHEN** ініціалізація DF ще не запускалась
- **THEN** рядка немає

#### Scenario: Module absent
- **WHEN** піни задані, `ss` DF, але модуль не відповів
- **THEN** рядок показує «Не знайдено»

### Requirement: Source options gated by pins
Веб-UI SHALL блокувати Buzzer, коли `buzzer_pin=-1`, і PRO/Mini, коли `df_rx_pin` або `df_tx_pin` дорівнює `-1`. Якщо вибране джерело стало недоступним, UI SHALL скинути його на `-1` і надіслати зміну на пристрій лише після явної дії користувача над піном, не при відкритті сторінки.

#### Scenario: Pin cleared by user
- **WHEN** користувач ставить `df_tx_pin=-1` при `ss=2`
- **THEN** `sound_source` скидається на `-1` і зберігається на пристрої

#### Scenario: Page opened with stale source
- **WHEN** сторінка відкрита, `ss=1`, піни не задані
- **THEN** UI показує `-1`, але нічого не надсилає на пристрій

### Requirement: Unchanged integer setting is a no-op
`saveInt()` SHALL повертати успіх без запису в NVS і без виклику change-callback, якщо нове значення дорівнює поточному.

#### Scenario: Re-save same value
- **WHEN** веб надсилає той самий `ss`, що вже збережено
- **THEN** реініціалізація DF не запускається

### Requirement: Preset-mode pins exposed to UI
Для режимів із зашитими пінами (JAAM 3.0, 3.2, 3.2 Regions) значення `buzzer_pin`, `df_rx_pin`, `df_tx_pin`, які пристрій віддає в UI, SHALL бути ефективними пінами режиму, а не збереженими налаштуваннями. Поля SHALL залишатись прихованими й нередагованими. Після зміни `hardware` UI SHALL оновити ці значення з пристрою без перезавантаження сторінки.

#### Scenario: JAAM 3.2 mode
- **WHEN** `hardware` дорівнює JAAM 3.2, а збережені піни дорівнюють `-1`
- **THEN** UI отримує `buzzer_pin=33`, `df_rx_pin=16`, `df_tx_pin=17`, і опції Buzzer та DF Player у джерелі звуку доступні

#### Scenario: Switched from preset to custom mode
- **WHEN** користувач змінює `hardware` з JAAM 3.2 на режим із власними пінами
- **THEN** UI показує збережені піни (наприклад `-1`), а опції джерела, що потребують пінів, блокуються

### Requirement: Sound controls match the active source
Веб-інтерфейс SHALL показувати вибір мелодії події (`melody_on_*`) лише при `ss=0` (Buzzer), а вибір треку (`track_on_*`, `track_clock_beep`, `track_clock_tick`, `track_ua_anthem`) — лише при `ss=1` або `ss=2` (DF Player). Вибір треку події SHALL додатково залежати від ввімкнення цієї події; треки годинника, тіку та гімну — лише від джерела.

#### Scenario: DF Player active
- **WHEN** `ss=1` або `ss=2` і подію «тривога (низький рівень)» ввімкнено
- **THEN** `track_on_alert_low`, `track_clock_beep`, `track_clock_tick`, `track_ua_anthem` видимі, жодне `melody_on_*` (зокрема `melody_on_alert_low`) не видиме

#### Scenario: Buzzer active
- **WHEN** `ss=0`
- **THEN** `melody_on_*` видимі за ввімкненими подіями, усі поля треків приховані
