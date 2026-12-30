#include "global.h"
#include "battle_pyramid.h"
#include "event_data.h"
#include "pokemon.h"
#include "random.h"
#include "constants/battle_pyramid.h"
#include "constants/items.h"
#include "constants/pokedex.h"
#include "constants/species.h"
#include "battle_setup.h"
#include "constants/opponents.h"
#include "field_screen_effect.h"
#include "script.h"
#include "task.h"
#include "overworld.h"
#include "wot_randomizer.h"
#include "wot_nuzlocke.h"
#include "wot_mega_dimension.h"

// ============================================================================
//  WISHES OF TOMORROW -- RANDOMIZER MODE
//
//  Chosen once, at New Game (FLAG_WOT_RANDOMIZER). Every wild encounter and
//  every trainer's team is swapped for a different species; LEVELS ARE NEVER
//  TOUCHED, so the difficulty curve of the hack is preserved exactly.
//
//  The substitution is a pure function of (species, save seed):
//    * deterministic  -- the same Zigzagoon is the same replacement every
//                        time you meet one, so the world stays coherent and
//                        nothing has to be written to the save file;
//    * per-save        -- seeded from the player's own trainer id, so two
//                        playthroughs randomize differently;
//    * gen 1-9 only    -- the roll happens in NATIONAL DEX space and is mapped
//                        back with NationalPokedexNumToSpecies(), which yields
//                        base forms only. No megas, no regional forms, no
//                        Shadow duplicates, nothing outside the dex.
//
//  Deliberately NOT randomized (all of these bypass the two hook points):
//  script gifts (givemon), eggs, and static/legendary encounters set up with
//  setwildbattle -- i.e. the starters, the Shadow legendaries and every story
//  Pokemon stay exactly as written.
// ============================================================================

// A very short exemption list. Randomizer players EXPECT bosses to be rolled,
// so this is not "protect the difficulty curve" -- it is only the two battles
// whose species is load-bearing outside the battle itself:
//   * THE ONI          -- the finale; his team is the climax of the story.
//   * Draco's ARMORED MEWTWO -- you are handed that exact species afterwards
//     via givemon, which the randomizer never touches, so rolling the battle
//     would have you fight one thing and receive another.
// Shadow mons are exempted separately and automatically (see battle_main.c):
// the Shadow Log tracks them by species, so rolling them would make the log
// uncompletable and discard their custom battle art.
bool32 WotTrainerIsRandomizerExempt(void)
{
    u32 opponent;

    if (!WotRandomizerActive())
        return TRUE;   // nothing is being randomized anyway

    opponent = TRAINER_BATTLE_PARAM.opponentA;
    if (opponent == TRAINER_WALLY_VR_5 || opponent == TRAINER_WALLY_VR_4)
        return TRUE;
    // The Mega Dimension rivals: their ace is the day's rogue Mega.
    if (WotMegaDim_IsRivalTrainer(opponent))
        return TRUE;

    opponent = TRAINER_BATTLE_PARAM.opponentB;
    if (opponent == TRAINER_WALLY_VR_5 || opponent == TRAINER_WALLY_VR_4)
        return TRUE;

    return FALSE;
}

static u32 WotRandomizerSeed(void)
{
    // The trainer id is already in the save and unique per playthrough.
    return  (u32)gSaveBlock2Ptr->playerTrainerId[0]
         | ((u32)gSaveBlock2Ptr->playerTrainerId[1] << 8)
         | ((u32)gSaveBlock2Ptr->playerTrainerId[2] << 16)
         | ((u32)gSaveBlock2Ptr->playerTrainerId[3] << 24);
}

// ----------------------------------------------------------------------------
//  Deferred commit.
//
//  The settings screen runs BEFORE CB2_NewGame, and NewGameInitData() wipes
//  every flag in the save block (InitEventData -> memset). Anything the menu
//  wrote was therefore erased a moment later, which is why the randomizer
//  appeared to do nothing whichever way it was set. So the choice is ALSO
//  parked here in BSS -- which a new game does not touch -- and re-applied
//  from the tail of NewGameInitData, after the fresh trainer id (our seed)
//  exists. The PC path has no new game to survive and just writes the flags.
// ----------------------------------------------------------------------------

#define QUEUED_MASTER    (1 << 0)
#define QUEUED_STARTERS  (1 << 1)
#define QUEUED_WILD      (1 << 2)
#define QUEUED_TRAINERS  (1 << 3)
#define QUEUED_CAPS_OFF  (1 << 4)   // the NEW GAME page's LEVEL CAP row, also a flag
#define QUEUED_NUZLOCKE  (1 << 5)   // the NEW GAME page's NUZLOCKE row (SaveBlock3)
#define QUEUED_ITEMS     (1 << 6)   // RANDOM ITEMS, also SaveBlock3: it doesn't need the master

