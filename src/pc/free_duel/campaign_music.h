#ifndef MEMORIES_PC_FREE_DUEL_CAMPAIGN_MUSIC_H
#define MEMORIES_PC_FREE_DUEL_CAMPAIGN_MUSIC_H
/* Audio > Campaign music in Free Duel: a duel started from the Free Duel grid
 * plays the song the opponent's campaign duel does, instead of the Free Duel
 * one (notes/bgm-frontend-commands.md has the table and how it was read).
 *
 * The campaign's song is not the opponent's: Text_StartCampaignDuel takes it
 * from the story script's duel record (F8 0D opponent win loss terrain song,
 * src/game/duel_effect_text.c), so the rule here is the song of the opponent's
 * (last) campaign duel.
 *
 * The animated battle has its own song, which that same handler picks from
 * the opponent id. It cannot be called from here -- it is three tests inside
 * the campaign's text handler, which needs a campaign text stream to run --
 * so CampaignMusic_BattleForDuelist repeats them, and a change there must be
 * made in both. */

/* The song (a driver id, 0x7200 as SD_BGMPlay takes it) of `duelist`'s
 * campaign duel, or `fallback` when it has none: a duelist without a record
 * in the campaign (Deck Build, Duel Master K) and one a mod added (which has
 * no campaign duel at all). 1 to 39 are the disc's opponents. */
int CampaignMusic_ForDuelist(int duelist, int fallback);
/* The animated battle's song for `duelist`'s campaign duel, `fallback` when
 * it has none: the same rule Text_StartCampaignDuel applies to the opponent
 * id (src/game/duel_effect_text.c). */
int CampaignMusic_BattleForDuelist(int duelist, int fallback);

#endif
