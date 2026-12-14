/* The campaign's duel song by opponent (src/pc/free_duel/campaign_music.c):
 * the disc's thirty-nine, the two ids without a campaign duel, ids out of the
 * table, and the duelists a mod adds, which have no campaign duel at all.
 *
 * What the table is checked against is the rule that made it, not its numbers
 * again: it came from the campaign's duel records in the game's text
 * (notes/bgm-frontend-commands.md), so what is tested here is the shape those
 * records give it -- a song for every opponent that has one, the Free Duel
 * song for those that have none, and the fallback untouched otherwise. */
#include "pc/free_duel/campaign_music.h"
#include "pc/free_duel/duelists.h"
#include <assert.h>
#include <stdio.h>

#define FREE_DUEL_SONG 0x7270   /* Main_StartDuel's, every opponent */

int main(void)
{
    int id;

    /* Deck Build is no opponent, and Duel Master K has no campaign duel: both
     * are the fallback. Past 39 are a mod's duelists, also without one. */
    assert(CampaignMusic_ForDuelist(0, FREE_DUEL_SONG) == FREE_DUEL_SONG);
    assert(CampaignMusic_ForDuelist(39, FREE_DUEL_SONG) == FREE_DUEL_SONG);
    for (id = DUELISTS_RETAIL_COUNT; id < DUELISTS_RETAIL_COUNT + 8; id++)
        assert(CampaignMusic_ForDuelist(id, FREE_DUEL_SONG) == FREE_DUEL_SONG);
    /* Outside the list altogether: negative, and far past it. */
    assert(CampaignMusic_ForDuelist(-1, FREE_DUEL_SONG) == FREE_DUEL_SONG);
    assert(CampaignMusic_ForDuelist(-40, 0x1234) == 0x1234);
    assert(CampaignMusic_ForDuelist(1000, FREE_DUEL_SONG) == FREE_DUEL_SONG);

    /* Every opponent the campaign duels, 1 to 38, has a song of the campaign's
     * -- one of the duel records' -- and none is the Free Duel one or zero. */
    for (id = 1; id <= 38; id++) {
        int song = CampaignMusic_ForDuelist(id, FREE_DUEL_SONG);
        assert(song != FREE_DUEL_SONG && song >= 0x71D0 && song <= 0x7260);
        /* The same id asks the same, whatever fallback it is given. */
        assert(CampaignMusic_ForDuelist(id, 0x1111) == song);
        assert(CampaignMusic_BattleForDuelist(id, 0x7280) >= 0x7280 &&
               CampaignMusic_BattleForDuelist(id, 0x7280) <= 0x72B0);
    }
    /* The records' own pairings: the early Egyptian duels share 0x7200, the
     * mages alternate 0x7210 and 0x7220, and the last boss has his own. */
    assert(CampaignMusic_ForDuelist(1, 0) == 0x7200 && CampaignMusic_ForDuelist(20, 0) == 0x7200);
    assert(CampaignMusic_ForDuelist(21, 0) == 0x7210 && CampaignMusic_ForDuelist(22, 0) == 0x7220);
    assert(CampaignMusic_ForDuelist(38, 0) == 0x7260);
    /* The battle's song, by the campaign's rule: 0x7280 for 9-16, 0x7290 for
     * 17, 0x72B0 for 38, 0x72A0 for the rest; the fallback where there is no
     * campaign duel. */
    assert(CampaignMusic_BattleForDuelist(9, 0) == 0x7280 && CampaignMusic_BattleForDuelist(16, 0) == 0x7280);
    assert(CampaignMusic_BattleForDuelist(17, 0) == 0x7290);
    assert(CampaignMusic_BattleForDuelist(38, 0) == 0x72B0);
    assert(CampaignMusic_BattleForDuelist(1, 0) == 0x72A0 && CampaignMusic_BattleForDuelist(8, 0) == 0x72A0);
    assert(CampaignMusic_BattleForDuelist(39, 0x7280) == 0x7280 &&
           CampaignMusic_BattleForDuelist(40, 0x7280) == 0x7280);

    printf("campaign music: %d opponents checked, all fine\n", 38);
    return 0;
}
