#!/usr/bin/env python3
"""A save state loaded with 3D Monsters and Hand Camera on goes on as the game that saved it (notes/replays.md, "Jumping in
a replay", D5): CTest's. Skipped (77) without the game (YFM_EXECUTABLE, else tmp/pc/game32/memories-pc[.exe]), its mods
or the disc (MEMORIES_DISC).

Two stretches of a duel are played on the virtual clock and VRAM is hashed at every VBlank: a monster put down, and a
fight on the field from before it starts to after it ends. Then each is played again up to a point, saved there, and the
state loaded: every VBlank from there must hash as it did. Before, each model read again after a load took a VBlank, and
nothing after it matched.

Not asked of a load that lands inside the fight: the mod drops a fight on a load."""

from __future__ import annotations

import os
from pathlib import Path
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/pc"))
import yfm_control  # noqa: E402

BUILD = ROOT / "tmp/pc/game32"
EXECUTABLE = Path(os.environ.get("YFM_EXECUTABLE") or BUILD / ("memories-pc.exe" if sys.platform == "win32" else "memories-pc"))
SETTINGS = {"mod.3d-monsters": 1, "mod.3d-monsters.attack": 2, "mod.3d-monsters.effects": 1,
            "mod.3d-monsters.summon": 1, "mod.hand-camera": 1}
DECK = "53,137,69,182,217,89,188,219,243,228,5-34"


def hashes(game: yfm_control.Game, end: int) -> dict[int, int]:
    out = {}
    while game.vblank < end:
        game.step(1)
        out[game.vblank] = game.hash()
    return out


def stretch(game: yfm_control.Game, name: str, state: Path, press, length: int, points: tuple[int, ...]) -> None:
    game.load(state)
    press()
    start = game.vblank
    played = hashes(game, start + length)
    for point in points:
        game.load(state)
        press()
        game.step(point)
        saved = state.with_name(f"{name}-{point}.state")
        game.save(saved)
        game.load(saved)
        after = hashes(game, start + length)
        both = sorted(played.keys() & after.keys())
        wrong = [at - start for at in both if played[at] != after[at]]
        assert len(both) > length - point - 10, f"{name} at {point}: only {len(both)} VBlanks to compare"
        assert not wrong, f"{name}: loaded at {point}, {len(wrong)} of {len(both)} VBlanks differ, the first at {wrong[0]}"
        print(f"mod_jumps_test: {name}: loaded at {point}, {len(both)} VBlanks as played", flush=True)


def main() -> int:
    if not EXECUTABLE.is_file() or not os.environ.get("MEMORIES_DISC") or not (EXECUTABLE.parent / "mods/3d-monsters").is_dir():
        print("mod_jumps_test: skipped: needs the game, its mods and MEMORIES_DISC")
        return 77
    with tempfile.TemporaryDirectory(prefix="memories-mod-jumps-") as folder:
        work = Path(folder)
        with yfm_control.Game(EXECUTABLE, out=work / "game", settings=SETTINGS, mods_dir=EXECUTABLE.parent / "mods",
                              env={"SDL_AUDIODRIVER": "dummy", "MEMORIES_TRACE": "mods"}) as game:
            game.goto("duel", opponent=1, deck=DECK)
            game.duel_ready()
            for _ in range(2):
                game.play_card(0, face_up=True)
                game.end_turn()
            game.wait_turn(("hand",))
            game._hand_to(0)
            game.press("cross", hold=4, after=30)
            game.press("right", hold=4, after=12)
            game.press("cross", hold=4, after=60)
            game.save(work / "summon.state")
            for _ in range(3):
                game.press("cross", hold=4, after=60)
            game.step(300)
            field = game.field()
            game._cursor_to(yfm_control.FIELD_CURSOR, next(i for i, card in enumerate(field[2]) if card), "field")
            game.press("cross", hold=4, after=40)
            targets = [i for i, card in enumerate(field[1]) if card]
            if targets:
                game._cursor_to(yfm_control.TARGET_CURSOR, targets[0], "target")
            game.step(20)
            game.save(work / "fight.state")

            def put_down() -> None:
                for _ in range(2):
                    game.press("cross", hold=4, after=60)
            stretch(game, "a monster put down", work / "summon.state", put_down, 200, (20, 60, 100, 140))
            stretch(game, "a fight on the field", work / "fight.state", lambda: game.press("cross", hold=4, after=4), 400,
                    (20, 340))
            assert "fight: case" in game.log_path.read_text(errors="replace"), "no fight was played: nothing was tested"
    print("mod_jumps_test: passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
