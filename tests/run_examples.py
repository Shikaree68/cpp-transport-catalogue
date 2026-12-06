#!/usr/bin/env python3
"""Run every example from transport-catalogue/examples and compare the JSON.

Each example consists of three files:
  <name>_make_base.json        input for the make_base mode
  <name>_process_requests.json input for the process_requests mode
  <name>_answer.json           expected output

The comparison is semantic (parsed JSON), so formatting and key order do not
matter.
"""

import json
import pathlib
import subprocess
import sys
import tempfile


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

    if actual != expected:
        for index, (got, want) in enumerate(zip(actual, expected)):
            if got != want:
                raise AssertionError(
                    f"{name}: response #{index} differs\n"
                    f"  actual:   {json.dumps(got, ensure_ascii=False)}\n"
                    f"  expected: {json.dumps(want, ensure_ascii=False)}"
                )
        raise AssertionError(f"{name}: {len(actual)} responses, expected {len(expected)}")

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
