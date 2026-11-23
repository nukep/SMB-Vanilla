#ifndef SMBCORE_COMMON_H
#define SMBCORE_COMMON_H

#include "structs.h"
#include "vars.h"

bool smb2j_load_file(struct SMB_state *state, int file_id);

void smb2j_LoadFiles(const u8 file_list_number);
#define LoadFiles smb_LoadFiles

void smb_ScrollScreen(u8 scroll_amount);
#define ScrollScreen smb_ScrollScreen

void smb_Reset(void);
#define Reset smb_Reset

void smb_NMI(void);
#define NMI smb_NMI

bool smb_TransposePlayers(void);
#define TransposePlayers smb_TransposePlayers

void smb_set_world_and_level(u16 world, u8 level);
#define set_world_and_level smb_set_world_and_level

void smb_InitializeMemory_boot(bool warm);
#define InitializeMemory_boot smb_InitializeMemory_boot

void smb_dectimers(void);
#define dectimers smb_dectimers

void smb_update_screen(const u8 *buf, const u16 buf_length);
#define update_screen smb_update_screen

void smb_ReadJoypads(void);
#define ReadJoypads smb_ReadJoypads

void smb_update_prng(u8 *prng);
#define update_prng smb_update_prng

void smb_jumptable_VictoryModeSubroutines_forW8(u8 param_1);
#define jumptable_VictoryModeSubroutines_forW8 smb_jumptable_VictoryModeSubroutines_forW8

void smb_PauseRoutine(void);
#define PauseRoutine smb_PauseRoutine

void smb_SpriteShuffler(void);
#define SpriteShuffler smb_SpriteShuffler

void smb_OperModeExecutionTree(void);
#define OperModeExecutionTree smb_OperModeExecutionTree

void smb_MoveAllSpritesOffscreen(void);
#define MoveAllSpritesOffscreen smb_MoveAllSpritesOffscreen

void smb_MoveSpritesOffscreen(void);
#define MoveSpritesOffscreen smb_MoveSpritesOffscreen

void smb_TitleScreenMode(void);
#define TitleScreenMode smb_TitleScreenMode

void smb_GameMenuRoutine(void);
#define GameMenuRoutine smb_GameMenuRoutine

void smb_DrawMushroomIcon(void);
#define DrawMushroomIcon smb_DrawMushroomIcon

bool smb_DemoEngine(void);
#define DemoEngine smb_DemoEngine

void smb_VictoryMode(void);
#define VictoryMode smb_VictoryMode

void smb_VictoryModeSubroutines(void);
#define VictoryModeSubroutines smb_VictoryModeSubroutines

void smb_SetupVictoryMode(void);
#define SetupVictoryMode smb_SetupVictoryMode

void smb_PlayerVictoryWalk(void);
#define PlayerVictoryWalk smb_PlayerVictoryWalk

void smb_PrintVictoryMessages(void);
#define PrintVictoryMessages smb_PrintVictoryMessages

void smb_EndCastleAward(void);
#define EndCastleAward smb_EndCastleAward

void smb_PlayerEndWorld(void);
#define PlayerEndWorld smb_PlayerEndWorld

void smb_FloateyNumbersRoutine(struct SMB_actor *actor);
#define FloateyNumbersRoutine smb_FloateyNumbersRoutine

void smb_ScreenRoutines(void);
#define ScreenRoutines smb_ScreenRoutines

void smb_InitScreen(void);
#define InitScreen smb_InitScreen

void smb_SetupIntermediate(void);
#define SetupIntermediate smb_SetupIntermediate

void smb_GetAreaPalette(void);
#define GetAreaPalette smb_GetAreaPalette

void smb_GetBackgroundColor(void);
#define GetBackgroundColor smb_GetBackgroundColor

void smb_GetPlayerColors(void);
#define GetPlayerColors smb_GetPlayerColors

void smb_WriteBottomStatusLine(void);
#define WriteBottomStatusLine smb_WriteBottomStatusLine

void smb_DisplayIntermediate(void);
#define DisplayIntermediate smb_DisplayIntermediate

void smb_ColorRotation(void);
#define ColorRotation smb_ColorRotation

void smb_InitializeNameTables(void);
#define InitializeNameTables smb_InitializeNameTables

void smb_UpdateTopScore(void);
#define UpdateTopScore smb_UpdateTopScore

void smb_InitializeGame(void);
#define InitializeGame smb_InitializeGame

void smb_InitializeArea(void);
#define InitializeArea smb_InitializeArea

void smb_PrimaryGameSetup(void);
#define PrimaryGameSetup smb_PrimaryGameSetup

void smb_SecondaryGameSetup(void);
#define SecondaryGameSetup smb_SecondaryGameSetup

void smb_GetAreaMusic(void);
#define GetAreaMusic smb_GetAreaMusic

void smb_Entrance_GameTimerSetup(void);
#define Entrance_GameTimerSetup smb_Entrance_GameTimerSetup

void smb_PlayerLoseLife(void);
#define PlayerLoseLife smb_PlayerLoseLife

