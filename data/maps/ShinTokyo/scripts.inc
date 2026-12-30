	.equ LOCALID_ACT3_CAPTAIN, 5

	@ Flat price of any Mega Stone from the Minister.
	.set MINISTER_MEGA_STONE_PRICE, 10000
	.equ LOCALID_ARREST_OFFICER, 6
	.equ LOCALID_ARREST_OPERATIVE, 7
	.equ LOCALID_JAIL_GUARD_A, 8
	.equ LOCALID_JAIL_GUARD_B, 9
	.equ LOCALID_ARREST_ZOROARK, 10
	.equ LOCALID_ARREST_GOON_A, 11
	.equ LOCALID_ARREST_GOON_B, 12
	.equ LOCALID_ARREST_GOON_C, 13
	@ Local ids are map.json order, so a porymap pass that adds or deletes an
	@ object shifts them -- deleting the billboard light moved Lugia 45 -> 44.
	@ Re-check these two against the object list after any porymap edit.
	.equ LOCALID_SHINTOKYO_LUGIA, 44
	.equ LOCALID_SHINTOKYO_FERRY, 39

ShinTokyo_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, ShinTokyo_OnTransition
	map_script MAP_SCRIPT_ON_LOAD, ShinTokyo_OnLoad
	map_script MAP_SCRIPT_ON_FRAME_TABLE, ShinTokyo_OnFrame
	.byte 0

ShinTokyo_OnFrame:
	map_script_2 VAR_TEMP_4, 0, ShinTokyo_EventScript_DracoCall
	.2byte 0

@ ============================================================================
@  POST-GAME HOOK -- DRACO'S CALL (fires on the first city entry after the
@  hideout welcome scene: "you think it's over?"). Unlocks the dockhouse
@  (warps 9/10 -> MewtwoPostGame) where he waits with ARMORED MEWTWO.
@ ============================================================================
ShinTokyo_EventScript_HideFerry::
	setflag FLAG_WOT_HIDE_FRONTIER_FERRY
	return

@ ============================================================================
@  THE FRONTIER FERRY -- post-game only. Docks at the Shin-Tokyo waterfront
@  and runs to the Battle Frontier, arriving at the same harbour tile the
@  vanilla SS Tidal uses (BattleFrontier_OutsideWest 19,67).
@ ============================================================================
@ The deckhand on the quay (and the ship herself) run the crossing. The
@ departure is the gondola trick: WotShipDepart slides the ship's SPRITE out
@ east while the object stays on its tile, so nothing despawns mid-animation.
ShinTokyo_EventScript_FerryHand::
	lock
	faceplayer
	msgbox ShinTokyo_Text_FerryAsk, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, ShinTokyo_EventScript_FerryDeclined
	msgbox ShinTokyo_Text_FerryBoard, MSGBOX_DEFAULT
	closemessage
	applymovement OBJ_EVENT_ID_PLAYER, ShinTokyo_Movement_WatchFerry
	waitmovement 0
	delay 20
	playse SE_SHIP
	setvar VAR_0x8004, LOCALID_SHINTOKYO_FERRY
	special WotShipDepart
	waitstate
	delay 40
	fadescreen FADE_TO_BLACK
	warp MAP_BATTLE_FRONTIER_OUTSIDE_WEST, 19, 67
	waitstate
	release
	end

ShinTokyo_Movement_WatchFerry:
	face_down
	step_end

ShinTokyo_EventScript_FerryDeclined::
	msgbox ShinTokyo_Text_FerryDeclined, MSGBOX_DEFAULT
	release
	end

ShinTokyo_EventScript_DracoCall::
	lockall
	setvar VAR_TEMP_4, 1
	goto_if_unset FLAG_SYS_GAME_CLEAR, ShinTokyo_EventScript_DracoCallSkip
	goto_if_unset FLAG_WOT_POSTGAME_WELCOME_DONE, ShinTokyo_EventScript_DracoCallSkip
	goto_if_set FLAG_WOT_DRACO_CALL_DONE, ShinTokyo_EventScript_DracoCallSkip
	delay 20
	pokenavcall ShinTokyo_Text_DracoCall
	waitmessage
	closemessage
	setflag FLAG_WOT_DRACO_CALL_DONE
ShinTokyo_EventScript_DracoCallSkip::
	releaseall
	end

@ Hotel Z's door is sealed until the Mega Doomsday intro. Stepping in front of
@ it says why; after the intro the step is silent.
ShinTokyo_EventScript_HotelZSealed::
	goto_if_set FLAG_WOT_MEGA_DOOMSDAY_INTRO, ShinTokyo_EventScript_HotelZSealedDone
	lockall
	msgbox ShinTokyo_Text_HotelZSealed, MSGBOX_DEFAULT
	releaseall
ShinTokyo_EventScript_HotelZSealedDone::
	end

ShinTokyo_Text_HotelZSealed::
	.string "The doors are sealed. Word is the\n"
	.string "hotel's owners are in Tradewind.$"

@ Tile edits must run in ON_LOAD -- ON_TRANSITION fires before the map layout
@ is loaded, so a setmetatile there is thrown away (the fence never opened).
ShinTokyo_OnLoad::
	special WotHotelZ_SetupShinTokyoDoor
	call_if_set FLAG_ACT3_RED_ALERT, ShinTokyo_OnLoad_RedAlert
	end

@ the rebels kick a panel out of the lattice fence: the broken-panel
@ metatile with DOOR behavior lands on the hideout warp at (16,12).
ShinTokyo_OnLoad_RedAlert::
	setmetatile 16, 12, 0x1F0, FALSE
	return

@ Scene-only NPCs (the Captain, the arrest cast) stay hidden on every load;
@ their cutscenes addobject/removeobject them. Red alert reveals the Shadow
@ patrols.
@ NOTE: there is deliberately NO layout swap here any more. A second copied
@ layout went stale the moment the map was repainted in Porymap (the city
@ reverted to the pre-edit version after the jailbreak). ONE layout --
@ LAYOUT_SHIN_TOKYO, the one Porymap edits -- is the source of truth. The
@ tide beat is gated in script instead (see ShinTokyo_EventScript_SurfToIsland).
ShinTokyo_OnTransition::
	@ Hotel Z's sign is always up (no flag on its object). It stays lit through
	@ the jailbreak too.
	setflag FLAG_HIDE_ACT3_CAPTAIN
	@ Lugia is only ever on the water during its own scene (hide-flags default
	@ CLEAR, so this has to be re-set on every load, ferry-style).
	setflag FLAG_HIDE_SHINTOKYO_LUGIA
	setflag FLAG_HIDE_ACT3_ARREST_NPCS
	@ Hide-flags default CLEAR, so the ferry must be hidden explicitly on every
	@ pre-clear load (see the round-6 jet bug for why this matters).
	call_if_unset FLAG_SYS_GAME_CLEAR, ShinTokyo_EventScript_HideFerry
	goto_if_set FLAG_SYS_GAME_CLEAR, ShinTokyo_OnTransition_PostGame
	goto_if_set FLAG_ACT3_RED_ALERT, ShinTokyo_OnTransition_RedAlert
	setflag FLAG_HIDE_ACT3_PATROLS
	@ jumbotron: the Leader smiles down until the city turns on you
	clearflag FLAG_HIDE_WOT_LEADER_SCREEN
	setflag FLAG_HIDE_WOT_WANTED_POSTER
	end
@ The liberated city: the storm breaks, every screen goes dark, and not one
@ Mutrid uniform is left on the streets.
ShinTokyo_OnTransition_PostGame::
	setrespawn HEAL_LOCATION_REBEL_HIDEOUT
	setweather WEATHER_SUNNY
	@ the trade lanes reopen: the Frontier ferry starts calling at the docks
	clearflag FLAG_WOT_HIDE_FRONTIER_FERRY
	setflag FLAG_HIDE_ACT3_JAIL_GUARDS
	setflag FLAG_WOT_HIDE_POSTGAME_MUTRIDS
	setflag FLAG_HIDE_WOT_LEADER_SCREEN
	setflag FLAG_HIDE_WOT_WANTED_POSTER
	@ The patrols are the exception to the empty streets: three hold-outs who
	@ never got the memo, left standing as the post-game Shadow hunting ground.
	@ They only fight when spoken to (sight 0) and their teams re-roll from the
	@ whole Shadow roster now that the Oni is gone, so the defeat flags clear
	@ on every visit exactly as they do under red alert.
	clearflag FLAG_HIDE_ACT3_PATROLS
	cleartrainerflag TRAINER_NATE
	cleartrainerflag TRAINER_MACEY
	cleartrainerflag TRAINER_CLIFFORD
	end
