<p align="center"><sub><b>Русский</b> · <a href="README.en.md">English</a></sub></p>

# Transport Catalogue

[![CI](https://github.com/Shikaree68/cpp-transport-catalogue/actions/workflows/ci.yml/badge.svg)](https://github.com/Shikaree68/cpp-transport-catalogue/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

Маршрутизатор по транспортной базе на **C++17**: остановки, автобусные
маршруты, расстояния между остановками и поиск кратчайшего маршрута.
Поддерживает **JSON**, **Protobuf**-сериализацию и построение **SVG**-карты.

## Возможности

- Хранение остановок с координатами и автобусных маршрутов.
- Расчёт длины маршрута, количества остановок и уникальных остановок.
- Поиск кратчайшего маршрута с учётом времени ожидания и скорости автобуса.
- Сериализация базы в Protobuf и загрузка её обратно.
- Отрисовка карты маршрутов в SVG.
- Обработка запросов статистики и построение ответа в JSON.

## Сборка

Нужны CMake 3.20+, компилятор с поддержкой C++17, Protobuf и `protoc`.

```bash
sudo apt install build-essential cmake libprotobuf-dev protobuf-compiler

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

`.proto`-файлы компилируются автоматически на этапе сборки.

## Запуск

Программа работает в двух режимах и читает JSON из стандартного ввода.

### 1. Построение базы

```bash
./build/transport_catalogue make_base \
    < transport-catalogue/examples/s14_3_opentest_1_make_base.json
```

На вход подаются `base_requests`, `render_settings`, `routing_settings` и
`serialization_settings.file`. База сохраняется в файл, указанный в
`serialization_settings`.

### 2. Обработка запросов

```bash
./build/transport_catalogue process_requests \
    < transport-catalogue/examples/s14_3_opentest_1_process_requests.json \
    > answer.json
```

Загружается ранее сохранённая база, выполняются `stat_requests`, результат
выводится в JSON.

## Демо

В `transport-catalogue/examples/demo/` лежит компактный сценарий: четыре
остановки и три маршрута. Скрипт `tests/demo.py` строит базу, выполняет
запросы и печатает читаемый ответ:

```bash
python3 tests/demo.py build/transport_catalogue transport-catalogue/examples
```

Фрагмент вывода:

```text
Transport catalogue demo: demo/demo
Requests: 7

[1] Stop Вокзал
    buses: Кольцо, Студенческий, Экспресс
[2] Bus Экспресс
    stops: 3, unique: 2
    route_length: 84000 m, curvature: 0.964984
[4] Route Аэропорт -> Университет
    total_time: 92.4998 min
    wait at Аэропорт: 5 min
    bus Экспресс: 62.9999 min, 1 span(s)
    wait at Вокзал: 5 min
    bus Студенческий: 19.5 min, 2 span(s)
[7] Map
    SVG map: 3604 bytes, starts with '<?xml version="1.0" encoding="UTF-8" ?'
```

## Примеры и проверка ответов

В каталоге `transport-catalogue/examples/` лежат готовые пары запросов и
эталонные ответы (`*_answer.json`). Скрипт прогоняет все примеры и сравнивает
JSON семантически, поэтому порядок ключей и форматирование не важны:

```bash
python3 tests/run_examples.py build/transport_catalogue transport-catalogue/examples
```

Проверка выполняется в CI после сборки.

## Структура

```text
transport-catalogue/
  main.cpp                — режимы make_base / process_requests
  json_reader.*           — чтение входного JSON и обработка запросов
  transport_catalogue.*   — остановки, маршруты, расстояния
  transport_router.*      — построение кратчайших маршрутов
  map_renderer.*          — SVG-карта
  serialization.*         — Protobuf-сериализация
  graph.h, router.h       — граф и алгоритм поиска пути
  *.proto                 — схема сериализации
  examples/               — примеры входных данных и ответов
```

## Лицензия

MIT. Подробности — в файле [LICENSE](LICENSE).
