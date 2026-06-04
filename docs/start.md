# Использование

## Сборка

```bash
cmake -S . -B build
cmake --build build
```

Основной результат сборки - статическая библиотека:

```text
build/libtelemetry_packet_parser.a
```

В библиотеку попадают только файлы из `src/`. `telemetry_example`,
`telemetry_black_box` и тесты собираются отдельными исполняемыми файлами и
линкуются с библиотекой.

## Запуск

Пример использования:

```bash
./build/telemetry_example
```

Unit-тесты:

```bash
ctest --test-dir build --output-on-failure
```

Интеграционные black-box тесты:

```bash
python3.12 -m venv venv
venv/bin/python -m pip install -r tests/integration/requirements.txt
venv/bin/python -m pytest tests/integration -v
```
