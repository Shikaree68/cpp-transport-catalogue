#!/usr/bin/env python3
"""Run every example from transport-catalogue/examples and compare the JSON.

Each example consists of three files:
  <name>_make_base.json        input for the make_base mode
  <name>_process_requests.json input for the process_requests mode
  <name>_answer.json           expected output

The comparison is semantic (parsed JSON), so formatting and key order do not
matter. Numbers are compared with a small tolerance, because the reference
answers were produced with a different floating point implementation and may
differ in the last digit.
"""

import json
import pathlib
import subprocess
import sys
import tempfile

# The reference answers keep only 6 significant digits, so large numbers are
# rounded (e.g. 5190819 becomes 5190820). Compare with a tolerance of half the
# last significant digit; for small values use an absolute time tolerance.
ABSOLUTE_TOLERANCE = 1e-3
RELATIVE_TOLERANCE = 5e-6


def find_difference(actual, expected, path: str = "$"):
    """Return a description of the first difference, or None if equal."""
    if isinstance(actual, bool) or isinstance(expected, bool):
        if actual is not expected:
            return f"{path}: {json.dumps(actual)} != {json.dumps(expected)}"
        return None

    if isinstance(actual, (int, float)) and isinstance(expected, (int, float)):
        if isinstance(actual, int) and isinstance(expected, int):
            if actual != expected:
                return f"{path}: {actual} != {expected}"
            return None
        limit = ABSOLUTE_TOLERANCE + RELATIVE_TOLERANCE * max(abs(actual), abs(expected))
        if abs(actual - expected) > limit:
            return f"{path}: {actual} != {expected}"
        return None

    if isinstance(actual, dict) and isinstance(expected, dict):
        if actual.keys() != expected.keys():
            return f"{path}: keys {sorted(actual)} != {sorted(expected)}"
        for key in actual:
            diff = find_difference(actual[key], expected[key], f"{path}.{key}")
            if diff:
                return diff
        return None

    if isinstance(actual, list) and isinstance(expected, list):
        if len(actual) != len(expected):
            return f"{path}: {len(actual)} items != {len(expected)} items"
        for index, (got, want) in enumerate(zip(actual, expected)):
            diff = find_difference(got, want, f"{path}[{index}]")
            if diff:
                return diff
        return None

    if actual != expected:
        return f"{path}: {json.dumps(actual, ensure_ascii=False)} != {json.dumps(expected, ensure_ascii=False)}"
    return None


def run_example(binary: pathlib.Path, examples: pathlib.Path, name: str) -> None:
    make_base = examples / f"{name}_make_base.json"
    requests = examples / f"{name}_process_requests.json"
    answer = examples / f"{name}_answer.json"

    with tempfile.TemporaryDirectory() as workdir:
        workdir = pathlib.Path(workdir)
        with make_base.open("rb") as source:
            subprocess.run([str(binary), "make_base"], stdin=source, cwd=workdir, check=True)
        with requests.open("rb") as source:
            result = subprocess.run(
                [str(binary), "process_requests"],
                stdin=source,
                cwd=workdir,
                check=True,
                capture_output=True,
            )

    actual = json.loads(result.stdout.decode("utf-8"))
    expected = json.loads(answer.read_text(encoding="utf-8"))

    difference = find_difference(actual, expected)
    if difference:
        raise AssertionError(f"{name}: {difference}")

    print(f"[ OK ] {name}: {len(actual)} responses")


def main() -> int:
    binary = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "./build/transport_catalogue").resolve()
    examples = pathlib.Path(sys.argv[2] if len(sys.argv) > 2 else "transport-catalogue/examples")

    names = sorted({path.name.split("_make_base.json")[0] for path in examples.glob("*_make_base.json")})
    if not names:
        raise SystemExit(f"no examples found in {examples}")

    for name in names:
        run_example(binary, examples, name)

    print(f"all {len(names)} examples passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
