#ifndef SMBCORE_SMB1_H
#define SMBCORE_SMB1_H

#include "structs.h"
#include "vars.h"

void smb1_Reset(void);
#define Reset smb1_Reset

void smb1_NMI(void);
#define NMI smb1_NMI

bool smb1_TransposePlayers(void);
#define TransposePlayers smb1_TransposePlayers

void smb1_set_world_and_level(u16 world, u8 level);
#define set_world_and_level smb1_set_world_and_level

void smb1_InitializeMemory_boot(bool warm);
#define InitializeMemory_boot smb1_InitializeMemory_boot

void smb1_dectimers(void);
#define dectimers smb1_dectimers

void smb1_update_screen(const u8 *buf, const u16 buf_length);
#define update_screen smb1_update_screen

void smb1_ReadJoypads(void);
#define ReadJoypads smb1_ReadJoypads

void smb1_update_prng(u8 *prng);
#define update_prng smb1_update_prng

void smb1_PauseRoutine(void);
#define PauseRoutine smb1_PauseRoutine

void smb1_SpriteShuffler(void);
#define SpriteShuffler smb1_SpriteShuffler

void smb1_OperModeExecutionTree(void);
#define OperModeExecutionTree smb1_OperModeExecutionTree

void smb1_MoveAllSpritesOffscreen(void);
#define MoveAllSpritesOffscreen smb1_MoveAllSpritesOffscreen

void smb1_MoveSpritesOffscreen(void);
#define MoveSpritesOffscreen smb1_MoveSpritesOffscreen

void smb1_TitleScreenMode(void);
#define TitleScreenMode smb1_TitleScreenMode

void smb1_GameMenuRoutine(void);
#define GameMenuRoutine smb1_GameMenuRoutine

void smb1_DrawMushroomIcon(void);
#define DrawMushroomIcon smb1_DrawMushroomIcon

bool smb1_DemoEngine(void);
#define DemoEngine smb1_DemoEngine

void smb1_VictoryMode(void);
#define VictoryMode smb1_VictoryMode

void smb1_VictoryModeSubroutines(void);
#define VictoryModeSubroutines smb1_VictoryModeSubroutines

void smb1_SetupVictoryMode(void);
#define SetupVictoryMode smb1_SetupVictoryMode

void smb1_PlayerVictoryWalk(void);
#define PlayerVictoryWalk smb1_PlayerVictoryWalk

void smb1_PrintVictoryMessages(void);
#define PrintVictoryMessages smb1_PrintVictoryMessages

void smb1_PlayerEndWorld(void);
#define PlayerEndWorld smb1_PlayerEndWorld

void smb1_FloateyNumbersRoutine(struct SMB_actor *actor);
#define FloateyNumbersRoutine smb1_FloateyNumbersRoutine

void smb1_ScreenRoutines(void);
#define ScreenRoutines smb1_ScreenRoutines

void smb1_InitScreen(void);
#define InitScreen smb1_InitScreen

void smb1_SetupIntermediate(void);
#define SetupIntermediate smb1_SetupIntermediate

void smb1_GetAreaPalette(void);
#define GetAreaPalette smb1_GetAreaPalette

void smb1_GetBackgroundColor(void);
#define GetBackgroundColor smb1_GetBackgroundColor

void smb1_GetPlayerColors(void);
#define GetPlayerColors smb1_GetPlayerColors

void smb1_WriteBottomStatusLine(void);
#define WriteBottomStatusLine smb1_WriteBottomStatusLine

void smb1_DisplayIntermediate(void);
#define DisplayIntermediate smb1_DisplayIntermediate

void smb1_ColorRotation(void);
#define ColorRotation smb1_ColorRotation

void smb1_InitializeNameTables(void);
#define InitializeNameTables smb1_InitializeNameTables

void smb1_UpdateTopScore(void);
#define UpdateTopScore smb1_UpdateTopScore

void smb1_InitializeGame(void);
#define InitializeGame smb1_InitializeGame

void smb1_InitializeArea(void);
#define InitializeArea smb1_InitializeArea

void smb1_PrimaryGameSetup(void);
#define PrimaryGameSetup smb1_PrimaryGameSetup

void smb1_SecondaryGameSetup(void);
#define SecondaryGameSetup smb1_SecondaryGameSetup

void smb1_GetAreaMusic(void);
#define GetAreaMusic smb1_GetAreaMusic

void smb1_Entrance_GameTimerSetup(void);
#define Entrance_GameTimerSetup smb1_Entrance_GameTimerSetup

void smb1_PlayerLoseLife(void);
#define PlayerLoseLife smb1_PlayerLoseLife

void smb1_GameOverMode(void);
#define GameOverMode smb1_GameOverMode

void smb1_SetupGameOver(void);
#define SetupGameOver smb1_SetupGameOver

void smb1_RunGameOver(void);
#define RunGameOver smb1_RunGameOver

void smb1_TerminateGame(void);
#define TerminateGame smb1_TerminateGame

void smb1_ContinueGame(void);
#define ContinueGame smb1_ContinueGame

void smb1_KillEnemies(const enum SMB_actor_kind actor_kind);
#define KillEnemies smb1_KillEnemies

void smb1_GameMode(void);
#define GameMode smb1_GameMode

