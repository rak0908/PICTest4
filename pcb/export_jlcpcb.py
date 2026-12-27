# JLCPCB発注用データを出力するスクリプト
# 実行: "C:\Program Files\KiCad\10.0\bin\python.exe" export_jlcpcb.py
#
# 出力 (jlcpcb フォルダ):
#   BlockBreaker_gerber.zip  基板製造用 (Gerber + ドリル)
#   BlockBreaker_bom.csv     部品表 (実装サービス用)
#   BlockBreaker_cpl.csv     部品座標 (実装サービス用)

import csv
import os
import re
import tempfile
import zipfile
from pathlib import Path

import pcbnew

from kicad_tools import BOARD, HERE, LCSC_FILE, check_board, run

OUT = HERE / "jlcpcb"
LAYERS = "F.Cu,B.Cu,F.Paste,B.Paste,F.Silkscreen,B.Silkscreen,F.Mask,B.Mask,Edge.Cuts"


def read_lcsc(rows):
    lcsc = {}
    for ref, code in csv.reader(rows):
        if not ref or ref in lcsc or not re.fullmatch(r"C[0-9]+", code):
            raise ValueError(f"LCSC 部品指定が不正または重複: {ref},{code}")
        lcsc[ref] = code
    return lcsc


def assembly_parts(board, lcsc):
    parts = {}
    for fp in board.GetFootprints():
        ref = fp.GetReference()
        if fp.IsExcludedFromBOM() != fp.IsExcludedFromPosFiles():
            raise ValueError(f"{ref}: 部品表と実装座標の除外設定が不一致")
        if fp.IsExcludedFromBOM():
            continue
        if fp.IsDNP() or fp.GetLayer() != pcbnew.B_Cu or ref in parts:
            raise ValueError(f"{ref}: 実装指定・裏面配置・部品番号を確認してください")
        parts[ref] = fp
    if not parts or parts.keys() != lcsc.keys():
        raise ValueError(f"実装部品と LCSC 一覧が不一致: {sorted(parts.keys() ^ lcsc.keys())}")
    return [parts[ref] for ref in sorted(parts)]


def write_order(board, parts, lcsc, directory):
    gerber = directory / "gerber"
    gerber.mkdir()
    run("export", "gerbers", "--layers", LAYERS, "--no-x2", "--subtract-soldermask",
        "-o", str(gerber) + os.sep, BOARD)
    run("export", "drill", "--format", "excellon", "--excellon-units", "mm",
        "--excellon-separate-th", "--drill-origin", "absolute", "-o", str(gerber) + os.sep, BOARD)
    with zipfile.ZipFile(directory / "BlockBreaker_gerber.zip", "w", zipfile.ZIP_DEFLATED) as z:
        for path in sorted(gerber.iterdir()):
            z.write(path, path.name)

    # 部品表 (同じ部品はまとめる)
    groups = {}
    for fp in parts:
        key = (fp.GetValue(), fp.GetFPID().GetLibItemName().wx_str(), lcsc[fp.GetReference()])
        groups.setdefault(key, []).append(fp.GetReference())
    with open(directory / "BlockBreaker_bom.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["Comment", "Designator", "Footprint", "LCSC Part #"])
        for (value, footprint, code), refs in sorted(groups.items(), key=lambda g: g[1][0]):
            w.writerow([value, ",".join(sorted(refs)), footprint, code])

    # 部品座標 (基板左下を原点、Y軸は上向き)
    edge = board.GetBoardEdgesBoundingBox()
    widths = {d.GetWidth() for d in board.GetDrawings() if d.GetLayer() == pcbnew.Edge_Cuts}
    if len(widths) != 1:
        raise ValueError("基板の外形線の幅が一意に決まりません")
    half_line = pcbnew.ToMM(widths.pop()) / 2
    ox, oy = pcbnew.ToMM(edge.GetLeft()) + half_line, pcbnew.ToMM(edge.GetBottom()) - half_line
    with open(directory / "BlockBreaker_cpl.csv", "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["Designator", "Mid X", "Mid Y", "Layer", "Rotation"])
        for fp in parts:
            pos = fp.GetPosition()
            x = pcbnew.ToMM(pos.x) - ox
            y = oy - pcbnew.ToMM(pos.y)
            rot = fp.GetOrientationDegrees() % 360
            w.writerow([fp.GetReference(), f"{x:.3f}mm", f"{y:.3f}mm", "Bottom", f"{rot:g}"])


def main():
    with LCSC_FILE.open(encoding="utf-8") as f:
        lcsc = read_lcsc(f)
    board = pcbnew.LoadBoard(str(BOARD))
    parts = assembly_parts(board, lcsc)
    # 生成・検査がすべて成功してから発注用の3ファイルだけを置換する
    OUT.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUT) as staging:
        directory = Path(staging)
        check_board(BOARD, directory)
        write_order(board, parts, lcsc, directory)
        for name in ("BlockBreaker_gerber.zip", "BlockBreaker_bom.csv", "BlockBreaker_cpl.csv"):
            (directory / name).replace(OUT / name)
    print("出力:", OUT)


if __name__ == "__main__":
    main()
