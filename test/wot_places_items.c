#include "global.h"
#include "event_data.h"
#include "item.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "regions.h"
#include "string_util.h"
#include "wot_nuzlocke.h"
#include "wot_permanent_mega.h"
#include "wot_randomizer.h"
#include "test/battle.h"
#include "constants/items.h"
#include "constants/region_map_sections.h"

// Regional evolutions by place (include/regions.h), RANDOM ITEMS
// (src/wot_randomizer.c) and Eternal Floette keeping its form.

static u32 EvolveWithItem(u16 species, u16 item, u32 mapsec)
{
    ZeroPlayerPartyMons();
    CreateMon(&gPlayerParty[0], species, 30, 0x1000, OTID_STRUCT_PLAYER_ID);
    gMapHeader.regionMapSectionId = mapsec;
    return GetEvolutionTargetSpecies(&gPlayerParty[0], EVO_MODE_ITEM_CHECK, item, NULL, NULL, CHECK_EVO);
}

static u32 EvolveByLevel(u16 species, u32 level, u32 mapsec)
{
    ZeroPlayerPartyMons();
    CreateMon(&gPlayerParty[0], species, level, 0x1000, OTID_STRUCT_PLAYER_ID);
    gMapHeader.regionMapSectionId = mapsec;
    return GetEvolutionTargetSpecies(&gPlayerParty[0], EVO_MODE_NORMAL, ITEM_NONE, NULL, NULL, CHECK_EVO);
}

TEST("(WoT) Regional forms evolve in Sennen, Shin Tokyo and Frostwood")
{
    u32 mapsec = gMapHeader.regionMapSectionId;

    EXPECT_EQ(EvolveWithItem(SPECIES_PIKACHU, ITEM_THUNDER_STONE, MAPSEC_TRADEWIND_TOWN), SPECIES_RAICHU);
    EXPECT_EQ(EvolveWithItem(SPECIES_PIKACHU, ITEM_THUNDER_STONE, MAPSEC_ROUTE_2), SPECIES_RAICHU_ALOLA);
    EXPECT_EQ(EvolveWithItem(SPECIES_EXEGGCUTE, ITEM_LEAF_STONE, MAPSEC_SENNEN_LINE), SPECIES_EXEGGUTOR_ALOLA);
    EXPECT_EQ(EvolveByLevel(SPECIES_KOFFING, 40, MAPSEC_SHIN_TOKYO), SPECIES_WEEZING_GALAR);
    EXPECT_EQ(EvolveByLevel(SPECIES_KOFFING, 40, MAPSEC_FROSTWOOD_TOWN), SPECIES_WEEZING);
    EXPECT_EQ(EvolveByLevel(SPECIES_QUILAVA, 40, MAPSEC_FROSTWOOD_TOWN), SPECIES_TYPHLOSION_HISUI);
    EXPECT_EQ(EvolveByLevel(SPECIES_QUILAVA, 40, MAPSEC_OLDALE_TOWN), SPECIES_TYPHLOSION_HISUI);
    EXPECT_EQ(EvolveByLevel(SPECIES_QUILAVA, 40, MAPSEC_SHIN_TOKYO), SPECIES_TYPHLOSION);
    gMapHeader.regionMapSectionId = mapsec;
}

TEST("(WoT) The two scrolls evolve Kubfu and are used up")
{
    u32 mapsec = gMapHeader.regionMapSectionId;

    EXPECT_NE(EvolveWithItem(SPECIES_KUBFU, ITEM_SCROLL_OF_DARKNESS, mapsec), SPECIES_NONE);
    EXPECT_NE(EvolveWithItem(SPECIES_KUBFU, ITEM_SCROLL_OF_WATERS, mapsec), SPECIES_NONE);
    EXPECT_EQ(GetItemPocket(ITEM_SCROLL_OF_DARKNESS), POCKET_ITEMS);
    EXPECT_EQ(GetItemPocket(ITEM_SCROLL_OF_WATERS), POCKET_ITEMS);
    EXPECT_EQ(GetItemImportance(ITEM_SCROLL_OF_DARKNESS), 0);
    EXPECT_EQ(GetItemImportance(ITEM_SCROLL_OF_WATERS), 0);
    EXPECT_GT(GetItemPrice(ITEM_SCROLL_OF_DARKNESS), 0);
    EXPECT_GT(GetItemPrice(ITEM_SCROLL_OF_WATERS), 0);
}

TEST("(WoT) Random items: off leaves every item alone")
{
    u32 item;

    WotSetRandomItems(FALSE);
    for (item = 1; item < ITEMS_COUNT; item++)
        EXPECT_EQ(WotRandomizeFoundItem(item, 0x1234), item);
}