ShinTokyo_OnTransition_RedAlert::
	@ Any red-alert street whiteout comes back to the hideout cots -- never
	@ the jail cell (whiting out there walked the player straight back into
	@ the sight guards: the "respawns into battle" loop).
	setrespawn HEAL_LOCATION_REBEL_HIDEOUT
	clearflag FLAG_HIDE_ACT3_PATROLS
	@ The patrols re-form every time the city is re-entered: defeat flags
	@ clear here, and their teams re-roll from the pool at battle start
	@ (WotTryRandomizeShadowPatrol in battle_main.c).
	cleartrainerflag TRAINER_NATE
	cleartrainerflag TRAINER_MACEY
	cleartrainerflag TRAINER_CLIFFORD
	@ jumbotron swaps to the bounty
	setflag FLAG_HIDE_WOT_LEADER_SCREEN
	clearflag FLAG_HIDE_WOT_WANTED_POSTER
	end

@ ============================================================================
@  ACT 3, STEP 1 -- NEON DISTRICT SHELL
@  Placeholder layout: Night Market tileset stands in for the neon city until
@  real art lands. Building shells (gym / black market / battle cafe / blocks)
@  are painted but their doors are signs -- interiors come later. The south
@  water is VISIBLE AND LOCKED (mirror-water tiles, collision 1): Surf is
@  unlocked by the Distortion Badge but the tides are up until Step 5/7.
@  The lone goon teaches the mask system in safety (shared GoonNod script:
@  masked = deferential, unmasked = suspicious).
@ ============================================================================

ShinTokyo_EventScript_Citizen1::
	lock
	faceplayer
	goto_if_set FLAG_ACT3_RED_ALERT, ShinTokyo_EventScript_CitizenRedAlert
	msgbox ShinTokyo_Text_Citizen1, MSGBOX_DEFAULT
	release
	end

ShinTokyo_EventScript_Citizen2::
	lock
	faceplayer
	goto_if_set FLAG_ACT3_RED_ALERT, ShinTokyo_EventScript_CitizenRedAlert
	msgbox ShinTokyo_Text_Citizen2, MSGBOX_DEFAULT
	release
	end

ShinTokyo_EventScript_Citizen3::
	lock
	faceplayer
	goto_if_set FLAG_ACT3_RED_ALERT, ShinTokyo_EventScript_CitizenRedAlert
	msgbox ShinTokyo_Text_Citizen3, MSGBOX_DEFAULT
	release
	end

ShinTokyo_EventScript_CitizenRedAlert::
	goto_if_set FLAG_SYS_GAME_CLEAR, ShinTokyo_EventScript_CitizenFree
	msgbox ShinTokyo_Text_CitizenRedAlert, MSGBOX_DEFAULT
	release
	end

ShinTokyo_EventScript_CitizenFree::
	msgbox ShinTokyo_Text_CitizenFree, MSGBOX_DEFAULT
	release
	end

@ At red alert every enemy engages regardless of the mask (Step 5). The full
@ hostile-patrol conversion is a later pass -- this goon at least stops
@ being fooled.
ShinTokyo_EventScript_StreetGoon::
	lock
	faceplayer
	goto_if_set FLAG_ACT3_RED_ALERT, ShinTokyo_EventScript_StreetGoonHostile
	goto OniMask_EventScript_GoonNod

ShinTokyo_EventScript_StreetGoonHostile::
	msgbox ShinTokyo_Text_GoonRedAlert, MSGBOX_DEFAULT
	release
	end

@ --- Red-alert Shadow patrols (the city as snag grounds, v1) ----------------
@ Sight trainers fielding snaggable Shadow mons; they appear the moment the
@ red alert is up (FLAG_HIDE_ACT3_PATROLS cleared in ON_TRANSITION).
ShinTokyo_EventScript_Patrol1::
	goto_if_set FLAG_SYS_GAME_CLEAR, ShinTokyo_EventScript_PatrolHoldout1
	trainerbattle_single TRAINER_NATE, ShinTokyo_Text_Patrol1Intro, ShinTokyo_Text_Patrol1Defeat
	msgbox ShinTokyo_Text_PatrolPost, MSGBOX_AUTOCLOSE
	call Wot_EventScript_SnagProgress
	end

ShinTokyo_EventScript_Patrol2::
	goto_if_set FLAG_SYS_GAME_CLEAR, ShinTokyo_EventScript_PatrolHoldout2
	trainerbattle_single TRAINER_MACEY, ShinTokyo_Text_Patrol2Intro, ShinTokyo_Text_Patrol2Defeat
	msgbox ShinTokyo_Text_PatrolPost, MSGBOX_AUTOCLOSE
	call Wot_EventScript_SnagProgress
	end

ShinTokyo_EventScript_Patrol3::
	goto_if_set FLAG_SYS_GAME_CLEAR, ShinTokyo_EventScript_PatrolHoldout3
	trainerbattle_single TRAINER_CLIFFORD, ShinTokyo_Text_Patrol3Intro, ShinTokyo_Text_Patrol3Defeat
	msgbox ShinTokyo_Text_PatrolPost, MSGBOX_AUTOCLOSE
	call Wot_EventScript_SnagProgress
	end

@ ---------------------------------------------------------------------------
@  POST-CREDITS: the hold-outs. The uniforms lost, the Leader is gone and
@  nobody has told them what to do next -- so they stand on their corners
@  with whatever the program left them and fight anyone who asks. Beating
@  one is not final: trainerbattle_no_intro ignores the defeat flag, so the
@  team re-rolls from the whole Shadow roster every single time.
@ ---------------------------------------------------------------------------
ShinTokyo_EventScript_PatrolHoldout1::
	lock
	faceplayer
	msgbox ShinTokyo_Text_Holdout1, MSGBOX_DEFAULT
	goto ShinTokyo_EventScript_HoldoutBattle1
	end

ShinTokyo_EventScript_HoldoutBattle1::
	closemessage
	trainerbattle_no_intro TRAINER_NATE, ShinTokyo_Text_Patrol1Defeat
	msgbox ShinTokyo_Text_HoldoutPost, MSGBOX_DEFAULT
	call Wot_EventScript_SnagProgress
	release
	end

ShinTokyo_EventScript_PatrolHoldout2::
	lock
	faceplayer
	msgbox ShinTokyo_Text_Holdout2, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_MACEY, ShinTokyo_Text_Patrol2Defeat
	msgbox ShinTokyo_Text_HoldoutPost, MSGBOX_DEFAULT
	call Wot_EventScript_SnagProgress
	release
	end

ShinTokyo_EventScript_PatrolHoldout3::
	lock
	faceplayer
	msgbox ShinTokyo_Text_Holdout3, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_CLIFFORD, ShinTokyo_Text_Patrol3Defeat
	msgbox ShinTokyo_Text_HoldoutPost, MSGBOX_DEFAULT
	call Wot_EventScript_SnagProgress
	release
	end

