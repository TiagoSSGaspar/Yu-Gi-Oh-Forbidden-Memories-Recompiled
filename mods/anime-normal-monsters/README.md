# Anime monsters

A data-only mod that adds 100 official Normal Monsters the disc does not
have:

- 43 seen in the anime's Duelist Kingdom and Battle City (two of them only
  outside a duel);
- 57 more Normal Monsters from the card game's sets of the same years
  (2002-2004).

The mod is **off by default**. Turn it on in Game > Mods. The cards are made
when the game starts, so they appear after a restart.

It does not work together with **3D Monsters** (`"conflicts":
["3d-monsters"]`): the disc has no 3D models of these monsters, so each would
stand on the field as its base's model, another monster. The Mods window will
not apply the two together ("does not work together with ... switch one of
them off"), and if both are on as the game starts, this mod stays off for that
run. Switch 3D Monsters off to play with these cards.

Each card is a new card, after the disc's 722. It has its official English
name, text, type, attribute, level, ATK and DEF, and its official password.
The rest comes from a monster of the disc that has no effect, the card's
*base* (`copy`): its fusions, its 3D model and the equips it takes. The base
is a Normal Monster of the disc of the same type, with the nearest level, then
the nearest ATK. That base is never an effect, fusion or ritual monster,
never a ritual's result, and never a piece of Exodia.

A card is won in its base's place, from the duelists who drop the base. An
opponent whose deck has the base may be dealt the card instead. You can also
buy it on the Password screen with its
password, at its base's price. When the base's price is 999,999 starchips (the
disc's price for a card it does not really sell), the card costs ATK / 10 x 3
starchips instead, rounded to tens.

When the game's language is Brazilian Portuguese, a card has Konami's own
Portuguese name (68 cards) and text (70). The text is used only when it fits
the card's box. Otherwise the English stays. No name or text is made up or
shortened.

## The pictures

The mod carries no pictures. When you switch the mod on in the Mods window,
the game downloads the cards' pictures, about 14 MB, from YGOPRODeck
(`images.ygoprodeck.com`), and Apply changes waits until they are in, so the
cards show them from the first duel after the restart. Without the internet
the mod cannot be applied; switch it off and on again to try again. The
pictures are saved in your user folder under
`mod-files/anime-normal-monsters/art/`, never in the mod's folder. If some go
missing later, the game asks at start to download them again, and offers to
restart when they are in; until then a card shows its base's picture
([Pictures the game downloads](../../notes/more-cards.md#pictures-the-game-downloads)).

## Where the list comes from

[`tools/pc/anime_cards/list.json`](../../tools/pc/anime_cards/list.json)
names the cards by passcode, with where each one was seen.

- Anime cards give the episodes and the duelist who played them.
- Fill cards give their first TCG date.

The anime cards were gathered from the episodes of both arcs. Cards the disc
already has were left out (checked by password and name), and so were cards
of another kind or of a type the game lacks. The list was then filled with
the most viewed Normal Monsters on YGOPRODeck that were first printed in the
TCG in 2002-2004. A card is in the list only if its official English text
fits the card's box whole: X-Head Cannon and Warrior of Zera do not, so the
next two fill cards took their places.

`mod.json` and `lang/pt-BR.json` are written by
[`tools/pc/anime_cards.py`](../../tools/pc/anime_cards.py) from the list, the
YGOPRODeck API and the player's disc. Its docstring gives every rule. Edit the
list and run `python3 tools/pc/anime_cards.py build`. Do not edit the files
by hand. `python3 tools/pc/anime_cards.py --check` (CTest `pc_anime_cards`)
checks them.
