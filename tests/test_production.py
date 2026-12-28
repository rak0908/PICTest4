"""保存済みの製造データを読み、発注時に必要な整合性を検査する。"""

import csv
import io
import shutil
import subprocess
import tempfile
import unittest
import zipfile
from collections import Counter
from pathlib import Path

import pcbnew

import export_jlcpcb as order
import dimensions as dim
import kicad_tools as kicad


class OrderTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.board = pcbnew.LoadBoard(str(order.BOARD))
        with order.LCSC_FILE.open(encoding="utf-8") as rows:
            cls.codes = order.read_lcsc(rows)

    def test_board_dimensions(self):
        def point(v):
            return round(pcbnew.ToMM(v.x) - dim.OX, 4), round(pcbnew.ToMM(v.y) - dim.OY, 4)

        w, h, r = dim.W, dim.H, dim.CORNER_R
        edge = [s for s in self.board.GetDrawings() if s.GetLayer() == pcbnew.Edge_Cuts]
        self.assertCountEqual([point(s.GetStart()) for s in edge],
                              [(0, r), (0, h-r), (r, 0), (r, h),
                               (w, r), (w, h-r), (w-r, 0), (w-r, h)])
        self.assertEqual([pcbnew.ToMM(s.GetRadius()) for s in edge
                          if s.GetShape() == pcbnew.SHAPE_T_ARC], [r] * 4)
        self.assertEqual(pcbnew.ToMM(self.board.GetDesignSettings().GetBoardThickness()), dim.D["BOARD_T"])
        parts = {f.GetReference(): f for f in self.board.GetFootprints()}
        inset = dim.HOLE_INSET
        self.assertCountEqual([point(parts[f"H{i}"].GetPosition()) for i in range(1, 5)],
                              [(x, y) for x in (inset, w-inset) for y in (inset, h-inset)])
        self.assertEqual(point(parts["BZ1"].GetPosition()), (dim.D["BUZZER_X"], dim.D["BUZZER_Y"]))
        for ref, x in (("SW1", dim.CONTACT_LX), ("SW2", dim.CONTACT_RX)):
            self.assertEqual(point(parts[ref].GetPosition()), (x, dim.CONTACT_Y))
        pins = list(parts["J2"].Pads())
        self.assertEqual(len(pins), dim.D["ICSP_PINS"])
        for pad in pins:
            x = dim.ICSP_X0 + (int(pad.GetNumber()) - 1) * dim.D["ICSP_PITCH"]
            self.assertEqual(point(pad.GetPosition()), (round(x, 4), dim.ICSP_Y))

    def test_order(self):
        parts = order.assembly_parts(self.board, self.codes)
        with (order.OUT / "BlockBreaker_bom.csv").open(encoding="utf-8") as f:
            items = [(ref, row["LCSC Part #"]) for row in csv.DictReader(f)
                     for ref in row["Designator"].split(",")]
        self.assertCountEqual(items, self.codes.items())
        with (order.OUT / "BlockBreaker_cpl.csv").open(encoding="utf-8") as f:
            rows = list(csv.DictReader(f))
        self.assertCountEqual((r["Designator"] for r in rows), self.codes)
        positions = {p.GetReference(): p for p in parts}
        for row in rows:
            fp = positions[row["Designator"]]
            self.assertEqual(row["Layer"], "Bottom")
            self.assertEqual(float(row["Rotation"]), fp.GetOrientationDegrees() % 360)
            self.assertAlmostEqual(float(row["Mid X"].removesuffix("mm")), pcbnew.ToMM(fp.GetPosition().x) - dim.OX, places=3)
            self.assertAlmostEqual(float(row["Mid Y"].removesuffix("mm")), dim.OY + dim.H - pcbnew.ToMM(fp.GetPosition().y), places=3)
        with zipfile.ZipFile(order.OUT / "BlockBreaker_gerber.zip") as z:
            self.assertIsNone(z.testzip())
            self.assertTrue({"BlockBreaker-PTH.drl", "BlockBreaker-NPTH.drl",
                             "BlockBreaker-Edge_Cuts.gm1", "BlockBreaker-F_Cu.gtl",
                             "BlockBreaker-B_Cu.gbl"}.issubset(z.namelist()))

    def test_libraries(self):
        with tempfile.TemporaryDirectory() as folder:
            kicad.check_board(order.BOARD, folder)

    def test_library_faults(self):
        # 一時コピーだけを変更し、他の DRC エラーによる誤合格を防ぐ。
        for problem in ("lib_footprint_mismatch", "lib_footprint_issues"):
            with self.subTest(problem=problem), tempfile.TemporaryDirectory() as folder:
                root = Path(folder)
                board = root / order.BOARD.name
                shutil.copy(order.BOARD.with_suffix(".kicad_pro"), root)
                shutil.copytree(order.HERE / "BlockBreaker.pretty", root / "BlockBreaker.pretty")
                table = (order.HERE / "fp-lib-table").read_text(encoding="utf-8")
                if problem == "lib_footprint_mismatch":
                    copy = pcbnew.LoadBoard(str(order.BOARD))
                    pad = copy.FindFootprintByReference("U1").FindPadByNumber("1")
                    pad.SetSize(pcbnew.VECTOR2I(pcbnew.FromMM(1.8), pcbnew.FromMM(0.6)))
                    self.assertTrue(pcbnew.SaveBoard(str(board), copy))
                else:
                    shutil.copy(order.BOARD, board)
                    table = table.replace("${KICAD10_FOOTPRINT_DIR}/Package_SO.pretty",
                                          "${KIPRJMOD}/missing.pretty")
                (root / "fp-lib-table").write_text(table, encoding="utf-8")
                with self.assertRaises(subprocess.CalledProcessError):
                    kicad.check_board(board, root)
                report = (root / "drc.rpt").read_text(encoding="utf-8")
                self.assertIn(f"[{problem}]", report)
                self.assertIn("U1", report)

    def test_bad_parts(self):
        for records in ("R1,C123\nR1,C456", "U1,", "Q1,123"):
            with self.subTest(records=records), self.assertRaises(ValueError):
                order.read_lcsc(io.StringIO(records))
        for codes in ({k: v for k, v in self.codes.items() if k != "U1"},
                      {**self.codes, "J2": "C123"}):
            with self.assertRaises(ValueError):
                order.assembly_parts(self.board, codes)


