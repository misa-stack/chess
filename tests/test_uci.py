#!/usr/bin/env python3
"""Exercise the real asynchronous UCI process without SDL or third-party modules."""
import os
from pathlib import Path
import queue
import subprocess
import sys
import tempfile
import threading
import time


class Engine:
    def __init__(self, command):
        env = dict(os.environ, SDL_VIDEODRIVER="invalid", DISPLAY="")
        self.proc = subprocess.Popen(command, cwd=tempfile.gettempdir(), env=env,
                                     stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=subprocess.PIPE, text=True, bufsize=1)
        self.lines = queue.Queue()
        self.transcript = []
        def read():
            for line in self.proc.stdout:
                self.lines.put(line.strip())
            self.lines.put(None)
        threading.Thread(target=read, daemon=True).start()

    def send(self, command):
        self.proc.stdin.write(command + "\n")
        self.proc.stdin.flush()

    def until(self, prefix, timeout=10):
        end = time.monotonic() + timeout
        result = []
        while True:
            try:
                line = self.lines.get(timeout=max(0, end - time.monotonic()))
            except queue.Empty:
                raise AssertionError(("timeout", prefix, self.transcript[-15:]))
            assert line is not None, ("unexpected EOF", self.proc.poll(), self.transcript[-15:])
            result.append(line)
            self.transcript.append(line)
            assert not line.startswith("info string error:"), line
            assert not line.startswith("info string search error:"), line
            if line.startswith(prefix):
                return result

    def ready(self):
        self.send("isready")
        return self.until("readyok", 2)

    def search(self, position, go="depth 2", expected=None):
        self.send("position " + position)
        self.send("go " + go)
        lines = self.until("bestmove ")
        if expected is not None:
            assert lines[-1] == "bestmove " + expected, lines
        return lines

    def close(self):
        if self.proc.poll() is None:
            self.send("quit")
        try:
            self.proc.wait(timeout=3)
            assert self.proc.returncode == 0, self.proc.stderr.read()
            assert not self.proc.stderr.read(), "unexpected stderr"
        finally:
            if self.proc.poll() is None:
                self.proc.kill()
                self.proc.wait()


