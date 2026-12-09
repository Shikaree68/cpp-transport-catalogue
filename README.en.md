<p align="center"><sub><a href="README.md">Русский</a> · <b>English</b></sub></p>

# Transport Catalogue

[![CI](https://github.com/Shikaree68/cpp-transport-catalogue/actions/workflows/ci.yml/badge.svg)](https://github.com/Shikaree68/cpp-transport-catalogue/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

A transport database router in **C++17**: stops, bus routes, distances between
stops and shortest-route search. Supports **JSON**, **Protobuf** serialization
and **SVG** map rendering.

## Features

- Stores stops with coordinates and bus routes.
- Computes route length, stop count and unique stop count.
- Finds the shortest route taking bus wait time and speed into account.
- Serializes the database to Protobuf and loads it back.
- Renders the route map as SVG.
- Handles statistics requests and produces JSON responses.

## Build

Requires CMake 3.20+, a C++17 compiler, Protobuf and `protoc`.

```bash
sudo apt install build-essential cmake libprotobuf-dev protobuf-compiler

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

The `.proto` files are compiled automatically during the build.

## Usage

The program has two modes and reads JSON from standard input.

### 1. Build the database

```bash
./build/transport_catalogue make_base \
    < transport-catalogue/examples/s14_3_opentest_1_make_base.json
```

The input contains `base_requests`, `render_settings`, `routing_settings` and
`serialization_settings.file`. The database is saved to the file named in
`serialization_settings`.

### 2. Process requests

```bash
./build/transport_catalogue process_requests \
    < transport-catalogue/examples/s14_3_opentest_1_process_requests.json \
    > answer.json
```

The previously saved database is loaded, `stat_requests` are executed and the
result is written as JSON.

## Demo

`transport-catalogue/examples/demo/` contains a compact scenario with four
stops and three routes. `tests/demo.py` builds the database, runs the requests
and prints a readable transcript:

```bash
python3 tests/demo.py build/transport_catalogue transport-catalogue/examples
```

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
```

The demo data uses Russian stop names; the script itself only prints the
values it receives from the program.

## Examples and answer checks

`transport-catalogue/examples/` contains ready-made request files and expected
answers (`*_answer.json`). The script runs every example and compares the JSON
semantically, so key order and formatting do not matter:

```bash
python3 tests/run_examples.py build/transport_catalogue transport-catalogue/examples
```

The check runs in CI after the build.

## Project layout

```text
transport-catalogue/
  main.cpp                — make_base / process_requests modes
  json_reader.*           — input JSON parsing and request handling
  transport_catalogue.*   — stops, routes, distances
  transport_router.*      — shortest-route construction
  map_renderer.*          — SVG map
  serialization.*         — Protobuf serialization
  graph.h, router.h       — graph and pathfinding
  *.proto                 — serialization schema
  examples/               — sample inputs and answers
```

## License

MIT. See [LICENSE](LICENSE) for details.
