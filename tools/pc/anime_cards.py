"""Anime monsters (mods/anime-normal-monsters): writes the mod from its card list.

tools/pc/anime_cards/list.json is the source: 100 official Normal Monsters of
the card game that Forbidden Memories does not have, by their passcode, the
ones seen in the anime's Duelist Kingdom and Battle City first, then more of
the same years (2002-2004). Everything else a card has comes from YGOPRODeck
(its name, text, type, attribute, level, ATK and DEF, and its official name
and text in Portuguese), and from the player's disc: the card of the disc
each one is a copy of, its guardian stars and its price.

usage: python3 tools/pc/anime_cards.py build [--game <folder or .bin>]
           ask YGOPRODeck once for the cards (kept under tmp/anime-cards/api/)
           and write mods/anime-normal-monsters/mod.json and lang/pt-BR.json
       python3 tools/pc/anime_cards.py --check
           without the network or the disc: the list and the mod keep the
           rules below; with the kept answers and the disc, the mod is also
           what build would write

The rules:
- a card is a Normal Monster whose type and attribute the game has;
- its base ("copy") is a monster of the disc that has no effect: a Normal
  Monster of the card game (mods/card-game-colors colors the others), no
  ritual's result, no piece of Exodia and no monster a shipped mod gives
  "monster_effects"; of the card's type, the nearest level, then the nearest
  ATK, then the lowest number. Fusions, the 3D model and equips come from it;
- its guardian stars are the pair most of the disc's monsters of its type and
  attribute have; on a tie, or with none, its base's;
- its price on the Password screen is its base's; a base without a password,
  or whose price is 999999 (the disc's "not for sale"), gives ATK / 10 x 3
  starchips in tens, 10 at least;
- its text, as one paragraph, fits the card's box (20 letters, 8 lines,
  broken at spaces as the game breaks it), whole: a text is never shortened;
- in Portuguese only Konami's own name and text are used, the text only when
  it fits the box; otherwise the English stays;
- its picture is downloaded on the player's device (the mod's "downloads"),
  never kept in the mod.
"""
import argparse
import json
import sys
import textwrap
import unicodedata
import urllib.error
import urllib.request
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
from cards_pt_br import LINE_LETTERS, TEXT_LINES, drawable  # noqa: E402

LIST = ROOT / "tools" / "pc" / "anime_cards" / "list.json"
MOD_ID = "anime-normal-monsters"
MOD = ROOT / "mods" / MOD_ID
MANIFEST = MOD / "mod.json"
LANG_PT = MOD / "lang" / "pt-BR.json"
CARD_LIST_SIZE = 100
CARD_COUNT = 722
CACHE = ROOT / "tmp" / "anime-cards" / "api"
API = "https://db.ygoprodeck.com/api/v7/cardinfo.php"
PICTURE = "https://images.ygoprodeck.com/images/cards_cropped/{}.jpg"
SOURCE = "YGOPRODeck (images.ygoprodeck.com)"
# The game's names (src/pc/cards/cards.c, tools/pc/fm_editor/gamedata.py).
TYPES = ("Dragon", "Spellcaster", "Zombie", "Warrior", "Beast-Warrior", "Beast", "Winged Beast", "Fiend", "Fairy",
         "Insect", "Dinosaur", "Reptile", "Fish", "Sea Serpent", "Machine", "Thunder", "Aqua", "Pyro", "Rock", "Plant")
ATTRIBUTES = ("Light", "Dark", "Earth", "Water", "Fire", "Wind")
STARS = ("", "Mars", "Jupiter", "Saturn", "Uranus", "Pluto", "Neptune", "Mercury", "Sun", "Moon", "Venus")
# mods/card-game-colors' frames for the disc's effect, fusion and ritual monsters.
NOT_NORMAL_FRAMES = ("Orange", "Purple", "Ritual")
EXODIA = range(17, 22)   # the five pieces, which win a duel together (gamedata.exodia_piece)
CARD_GAME_COLORS = ROOT / "mods" / "card-game-colors" / "mod.json"
STARCHIPS_MAX = 999999   # the disc's price of a card it does not really sell