@ ===========================================================================
@  SHADOW LUGIA -- the harbour.
@  The last thing the program made, still down there. Walk to the seaward end
@  of the Minister's jetty and it comes up under the pier -- postgame only:
@  nothing stirs until the credits have rolled (FLAG_SYS_GAME_CLEAR).
@  Repeatable on purpose: only a capture sets FLAG_WOT_LUGIA_CAUGHT, and
@  VAR_TEMP_B (a temp var, cleared on every map load) keeps it to one rise
@  per visit so a lost fight cannot loop straight back into itself.
@  NOT VAR_TEMP_4: the ON_FRAME table above watches that one for the Draco
@  call, which sets it on every map load -- a trigger gated on it is dead.
@ ===========================================================================
ShinTokyo_EventScript_LugiaRise::
	setvar VAR_TEMP_B, 1
	goto_if_unset FLAG_SYS_GAME_CLEAR, ShinTokyo_EventScript_LugiaRiseEnd
	goto_if_set FLAG_WOT_LUGIA_CAUGHT, ShinTokyo_EventScript_LugiaRiseEnd
	lockall
	@ OBJ VRAM has room for Lugia's 64x64 sheet OR a 64x64 follower's here,
	@ not both: with Suicune out, Lugia's sheet failed to load and it drew
	@ other sprites' tiles. The follower goes back in its ball
	@ for the scene and the battle; FLAG_TEMP_HIDE_FOLLOWER keeps it from
	@ coming back out when the field returns, until the scene ends.
	hidefollower
	setflag FLAG_TEMP_HIDE_FOLLOWER
	updatefollowingmon
	applymovement OBJ_EVENT_ID_PLAYER, ShinTokyo_Movement_LugiaFaceSea
	waitmovement 0
	delay 20
	playse SE_M_WHIRLPOOL
	msgbox ShinTokyo_Text_LugiaWater, MSGBOX_DEFAULT
	closemessage
	@ Shaded BEFORE it spawns: it comes up in its own Shadow art
	@ and loads only that sheet, not normal Lugia's first.
	setvar VAR_0x8004, LOCALID_SHINTOKYO_LUGIA
	special WotMakeObjectEventShadow
	@ Spawn it while (68,46) is still off the bottom of the screen -- the
	@ camera pan below brings it into frame instead of popping it in.
	clearflag FLAG_HIDE_SHINTOKYO_LUGIA
	addobject LOCALID_SHINTOKYO_LUGIA
	@ out over the open water, or the rise happens below the frame
	special SpawnCameraObject
	applymovement LOCALID_CAMERA, ShinTokyo_Movement_LugiaCameraOut
	waitmovement 0
	playse SE_M_DIVE
	applymovement LOCALID_SHINTOKYO_LUGIA, ShinTokyo_Movement_LugiaSurfaces
	waitmovement 0
	delay 24
	waitse
	playmoncry SPECIES_LUGIA, CRY_MODE_ENCOUNTER
	waitmoncry
	delay 30
	applymovement LOCALID_CAMERA, ShinTokyo_Movement_LugiaCameraBack
	waitmovement 0
	special RemoveCameraObject
	setwildbattle SPECIES_LUGIA, 70
	special WotMakeEventMonShadow
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, ShinTokyo_EventScript_LugiaCaught
	removeobject LOCALID_SHINTOKYO_LUGIA
	setflag FLAG_HIDE_SHINTOKYO_LUGIA
	call ShinTokyo_EventScript_LugiaFollowerBack
	msgbox ShinTokyo_Text_LugiaSinks, MSGBOX_DEFAULT
	releaseall
	end

ShinTokyo_EventScript_LugiaCaught::
	setflag FLAG_WOT_LUGIA_CAUGHT
	removeobject LOCALID_SHINTOKYO_LUGIA
	setflag FLAG_HIDE_SHINTOKYO_LUGIA
	call ShinTokyo_EventScript_LugiaFollowerBack
	msgbox ShinTokyo_Text_LugiaCaught, MSGBOX_DEFAULT
	releaseall
	end

@ Lugia's sheet is gone: the follower may come back (out of its ball on
@ the next step, the usual way).
ShinTokyo_EventScript_LugiaFollowerBack::
	clearflag FLAG_TEMP_HIDE_FOLLOWER
	updatefollowingmon
	return

ShinTokyo_EventScript_LugiaRiseEnd::
	end

@ Talking to it mid-scene is not possible, but the object needs a script.
ShinTokyo_EventScript_LugiaLook::
	lockall
	waitse
	playmoncry SPECIES_LUGIA, CRY_MODE_WEAK
	waitmoncry
	releaseall
	end

ShinTokyo_Movement_LugiaFaceSea:
	face_down
	step_end

@ four tiles out over the harbour and back
ShinTokyo_Movement_LugiaCameraOut:
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

ShinTokyo_Movement_LugiaCameraBack:
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

@ (68,46) -> (68,42): up out of the dark water, slowly.
ShinTokyo_Movement_LugiaSurfaces:
	walk_slow_up
	walk_slow_up
	walk_slow_up
	walk_slow_up
	step_end

ShinTokyo_Text_LugiaWater::
	.string "The harbour goes flat.\p"
	.string "Something under the pier is\n"
	.string "pushing the water aside.$"

ShinTokyo_Text_LugiaSinks::
	.string "It slides back under the water,\n"
	.string "and the harbour closes over it.\p"
	.string "It is still down there.$"

ShinTokyo_Text_LugiaCaught::
	.string "The last thing the program ever\n"
	.string "made is yours now.\p"
	.string "The harbour is quiet.$"

@ Surf route: crossing the southern edge carries the player to Celebi Island
@ (trigger row -- plain warps don't fire on ordinary water tiles). The TIDE
@ is the gate: until the red alert (Step 5) the crossing is closed, so the
@ player can paddle the harbour but not leave.
ShinTokyo_EventScript_SurfToIsland::
	lockall
	goto_if_unset FLAG_ACT3_RED_ALERT, ShinTokyo_EventScript_TideTooHigh
	@ (26,1) put the surfer outside Route 129's playable water -- (37,1) is
	@ the open channel below the city.
	warp MAP_ROUTE129, 37, 1
	waitstate
	releaseall
	end

ShinTokyo_EventScript_TideTooHigh::
	msgbox ShinTokyo_Text_TideTooHigh, MSGBOX_DEFAULT
	closemessage
	applymovement OBJ_EVENT_ID_PLAYER, ShinTokyo_Movement_StepBackUp
	waitmovement 0
	setvar VAR_TEMP_7, 0
	releaseall
	end

ShinTokyo_Movement_StepBackUp:
	walk_up
	step_end

@ The tower's executive entrance (door tile 24,4). Sealed until the shrine
@ trial is complete -- the rebellion's plan needs purification first.
ShinTokyo_EventScript_TowerDoor::
	lockall
	goto_if_set FLAG_WOT_FAIRY_TRIAL_DONE, ShinTokyo_EventScript_TowerDoorOpen
	msgbox ShinTokyo_Text_TowerSealed, MSGBOX_DEFAULT
	closemessage
	applymovement OBJ_EVENT_ID_PLAYER, ShinTokyo_Movement_StepBackDown
	waitmovement 0
	setvar VAR_TEMP_9, 0
	releaseall
	end

ShinTokyo_EventScript_TowerDoorOpen::
	warp MAP_TOWER_STREET, 4, 8
	waitstate
	releaseall
	end

ShinTokyo_Movement_StepBackDown:
	walk_down
	step_end

ShinTokyo_EventScript_GymDoor::
	msgbox ShinTokyo_Text_GymDoor, MSGBOX_SIGN
	end

ShinTokyo_EventScript_BlackMarketDoor::
	msgbox ShinTokyo_Text_BlackMarketDoor, MSGBOX_SIGN
	end

ShinTokyo_EventScript_CafeDoor::
	msgbox ShinTokyo_Text_CafeDoor, MSGBOX_SIGN
	end

@ At red alert the building screens swap the Leader's face for
@ the player's and a bounty. (A real conditional GRAPHIC needs art; the sign
@ text carries the beat for now.)
ShinTokyo_EventScript_PropagandaScreen::
	lockall
	goto_if_set FLAG_ACT3_RED_ALERT, ShinTokyo_EventScript_BountyScreen
	msgbox ShinTokyo_Text_PropagandaScreen, MSGBOX_SIGN
	releaseall
	end

ShinTokyo_EventScript_BountyScreen::
	msgbox ShinTokyo_Text_BountyScreen, MSGBOX_SIGN
	releaseall
	end

ShinTokyo_EventScript_TideSign::
	msgbox ShinTokyo_Text_TideSign, MSGBOX_SIGN
	end

@ --- Text -------------------------------------------
ShinTokyo_Text_Citizen1::
	.string "Isn't the city wonderful?\p"
	.string "It's wonderful.\n"
	.string "We're told so every morning.$"

ShinTokyo_Text_Citizen2::
	.string "My Machamp got strong last month.\p"
	.string "Then it got collected.\n"
	.string "It's fine. It's fine.$"

ShinTokyo_Text_Citizen3::
	.string "People don't disappear here!\p"
	.string "They get PROMOTED.\n"
	.string "Upstairs. Forever.$"

ShinTokyo_Text_GymDoor::
	.string "VOLTEN GYM: “THE CITY'S SPARK”$"

ShinTokyo_Text_BlackMarketDoor::
	.string "The shutters hang half-open.\p"
	.string "Someone inside is watching you\n"
	.string "decide whether to knock.\p"
	.string "(Black market comes later.)$"

ShinTokyo_Text_CafeDoor::
	.string "BATTLE CAFE: OPEN ALL NIGHT\p"
	.string "(Cafe interior comes later.)$"

ShinTokyo_Text_PropagandaScreen::
	.string "The screen towers overhead,\n"
	.string "washing the street in light.\p"
	.string "A face smiles down, ten stories\n"
	.string "tall, and does not blink.\p"
	.string "“PRODUCTIVITY IS PEACE.\n"
	.string "THE LEADER PROVIDES.”$"

ShinTokyo_Text_TideTooHigh::
	.string "The current out past the break-\n"
	.string "water is a wall of black water.\p"
	.string "Nothing crosses this while the\n"
	.string "tower is drawing power.$"

