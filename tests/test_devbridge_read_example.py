import contextlib
import importlib.util
import io
from pathlib import Path
import subprocess
import sys
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("devbridge_read", ROOT / "client/examples/devbridge_read.py")
example = importlib.util.module_from_spec(spec)
spec.loader.exec_module(example)


class ExampleTests(unittest.TestCase):
    def run_example(self, code, output):
        stdout, stderr = io.StringIO(), io.StringIO()
        result = subprocess.CompletedProcess([], code, output, "")
        with patch.object(sys, "argv", ["example", "--game-root", str(ROOT), "ping"]), \
                patch.object(example.subprocess, "run", return_value=result) as run, \
                contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr):
            status = example.main()
        self.assertIn("Query-DevBridge.ps1", str(run.call_args.args[0]))
        return status, stdout.getvalue(), stderr.getvalue()

    def test_success(self):
        self.assertEqual(self.run_example(0, '{"ok":true}')[0], 0)

    def test_engine_error_is_preserved(self):
        status, stdout, _ = self.run_example(2, '{"ok":false,"error_code":"capability_disabled"}')
        self.assertEqual(status, 1)
        self.assertIn("capability_disabled", stdout)

    def test_invalid_or_inconsistent_reply(self):
        for code, output in [(0, "not json"), (0, "null"), (2, '{"ok":true}')]:
            self.assertEqual(self.run_example(code, output)[0], 2)


if __name__ == "__main__":
    unittest.main()
