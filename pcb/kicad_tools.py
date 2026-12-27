"""基板生成と発注データ出力の共通処理。"""

import os
import subprocess
from pathlib import Path

HERE = Path(__file__).resolve().parent
BOARD = HERE / "BlockBreaker.kicad_pcb"
LCSC_FILE = HERE / "lcsc_parts.txt"
CLI = os.environ.get("KICAD_CLI", r"C:\Program Files\KiCad\10.0\bin\kicad-cli.exe" if os.name == "nt" else "kicad-cli")


def run(*args):
    subprocess.run([CLI, "pcb", *args], check=True)


def check_board(board, directory, *, refill=False):
    report = Path(directory) / "drc.rpt"
    options = ["--refill-zones", "--save-board"] if refill else []
    try:
        run("drc", "--exit-code-violations", *options, "-o", report, board)
    except subprocess.CalledProcessError:
        if report.exists():
            print(report.read_text(encoding="utf-8"))
        raise