ShinTokyo_Text_TideSign::
	.string "TIDE ADVISORY:\p"
	.string "Water levels raised while the\n"
	.string "tower draws power.\p"
	.string "ALL CROSSINGS CLOSED.$"

@ ============================================================================
@  STEP 2 -- THE RESEARCH INSPECTION (trigger row y=10; movable)
@  The Mutrid Captain descends for a public inspection. Officer class: sees
@  through the carved mask. KEPT path: the Shadow Dossier is taken by
@  authority, not force -- no battle. DESTROY path: nothing to find.
@
@ ============================================================================
ShinTokyo_EventScript_Inspection::
	lockall
	setvar VAR_TEMP_0, 1
	goto_if_set FLAG_ACT3_INSPECTION_DONE, ShinTokyo_EventScript_InspectionDone
	applymovement OBJ_EVENT_ID_PLAYER, ShinTokyo_Movement_PlayerFaceLeft
	waitmovement 0
	addobject LOCALID_ACT3_CAPTAIN
	applymovement LOCALID_ACT3_CAPTAIN, ShinTokyo_Movement_CaptainApproach
	waitmovement 0
	setspeaker SP_NAME_MUTRID_CAPTAIN
	goto_if_unset FLAG_ONI_MASK_WORN, ShinTokyo_EventScript_InspectionHalt
	@ Officers see through the mask -- and say so.
	msgbox ShinTokyo_Text_CaptainMask, MSGBOX_DEFAULT
ShinTokyo_EventScript_InspectionHalt::
	msgbox ShinTokyo_Text_CaptainHalt, MSGBOX_DEFAULT
	checkitem ITEM_SHADOW_DOSSIER
	goto_if_eq VAR_RESULT, TRUE, ShinTokyo_EventScript_InspectionKept
	@ --- destroy path: a pat-down finds nothing. Small, quiet satisfaction.
	msgbox ShinTokyo_Text_CaptainNothing, MSGBOX_DEFAULT
	closemessage
	goto ShinTokyo_EventScript_InspectionLeave

ShinTokyo_EventScript_InspectionKept::
	msgbox ShinTokyo_Text_CaptainTakes, MSGBOX_DEFAULT
	closemessage
	playse SE_PIN
	removeitem ITEM_SHADOW_DOSSIER, 1
	msgbox ShinTokyo_Text_DossierTaken, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_ACT3_RESEARCH_STOLEN
	setspeaker SP_NAME_MUTRID_CAPTAIN
	msgbox ShinTokyo_Text_CaptainGloat, MSGBOX_DEFAULT
	closemessage
	goto ShinTokyo_EventScript_InspectionLeave

ShinTokyo_EventScript_InspectionLeave::
	applymovement LOCALID_ACT3_CAPTAIN, ShinTokyo_Movement_CaptainLeave
	waitmovement 0
	removeobject LOCALID_ACT3_CAPTAIN
	setflag FLAG_ACT3_INSPECTION_DONE
	goto_if_unset FLAG_ACT3_RESEARCH_STOLEN, ShinTokyo_EventScript_InspectionDone
	@ Gengar State C begins here.
	waitse
	playmoncry SPECIES_GENGAR, CRY_MODE_NORMAL
	waitmoncry
	setspeaker SP_NAME_GENGAR
	showportrait PORTRAIT_CLARKSON_GENGAR
	msgbox ShinTokyo_Text_GengarStateC, MSGBOX_DEFAULT
	closemessage
	hideportrait
ShinTokyo_EventScript_InspectionDone::
	releaseall
	end

@ ============================================================================
@  STEP 3 -- MINISTER'S CALL (trigger row y=16; movable). Fires only after
@  the inspection so the beats stay ordered. Opens the jail.
@ ============================================================================
ShinTokyo_EventScript_MinisterCall::
	lockall
	setvar VAR_TEMP_2, 1
	goto_if_unset FLAG_ACT3_INSPECTION_DONE, ShinTokyo_EventScript_MinisterCallSkip
	goto_if_set FLAG_ACT3_MINISTER_CALLED, ShinTokyo_EventScript_MinisterCallSkip
	pokenavcall ShinTokyo_Text_MinisterCall
	waitmessage
	closemessage
	setflag FLAG_ACT3_MINISTER_CALLED
	startquest SIDE_QUEST_MINISTERS_FAVOR
	@ The Minister makes good on it immediately: the two sentries posted at
	@ the detention door get pulled off (they're offscreen from the trigger
	@ row, so despawning is the scatter -- the text sells it).
	setflag FLAG_HIDE_ACT3_JAIL_GUARDS
	removeobject LOCALID_JAIL_GUARD_A
	removeobject LOCALID_JAIL_GUARD_B
	msgbox ShinTokyo_Text_GuardsScatter, MSGBOX_DEFAULT
	closemessage
ShinTokyo_EventScript_MinisterCallSkip::
	releaseall
	end

@ The two sentries walling off the detention door (32,18) until the call.
ShinTokyo_EventScript_JailGuard::
	lock
	faceplayer
	msgbox ShinTokyo_Text_JailGuard, MSGBOX_DEFAULT
	release
	end

@ The detention-block plaque beside the door (31,18). The door itself is a
@ real warp at (32,18) -- physically blocked by the sentries until the
@ Minister's call scatters them.
ShinTokyo_EventScript_JailDoor::
	lockall
	goto_if_set FLAG_ACT3_MINISTER_CALLED, ShinTokyo_EventScript_JailDoorOpen
	msgbox ShinTokyo_Text_JailDoorSealed, MSGBOX_DEFAULT
	releaseall
	end

ShinTokyo_EventScript_JailDoorOpen::
	msgbox ShinTokyo_Text_JailDoorOpens, MSGBOX_DEFAULT
	releaseall
	end

@ ============================================================================
@  STEPS 5+6 -- RED ALERT AND THE ARREST (coord-trigger ring around the alley
@  pocket: the player gets a few free steps outside the prison, then any way
@  out of the pocket springs the scene). Choreography-first staging:
@  3 goons converge and surround the player wherever they stand (positions
@  computed from getplayerxy), THE ONI arrives from the north, claims the
@  escort personally, the goons defer and run offscreen -- then a cut, a
@  marched walk to the hideout door with the player in tow, and the ZOROARK
@  illusion drops with the operative and her ZOROARK side by side.
@  Script continues INTO the hideout for the briefing (Shadow Generator lore
@  + the Stop the Machine main quest).
@ ============================================================================
ShinTokyo_EventScript_TryArrest::
	lockall
	setvar VAR_TEMP_3, 1
	goto_if_unset FLAG_ACT3_RED_ALERT, ShinTokyo_EventScript_TryArrestDone
	goto_if_set FLAG_ACT3_ARREST_DONE, ShinTokyo_EventScript_TryArrestDone
	playse SE_EXIT
	msgbox ShinTokyo_Text_RedAlertWail, MSGBOX_DEFAULT
	closemessage
	@ -- the surround: three goons converge on the player's actual tile --
	getplayerxy VAR_0x8004, VAR_0x8005
	copyvar VAR_0x8006, VAR_0x8004
	subvar VAR_0x8006, 3
	setobjectxyperm LOCALID_ARREST_GOON_A, VAR_0x8006, VAR_0x8005
	addobject LOCALID_ARREST_GOON_A
	copyvar VAR_0x8006, VAR_0x8004
	addvar VAR_0x8006, 3
	setobjectxyperm LOCALID_ARREST_GOON_B, VAR_0x8006, VAR_0x8005
	addobject LOCALID_ARREST_GOON_B
	copyvar VAR_0x8007, VAR_0x8005
	addvar VAR_0x8007, 3
	setobjectxyperm LOCALID_ARREST_GOON_C, VAR_0x8004, VAR_0x8007
	addobject LOCALID_ARREST_GOON_C
	applymovement LOCALID_ARREST_GOON_A, ShinTokyo_Movement_GoonConvergeRight
	applymovement LOCALID_ARREST_GOON_B, ShinTokyo_Movement_GoonConvergeLeft
	applymovement LOCALID_ARREST_GOON_C, ShinTokyo_Movement_GoonConvergeUp
	waitmovement LOCALID_ARREST_GOON_A
	waitmovement LOCALID_ARREST_GOON_B
	waitmovement LOCALID_ARREST_GOON_C
	setspeaker SP_NAME_GOON
	msgbox ShinTokyo_Text_GoonsBoxIn, MSGBOX_DEFAULT
	closemessage
	@ -- THE ONI arrives from the north --
	copyvar VAR_0x8007, VAR_0x8005
	subvar VAR_0x8007, 4
	setobjectxyperm LOCALID_ARREST_OFFICER, VAR_0x8004, VAR_0x8007
	addobject LOCALID_ARREST_OFFICER
	applymovement LOCALID_ARREST_OFFICER, ShinTokyo_Movement_OniApproach
	waitmovement LOCALID_ARREST_OFFICER
	applymovement OBJ_EVENT_ID_PLAYER, ShinTokyo_Movement_PlayerFaceUp
	waitmovement 0
	setspeaker SP_NAME_THE_ONI
	msgbox ShinTokyo_Text_ArrestAnnounce, MSGBOX_DEFAULT
	closemessage
	@ -- the goons defer and run offscreen --
	applymovement LOCALID_ARREST_GOON_A, ShinTokyo_Movement_GoonDeferRunLeft
	applymovement LOCALID_ARREST_GOON_B, ShinTokyo_Movement_GoonDeferRunRight
	applymovement LOCALID_ARREST_GOON_C, ShinTokyo_Movement_GoonDeferRunDown
	waitmovement LOCALID_ARREST_GOON_A
	waitmovement LOCALID_ARREST_GOON_B
	waitmovement LOCALID_ARREST_GOON_C
	removeobject LOCALID_ARREST_GOON_A
	removeobject LOCALID_ARREST_GOON_B
	removeobject LOCALID_ARREST_GOON_C
	@ -- the Save Face payoff, compact: the mask comes off on screen --
	checkitem ITEM_CARVED_MASK
	goto_if_eq VAR_RESULT, FALSE, ShinTokyo_EventScript_ArrestNoMask
	setspeaker SP_NAME_THE_ONI
	msgbox ShinTokyo_Text_MaskStripped, MSGBOX_DEFAULT
	closemessage
	playse SE_PIN
	clearflag FLAG_ONI_MASK_WORN
	special RefreshPlayerAvatarGraphicsIfOnFoot
	delay 20
