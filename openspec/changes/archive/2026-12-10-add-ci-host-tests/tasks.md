# Tasks

## Задачі
- [x] 1.1 `tests/conftest.py`: `--ip` необов'язковий; `tests/test_web_auth.py` пропускається без `--ip`
- [x] 1.2 `build.yml`: job `host-tests` на `ubuntu-latest` запускає `tests/test_ws_backoff.py` і `tools/factory`
- [x] 1.3 Перевірка: 52 passed локально, `actionlint` чистий, job `host-tests` зелений у PR #108

## Контекст
- **Зміна:** `add-ci-host-tests` — PR у jaam_fusion запускають хост-тести (backoff і фабрична станція) в CI, не потребуючи пристрою.
- **Репо і гілка:** `jaam_fusion` — гілка `claude/ci-host-tests-fb0f9d`.
- **Модель implementer:** Sonnet (усі рішення ухвалено).
- **Зачеплено протокол / OTA / auth?** ні.
- **Версії в полі, які не можна зламати:** не стосується (прошивка не змінюється).

## Що прочитати перед початком
- `openspec/changes/add-ci-host-tests/proposal.md`
- `.github/workflows/build.yml`, `.github/actions/setup-platformio/action.yml`
- `tests/conftest.py`, `tests/test_web_auth.py` (fixture `device_ip`, `ping_device`)
- `tools/factory/requirements.txt`

## Скоуп
**Робимо:**
1. Зробити `--ip` необов'язковим у `tests/conftest.py`; у `tests/test_web_auth.py` пропускати (`pytest.skip`), якщо `--ip` не задано.
2. Додати job `host-tests` у `build.yml`: `ubuntu-latest`, `actions/checkout@v6`, `actions/setup-python@v6` (3.12), `pip install pytest -r tools/factory/requirements.txt`, потім `python -m pytest tests/test_ws_backoff.py tools/factory -q`.

**Не робимо (поза скоупом):**
- Не чіпати job `build` і `.github/actions/setup-platformio`.
- Не запускати `tests/test_web_auth.py` у CI.
- Не створювати і не правити `CLAUDE.md`, `openspec/config.yaml`.

## Критерії прийняття

| # | Критерій | Як перевірити | Хто |
|---|---|---|---|
| 1 | backoff-тест проходить без `--ip` | `python -m pytest tests/test_ws_backoff.py -q` | verifier |
| 2 | 51 тест станції проходить | `python -m pytest tools/factory -q` | verifier |
| 3 | `test_web_auth.py` без `--ip` пропускається, а не падає, і не входить у команду CI | `python -m pytest tests -q` → усі `skipped`, 0 failed; у `build.yml` явні шляхи | verifier |
| 4 | Workflow валідний | `actionlint .github/workflows/build.yml` без помилок | verifier |
| 5 | Job `build` не змінений | `git diff develop -- .github/workflows/build.yml` показує лише додавання нового job | verifier |
| 6 | Job `host-tests` зелений на PR | `gh pr checks` після відкриття PR | людина |

## Команди перевірки
```bash
python -m pytest tests/test_ws_backoff.py tools/factory -q
python -m pytest tests -q
actionlint .github/workflows/build.yml
git diff develop -- .github/workflows/build.yml
```

## Відкриті питання (для Opus або власника)
- Немає.

## Звіт implementer (заповнює implementer)
- Коміти: `tests: make --ip optional, skip device tests without it`; `ci: add host-tests job`.
- Критерії: 1-5 зроблено. 6 лишається людині (`gh pr checks`).
- Вивід команд (останні рядки): чистий venv (pytest + `tools/factory/requirements.txt`): `52 passed` (1 backoff + 51 станції); `pytest tests -q` (з requests): `1 passed, 21 skipped`, 0 failed; `actionlint` без помилок; diff build.yml проти develop лише додає `host-tests`.
- Не зроблено / ризики: локально Python 3.15, у CI 3.12. `tests/test_web_auth.py` імпортує `requests` на верхньому рівні, тож локальний `pytest tests` потребує `requests` (у CI не збирається).

## Вердикт code-reviewer (заповнює code-reviewer)
- МОЖНА МЕРДЖИТИ. Зауваження low: немає `cache: pip`, немає `permissions: contents: read`, версії залежностей не закріплені.

## Вердикт verifier (заповнює verifier)
- ПРИЙНЯТО: `tests/test_ws_backoff.py` 1 passed, `tools/factory` 51 passed, `pytest tests` без `--ip` — 1 passed / 21 skipped, `actionlint` чистий, job `build` не змінений.