void smb1_GameCoreRoutine(void);
#define GameCoreRoutine smb1_GameCoreRoutine

void smb1_UpdScrollVar(void);
#define UpdScrollVar smb1_UpdScrollVar

void smb1_ScrollHandler(void);
#define ScrollHandler smb1_ScrollHandler

void smb1_ScrollScreen(u8 param_1);
#define ScrollScreen smb1_ScrollScreen

void smb1_ChkPOffscr(void);
#define ChkPOffscr smb1_ChkPOffscr

void smb1_GetScreenPosition(void);
#define GetScreenPosition smb1_GetScreenPosition

void smb1_GameRoutines(void);
#define GameRoutines smb1_GameRoutines

void smb1_PlayerEntrance(void);
#define PlayerEntrance smb1_PlayerEntrance

void smb1_AutoControlPlayer(u8 param_1);
#define AutoControlPlayer smb1_AutoControlPlayer

void smb1_PlayerCtrlRoutine(void);
#define PlayerCtrlRoutine smb1_PlayerCtrlRoutine

void smb1_Vine_AutoClimb(void);
#define Vine_AutoClimb smb1_Vine_AutoClimb

void smb1_VerticalPipeEntry(void);
#define VerticalPipeEntry smb1_VerticalPipeEntry

void smb1_SideExitPipeEntry(void);
#define SideExitPipeEntry smb1_SideExitPipeEntry

u8 smb1_ChgAreaMode(void);
#define ChgAreaMode smb1_ChgAreaMode

void smb1_EnterSidePipe(void);
#define EnterSidePipe smb1_EnterSidePipe

void smb1_PlayerChangeSize(void);
#define PlayerChangeSize smb1_PlayerChangeSize

void smb1_PlayerInjuryBlink(void);
#define PlayerInjuryBlink smb1_PlayerInjuryBlink

void smb1_InitChangeSize(void);
#define InitChangeSize smb1_InitChangeSize

void smb1_PlayerDeath(void);
#define PlayerDeath smb1_PlayerDeath

void smb1_DonePlayerTask(void);
#define DonePlayerTask smb1_DonePlayerTask

void smb1_PlayerFireFlower(void);
#define PlayerFireFlower smb1_PlayerFireFlower

void smb1_FlagpoleSlide(void);
#define FlagpoleSlide smb1_FlagpoleSlide

void smb1_PlayerEndLevel(void);
#define PlayerEndLevel smb1_PlayerEndLevel

void smb1_NextArea(void);
#define NextArea smb1_NextArea

void smb1_PlayerMovementSubs(void);
#define PlayerMovementSubs smb1_PlayerMovementSubs

void smb1_OnGroundStateSub(void);
#define OnGroundStateSub smb1_OnGroundStateSub

void smb1_FallingSub(void);
#define FallingSub smb1_FallingSub

void smb1_JumpSwimSub(void);
#define JumpSwimSub smb1_JumpSwimSub

void smb1_LRAir(void);
#define LRAir smb1_LRAir

void smb1_ClimbingSub(void);
#define ClimbingSub smb1_ClimbingSub

void smb1_PlayerPhysicsSub(void);
#define PlayerPhysicsSub smb1_PlayerPhysicsSub

void smb1_GetPlayerAnimSpeed(void);
#define GetPlayerAnimSpeed smb1_GetPlayerAnimSpeed

void smb1_ImposeFriction(u8 param_1);
#define ImposeFriction smb1_ImposeFriction

void smb1_ProcFireball_Bubble(void);
#define ProcFireball_Bubble smb1_ProcFireball_Bubble

void smb1_FireballObjCore(struct SMB_fireball *fireball);
#define FireballObjCore smb1_FireballObjCore

void smb1_BubbleCheck(struct SMB_bubble *bubble, const bool random);
#define BubbleCheck smb1_BubbleCheck

void smb1_SetupBubble_buggy(u8 param_1,u8 param_2);
#define SetupBubble_buggy smb1_SetupBubble_buggy

void smb1_RunGameTimer(void);
#define RunGameTimer smb1_RunGameTimer

void smb1_WarpZoneObject(struct SMB_actor *actor);
#define WarpZoneObject smb1_WarpZoneObject

void smb1_ProcessWhirlpools(void);
#define ProcessWhirlpools smb1_ProcessWhirlpools

void smb1_FlagpoleRoutine(void);
#define FlagpoleRoutine smb1_FlagpoleRoutine

void smb1_JumpspringHandler(struct SMB_actor *actor);
#define JumpspringHandler smb1_JumpspringHandler

void smb1_Setup_Vine(struct SMB_actor *actor, const struct SMB_block *block);
#define Setup_Vine smb1_Setup_Vine

void smb1_VineObjectHandler(struct SMB_actor *actor);
#define VineObjectHandler smb1_VineObjectHandler

void smb1_ProcessCannons(void);
#define ProcessCannons smb1_ProcessCannons

void smb1_BulletBillHandler(struct SMB_actor *actor);
#define BulletBillHandler smb1_BulletBillHandler

bool smb1_SpawnHammerObj(const struct SMB_actor *actor);
#define SpawnHammerObj smb1_SpawnHammerObj

void smb1_CoinBlock(const struct SMB_block *block);
#define CoinBlock smb1_CoinBlock