HEADER = {
    "id": MOD_ID,
    "name": "Anime monsters",
    "version": "1.0.0",
    "author": "DecompRecomp",
    "description": "100 official Normal Monsters the disc does not have: the ones seen in the anime's Duelist "
                   "Kingdom and Battle City, and more of the card game's same years (2002-2004). Won from "
                   "duelists and bought with their passwords. When the mod is switched on, the game "
                   "downloads their pictures from YGOPRODeck. Not with 3D Monsters: the disc has no 3D models "
                   "of these monsters, so another monster's would stand for each.",
    "enabled": False,
    "min_api": 32,
    "conflicts": ["3d-monsters"],
}
HEADER_PT = {
    "name": "Monstros do anime",
    "description": "100 Monstros Normais oficiais que o disco não tem: os que aparecem no anime, no Reino dos "
                   "Duelistas e em Battle City, e outros do card game dos mesmos anos (2002-2004). Ganhos dos "
                   "duelistas e comprados com as senhas. Ao ligar o mod, o jogo baixa as imagens do "
                   "YGOPRODeck. Não funciona junto com o 3D Monsters: o disco não tem modelos 3D desses "
                   "monstros, e cada um apareceria com o modelo de outro.",
}


def shown(path):
    """`path` from the source tree's root, for a message."""
    try:
        return path.relative_to(ROOT)
    except ValueError:
        return path


# --- text -------------------------------------------------------------------

WIKI_ITALICS = "''"   # YGOPRODeck keeps the wiki's ''italics'' in some texts


def plain(text):
    """The text composed (NFC), without the wiki's italics marks (each pair of
    apostrophes; a single apostrophe stays): the game would draw them."""
    return unicodedata.normalize("NFC", text).replace(WIKI_ITALICS, "")


def one_paragraph(text):
    """The text, plain, with every run of spaces and line breaks made one space."""
    return " ".join(plain(text).split())


def lines_of(text):
    """The box's lines, as the game breaks them (cards.c encode_description):
    at spaces only, never at a hyphen."""
    lines = []
    for paragraph in text.split("\n"):
        lines += textwrap.wrap(paragraph, LINE_LETTERS, break_long_words=False, break_on_hyphens=False) or [""]
    return lines


def fits(text):
    lines = lines_of(text)
    return len(lines) <= TEXT_LINES and all(len(line) <= LINE_LETTERS for line in lines)


def undrawable(text):
    return "".join(sorted({letter for letter in text if not drawable(letter)}))


# --- the list -----------------------------------------------------------------

def read_list(errors):
    try:
        cards = json.loads(LIST.read_text(encoding="utf-8"))
    except (OSError, ValueError) as problem:
        errors.append(f"{shown(LIST)}: {problem}")
        return []
    if not isinstance(cards, list):
        errors.append(f"{shown(LIST)}: not a list")
        return []
    if len(cards) != CARD_LIST_SIZE:
        errors.append(f"{shown(LIST)}: {len(cards)} cards, not {CARD_LIST_SIZE}")
    good = []
    for n, card in enumerate(cards):
        where = f"{shown(LIST)}[{n}]"
        if not isinstance(card, dict) or set(card) != {"passcode", "name", "from"}:
            errors.append(f"{where}: needs exactly passcode, name and from")
            continue
        passcode = card["passcode"]
        if type(passcode) is not int or not 0 < passcode <= 99999999:
            errors.append(f"{where}: the passcode is not a number of up to eight digits")
            continue
        if not isinstance(card["name"], str) or not card["name"].strip() or not isinstance(card["from"], str) \
                or not card["from"].strip():
            errors.append(f"{where}: no name or no from")
            continue
        good.append(card)
    for key in ("passcode", "name"):
        twice = [value for value, count in Counter(card[key] for card in good).items() if count > 1]
        if twice:
            errors.append(f"{shown(LIST)}: listed twice: {twice}")
    return good


# --- YGOPRODeck ----------------------------------------------------------------

def cache_path(language):
    return CACHE / f"cardinfo-{language}.json"


def read_cache(language):
    """{passcode: card} and the passcodes asked for, from the kept answer; None without one."""
    path = cache_path(language)
    if not path.exists():
        return None
    kept = json.loads(path.read_text(encoding="utf-8"))
    return {card["id"]: card for card in kept["data"]}, set(kept["asked"])


