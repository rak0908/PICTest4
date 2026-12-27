# ブロック崩し基板 (BlockBreaker) を生成するスクリプト
# 実行: "C:\Program Files\KiCad\10.0\bin\python.exe" gen_board.py
#
# 表面: OLEDモジュール(手はんだ)、ゴムボタン用の櫛形接点 x2
# 裏面: 表面実装部品と電池ホルダー (JLCPCBの片面実装)
# 部品配置・自動配線・GNDベタを行い、BlockBreaker.kicad_pcb を出力する。

import heapq
import math
import os
import shutil
import tempfile
from pathlib import Path

import numpy as np
import pcbnew

from kicad_tools import BOARD, HERE, LCSC_FILE, check_board

FP_LIB = Path(os.environ.get("KICAD10_FOOTPRINT_DIR", r"C:/Program Files/KiCad/10.0/share/kicad/footprints" if os.name == "nt" else "/usr/share/kicad/footprints"))
EDGE_LINE_WIDTH = 0.1

# ---- 基板寸法 (mm、基板左上を原点とし、表から見た座標) ----
OX, OY = 100.0, 100.0          # KiCad上での基板原点
W, H = 34.0, 54.0              # 基板サイズ
CORNER_R = 2.0                 # 角の丸み
HOLE_INSET = 2.6               # ネジ穴 (M2) の端からの距離

# ---- 設計ルール (JLCPCB標準仕様に余裕を持たせた値) ----
CLR = 0.2                      # 導体間クリアランス
ROUTE_MARGIN = 0.08            # 自動配線の格子誤差に対する余裕
EDGE_CLR = 0.5                 # 基板外形からの距離
VIA_D, VIA_DRILL = 0.6, 0.3
SIGNAL_W, POWER_W = 0.25, 0.4
GRID = 0.2                     # 自動配線の格子間隔

# ---- OLEDモジュール (0.96インチ 4ピン I2C、ピンを右側にして実装) ----
OLED_W, OLED_H = 27.5, 27.8
OLED_X0, OLED_Y0 = (W - OLED_W) / 2, 5.0
OLED_PIN_X = OLED_X0 + OLED_W - 1.3
OLED_PIN_Y0 = OLED_Y0 + OLED_H / 2 - 2.54 * 1.5   # 1番ピン(GND)が一番上

# ---- ゴムボタン接点 ----
CONTACT_SIZE = 7.0             # 接点の一辺
CONTACT_Y = 40.0
CONTACT_LX, CONTACT_RX = 8.5, W - 8.5
FINGER_W, FINGER_GAP = 0.4, 0.3

# ---- ICSP (PICkit) 端子 ----
ICSP_Y = H - 3.5
ICSP_X0 = W / 2 - 2.54 * 2.5

LCSC = {}  # リファレンス -> LCSC部品番号 (BOM用)


def mm(v):
    return pcbnew.FromMM(v)


def pt(x, y):
    return pcbnew.VECTOR2I(mm(OX + x), mm(OY + y))


# 配線や検査が失敗したときに既存の基板を変更しない
stage = tempfile.TemporaryDirectory(dir=HERE)
draft = Path(stage.name) / BOARD.name
project = BOARD.with_suffix(".kicad_pro")
shutil.copyfile(project, draft.with_suffix(".kicad_pro"))
board = pcbnew.NewBoard(str(draft))
ds = board.GetDesignSettings()
ds.SetCopperLayerCount(2)
ds.m_TrackMinWidth = mm(0.2)
ds.m_ViasMinSize = mm(0.5)
ds.m_MinThroughDrill = mm(0.3)
ds.m_CopperEdgeClearance = mm(0.3)
ds.m_HoleClearance = mm(0.25)
# ビアはレジストで覆う (電池ホルダーの金属やゴムボタンとの接触を防ぐ)
ds.m_TentViasFront = True
ds.m_TentViasBack = True

nets = {}


def net(name):
    if name not in nets:
        n = pcbnew.NETINFO_ITEM(board, name)
        board.Add(n)
        nets[name] = n
    return nets[name]