void smb_GameOverMode(void);
#define GameOverMode smb_GameOverMode

void smb_SetupGameOver(void);
#define SetupGameOver smb_SetupGameOver

void smb_RunGameOver(void);
#define RunGameOver smb_RunGameOver

void smb_TerminateGame(void);
#define TerminateGame smb_TerminateGame

void smb_ContinueGame(void);
#define ContinueGame smb_ContinueGame

void smb_KillEnemies(const enum SMB_actor_kind actor_kind);
#define KillEnemies smb_KillEnemies

void smb_GameMode(void);
#define GameMode smb_GameMode

void smb_GameCoreRoutine(void);
#define GameCoreRoutine smb_GameCoreRoutine

void smb_UpdScrollVar(void);
#define UpdScrollVar smb_UpdScrollVar

void smb_ScrollHandler(void);
#define ScrollHandler smb_ScrollHandler

void smb_ChkPOffscr(void);
#define ChkPOffscr smb_ChkPOffscr

void smb_GetScreenPosition(void);
#define GetScreenPosition smb_GetScreenPosition

void smb_GameRoutines(void);
#define GameRoutines smb_GameRoutines

void smb_PlayerEntrance(void);
#define PlayerEntrance smb_PlayerEntrance

void smb_AutoControlPlayer(u8 param_1);
#define AutoControlPlayer smb_AutoControlPlayer

void smb_PlayerCtrlRoutine(void);
#define PlayerCtrlRoutine smb_PlayerCtrlRoutine

void smb_Vine_AutoClimb(void);
#define Vine_AutoClimb smb_Vine_AutoClimb

void smb_VerticalPipeEntry(void);
#define VerticalPipeEntry smb_VerticalPipeEntry

void smb_SideExitPipeEntry(void);
#define SideExitPipeEntry smb_SideExitPipeEntry

u8 smb_ChgAreaMode(void);
#define ChgAreaMode smb_ChgAreaMode

void smb_EnterSidePipe(void);
#define EnterSidePipe smb_EnterSidePipe

void smb_PlayerChangeSize(void);
#define PlayerChangeSize smb_PlayerChangeSize

void smb_PlayerInjuryBlink(void);
#define PlayerInjuryBlink smb_PlayerInjuryBlink

void smb_InitChangeSize(void);
#define InitChangeSize smb_InitChangeSize

void smb_PlayerDeath(void);
#define PlayerDeath smb_PlayerDeath

void smb_DonePlayerTask(void);
#define DonePlayerTask smb_DonePlayerTask

void smb_PlayerFireFlower(void);
#define PlayerFireFlower smb_PlayerFireFlower

void smb_FlagpoleSlide(void);
#define FlagpoleSlide smb_FlagpoleSlide

void smb_PlayerEndLevel(void);
#define PlayerEndLevel smb_PlayerEndLevel

void smb_NextArea(void);
#define NextArea smb_NextArea

void smb_PlayerMovementSubs(void);
#define PlayerMovementSubs smb_PlayerMovementSubs

void smb_OnGroundStateSub(void);
#define OnGroundStateSub smb_OnGroundStateSub

void smb_FallingSub(void);
#define FallingSub smb_FallingSub

void smb_JumpSwimSub(void);
#define JumpSwimSub smb_JumpSwimSub

void smb_LRAir(void);
#define LRAir smb_LRAir

void smb_ClimbingSub(void);
#define ClimbingSub smb_ClimbingSub

void smb_PlayerPhysicsSub(void);
#define PlayerPhysicsSub smb_PlayerPhysicsSub

void smb_GetPlayerAnimSpeed(void);
#define GetPlayerAnimSpeed smb_GetPlayerAnimSpeed

void smb_ImposeFriction(u8 param_1);
#define ImposeFriction smb_ImposeFriction

void smb_ProcFireball_Bubble(void);
#define ProcFireball_Bubble smb_ProcFireball_Bubble

void smb_FireballObjCore(struct SMB_fireball *fireball);
#define FireballObjCore smb_FireballObjCore

void smb_BubbleCheck(struct SMB_bubble *bubble, const bool random);
#define BubbleCheck smb_BubbleCheck

void smb_SetupBubble_buggy(u8 param_1,u8 param_2);
#define SetupBubble_buggy smb_SetupBubble_buggy

void smb_RunGameTimer(void);
#define RunGameTimer smb_RunGameTimer

void smb_WarpZoneObject(struct SMB_actor *actor);
#define WarpZoneObject smb_WarpZoneObject

void smb_ProcessWhirlpools(void);
#define ProcessWhirlpools smb_ProcessWhirlpools

void smb_FlagpoleRoutine(void);
#define FlagpoleRoutine smb_FlagpoleRoutine

void smb_JumpspringHandler(struct SMB_actor *actor);
#define JumpspringHandler smb_JumpspringHandler

void smb_Setup_Vine(struct SMB_actor *actor, const struct SMB_block *block);
#define Setup_Vine smb_Setup_Vine

void smb_VineObjectHandler(struct SMB_actor *actor);
#define VineObjectHandler smb_VineObjectHandler