def ask(passcodes, language):
    """YGOPRODeck's cards for `passcodes`, in one request."""
    url = f"{API}?id={','.join(str(p) for p in passcodes)}"
    if language != "en":
        url += f"&language={language}"
    request = urllib.request.Request(url, headers={"User-Agent": "memories-pc-anime-cards/1.0"})
    try:
        with urllib.request.urlopen(request, timeout=60) as answer:
            return json.loads(answer.read().decode("utf-8")).get("data", [])
    except urllib.error.HTTPError as problem:
        if problem.code == 400:   # YGOPRODeck's answer when none of them has the language
            return []
        raise


def fetch(passcodes, language):
    """The cards, asking YGOPRODeck only for the ones the kept answer never asked for."""
    kept = read_cache(language)
    cards, asked = kept if kept else ({}, set())
    missing = [p for p in passcodes if p not in asked]
    if missing:
        for card in ask(missing, language):
            cards[card["id"]] = card
        asked |= set(missing)
        CACHE.mkdir(parents=True, exist_ok=True)
        cache_path(language).write_text(
            json.dumps({"asked": sorted(asked), "data": [cards[p] for p in sorted(cards)]}, ensure_ascii=False),
            encoding="utf-8")
        print(f"YGOPRODeck ({language}): asked for {len(missing)} cards, {sum(p in cards for p in missing)} answered")
    return cards


# --- the disc -------------------------------------------------------------------

def load_disc(game=None):
    """The disc's GameData, or None when it is not found."""
    from fm_editor import disc, gamedata
    try:
        files = disc.load(game) if game else disc.find_game()
    except disc.GameFilesError:
        return None
    return gamedata.load_game(files) if files else None


def not_normal_by_colors():
    """The disc's effect, fusion and ritual monsters, as mods/card-game-colors colors them."""
    colors = json.loads(CARD_GAME_COLORS.read_text(encoding="utf-8"))
    return {entry["replace"] for entry in colors.get("cards", []) if entry.get("frame") in NOT_NORMAL_FRAMES}


def with_monster_effects(data):
    """The disc's cards a shipped mod gives monster effects to."""
    names = {card.name.lower(): cid for cid, card in data.cards.items()}
    out = set()
    for manifest in sorted((ROOT / "mods").glob("*/mod.json")):
        if manifest.parent.name == MOD_ID:
            continue
        for entry in json.loads(manifest.read_text(encoding="utf-8-sig")).get("cards", []):
            if not isinstance(entry, dict) or not entry.get("monster_effects") or "replace" not in entry:
                continue
            which = entry["replace"]
            if isinstance(which, str) and not which.isdigit():
                which = names.get(which.lower())
            if which is not None:
                out.add(int(which))
    return out


def bases(data):
    """The disc's monsters a card may be a copy of."""
    rituals = {ritual[3] for ritual in data.rituals.values()}
    excluded = not_normal_by_colors() | rituals | set(EXODIA) | with_monster_effects(data)
    return [card for cid, card in sorted(data.cards.items())
            if 1 <= cid <= CARD_COUNT and card.type < len(TYPES) and cid not in excluded]


def pick_base(candidates, type_, level, attack):
    same = [card for card in candidates if card.type == type_]
    if not same:
        return None
    return min(same, key=lambda card: (abs(card.level - level), abs(card.attack - attack), card.id))


def pick_stars(data, type_, attribute, base):
    pairs = Counter((card.star1, card.star2) for card in data.cards.values()
                    if card.type == type_ and card.attribute == attribute)
    ranked = pairs.most_common()
    if not ranked or (len(ranked) > 1 and ranked[0][1] == ranked[1][1]):
        return base.star1, base.star2
    return ranked[0][0]