static u8 sQueuedSettings;
static bool8 sHasQueuedSettings;

// The master is on exactly while one of the three species rows is.
void WotQueueNewGameSettings(bool32 starters, bool32 wild, bool32 trainers, bool32 items, bool32 levelCapsOff, bool32 nuzlocke)
{
    sQueuedSettings = ((starters || wild || trainers) ? QUEUED_MASTER : 0)
                    | (starters     ? QUEUED_STARTERS : 0)
                    | (wild         ? QUEUED_WILD     : 0)
                    | (trainers     ? QUEUED_TRAINERS : 0)
                    | (items        ? QUEUED_ITEMS    : 0)
                    | (levelCapsOff ? QUEUED_CAPS_OFF : 0)
                    | (nuzlocke     ? QUEUED_NUZLOCKE : 0);
    sHasQueuedSettings = TRUE;
}

// Called at the very END of NewGameInitData(). Consumes the queue so a later
// new game cannot inherit a choice the player never made this time round.
void WotApplyQueuedRandomizerSettings(void)
{
    if (!sHasQueuedSettings)
        return;

    sHasQueuedSettings = FALSE;

    if (sQueuedSettings & QUEUED_MASTER)   FlagSet(FLAG_WOT_RANDOMIZER);     else FlagClear(FLAG_WOT_RANDOMIZER);
    if (sQueuedSettings & QUEUED_STARTERS) FlagSet(FLAG_WOT_RAND_STARTERS);  else FlagClear(FLAG_WOT_RAND_STARTERS);
    if (sQueuedSettings & QUEUED_WILD)     FlagSet(FLAG_WOT_RAND_WILD);      else FlagClear(FLAG_WOT_RAND_WILD);
    if (sQueuedSettings & QUEUED_TRAINERS) FlagSet(FLAG_WOT_RAND_TRAINERS);  else FlagClear(FLAG_WOT_RAND_TRAINERS);
    if (sQueuedSettings & QUEUED_CAPS_OFF) FlagSet(FLAG_WOT_LEVEL_CAPS_OFF); else FlagClear(FLAG_WOT_LEVEL_CAPS_OFF);
    WotNuzlocke_SetOn(sQueuedSettings & QUEUED_NUZLOCKE);
    WotSetRandomItems(sQueuedSettings & QUEUED_ITEMS);
}

bool32 WotRandomizerActive(void)
{
    return FlagGet(FLAG_WOT_RANDOMIZER);
}

// One of FLAG_WOT_RAND_STARTERS / _WILD / _TRAINERS, but only while the master
// switch is on. Saves from v1.2.6 and earlier can hold a sub-flag with the
// master off (the menu used to save the rows even after the master was turned
// off), and that player chose no randomizer.
bool32 WotRandomizerOption(u16 flag)
{
    return WotRandomizerActive() && FlagGet(flag);
}

// Starters come from `givemon` in the Munen script, which bypasses both hook
// points, so they are randomized explicitly through here.
u16 WotRandomizeStarter(u16 species)
{
    if (!WotRandomizerOption(FLAG_WOT_RAND_STARTERS))
        return species;
    return WotRandomizeSpecies(species);
}

u16 WotRandomizeSpecies(u16 species)
{
    u32 h;
    u32 tries;

    if (species == SPECIES_NONE || species == SPECIES_EGG)
        return species;
    if (!WotRandomizerActive())
        return species;

    // Cheap avalanche hash of the species against the save seed. Any stable
    // mixer works; this one just needs to scatter neighbouring dex numbers.
    h = (u32)species * 2654435761u;
    h ^= WotRandomizerSeed();
    h ^= h >> 13;
    h *= 0x5BD1E995u;
    h ^= h >> 15;

    // Walk forward until we land on a dex slot that resolves to a real species
    // in this build (P_FAMILY_* switches can leave holes).
    for (tries = 0; tries < 64; tries++)
    {
        u32 dexNum = 1 + ((h + tries * 7919u) % NATIONAL_DEX_COUNT);
        u16 out = NationalPokedexNumToSpecies(dexNum);

        if (out != SPECIES_NONE && gSpeciesInfo[out].baseHP != 0)
            return out;
    }

    return species; // give up rather than hand back something invalid
}

// ---------------------------------------------------------------------------
//  RANDOM ITEMS: what lies on the ground.
//
//  Item balls, scripted pickups and hidden items are swapped for another item
//  of the same kind, so a Potion is still medicine and a Fire Stone still
//  evolves something. Like the species rolls this is a pure function of the
//  save's trainer id and the place, so nothing is written to the save and a
//  reset doesn't change what a ball holds.
//
//  An item in none of these pools is never touched: key items, HMs, Mega
//  Stones, the Master Ball, Sacred Ash and everything a script asks for by
//  name. The first 50 TMs trade places among themselves, so every one of them
//  can still be found; the Game Corner's stay its own.
// ---------------------------------------------------------------------------

