"""保存済みの製造データを読み、発注時に必要な整合性を検査する。"""

import csv
import io
import unittest
import zipfile
from collections import Counter
from pathlib import Path

import pcbnew

import export_jlcpcb as order


class OrderTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.board = pcbnew.LoadBoard(str(order.BOARD))
        with order.LCSC_FILE.open(encoding="utf-8") as rows:
            cls.codes = order.read_lcsc(rows)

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
            self.assertAlmostEqual(float(row["Mid X"].removesuffix("mm")), pcbnew.ToMM(fp.GetPosition().x) - 100, places=3)
            self.assertAlmostEqual(float(row["Mid Y"].removesuffix("mm")), 154 - pcbnew.ToMM(fp.GetPosition().y), places=3)
        with zipfile.ZipFile(order.OUT / "BlockBreaker_gerber.zip") as z:
            self.assertIsNone(z.testzip())
            self.assertTrue({"BlockBreaker-PTH.drl", "BlockBreaker-NPTH.drl",
                             "BlockBreaker-Edge_Cuts.gm1", "BlockBreaker-F_Cu.gtl",
                             "BlockBreaker-B_Cu.gbl"}.issubset(z.namelist()))

    def test_bad_parts(self):
        for records in ("R1,C123\nR1,C456", "U1,", "Q1,123"):
            with self.subTest(records=records), self.assertRaises(ValueError):
                order.read_lcsc(io.StringIO(records))
        for codes in ({k: v for k, v in self.codes.items() if k != "U1"},
                      {**self.codes, "J2": "C123"}):
            with self.assertRaises(ValueError):
                order.assembly_parts(self.board, codes)


class CaseTest(unittest.TestCase):
    def test_closed_meshes_and_button_stack(self):
        levels = {}
        for part in ("front", "back", "door", "keypad", "spacer"):
            path = Path(__file__).resolve().parents[1] / "case" / f"BlockBreaker_{part}.stl"
            with path.open(encoding="ascii") as f:
                vertices = [tuple(map(float, line.split()[1:])) for line in f if "vertex" in line]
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