void smb_ProcessCannons(void);
#define ProcessCannons smb_ProcessCannons

void smb_BulletBillHandler(struct SMB_actor *actor);
#define BulletBillHandler smb_BulletBillHandler

bool smb_SpawnHammerObj(const struct SMB_actor *actor);
#define SpawnHammerObj smb_SpawnHammerObj

void smb_CoinBlock(const struct SMB_block *block);
#define CoinBlock smb_CoinBlock

void smb_MiscObjectsCore(void);
#define MiscObjectsCore smb_MiscObjectsCore

void smb_GiveOneCoin(void);
#define GiveOneCoin smb_GiveOneCoin

void smb_AddToScore(i32 amount);
#define AddToScore smb_AddToScore

void smb_WriteScoreAndCoinTally(void);
#define WriteScoreAndCoinTally smb_WriteScoreAndCoinTally

void smb_SetupPowerUp(const struct SMB_block *block);
#define SetupPowerUp smb_SetupPowerUp

void smb_PwrUpJmp(void);
#define PwrUpJmp smb_PwrUpJmp

void smb_PowerUpObjHandler(struct SMB_actor *actor);
#define PowerUpObjHandler smb_PowerUpObjHandler

void smb_PlayerHeadCollision(const u16 mt_x, const u16 mt_y);
#define PlayerHeadCollision smb_PlayerHeadCollision

void smb_BumpBlock(const u16 mt_x, const u16 mt_y, const enum SMB_metatile mt, struct SMB_block *block);
#define BumpBlock smb_BumpBlock

void smb_MushFlowerBlock(const struct SMB_block *block);
#define MushFlowerBlock smb_MushFlowerBlock

void smb_StarBlock(const struct SMB_block *block);
#define StarBlock smb_StarBlock

void smb_PoisonMushBlock(const struct SMB_block *block);
#define PoisonMushBlock smb_PoisonMushBlock

void smb_ExtraLifeMushBlock(const struct SMB_block *block);
#define ExtraLifeMushBlock smb_ExtraLifeMushBlock

void smb_VineBlock(void);
#define VineBlock smb_VineBlock

void smb_BrickShatter(const u16 mt_x, const u16 mt_y, struct SMB_block *block);
#define BrickShatter smb_BrickShatter

void smb_CheckTopOfBlock(const u16 mt_x, const u16 mt_y);
#define CheckTopOfBlock smb_CheckTopOfBlock

void smb_BlockObjectsCore(struct SMB_block *block);
#define BlockObjectsCore smb_BlockObjectsCore

void smb_BlockObjMT_Updater(void);
#define BlockObjMT_Updater smb_BlockObjMT_Updater

i8 smb_MoveEnemyHorizontally(struct SMB_actor *actor);
#define MoveEnemyHorizontally smb_MoveEnemyHorizontally

i8 smb_MovePlayerHorizontally(void);
#define MovePlayerHorizontally smb_MovePlayerHorizontally

void smb_MovePlayerVertically(void);
#define MovePlayerVertically smb_MovePlayerVertically

void smb_MoveD_EnemyVertically(struct SMB_actor *actor);
#define MoveD_EnemyVertically smb_MoveD_EnemyVertically

void smb_MoveEnemySlowVert(struct SMB_actor *actor);
#define MoveEnemySlowVert smb_MoveEnemySlowVert

void smb_MoveJ_EnemyVertically(struct SMB_actor *actor);
#define MoveJ_EnemyVertically smb_MoveJ_EnemyVertically

void smb_MovePlatformDown(struct SMB_actor *actor);
#define MovePlatformDown smb_MovePlatformDown

void smb_MovePlatformUp(struct SMB_actor *actor);
#define MovePlatformUp smb_MovePlatformUp

void smb_EnemiesAndLoopsCore(struct SMB_actor *actor);
#define EnemiesAndLoopsCore smb_EnemiesAndLoopsCore

void smb_ExecGameLoopback(u8 param_1);
#define ExecGameLoopback smb_ExecGameLoopback

void smb_ProcLoopCommand(struct SMB_actor *actor);
#define ProcLoopCommand smb_ProcLoopCommand

void smb_CheckThreeBytes(void);
#define CheckThreeBytes smb_CheckThreeBytes

void smb_CheckpointEnemyID(struct SMB_actor *actor);
#define CheckpointEnemyID smb_CheckpointEnemyID

void smb_InitGoomba(struct SMB_actor *actor);
#define InitGoomba smb_InitGoomba

void smb_InitPodoboo(struct SMB_actor *actor);
#define InitPodoboo smb_InitPodoboo

void smb_InitRetainerObj(struct SMB_actor *actor);
#define InitRetainerObj smb_InitRetainerObj

void smb_InitNormalEnemy(struct SMB_actor *actor);
#define InitNormalEnemy smb_InitNormalEnemy

void smb_InitRedKoopa(struct SMB_actor *actor);
#define InitRedKoopa smb_InitRedKoopa

void smb_InitHammerBro(struct SMB_actor *actor);
#define InitHammerBro smb_InitHammerBro

