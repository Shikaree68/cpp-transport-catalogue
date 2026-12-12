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

По умолчанию собирается только консольный backend. GUI на Qt 6 — необязательная
опция, её сборка описана ниже.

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

## GUI (по желанию)

[![GUI](https://github.com/Shikaree68/cpp-transport-catalogue/actions/workflows/gui.yml/badge.svg)](https://github.com/Shikaree68/cpp-transport-catalogue/actions/workflows/gui.yml)

Консольный backend самодостаточен, но в репозитории есть необязательная
обёртка на Qt 6 Widgets: загрузка JSON, режимы `make_base` и
`process_requests`, предпросмотр SVG-карты и сохранение результата. GUI
запускает `transport_catalogue` через `QProcess` и передаёт JSON в stdin,
поэтому ответы совпадают с консольной версией.

Сборка проверена на Windows в MSYS2 MINGW64 (Qt 6.7, MinGW-w64, Ninja):

```bash
pacman -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake \
  mingw-w64-x86_64-ninja mingw-w64-x86_64-qt6-base \
  mingw-w64-x86_64-qt6-svg mingw-w64-x86_64-protobuf

./scripts/build_gui_msys2.sh
./build/bin/transport_catalogue_gui.exe
```

С `-DBUILD_GUI=ON` backend и GUI собираются в `build/bin`. Скрипт
`./scripts/deploy_gui_msys2.sh` добавляет к ним DLL Qt/MinGW/Protobuf в
`dist/`, чтобы GUI запускался вне MSYS2. Свежая сборка `dist` публикуется
артефактом `transport-catalogue-gui-windows` в Actions. Можно открыть проект
и в Qt Creator, выбрав kit MinGW/Qt 6; Visual Studio не требуется. Если backend
лежит в другом каталоге, укажите путь к нему в `TRANSPORT_CATALOGUE_BACKEND`.

| Карта маршрутов | Ответ в JSON |
| --- | --- |
| ![Карта](docs/screenshots/gui-map.png) | ![Ответ](docs/screenshots/gui-json.png) |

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

gui/                      — необязательный GUI на Qt 6
scripts/                  — сборка и упаковка GUI в MSYS2
docs/screenshots/         — скриншоты GUI
```

## Лицензия

MIT. Подробности — в файле [LICENSE](LICENSE).