ShinTokyo_EventScript_ArrestNoMask::
	@ -- cut: THE ONI marches the player to the hideout. Scripts do NOT
	@ survive warps, so this scene ENDS at the warp with the flag already
	@ set; the illusion-drop reveal + briefing replay as the RebelHideout
	@ ON_FRAME scene (gated on FLAG_WOT_HIDEOUT_REVEAL_DONE).
	fadescreen FADE_TO_BLACK
	msgbox ShinTokyo_Text_EscortMarch, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_ACT3_ARREST_DONE
	warp MAP_REBEL_HIDEOUT, 7, 8
	waitstate
ShinTokyo_EventScript_TryArrestDone::
	releaseall
	end

@ --- Movement ----------------------------------------------------------------
@ The captain now closes in FROM THE LEFT along the y=24 row (the object was
@ stranded at its pre-MiddleDistrict coords (10,41) -- the whole approach
@ played off-camera, hence "nobody appears").
ShinTokyo_Movement_PlayerFaceLeft:
	face_left
	step_end

ShinTokyo_Movement_PlayerFaceUp:
	face_up
	step_end

ShinTokyo_Movement_CaptainApproach:
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

ShinTokyo_Movement_CaptainLeave:
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

ShinTokyo_Movement_GoonConvergeRight:
	walk_fast_right
	walk_fast_right
	step_end

ShinTokyo_Movement_GoonConvergeLeft:
	walk_fast_left
	walk_fast_left
	step_end

ShinTokyo_Movement_GoonConvergeUp:
	walk_fast_up
	walk_fast_up
	step_end

ShinTokyo_Movement_OniApproach:
	walk_down
	walk_down
	walk_down
	step_end

ShinTokyo_Movement_GoonDeferRunLeft:
	face_up
	delay_16
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end

@ Two south, THEN east. He stands at (35,44) with the block at x=36..41 filling
@ rows 42-45, so every step of the old run east was inside a building. Row 46
@ is open right across, so he drops to it first and leaves along the street.
ShinTokyo_Movement_GoonDeferRunRight:
	face_up
	delay_16
	walk_fast_down
	walk_fast_down
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end

ShinTokyo_Movement_GoonDeferRunDown:
	delay_16
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end

@ --- Text -------------------------------------------
ShinTokyo_Text_CitizenRedAlert::
	.string "Don't stand near me!\p"
	.string "Your face is on every screen\n"
	.string "in the city!$"

ShinTokyo_Text_FerryAsk::
	.string "A ferry idles at the dock, the\n"
	.string "first one to call here in\l"
	.string "years.\p"
	.string "DECKHAND: We run to the BATTLE\n"
	.string "FRONTIER now that the lanes\l"
	.string "are open.\p"
	.string "Care to sail?$"

ShinTokyo_Text_FerryBoard::
	.string "DECKHAND: Mind the step.\p"
	.string "Nobody sails out of this city\n"
	.string "for fun. You will be the first.$"

ShinTokyo_Text_FerryDeclined::
	.string "DECKHAND: We are here every\n"
	.string "day now. Come back when the\l"
	.string "sea agrees with you.$"

ShinTokyo_Text_DracoCall::
	.string "DRACO: You think it's over?\n"
	.string "Ha!\p"
	.string "You haven't even seen MUTRID's\n"
	.string "secret weapon yet.\p"
	.string "You think you've seen true\n"
	.string "power unleashed?\p"
	.string "Prepare to meet the primitive\n"
	.string "lifeform.\p"
	.string "I call it… ARMORED MEWTWO.\p"
	.string "…\p"
	.string "Meet at the dockhouse at dusk.$"

ShinTokyo_Text_CitizenFree::
	.string "The screens are dark. The\n"
	.string "patrols are gone.\p"
	.string "And have you SEEN the sun?\p"
	.string "We're free. We're actually\n"
	.string "free.$"

ShinTokyo_Text_GoonRedAlert::
	.string "That's… the face from the\n"
	.string "bounty screens!\p"
	.string "All units! ALL UNITS!$"

ShinTokyo_Text_Holdout1::
	.string "We lost. I know we lost.\p"
	.string "The bounty board is down, the\n"
	.string "Leader is gone, and this corner\l"
	.string "is all I ever had.\p"
	.string "One more. For the uniform.$"

ShinTokyo_Text_Holdout2::
	.string "Don't look at me like that.\p"
	.string "You won. You get to be the one\n"
	.string "who won.\p"
	.string "I still have THESE. Come on.$"

ShinTokyo_Text_Holdout3::
	.string "Everyone else turned in their\n"
	.string "badge and went home.\p"
	.string "Home to what? These are the only\n"
	.string "POKéMON who still answer me.\p"
	.string "Take them from me, then.$"

ShinTokyo_Text_HoldoutPost::
	.string "Take them. Snag every one.\p"
	.string "They were never mine.\p"
	.string "I'll be here tomorrow. There will\n"
	.string "be more of them. There always are.$"

ShinTokyo_Text_Patrol1Intro::
	.string "Prison breaker spotted!\p"
	.string "This one's soul is ALREADY\n"
	.string "sold. Take the bounty!$"

ShinTokyo_Text_Patrol1Defeat::
	.string "The bounty... slipped...$"

ShinTokyo_Text_Patrol2Intro::
	.string "You hear it too, right?\p"
	.string "How quiet they are now.\n"
	.string "The machine likes them QUIET.$"

ShinTokyo_Text_Patrol2Defeat::
	.string "So loud... why are you so\n"
	.string "LOUD...$"

ShinTokyo_Text_Patrol3Intro::
	.string "Curfew, citizen.\p"
	.string "Forever.$"

ShinTokyo_Text_Patrol3Defeat::
	.string "Impossible. They don't even\n"
	.string "feel pain anymore...$"

ShinTokyo_Text_PatrolPost::
	.string "The patroller stares at the\n"
	.string "empty BALL on their belt.$"

ShinTokyo_Text_TowerSealed::
	.string "MUTRID TOWER: EXECUTIVE\n"
	.string "ENTRANCE.\p"
	.string "Sealed. Whatever waits above\n"
	.string "unmakes anything it touches.\p"
	.string "Without the shrine's power to\n"
	.string "undo it, this door is a grave.$"

ShinTokyo_Text_BountyScreen::
	.string "Your own face stares down from\n"
	.string "ten stories of glass.\p"
	.string "“WANTED: THE PRISON BREAKER.\n"
	.string "REWARD BEYOND MEASURE.”$"

ShinTokyo_Text_CaptainMask::
	.string "Take that carnival prop off.\p"
	.string "“Masks are for the rank and\n"
	.string "file.$"

ShinTokyo_Text_CaptainHalt::
	.string "The street empties in seconds.\p"
	.string "Routine inspection, citizen.\n"
	.string "Arms out. Bag open.$"