# ---------------------------------------------------------------- 基板外形
def edge_cuts():
    r = CORNER_R
    lines = [((r, 0), (W - r, 0)), ((W, r), (W, H - r)), ((W - r, H), (r, H)), ((0, H - r), (0, r))]
    for (x1, y1), (x2, y2) in lines:
        s = pcbnew.PCB_SHAPE(board, pcbnew.SHAPE_T_SEGMENT)
        s.SetStart(pt(x1, y1)); s.SetEnd(pt(x2, y2))
        s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(mm(EDGE_LINE_WIDTH))
        board.Add(s)
    k = r * (1 - math.sqrt(0.5))
    arcs = [((0, r), (k, k), (r, 0)), ((W - r, 0), (W - k, k), (W, r)),
            ((W, H - r), (W - k, H - k), (W - r, H)), ((r, H), (k, H - k), (0, H - r))]
    for a, b, c in arcs:
        s = pcbnew.PCB_SHAPE(board, pcbnew.SHAPE_T_ARC)
        s.SetArcGeometry(pt(*a), pt(*b), pt(*c))
        s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(mm(EDGE_LINE_WIDTH))
        board.Add(s)


# ---------------------------------------------------------------- 部品
def place(lib, name, ref, value, x, y, rot=0, back=False, lcsc=None, pads=None, dnp=False):
    library = FP_LIB / (lib + ".pretty")
    if not library.is_dir():
        raise FileNotFoundError(library)
    fp = pcbnew.FootprintLoad(str(library), name)
    if fp is None:
        raise ValueError(f"{ref}: フットプリントが見つかりません: {lib}/{name}")
    fp.SetReference(ref)
    fp.SetValue(value)
    board.Add(fp)
    fp.SetOrientationDegrees(rot)
    fp.SetPosition(pt(x, y))
    if back:
        fp.Flip(pt(x, y), pcbnew.FLIP_DIRECTION_LEFT_RIGHT)
        # 裏面は部品が密集するため部品番号は印刷しない (組立図は Fab 層で確認できる)
        fp.Reference().SetVisible(False)
    if pads:
        missing = pads.keys() - {p.GetNumber() for p in fp.Pads()}
        if missing:
            raise ValueError(f"{ref}: 接続先パッドがありません: {sorted(missing)}")
        for p in fp.Pads():
            n = pads.get(p.GetNumber())
            if n:
                p.SetNet(net(n))
    if lcsc:
        LCSC[ref] = lcsc
    if dnp:
        fp.SetExcludedFromBOM(True)
        fp.SetExcludedFromPosFiles(True)
    return fp


def contact_footprint(ref, x, y, signal, signal_left):
    # ゴムボタン(導電カーボン)用の櫛形接点。信号側の櫛を基板の外側、GND側の櫛を内側に向ける
    fp = pcbnew.FOOTPRINT(board)
    fp.SetReference(ref)
    fp.SetValue("RubberContact")
    fp.SetFPID(pcbnew.LIB_ID("BlockBreaker", "RubberContact_7x7"))
    board.Add(fp)
    fp.SetPosition(pt(x, y))
    fp.SetExcludedFromBOM(True)
    fp.SetExcludedFromPosFiles(True)
    fp.SetAllowSolderMaskBridges(True)  # 櫛の信号側とGND側を1つのレジスト開口に入れるため
    half = CONTACT_SIZE / 2
    layers = pcbnew.LSET()
    layers.AddLayer(pcbnew.F_Cu)
    layers.AddLayer(pcbnew.F_Mask)

    def add_pad(number, cx, cy, sx, sy, netname):
        p = pcbnew.PAD(fp)
        p.SetNumber(number)
        p.SetAttribute(pcbnew.PAD_ATTRIB_SMD)
        p.SetShape(pcbnew.PAD_SHAPE_RECT)
        p.SetLayerSet(layers)
        p.SetSize(pcbnew.VECTOR2I(mm(sx), mm(sy)))
        fp.Add(p)
        p.SetPosition(pt(x + cx, y + cy))
        p.SetNet(net(netname))

    spine = FINGER_W
    sx = -1 if signal_left else 1   # 信号側の櫛の向き
    add_pad("1", sx * (half - spine / 2), 0, spine, CONTACT_SIZE, signal)
    add_pad("2", -sx * (half - spine / 2), 0, spine, CONTACT_SIZE, "GND")
    pitch = FINGER_W + FINGER_GAP
    count = int((CONTACT_SIZE - FINGER_W) / pitch) + 1
    top = -half + FINGER_W / 2
    finger_len = CONTACT_SIZE - spine - FINGER_GAP
    for i in range(count):
        fy = top + i * pitch
        if i % 2 == 0:
            add_pad("1", sx * (half - finger_len / 2), fy, finger_len, FINGER_W, signal)
        else:
            add_pad("2", -sx * (half - finger_len / 2), fy, finger_len, FINGER_W, "GND")

    # 接点全体をレジストなしにする (櫛の隙間も露出させる)
    m = pcbnew.PCB_SHAPE(fp, pcbnew.SHAPE_T_RECT)
    m.SetStart(pt(x - half - 0.2, y - half - 0.2)); m.SetEnd(pt(x + half + 0.2, y + half + 0.2))
    m.SetLayer(pcbnew.F_Mask); m.SetFilled(True); m.SetWidth(0)
    fp.Add(m)
    # ゴムボタンの外形目安 (シルク)
    c = pcbnew.PCB_SHAPE(fp, pcbnew.SHAPE_T_CIRCLE)
    c.SetCenter(pt(x, y)); c.SetEnd(pt(x + half * math.sqrt(2) + 0.5, y))
    c.SetLayer(pcbnew.F_SilkS); c.SetWidth(mm(0.15))
    fp.Add(c)
    fp.Reference().SetVisible(False)
    fp.Value().SetVisible(False)
    return fp


