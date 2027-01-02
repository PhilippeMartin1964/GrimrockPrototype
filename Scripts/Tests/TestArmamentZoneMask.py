"""Tests of the candidate rasterizer, independent of native assets."""
import json
from pathlib import Path
import sys
import tempfile
import unittest

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import GenerateArmamentZoneMask as mask


def fixture():
    # Two disconnected faces share an atlas without overlapping interiors.
    source = {"schema": mask.SCHEMA, "mesh": "/Synthetic/HeadAndHandle", "position_space": "cm",
              "uv_origin": "top_left", "build_scale": [1, 1, 1], "triangles": [
                  {"id": 1, "slot": "metal", "xyz": [[0, 0, 10], [1, 0, 10], [0, 1, 11]],
                   "uv": [[.05, .05], [.45, .05], [.05, .45]]},
                  {"id": 2, "slot": "metal", "xyz": [[0, 0, 0], [1, 0, 0], [0, 1, 1]],
                   "uv": [[.55, .55], [.95, .55], [.55, .95]]}]}
    recipe = {"mesh": source["mesh"], "slot": "metal", "resolution": 64, "padding": 2,
              "rules": [{"channel": "R", "axis": "Z", "range_cm": [9, 12]},
                        {"channel": "B", "triangles": [2]}]}
    return source, recipe


class ZoneMaskTest(unittest.TestCase):
    def test_isolated_deterministic_regions(self):
        source, recipe = fixture()
        image, report = mask.rasterize(source, recipe)
        self.assertEqual(report["errors"], [])
        self.assertGreater(report["padding_texels"], 0)
        self.assertGreater(report["covered_nonzero_rgb"][0], 0)
        self.assertEqual(report["covered_nonzero_rgb"][1], 0)
        self.assertGreater(report["covered_nonzero_rgb"][2], 0)
        self.assertEqual(image[6, 6].tolist(), [255, 0, 0])
        self.assertEqual(image[38, 38].tolist(), [0, 0, 255])
        other, stats = mask.rasterize(source, recipe)
        self.assertEqual(report, stats)
        self.assertEqual(mask.png_bytes(image), mask.png_bytes(other))

    def test_conflicting_uv_rejected(self):
        source, recipe = fixture()
        source["triangles"][1]["uv"] = source["triangles"][0]["uv"]
        image, stats = mask.rasterize(source, recipe)
        self.assertIsNone(image)
        self.assertGreater(stats["conflicting_overlap_hits_gt1"], 0)

    def test_same_uv_same_weights_is_not_conflict(self):
        source, recipe = fixture()
        source["triangles"][1]["uv"] = source["triangles"][0]["uv"]
        recipe["rules"] = [{"channel": "R", "triangles": [1, 2]}]
        image, stats = mask.rasterize(source, recipe)
        self.assertIsNotNone(image)
        self.assertGreater(stats["overlap_hits"], 0)
        self.assertEqual(stats["conflicting_overlap_hits_gt1"], 0)

    def test_outside_and_degenerate_rejected(self):
        source, recipe = fixture()
        source["triangles"][0]["uv"][0] = [-.1, .1]
        source["triangles"][1]["uv"] = [[.1, .1], [.1, .1], [.1, .1]]
        image, stats = mask.rasterize(source, recipe)
        self.assertIsNone(image)
        self.assertEqual(stats["triangles_uv_outside"], 1)
        self.assertEqual(stats["triangles_uv_degenerate"], 1)

    def test_conflicting_rules_rejected(self):
        source, recipe = fixture()
        recipe["rules"].append({"channel": "G", "triangles": [1]})
        image, stats = mask.rasterize(source, recipe)
        self.assertIsNone(image)
        self.assertGreater(stats["conflicting_rule_hits"], 0)

    def test_remainder_and_smooth_transition(self):
        source, recipe = fixture()
        recipe["rules"] = [{"channel": "R", "axis": "Z", "range_cm": [9.8, 11.2], "feather_cm": .5}]
        recipe["remainder"] = "G"
        image, stats = mask.rasterize(source, recipe)
        self.assertEqual(stats["errors"], [])
        self.assertGreater(stats["covered_nonzero_rgb"][1], 0)
        self.assertTrue(np.any((image[:, :, 0] > 0) & (image[:, :, 0] < 255)))
        self.assertEqual(image[38, 38].tolist(), [0, 255, 0])

    def test_recipe_errors(self):
        source, recipe = fixture()
        for changes in ({"mesh": "/Other"}, {"slot": "missing"}, {"resolution": 63},
                        {"rules": [{"channel": "R", "triangles": [999]}]}):
            with self.subTest(changes=changes), self.assertRaises(ValueError):
                mask.rasterize(source, {**recipe, **changes})

    def test_isolated_output_and_no_overwrite(self):
        source, recipe = fixture()
        root = Path(__file__).resolve().parents[2] / "Saved" / "DevTemp"
        with tempfile.TemporaryDirectory(dir=root) as temp:
            work = Path(temp)
            a, b = work / "source.json", work / "recipe.json"
            a.write_text(json.dumps(source), encoding="utf-8")
            b.write_text(json.dumps(recipe), encoding="utf-8")
            report = mask.generate(a, b, work / "out", work)
            path = work / "out" / "ProgressionMask_Candidate.png"
            self.assertEqual(report["png_sha256"], mask.digest(path.read_bytes()))
            with self.assertRaises(FileExistsError):
                mask.generate(a, b, work / "out", work)
            with self.assertRaises(ValueError):
                mask.generate(a, b, work / "../outside", work)
            self.assertEqual(json.loads(a.read_text()), source)
            self.assertEqual(json.loads(b.read_text()), recipe)
            source["triangles"][1]["uv"] = source["triangles"][0]["uv"]
            a.write_text(json.dumps(source), encoding="utf-8")
            report = mask.generate(a, b, work / "refused", work)
            self.assertTrue(report["errors"])
            self.assertFalse((work / "refused" / "ProgressionMask_Candidate.png").exists())
            self.assertTrue((work / "refused" / "mask_report.json").exists())


if __name__ == "__main__":
    unittest.main()