def price(data, base, attack):
    if data.passwords.get(base.id) and data.starchips[base.id] < STARCHIPS_MAX:
        return data.starchips[base.id]
    return max(10, (attack // 10 * 3 + 5) // 10 * 10)


# --- writing ----------------------------------------------------------------------

def card_id(passcode):
    return f"anime-{passcode}"


def art_path(passcode):
    return f"art/{passcode}.png"


def identity(passcode):
    return f"{MOD_ID}:{card_id(passcode)}:1"


def generate(listed, english, portuguese, data):
    """(mod.json's text, lang/pt-BR.json's text, [(base, Portuguese words)] a card, errors)."""
    errors = []
    candidates = bases(data)
    cards, files, prices, words, summary = [], [], {}, {}, []
    for entry in listed:
        passcode = entry["passcode"]
        where = f"{entry['name']} ({passcode})"
        card = english.get(passcode)
        if card is None:
            errors.append(f"{where}: YGOPRODeck has no such card")
            continue
        if card.get("type") != "Normal Monster":
            errors.append(f"{where}: a {card.get('type')}, not a Normal Monster")
            continue
        if card["name"] != entry["name"]:
            errors.append(f"{where}: YGOPRODeck calls it {card['name']!r}")
        race, attribute = card.get("race"), str(card.get("attribute", "")).capitalize()
        if race not in TYPES or attribute not in ATTRIBUTES:
            errors.append(f"{where}: {race} / {card.get('attribute')} is no type and attribute of the game")
            continue
        type_, attr = TYPES.index(race), ATTRIBUTES.index(attribute)
        level, attack, defense = card["level"], card["atk"], card["def"]
        base = pick_base(candidates, type_, level, attack)
        if base is None:
            errors.append(f"{where}: the disc has no {race} without an effect to copy")
            continue
        star1, star2 = pick_stars(data, type_, attr, base)
        text = one_paragraph(card["desc"])
        cards.append({
            "id": card_id(passcode), "copy": base.id, "name": card["name"], "description": text,
            "type": race, "attribute": attribute, "level": level, "stars": [STARS[star1], STARS[star2]],
            "attack": attack, "defense": defense, "password": f"{passcode:08d}", "drops": True,
            "opponents": True, "art": art_path(passcode),
        })
        files.append({"url": PICTURE.format(passcode), "path": art_path(passcode)})
        prices[identity(passcode)] = {"starchips": price(data, base, attack)}
        pt = portuguese.get(passcode)
        own = {}
        if pt:
            name = plain(pt.get("name", "")).strip()
            if name and name != card["name"] and not undrawable(name):
                own["name"] = name
            pt_text = one_paragraph(pt.get("desc", ""))
            if pt_text and pt_text != text and not undrawable(pt_text) and fits(pt_text):
                own["description"] = pt_text
        if own:
            words[card_id(passcode)] = own
        summary.append((base, own))
    if errors:
        return None, None, None, errors
    manifest = dict(HEADER)
    manifest["downloads"] = {"source": SOURCE, "files": files}
    manifest["cards"] = cards
    manifest["passwords"] = prices
    lang = dict(HEADER_PT)
    lang["cards"] = words
    return dumps(manifest), dumps(lang), summary, []


def dumps(value):
    """The JSON a person can read: a key a line, and each card, file and price on a line of its own."""
    out = ["{"]
    items = list(value.items())
    for n, (key, item) in enumerate(items):
        comma = "," if n < len(items) - 1 else ""
        if key == "downloads":
            files = ",\n".join(f"      {json.dumps(f, ensure_ascii=False)}" for f in item["files"])
            out.append(f"  \"downloads\": {{\n    \"source\": {json.dumps(item['source'], ensure_ascii=False)},\n"
                       f"    \"files\": [\n{files}\n    ]\n  }}{comma}")
        elif isinstance(item, dict) and item:
            inner = [f"    {json.dumps(k, ensure_ascii=False)}: {json.dumps(v, ensure_ascii=False)}"
                     for k, v in item.items()]
            out.append(f"  {json.dumps(key)}: {{\n" + ",\n".join(inner) + f"\n  }}{comma}")
        elif isinstance(item, list) and item:
            inner = ",\n".join(f"    {json.dumps(v, ensure_ascii=False)}" for v in item)
            out.append(f"  {json.dumps(key)}: [\n{inner}\n  ]{comma}")
        else:
            out.append(f"  {json.dumps(key)}: {json.dumps(item, ensure_ascii=False)}{comma}")
    out.append("}")
    return "\n".join(out) + "\n"


# --- checking -----------------------------------------------------------------------

def check_static(listed, errors):
    """The rules that need neither the network nor the disc."""
    try:
        manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
        lang = json.loads(LANG_PT.read_text(encoding="utf-8"))
    except (OSError, ValueError) as problem:
        errors.append(f"the mod cannot be read: {problem}")
        return
    for key, value in HEADER.items():
        if manifest.get(key) != value:
            errors.append(f"mod.json: {key!r} is {manifest.get(key)!r}, not {value!r}")
    cards = manifest.get("cards")
    if not isinstance(cards, list) or not all(isinstance(card, dict) for card in cards):
        errors.append("mod.json: \"cards\" is not a list of objects")
        return
    if len(cards) != CARD_LIST_SIZE:
        errors.append(f"mod.json: {len(cards)} cards, not {CARD_LIST_SIZE}")
    for key in ("id", "password"):
        twice = [value for value, count in Counter(card.get(key) for card in cards).items() if count > 1]
        if twice:
            errors.append(f"mod.json: a card's {key} is used twice: {twice}")
    if [card.get("id") for card in cards] != [card_id(entry["passcode"]) for entry in listed]:
        errors.append("mod.json: its cards are not the list's, in the list's order: run build")
    downloads = manifest.get("downloads") or {}
    files = downloads.get("files", [])
    paths = {f.get("path") for f in files}
    if downloads.get("source") != SOURCE:
        errors.append(f"mod.json: downloads.source is not {SOURCE!r}")
    if len(files) != len(paths):
        errors.append("mod.json: a downloaded file is listed twice")
    colors = not_normal_by_colors()
    passwords = manifest.get("passwords", {})
    by_passcode = {entry["passcode"]: entry for entry in listed}
    for n, card in enumerate(cards):
        where = f"mod.json cards[{n}] ({card.get('name')})"
        number = str(card.get("id", "")).removeprefix("anime-")
        entry = by_passcode.get(int(number)) if number.isdigit() else None
        passcode = entry["passcode"] if entry else None
        if entry is None:
            errors.append(f"{where}: its id is not anime-<a passcode of the list>")
            continue
        copy = card.get("copy")
        if type(copy) is not int or not 1 <= copy <= CARD_COUNT:
            errors.append(f"{where}: copy {copy!r} is no card of the disc (1-{CARD_COUNT})")
        elif copy in colors or copy in EXODIA:
            errors.append(f"{where}: copy {copy} is an effect, fusion or ritual monster (mods/card-game-colors) "
                          "or a piece of Exodia")
        if card.get("name") != entry["name"]:
            errors.append(f"{where}: its name is not the list's {entry['name']!r}")
        if card.get("password") != f"{passcode:08d}":
            errors.append(f"{where}: its password is not {passcode:08d}")
        if card.get("type") not in TYPES or card.get("attribute") not in ATTRIBUTES:
            errors.append(f"{where}: type {card.get('type')!r} / attribute {card.get('attribute')!r} the game has not")
        if type(card.get("level")) is not int or not 1 <= card["level"] <= 12:
            errors.append(f"{where}: level {card.get('level')!r} is not 1 to 12")
        for key in ("attack", "defense"):
            value = card.get(key)
            if type(value) is not int or not 0 <= value <= 5110 or value % 10:
                errors.append(f"{where}: {key} {value!r} is not 0 to 5110 in tens")
        stars = card.get("stars")
        if not isinstance(stars, list) or len(stars) != 2 or any(s not in STARS[1:] for s in stars):
            errors.append(f"{where}: stars {stars!r} are not two of the game's")
        if card.get("drops") is not True or card.get("opponents") is not True:
            errors.append(f"{where}: drops and opponents must be true")
        if card.get("art") != art_path(passcode) or card["art"] not in paths:
            errors.append(f"{where}: its art is not {art_path(passcode)}, declared in downloads")
        if {"url": PICTURE.format(passcode), "path": art_path(passcode)} not in files:
            errors.append(f"{where}: downloads has no {PICTURE.format(passcode)} for it")
        if (MOD / art_path(passcode)).exists():
            errors.append(f"{where}: the mod carries {art_path(passcode)}; the pictures are downloaded, never shipped")
        for key in ("name", "description"):
            bad = undrawable(card.get(key) or "")
            if bad:
                errors.append(f"{where}: the {key} has letters the game cannot draw: {bad}")
            if WIKI_ITALICS in (card.get(key) or ""):
                errors.append(f"{where}: the {key} keeps the wiki's italics marks ({WIKI_ITALICS})")
        if not card.get("description") or not fits(card["description"]):
            errors.append(f"{where}: its text does not fit the box ({LINE_LETTERS} letters, {TEXT_LINES} lines)")
        price_ = passwords.get(identity(passcode), {}).get("starchips")
        if type(price_) is not int or not 0 <= price_ < STARCHIPS_MAX:
            errors.append(f"{where}: passwords has no price under {STARCHIPS_MAX} for {identity(passcode)}")
    if set(passwords) != {identity(entry["passcode"]) for entry in listed}:
        errors.append("mod.json: passwords names other cards than the list's")
    ids = {card.get("id"): card for card in cards}
    for key, value in HEADER_PT.items():
        if lang.get(key) != value:
            errors.append(f"lang/pt-BR.json: {key!r} is not the generator's")
    for cid, own in (lang.get("cards") or {}).items():
        where = f"lang/pt-BR.json cards[{cid!r}]"
        if cid not in ids or not own or set(own) - {"name", "description"}:
            errors.append(f"{where}: no card of the mod, or keys other than name and description")
            continue
        for key, value in own.items():
            if not isinstance(value, str) or not value or undrawable(value) \
                    or value != unicodedata.normalize("NFC", value) or value == ids[cid].get(key):
                errors.append(f"{where}: its {key} is empty, the English, not composed or has letters the game "
                              "cannot draw")
            if isinstance(value, str) and WIKI_ITALICS in value:
                errors.append(f"{where}: its {key} keeps the wiki's italics marks ({WIKI_ITALICS})")
        if "description" in own and not fits(own["description"]):
            errors.append(f"{where}: its text does not fit the box")


def check(game=None):
    errors = []
    listed = read_list(errors)
    if errors:
        return errors, "the list"
    check_static(listed, errors)
    if errors:
        return errors, "the rules"
    english, portuguese = read_cache("en"), read_cache("pt")
    if english is None or portuguese is None:
        return [], f"the rules ({len(listed)} cards; no kept YGOPRODeck answers in {shown(CACHE)}, " \
                   "so not compared with build)"
    passcodes = {entry["passcode"] for entry in listed}
    if not passcodes <= english[1] or not passcodes <= portuguese[1]:
        return [f"the kept YGOPRODeck answers in {shown(CACHE)} miss cards of the list: run build"], ""
    data = load_disc(game)
    if data is None:
        return [], f"the rules ({len(listed)} cards; the disc was not found, so not compared with build)"
    text, lang_text, _, problems = generate(listed, english[0], portuguese[0], data)
    if problems:
        return problems, ""
    for path, wanted in ((MANIFEST, text), (LANG_PT, lang_text)):
        if path.read_text(encoding="utf-8") != wanted:
            errors.append(f"{shown(path)} is not what build writes: run tools/pc/anime_cards.py build")
    return errors, f"the rules and build's output ({len(listed)} cards)"


def build(game=None):
    errors = []
    listed = read_list(errors)
    if errors:
        return errors
    data = load_disc(game)
    if data is None:
        return ["the disc was not found; name it with --game <folder or .bin>"]
    passcodes = [entry["passcode"] for entry in listed]
    try:
        english, portuguese = fetch(passcodes, "en"), fetch(passcodes, "pt")
    except (OSError, ValueError) as problem:   # urllib's errors are OSErrors
        return [f"YGOPRODeck could not be asked: {problem}"]
    text, lang_text, summary, problems = generate(listed, english, portuguese, data)
    if problems:
        return problems
    (MOD / "lang").mkdir(parents=True, exist_ok=True)
    MANIFEST.write_text(text, encoding="utf-8", newline="\n")
    LANG_PT.write_text(lang_text, encoding="utf-8", newline="\n")
    names = sum("name" in own for _, own in summary)
    texts = sum("description" in own for _, own in summary)
    shared = Counter(base.id for base, _ in summary)
    print(f"{len(summary)} cards -> {shown(MANIFEST)}; in Portuguese {names} names and {texts} texts "
          f"-> {shown(LANG_PT)}; {len(shared)} bases")
    return []


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("command", nargs="?", choices=("build",), help="write the mod")
    parser.add_argument("--check", action="store_true", help="say whether the mod keeps the rules (no network)")
    parser.add_argument("--game", help="the disc: a folder or a .bin (default: where the port looks)")
    args = parser.parse_args(argv)
    if args.command == "build" and not args.check:
        errors = build(args.game)
        for error in errors:
            print(error, file=sys.stderr)
        return 1 if errors else 0
    if not args.check:
        parser.print_usage(sys.stderr)
        return 2
    errors, what = check(args.game)
    for error in errors:
        print(error, file=sys.stderr)
    if errors:
        print(f"{len(errors)} error(s)", file=sys.stderr)
        return 1
    print(f"{shown(MOD)}: keeps {what}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