def rule_area(x0, y0, x1, y1, layer_ids):
    z = pcbnew.ZONE(board)
    z.SetIsRuleArea(True)
    ls = pcbnew.LSET()
    for l in layer_ids:
        ls.AddLayer(l)
    z.SetLayerSet(ls)
    z.SetDoNotAllowZoneFills(True)
    z.SetDoNotAllowTracks(False)
    z.SetDoNotAllowVias(False)
    z.SetDoNotAllowPads(False)
    z.SetDoNotAllowFootprints(False)
    ol = z.Outline()
    ol.NewOutline()
    for px, py in ((x0, y0), (x1, y0), (x1, y1), (x0, y1)):
        ol.Append(mm(OX + px), mm(OY + py))
    board.Add(z)


def text(s, x, y, layer=pcbnew.F_SilkS, size=1.0, rot=0):
    t = pcbnew.PCB_TEXT(board)
    t.SetText(s)
    t.SetPosition(pt(x, y))
    t.SetLayer(layer)
    t.SetTextSize(pcbnew.VECTOR2I(mm(size), mm(size)))
    t.SetTextThickness(mm(size * 0.15))
    t.SetTextAngleDegrees(rot)
    if layer in (pcbnew.B_SilkS,):
        t.SetMirrored(True)
    board.Add(t)


def silk_rect(x0, y0, x1, y1, layer=pcbnew.F_SilkS):
    s = pcbnew.PCB_SHAPE(board, pcbnew.SHAPE_T_RECT)
    s.SetStart(pt(x0, y0)); s.SetEnd(pt(x1, y1))
    s.SetLayer(layer); s.SetWidth(mm(0.15))
    board.Add(s)


edge_cuts()

# 表面 (手はんだ・実装なし)
place("Connector_PinHeader_2.54mm", "PinHeader_1x04_P2.54mm_Vertical", "J1", "OLED_SSD1306",
      OLED_PIN_X, OLED_PIN_Y0, pads={"1": "GND", "2": "VDD", "3": "SCL", "4": "SDA"}, dnp=True)
place("Connector_PinHeader_2.54mm", "PinHeader_1x06_P2.54mm_Vertical", "J2", "ICSP",
      ICSP_X0, ICSP_Y, rot=90,
      pads={"1": "MCLR", "2": "VDD", "3": "GND", "4": "PGD", "5": "PGC"}, dnp=True)
contact_footprint("SW1", CONTACT_LX, CONTACT_Y, "LBTN", signal_left=True)
contact_footprint("SW2", CONTACT_RX, CONTACT_Y, "RBTN", signal_left=False)
for i, (hx, hy) in enumerate(((HOLE_INSET, HOLE_INSET), (W - HOLE_INSET, HOLE_INSET),
                              (HOLE_INSET, H - HOLE_INSET), (W - HOLE_INSET, H - HOLE_INSET))):
    place("MountingHole", "MountingHole_2.2mm_M2", f"H{i + 1}", "M2", hx, hy, dnp=True)

# 裏面 (JLCPCB実装)
# 電池は部品のない基板上端側から差し込めるよう、ホルダーの開口部を上に向ける
place("Battery", "BatteryHolder_Keystone_3034_1x20mm", "BT1", "CR2032", 15.3, 18.9, rot=180, back=True,
      lcsc="C5213768", pads={"1": "VDD", "2": "GND"})
place("Package_SO", "SOIC-14_3.9x8.7mm_P1.27mm", "U1", "PIC16F18326-I/SL", 15.5, 38.5, rot=90, back=True,
      lcsc="C640974",
      pads={"1": "VDD", "2": "SOUND", "4": "MCLR", "5": "LBTN", "8": "SDA", "9": "SCL",
            "10": "RBTN", "12": "PGC", "13": "PGD", "14": "GND"})
