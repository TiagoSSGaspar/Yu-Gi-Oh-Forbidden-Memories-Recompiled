#ifndef AI_HARD_MODE_PLANNER_H
#define AI_HARD_MODE_PLANNER_H

/* Independent of guest pointers: fixtures exercise the exact shipped planner. */
#define HM_ROW 5
#define HM_HAND 20
#define HM_USED 0x4000
#define HM_DOWN 0x1000
#define HM_DEFENSE 0x0800
#define HM_IMMUNE 0x0010
#define HM_PIERCE 0x0020
#define HM_DOOM 0x0040       /* its battles destroy both monsters */
#define HM_DOOM_SPARE 0x0080 /* the same, but for an immune one */
#define HM_WIN 1000000

#define HM_RESET_COPY 0
#define HM_RESET_SUMMON 0
#define HM_RESET_DUEL 1
#define HM_RESET_TURN 2

typedef struct {
    int id, effect, type, attack, defense, star, star2, flags;
    int worth; /* what a stat cut took off value(): a kill is worth as much */
    int zone;  /* an own field monster's zone + 1 (HmBoard's battles); 0 another card */
} HmCard;
typedef struct {
    HmCard own[5], enemy[5], back[5], enemy_back[5], hand[HM_HAND];
    int hand_count, lp, max_lp, enemy_lp, pinned, enemy_pinned, terrain;
    int spellbinding, shadow_spell; /* what each takes off ATK and DEF */
    unsigned char enemy_immune[5];  /* bit i: enemy[j] cannot be destroyed by own[i] */
    unsigned char enemy_shields[5]; /* attacks enemy[j] survives before N-hit immunity expires */
    unsigned char enemy_shield_reset[5]; /* HM_RESET_* for enemy[j] multi-hit shield */
    unsigned char own_pierce[5];    /* bit j: own[i] inflicts piercing damage against enemy[j] */
    unsigned char own_immune[5];    /* bit j: own[i] cannot be destroyed by enemy[j] */
    unsigned char own_shields[5];   /* attacks own[i] survives before N-hit immunity expires */
    unsigned char own_shield_reset[5];   /* HM_RESET_* for own[i] multi-hit shield */
    unsigned char enemy_pierce[5];  /* bit i: enemy[j] inflicts piercing damage against own[i] */
    /* What the two monsters' "combat" boosts on the monster each battles
     * add to a battle's difference (the game's MonsterEffects_AiBattleEdge;
     * their own boosts are in the stats): edge[i][j][d] to own i's ATK less
     * enemy j's ATK (d 0) or DEF (d 1) when i attacks j; hit[j][i][d] to
     * enemy j's ATK less own i's ATK or DEF when j attacks i. All 0 without
     * such effects. */
    int edge[5][5][2], hit[5][5][2];
} HmBoard;
typedef struct {
    int hand, fusion, guardian, attacks, defense, spells, effective;
    int materials, budget, blind_risk, material_cost, trades;
    int persistent_shield_attacks;
    int blind_defense; /* weigh a face-down defender by what a failed attack costs */
} HmOptions;
typedef struct {
    HmCard (*card)(int id);
    int (*fusion)(int a, int b);
    int (*equip)(int equipment, int monster);
    int (*terrain)(int type, int terrain);
    int (*ritual)(int card);
} HmRules;
typedef struct {
    /* Byte-for-byte contract with the game's twelve-byte pending selection. */
    unsigned char selection[12];
    int result, score, nodes;
} HmDecision;

/* The matchup the planner scores guardian stars by: the game's when the
 * adapter sets it (Duel_CalcGuardianStarMatchup), else the disc's cycles. */
extern int (*Hm_StarMatchup)(int attacker, int defender);
int Hm_StarBonus(int a, int b);
int Hm_KeepValue(HmCard card);
int Hm_ChooseStar(const HmBoard *, const HmOptions *, HmCard, int pinned);
HmDecision Hm_PlanHand(const HmBoard *, const HmOptions *, const HmRules *);
HmDecision Hm_PlanField(const HmBoard *, const HmOptions *, const HmRules *,
                        const HmDecision *retail);
#endif