void smb1_MiscObjectsCore(void);
#define MiscObjectsCore smb1_MiscObjectsCore

void smb1_GiveOneCoin(void);
#define GiveOneCoin smb1_GiveOneCoin

void smb1_AddToScore(i32 amount);
#define AddToScore smb1_AddToScore

void smb1_WriteScoreAndCoinTally(void);
#define WriteScoreAndCoinTally smb1_WriteScoreAndCoinTally

void smb1_SetupPowerUp(const struct SMB_block *block);
#define SetupPowerUp smb1_SetupPowerUp

void smb1_PwrUpJmp(void);
#define PwrUpJmp smb1_PwrUpJmp

void smb1_PowerUpObjHandler(struct SMB_actor *actor);
#define PowerUpObjHandler smb1_PowerUpObjHandler

void smb1_PlayerHeadCollision(const u16 mt_x, const u16 mt_y);
#define PlayerHeadCollision smb1_PlayerHeadCollision

void smb1_BumpBlock(const u16 mt_x, const u16 mt_y, const enum SMB_metatile mt, struct SMB_block *block);
#define BumpBlock smb1_BumpBlock

void smb1_MushFlowerBlock(const struct SMB_block *block);
#define MushFlowerBlock smb1_MushFlowerBlock

void smb1_StarBlock(const struct SMB_block *block);
#define StarBlock smb1_StarBlock

void smb1_ExtraLifeMushBlock(const struct SMB_block *block);
#define ExtraLifeMushBlock smb1_ExtraLifeMushBlock

void smb1_VineBlock(void);
#define VineBlock smb1_VineBlock

void smb1_BrickShatter(const u16 mt_x, const u16 mt_y, struct SMB_block *block);
#define BrickShatter smb1_BrickShatter

void smb1_CheckTopOfBlock(const u16 mt_x, const u16 mt_y);
#define CheckTopOfBlock smb1_CheckTopOfBlock

void smb1_BlockObjectsCore(struct SMB_block *block);
#define BlockObjectsCore smb1_BlockObjectsCore

void smb1_BlockObjMT_Updater(void);
#define BlockObjMT_Updater smb1_BlockObjMT_Updater

i8 smb1_MoveEnemyHorizontally(struct SMB_actor *actor);
#define MoveEnemyHorizontally smb1_MoveEnemyHorizontally

i8 smb1_MovePlayerHorizontally(void);
#define MovePlayerHorizontally smb1_MovePlayerHorizontally

void smb1_MovePlayerVertically(void);
#define MovePlayerVertically smb1_MovePlayerVertically

void smb1_MoveD_EnemyVertically(struct SMB_actor *actor);
#define MoveD_EnemyVertically smb1_MoveD_EnemyVertically

void smb1_MoveEnemySlowVert(struct SMB_actor *actor);
#define MoveEnemySlowVert smb1_MoveEnemySlowVert

void smb1_MoveJ_EnemyVertically(struct SMB_actor *actor);
#define MoveJ_EnemyVertically smb1_MoveJ_EnemyVertically

void smb1_MovePlatformDown(struct SMB_actor *actor);
#define MovePlatformDown smb1_MovePlatformDown

void smb1_MovePlatformUp(struct SMB_actor *actor);
#define MovePlatformUp smb1_MovePlatformUp

void smb1_EnemiesAndLoopsCore(struct SMB_actor *actor);
#define EnemiesAndLoopsCore smb1_EnemiesAndLoopsCore

void smb1_ExecGameLoopback(u8 param_1);
#define ExecGameLoopback smb1_ExecGameLoopback

void smb1_ProcLoopCommand(struct SMB_actor *actor);
#define ProcLoopCommand smb1_ProcLoopCommand

void smb1_CheckThreeBytes(void);
#define CheckThreeBytes smb1_CheckThreeBytes

void smb1_CheckpointEnemyID(struct SMB_actor *actor);
#define CheckpointEnemyID smb1_CheckpointEnemyID

void smb1_InitGoomba(struct SMB_actor *actor);
#define InitGoomba smb1_InitGoomba

void smb1_InitPodoboo(struct SMB_actor *actor);
#define InitPodoboo smb1_InitPodoboo

void smb1_InitRetainerObj(struct SMB_actor *actor);
#define InitRetainerObj smb1_InitRetainerObj

void smb1_InitNormalEnemy(struct SMB_actor *actor);
#define InitNormalEnemy smb1_InitNormalEnemy

void smb1_InitRedKoopa(struct SMB_actor *actor);
#define InitRedKoopa smb1_InitRedKoopa

void smb1_InitHammerBro(struct SMB_actor *actor);
#define InitHammerBro smb1_InitHammerBro

void smb1_InitHorizFlySwimEnemy(struct SMB_actor *actor);
#define InitHorizFlySwimEnemy smb1_InitHorizFlySwimEnemy

void smb1_InitBloober(struct SMB_actor *actor);
#define InitBloober smb1_InitBloober

void smb1_SmallBBox(struct SMB_actor *actor);
#define SmallBBox smb1_SmallBBox

void smb1_InitRedPTroopa(struct SMB_actor *actor);
#define InitRedPTroopa smb1_InitRedPTroopa

void smb1_InitBulletBill(struct SMB_actor *actor);
#define InitBulletBill smb1_InitBulletBill