def exercise(command):
    e = Engine(command)
    try:
        e.send("uci")
        hello = e.until("uciok")
        assert hello[0] == "id name Michal Chess", hello
        for name in ["Threads", "Hash", "OwnBook", "Clear Hash", "Move Overhead"]:
            assert any(line.startswith("option name " + name + " type ") for line in hello)
        e.send("setoption name Hash value 1")
        e.send("setoption name OwnBook value false")
        e.send("setoption name Move Overhead value 10")
        e.ready()
        for workers in [1, 2, 4]:
            e.send(f"setoption name Threads value {workers}")
            lines = e.search("startpos", "depth 2")
            assert f"info string workers {workers} book candidates 0" in lines, lines
        e.send("setoption name Threads value 2")
        lines = e.search("startpos moves f2f3 e7e5 g2g4", expected="d8h4")
        assert any("score mate 1" in line for line in lines), lines
        e.search("startpos", "searchmoves e2e4 depth 2", "e2e4")
        e.search("startpos", "depth 2 searchmoves g1f3", "g1f3")
        e.search("startpos", "depth 1 nodes 2147483647 movetime 2147483647 searchmoves e2e4", "e2e4")
        castle = "fen r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"
        e.search(castle, "depth 1 searchmoves e1g1", "e1g1")
        e.search(castle + " moves e1c1", "depth 1 searchmoves e8g8", "e8g8")
        ep = "fen 4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 20"
        e.search(ep, "depth 1 searchmoves e5d6", "e5d6")
        e.search(ep + " moves e5d6", "depth 1 searchmoves e8f8", "e8f8")
        for promotion in "qrnb":
            e.search("fen 7k/P7/8/8/8/8/8/7K w - - 0 1",
                     "depth 1 searchmoves a7a8" + promotion, "a7a8" + promotion)
        e.search("fen 7k/P7/8/8/8/8/1p6/7K w - - 0 1 moves a7a8n",
                 "depth 1 searchmoves b2b1n", "b2b1n")
        e.search("startpos moves f2f3 e7e5 g2g4 d8h4", expected="0000")
        e.search("fen 7k/5Q2/6K1/8/8/8/8/8 b - - 0 1", expected="0000")
        # Real repetition history must survive the protocol's position replay.
        e.search("startpos moves " + "g1f3 g8f6 f3g1 f6g8 " * 2, expected="0000")
        e.send("position startpos")
        invalid = [
            "position fen 8/8/8/8/8/8/8/8 w - - 0 1",
            "position fen 8/8/8/8/8/8/8/4K2k w K - 0 1",
            "position fen 8/8/8/8/8/8/8/4K2k w - d6 0 1",
            "position fen 8/8/8/8/8/8/8/4K2k w - - -1 1",
            "position fen 8/8/8/8/8/8/8/4K2k w - - 0",
            "position fen 8/8/8/8/8/8/8/4K2k w - - 0 99999999999999999",
            "position startpos moves e2e5",
            "setoption name Threads value 0", "setoption name Threads value 257",
            "setoption name Hash value -1", "setoption name OwnBook value maybe",
            "go depth", "go depth 999", "go nodes 0", "go searchmoves e2e5",
        ]
        for bad in invalid:
            e.send(bad)
            line = e.lines.get(timeout=3)
            assert line and line.startswith("info string error:"), (bad, line)
        # An invalid position must leave the preceding valid board intact.
        e.send("go depth 1 searchmoves e2e4")
        assert e.until("bestmove ")[-1] == "bestmove e2e4"
        for budget in ["movetime 100", "wtime 1000 btime 1000 winc 0 binc 0 movestogo 20",
                       "nodes 100", "movetime 0"]:
            start = time.monotonic()
            lines = e.search("startpos", budget)
            assert time.monotonic() - start < 2, (budget, lines)
            assert lines[-1] != "bestmove 0000", lines
        for position in ["startpos", "startpos moves f2f3 e7e5 g2g4"]:
            e.send("position " + position)
            e.send("go infinite")
            assert e.ready() == ["readyok"]
            time.sleep(0.15)
            assert e.lines.empty(), "infinite search returned before stop"
            start = time.monotonic()
            e.send("stop")
            e.until("bestmove ", 2)
            assert time.monotonic() - start < 2
            assert e.ready() == ["readyok"], "duplicate bestmove"
        # Replacing a running search joins it before starting the next one.
        e.send("position startpos")
        e.send("go infinite")
        e.ready()
        e.send("go depth 1 searchmoves e2e4")
        e.until("bestmove ")
        assert e.until("bestmove ")[-1] == "bestmove e2e4"
        e.send("setoption name Clear Hash")
        e.send("ucinewgame")
        e.send("setoption name OwnBook value true")
        lines = e.search("startpos", "depth 1")
        assert any("book candidates " in l and not l.endswith("candidates 0") for l in lines), lines
        e.send("go infinite")  # quit must join active search too
        e.ready()
    finally:
        e.close()
    # EOF is also a clean shutdown, including while a search is running.
    eof = subprocess.run(command, input="position startpos\ngo infinite\n", capture_output=True,
                         text=True, cwd=tempfile.gettempdir(), timeout=5)
    assert eof.returncode == 0 and "bestmove " in eof.stdout and not eof.stderr, eof
    print("UCI OK:", " ".join(command), "(protocol, special moves, limits, workers, stop, EOF)")


if __name__ == "__main__":
    for path in sys.argv[1:] or ["./program-uci", "./program-release"]:
        executable = str(Path(path).resolve())
        exercise([executable] + (["--uci", "--threads=2"] if Path(path).name in
                                ["program-release", "program"] else []))