void smb_InitHorizFlySwimEnemy(struct SMB_actor *actor);
#define InitHorizFlySwimEnemy smb_InitHorizFlySwimEnemy

void smb_InitBloober(struct SMB_actor *actor);
#define InitBloober smb_InitBloober

void smb_SmallBBox(struct SMB_actor *actor);
#define SmallBBox smb_SmallBBox

void smb_InitRedPTroopa(struct SMB_actor *actor);
#define InitRedPTroopa smb_InitRedPTroopa

void smb_InitBulletBill(struct SMB_actor *actor);
#define InitBulletBill smb_InitBulletBill

void smb_InitCheepCheep(struct SMB_actor *actor);
#define InitCheepCheep smb_InitCheepCheep

void smb_InitLakitu(struct SMB_actor *actor);
#define InitLakitu smb_InitLakitu

void smb_SetupLakitu(struct SMB_actor *actor);
#define SetupLakitu smb_SetupLakitu

void smb_LakituAndSpinyHandler(struct SMB_actor *actor);
#define LakituAndSpinyHandler smb_LakituAndSpinyHandler

void smb_InitLongFirebar(struct SMB_actor *actor);
#define InitLongFirebar smb_InitLongFirebar

void smb_InitShortFirebar(struct SMB_actor *actor);
#define InitShortFirebar smb_InitShortFirebar

void smb_InitFlyingCheepCheep(struct SMB_actor *actor);
#define InitFlyingCheepCheep smb_InitFlyingCheepCheep

void smb_InitBowser(struct SMB_actor *actor);
#define InitBowser smb_InitBowser

void smb_InitBowserFlame(struct SMB_actor *actor);
#define InitBowserFlame smb_InitBowserFlame

void smb_PutAtRightExtent(const u8 param_1, struct SMB_actor *actor);
#define PutAtRightExtent smb_PutAtRightExtent

void smb_InitFireworks(struct SMB_actor *actor);
#define InitFireworks smb_InitFireworks

void smb_BulletBillCheepCheep(struct SMB_actor *actor);
#define BulletBillCheepCheep smb_BulletBillCheepCheep

void smb_HandleGroupEnemies(u8 param_1);
#define HandleGroupEnemies smb_HandleGroupEnemies

void smb_InitPiranhaPlant(struct SMB_actor *actor);
#define InitPiranhaPlant smb_InitPiranhaPlant

void smb_InitEnemyFrenzy(struct SMB_actor *actor);
#define InitEnemyFrenzy smb_InitEnemyFrenzy

void smb_EndFrenzy(struct SMB_actor *actor);
#define EndFrenzy smb_EndFrenzy

void smb_InitJumpGPTroopa(struct SMB_actor *actor);
#define InitJumpGPTroopa smb_InitJumpGPTroopa

void smb_InitBalPlatform(struct SMB_actor *actor);
#define InitBalPlatform smb_InitBalPlatform

void smb_InitDropPlatform(struct SMB_actor *actor);
#define InitDropPlatform smb_InitDropPlatform

void smb_InitHoriPlatform(struct SMB_actor *actor);
#define InitHoriPlatform smb_InitHoriPlatform

void smb_InitVertPlatform(struct SMB_actor *actor);
#define InitVertPlatform smb_InitVertPlatform

void smb_LargeLiftUp(struct SMB_actor *actor);
#define LargeLiftUp smb_LargeLiftUp

void smb_LargeLiftDown(struct SMB_actor *actor);
#define LargeLiftDown smb_LargeLiftDown

void smb_PlatLiftUp(struct SMB_actor *actor);
#define PlatLiftUp smb_PlatLiftUp

void smb_PlatLiftDown(struct SMB_actor *actor);
#define PlatLiftDown smb_PlatLiftDown

void smb_PosPlatform(struct SMB_actor *actor, const u8 param_2);
#define PosPlatform smb_PosPlatform

void smb_RunEnemyObjectsCore(struct SMB_actor *actor);
#define RunEnemyObjectsCore smb_RunEnemyObjectsCore

void smb_RunRetainerObj(struct SMB_actor *actor);
#define RunRetainerObj smb_RunRetainerObj

void smb_RunNormalEnemies(struct SMB_actor *actor);
#define RunNormalEnemies smb_RunNormalEnemies

void smb_EnemyMovementSubs(struct SMB_actor *actor);
#define EnemyMovementSubs smb_EnemyMovementSubs

void smb_RunBowserFlame(struct SMB_actor *actor);
#define RunBowserFlame smb_RunBowserFlame

void smb_RunFirebarObj(struct SMB_actor *actor);
#define RunFirebarObj smb_RunFirebarObj

void smb_RunSmallPlatform(struct SMB_actor *actor);
#define RunSmallPlatform smb_RunSmallPlatform

void smb_RunLargePlatform(struct SMB_actor *actor);
#define RunLargePlatform smb_RunLargePlatform

void smb_LargePlatformSubroutines(struct SMB_actor *actor);
#define LargePlatformSubroutines smb_LargePlatformSubroutines