void smb1_InitCheepCheep(struct SMB_actor *actor);
#define InitCheepCheep smb1_InitCheepCheep

void smb1_InitLakitu(struct SMB_actor *actor);
#define InitLakitu smb1_InitLakitu

void smb1_SetupLakitu(struct SMB_actor *actor);
#define SetupLakitu smb1_SetupLakitu

void smb1_LakituAndSpinyHandler(struct SMB_actor *actor);
#define LakituAndSpinyHandler smb1_LakituAndSpinyHandler

void smb1_InitLongFirebar(struct SMB_actor *actor);
#define InitLongFirebar smb1_InitLongFirebar

void smb1_InitShortFirebar(struct SMB_actor *actor);
#define InitShortFirebar smb1_InitShortFirebar

void smb1_InitFlyingCheepCheep(struct SMB_actor *actor);
#define InitFlyingCheepCheep smb1_InitFlyingCheepCheep

void smb1_InitBowser(struct SMB_actor *actor);
#define InitBowser smb1_InitBowser

void smb1_InitBowserFlame(struct SMB_actor *actor);
#define InitBowserFlame smb1_InitBowserFlame

void smb1_PutAtRightExtent(const u8 param_1, struct SMB_actor *actor);
#define PutAtRightExtent smb1_PutAtRightExtent

void smb1_InitFireworks(struct SMB_actor *actor);
#define InitFireworks smb1_InitFireworks

void smb1_BulletBillCheepCheep(struct SMB_actor *actor);
#define BulletBillCheepCheep smb1_BulletBillCheepCheep

void smb1_HandleGroupEnemies(u8 param_1);
#define HandleGroupEnemies smb1_HandleGroupEnemies

void smb1_InitPiranhaPlant(struct SMB_actor *actor);
#define InitPiranhaPlant smb1_InitPiranhaPlant

void smb1_InitEnemyFrenzy(struct SMB_actor *actor);
#define InitEnemyFrenzy smb1_InitEnemyFrenzy

void smb1_EndFrenzy(struct SMB_actor *actor);
#define EndFrenzy smb1_EndFrenzy

void smb1_InitJumpGPTroopa(struct SMB_actor *actor);
#define InitJumpGPTroopa smb1_InitJumpGPTroopa

void smb1_InitBalPlatform(struct SMB_actor *actor);
#define InitBalPlatform smb1_InitBalPlatform

void smb1_InitDropPlatform(struct SMB_actor *actor);
#define InitDropPlatform smb1_InitDropPlatform

void smb1_InitHoriPlatform(struct SMB_actor *actor);
#define InitHoriPlatform smb1_InitHoriPlatform

void smb1_InitVertPlatform(struct SMB_actor *actor);
#define InitVertPlatform smb1_InitVertPlatform

void smb1_LargeLiftUp(struct SMB_actor *actor);
#define LargeLiftUp smb1_LargeLiftUp

void smb1_LargeLiftDown(struct SMB_actor *actor);
#define LargeLiftDown smb1_LargeLiftDown

void smb1_PlatLiftUp(struct SMB_actor *actor);
#define PlatLiftUp smb1_PlatLiftUp

void smb1_PlatLiftDown(struct SMB_actor *actor);
#define PlatLiftDown smb1_PlatLiftDown

void smb1_PosPlatform(struct SMB_actor *actor, const u8 param_2);
#define PosPlatform smb1_PosPlatform

void smb1_RunEnemyObjectsCore(struct SMB_actor *actor);
#define RunEnemyObjectsCore smb1_RunEnemyObjectsCore

void smb1_RunRetainerObj(struct SMB_actor *actor);
#define RunRetainerObj smb1_RunRetainerObj

void smb1_RunNormalEnemies(struct SMB_actor *actor);
#define RunNormalEnemies smb1_RunNormalEnemies

void smb1_EnemyMovementSubs(struct SMB_actor *actor);
#define EnemyMovementSubs smb1_EnemyMovementSubs

void smb1_RunBowserFlame(struct SMB_actor *actor);
#define RunBowserFlame smb1_RunBowserFlame

void smb1_RunFirebarObj(struct SMB_actor *actor);
#define RunFirebarObj smb1_RunFirebarObj

void smb1_RunSmallPlatform(struct SMB_actor *actor);
#define RunSmallPlatform smb1_RunSmallPlatform

void smb1_RunLargePlatform(struct SMB_actor *actor);
#define RunLargePlatform smb1_RunLargePlatform

void smb1_LargePlatformSubroutines(struct SMB_actor *actor);
#define LargePlatformSubroutines smb1_LargePlatformSubroutines

void smb1_EraseEnemyObject(struct SMB_actor *actor);
#define EraseEnemyObject smb1_EraseEnemyObject

void smb1_MovePodoboo(struct SMB_actor *actor);
#define MovePodoboo smb1_MovePodoboo

void smb1_ProcHammerBro(struct SMB_actor *actor);
#define ProcHammerBro smb1_ProcHammerBro

void smb1_SetHJ(struct SMB_actor *actor, const i8 param_2, const bool param_3);
#define SetHJ smb1_SetHJ

void smb1_MoveHammerBroXDir(struct SMB_actor *actor);
#define MoveHammerBroXDir smb1_MoveHammerBroXDir

