# JLCPCB発注用データを出力するスクリプト
# 実行: "C:\Program Files\KiCad\10.0\bin\python.exe" export_jlcpcb.py
#
# 出力 (jlcpcb フォルダ):
#   BlockBreaker_gerber.zip  基板製造用 (Gerber + ドリル)
#   BlockBreaker_bom.csv     部品表 (実装サービス用)
#   BlockBreaker_cpl.csv     部品座標 (実装サービス用)

import csv
import os
import shutil
import subprocess
import zipfile

import pcbnew

HERE = os.path.dirname(os.path.abspath(__file__))
BOARD = os.path.join(HERE, "BlockBreaker.kicad_pcb")
OUT = os.path.join(HERE, "jlcpcb")
GERBER_DIR = os.path.join(OUT, "gerber")
CLI = r"C:\Program Files\KiCad\10.0\bin\kicad-cli.exe"
EDGE_LINE_WIDTH = 0.1  # gen_board.py の外形線の太さ
LAYERS = "F.Cu,B.Cu,F.Paste,B.Paste,F.Silkscreen,B.Silkscreen,F.Mask,B.Mask,Edge.Cuts"


def run(args):
    subprocess.run([CLI] + args, check=True, stdout=subprocess.DEVNULL)


def main():
    shutil.rmtree(OUT, ignore_errors=True)
    os.makedirs(GERBER_DIR)

    # Gerber とドリル
    run(["pcb", "export", "gerbers", "--layers", LAYERS, "--use-drill-file-origin",
         "--no-x2", "--subtract-soldermask", "-o", GERBER_DIR + os.sep, BOARD])
    run(["pcb", "export", "drill", "--format", "excellon", "--excellon-units", "mm",
         "--excellon-separate-th", "--drill-origin", "absolute", "-o", GERBER_DIR + os.sep, BOARD])
    zip_path = os.path.join(OUT, "BlockBreaker_gerber.zip")
    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as z:
        for name in sorted(os.listdir(GERBER_DIR)):
            z.write(os.path.join(GERBER_DIR, name), name)

    # LCSC部品番号
    lcsc = {}
    with open(os.path.join(HERE, "lcsc_parts.txt"), encoding="utf-8") as f:
        for line in f:
            ref, code = line.strip().split(",")
            lcsc[ref] = code

    board = pcbnew.LoadBoard(BOARD)
    parts = [fp for fp in board.GetFootprints() if fp.GetReference() in lcsc]

    # 部品表 (同じ部品はまとめる)
    groups = {}
    for fp in parts:
        key = (fp.GetValue(), fp.GetFPID().GetLibItemName().wx_str(), lcsc[fp.GetReference()])
        groups.setdefault(key, []).append(fp.GetReference())
    with open(os.path.join(OUT, "BlockBreaker_bom.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["Comment", "Designator", "Footprint", "LCSC Part #"])
        for (value, footprint, code), refs in sorted(groups.items(), key=lambda g: g[1][0]):
            w.writerow([value, ",".join(sorted(refs)), footprint, code])

    # 部品座標 (基板左下を原点、Y軸は上向き)
    edge = board.GetBoardEdgesBoundingBox()
    half_line = EDGE_LINE_WIDTH / 2  # 外形線の太さの半分だけ外側に広がっているので補正する
    ox, oy = pcbnew.ToMM(edge.GetLeft()) + half_line, pcbnew.ToMM(edge.GetBottom()) - half_line
    with open(os.path.join(OUT, "BlockBreaker_cpl.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["Designator", "Mid X", "Mid Y", "Layer", "Rotation"])
        for fp in sorted(parts, key=lambda p: p.GetReference()):
            pos = fp.GetPosition()
            x = pcbnew.ToMM(pos.x) - ox
            y = oy - pcbnew.ToMM(pos.y)
            layer = "Bottom" if fp.GetLayer() == pcbnew.B_Cu else "Top"
            rot = fp.GetOrientationDegrees() % 360
            w.writerow([fp.GetReference(), f"{x:.3f}mm", f"{y:.3f}mm", layer, f"{rot:.0f}"])

    print("出力:", OUT)
    for name in sorted(os.listdir(OUT)):
        print("  ", name)


if __name__ == "__main__":
    main()