ShinTokyo_Text_CaptainNothing::
	.string "Gloved hands turn out every\n"
	.string "pocket. Twice.\p"
	.string "...Nothing. Tch.\p"
	.string "Move along, citizen. The city\n"
	.string "thanks you for your compliance.$"

ShinTokyo_Text_CaptainTakes::
	.string "Gloved fingers stop on the worn\n"
	.string "cover of the SHADOW DOSSIER.\p"
	.string "...Well. The dead professor's\n"
	.string "handwriting.\p"
	.string "This is city property now.\n"
	.string "By my authority.$"

ShinTokyo_Text_DossierTaken::
	.string "The SHADOW DOSSIER was taken!$"

ShinTokyo_Text_CaptainGloat::
	.string "You carried it all this way\n"
	.string "just to hand-deliver it.\p"
	.string "The tower will remember the\n"
	.string "favor. I won't.$"

ShinTokyo_Text_GengarStateC::
	.string "...It's gone.\p"
	.string "After everything.\n"
	.string "It's in his hands now.$"

ShinTokyo_Text_MinisterCall::
	.string "MINISTER: {PLAYER}. Don't talk,\n"
	.string "walk. Casual.\p"
	.string "MIKMANC's been made. They have\n"
	.string "him in the east block, and he\l"
	.string "is HOLDING something they must\l"
	.string "not find.\p"
	.string "I'm in their cameras. The front\n"
	.string "door will forget you were there.\p"
	.string "Go get him out.$"

ShinTokyo_Text_JailDoorSealed::
	.string "EAST BLOCK DETENTION.\p"
	.string "Sealed. A camera swivels toward\n"
	.string "you with a soft whir.$"

ShinTokyo_Text_JailDoorOpens::
	.string "EAST BLOCK DETENTION.\p"
	.string "The camera light is dark.\n"
	.string "The bolt hangs open.$"

ShinTokyo_Text_JailGuard::
	.string "Detention block. Official\n"
	.string "business only.\p"
	.string "Keep walking, citizen. The\n"
	.string "city is watching you walk.$"

ShinTokyo_Text_GuardsScatter::
	.string "Down the street, two radios\n"
	.string "crackle at once.\p"
	.string "The sentries at the detention\n"
	.string "door glance at each other…\p"
	.string "and peel away into the rain.$"

ShinTokyo_Text_RedAlertWail::
	.string "Sirens.\p"
	.string "Every screen on the street\n"
	.string "changes at once, to YOUR face.$"

ShinTokyo_Text_GoonsBoxIn::
	.string "Bounty target boxed in!\p"
	.string "Nobody touch the prize…\n"
	.string "hold for command!$"

ShinTokyo_Text_ArrestAnnounce::
	.string "By authority of the tower:\n"
	.string "you are under arrest.\p"
	.string "I will escort the prisoner\n"
	.string "PERSONALLY.$"

ShinTokyo_Text_MaskStripped::
	.string "That Halloween costume.\n"
	.string "Off.$"

ShinTokyo_Text_EscortMarch::
	.string "The ONI marches you through\n"
	.string "the neon rain.\p"
	.string "Nobody on the street meets\n"
	.string "your eyes.$"

@ --- The briefing -----------------------------------

@ ============================================================================
@  THE BLACK MARKET (alleyway) -- three vendors moving Tradewind department
@  store stock at street prices, plus everything Mutrid outlawed.
@
@ ============================================================================
ShinTokyo_EventScript_BlackMarketAM::
	lock
	faceplayer
	message ShinTokyo_Text_BlackMarketAM
	waitmessage
	dynmultichoice 0, 0, FALSE, 3, 0, DYN_MULTICHOICE_CB_NONE, ShinTokyo_Text_BlackMarketRowAMs, ShinTokyo_Text_BlackMarketRowEvos, ShinTokyo_Text_BlackMarketRowNone
	goto_if_eq VAR_RESULT, 0, ShinTokyo_EventScript_BlackMarketSellAMs
	goto_if_eq VAR_RESULT, 1, ShinTokyo_EventScript_BlackMarketSellEvos
	goto ShinTokyo_EventScript_BlackMarketBye

ShinTokyo_EventScript_BlackMarketSellAMs::
	pokemart ShinTokyo_Pokemart_BlackMarketAMs
	goto ShinTokyo_EventScript_BlackMarketBye

ShinTokyo_EventScript_BlackMarketSellEvos::
	pokemart ShinTokyo_Pokemart_BlackMarketEvos
	goto ShinTokyo_EventScript_BlackMarketBye

ShinTokyo_EventScript_BlackMarketBye::
	msgbox ShinTokyo_Text_BlackMarketBye, MSGBOX_DEFAULT
	release
	end

	.align 2
ShinTokyo_Pokemart_BlackMarketAMs:
	.2byte ITEM_AM_INTIMIDATE
	.2byte ITEM_AM_GUTS
	.2byte ITEM_AM_TECHNICIAN
	.2byte ITEM_AM_MOXIE
	.2byte ITEM_AM_ADAPTABILITY
	.2byte ITEM_AM_SHEER_FORCE
	.2byte ITEM_AM_TOUGH_CLAWS
	.2byte ITEM_AM_IRON_FIST
	.2byte ITEM_AM_TINTED_LENS
	.2byte ITEM_AM_SKILL_LINK
	.2byte ITEM_AM_THICK_FAT
	.2byte ITEM_AM_STURDY
	.2byte ITEM_AM_LEVITATE
	.2byte ITEM_AM_UNAWARE
	.2byte ITEM_AM_SERENE_GRACE
	.2byte ITEM_AM_PRANKSTER
	.2byte ITEM_AM_POISON_HEAL
	.2byte ITEM_AM_MULTISCALE
	.2byte ITEM_AM_MAGIC_GUARD
	.2byte ITEM_AM_REGENERATOR
	.2byte ITEM_AM_SPEED_BOOST
	.2byte ITEM_AM_MAGIC_BOUNCE
	pokemartlistend

	.align 2
ShinTokyo_Pokemart_BlackMarketEvos:
	@ Evolution goods for lines that otherwise need a trade or a stone
	@ WoT never places (Golem, Conkeldurr, Electivire, Magmortar, Milotic,
	@ Poliwrath, Shiftry, Whimsicott). The held ones work from the bag because
	@ I_USE_EVO_HELD_ITEMS_FROM_BAG is TRUE.
	.2byte ITEM_LINKING_CORD
	.2byte ITEM_ELECTIRIZER
	.2byte ITEM_MAGMARIZER
	.2byte ITEM_PRISM_SCALE
	@ Rhyperior, Porygon2, Kleavor and Ursaluna.
	.2byte ITEM_PROTECTOR
	.2byte ITEM_UPGRADE
	.2byte ITEM_BLACK_AUGURITE
	.2byte ITEM_PEAT_BLOCK
	.2byte ITEM_WATER_STONE
	.2byte ITEM_LEAF_STONE
	.2byte ITEM_SUN_STONE
	@ Everything else a Pokemon can evolve with that nowhere else sells. The
	@ randomizer hands out lines the story never meant to.
	.2byte ITEM_SHINY_STONE
	.2byte ITEM_OVAL_STONE
	.2byte ITEM_RAZOR_FANG
	.2byte ITEM_REAPER_CLOTH
	.2byte ITEM_SACHET
	.2byte ITEM_WHIPPED_DREAM
	.2byte ITEM_DRAGON_SCALE
	.2byte ITEM_DEEP_SEA_TOOTH
	.2byte ITEM_DEEP_SEA_SCALE
	.2byte ITEM_SWEET_APPLE
	.2byte ITEM_TART_APPLE
	.2byte ITEM_SYRUPY_APPLE
	.2byte ITEM_CRACKED_POT
	.2byte ITEM_CHIPPED_POT
	.2byte ITEM_UNREMARKABLE_TEACUP
	.2byte ITEM_MASTERPIECE_TEACUP
	.2byte ITEM_STRAWBERRY_SWEET
	.2byte ITEM_GALARICA_CUFF
	.2byte ITEM_GALARICA_WREATH
	.2byte ITEM_SCROLL_OF_DARKNESS
	.2byte ITEM_SCROLL_OF_WATERS
	pokemartlistend

ShinTokyo_EventScript_BlackMarketPaw::
	lock
	faceplayer
	message ShinTokyo_Text_BlackMarketPaw
	waitmessage
	pokemart ShinTokyo_Pokemart_BlackMarketPaws
	msgbox ShinTokyo_Text_BlackMarketBye, MSGBOX_DEFAULT
	release
	end

	.align 2