void smb1_MoveNormalEnemy(struct SMB_actor *actor);
#define MoveNormalEnemy smb1_MoveNormalEnemy

void smb1_MoveDefeatedEnemy(struct SMB_actor *actor);
#define MoveDefeatedEnemy smb1_MoveDefeatedEnemy

void smb1_MoveJumpingEnemy(struct SMB_actor *actor);
#define MoveJumpingEnemy smb1_MoveJumpingEnemy

void smb1_ProcMoveRedPTroopa(struct SMB_actor *actor);
#define ProcMoveRedPTroopa smb1_ProcMoveRedPTroopa

void smb1_MoveFlyGreenPTroopa(struct SMB_actor *actor);
#define MoveFlyGreenPTroopa smb1_MoveFlyGreenPTroopa

void smb1_XMoveCntr_Platform(const u8 param_1, struct SMB_actor *actor);
#define XMoveCntr_Platform smb1_XMoveCntr_Platform

i8 smb1_MoveWithXMCntrs(struct SMB_actor *actor);
#define MoveWithXMCntrs smb1_MoveWithXMCntrs

void smb1_MoveBloober(struct SMB_actor *actor, const bool param_2);
#define MoveBloober smb1_MoveBloober

void smb1_ProcSwimmingB(struct SMB_actor *actor, const bool param_2);
#define ProcSwimmingB smb1_ProcSwimmingB

void smb1_MoveBulletBill(struct SMB_actor *actor);
#define MoveBulletBill smb1_MoveBulletBill

void smb1_MoveSwimmingCheepCheep(struct SMB_actor *actor);
#define MoveSwimmingCheepCheep smb1_MoveSwimmingCheepCheep

void smb1_ProcFirebar(struct SMB_actor *actor);
#define ProcFirebar smb1_ProcFirebar

void smb1_DrawFirebar_Collision(u8 param_2,u8 param_3,u8 param_4,u8 param_5);
#define DrawFirebar_Collision smb1_DrawFirebar_Collision

void smb1_FirebarCollision(u8 param_3,u8 param_4);
#define FirebarCollision smb1_FirebarCollision

struct_r01r02r03 smb1_GetFirebarPosition(u8 param_1,u8 param_2);
#define GetFirebarPosition smb1_GetFirebarPosition

void smb1_MoveFlyingCheepCheep(struct SMB_actor *actor);
#define MoveFlyingCheepCheep smb1_MoveFlyingCheepCheep

void smb1_MoveLakitu(struct SMB_actor *actor);
#define MoveLakitu smb1_MoveLakitu

i8 smb1_PlayerLakituDiff(struct SMB_actor *actor, const u8 param_2, const u8 param_3, const u8 param_4);
#define PlayerLakituDiff smb1_PlayerLakituDiff

void smb1_BridgeCollapse(void);
#define BridgeCollapse smb1_BridgeCollapse

void smb1_MoveD_Bowser(struct SMB_actor *actor);
#define MoveD_Bowser smb1_MoveD_Bowser

void smb1_RunBowser(struct SMB_actor *actor);
#define RunBowser smb1_RunBowser

void smb1_KillAllEnemies(void);
#define KillAllEnemies smb1_KillAllEnemies

void smb1_BowserGfxHandler(struct SMB_actor *actor);
#define BowserGfxHandler smb1_BowserGfxHandler

u8 smb1_SetFlameTimer(void);
#define SetFlameTimer smb1_SetFlameTimer

void smb1_ProcBowserFlame(struct SMB_actor *actor);
#define ProcBowserFlame smb1_ProcBowserFlame

void smb1_RunFireworks(struct SMB_actor *actor);
#define RunFireworks smb1_RunFireworks

void smb1_RunStarFlagObj(struct SMB_actor *actor);
#define RunStarFlagObj smb1_RunStarFlagObj

void smb1_GameTimerFireworks(struct SMB_actor *actor);
#define GameTimerFireworks smb1_GameTimerFireworks

void smb1_AwardTimerCastle(void);
#define AwardTimerCastle smb1_AwardTimerCastle

void smb1_EndAreaPoints(i32 amount);
#define EndAreaPoints smb1_EndAreaPoints

void smb1_DrawStarFlag(const struct SMB_actor *actor);
#define DrawStarFlag smb1_DrawStarFlag

void smb1_MovePiranhaPlant(struct SMB_actor *actor);
#define MovePiranhaPlant smb1_MovePiranhaPlant

void smb1_BalancePlatform(struct SMB_actor *actor);
#define BalancePlatform smb1_BalancePlatform

void smb1_InitPlatformFall(const struct SMB_actor *actor1, struct SMB_actor *actor2);
#define InitPlatformFall smb1_InitPlatformFall

void smb1_StopPlatforms(struct SMB_actor *actor1, struct SMB_actor *actor2);
#define StopPlatforms smb1_StopPlatforms

void smb1_PlatformFall(struct SMB_actor *actor1, struct SMB_actor *actor2);
#define PlatformFall smb1_PlatformFall

void smb1_YMovingPlatform(struct SMB_actor *actor);
#define YMovingPlatform smb1_YMovingPlatform

void smb1_ChkYPCollision(const struct SMB_actor *actor);
#define ChkYPCollision smb1_ChkYPCollision