def read_vertices(part):
    path = Path(__file__).resolve().parents[1] / "case" / f"BlockBreaker_{part}.stl"
    with path.open(encoding="ascii") as f:
        return [tuple(map(float, line.split()[1:])) for line in f if "vertex" in line]


class CaseTest(unittest.TestCase):
    def test_case_dimensions(self):
        # 印刷方向の XY 頂点を基板座標に戻す。STL の丸め誤差は 0.001 mm 単位で吸収する。
        def points(part):
            return {(round(x, 3), round(dim.H - y, 3)) for x, y, z in read_vertices(part)}

        def ring(vertices, x, y, diameter):
            r = diameter / 2
            for dx, dy in ((r, 0), (-r, 0), (0, r), (0, -r)):
                self.assertIn((round(x + dx, 3), round(y + dy, 3)), vertices)

        front, back, keypad = map(points, ("front", "back", "keypad"))
        d = dim.D
        for cover in (front, back):
            for offset in (d["FIT"], d["FIT"] + d["WALL"]):
                for x in (-offset, dim.W + offset):
                    for y in (dim.CORNER_R, dim.H - dim.CORNER_R):
                        self.assertIn((round(x, 3), round(y, 3)), cover)
                for y in (-offset, dim.H + offset):
                    for x in (dim.CORNER_R, dim.W - dim.CORNER_R):
                        self.assertIn((round(x, 3), round(y, 3)), cover)
        for x in (dim.HOLE_INSET, dim.W - dim.HOLE_INSET):
            for y in (dim.HOLE_INSET, dim.H - dim.HOLE_INSET):
                ring(front, x, y, d["BOSS_D"])
                ring(back, x, y, d["SCREW_D"])
        for x in (dim.CONTACT_LX, dim.CONTACT_RX):
            ring(front, x, dim.CONTACT_Y, d["KEY_HOLE_D"])
            ring(keypad, x, dim.CONTACT_Y, d["KEY_D"])
        ring(back, d["BUZZER_X"], d["BUZZER_Y"], d["SOUND_HOLE_D"])
        left = dim.ICSP_X0 - d["ICSP_END_CLEARANCE"]
        for x in (left, dim.W - left):
            for sign in (-1, 1):
                self.assertIn((round(x, 3), round(dim.ICSP_Y + sign * d["ICSP_SLIT"] / 2, 3)), front)

    def test_closed_meshes_and_button_stack(self):
        levels = {}
        for part in ("front", "back", "door", "keypad", "spacer"):
            vertices = read_vertices(part)
            self.assertTrue(vertices, part)
            self.assertEqual(len(vertices) % 3, 0)
            edges = Counter()
            for i in range(0, len(vertices), 3):
                a, b, c = vertices[i:i + 3]
                edges.update(((a, b), (b, c), (c, a)))
            self.assertTrue(all(n == edges[b, a] == 1 for (a, b), n in edges.items()), part)
            levels[part] = sorted({round(z, 4) for x, y, z in vertices})
            self.assertEqual(levels[part][0], 0)
        spacer = levels["spacer"][-1]
        recess = levels["keypad"][1]
        self.assertAlmostEqual(spacer + recess - 0.8, 0.6)
        self.assertAlmostEqual(spacer + levels["keypad"][-1] - 5.6 - 1.5, 1.5)


if __name__ == "__main__":
    unittest.main()