TEST("(WoT) Random items: same kind, same place same item, key items untouched")
{
    static const u16 sKept[] = {ITEM_MASTER_BALL, ITEM_SACRED_ASH, ITEM_CARVED_MASK, ITEM_RIFT_SHARD, ITEM_RIFT_CORE,
                                ITEM_RIFT_HEART, ITEM_GARCHOMPITE, ITEM_HM_SURF, ITEM_BLACK_GLASSES, ITEM_HEART_SCALE,
                                ITEM_CATALPA_BOW, ITEM_FENTANYL, ITEM_TM51, ITEM_TM59};
    u32 i, place, changed = 0;

    WotSetRandomItems(TRUE);
    for (place = 0; place < 64; place++)
    {
        u32 ball = WotRandomizeFoundItem(ITEM_POKE_BALL, place);
        u32 potion = WotRandomizeFoundItem(ITEM_POTION, place);

        EXPECT_EQ(GetItemPocket(ball), POCKET_POKE_BALLS);
        EXPECT_NE(ball, ITEM_MASTER_BALL);
        EXPECT_EQ(GetItemPocket(potion), GetItemPocket(ITEM_POTION));
        EXPECT_EQ(WotRandomizeFoundItem(ITEM_POKE_BALL, place), ball);
        changed += (ball != ITEM_POKE_BALL);
        for (i = 0; i < ARRAY_COUNT(sKept); i++)
            EXPECT_EQ(WotRandomizeFoundItem(sKept[i], place), sKept[i]);
    }
    EXPECT_GT(changed, 32);
    WotSetRandomItems(FALSE);
}

TEST("(WoT) Random items: the first 50 TMs trade places and none is lost")
{
    u8 old[TRAINER_ID_LENGTH];
    bool8 seen[50];
    u32 i, save, bad = 0;

    memcpy(old, gSaveBlock2Ptr->playerTrainerId, sizeof(old));
    WotSetRandomItems(TRUE);
    for (save = 0; save < 40; save++)
    {
        gSaveBlock2Ptr->playerTrainerId[0] = save * 37;
        gSaveBlock2Ptr->playerTrainerId[1] = save;
        memset(seen, 0, sizeof(seen));
        for (i = 0; i < 50; i++)
        {
            u32 tm = WotRandomizeFoundItem(ITEM_TM01 + i, i);

            if (tm < ITEM_TM01 || tm >= ITEM_TM01 + 50 || seen[tm - ITEM_TM01])
                bad++;
            else
                seen[tm - ITEM_TM01] = TRUE;
        }
    }
    EXPECT_EQ(bad, 0);
    WotSetRandomItems(FALSE);
    memcpy(gSaveBlock2Ptr->playerTrainerId, old, sizeof(old));
}

TEST("(WoT) Random items and Nuzlocke share a byte without touching each other")
{
    WotNuzlocke_ResetSave();
    WotSetRandomItems(TRUE);
    EXPECT(!WotNuzlocke_IsOn());
    WotNuzlocke_SetOn(TRUE);
    EXPECT(WotNuzlocke_IsOn());
    EXPECT(WotRandomItemsOn());
    WotNuzlocke_SetOn(FALSE);
    EXPECT(!WotNuzlocke_IsOn());
    EXPECT(WotRandomItemsOn());
    WotSetRandomItems(FALSE);
    EXPECT(!WotRandomItemsOn());
    WotNuzlocke_SetOn(TRUE);
    WotSetRandomItems(TRUE);
    WotSetRandomItems(FALSE);
    EXPECT(WotNuzlocke_IsOn());
    WotNuzlocke_ResetSave();
}

TEST("(WoT) A Floette that knows Light of Ruin gets its Eternal form back on Continue")
{
    u16 move = MOVE_LIGHT_OF_RUIN;
    struct BoxPokemon boxMon;

    ZeroPlayerPartyMons();
    CreateMon(&gPlayerParty[0], SPECIES_FLOETTE, 50, 0x1000, OTID_STRUCT_PLAYER_ID);
    SetMonData(&gPlayerParty[0], MON_DATA_MOVE1, &move);
    CreateMon(&gPlayerParty[1], SPECIES_FLOETTE, 50, 0x1001, OTID_STRUCT_PLAYER_ID);
    boxMon = gPlayerParty[0].box;
    SetBoxMonAt(0, 0, &boxMon);
    boxMon = gPlayerParty[1].box;
    SetBoxMonAt(0, 1, &boxMon);
    WotRestoreEternalFloette();
    EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_FLOETTE_ETERNAL);
    EXPECT_EQ(GetMonData(&gPlayerParty[1], MON_DATA_SPECIES), SPECIES_FLOETTE);
    EXPECT_EQ(GetBoxMonDataAt(0, 0, MON_DATA_SPECIES), SPECIES_FLOETTE_ETERNAL);
    EXPECT_EQ(GetBoxMonDataAt(0, 1, MON_DATA_SPECIES), SPECIES_FLOETTE);
    ZeroBoxMonAt(0, 0);
    ZeroBoxMonAt(0, 1);
}

SINGLE_BATTLE_TEST("(WoT) Mega Floette goes back to Eternal Floette, fainted or not")
{
    bool32 faints = FALSE;

    PARAMETRIZE { faints = FALSE; }
    PARAMETRIZE { faints = TRUE; }
    GIVEN {
        PLAYER(SPECIES_FLOETTE_ETERNAL) { Item(ITEM_FLOETTITE); HP(faints ? 1 : 200); MaxHP(200); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (faints)
            TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); MOVE(opponent, MOVE_POUND); SEND_OUT(player, 1); }
        else
            TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_MEGA_EVOLUTION, player);
    } THEN {
        if (!faints)
            EXPECT_EQ(player->species, SPECIES_FLOETTE_MEGA);
        else
            EXPECT_EQ(GetMonData(&gPlayerParty[0], MON_DATA_SPECIES), SPECIES_FLOETTE_ETERNAL);
        EXPECT_EQ(WotGetMegaBaseSpecies(SPECIES_FLOETTE_MEGA), SPECIES_FLOETTE_ETERNAL);
    }
}
