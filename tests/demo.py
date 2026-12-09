#!/usr/bin/env python3
"""Run a small transport-catalogue session and print a readable transcript."""

import json
import pathlib
import subprocess
import sys
import tempfile

EXAMPLE = "demo/demo"


def run(binary: pathlib.Path, examples: pathlib.Path, name: str) -> tuple[list[dict], list[dict]]:
    make_base = examples / f"{name}_make_base.json"
    requests_file = examples / f"{name}_process_requests.json"

    with tempfile.TemporaryDirectory() as workdir:
        workdir = pathlib.Path(workdir)
        with make_base.open("rb") as source:
            subprocess.run([str(binary), "make_base"], stdin=source, cwd=workdir, check=True)
        with requests_file.open("rb") as source:
            result = subprocess.run(
                [str(binary), "process_requests"],
                stdin=source,
                cwd=workdir,
                check=True,
                capture_output=True,
            )

    requests = json.loads(requests_file.read_text(encoding="utf-8"))["stat_requests"]
    return requests, json.loads(result.stdout.decode("utf-8"))


def describe(request: dict) -> str:
    if request["type"] == "Route":
        return f"Route {request['from']} -> {request['to']}"
    if request["type"] == "Stop":
        return f"Stop {request['name']}"
    if request["type"] == "Bus":
        return f"Bus {request['name']}"
    if request["type"] == "Map":
        return "Map"
    return request["type"]


def print_response(index: int, request: dict, response: dict) -> None:
    print(f"[{index}] {describe(request)}")
    if "total_time" in response:
        print(f"    total_time: {response['total_time']} min")
        for item in response["items"]:
            if item["type"] == "Wait":
                print(f"    wait at {item['stop_name']}: {item['time']} min")
            else:
                print(f"    bus {item['bus']}: {item['time']} min, "
                      f"{item['span_count']} span(s)")
    elif "buses" in response:
        buses = ", ".join(response["buses"]) or "<none>"
        print(f"    buses: {buses}")
    elif "route_length" in response:
        print(f"    stops: {response['stop_count']}, "
              f"unique: {response['unique_stop_count']}")
        print(f"    route_length: {response['route_length']} m, "
              f"curvature: {response['curvature']}")
    elif "error_message" in response:
        print(f"    error: {response['error_message']}")
    elif "map" in response:
        svg = response["map"]
        print(f"    SVG map: {len(svg)} bytes, starts with {svg[:38]!r}")
    else:
        print(f"    {json.dumps(response, ensure_ascii=False)}")


def main() -> int:
    binary = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "./build/transport_catalogue").resolve()
    examples = pathlib.Path(sys.argv[2] if len(sys.argv) > 2 else "transport-catalogue/examples")
    name = sys.argv[3] if len(sys.argv) > 3 else EXAMPLE

    requests, responses = run(binary, examples, name)
    print(f"Transport catalogue demo: {name}")
    print(f"Requests: {len(requests)}\n")
    for index, (request, response) in enumerate(zip(requests, responses), start=1):
        print_response(index, request, response)
    return 0


if __name__ == "__main__":
    sys.exit(main())