void smb1_XMovingPlatform(struct SMB_actor *actor);
#define XMovingPlatform smb1_XMovingPlatform

void smb1_PositionPlayerOnHPlat(const struct SMB_actor *actor, const i8 param_2);
#define PositionPlayerOnHPlat smb1_PositionPlayerOnHPlat

void smb1_DropPlatform(struct SMB_actor *actor);
#define DropPlatform smb1_DropPlatform

void smb1_RightPlatform(struct SMB_actor *actor);
#define RightPlatform smb1_RightPlatform

void smb1_MoveLargeLiftPlat(struct SMB_actor *actor);
#define MoveLargeLiftPlat smb1_MoveLargeLiftPlat

void smb1_MoveSmallPlatform(struct SMB_actor *actor);
#define MoveSmallPlatform smb1_MoveSmallPlatform

void smb1_MoveLiftPlatforms(struct SMB_actor *actor);
#define MoveLiftPlatforms smb1_MoveLiftPlatforms

void smb1_ChkSmallPlatCollision(const struct SMB_actor *actor);
#define ChkSmallPlatCollision smb1_ChkSmallPlatCollision

void smb1_OffscreenBoundsCheck(struct SMB_actor *actor);
#define OffscreenBoundsCheck smb1_OffscreenBoundsCheck

void smb1_FireballEnemyCollision(struct SMB_fireball *fireball);
#define FireballEnemyCollision smb1_FireballEnemyCollision

void smb1_HandleEnemyFBallCol(struct SMB_actor *actor);
#define HandleEnemyFBallCol smb1_HandleEnemyFBallCol

void smb1_ShellOrBlockDefeat(struct SMB_actor *actor);
#define ShellOrBlockDefeat smb1_ShellOrBlockDefeat

void smb1_EnemySmackScore(const u8 param_1, struct SMB_actor *actor);
#define EnemySmackScore smb1_EnemySmackScore

void smb1_PlayerHammerCollision(struct SMB_misc *misc);
#define PlayerHammerCollision smb1_PlayerHammerCollision

void smb1_HandlePowerUpCollision(struct SMB_actor *actor);
#define HandlePowerUpCollision smb1_HandlePowerUpCollision

void smb1_PlayerEnemyCollision(struct SMB_actor *actor);
#define PlayerEnemyCollision smb1_PlayerEnemyCollision

void smb1_InjurePlayer(void);
#define InjurePlayer smb1_InjurePlayer

void smb1_ForceInjury(void);
#define ForceInjury smb1_ForceInjury

bool smb1_EnemyFacePlayer(struct SMB_actor *actor);
#define EnemyFacePlayer smb1_EnemyFacePlayer

void smb1_SetupFloateyNumber(const u8 param_1, struct SMB_actor *actor);
#define SetupFloateyNumber smb1_SetupFloateyNumber

void smb1_EnemiesCollision(struct SMB_actor *actor);
#define EnemiesCollision smb1_EnemiesCollision

void smb1_ProcEnemyCollisions(struct SMB_actor *actor1, struct SMB_actor *actor2);
#define ProcEnemyCollisions smb1_ProcEnemyCollisions

void smb1_EnemyTurnAround(struct SMB_actor *actor);
#define EnemyTurnAround smb1_EnemyTurnAround

void smb1_LargePlatformCollision(struct SMB_actor *actor);
#define LargePlatformCollision smb1_LargePlatformCollision

void smb1_SmallPlatformCollision(struct SMB_actor *actor);
#define SmallPlatformCollision smb1_SmallPlatformCollision

void smb1_ProcLPlatCollisions(const struct SMB_actor *actor1, const u8 param_3, struct SMB_actor *actor2);
#define ProcLPlatCollisions smb1_ProcLPlatCollisions

void smb1_PositionPlayerOnS_Plat(const u8 param_1, const struct SMB_actor *actor);
#define PositionPlayerOnS_Plat smb1_PositionPlayerOnS_Plat

void smb1_PositionPlayerOnVPlat(const struct SMB_actor *actor);
#define PositionPlayerOnVPlat smb1_PositionPlayerOnVPlat

bool smb1_CheckPlayerVertical(void);
#define CheckPlayerVertical smb1_CheckPlayerVertical

void smb1_PlayerBGCollision(void);
#define PlayerBGCollision smb1_PlayerBGCollision

void smb1_ImpedePlayerMove(u8 param_1);
#define ImpedePlayerMove smb1_ImpedePlayerMove

void smb1_EnemyToBGCollisionDet(struct SMB_actor *actor);
#define EnemyToBGCollisionDet smb1_EnemyToBGCollisionDet

void smb1_ChkToStunEnemies(const enum SMB_actor_kind actor_kind, struct SMB_actor *actor);
#define ChkToStunEnemies smb1_ChkToStunEnemies

void smb1_SetStun2(struct SMB_actor *actor);
#define SetStun2 smb1_SetStun2

void smb1_ChkForRedKoopa(struct SMB_actor *actor);
#define ChkForRedKoopa smb1_ChkForRedKoopa

void smb1_DoEnemySideCheck(struct SMB_actor *actor);
#define DoEnemySideCheck smb1_DoEnemySideCheck

void smb1_ChkForBump_HammerBroJ(struct SMB_actor *actor);
#define ChkForBump_HammerBroJ smb1_ChkForBump_HammerBroJ

