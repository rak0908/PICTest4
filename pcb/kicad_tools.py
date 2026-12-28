"""基板生成と発注データ出力の共通処理。"""

import hashlib
import os
import subprocess
from pathlib import Path

import pcbnew

HERE = Path(__file__).resolve().parent
FP_LIB = Path(os.environ.get("KICAD10_FOOTPRINT_DIR",
                              "C:/Program Files/KiCad/10.0/share/kicad/footprints"
                              if os.name == "nt" else "/usr/share/kicad/footprints")).resolve()
LOCK = HERE / "kicad-footprints-10.0.9.sha256"
BOARD = HERE / "BlockBreaker.kicad_pcb"
LCSC_FILE = HERE / "lcsc_parts.txt"
CLI = os.environ.get("KICAD_CLI", r"C:\Program Files\KiCad\10.0\bin\kicad-cli.exe" if os.name == "nt" else "kicad-cli")


def check_libraries():
    # 配布時の改行の差を除き、使用する標準部品を KiCad 10.0.9 の内容に固定する。
    names = set()
    for row in LOCK.read_text(encoding="utf-8").splitlines():
        digest, path = row.split("  ")
        data = (FP_LIB / path).read_bytes().replace(b"\r\n", b"\n")
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError(f"標準ライブラリが {LOCK.name} と一致しません: {path}")
        names.add(path.removesuffix(".kicad_mod").replace(".pretty/", ":"))
    return names


def run(*args):
    subprocess.run([CLI, "pcb", *args], check=True, env={**os.environ, "KICAD10_FOOTPRINT_DIR": str(FP_LIB)})


def check_board(board, directory, *, refill=False):
    # ライブラリ名なしのフットプリントは KiCad の照合対象にならない。
    allowed = check_libraries() | {"BlockBreaker:RubberContact_SW1", "BlockBreaker:RubberContact_SW2"}
    design = pcbnew.LoadBoard(str(board))
    ids = set()
    for fp in design.GetFootprints():
        item = fp.GetFPID()
        ids.add(f"{item.GetUniStringLibNickname()}:{item.GetUniStringLibItemName()}")
    if ids != allowed:
        raise ValueError(f"基板とライブラリの参照が不一致: {sorted(ids ^ allowed)}")
    report = Path(directory) / "drc.rpt"
    options = ["--refill-zones", "--save-board"] if refill else []
    try:
        run("drc", "--exit-code-violations", *options, "-o", report, board)
    except subprocess.CalledProcessError:
        if report.exists():
            print(report.read_text(encoding="utf-8"))
        raise