static const u16 sPool_Medicine[] =
{
    ITEM_POTION, ITEM_SUPER_POTION, ITEM_HYPER_POTION, ITEM_MAX_POTION, ITEM_FULL_RESTORE, ITEM_REVIVE,
    ITEM_MAX_REVIVE, ITEM_FRESH_WATER, ITEM_SODA_POP, ITEM_LEMONADE, ITEM_MOOMOO_MILK, ITEM_ENERGY_POWDER,
    ITEM_ENERGY_ROOT, ITEM_HEAL_POWDER, ITEM_REVIVAL_HERB, ITEM_ANTIDOTE, ITEM_PARALYZE_HEAL, ITEM_AWAKENING,
    ITEM_BURN_HEAL, ITEM_ICE_HEAL, ITEM_FULL_HEAL, ITEM_ETHER, ITEM_MAX_ETHER, ITEM_ELIXIR, ITEM_MAX_ELIXIR,
};

static const u16 sPool_Training[] =
{
    ITEM_HP_UP, ITEM_PROTEIN, ITEM_IRON, ITEM_CALCIUM, ITEM_ZINC, ITEM_CARBOS, ITEM_PP_UP, ITEM_PP_MAX,
    ITEM_RARE_CANDY,
};

static const u16 sPool_Battle[] =
{
    ITEM_X_ATTACK, ITEM_X_DEFENSE, ITEM_X_SP_ATK, ITEM_X_SP_DEF, ITEM_X_SPEED, ITEM_X_ACCURACY, ITEM_DIRE_HIT,
    ITEM_GUARD_SPEC,
};

static const u16 sPool_Field[] =
{
    ITEM_REPEL, ITEM_SUPER_REPEL, ITEM_MAX_REPEL, ITEM_ESCAPE_ROPE,
};

static const u16 sPool_Balls[] =
{
    ITEM_POKE_BALL, ITEM_GREAT_BALL, ITEM_ULTRA_BALL, ITEM_PREMIER_BALL, ITEM_HEAL_BALL, ITEM_NET_BALL,
    ITEM_NEST_BALL, ITEM_DIVE_BALL, ITEM_DUSK_BALL, ITEM_TIMER_BALL, ITEM_QUICK_BALL, ITEM_REPEAT_BALL,
    ITEM_LUXURY_BALL,
};

static const u16 sPool_Evolution[] =
{
    ITEM_FIRE_STONE, ITEM_WATER_STONE, ITEM_THUNDER_STONE, ITEM_LEAF_STONE, ITEM_ICE_STONE, ITEM_SUN_STONE,
    ITEM_MOON_STONE, ITEM_SHINY_STONE, ITEM_DUSK_STONE, ITEM_DAWN_STONE, ITEM_KINGS_ROCK, ITEM_METAL_COAT,
    ITEM_RAZOR_CLAW, ITEM_RAZOR_FANG, ITEM_DRAGON_SCALE, ITEM_UPGRADE, ITEM_PROTECTOR, ITEM_ELECTIRIZER,
    ITEM_MAGMARIZER, ITEM_REAPER_CLOTH, ITEM_PRISM_SCALE, ITEM_OVAL_STONE, ITEM_LINKING_CORD,
    ITEM_BLACK_AUGURITE, ITEM_PEAT_BLOCK,
};

static const u16 sPool_Valuables[] =
{
    ITEM_NUGGET, ITEM_BIG_NUGGET, ITEM_PEARL, ITEM_BIG_PEARL, ITEM_PEARL_STRING, ITEM_STARDUST,
    ITEM_STAR_PIECE, ITEM_COMET_SHARD, ITEM_TINY_MUSHROOM, ITEM_BIG_MUSHROOM, ITEM_BALM_MUSHROOM,
    ITEM_RARE_BONE,
};

static const u16 sPool_Held[] =
{
    ITEM_LIGHT_BALL, ITEM_LUCKY_PUNCH, ITEM_SILK_SCARF, ITEM_CHARCOAL, ITEM_MYSTIC_WATER, ITEM_MAGNET,
    ITEM_MIRACLE_SEED, ITEM_NEVER_MELT_ICE, ITEM_BLACK_BELT, ITEM_POISON_BARB, ITEM_SOFT_SAND, ITEM_SHARP_BEAK,
    ITEM_TWISTED_SPOON, ITEM_SILVER_POWDER, ITEM_HARD_STONE, ITEM_SPELL_TAG, ITEM_DRAGON_FANG,
    ITEM_FAIRY_FEATHER, ITEM_SEA_INCENSE, ITEM_LAX_INCENSE, ITEM_EVERSTONE, ITEM_BRIGHT_POWDER,
    ITEM_WHITE_HERB, ITEM_QUICK_CLAW, ITEM_MENTAL_HERB, ITEM_CLEANSE_TAG, ITEM_SMOKE_BALL, ITEM_FOCUS_BAND,
    ITEM_SCOPE_LENS, ITEM_LEFTOVERS, ITEM_SHELL_BELL, ITEM_WIDE_LENS, ITEM_MUSCLE_BAND, ITEM_WISE_GLASSES,
    ITEM_EXPERT_BELT, ITEM_LIFE_ORB, ITEM_FOCUS_SASH, ITEM_EVIOLITE, ITEM_ROCKY_HELMET, ITEM_AIR_BALLOON,
    ITEM_WEAKNESS_POLICY, ITEM_ASSAULT_VEST,
};