ShinTokyo_Pokemart_BlackMarketPaws:
	.2byte ITEM_MANKEYS_PAW
	.2byte ITEM_PRIMEAPES_PAW
	.2byte ITEM_ANNIHILAPES_PAW
	pokemartlistend

ShinTokyo_EventScript_BlackMarketBalls::
	lock
	faceplayer
	special WotIsOutOfBallsAndBroke
	call_if_eq VAR_RESULT, TRUE, ShinTokyo_EventScript_BlackMarketHandout
	message ShinTokyo_Text_BlackMarketBalls
	waitmessage
	pokemart ShinTokyo_Pokemart_BlackMarketBalls
	msgbox ShinTokyo_Text_BlackMarketBye, MSGBOX_DEFAULT
	release
	end

@ No balls and no money for one: a handful on the house, as often as needed.
ShinTokyo_EventScript_BlackMarketHandout::
	msgbox ShinTokyo_Text_BlackMarketHandout, MSGBOX_DEFAULT
	giveitem ITEM_POKE_BALL, 10
	return

	.align 2
ShinTokyo_Pokemart_BlackMarketBalls:
	.2byte ITEM_POKE_BALL
	.2byte ITEM_GREAT_BALL
	.2byte ITEM_ULTRA_BALL
	.2byte ITEM_PREMIER_BALL
	.2byte ITEM_HEAL_BALL
	.2byte ITEM_NET_BALL
	.2byte ITEM_NEST_BALL
	.2byte ITEM_DIVE_BALL
	.2byte ITEM_DUSK_BALL
	.2byte ITEM_TIMER_BALL
	.2byte ITEM_QUICK_BALL
	.2byte ITEM_REPEAT_BALL
	.2byte ITEM_LUXURY_BALL
	.2byte ITEM_LEVEL_BALL
	.2byte ITEM_LURE_BALL
	.2byte ITEM_MOON_BALL
	.2byte ITEM_FRIEND_BALL
	.2byte ITEM_LOVE_BALL
	.2byte ITEM_FAST_BALL
	.2byte ITEM_HEAVY_BALL
	.2byte ITEM_DREAM_BALL
	.2byte ITEM_SAFARI_BALL
	.2byte ITEM_SPORT_BALL
	.2byte ITEM_BEAST_BALL
	.2byte ITEM_SNAG_BALL
	.2byte ITEM_CHERISH_BALL
	pokemartlistend

@ --- hidden valuables -------------------------------------------------------
ShinTokyo_EventScript_ItemAlley::
	finditem ITEM_BIG_NUGGET
	end

ShinTokyo_EventScript_ItemPlaza::
	finditem ITEM_PEARL_STRING
	end

ShinTokyo_Text_BlackMarketAM::
	.string "Ability Machines. Lab-grade.\n"
	.string "Fell off a Mutrid convoy.\p"
	.string "No refunds. No receipts.\n"
	.string "No questions.$"

ShinTokyo_Text_BlackMarketPaw::
	.string "Careful with these.\p"
	.string "A paw grants exactly what you\n"
	.string "ask. That's the problem.$"

ShinTokyo_Text_BlackMarketBalls::
	.string "Every ball ever made.\n"
	.string "Mutrid outlawed catching, ya know.$"

ShinTokyo_Text_BlackMarketHandout::
	.string "Not a ball on you, and no money\n"
	.string "for one? That's just sad.\p"
	.string "Here. On the house. Go catch\n"
	.string "something worth selling.$"

ShinTokyo_Text_BlackMarketRowAMs::
	.string "ABILITY MACHINES$"

ShinTokyo_Text_BlackMarketRowEvos::
	.string "EVOLUTION GOODS$"

ShinTokyo_Text_BlackMarketRowNone::
	.string "NOTHING$"

ShinTokyo_Text_BlackMarketBye::
	.string "You were never here.$"

@ --- the jumbotron objects (sign interactions reuse the screen texts) -------
ShinTokyo_EventScript_LeaderScreen::
	msgbox ShinTokyo_Text_PropagandaScreen, MSGBOX_SIGN
	end

ShinTokyo_EventScript_WantedScreen::
	msgbox ShinTokyo_Text_BountyScreen, MSGBOX_SIGN
	end

@ --- THE MINISTER (in the flesh, east side) ---------------------------------
ShinTokyo_EventScript_Minister::
	lock
	faceplayer
	setspeaker SP_NAME_MINISTER
	questmenu QUEST_MENU_CHECK_ACTIVE, SIDE_QUEST_MINISTERS_FAVOR
	goto_if_eq VAR_RESULT, TRUE, ShinTokyo_EventScript_MinisterSettle
	@ Favor settled: he trades in rumors now -- the Ryuden Island lead.
	questmenu QUEST_MENU_CHECK_COMPLETE, SIDE_QUEST_MINISTERS_FAVOR
	goto_if_eq VAR_RESULT, TRUE, ShinTokyo_EventScript_MinisterRyuden
	msgbox ShinTokyo_Text_MinisterIdle, MSGBOX_DEFAULT
	goto ShinTokyo_EventScript_MinisterMegaTrade
	end

ShinTokyo_EventScript_MinisterRyuden::
	msgbox ShinTokyo_Text_MinisterRyuden, MSGBOX_DEFAULT
	goto ShinTokyo_EventScript_MinisterMegaTrade
	end

ShinTokyo_EventScript_MinisterSettle::
	goto_if_unset FLAG_ACT3_MIKMANC_FREED, ShinTokyo_EventScript_MinisterWaiting
	msgbox ShinTokyo_Text_MinisterSettle, MSGBOX_DEFAULT
	closemessage
	completequest SIDE_QUEST_MINISTERS_FAVOR
	giveitem ITEM_SNAG_BALL, 15
	giveitem ITEM_CATCHING_CHARM
	msgbox ShinTokyo_Text_MinisterAfter, MSGBOX_DEFAULT
	goto ShinTokyo_EventScript_MinisterMegaTrade
	end

ShinTokyo_EventScript_MinisterWaiting::
	msgbox ShinTokyo_Text_MinisterWaiting, MSGBOX_DEFAULT
	goto ShinTokyo_EventScript_MinisterMegaTrade
	end

@ --- THE MINISTER'S MEGA STONE TRADE ----------------------------------------
@ Reached by falling through from EVERY one of his quest branches above, so his
@ story lines always play first and this is offered afterwards.
@
@ He deals in the stone for whatever is at the FRONT of the party, priced at a
@ flat 10,000. WotGetPartyLeaderMegaStone looks the stone up in that species'
@ own form-change table, so a species with no Mega simply has nothing to sell
@ and he says so -- the sale can never go through for a Pokemon that cannot
@ Mega Evolve. Doing it this way puts every Mega Stone in the build behind one
@ NPC instead of scattering them across the world.

ShinTokyo_EventScript_MinisterMegaTrade::
	@ Resolve what the lead Pokemon can use. The special buffers STR_VAR_1 with
	@ its name and STR_VAR_2/3 with the stone names, returns the stone selected
	@ by VAR_0x8004, and reports how many exist in VAR_0x8006.
	setvar VAR_0x8004, 0
	specialvar VAR_RESULT, WotGetPartyLeaderMegaStone
	copyvar VAR_TEMP_1, VAR_RESULT
	copyvar VAR_TEMP_2, VAR_0x8006
	goto_if_eq VAR_TEMP_1, ITEM_NONE, ShinTokyo_EventScript_MinisterMegaNoStone
	@ Six species (Charizard/Raichu/Mewtwo X-Y, and the Z stones for Absol,
	@ Garchomp and Lucario) have two. Let the player pick rather than quietly
	@ handing over the first -- otherwise those six stones are unobtainable.
	goto_if_ge VAR_TEMP_2, 2, ShinTokyo_EventScript_MinisterMegaTwoStones
	@ Buffer the name HERE too. The two-stone path already did this and read
	@ correctly; this one leaned on the C helper alone and showed a blank.
	bufferitemname STR_VAR_2, VAR_TEMP_1
	msgbox ShinTokyo_Text_MinisterMegaOffer, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, ShinTokyo_EventScript_MinisterMegaDeclined
	goto ShinTokyo_EventScript_MinisterMegaBuy
	end

