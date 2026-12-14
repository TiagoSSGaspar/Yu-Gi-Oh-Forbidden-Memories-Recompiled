/* The campaign's duel song, by opponent (campaign_music.h).
 *
 * Obtained from the campaign's own duel records, the F8 0D command of the
 * story text (Text_StartCampaignDuel, src/game/duel_effect_text.c): the
 * retail US text bank was read out (notes/pc-port-symbol-evidence.csv, the
 * BGM command rows), and the PAL text packs in languages/ carry the same
 * records, every opponent with one song, all five packs agreeing with each
 * other (notes/bgm-frontend-commands.md lists each opponent's record and its
 * line). A duelist whose record comes up more than once (Jono, the villagers,
 * the mages) has the same song each time, and the last one is what is kept.
 *
 * Free Duel is 0x7270 for every opponent: Main_StartDuel stores it
 * (src/game/duel_scene.c), and the grid's song is 0x72C0. */
#include "campaign_music.h"
#include "types.h"

/* Indexed by the disc's duelist id (Tables_DuelistNames, pc/cards/tables.h):
 * 0 is Deck Build, never an opponent, and 39 Duel Master K has no campaign
 * duel -- it is Free-Duel-only -- so both keep the fallback. */
static const int campaign_songs[40] = {
    0,       /*  0 Deck Build */
    0x7200,  /*  1 Simon Muran */
    0x7200,  /*  2 Teana */
    0x7200,  /*  3 Jono */
    0x7200,  /*  4 Villager 1 */
    0x7200,  /*  5 Villager 2 */
    0x7200,  /*  6 Villager 3 */
    0x7240,  /*  7 Seto */
    0x7230,  /*  8 Heishin */
    0x71D0,  /*  9 Rex Raptor */
    0x71D0,  /* 10 Weevil Underwood */
    0x71D0,  /* 11 Mai Valentine */
    0x71D0,  /* 12 Bandit Keith */
    0x71E0,  /* 13 Shadi */
    0x71E0,  /* 14 Yami Bakura */
    0x71E0,  /* 15 Pegasus */
    0x71E0,  /* 16 Isis */
    0x71F0,  /* 17 Kaiba */
    0x7210,  /* 18 Mage Soldier */
    0x7200,  /* 19 Jono 2nd */
    0x7200,  /* 20 Teana 2nd */
    0x7210,  /* 21 Ocean Mage */
    0x7220,  /* 22 High Mage Secmeton */
    0x7210,  /* 23 Forest Mage */
    0x7220,  /* 24 High Mage Anubisius */
    0x7210,  /* 25 Mountain Mage */
    0x7220,  /* 26 High Mage Atenza */
    0x7210,  /* 27 Desert Mage */
    0x7220,  /* 28 High Mage Martis */
    0x7210,  /* 29 Meadow Mage */
    0x7220,  /* 30 High Mage Kepura */
    0x7210,  /* 31 Labyrinth Mage */
    0x7240,  /* 32 Seto 2nd */
    0x7220,  /* 33 Guardian Sebek */
    0x7220,  /* 34 Guardian Neku */
    0x7230,  /* 35 Heishin 2nd */
    0x7240,  /* 36 Seto 3rd */
    0x7250,  /* 37 DarkNite */
    0x7260,  /* 38 Nitemare */
    0,       /* 39 Duel Master K */
};

int CampaignMusic_ForDuelist(int duelist, int fallback)
{
    /* Past the disc's forty are the duelists a mod added, with no campaign
     * duel: nothing there is theirs. */
    if (duelist <= 0 || duelist >= (int)(sizeof campaign_songs / sizeof campaign_songs[0])) return fallback;
    return campaign_songs[duelist] ? campaign_songs[duelist] : fallback;
}

int CampaignMusic_BattleForDuelist(int duelist, int fallback)
{
    /* The animated battle's song, which Text_StartCampaignDuel picks from
     * the opponent id after the duel's own (src/game/duel_effect_text.c,
     * "gDuel_wAnimatedBattleBgmCommand = 0x72A0; if ((u32)(x - 9) < 8) ...").
     * That rule is three tests inside the campaign's text handler, which
     * needs a campaign text stream to run, so it cannot be called from here;
     * the tests are the game's, in its order and with its signed/unsigned
     * comparisons, and a change there must be made here too. A duelist with
     * no campaign duel keeps the Free Duel battle song. */
    if (!CampaignMusic_ForDuelist(duelist, 0)) return fallback;
    if ((u32)(duelist - 9) < 8) return 0x7280;
    if ((s8)duelist == 0x11) return 0x7290;
    if ((s8)duelist == 0x26) return 0x72B0;
    return 0x72A0;
}
