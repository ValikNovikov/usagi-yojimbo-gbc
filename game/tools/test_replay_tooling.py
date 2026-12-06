"""Focused checks for replay failure diagnostics."""
import unittest

from test_progression import replay_death_details


class ReplayDiagnosticsTests(unittest.TestCase):
    def test_death_report_identifies_exact_movie_position_and_state(self):
        report = replay_death_details(
            3203, 21, 598, [],
            dict(area=16, x=2008, hp=0, karma=[2, 0, 0]))

        self.assertEqual(report, {
            "reason": "player died during replay",
            "display_frame": 3203,
            "segment": 21,
            "segment_frame": 598,
            "buttons": [],
            "area": 16,
            "x": 2008,
            "hp": 0,
            "karma": [2, 0, 0],
        })


if __name__ == "__main__":
    unittest.main()