void smb_EraseEnemyObject(struct SMB_actor *actor);
#define EraseEnemyObject smb_EraseEnemyObject

void smb_MovePodoboo(struct SMB_actor *actor);
#define MovePodoboo smb_MovePodoboo

void smb_ProcHammerBro(struct SMB_actor *actor);
#define ProcHammerBro smb_ProcHammerBro

void smb_SetHJ(struct SMB_actor *actor, const i8 param_2, const bool param_3);
#define SetHJ smb_SetHJ

void smb_MoveHammerBroXDir(struct SMB_actor *actor);
#define MoveHammerBroXDir smb_MoveHammerBroXDir

void smb_MoveNormalEnemy(struct SMB_actor *actor);
#define MoveNormalEnemy smb_MoveNormalEnemy

void smb_MoveDefeatedEnemy(struct SMB_actor *actor);
#define MoveDefeatedEnemy smb_MoveDefeatedEnemy

void smb_MoveJumpingEnemy(struct SMB_actor *actor);
#define MoveJumpingEnemy smb_MoveJumpingEnemy

void smb_ProcMoveRedPTroopa(struct SMB_actor *actor);
#define ProcMoveRedPTroopa smb_ProcMoveRedPTroopa

void smb_MoveFlyGreenPTroopa(struct SMB_actor *actor);
#define MoveFlyGreenPTroopa smb_MoveFlyGreenPTroopa

void smb_XMoveCntr_Platform(const u8 param_1, struct SMB_actor *actor);
#define XMoveCntr_Platform smb_XMoveCntr_Platform

i8 smb_MoveWithXMCntrs(struct SMB_actor *actor);
#define MoveWithXMCntrs smb_MoveWithXMCntrs

void smb_MoveBloober(struct SMB_actor *actor, const bool param_2);
#define MoveBloober smb_MoveBloober

void smb_ProcSwimmingB(struct SMB_actor *actor, const bool param_2);
#define ProcSwimmingB smb_ProcSwimmingB

void smb_MoveBulletBill(struct SMB_actor *actor);
#define MoveBulletBill smb_MoveBulletBill

void smb_MoveSwimmingCheepCheep(struct SMB_actor *actor);
#define MoveSwimmingCheepCheep smb_MoveSwimmingCheepCheep

void smb_ProcFirebar(struct SMB_actor *actor);
#define ProcFirebar smb_ProcFirebar

void smb_DrawFirebar_Collision(u8 param_2,u8 param_3,u8 param_4,u8 param_5);
#define DrawFirebar_Collision smb_DrawFirebar_Collision

void smb_FirebarCollision(u8 param_3,u8 param_4);
#define FirebarCollision smb_FirebarCollision

struct_r01r02r03 smb_GetFirebarPosition(u8 param_1,u8 param_2);
#define GetFirebarPosition smb_GetFirebarPosition

void smb_MoveFlyingCheepCheep(struct SMB_actor *actor);
#define MoveFlyingCheepCheep smb_MoveFlyingCheepCheep

void smb_MoveLakitu(struct SMB_actor *actor);
#define MoveLakitu smb_MoveLakitu

i8 smb_PlayerLakituDiff(struct SMB_actor *actor, const u8 param_2, const u8 param_3, const u8 param_4);
#define PlayerLakituDiff smb_PlayerLakituDiff

void smb_BridgeCollapse(void);
#define BridgeCollapse smb_BridgeCollapse

void smb_MoveD_Bowser(struct SMB_actor *actor);
#define MoveD_Bowser smb_MoveD_Bowser

void smb_RunBowser(struct SMB_actor *actor);
#define RunBowser smb_RunBowser

void smb_KillAllEnemies(void);
#define KillAllEnemies smb_KillAllEnemies

void smb_BowserGfxHandler(struct SMB_actor *actor);
#define BowserGfxHandler smb_BowserGfxHandler

u8 smb_SetFlameTimer(void);
#define SetFlameTimer smb_SetFlameTimer

void smb_ProcBowserFlame(struct SMB_actor *actor);
#define ProcBowserFlame smb_ProcBowserFlame

void smb_RunFireworks(struct SMB_actor *actor);
#define RunFireworks smb_RunFireworks

void smb_RunStarFlagObj(struct SMB_actor *actor);
#define RunStarFlagObj smb_RunStarFlagObj

void smb_GameTimerFireworks(struct SMB_actor *actor);
#define GameTimerFireworks smb_GameTimerFireworks

void smb_AwardTimerCastle(void);
#define AwardTimerCastle smb_AwardTimerCastle

void smb_EndAreaPoints(i32 amount);
#define EndAreaPoints smb_EndAreaPoints

void smb_DrawStarFlag(const struct SMB_actor *actor);
#define DrawStarFlag smb_DrawStarFlag

void smb_MovePiranhaPlant(struct SMB_actor *actor);
#define MovePiranhaPlant smb_MovePiranhaPlant

void smb_BalancePlatform(struct SMB_actor *actor);
#define BalancePlatform smb_BalancePlatform

