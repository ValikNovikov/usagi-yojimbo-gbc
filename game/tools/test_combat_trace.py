"""Compare V20 and V20.1 simulation state under their area 16 controller movies."""
import argparse
import json
from hashlib import sha256
from pathlib import Path

from test_progression import Run


def combat_trace(rom, replay):
    run = Run(rom, fixture_area=16)
    trace = []
    action_end = run.symbols["_sword"]

    def sample(_):
        if run.area == 16:
            # Stats, Battle (including NPC slots and RNG), World, PlayerAction.
            scene = bytes(run.mem[run.stats:run.world + 10])
            action = bytes(run.mem[run.action:action_end])
            trace.append(scene + action)

    try:
        run.boot()
        assert run.area == 16
        run.hook("_battle_tick_actors", sample)
        for frames, buttons in json.loads(replay.read_text()):
            run.walk(buttons, frames, lambda: not run.alive)
            assert run.alive, run.summary()
        assert run.area == 17 and run.mem[run.world + 9], run.summary()
        assert len(trace) >= 1200
        return trace
    finally:
        run.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("baseline_replay", type=Path)
    parser.add_argument("candidate_replay", type=Path)
    args = parser.parse_args()
    baseline = combat_trace(args.baseline, args.baseline_replay)
    candidate = combat_trace(args.candidate, args.candidate_replay)
    assert len(baseline) == len(candidate), (len(baseline), len(candidate))
    for tick, (before, after) in enumerate(zip(baseline, candidate), start=1):
        assert before == after, f"area 16 combat state diverged at simulation tick {tick}"
    print(f"{len(candidate)} identical area 16 simulation snapshots, "
          f"SHA-256 {sha256(b''.join(candidate)).hexdigest()}")
