#!/usr/bin/env python3
"""Retail-disc check: Duelist Kingdom rules' position when placing.

The player's monster turns to the position asked and lands in it, face up
or down, from a fusion too; the turn's frames are kept for a look at the
card lying (MEMORIES_DUMP_OVERLAY puts the mod's line in them); with 3D
Monsters the defense stance's model loads; with the Guardian Stars on, the
star box comes before the turn. Not asked: a monster that only took an
equip, a ritual's monster. Run with the game build and its mods:
  python3 tools/pc/test_dk_position.py --binary tmp/pc/macos-test/memories-arm64 \
      --mods tmp/pc/macos-test/mods --disc game/<disc>.bin
"""
import argparse
from pathlib import Path

from yfm_control import DUEL_PHASES, ControlError, Game

ROOT = Path(__file__).resolve().parents[2]
OFF = ("3d-monsters", "hand-camera", "ai-hard-mode", "yamyi-mods", "drop-missing-cards",
       "3d-fields", "anime-normal-monsters", "card-game-colors", "cards-pt-br")
DECK = "425,425,337,330,339,1,1,1"   # 425+425 fuse (test_arm64_3d_monsters.py); 1 Blue-Eyes
# The opening hand: a Blue-Eyes to put down face up, one to put down face down
# (the second turn), the two 425s to fuse (the third).
HAND = [1, 1, 425, 425, 330]


class MacGame(Game):
    """The macOS build ships no variable table (symbols/<id>.vars.txt), so a
    name is read at its retail guest address (config/pc/guest_addresses.txt):
    right for the duel's tables and the duel state, which live in guest RAM."""

    def locate(self, where):
        try:
            return super().locate(where)
        except ControlError as error:
            if "no variable table" not in str(error) or where not in self.symbols:
                raise
            self._located[where] = self.symbols[where]
            return self._located[where]


def end_turn(game: Game) -> None:
    """Duelist Kingdom rules' phases: Start opens a menu (Attack or Play more
    cards, then End turn); Down and Cross take End turn. Back in the hand
    when the opponent's turn is over."""
    game.wait_turn(("hand", "field"))
    game.press("start", hold=4, after=30)
    game.press("down", hold=4, after=10)
    game.press("cross", hold=4, after=30)
    game.wait_until(lambda g: g.phase() == DUEL_PHASES["turn_switch"] or g.duel_over(), 600, what="the end of the turn")
    game.wait_turn(("hand",), 30000)


def settings(three_d: bool, stars: bool = False) -> dict[str, object]:
    chosen: dict[str, object] = {f"mod.{name}": 0 for name in OFF}
    chosen.update({"mod.modern-rules": 1, "mod.extra-hand-plays": 1,   # the rules need it
                   "mod.modern-rules.choose_position": 1, "mod.modern-rules.no_guardian_stars": 0 if stars else 1})
    if three_d:
        chosen["mod.3d-monsters"] = 1
    return chosen


def zones(game: Game) -> list[dict | None]:
    return list(game.duel()[0]["monsters"])


def new_monster(before: list[dict | None], after: list[dict | None]) -> dict:
    """The one monster in a zone that was empty before: the card just put down."""
    fresh = [card for was, card in zip(before, after) if card and not was]
    assert len(fresh) == 1, (before, after)
    return fresh[0]


def players_monsters(game: Game) -> list[dict]:
    return [card for card in game.duel()[0]["monsters"] if card]


def hand_ids(game: Game) -> list[int | None]:
    return [card["id"] if card else None for card in game.duel()[0]["hand"]]


def watch(game: Game, action) -> set[int]:
    """Run `action`; the steps of the landing (gDuel_bSceneSubStep & 0xF in the
    position phase) seen on the way, one look after each VBlank step."""
    seen: set[int] = set()
    original = game.step

    def step(vblanks: int = 1):
        stopped = original(vblanks)
        if game.phase() == DUEL_PHASES["position"]:
            seen.add(game.u8("gDuel_bSceneSubStep") & 0xF)
        return stopped

    game.step = step
    try:
        action()
    finally:
        del game.step
    return seen