struct_ncr00 smb1_PlayerEnemyDiff(const struct SMB_actor *actor);
#define PlayerEnemyDiff smb1_PlayerEnemyDiff

void smb1_EnemyLanding(struct SMB_actor *actor);
#define EnemyLanding smb1_EnemyLanding

void smb1_EnemyJump(struct SMB_actor *actor);
#define EnemyJump smb1_EnemyJump

void smb1_HammerBroBGColl(struct SMB_actor *actor);
#define HammerBroBGColl smb1_HammerBroBGColl

void smb1_FireballBGCollision(struct SMB_fireball *fireball);
#define FireballBGCollision smb1_FireballBGCollision

void smb1_GetFireballBoundBox(struct SMB_fireball *fireball);
#define GetFireballBoundBox smb1_GetFireballBoundBox

void smb1_GetMiscBoundBox(struct SMB_misc *misc);
#define GetMiscBoundBox smb1_GetMiscBoundBox

void smb1_GetEnemyBoundBox(struct SMB_actor *actor);
#define GetEnemyBoundBox smb1_GetEnemyBoundBox

void smb1_SmallPlatformBoundBox(struct SMB_actor *actor);
#define SmallPlatformBoundBox smb1_SmallPlatformBoundBox

void smb1_GetMaskedOffScrBits(struct SMB_actor *actor, const u8 param_2, const u8 param_3);
#define GetMaskedOffScrBits smb1_GetMaskedOffScrBits

void smb1_LargePlatformBoundBox(struct SMB_actor *actor);
#define LargePlatformBoundBox smb1_LargePlatformBoundBox

void smb1_SetupEOffsetFBBox(struct SMB_actor *actor);
#define SetupEOffsetFBBox smb1_SetupEOffsetFBBox

void smb1_MoveBoundBoxOffscreen(struct SMB_actor *actor);
#define MoveBoundBoxOffscreen smb1_MoveBoundBoxOffscreen

void smb1_DrawVine(u8 param_1);
#define DrawVine smb1_DrawVine

void smb1_DrawHammer(struct SMB_misc *misc);
#define DrawHammer smb1_DrawHammer

void smb1_FlagpoleGfxHandler(const struct SMB_actor *actor);
#define FlagpoleGfxHandler smb1_FlagpoleGfxHandler

void smb1_DrawLargePlatform(const struct SMB_actor *actor);
#define DrawLargePlatform smb1_DrawLargePlatform

void smb1_JCoinGfxHandler(struct SMB_misc *misc);
#define JCoinGfxHandler smb1_JCoinGfxHandler

void smb1_DrawPowerUp(struct SMB_actor *actor);
#define DrawPowerUp smb1_DrawPowerUp

void smb1_EnemyGfxHandler(struct SMB_actor *actor);
#define EnemyGfxHandler smb1_EnemyGfxHandler

void smb1_SprObjectOffscrChk(struct SMB_actor *actor);
#define SprObjectOffscrChk smb1_SprObjectOffscrChk

void smb1_DrawBlock(const struct SMB_block *block);
#define DrawBlock smb1_DrawBlock

void smb1_DrawBrickChunks(const struct SMB_block *block);
#define DrawBrickChunks smb1_DrawBrickChunks

void smb1_DrawExplosion_Fireball(struct SMB_fireball *fireball);
#define DrawExplosion_Fireball smb1_DrawExplosion_Fireball

void smb1_DrawExplosion_Fireworks(u8 param_1,u8 param_2);
#define DrawExplosion_Fireworks smb1_DrawExplosion_Fireworks

void smb1_DrawSmallPlatform(const struct SMB_actor *actor);
#define DrawSmallPlatform smb1_DrawSmallPlatform

void smb1_DrawBubble(const struct SMB_bubble *bubble);
#define DrawBubble smb1_DrawBubble

void smb1_PlayerGfxHandler(void);
#define PlayerGfxHandler smb1_PlayerGfxHandler

void smb1_DrawPlayer_Intermediate(void);
#define DrawPlayer_Intermediate smb1_DrawPlayer_Intermediate

void smb1_RelativePlayerPosition(void);
#define RelativePlayerPosition smb1_RelativePlayerPosition

void smb1_RelativeBubblePosition(const struct SMB_bubble *bubble);
#define RelativeBubblePosition smb1_RelativeBubblePosition

void smb1_RelativeFireballPosition(const struct SMB_fireball *fireball);
#define RelativeFireballPosition smb1_RelativeFireballPosition

void smb1_RelativeMiscPosition(const struct SMB_misc *misc);
#define RelativeMiscPosition smb1_RelativeMiscPosition

void smb1_RelativeEnemyPosition(const struct SMB_actor *actor);
#define RelativeEnemyPosition smb1_RelativeEnemyPosition

void smb1_RelativeBlockPosition(const struct SMB_block *block);
#define RelativeBlockPosition smb1_RelativeBlockPosition

void smb1_GetPlayerOffscreenBits(void);
#define GetPlayerOffscreenBits smb1_GetPlayerOffscreenBits

void smb1_GetFireballOffscreenBits(const struct SMB_fireball *fireball);
#define GetFireballOffscreenBits smb1_GetFireballOffscreenBits

