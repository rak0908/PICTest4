# 基板の表面・裏面を簡易的にPNGへ描画する確認用スクリプト (表から見た向きで描く)
# 実行: "C:\Program Files\KiCad\10.0\bin\python.exe" render_png.py BlockBreaker.kicad_pcb 出力先フォルダ

import os
import sys

import pcbnew
from PIL import Image, ImageDraw

SCALE = 24  # 1mmあたりのピクセル数


def main(path, outdir):
    board = pcbnew.LoadBoard(path)
    bb = board.GetBoardEdgesBoundingBox()
    x0, y0 = pcbnew.ToMM(bb.GetX()), pcbnew.ToMM(bb.GetY())
    w, h = pcbnew.ToMM(bb.GetWidth()), pcbnew.ToMM(bb.GetHeight())

    def p(v):
        return ((pcbnew.ToMM(v.x) - x0 + 1) * SCALE, (pcbnew.ToMM(v.y) - y0 + 1) * SCALE)

    for side, cu, silk, color in (("front", pcbnew.F_Cu, pcbnew.F_SilkS, (200, 60, 60)),
                                  ("back", pcbnew.B_Cu, pcbnew.B_SilkS, (60, 90, 200))):
        img = Image.new("RGB", (int((w + 2) * SCALE), int((h + 2) * SCALE)), (20, 60, 30))
        d = ImageDraw.Draw(img)
        # ベタ
        for z in board.Zones():
            if z.GetIsRuleArea() or not z.IsOnLayer(cu):
                continue
            polys = z.GetFilledPolysList(cu)
            for i in range(polys.OutlineCount()):
                ol = polys.Outline(i)
                pts = [p(ol.CPoint(k)) for k in range(ol.PointCount())]
                if len(pts) > 2:
                    d.polygon(pts, fill=tuple(c // 2 for c in color))
                for hidx in range(polys.HoleCount(i)):
                    hole = polys.Hole(i, hidx)
                    hp = [p(hole.CPoint(k)) for k in range(hole.PointCount())]
                    if len(hp) > 2:
                        d.polygon(hp, fill=(20, 60, 30))
        # 配線
        for t in board.GetTracks():
            if t.GetClass() == "PCB_VIA":
                c = p(t.GetPosition()); r = pcbnew.ToMM(t.GetWidth(pcbnew.F_Cu)) / 2 * SCALE
                d.ellipse([c[0] - r, c[1] - r, c[0] + r, c[1] + r], fill=(220, 200, 80))
                continue
            if t.GetLayer() != cu:
                continue
            d.line([p(t.GetStart()), p(t.GetEnd())], fill=color, width=max(1, int(pcbnew.ToMM(t.GetWidth()) * SCALE)))
        # パッド
        for fp in board.GetFootprints():
            for pad in fp.Pads():
                if not pad.IsOnLayer(cu):
                    continue
                poly = pad.GetEffectivePolygon(cu)
                for i in range(poly.OutlineCount()):
                    ol = poly.Outline(i)
                    d.polygon([p(ol.CPoint(k)) for k in range(ol.PointCount())], fill=(230, 180, 60))
                if pad.HasHole():
                    c = p(pad.GetPosition()); r = pcbnew.ToMM(pad.GetDrillSize().x) / 2 * SCALE
                    d.ellipse([c[0] - r, c[1] - r, c[0] + r, c[1] + r], fill=(0, 0, 0))
            ref = fp.Reference()
            if fp.GetLayer() == cu or (side == "front" and fp.GetLayer() == pcbnew.F_Cu):
                c = p(fp.GetPosition())
                d.text((c[0] + 4, c[1] - 14), fp.GetReference(), fill=(255, 255, 255))
        # 外形
        for dr in board.GetDrawings():
            if dr.GetLayer() == pcbnew.Edge_Cuts and dr.GetShape() == pcbnew.SHAPE_T_SEGMENT:
                d.line([p(dr.GetStart()), p(dr.GetEnd())], fill=(255, 255, 0), width=2)
        img.save(os.path.join(outdir, f"{side}.png"))
    print("ok")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
