"""Validate checked-in sprite projection, contact phases and offline atlas layout."""
import json
import struct
import unittest
from pathlib import Path

ASSETS = Path(__file__).resolve().parents[2] / "Assets/Characters/V8"


class QuarterViewTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rig = json.loads((ASSETS / "rig-validation.json").read_text())

    def test_camera_matches_engine_ground_axes(self):
        projection = self.rig["projection"]
        self.assertAlmostEqual(projection["x_slope"], 15.5 / 31, places=5)
        self.assertAlmostEqual(projection["y_slope"], 15.5 / 31, places=5)
        self.assertLess(projection["raw_x_pixels_per_world"], 0)
        self.assertGreater(projection["x_pixels_per_world"], 0)
        self.assertTrue(self.rig["mirror_x_applied"])
        self.assertAlmostEqual(projection["root_y_normalized"], .82005, places=4)
        self.assertAlmostEqual(120 * 31 / projection["x_pixels_per_world"], 100.84, delta=.02)

    def test_all_eight_directions_and_actions(self):
        frames = self.rig["frames"]
        self.assertEqual(len(frames), 128)
        self.assertEqual({(f["action"], f["face"], f["frame"]) for f in frames},
                         {(a, d, f) for a in ["walk", "attack"] for d in range(8) for f in range(8)})

    def test_feet_alternate_and_stance_cancels_root_travel(self):
        frames = {(f["face"], f["frame"]): f for f in self.rig["frames"] if f["action"] == "walk"}
        for direction in range(8):
            for frame in range(8):
                pose = frames[direction, frame]
                opposite = frames[direction, (frame + 4) % 8]
                self.assertAlmostEqual(pose["left_lift"], opposite["right_lift"], places=5)
                self.assertAlmostEqual(pose["left_forward"], opposite["right_forward"], places=5)
                self.assertTrue(pose["left_contact"] or pose["right_contact"])
                if frame / 8 < .6:
                    self.assertAlmostEqual(pose["left_forward"] + frame / 8 * 1.6, .48, places=5)
            self.assertGreater(frames[direction, 2]["right_lift"], 0)
            self.assertGreater(frames[direction, 6]["left_lift"], 0)

    def test_sword_attack_keeps_both_feet_grounded(self):
        for frame in self.rig["frames"]:
            if frame["action"] == "attack":
                self.assertEqual(frame["left_lift"], 0)
                self.assertEqual(frame["right_lift"], 0)
                self.assertTrue(frame["left_contact"] and frame["right_contact"])

    def test_png_dimensions_and_dedicated_idle_columns(self):
        for name, (columns, rows, idle) in self.rig["atlases"].items():
            data = (ASSETS / name).read_bytes()
            self.assertEqual(data[:8], b"\x89PNG\r\n\x1a\n")
            self.assertEqual(struct.unpack(">II", data[16:24]), (columns * 96, rows * 120))
            if "walk" in name or "folk" in name or "hwa" in name:
                self.assertEqual(idle, 4 if "folk" in name else 8)


if __name__ == "__main__":
    unittest.main()