static const struct { const u16 *items; u32 count; } sItemPools[] =
{
    {sPool_Medicine, ARRAY_COUNT(sPool_Medicine)},
    {sPool_Training, ARRAY_COUNT(sPool_Training)},
    {sPool_Battle, ARRAY_COUNT(sPool_Battle)},
    {sPool_Field, ARRAY_COUNT(sPool_Field)},
    {sPool_Balls, ARRAY_COUNT(sPool_Balls)},
    {sPool_Evolution, ARRAY_COUNT(sPool_Evolution)},
    {sPool_Valuables, ARRAY_COUNT(sPool_Valuables)},
    {sPool_Held, ARRAY_COUNT(sPool_Held)},
};

#define RANDOM_TM_COUNT 50

bool32 WotRandomItemsOn(void)
{
    return (gSaveBlock3Ptr->wotNuzlocke & WOT_RAND_ITEMS) != 0;
}

void WotSetRandomItems(bool32 on)
{
    if (on)
        gSaveBlock3Ptr->wotNuzlocke |= WOT_RAND_ITEMS;
    else
        gSaveBlock3Ptr->wotNuzlocke &= ~WOT_RAND_ITEMS;
}

static u32 HashWithSeed(u32 value)
{
    value *= 2654435761u;
    value ^= WotRandomizerSeed();
    value ^= value >> 13;
    value *= 0x5BD1E995u;
    value ^= value >> 15;
    return value;
}

// place = anything that tells this pickup from the others.
u16 WotRandomizeFoundItem(u16 item, u32 place)
{
    u32 i, j;

    if (!WotRandomItemsOn())
        return item;

    if (item >= ITEM_TM01 && item < ITEM_TM01 + RANDOM_TM_COUNT)
    {
        // Steps with no factor in common with 50, so no two TMs meet.
        static const u8 sSteps[] = {3, 7, 9, 11, 13, 17, 19, 21, 23, 27, 29, 31, 33, 37, 39, 41};
        u32 hash = HashWithSeed(ITEM_TM01);

        return ITEM_TM01 + ((item - ITEM_TM01) * sSteps[hash % ARRAY_COUNT(sSteps)] + (hash >> 8)) % RANDOM_TM_COUNT;
    }

    for (i = 0; i < ARRAY_COUNT(sItemPools); i++)
    {
        for (j = 0; j < sItemPools[i].count; j++)
        {
            if (sItemPools[i].items[j] == item)
                return sItemPools[i].items[HashWithSeed(place ^ ((u32)item << 20)) % sItemPools[i].count];
        }
    }
    return item;
}

// callnative, at the top of Std_FindItem (item balls and `finditem`).
void WotRandomizeFoundItemScript(struct ScriptContext *ctx)
{
    u32 place = (gSaveBlock1Ptr->location.mapGroup << 16) | ((u8)gSaveBlock1Ptr->location.mapNum << 8) | (u8)gSpecialVar_LastTalked;

    if (CurrentBattlePyramidLocation() == PYRAMID_LOCATION_NONE)
        gSpecialVar_0x8000 = WotRandomizeFoundItem(gSpecialVar_0x8000, place);
}

// ---------------------------------------------------------------------------
//  Script glue
// ---------------------------------------------------------------------------

// VAR_0x8004 = starter slot (0/1/2) -> VAR_0x8005 = the species to show and
// give. Both `showmonpic` and `givemon` VarGet their species argument, so the
// mugshot and the Pokemon itself stay in step automatically.
void WotSetStarterSpecies(void)
{
    static const u16 sBaseStarters[3] = { SPECIES_GIBLE, SPECIES_FRIGIBAX, SPECIES_AXEW };
    u16 slot = gSpecialVar_0x8004;

    if (slot > 2)
        slot = 0;

    gSpecialVar_0x8005 = WotRandomizeStarter(sBaseStarters[slot]);
}

// Opens the settings screen from the bedroom PC and returns to the field.
void WotOpenRandomizerMenu(void)
{
    WotStartRandomizerMenu(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}
