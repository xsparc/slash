import copy
import importlib.util
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "scripts" / "check_report.py"
SPEC = importlib.util.spec_from_file_location("check_report", SCRIPT)
CHECK = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(CHECK)


def good():
    return {
        "failed": 0,
        "notRun": 0,
        "inProcess": 0,
        "succeeded": 2,
        "succeededWithWarnings": 0,
        "tests": [
            {"fullTestPath": name, "state": "Success", "errors": 0}
            for name in sorted(CHECK.EXPECTED)
        ],
    }


class ReportTests(unittest.TestCase):
    def test_complete_actor_run(self):
        CHECK.verify(good())

    def test_empty_failed_incomplete_and_duplicate_runs_fail(self):
        bad = [None, {}, [], {**good(), "tests": []}]
        for key in ("failed", "notRun", "inProcess", "succeeded"):
            bad.append({**good(), key: 1})
        for state in ("Fail", "NotRun", "InProcess", "Skipped"):
            report = good()
            report["tests"][0]["state"] = state
            bad.append(report)
        report = good()
        report["tests"][1] = copy.deepcopy(report["tests"][0])
        bad.append(report)
        report = good()
        report["tests"][0]["fullTestPath"] = "Other.Test"
        bad.append(report)
        report = good()
        report["tests"][0]["errors"] = 1
        bad.append(report)
        for report in bad:
            with (
                self.subTest(report=report),
                self.assertRaises((ValueError, TypeError)),
            ):
                CHECK.verify(report)

    def test_cli_exit_status_for_actual_files(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "index.json"
            for content, code in ((json.dumps(good()), 0), ("{}", 1), ("invalid", 1)):
                path.write_text(content, encoding="utf-8-sig")
                run = subprocess.run(
                    [sys.executable, str(SCRIPT), str(path)],
                    capture_output=True,
                    check=False,
                )
                self.assertEqual(run.returncode, code)
            path.unlink()
            self.assertEqual(
                subprocess.run(
                    [sys.executable, str(SCRIPT), str(path)],
                    capture_output=True,
                    check=False,
                ).returncode,
                1,
            )


if __name__ == "__main__":
    unittest.main()