def not_asked(args: argparse.Namespace, env: dict[str, str]) -> None:
    """What is landed without the turn (flat, the Guardian Stars off): a
    monster that only took an equip (fused with it from the hand), and a
    ritual's monster. The rise (0xA), the turn (0xB) and the star box (3)
    never show for them."""
    # The equip: card 41 (a monster, a warrior) put down face up, and on the
    # next turn card 301 (Legendary Sword) played onto it.
    folder = args.output / "equip"
    with MacGame(args.binary, out=folder, mods_dir=args.mods, settings=settings(False), env=env) as game:
        game.wait_until(lambda g: g.resident("main_menu"), 3000)
        game.goto("duel", opponent=1, deck="41,301")
        game.duel_ready(before_deal=lambda g: g.arrange_deck(0, [41, 301]))
        assert hand_ids(game)[:2] == [41, 301], hand_ids(game)
        game.play_card(hand_ids(game).index(41), face_up=True)
        end_turn(game)
        before = players_monsters(game)
        assert len(before) == 1, before
        seen = watch(game, lambda: game.play_card(hand_ids(game).index(301), face_up=True))
        print("equip steps", sorted(seen))
        assert not seen & {3, 0xA, 0xB}, f"the equipped monster was asked: steps {sorted(seen)}"
        after = players_monsters(game)
        assert len(after) == 1 and after[0]["defense_position"] == before[0]["defense_position"], (before, after)
        game.shot("landed-equipped.png")
    # The ritual: three tributes (card 1) face up over three turns, then the ritual card.
    folder = args.output / "ritual"
    with MacGame(args.binary, out=folder, mods_dir=args.mods, settings=settings(False), env=env) as game:
        game.wait_until(lambda g: g.resident("main_menu"), 3000)
        game.goto("duel", opponent=1, deck="1,1,1,675")
        game.duel_ready(before_deal=lambda g: g.arrange_deck(0, [1, 1, 1, 675]))
        for _ in range(3):
            game.play_card(hand_ids(game).index(1), face_up=True)
            end_turn(game)
        assert len(players_monsters(game)) == 3, players_monsters(game)
        seen = watch(game, lambda: game.play_card(hand_ids(game).index(675)))
        assert 3 not in seen, f"the ritual's monster was asked its star: steps {sorted(seen)}"
        assert 0xB not in seen, f"the ritual's monster was asked its position: steps {sorted(seen)}"
        monsters = players_monsters(game)
        assert any(card["id"] != 1 for card in monsters), monsters   # the ritual monster landed
        game.shot("landed-ritual.png")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--mods", type=Path, required=True)
    parser.add_argument("--disc", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=ROOT / "tmp/dk-position")
    args = parser.parse_args()
    env = {"MEMORIES_DISC": str(args.disc.resolve()), "MEMORIES_SPEED": "-1",
           "MEMORIES_DUMP_OVERLAY": "1", "MEMORIES_TRACE": "mods"}   # the frame dump draws the mods' overlays too
    # Flat; with 3D Monsters; flat with the Guardian Stars on (the star box
    # comes before the turn).
    for name, three_d, stars in (("flat", False, False), ("3d", True, False), ("stars", False, True)):
        folder = args.output / name
        with MacGame(args.binary, out=folder, mods_dir=args.mods, settings=settings(three_d, stars), env=env) as game:
            game.wait_until(lambda g: g.resident("main_menu"), 3000)
            game.goto("duel", opponent=1, deck=DECK)
            game.duel_ready(before_deal=lambda g: g.arrange_deck(0, HAND))
            assert hand_ids(game) == HAND, hand_ids(game)
            # Face up, turned to defense: a shot while it waits turned.
            game._hand_to(0)
            game.press("cross", hold=4, after=30)
            game.press("right", hold=4, after=12)
            game.press_until(lambda g: g.phase() != DUEL_PHASES["hand"], "cross", every=40, timeout=1200,
                             what="the zone choice")
            game.press_until(lambda g: g.phase() != DUEL_PHASES["placement"], "cross", every=40, timeout=1200,
                             what="the zone")
            if stars:
                # The game's star box (gDuel_bSceneSubStep & 0xF is 3) first; Cross answers it.
                game.wait_until(lambda g: g.u8("gDuel_bSceneSubStep") & 0xF == 3, 120, what="the star box")
                game.shot("star-box.png")
                game.press("cross", hold=4, after=16)
            game.wait_until(lambda g: g.u8("gDuel_bSceneSubStep") & 0xF == 0xB, 120, what="the turn")
            game.shot("turn-attack.png")
            game.press("right", hold=4, after=16)
            game.shot("turn-defense.png")
            game.press_until(lambda g: g.phase() != DUEL_PHASES["position"], "cross", every=40, timeout=1200,
                             what="the landing")
            game._settle()
            monsters = players_monsters(game)
            assert len(monsters) == 1 and monsters[0]["defense_position"] and not monsters[0]["face_down"], monsters
            game.shot("landed-defense.png")
            if three_d:
                # The model of the monster that landed in defense is the defense stance's.
                log = (folder / "game.log").read_text()
                assert "card 1 stance 1 loaded" in log and "card 1 stance 0 loaded" not in log, "no defense stance model"
                game.press("start", hold=4, after=30)   # the phases menu: the first entry, the field
                game.press("cross", hold=4, after=60)
                game.wait_turn(("field",), 600)
                game.step(60)
                game.shot("field-defense.png")
            if three_d or stars:
                continue
            end_turn(game)
            # Face down, asked into attack (the second Blue-Eyes).
            before = zones(game)
            game.play_card(hand_ids(game).index(1), face_up=False, position="atk")
            put = new_monster(before, zones(game))
            assert put["face_down"] and not put["defense_position"], put
            game.shot("landed-facedown-attack.png")
            end_turn(game)
            # A fusion of the two 425s, face up in defense.
            slots = [i for i, card in enumerate(hand_ids(game)) if card == 425][:2]
            assert len(slots) == 2, hand_ids(game)
            before = zones(game)
            game.fuse(slots, face_up=True, position="def")
            fused = new_monster(before, zones(game))
            assert fused["id"] not in (425, 1) and fused["defense_position"] and not fused["face_down"], fused
            game.shot("landed-fusion-defense.png")
    not_asked(args, env)
    print(f"Position when placing: turned, landed as asked; frames in {args.output}")


if __name__ == "__main__":
    main()