ShinTokyo_EventScript_MinisterMegaTwoStones::
	message ShinTokyo_Text_MinisterMegaChoose
	waitmessage
	@ The rows are {STR_VAR_2}/{STR_VAR_3} placeholders -- dynmultichoice runs
	@ StringExpandPlaceholders over each row, so they resolve to the two stone
	@ names the special just buffered.
	dynmultichoice 0, 0, FALSE, 6, 0, DYN_MULTICHOICE_CB_NONE, ShinTokyo_Text_MinisterMegaStoneA, ShinTokyo_Text_MinisterMegaStoneB, ShinTokyo_Text_MinisterMegaStoneNone
	switch VAR_RESULT
	case 0, ShinTokyo_EventScript_MinisterMegaPickA
	case 1, ShinTokyo_EventScript_MinisterMegaPickB
	case 2, ShinTokyo_EventScript_MinisterMegaDeclined
	case MULTI_B_PRESSED, ShinTokyo_EventScript_MinisterMegaDeclined
	end

ShinTokyo_EventScript_MinisterMegaPickA::
	setvar VAR_0x8004, 0
	goto ShinTokyo_EventScript_MinisterMegaReselect
	end

ShinTokyo_EventScript_MinisterMegaPickB::
	setvar VAR_0x8004, 1
	goto ShinTokyo_EventScript_MinisterMegaReselect
	end

ShinTokyo_EventScript_MinisterMegaReselect::
	specialvar VAR_RESULT, WotGetPartyLeaderMegaStone
	copyvar VAR_TEMP_1, VAR_RESULT
	bufferitemname STR_VAR_2, VAR_TEMP_1
	msgbox ShinTokyo_Text_MinisterMegaOffer, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, ShinTokyo_EventScript_MinisterMegaDeclined
	goto ShinTokyo_EventScript_MinisterMegaBuy
	end

@ Common purchase path. VAR_TEMP_1 holds the chosen stone by the time we arrive.
ShinTokyo_EventScript_MinisterMegaBuy::
	@ Last line of defence: VAR_TEMP_1 is about to be handed to additem,
	@ and additem with an id outside the item table is a hard crash. If
	@ anything upstream failed to resolve a stone, say so instead.
	goto_if_eq VAR_TEMP_1, ITEM_NONE, ShinTokyo_EventScript_MinisterMegaNoStone
	checkmoney MINISTER_MEGA_STONE_PRICE
	goto_if_eq VAR_RESULT, FALSE, ShinTokyo_EventScript_MinisterMegaNoMoney
	@ The bag work happens in C, where the id is checked before anything
	@ touches the item table. `additem VAR_TEMP_1, 1` could not check it and
	@ took the game down on a bad id.
	copyvar VAR_0x8005, VAR_TEMP_1
	specialvar VAR_RESULT, WotBuyLeaderMegaStone
	goto_if_eq VAR_RESULT, FALSE, ShinTokyo_EventScript_MinisterMegaNoRoom
	removemoney MINISTER_MEGA_STONE_PRICE
	playfanfare MUS_OBTAIN_ITEM
	message ShinTokyo_Text_MinisterMegaSold
	waitmessage
	waitfanfare
	msgbox ShinTokyo_Text_MinisterMegaThanks, MSGBOX_DEFAULT
	release
	end

ShinTokyo_EventScript_MinisterMegaNoStone::
	msgbox ShinTokyo_Text_MinisterMegaNoStone, MSGBOX_DEFAULT
	release
	end

ShinTokyo_EventScript_MinisterMegaNoMoney::
	msgbox ShinTokyo_Text_MinisterMegaNoMoney, MSGBOX_DEFAULT
	release
	end

ShinTokyo_EventScript_MinisterMegaNoRoom::
	call Common_EventScript_BagIsFull
	release
	end

ShinTokyo_EventScript_MinisterMegaDeclined::
	msgbox ShinTokyo_Text_MinisterMegaDeclined, MSGBOX_DEFAULT
	release
	end

@ --- city Pokemon ------------------------------------------------------------
ShinTokyo_EventScript_MonWeezing::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_WEEZING_GALAR, CRY_MODE_NORMAL
	waitmoncry
	msgbox ShinTokyo_Text_MonWeezing, MSGBOX_DEFAULT
	release
	end

ShinTokyo_EventScript_MonKoffing::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_KOFFING, CRY_MODE_NORMAL
	waitmoncry
	msgbox ShinTokyo_Text_MonKoffing, MSGBOX_DEFAULT
	release
	end

ShinTokyo_EventScript_MonGrimer::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_GRIMER, CRY_MODE_NORMAL
	waitmoncry
	msgbox ShinTokyo_Text_MonGrimer, MSGBOX_DEFAULT
	release
	end

ShinTokyo_EventScript_MonRevavroom::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_REVAVROOM, CRY_MODE_NORMAL
	waitmoncry
	msgbox ShinTokyo_Text_MonRevavroom, MSGBOX_DEFAULT
	release
	end

ShinTokyo_EventScript_SmallPoster::
	msgbox ShinTokyo_Text_SmallPoster, MSGBOX_SIGN
	end

ShinTokyo_Text_MinisterIdle::
	.string "Ah. lad.\p"
	.string "Enjoy the city. It counts\n"
	.string "everything you enjoy.$"

ShinTokyo_Text_MinisterSettle::
	.string "I never forget a favor,\n"
	.string "{PLAYER}.\p"
	.string "Now we're both fugitives.\n"
	.string "Pretty badass. If you ask me.$"

ShinTokyo_Text_MinisterAfter::
	.string "Walk carefully.\p"
	.string "The ONI doesn't take lightly\n"
	.string "to treason.\p"
	.string "(The MINISTER stamps out his\n"
	.string "cigarette.)$"

ShinTokyo_Text_MinisterRyuden::
	.string "A rumor, since we're friendly.\p"
	.string "Far east of here lies RYUDEN\n"
	.string "ISLAND: the dragon keepers'\l"
	.string "shrine.\p"
	.string "SURF south and follow the\n"
	.string "ocean path past the islands.\p"
	.string "Keep going where the maps stop.$"

ShinTokyo_Text_MonWeezing::
	.string "WEEZING drinks from the\n"
	.string "factory vents.\p"
	.string "It looks healthier than\n"
	.string "anyone else on this street.$"

ShinTokyo_Text_MonKoffing::
	.string "KOFFING bobs along the alley,\n"
	.string "perfectly at home.$"

ShinTokyo_Text_MonGrimer::
	.string "GRIMER oozes out of a storm\n"
	.string "drain.\p"
	.string "It waves. Politely.$"

ShinTokyo_Text_MonRevavroom::
	.string "REVAVROOM idles by the curb,\n"
	.string "revving at passing cars.\p"
	.string "It has no driver.\n"
	.string "It needs no driver.$"

ShinTokyo_Text_SmallPoster::
	.string "WANTED: the terrorist\n"
	.string "“{PLAYER}”.\p"
	.string "Reward: 1,000,000.\n"
	.string "Approach with caution.$"

ShinTokyo_Text_MinisterWaiting::
	.string "The cell I opened is still\n"
	.string "occupied, {PLAYER}.\p"
	.string "Finish the job.$"

ShinTokyo_Text_MinisterMegaOffer::
	.string "That {STR_VAR_1} at the front\n"
	.string "of your party.\p"
	.string "I can put my hands on its\n"
	.string "{STR_VAR_2}, ten thousand.\p"
	.string "No questions, no paperwork.\n"
	.string "Interested?$"

ShinTokyo_Text_MinisterMegaSold::
	.string "{PLAYER} handed over the money\n"
	.string "and received the {STR_VAR_2}!$"

ShinTokyo_Text_MinisterMegaThanks::
	.string "Keep it on the {STR_VAR_1} and\n"
	.string "the rest takes care of itself.\p"
	.string "Bring me another one up front\n"
	.string "and we'll talk again.$"

ShinTokyo_Text_MinisterMegaNoStone::
	.string "I deal in Mega Stones, friend.\p"
	.string "Whatever you've got leading that\n"
	.string "party has no Mega form, there's\l"
	.string "no stone in the world for it.\p"
	.string "Put something else up front and\n"
	.string "come see me again.$"

ShinTokyo_Text_MinisterMegaNoMoney::
	.string "Ten thousand. Not a yen less.\p"
	.string "Come back when you're carrying.$"

ShinTokyo_Text_MinisterMegaDeclined::
	.string "Suit yourself.\p"
	.string "The offer stands.$"

ShinTokyo_Text_MinisterMegaChoose::
	.string "There are two stones cut for\n"
	.string "{STR_VAR_1}. Your pick.$"

ShinTokyo_Text_MinisterMegaStoneA::
	.string "{STR_VAR_2}$"

ShinTokyo_Text_MinisterMegaStoneB::
	.string "{STR_VAR_3}$"

ShinTokyo_Text_MinisterMegaStoneNone::
	.string "Neither$"