void smb1_GetBubbleOffscreenBits(const struct SMB_bubble *bubble);
#define GetBubbleOffscreenBits smb1_GetBubbleOffscreenBits

void smb1_GetMiscOffscreenBits(const struct SMB_misc *misc);
#define GetMiscOffscreenBits smb1_GetMiscOffscreenBits

void smb1_GetEnemyOffscreenBits(const struct SMB_actor *actor);
#define GetEnemyOffscreenBits smb1_GetEnemyOffscreenBits

void smb1_GetBlockOffscreenBits(const struct SMB_block *block);
#define GetBlockOffscreenBits smb1_GetBlockOffscreenBits

u8 smb1_GetXOffscreenBits(u16 param_1);
#define GetXOffscreenBits smb1_GetXOffscreenBits

u8 smb1_GetYOffscreenBits(u16 param_1);
#define GetYOffscreenBits smb1_GetYOffscreenBits


// area

void smb1_AreaParserTaskHandler(void);
#define AreaParserTaskHandler smb1_AreaParserTaskHandler

void smb1_AreaParserTaskHandler_all(void);
#define AreaParserTaskHandler_all smb1_AreaParserTaskHandler_all

void smb1_LoadAreaPointer(void);
#define LoadAreaPointer smb1_LoadAreaPointer

void smb1_GetAreaDataAddrs(void);
#define GetAreaDataAddrs smb1_GetAreaDataAddrs


// sound

void smb1_SoundEngine(void);
#define SoundEngine smb1_SoundEngine

void smb1_Square2SfxHandler(void);
#define Square2SfxHandler smb1_Square2SfxHandler


// from smb2j

bool smb2j_load_file(struct SMB_state *state, int file_id);

void smb1_AlternateSoundEngine(void);
#define AlternateSoundEngine smb1_AlternateSoundEngine

void smb1_LoadFiles(const u8 file_list_number);
#define LoadFiles smb1_LoadFiles

static const u8* smb1_vram_buffer(u8 addr_ctrl, u16 *length);
#define vram_buffer smb1_vram_buffer

void smb1_jumptable_VictoryModeSubroutines_forW8(const u8 param_1);
#define jumptable_VictoryModeSubroutines_forW8 smb1_jumptable_VictoryModeSubroutines_forW8

void smb1_EndCastleAward(void);
#define EndCastleAward smb1_EndCastleAward

void smb1_PoisonMushBlock(const struct SMB_block *block);
#define PoisonMushBlock smb1_PoisonMushBlock

void smb1_SetBounce(const struct SMB_actor *actor);
#define SetBounce smb1_SetBounce

void smb1_HardWorldsCheckpoint(void);
#define HardWorldsCheckpoint smb1_HardWorldsCheckpoint

void smb1_AttractModeDiskRoutines(void);
#define AttractModeDiskRoutines smb1_AttractModeDiskRoutines

void smb1_GameModeDiskRoutines(void);
#define GameModeDiskRoutines smb1_GameModeDiskRoutines

void smb1_VictoryModeDiskRoutines(void);
#define VictoryModeDiskRoutines smb1_VictoryModeDiskRoutines

void smb1_DiskScreen(void);
#define DiskScreen smb1_DiskScreen

void smb1_GameOverMenu(void);
#define GameOverMenu smb1_GameOverMenu

void smb1_LoadPhysicsData(void);
#define LoadPhysicsData smb1_LoadPhysicsData

void smb1_LoadMarioPhysics(void);
#define LoadMarioPhysics smb1_LoadMarioPhysics

void smb1_PatchPlayerNamePal(void);
#define PatchPlayerNamePal smb1_PatchPlayerNamePal

void smb1_MoveUpsideDownPiranhaP(struct SMB_actor *actor);
#define MoveUpsideDownPiranhaP smb1_MoveUpsideDownPiranhaP

void smb1_BlowPlayerAround(void);
#define BlowPlayerAround smb1_BlowPlayerAround

void smb1_SimulateWind(void);
#define SimulateWind smb1_SimulateWind

void smb1_ScreenSubsForFinalRoom(void);
#define ScreenSubsForFinalRoom smb1_ScreenSubsForFinalRoom

void smb1_PrintVictoryMsgsForWorld8(void);
#define PrintVictoryMsgsForWorld8 smb1_PrintVictoryMsgsForWorld8

void smb1_EraseEndingCounters(void);
#define EraseEndingCounters smb1_EraseEndingCounters

void smb1_AwardExtraLives(void);
#define AwardExtraLives smb1_AwardExtraLives

void smb1_FadeToBlue(void);
#define FadeToBlue smb1_FadeToBlue

void smb1_EraseLivesLines(void);
#define EraseLivesLines smb1_EraseLivesLines

void smb1_RunMushroomRetainers(void);
#define RunMushroomRetainers smb1_RunMushroomRetainers

void smb1_BackToNormal(void);
#define BackToNormal smb1_BackToNormal

void smb1_EndingDiskRoutines(void);
#define EndingDiskRoutines smb1_EndingDiskRoutines

void smb1_MushroomRetainersForW8(void);
#define MushroomRetainersForW8 smb1_MushroomRetainersForW8

void smb1_WriteNameToVictoryMsg(void);
#define WriteNameToVictoryMsg smb1_WriteNameToVictoryMsg


#endif
