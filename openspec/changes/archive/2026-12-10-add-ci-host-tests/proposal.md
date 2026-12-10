# Proposal

## Why

`.github/workflows/build.yml` лише компілює `firmware`, `firmware_esp32s3` і `firmware_esp32c3`. Наявні хост-тести (`tests/test_ws_backoff.py` для `JaamBackoff.h` і 51 тест фабричної станції в `tools/factory`) запускаються тільки вручну, тож регресію в backoff або в логіці станції PR не зловить. Це крок L0 плану: тести, що не потребують пристрою, мають виконуватися на кожному PR.

## What Changes

- Новий job `host-tests` у `.github/workflows/build.yml` (на PR і на push у `develop`, `ubuntu-latest`): ставить Python, `pytest` і залежності `tools/factory/requirements.txt`, запускає `tests/test_ws_backoff.py` і `tools/factory`.
- `tests/conftest.py`: `--ip` стає необов'язковим (`default=None`), щоб host-тест не вимагав пристрою. `tests/test_web_auth.py` пропускається (`skip`), якщо `--ip` не задано.
- CI викликає pytest з явними шляхами, тож `tests/test_web_auth.py` (потрібен живий пристрій) у збір не потрапляє.
- Наявні build-джоби не змінюються.

## Impact

- Файли: `.github/workflows/build.yml`, `tests/conftest.py`, `tests/test_web_auth.py` (лише fixture `device_ip`).
- Прошивка, протокол, OTA, auth не зачеплені.
- Поза межами: запуск `test_web_auth.py` у CI, симуляція пристрою, покриття коду.