place("Buzzer_Beeper", "MagneticBuzzer_CUI_CMT-8504-100-SMT", "BZ1", "MLT-8530", 28.0, 38.0, back=True,
      lcsc="C94599", pads={"1": "BZP", "2": "BZN"})
place("Package_TO_SOT_SMD", "SOT-23", "Q1", "MMBT3904", 24.4, 45.4, back=True, lcsc="C20526",
      pads={"1": "BASE", "2": "GND", "3": "BZN"})
place("Diode_SMD", "D_SOD-123", "D1", "1N4148W", 29.2, 45.0, back=True, lcsc="C81598",
      pads={"1": "BZP", "2": "BZN"})

R, C = ("Resistor_SMD", "R_0603_1608Metric"), ("Capacitor_SMD", "C_0603_1608Metric")
place(*R, "R1", "10k", 8.0, 46.8, back=True, lcsc="C25804", pads={"1": "MCLR", "2": "VDD"})
place(*R, "R2", "4.7k", 21.6, 31.4, rot=90, back=True, lcsc="C23162", pads={"1": "SCL", "2": "VDD"})
place(*R, "R3", "4.7k", 23.2, 31.4, rot=90, back=True, lcsc="C23162", pads={"1": "SDA", "2": "VDD"})
place(*R, "R4", "330", 21.4, 44.6, rot=90, back=True, lcsc="C23138", pads={"1": "SOUND", "2": "BASE"})
place(*R, "R5", "33", 29.2, 47.4, back=True, lcsc="C23140", pads={"1": "VDD", "2": "BZP"})
place(*C, "C1", "100n", 21.4, 38.5, rot=90, back=True, lcsc="C14663", pads={"1": "VDD", "2": "GND"})
place(*C, "C2", "100n", 31.6, 27.0, rot=90, back=True, lcsc="C14663", pads={"1": "VDD", "2": "GND"})
place(*C, "C3", "4.7u", 29.8, 27.0, rot=90, back=True, lcsc="C19666", pads={"1": "VDD", "2": "GND"})
place(*C, "C4", "100n", 7.0, 32.6, back=True, lcsc="C14663", pads={"1": "LBTN", "2": "GND"})
place(*C, "C5", "100n", 14.5, 32.8, back=True, lcsc="C14663", pads={"1": "RBTN", "2": "GND"})
place(*C, "C6", "4.7u", 3.6, 32.6, rot=90, back=True, lcsc="C19666", pads={"1": "VDD", "2": "GND"})

# ゴムボタン接点の上には配線・ビア・ベタを置かない
for cx in (CONTACT_LX, CONTACT_RX):
    h = CONTACT_SIZE / 2 + 0.2
    rule_area(cx - h, CONTACT_Y - h, cx + h, CONTACT_Y + h, [pcbnew.F_Cu])

# ---------------------------------------------------------------- 自動配線
NX, NY = int(round(W / GRID)) + 1, int(round(H / GRID)) + 1
GX = np.arange(NX) * GRID
GY = np.arange(NY) * GRID
LAYERS = (pcbnew.F_Cu, pcbnew.B_Cu)

# 障害物: (kind, layers(tuple of 0/1), net, params...)
obstacles = []


def to_local(v):
    return pcbnew.ToMM(v.x) - OX, pcbnew.ToMM(v.y) - OY


def pad_layers(p):
    ls = p.GetLayerSet()
    out = []
    if ls.Contains(pcbnew.F_Cu):
        out.append(0)
    if ls.Contains(pcbnew.B_Cu):
        out.append(1)
    return tuple(out)


