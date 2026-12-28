"""OpenSCAD と同じ基板寸法を読み込む。座標と単位は dimensions.scad に従う。"""

import re
from pathlib import Path


def read_dimensions(path):
    values = {}
    for index, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        line = line.partition("//")[0].strip()
        if not line:
            continue
        match = re.fullmatch(r"([A-Z][A-Z0-9_]*)\s*=\s*(\d+(?:\.\d+)?)\s*;", line)
        if not match or match[1] in values or float(match[2]) <= 0:
            raise ValueError(f"{path}:{index}: 寸法の指定が不正または重複しています")
        values[match[1]] = float(match[2])
    return values


D = read_dimensions(Path(__file__).resolve().parents[1] / "dimensions.scad")
OX, OY = 100.0, 100.0  # KiCad 上の基板左上
W, H = D["BOARD_W"], D["BOARD_H"]
CORNER_R = D["BOARD_R"]
HOLE_INSET = D["HOLE_INSET"]
CONTACT_Y = D["KEY_Y"]
CONTACT_LX, CONTACT_RX = D["KEY_INSET"], W - D["KEY_INSET"]
ICSP_Y = H - D["ICSP_BOTTOM"]
ICSP_X0 = (W - D["ICSP_PITCH"] * (D["ICSP_PINS"] - 1)) / 2
