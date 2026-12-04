"""Drive the production host parser with the Product command's actual replies."""
import io
from pathlib import Path
import sys
import threading


sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from speaker_preview import FirmwareReplay, LEVELS, SpeakerClient


class Journal:
    def event(self, kind, **fields):
        pass


def main(executable):
    wire = FirmwareReplay(Path(executable))
    client = SpeakerClient(wire, io.BytesIO(), Journal(), threading.Event())
    for sequence, level in enumerate(LEVELS, 1):
        state = client.play_once(level)
        assert state["sequence"] == (0xfffffffe + sequence) & 0xffffffff
        assert state["percent"] == level
        assert not (state["active"] or state["fault"] or state["pa"]) and state["end"] == 1
        assert state["tick_hz"] == 1000
        before, load, after = (state["vbat"][phase] for phase in ("before", "load", "after"))
        assert [point["mv"] for point in (before, load, after)] == [4100, 4050, 4100]
        assert all(point["valid"] and point["begin"] < point["end"] for point in (before, load, after))
        assert before["end"] < state["queued"] <= load["begin"] - 150
        assert load["end"] < state["muted"] < after["begin"]
    assert not wire.pending and next(wire.responses, None) is None


if __name__ == "__main__":
    main(sys.argv[1])