void smb_InitPlatformFall(const struct SMB_actor *actor1, struct SMB_actor *actor2);
#define InitPlatformFall smb_InitPlatformFall

void smb_StopPlatforms(struct SMB_actor *actor1, struct SMB_actor *actor2);
#define StopPlatforms smb_StopPlatforms

void smb_PlatformFall(struct SMB_actor *actor1, struct SMB_actor *actor2);
#define PlatformFall smb_PlatformFall

void smb_YMovingPlatform(struct SMB_actor *actor);
#define YMovingPlatform smb_YMovingPlatform

void smb_ChkYPCollision(const struct SMB_actor *actor);
#define ChkYPCollision smb_ChkYPCollision

void smb_XMovingPlatform(struct SMB_actor *actor);
#define XMovingPlatform smb_XMovingPlatform

void smb_PositionPlayerOnHPlat(const struct SMB_actor *actor, const i8 param_2);
#define PositionPlayerOnHPlat smb_PositionPlayerOnHPlat

void smb_DropPlatform(struct SMB_actor *actor);
#define DropPlatform smb_DropPlatform

void smb_RightPlatform(struct SMB_actor *actor);
#define RightPlatform smb_RightPlatform

void smb_MoveLargeLiftPlat(struct SMB_actor *actor);
#define MoveLargeLiftPlat smb_MoveLargeLiftPlat

void smb_MoveSmallPlatform(struct SMB_actor *actor);
#define MoveSmallPlatform smb_MoveSmallPlatform

void smb_MoveLiftPlatforms(struct SMB_actor *actor);
#define MoveLiftPlatforms smb_MoveLiftPlatforms

void smb_ChkSmallPlatCollision(const struct SMB_actor *actor);
#define ChkSmallPlatCollision smb_ChkSmallPlatCollision

void smb_OffscreenBoundsCheck(struct SMB_actor *actor);
#define OffscreenBoundsCheck smb_OffscreenBoundsCheck

void smb_FireballEnemyCollision(struct SMB_fireball *fireball);
#define FireballEnemyCollision smb_FireballEnemyCollision

void smb_HandleEnemyFBallCol(struct SMB_actor *actor);
#define HandleEnemyFBallCol smb_HandleEnemyFBallCol

void smb_ShellOrBlockDefeat(struct SMB_actor *actor);
#define ShellOrBlockDefeat smb_ShellOrBlockDefeat

void smb_EnemySmackScore(const u8 param_1, struct SMB_actor *actor);
#define EnemySmackScore smb_EnemySmackScore

void smb_PlayerHammerCollision(struct SMB_misc *misc);
#define PlayerHammerCollision smb_PlayerHammerCollision

void smb_HandlePowerUpCollision(struct SMB_actor *actor);
#define HandlePowerUpCollision smb_HandlePowerUpCollision

void smb_PlayerEnemyCollision(struct SMB_actor *actor);
#define PlayerEnemyCollision smb_PlayerEnemyCollision

void smb_InjurePlayer(void);
#define InjurePlayer smb_InjurePlayer

void smb_ForceInjury(void);
#define ForceInjury smb_ForceInjury

void smb_SetBounce(const struct SMB_actor *actor);
#define SetBounce smb_SetBounce

bool smb_EnemyFacePlayer(struct SMB_actor *actor);
#define EnemyFacePlayer smb_EnemyFacePlayer

void smb_SetupFloateyNumber(const u8 param_1, struct SMB_actor *actor);
#define SetupFloateyNumber smb_SetupFloateyNumber

void smb_EnemiesCollision(struct SMB_actor *actor);
#define EnemiesCollision smb_EnemiesCollision

void smb_ProcEnemyCollisions(struct SMB_actor *actor1, struct SMB_actor *actor2);
#define ProcEnemyCollisions smb_ProcEnemyCollisions

void smb_EnemyTurnAround(struct SMB_actor *actor);
#define EnemyTurnAround smb_EnemyTurnAround

void smb_LargePlatformCollision(struct SMB_actor *actor);
#define LargePlatformCollision smb_LargePlatformCollision

void smb_SmallPlatformCollision(struct SMB_actor *actor);
#define SmallPlatformCollision smb_SmallPlatformCollision

void smb_ProcLPlatCollisions(const struct SMB_actor *actor1, const u8 param_3, struct SMB_actor *actor2);
#define ProcLPlatCollisions smb_ProcLPlatCollisions

void smb_PositionPlayerOnS_Plat(const u8 param_1, const struct SMB_actor *actor);
#define PositionPlayerOnS_Plat smb_PositionPlayerOnS_Plat

void smb_PositionPlayerOnVPlat(const struct SMB_actor *actor);
#define PositionPlayerOnVPlat smb_PositionPlayerOnVPlat

bool smb_CheckPlayerVertical(void);
#define CheckPlayerVertical smb_CheckPlayerVertical

void smb_PlayerBGCollision(void);
#define PlayerBGCollision smb_PlayerBGCollision

void smb_ImpedePlayerMove(u8 param_1);
#define ImpedePlayerMove smb_ImpedePlayerMove

