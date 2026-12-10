import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from render_bench import BenchClient, ProtocolError, parse_run


CLOCK = (
    "HCLK: 240 MHz",
    "MPI1: 144 MHz",
    "MPI2: 72 MHz",
    "Bandwidth: 200 Mbps",
    "Power Management Mode",
    "pm current run mode: High Speed",
)


def receipt(scene, *phases):
    return [
        "msh />[bench] snapshot=before",
        *CLOCK,
        f"[bench] request scene={scene}",
        "[bench] snapshot=after",
        *CLOCK,
        f"[bench] result scene={scene} from=0 to=0 card_page=0 frames=2",
        *(f"[bench] phase={phase} frames=2 elapsed_ms=6000 fps_x100=33 "
          "render_med_ms_x2=12 flush_med_ms_x2=2" for phase in phases),
        "[bench] 0,0,16,6,1,0,1,175500",
        "[bench] 0,0,49,6,1,0,1,32000",
        "[bench] end error=none",
    ]


class RenderBenchProtocolTest(unittest.TestCase):
    def test_breathing_start_phase(self):
        self.assertIn("breathing", BenchClient.COMMAND_PATTERN)
        result = parse_run(receipt("breathing", "start"), "breathing")
        self.assertEqual(result["frame_count"], 2)
        self.assertFalse(result["clock_changed"])
        self.assertIn("render_med_ms_x2=12 flush_med_ms_x2=2", result["phases"][0])

    def test_partial_or_wrong_phase_is_rejected(self):
        aborted = receipt("breathing", "start")
        aborted[-1] = "[bench] end error=interrupted_or_display_unavailable"
        missing_frame = receipt("breathing", "start")
        del missing_frame[-2]
        for lines in (aborted, missing_frame, receipt("breathing", "drag")):
            with self.assertRaises(ProtocolError):
                parse_run(lines, "breathing")

    def test_scroll_phases_still_parse(self):
        for scene, phases in (("watch", ("drag", "snap")), ("menu", ("drag",))):
            self.assertEqual(parse_run(receipt(scene, *phases), scene)["frame_count"], 2)


if __name__ == "__main__":
    unittest.main()
