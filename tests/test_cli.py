#!/usr/bin/env python3
"""Check argument validation before SDL opens a window."""
import subprocess
import sys

checks = 0
for executable in sys.argv[1:] or ["./program-release"]:
    valid = [["--help"], ["-h"]]
    for value in ["auto", "0", "1", "4", "7", "256"]:
        valid += [["--threads", value, "--help"], ["--threads=" + value, "--help"]]
    invalid = [["--threads"], ["--unknown"]]
    for value in ["", "-1", "257", "999999999999999999999999999", "1.5", "four", "+4"]:
        invalid += [["--threads", value], ["--threads=" + value]]
    for arguments in valid:
        result = subprocess.run([executable, *arguments], capture_output=True, text=True, timeout=5)
        assert result.returncode == 0 and "Pouziti:" in result.stdout, (arguments, result.stderr)
        checks += 1
    for arguments in invalid:
        result = subprocess.run([executable, *arguments], capture_output=True, text=True, timeout=5)
        assert result.returncode == 2 and result.stderr, (arguments, result.stdout, result.stderr)
        checks += 1
print(f"CLI OK: {checks} checks; auto, explicit limits, malformed input, help without SDL")