def collect_pads():
    for fp in board.GetFootprints():
        for p in fp.Pads():
            bb = p.GetBoundingBox()
            x0, y0 = to_local(bb.GetOrigin())
            x1, y1 = x0 + pcbnew.ToMM(bb.GetWidth()), y0 + pcbnew.ToMM(bb.GetHeight())
            netname = p.GetNetname() or None
            round_r = 0.0
            if p.GetShape(pcbnew.F_Cu) == pcbnew.PAD_SHAPE_CIRCLE:
                round_r = (x1 - x0) / 2
            lay = pad_layers(p)
            if p.GetAttribute() == pcbnew.PAD_ATTRIB_NPTH:
                # ネジ穴は全層で避ける
                cx, cy = to_local(p.GetPosition())
                obstacles.append(("circle", (0, 1), None, cx, cy, pcbnew.ToMM(p.GetDrillSize().x) / 2 + 0.3))
                continue
            obstacles.append(("rect", lay, netname, (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2,
                              round_r, fp.GetReference(), p.GetNumber(),
                              p.GetAttribute() == pcbnew.PAD_ATTRIB_PTH))


collect_pads()
# ゴムボタン接点の内部は全ネット通行禁止 (両端の背骨部分からだけ接続する)
for cx in (CONTACT_LX, CONTACT_RX):
    inner = CONTACT_SIZE / 2 - FINGER_W - 0.05
    obstacles.append(("keep", (0,), None, cx, CONTACT_Y, inner, CONTACT_SIZE / 2 + 0.2))
    # 接点エリアにはビア禁止
    obstacles.append(("viakeep", (0, 1), None, cx, CONTACT_Y, CONTACT_SIZE / 2 + 0.5, CONTACT_SIZE / 2 + 0.5))


def rect_dist(cx, cy, hw, hh, r, X, Y):
    # 角丸矩形までの符号付き距離 (内側は負)
    qx = np.abs(X - cx) - (hw - r)
    qy = np.abs(Y - cy) - (hh - r)
    outside = np.hypot(np.maximum(qx, 0), np.maximum(qy, 0))
    inside = np.minimum(np.maximum(qx, qy), 0)
    return outside + inside - r


def seg_dist(x1, y1, x2, y2, X, Y):
    vx, vy = x2 - x1, y2 - y1
    L2 = vx * vx + vy * vy
    if L2 == 0:
        return np.hypot(X - x1, Y - y1)
    t = np.clip(((X - x1) * vx + (Y - y1) * vy) / L2, 0, 1)
    return np.hypot(X - (x1 + t * vx), Y - (y1 + t * vy))


def window(x0, y0, x1, y1):
    i0 = max(int(math.floor(x0 / GRID)), 0); i1 = min(int(math.ceil(x1 / GRID)) + 1, NX)
    j0 = max(int(math.floor(y0 / GRID)), 0); j1 = min(int(math.ceil(y1 / GRID)) + 1, NY)
    X, Y = np.meshgrid(GX[i0:i1], GY[j0:j1], indexing="ij")
    return (slice(i0, i1), slice(j0, j1)), X, Y


def obstacle_mask(o, inflate):
    # 障害物から inflate 未満の距離にある格子点を返す
    kind = o[0]
    if kind == "rect":
        _, lay, n, cx, cy, hw, hh, r = o[:8]
        e = inflate + max(hw, hh)
        sl, X, Y = window(cx - e, cy - e, cx + e, cy + e)
        return sl, rect_dist(cx, cy, hw, hh, r, X, Y) < inflate
    if kind in ("keep", "viakeep"):
        _, lay, n, cx, cy, hw, hh = o
        sl, X, Y = window(cx - hw - inflate, cy - hh - inflate, cx + hw + inflate, cy + hh + inflate)
        return sl, rect_dist(cx, cy, hw, hh, 0, X, Y) < inflate
    if kind == "circle":
        _, lay, n, cx, cy, r = o
        e = inflate + r
        sl, X, Y = window(cx - e, cy - e, cx + e, cy + e)
        return sl, np.hypot(X - cx, Y - cy) - r < inflate
    if kind == "seg":
        _, lay, n, x1, y1, x2, y2, hwid = o
        e = inflate + hwid
        sl, X, Y = window(min(x1, x2) - e, min(y1, y2) - e, max(x1, x2) + e, max(y1, y2) + e)
        return sl, seg_dist(x1, y1, x2, y2, X, Y) - hwid < inflate
    raise ValueError(kind)


def edge_block(half):
    X, Y = np.meshgrid(GX, GY, indexing="ij")
    m = EDGE_CLR + half
    return (X < m) | (X > W - m) | (Y < m) | (Y > H - m)


def build_blocked(netname, half):
    edge = edge_block(half)
    blocked = [edge, edge.copy()]
    via_ok = ~edge_block(VIA_D / 2)
    for o in obstacles:
        kind, lay, n = o[0], o[1], o[2]
        if kind == "viakeep":
            sl, m = obstacle_mask(o, 0.0)
            via_ok[sl] &= ~m
            continue
        own = (n is not None and n == netname)
        if not own:
            sl, m = obstacle_mask(o, (0 if kind == "keep" else CLR + ROUTE_MARGIN) + half)
            for l in lay:
                blocked[l][sl] |= m
            sl, m = obstacle_mask(o, (0 if kind == "keep" else CLR + ROUTE_MARGIN) + VIA_D / 2)
            via_ok[sl] &= ~m
        elif kind == "rect":
            # 自ネットのパッドの中や近くにはビアを打たない
            sl, m = obstacle_mask(o, CLR + VIA_D / 2)
            via_ok[sl] &= ~m
    via_ok &= ~blocked[0] & ~blocked[1]
    return blocked, via_ok


def pad_cells(o):
    _, lay, n, cx, cy, hw, hh, r = o[:8]
    sl, X, Y = window(cx - hw, cy - hh, cx + hw, cy + hh)
    inside = rect_dist(cx, cy, hw, hh, r, X, Y) < -0.05
    cells = []
    ii, jj = np.nonzero(inside)
    for a, b in zip(ii, jj):
        for l in lay:
            cells.append((l, int(sl[0].start + a), int(sl[1].start + b)))
    return cells


DIRS = [(1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0), (-1, -1), (0, -1), (1, -1)]
VIA_COST = 14.0


def astar(sources, targets, blocked, via_ok, goal_xy):
    gx, gy = goal_xy
    tset = set(targets)

    def h(i, j):
        dx, dy = abs(i - gx), abs(j - gy)
        return max(dx, dy) + (math.sqrt(2) - 1) * min(dx, dy)

    best = {}
    heap = []
    for s in sources:
        l, i, j = s
        if blocked[l][i, j]:
            continue
        st = (l, i, j, 8)
        if st in best:
            continue
        best[st] = 0.0
        heapq.heappush(heap, (h(i, j), 0.0, st, None))
    parent = {}
    while heap:
        f, g, st, par = heapq.heappop(heap)
        if st in parent:
            continue
        parent[st] = par
        l, i, j, d = st
        if (l, i, j) in tset:
            path = []
            cur = st
            while cur is not None:
                path.append(cur[:3])
                cur = parent[cur]
            return path[::-1]
        for nd, (di, dj) in enumerate(DIRS):
            ni, nj = i + di, j + dj
            if not (0 <= ni < NX and 0 <= nj < NY) or blocked[l][ni, nj]:
                continue
            step = 1.0 if di == 0 or dj == 0 else math.sqrt(2)
            if d != 8 and d != nd:
                turn = min((nd - d) % 8, (d - nd) % 8)
                step += 0.6 if turn == 1 else 3.0
            ns = (l, ni, nj, nd)
            ng = g + step
            if ng < best.get(ns, 1e18):
                best[ns] = ng
                heapq.heappush(heap, (ng + h(ni, nj), ng, ns, st))
        if via_ok[i, j]:
            ns = (1 - l, i, j, 8)
            ng = g + VIA_COST
            if not blocked[1 - l][i, j] and ng < best.get(ns, 1e18):
                best[ns] = ng
                heapq.heappush(heap, (ng + h(i, j), ng, ns, st))
    return None


placed_tracks = []  # [PCB_TRACK, 層, 始点格子, 終点格子, ネット]


def add_track(l, a, b, half, netname):
    t = pcbnew.PCB_TRACK(board)
    t.SetStart(pt(a[0] * GRID, a[1] * GRID)); t.SetEnd(pt(b[0] * GRID, b[1] * GRID))
    t.SetWidth(mm(half * 2)); t.SetLayer(LAYERS[l]); t.SetNet(net(netname))
    board.Add(t)
    placed_tracks.append([t, l, tuple(a), tuple(b), netname])
    obstacles.append(("seg", (l,), netname, a[0] * GRID, a[1] * GRID, b[0] * GRID, b[1] * GRID, half))


def split_track_at(l, c, netname):
    # 既存配線の途中に接続する場合、その点で配線を2本に分けて端点どうしで接続させる
    for rec in placed_tracks:
        t, tl, a, b, n = rec
        if tl != l or n != netname or c in (a, b):
            continue
        # c が a-b の線分上 (格子上の直線または45度) にあるか
        dx, dy = b[0] - a[0], b[1] - a[1]
        cx, cy = c[0] - a[0], c[1] - a[1]
        if dx * cy - dy * cx != 0:
            continue
        if not (min(a[0], b[0]) <= c[0] <= max(a[0], b[0]) and min(a[1], b[1]) <= c[1] <= max(a[1], b[1])):
            continue
        t.SetEnd(pt(c[0] * GRID, c[1] * GRID))
        rec[3] = c
        add_track(l, c, b, pcbnew.ToMM(t.GetWidth()) / 2, netname)
        return


def add_via(i, j, netname):
    v = pcbnew.PCB_VIA(board)
    v.SetPosition(pt(i * GRID, j * GRID))
    v.SetViaType(pcbnew.VIATYPE_THROUGH)
    v.SetLayerPair(pcbnew.F_Cu, pcbnew.B_Cu)
    v.SetWidth(mm(VIA_D)); v.SetDrill(mm(VIA_DRILL)); v.SetNet(net(netname))
    board.Add(v)
    obstacles.append(("circle", (0, 1), netname, i * GRID, j * GRID, VIA_D / 2))


def emit_path(path, half, netname):
    split_track_at(path[0][0], (path[0][1], path[0][2]), netname)
    split_track_at(path[-1][0], (path[-1][1], path[-1][2]), netname)
    cells = []  # 経路上の格子点 (後続の接続元になる)
    run = [path[0]]
    for p in path[1:]:
        if p[0] != run[-1][0]:
            flush_run(run, half, netname)
            add_via(p[1], p[2], netname)
            run = [p]
        else:
            run.append(p)
        cells.append(p)
    flush_run(run, half, netname)
    return path


def flush_run(run, half, netname):
    if len(run) < 2:
        return
    l = run[0][0]
    pts = [(p[1], p[2]) for p in run]
    start = pts[0]
    prev = pts[0]
    dirv = None
    for q in pts[1:]:
        d = (q[0] - prev[0], q[1] - prev[1])
        if dirv is not None and d != dirv:
            add_track(l, start, prev, half, netname)
            start = prev
        dirv = d
        prev = q
    add_track(l, start, prev, half, netname)


def route_net(netname, width):
    half = width / 2
    pads = [o for o in obstacles if o[0] == "rect" and o[2] == netname]
    groups = {}
    for o in pads:
        # ゴムボタン接点の櫛は同じ番号のパッドが重なって1つの電極になっているので、まとめて1端子とみなす
        key = (o[8], o[9]) if o[8].startswith("SW") else (o[8], o[9], o[3], o[4])
        groups.setdefault(key, []).append(o)
    terms = list(groups.values())
    if len(terms) < 2:
        raise ValueError(f"{netname}: 配線先の端子が足りません")
    tree = []
    for o in terms[0]:
        tree += pad_cells(o)
    remaining = terms[1:]
    # このループで増えるのは同一ネットの線とビアだけで、禁止領域は変わらない
    blocked, via_ok = build_blocked(netname, half)
    while remaining:
        if not tree:
            raise ValueError(f"{netname}: 配線の始点がありません")
        # 木に最も近い端子から接続する
        def dist_to_tree(g):
            return min(math.hypot(o[3] - c[1] * GRID, o[4] - c[2] * GRID) for o in g for c in tree[::7])
        g = min(remaining, key=dist_to_tree)
        remaining.remove(g)
        targets = []
        for o in g:
            targets += pad_cells(o)
        goal = (g[0][3] / GRID, g[0][4] / GRID)
        path = astar(tree, targets, blocked, via_ok, goal)
        if path is None:
            free_src = sum(1 for c in tree if not blocked[c[0]][c[1], c[2]])
            free_dst = sum(1 for c in targets if not blocked[c[0]][c[1], c[2]])
            raise RuntimeError(f"配線失敗: {netname} -> {g[0][8]}.{g[0][9]} (出発点 {free_src}/{len(tree)}, 到着点 {free_dst}/{len(targets)})")
        emit_path(path, half, netname)
        tree += path + targets


ROUTE_ORDER = [
    ("LBTN", SIGNAL_W), ("RBTN", SIGNAL_W), ("PGD", SIGNAL_W), ("PGC", SIGNAL_W), ("MCLR", SIGNAL_W),
    ("SDA", SIGNAL_W), ("SCL", SIGNAL_W), ("SOUND", SIGNAL_W), ("BASE", SIGNAL_W),
    ("BZN", POWER_W), ("BZP", POWER_W), ("VDD", POWER_W),
]
for name, w in ROUTE_ORDER:
    print("配線中:", name)
    route_net(name, w)


def drop_via(netname, o, half, blocked, via_ok):
    # パッドから同じ層で最寄りのビア設置可能点まで配線し、ビアで反対面のベタへ落とす
    layer = o[1][0]
    dist = {}
    heap = []
    for (l, i, j) in pad_cells(o):
        if l == layer and not blocked[l][i, j]:
            dist[(i, j)] = 0.0
            heapq.heappush(heap, (0.0, (i, j), None))
    parent = {}
    while heap:
        d, c, par = heapq.heappop(heap)
        if c in parent:
            continue
        parent[c] = par
        if via_ok[c]:
            path = []
            cur = c
            while cur is not None:
                path.append((layer, cur[0], cur[1]))
                cur = parent[cur]
            path.reverse()
            flush_run(path, half, netname)
            add_via(c[0], c[1], netname)
            return True
        for di, dj in DIRS:
            n = (c[0] + di, c[1] + dj)
            if not (0 <= n[0] < NX and 0 <= n[1] < NY) or blocked[layer][n]:
                continue
            nd = d + (1.0 if di == 0 or dj == 0 else math.sqrt(2))
            if nd < dist.get(n, 1e18):
                dist[n] = nd
                heapq.heappush(heap, (nd, n, c))
    return False


print("GNDビア配置中")
# GND 配線とステッチングでも、同一ネットの禁止領域は一度だけ求める
blocked, via_ok = build_blocked("GND", POWER_W / 2)
done = set()
for o in [o for o in obstacles if o[0] == "rect" and o[2] == "GND"]:
    ref, num, is_th = o[8], o[9], o[10]
    # スルーホールは両面のベタに直接つながる。電池の-極は裏面ベタに直接つながる
    if is_th or ref == "BT1" or (ref, num) in done:
        continue
    if ref.startswith("SW") and o[6] < CONTACT_SIZE / 2 - 0.01:
        continue  # 櫛の指は背骨(縦長のパッド)から引き出す
    done.add((ref, num))
    if not drop_via("GND", o, POWER_W / 2, blocked, via_ok):
        raise RuntimeError(f"GNDビア配置失敗: {ref}.{num}")

# ベタ同士をつなぐステッチングビア (空いている場所に約4mm間隔で配置)
bt = [o for o in obstacles if o[0] == "rect" and o[8] == "BT1"]
bx0 = min(o[3] - o[5] for o in bt) - 1.0; bx1 = max(o[3] + o[5] for o in bt) + 1.0
by0 = min(o[4] - o[6] for o in bt) - 1.0; by1 = max(o[4] + o[6] for o in bt) + 1.0
step = int(round(4.0 / GRID))
for i in range(step // 2, NX, step):
    for j in range(step // 2, NY, step):
        x, y = i * GRID, j * GRID
        if bx0 <= x <= bx1 and by0 <= y <= by1:
            continue  # 電池ホルダーの下には置かない
        if via_ok[i, j]:
            add_via(i, j, "GND")

# ---------------------------------------------------------------- GNDベタ (両面)
for layer in LAYERS:
    z = pcbnew.ZONE(board)
    z.SetLayer(layer)
    z.SetNet(net("GND"))
    z.SetLocalClearance(mm(0.3))
    z.SetMinThickness(mm(0.25))
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
    z.SetThermalReliefGap(mm(0.3))
    ol = z.Outline()
    ol.NewOutline()
    for px, py in ((0, 0), (W, 0), (W, H), (0, H)):
        ol.Append(mm(OX + px), mm(OY + py))
    board.Add(z)

# ---------------------------------------------------------------- シルク
silk_rect(OLED_X0, OLED_Y0, OLED_X0 + OLED_W, OLED_Y0 + OLED_H, layer=pcbnew.F_Fab)  # モジュール外形 (印刷なし)
text("OLED 0.96in", OLED_X0 + OLED_W / 2 - 1.5, OLED_Y0 + 3.0, size=1.0)
for k, lab in enumerate(("GND", "VCC", "SCL", "SDA")):
    text(lab, OLED_PIN_X - 3.2, OLED_PIN_Y0 + 2.54 * k, size=0.8)
text("L", CONTACT_LX, CONTACT_Y - CONTACT_SIZE / 2 * math.sqrt(2) - 1.6, size=1.2)
text("R", CONTACT_RX, CONTACT_Y - CONTACT_SIZE / 2 * math.sqrt(2) - 1.6, size=1.2)
text("ICSP 1:MCLR 2:VDD 3:GND 4:PGD 5:PGC", W / 2, ICSP_Y - 2.2, size=0.8)
text("BlockBreaker", W / 2, 2.0, size=1.0)
text("JLCJLCJLCJLC", W / 2, OLED_Y0 + OLED_H / 2 + 4, size=0.8)
text("CR2032 (+)", 15.3, 31.2, layer=pcbnew.B_SilkS, size=0.8)

if not pcbnew.SaveBoard(str(draft), board):
    raise OSError(f"基板を保存できません: {draft}")

parts = draft.with_name(LCSC_FILE.name)
with parts.open("w", encoding="utf-8") as f:
    for ref, code in sorted(LCSC.items()):
        f.write(f"{ref},{code}\n")

# 基板を開き直して設計規則を適用してからベタを張り、未配線と違反を検査する
check_board(draft, stage.name, refill=True)
draft.replace(BOARD)
draft.with_suffix(".kicad_pro").replace(project)
parts.replace(LCSC_FILE)
stage.cleanup()
print("保存:", BOARD)
