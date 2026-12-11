"""Require the actual Slash actor tests; process exit zero alone is insufficient."""

import argparse
import json
from pathlib import Path

EXPECTED = {"Slash.Actors.Construction", "Slash.Actors.BirdInput"}


def verify(report: object) -> None:
    if not isinstance(report, dict):
        raise TypeError("report must be an object")
    if any(report.get(key) != 0 for key in ("failed", "notRun", "inProcess")):
        raise ValueError("failed, unexecuted, or running tests")
    tests = report.get("tests")
    if not isinstance(tests, list) or len(tests) != len(EXPECTED):
        raise ValueError("missing or unexpected actor tests")
    names = set()
    for test in tests:
        if not isinstance(test, dict) or test.get("state") != "Success":
            raise ValueError("test did not succeed")
        name = test.get("fullTestPath")
        if not isinstance(name, str) or name in names:
            raise ValueError("invalid or duplicate test identity")
        names.add(name)
        if test.get("errors", 0) != 0:
            raise ValueError("test contains errors")
    if names != EXPECTED:
        raise ValueError("required actor tests did not run")
    if report.get("succeeded", 0) + report.get("succeededWithWarnings", 0) != len(
        EXPECTED
    ):
        raise ValueError("inconsistent success totals")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("report", type=Path)
    args = parser.parse_args()
    try:
        verify(json.loads(args.report.read_text(encoding="utf-8-sig")))
    except (OSError, ValueError, TypeError):
        print("FAIL: missing, incomplete, or unsuccessful Slash actor report")
        return 1
    print("PASS: both real Slash actor tests completed successfully")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