void smb_EnemyToBGCollisionDet(struct SMB_actor *actor);
#define EnemyToBGCollisionDet smb_EnemyToBGCollisionDet

void smb_ChkToStunEnemies(const enum SMB_actor_kind actor_kind, struct SMB_actor *actor);
#define ChkToStunEnemies smb_ChkToStunEnemies

void smb_SetStun2(struct SMB_actor *actor);
#define SetStun2 smb_SetStun2

void smb_ChkForRedKoopa(struct SMB_actor *actor);
#define ChkForRedKoopa smb_ChkForRedKoopa

void smb_DoEnemySideCheck(struct SMB_actor *actor);
#define DoEnemySideCheck smb_DoEnemySideCheck

void smb_ChkForBump_HammerBroJ(struct SMB_actor *actor);
#define ChkForBump_HammerBroJ smb_ChkForBump_HammerBroJ

struct_ncr00 smb_PlayerEnemyDiff(const struct SMB_actor *actor);
#define PlayerEnemyDiff smb_PlayerEnemyDiff

void smb_EnemyLanding(struct SMB_actor *actor);
#define EnemyLanding smb_EnemyLanding

void smb_EnemyJump(struct SMB_actor *actor);
#define EnemyJump smb_EnemyJump

void smb_HammerBroBGColl(struct SMB_actor *actor);
#define HammerBroBGColl smb_HammerBroBGColl

void smb_FireballBGCollision(struct SMB_fireball *fireball);
#define FireballBGCollision smb_FireballBGCollision

void smb_GetFireballBoundBox(struct SMB_fireball *fireball);
#define GetFireballBoundBox smb_GetFireballBoundBox

void smb_GetMiscBoundBox(struct SMB_misc *misc);
#define GetMiscBoundBox smb_GetMiscBoundBox

void smb_GetEnemyBoundBox(struct SMB_actor *actor);
#define GetEnemyBoundBox smb_GetEnemyBoundBox

void smb_SmallPlatformBoundBox(struct SMB_actor *actor);
#define SmallPlatformBoundBox smb_SmallPlatformBoundBox

void smb_GetMaskedOffScrBits(struct SMB_actor *actor, const u8 param_2, const u8 param_3);
#define GetMaskedOffScrBits smb_GetMaskedOffScrBits

void smb_LargePlatformBoundBox(struct SMB_actor *actor);
#define LargePlatformBoundBox smb_LargePlatformBoundBox

void smb_SetupEOffsetFBBox(struct SMB_actor *actor);
#define SetupEOffsetFBBox smb_SetupEOffsetFBBox

void smb_MoveBoundBoxOffscreen(struct SMB_actor *actor);
#define MoveBoundBoxOffscreen smb_MoveBoundBoxOffscreen

void smb_DrawVine(u8 param_1);
#define DrawVine smb_DrawVine

void smb_DrawHammer(struct SMB_misc *misc);
#define DrawHammer smb_DrawHammer

void smb_FlagpoleGfxHandler(const struct SMB_actor *actor);
#define FlagpoleGfxHandler smb_FlagpoleGfxHandler

void smb_DrawLargePlatform(const struct SMB_actor *actor);
#define DrawLargePlatform smb_DrawLargePlatform

void smb_JCoinGfxHandler(struct SMB_misc *misc);
#define JCoinGfxHandler smb_JCoinGfxHandler

void smb_DrawPowerUp(struct SMB_actor *actor);
#define DrawPowerUp smb_DrawPowerUp

void smb_EnemyGfxHandler(struct SMB_actor *actor);
#define EnemyGfxHandler smb_EnemyGfxHandler

void smb_SprObjectOffscrChk(struct SMB_actor *actor);
#define SprObjectOffscrChk smb_SprObjectOffscrChk

void smb_DrawBlock(const struct SMB_block *block);
#define DrawBlock smb_DrawBlock

void smb_DrawBrickChunks(const struct SMB_block *block);
#define DrawBrickChunks smb_DrawBrickChunks

void smb_DrawExplosion_Fireball(struct SMB_fireball *fireball);
#define DrawExplosion_Fireball smb_DrawExplosion_Fireball

void smb_DrawExplosion_Fireworks(u8 param_1,u8 param_2);
#define DrawExplosion_Fireworks smb_DrawExplosion_Fireworks

void smb_DrawSmallPlatform(const struct SMB_actor *actor);
#define DrawSmallPlatform smb_DrawSmallPlatform

void smb_DrawBubble(const struct SMB_bubble *bubble);
#define DrawBubble smb_DrawBubble

void smb_PlayerGfxHandler(void);
#define PlayerGfxHandler smb_PlayerGfxHandler

void smb_DrawPlayer_Intermediate(void);
#define DrawPlayer_Intermediate smb_DrawPlayer_Intermediate

void smb_RelativePlayerPosition(void);
#define RelativePlayerPosition smb_RelativePlayerPosition

void smb_RelativeBubblePosition(const struct SMB_bubble *bubble);
#define RelativeBubblePosition smb_RelativeBubblePosition

void smb_RelativeFireballPosition(const struct SMB_fireball *fireball);
#define RelativeFireballPosition smb_RelativeFireballPosition

void smb_RelativeMiscPosition(const struct SMB_misc *misc);
#define RelativeMiscPosition smb_RelativeMiscPosition

void smb_RelativeEnemyPosition(const struct SMB_actor *actor);
#define RelativeEnemyPosition smb_RelativeEnemyPosition

void smb_RelativeBlockPosition(const struct SMB_block *block);
#define RelativeBlockPosition smb_RelativeBlockPosition

void smb_GetPlayerOffscreenBits(void);
#define GetPlayerOffscreenBits smb_GetPlayerOffscreenBits

void smb_GetFireballOffscreenBits(const struct SMB_fireball *fireball);
#define GetFireballOffscreenBits smb_GetFireballOffscreenBits

void smb_GetBubbleOffscreenBits(const struct SMB_bubble *bubble);
#define GetBubbleOffscreenBits smb_GetBubbleOffscreenBits

void smb_GetMiscOffscreenBits(const struct SMB_misc *misc);
#define GetMiscOffscreenBits smb_GetMiscOffscreenBits

void smb_GetEnemyOffscreenBits(const struct SMB_actor *actor);
#define GetEnemyOffscreenBits smb_GetEnemyOffscreenBits

void smb_GetBlockOffscreenBits(const struct SMB_block *block);
#define GetBlockOffscreenBits smb_GetBlockOffscreenBits

u8 smb_GetXOffscreenBits(u16 param_1);
#define GetXOffscreenBits smb_GetXOffscreenBits

u8 smb_GetYOffscreenBits(u16 param_1);
#define GetYOffscreenBits smb_GetYOffscreenBits


// from smb2j


void smb_HardWorldsCheckpoint(void);
#define HardWorldsCheckpoint smb_HardWorldsCheckpoint

void smb_AttractModeDiskRoutines(void);
#define AttractModeDiskRoutines smb_AttractModeDiskRoutines

void smb_GameModeDiskRoutines(void);
#define GameModeDiskRoutines smb_GameModeDiskRoutines

void smb_VictoryModeDiskRoutines(void);
#define VictoryModeDiskRoutines smb_VictoryModeDiskRoutines

void smb_DiskScreen(void);
#define DiskScreen smb_DiskScreen

void smb_GameOverMenu(void);
#define GameOverMenu smb_GameOverMenu

void smb_LoadPhysicsData(void);
#define LoadPhysicsData smb_LoadPhysicsData

void smb_LoadMarioPhysics(void);
#define LoadMarioPhysics smb_LoadMarioPhysics

void smb_PatchPlayerNamePal(void);
#define PatchPlayerNamePal smb_PatchPlayerNamePal

void smb_MoveUpsideDownPiranhaP(struct SMB_actor *actor);
#define MoveUpsideDownPiranhaP smb_MoveUpsideDownPiranhaP

void smb_BlowPlayerAround(void);
#define BlowPlayerAround smb_BlowPlayerAround

void smb_SimulateWind(void);
#define SimulateWind smb_SimulateWind

void smb_ScreenSubsForFinalRoom(void);
#define ScreenSubsForFinalRoom smb_ScreenSubsForFinalRoom

void smb_PrintVictoryMsgsForWorld8(void);
#define PrintVictoryMsgsForWorld8 smb_PrintVictoryMsgsForWorld8

void smb_EraseEndingCounters(void);
#define EraseEndingCounters smb_EraseEndingCounters

void smb_AwardExtraLives(void);
#define AwardExtraLives smb_AwardExtraLives

void smb_FadeToBlue(void);
#define FadeToBlue smb_FadeToBlue

void smb_EraseLivesLines(void);
#define EraseLivesLines smb_EraseLivesLines

void smb_RunMushroomRetainers(void);
#define RunMushroomRetainers smb_RunMushroomRetainers

void smb_BackToNormal(void);
#define BackToNormal smb_BackToNormal

void smb_EndingDiskRoutines(void);
#define EndingDiskRoutines smb_EndingDiskRoutines

void smb_MushroomRetainersForW8(void);
#define MushroomRetainersForW8 smb_MushroomRetainersForW8

void smb_WriteNameToVictoryMsg(void);
#define WriteNameToVictoryMsg smb_WriteNameToVictoryMsg


// area

void smb_AreaParserTaskHandler(void);
#define AreaParserTaskHandler smb_AreaParserTaskHandler

void smb_AreaParserTaskHandler_all(void);
#define AreaParserTaskHandler_all smb_AreaParserTaskHandler_all

void smb_LoadAreaPointer(void);
#define LoadAreaPointer smb_LoadAreaPointer

void smb_GetAreaDataAddrs(void);
#define GetAreaDataAddrs smb_GetAreaDataAddrs


// sound

void smb_SoundEngine(void);
#define SoundEngine smb_SoundEngine

void smb_Square2SfxHandler(void);
#define Square2SfxHandler smb_Square2SfxHandler

void smb_AlternateSoundEngine(void);
#define AlternateSoundEngine smb_AlternateSoundEngine


#endif
