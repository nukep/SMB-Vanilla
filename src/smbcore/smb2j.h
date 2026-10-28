#ifndef SMBCORE_SMB2J_H
#define SMBCORE_SMB2J_H

#include "structs.h"
#include "vars.h"

bool smb2j_load_file(struct SMB_state *state, int file_id);

struct_ayz smb2j_LoadFiles(void);
#define LoadFiles smb2j_LoadFiles

void smb2j_ScrollScreen(u8 scroll_amount);
#define ScrollScreen smb2j_ScrollScreen

void smb2j_UpdateGamesBeaten(void);
#define UpdateGamesBeaten smb2j_UpdateGamesBeaten

void smb2j_Reset(void);
#define Reset smb2j_Reset

void smb2j_NMI(void);
#define NMI smb2j_NMI

void smb2j_set_world_and_level(u8 world, u8 level);
#define set_world_and_level smb2j_set_world_and_level

void smb2j_InitializeMemory_boot(bool warm);
#define InitializeMemory_boot smb2j_InitializeMemory_boot

void smb2j_dectimers(void);
#define dectimers smb2j_dectimers

void smb2j_update_screen(const u8 *buf, const u16 buf_length);
#define update_screen smb2j_update_screen

void smb2j_ReadJoypads(void);
#define ReadJoypads smb2j_ReadJoypads

void smb2j_ReadPortBits(u8 joynum);
#define ReadPortBits smb2j_ReadPortBits

void smb2j_update_prng(u8 *prng);
#define update_prng smb2j_update_prng

void smb2j_jumptable_VictoryModeSubroutines_forW8(u8 param_1);
#define jumptable_VictoryModeSubroutines_forW8 smb2j_jumptable_VictoryModeSubroutines_forW8

void smb2j_PauseRoutine(void);
#define PauseRoutine smb2j_PauseRoutine

void smb2j_SpriteShuffler(void);
#define SpriteShuffler smb2j_SpriteShuffler

void smb2j_OperModeExecutionTree(void);
#define OperModeExecutionTree smb2j_OperModeExecutionTree

void smb2j_MoveAllSpritesOffscreen(void);
#define MoveAllSpritesOffscreen smb2j_MoveAllSpritesOffscreen

void smb2j_MoveSpritesOffscreen(void);
#define MoveSpritesOffscreen smb2j_MoveSpritesOffscreen

void smb2j_VictoryMode(void);
#define VictoryMode smb2j_VictoryMode

void smb2j_VictoryModeSubroutines(void);
#define VictoryModeSubroutines smb2j_VictoryModeSubroutines

void smb2j_SetupVictoryMode(void);
#define SetupVictoryMode smb2j_SetupVictoryMode

void smb2j_PlayerVictoryWalk(void);
#define PlayerVictoryWalk smb2j_PlayerVictoryWalk

void smb2j_PrintVictoryMessages(void);
#define PrintVictoryMessages smb2j_PrintVictoryMessages

void smb2j_EndCastleAward(void);
#define EndCastleAward smb2j_EndCastleAward

void smb2j_PlayerEndWorld(void);
#define PlayerEndWorld smb2j_PlayerEndWorld

void smb2j_FloateyNumbersRoutine(struct SMB_actor *actor);
#define FloateyNumbersRoutine smb2j_FloateyNumbersRoutine

void smb2j_ScreenRoutines(void);
#define ScreenRoutines smb2j_ScreenRoutines

void smb2j_InitScreen(void);
#define InitScreen smb2j_InitScreen

void smb2j_SetupIntermediate(void);
#define SetupIntermediate smb2j_SetupIntermediate

void smb2j_GetAreaPalette(void);
#define GetAreaPalette smb2j_GetAreaPalette

void smb2j_GetBackgroundColor(void);
#define GetBackgroundColor smb2j_GetBackgroundColor

void smb2j_GetPlayerColors(void);
#define GetPlayerColors smb2j_GetPlayerColors

void smb2j_WriteBottomStatusLine(void);
#define WriteBottomStatusLine smb2j_WriteBottomStatusLine

void smb2j_DisplayIntermediate(void);
#define DisplayIntermediate smb2j_DisplayIntermediate

void smb2j_WriteGameText(u8 param_1);
#define WriteGameText smb2j_WriteGameText

void smb2j_ColorRotation(void);
#define ColorRotation smb2j_ColorRotation

void smb2j_RemoveCoin_Axe(u16 mt_x, u16 mt_y);
#define RemoveCoin_Axe smb2j_RemoveCoin_Axe

void smb2j_InitializeNameTables(void);
#define InitializeNameTables smb2j_InitializeNameTables

void smb2j_UpdateTopScore(void);
#define UpdateTopScore smb2j_UpdateTopScore

void smb2j_InitializeArea(void);
#define InitializeArea smb2j_InitializeArea

void smb2j_SecondaryGameSetup(void);
#define SecondaryGameSetup smb2j_SecondaryGameSetup

void smb2j_GetAreaMusic(void);
#define GetAreaMusic smb2j_GetAreaMusic

void smb2j_Entrance_GameTimerSetup(void);
#define Entrance_GameTimerSetup smb2j_Entrance_GameTimerSetup

void smb2j_PlayerLoseLife(void);
#define PlayerLoseLife smb2j_PlayerLoseLife

void smb2j_GameOverMode(void);
#define GameOverMode smb2j_GameOverMode

void smb2j_SetupGameOver(void);
#define SetupGameOver smb2j_SetupGameOver

void smb2j_RunGameOver(void);
#define RunGameOver smb2j_RunGameOver

void smb2j_TerminateGame(void);
#define TerminateGame smb2j_TerminateGame

void smb2j_ContinueGame(void);
#define ContinueGame smb2j_ContinueGame

void smb2j_KillEnemies(const enum SMB_actor_id actor_id);
#define KillEnemies smb2j_KillEnemies

void smb2j_GameMode(void);
#define GameMode smb2j_GameMode

void smb2j_GameCoreRoutine(void);
#define GameCoreRoutine smb2j_GameCoreRoutine

void smb2j_UpdScrollVar(void);
#define UpdScrollVar smb2j_UpdScrollVar

void smb2j_ScrollHandler(void);
#define ScrollHandler smb2j_ScrollHandler

void smb2j_ChkPOffscr(void);
#define ChkPOffscr smb2j_ChkPOffscr

void smb2j_GetScreenPosition(void);
#define GetScreenPosition smb2j_GetScreenPosition

void smb2j_GameRoutines(void);
#define GameRoutines smb2j_GameRoutines

void smb2j_PlayerEntrance(void);
#define PlayerEntrance smb2j_PlayerEntrance

void smb2j_AutoControlPlayer(u8 param_1);
#define AutoControlPlayer smb2j_AutoControlPlayer

void smb2j_PlayerCtrlRoutine(void);
#define PlayerCtrlRoutine smb2j_PlayerCtrlRoutine

void smb2j_Vine_AutoClimb(void);
#define Vine_AutoClimb smb2j_Vine_AutoClimb

void smb2j_VerticalPipeEntry(void);
#define VerticalPipeEntry smb2j_VerticalPipeEntry

void smb2j_SideExitPipeEntry(void);
#define SideExitPipeEntry smb2j_SideExitPipeEntry

u8 smb2j_ChgAreaMode(void);
#define ChgAreaMode smb2j_ChgAreaMode

void smb2j_EnterSidePipe(void);
#define EnterSidePipe smb2j_EnterSidePipe

void smb2j_PlayerChangeSize(void);
#define PlayerChangeSize smb2j_PlayerChangeSize

void smb2j_PlayerInjuryBlink(void);
#define PlayerInjuryBlink smb2j_PlayerInjuryBlink

void smb2j_InitChangeSize(void);
#define InitChangeSize smb2j_InitChangeSize

void smb2j_PlayerDeath(void);
#define PlayerDeath smb2j_PlayerDeath

void smb2j_DonePlayerTask(void);
#define DonePlayerTask smb2j_DonePlayerTask

void smb2j_PlayerFireFlower(void);
#define PlayerFireFlower smb2j_PlayerFireFlower

void smb2j_CyclePlayerPalette(u8 param_1);
#define CyclePlayerPalette smb2j_CyclePlayerPalette

void smb2j_FlagpoleSlide(void);
#define FlagpoleSlide smb2j_FlagpoleSlide

void smb2j_PlayerEndLevel(void);
#define PlayerEndLevel smb2j_PlayerEndLevel

void smb2j_NextArea(void);
#define NextArea smb2j_NextArea

void smb2j_PlayerMovementSubs(void);
#define PlayerMovementSubs smb2j_PlayerMovementSubs

void smb2j_OnGroundStateSub(void);
#define OnGroundStateSub smb2j_OnGroundStateSub

void smb2j_FallingSub(void);
#define FallingSub smb2j_FallingSub

void smb2j_JumpSwimSub(void);
#define JumpSwimSub smb2j_JumpSwimSub

void smb2j_LRAir(void);
#define LRAir smb2j_LRAir

void smb2j_ClimbingSub(void);
#define ClimbingSub smb2j_ClimbingSub

void smb2j_PlayerPhysicsSub(void);
#define PlayerPhysicsSub smb2j_PlayerPhysicsSub

void smb2j_GetPlayerAnimSpeed(void);
#define GetPlayerAnimSpeed smb2j_GetPlayerAnimSpeed

void smb2j_ImposeFriction(u8 param_1);
#define ImposeFriction smb2j_ImposeFriction

void smb2j_ProcFireball_Bubble(void);
#define ProcFireball_Bubble smb2j_ProcFireball_Bubble

void smb2j_FireballObjCore(struct SMB_fireball *fireball);
#define FireballObjCore smb2j_FireballObjCore

void smb2j_BubbleCheck(struct SMB_bubble *bubble, const bool random);
#define BubbleCheck smb2j_BubbleCheck

void smb2j_SetupBubble_buggy(u8 param_1,u8 param_2);
#define SetupBubble_buggy smb2j_SetupBubble_buggy

void smb2j_RunGameTimer(void);
#define RunGameTimer smb2j_RunGameTimer

void smb2j_WarpZoneObject(struct SMB_actor *actor);
#define WarpZoneObject smb2j_WarpZoneObject

void smb2j_ProcessWhirlpools(void);
#define ProcessWhirlpools smb2j_ProcessWhirlpools

void smb2j_FlagpoleRoutine(void);
#define FlagpoleRoutine smb2j_FlagpoleRoutine

void smb2j_JumpspringHandler(struct SMB_actor *actor);
#define JumpspringHandler smb2j_JumpspringHandler

void smb2j_Setup_Vine(struct SMB_actor *actor, const struct SMB_block *block);
#define Setup_Vine smb2j_Setup_Vine

void smb2j_VineObjectHandler(struct SMB_actor *actor);
#define VineObjectHandler smb2j_VineObjectHandler

void smb2j_ProcessCannons(void);
#define ProcessCannons smb2j_ProcessCannons

void smb2j_BulletBillHandler(struct SMB_actor *actor);
#define BulletBillHandler smb2j_BulletBillHandler

bool smb2j_SpawnHammerObj(const struct SMB_actor *actor);
#define SpawnHammerObj smb2j_SpawnHammerObj

void smb2j_CoinBlock(const struct SMB_block *block);
#define CoinBlock smb2j_CoinBlock

void smb2j_MiscObjectsCore(void);
#define MiscObjectsCore smb2j_MiscObjectsCore

void smb2j_GiveOneCoin(void);
#define GiveOneCoin smb2j_GiveOneCoin

void smb2j_AddToScore(i32 amount);
#define AddToScore smb2j_AddToScore

void smb2j_WriteScoreAndCoinTally(void);
#define WriteScoreAndCoinTally smb2j_WriteScoreAndCoinTally

void smb2j_SetupPowerUp(const struct SMB_block *block);
#define SetupPowerUp smb2j_SetupPowerUp

void smb2j_PwrUpJmp(void);
#define PwrUpJmp smb2j_PwrUpJmp

void smb2j_PowerUpObjHandler(struct SMB_actor *actor);
#define PowerUpObjHandler smb2j_PowerUpObjHandler

void smb2j_PlayerHeadCollision(const u16 mt_x, const u16 mt_y);
#define PlayerHeadCollision smb2j_PlayerHeadCollision

void smb2j_BumpBlock(const u16 mt_x, const u16 mt_y, const enum SMB_metatile mt);
#define BumpBlock smb2j_BumpBlock

void smb2j_MushFlowerBlock(const struct SMB_block *block);
#define MushFlowerBlock smb2j_MushFlowerBlock

void smb2j_StarBlock(const struct SMB_block *block);
#define StarBlock smb2j_StarBlock

void smb2j_PoisonMushBlock(const struct SMB_block *block);
#define PoisonMushBlock smb2j_PoisonMushBlock

void smb2j_ExtraLifeMushBlock(const struct SMB_block *block);
#define ExtraLifeMushBlock smb2j_ExtraLifeMushBlock

void smb2j_VineBlock(void);
#define VineBlock smb2j_VineBlock

void smb2j_BrickShatter(u16 mt_x, u16 mt_y);
#define BrickShatter smb2j_BrickShatter

struct SMB_block* smb2j_CheckTopOfBlock(const u16 mt_x, const u16 mt_y);
#define CheckTopOfBlock smb2j_CheckTopOfBlock

void smb2j_SpawnBrickChunks(struct SMB_block *block);
#define SpawnBrickChunks smb2j_SpawnBrickChunks

void smb2j_BlockObjectsCore(struct SMB_block *block);
#define BlockObjectsCore smb2j_BlockObjectsCore

void smb2j_BlockObjMT_Updater(void);
#define BlockObjMT_Updater smb2j_BlockObjMT_Updater

i8 smb2j_MoveEnemyHorizontally(struct SMB_actor *actor);
#define MoveEnemyHorizontally smb2j_MoveEnemyHorizontally

i8 smb2j_MovePlayerHorizontally(void);
#define MovePlayerHorizontally smb2j_MovePlayerHorizontally

void smb2j_MovePlayerVertically(void);
#define MovePlayerVertically smb2j_MovePlayerVertically

void smb2j_MoveD_EnemyVertically(struct SMB_actor *actor);
#define MoveD_EnemyVertically smb2j_MoveD_EnemyVertically

void smb2j_MoveEnemySlowVert(struct SMB_actor *actor);
#define MoveEnemySlowVert smb2j_MoveEnemySlowVert

void smb2j_MoveJ_EnemyVertically(struct SMB_actor *actor);
#define MoveJ_EnemyVertically smb2j_MoveJ_EnemyVertically

void smb2j_MovePlatformDown(struct SMB_actor *actor);
#define MovePlatformDown smb2j_MovePlatformDown

void smb2j_MovePlatformUp(struct SMB_actor *actor);
#define MovePlatformUp smb2j_MovePlatformUp

void smb2j_EnemiesAndLoopsCore(struct SMB_actor *actor);
#define EnemiesAndLoopsCore smb2j_EnemiesAndLoopsCore

void smb2j_ExecGameLoopback(u8 param_1);
#define ExecGameLoopback smb2j_ExecGameLoopback

void smb2j_ProcLoopCommand(struct SMB_actor *actor);
#define ProcLoopCommand smb2j_ProcLoopCommand

void smb2j_CheckThreeBytes(void);
#define CheckThreeBytes smb2j_CheckThreeBytes

void smb2j_CheckpointEnemyID(struct SMB_actor *actor);
#define CheckpointEnemyID smb2j_CheckpointEnemyID

void smb2j_InitGoomba(struct SMB_actor *actor);
#define InitGoomba smb2j_InitGoomba

void smb2j_InitPodoboo(struct SMB_actor *actor);
#define InitPodoboo smb2j_InitPodoboo

void smb2j_InitRetainerObj(struct SMB_actor *actor);
#define InitRetainerObj smb2j_InitRetainerObj

void smb2j_InitNormalEnemy(struct SMB_actor *actor);
#define InitNormalEnemy smb2j_InitNormalEnemy

void smb2j_InitRedKoopa(struct SMB_actor *actor);
#define InitRedKoopa smb2j_InitRedKoopa

void smb2j_InitHammerBro(struct SMB_actor *actor);
#define InitHammerBro smb2j_InitHammerBro

void smb2j_InitHorizFlySwimEnemy(struct SMB_actor *actor);
#define InitHorizFlySwimEnemy smb2j_InitHorizFlySwimEnemy

void smb2j_InitBloober(struct SMB_actor *actor);
#define InitBloober smb2j_InitBloober

void smb2j_SmallBBox(struct SMB_actor *actor);
#define SmallBBox smb2j_SmallBBox

void smb2j_InitRedPTroopa(struct SMB_actor *actor);
#define InitRedPTroopa smb2j_InitRedPTroopa

void smb2j_InitBulletBill(struct SMB_actor *actor);
#define InitBulletBill smb2j_InitBulletBill

void smb2j_InitCheepCheep(struct SMB_actor *actor);
#define InitCheepCheep smb2j_InitCheepCheep

void smb2j_InitLakitu(struct SMB_actor *actor);
#define InitLakitu smb2j_InitLakitu

void smb2j_SetupLakitu(struct SMB_actor *actor);
#define SetupLakitu smb2j_SetupLakitu

void smb2j_LakituAndSpinyHandler(struct SMB_actor *actor);
#define LakituAndSpinyHandler smb2j_LakituAndSpinyHandler

void smb2j_InitLongFirebar(struct SMB_actor *actor);
#define InitLongFirebar smb2j_InitLongFirebar

void smb2j_InitShortFirebar(struct SMB_actor *actor);
#define InitShortFirebar smb2j_InitShortFirebar

void smb2j_InitFlyingCheepCheep(struct SMB_actor *actor);
#define InitFlyingCheepCheep smb2j_InitFlyingCheepCheep

void smb2j_InitBowser(struct SMB_actor *actor);
#define InitBowser smb2j_InitBowser

void smb2j_InitBowserFlame(struct SMB_actor *actor);
#define InitBowserFlame smb2j_InitBowserFlame

void smb2j_PutAtRightExtent(const u8 param_1, struct SMB_actor *actor);
#define PutAtRightExtent smb2j_PutAtRightExtent

void smb2j_InitFireworks(struct SMB_actor *actor);
#define InitFireworks smb2j_InitFireworks

void smb2j_BulletBillCheepCheep(struct SMB_actor *actor);
#define BulletBillCheepCheep smb2j_BulletBillCheepCheep

void smb2j_HandleGroupEnemies(u8 param_1);
#define HandleGroupEnemies smb2j_HandleGroupEnemies

void smb2j_InitPiranhaPlant(struct SMB_actor *actor);
#define InitPiranhaPlant smb2j_InitPiranhaPlant

void smb2j_InitEnemyFrenzy(struct SMB_actor *actor);
#define InitEnemyFrenzy smb2j_InitEnemyFrenzy

void smb2j_EndFrenzy(struct SMB_actor *actor);
#define EndFrenzy smb2j_EndFrenzy

void smb2j_InitJumpGPTroopa(struct SMB_actor *actor);
#define InitJumpGPTroopa smb2j_InitJumpGPTroopa

void smb2j_InitBalPlatform(struct SMB_actor *actor);
#define InitBalPlatform smb2j_InitBalPlatform

void smb2j_InitDropPlatform(struct SMB_actor *actor);
#define InitDropPlatform smb2j_InitDropPlatform

void smb2j_InitHoriPlatform(struct SMB_actor *actor);
#define InitHoriPlatform smb2j_InitHoriPlatform

void smb2j_InitVertPlatform(struct SMB_actor *actor);
#define InitVertPlatform smb2j_InitVertPlatform

void smb2j_LargeLiftUp(struct SMB_actor *actor);
#define LargeLiftUp smb2j_LargeLiftUp

void smb2j_LargeLiftDown(struct SMB_actor *actor);
#define LargeLiftDown smb2j_LargeLiftDown

void smb2j_PlatLiftUp(struct SMB_actor *actor);
#define PlatLiftUp smb2j_PlatLiftUp

void smb2j_PlatLiftDown(struct SMB_actor *actor);
#define PlatLiftDown smb2j_PlatLiftDown

void smb2j_PosPlatform(struct SMB_actor *actor, const u8 param_2);
#define PosPlatform smb2j_PosPlatform

void smb2j_RunEnemyObjectsCore(struct SMB_actor *actor);
#define RunEnemyObjectsCore smb2j_RunEnemyObjectsCore

void smb2j_RunRetainerObj(struct SMB_actor *actor);
#define RunRetainerObj smb2j_RunRetainerObj

void smb2j_RunNormalEnemies(struct SMB_actor *actor);
#define RunNormalEnemies smb2j_RunNormalEnemies

void smb2j_EnemyMovementSubs(struct SMB_actor *actor);
#define EnemyMovementSubs smb2j_EnemyMovementSubs

void smb2j_RunBowserFlame(struct SMB_actor *actor);
#define RunBowserFlame smb2j_RunBowserFlame

void smb2j_RunFirebarObj(struct SMB_actor *actor);
#define RunFirebarObj smb2j_RunFirebarObj

void smb2j_RunSmallPlatform(struct SMB_actor *actor);
#define RunSmallPlatform smb2j_RunSmallPlatform

void smb2j_RunLargePlatform(struct SMB_actor *actor);
#define RunLargePlatform smb2j_RunLargePlatform

void smb2j_LargePlatformSubroutines(struct SMB_actor *actor);
#define LargePlatformSubroutines smb2j_LargePlatformSubroutines

void smb2j_EraseEnemyObject(struct SMB_actor *actor);
#define EraseEnemyObject smb2j_EraseEnemyObject

void smb2j_MovePodoboo(struct SMB_actor *actor);
#define MovePodoboo smb2j_MovePodoboo

void smb2j_ProcHammerBro(struct SMB_actor *actor);
#define ProcHammerBro smb2j_ProcHammerBro

void smb2j_SetHJ(struct SMB_actor *actor, const i8 param_2, const bool param_3);
#define SetHJ smb2j_SetHJ

void smb2j_MoveHammerBroXDir(struct SMB_actor *actor);
#define MoveHammerBroXDir smb2j_MoveHammerBroXDir

void smb2j_MoveNormalEnemy(struct SMB_actor *actor);
#define MoveNormalEnemy smb2j_MoveNormalEnemy

void smb2j_MoveDefeatedEnemy(struct SMB_actor *actor);
#define MoveDefeatedEnemy smb2j_MoveDefeatedEnemy

void smb2j_MoveJumpingEnemy(struct SMB_actor *actor);
#define MoveJumpingEnemy smb2j_MoveJumpingEnemy

void smb2j_ProcMoveRedPTroopa(struct SMB_actor *actor);
#define ProcMoveRedPTroopa smb2j_ProcMoveRedPTroopa

void smb2j_MoveFlyGreenPTroopa(struct SMB_actor *actor);
#define MoveFlyGreenPTroopa smb2j_MoveFlyGreenPTroopa

void smb2j_XMoveCntr_Platform(const u8 param_1, struct SMB_actor *actor);
#define XMoveCntr_Platform smb2j_XMoveCntr_Platform

i8 smb2j_MoveWithXMCntrs(struct SMB_actor *actor);
#define MoveWithXMCntrs smb2j_MoveWithXMCntrs

void smb2j_MoveBloober(struct SMB_actor *actor, const bool param_2);
#define MoveBloober smb2j_MoveBloober

void smb2j_ProcSwimmingB(struct SMB_actor *actor, const bool param_2);
#define ProcSwimmingB smb2j_ProcSwimmingB

void smb2j_MoveBulletBill(struct SMB_actor *actor);
#define MoveBulletBill smb2j_MoveBulletBill

void smb2j_MoveSwimmingCheepCheep(struct SMB_actor *actor);
#define MoveSwimmingCheepCheep smb2j_MoveSwimmingCheepCheep

void smb2j_ProcFirebar(struct SMB_actor *actor);
#define ProcFirebar smb2j_ProcFirebar

u8 smb2j_DrawFirebar_Collision(u8 param_2,u8 param_3,u8 param_4,u8 param_5);
#define DrawFirebar_Collision smb2j_DrawFirebar_Collision

u8 smb2j_FirebarCollision(u8 param_1,u8 param_3,u8 param_4);
#define FirebarCollision smb2j_FirebarCollision

struct_r01r02r03 smb2j_GetFirebarPosition(u8 param_1,u8 param_2);
#define GetFirebarPosition smb2j_GetFirebarPosition

void smb2j_MoveFlyingCheepCheep(struct SMB_actor *actor);
#define MoveFlyingCheepCheep smb2j_MoveFlyingCheepCheep

void smb2j_MoveLakitu(struct SMB_actor *actor);
#define MoveLakitu smb2j_MoveLakitu

i8 smb2j_PlayerLakituDiff(struct SMB_actor *actor, const u8 param_2, const u8 param_3, const u8 param_4);
#define PlayerLakituDiff smb2j_PlayerLakituDiff

void smb2j_BridgeCollapse(void);
#define BridgeCollapse smb2j_BridgeCollapse

void smb2j_MoveD_Bowser(struct SMB_actor *actor);
#define MoveD_Bowser smb2j_MoveD_Bowser

void smb2j_RunBowser(struct SMB_actor *actor);
#define RunBowser smb2j_RunBowser

void smb2j_KillAllEnemies(void);
#define KillAllEnemies smb2j_KillAllEnemies

void smb2j_BowserGfxHandler(struct SMB_actor *actor);
#define BowserGfxHandler smb2j_BowserGfxHandler

u8 smb2j_SetFlameTimer(void);
#define SetFlameTimer smb2j_SetFlameTimer

void smb2j_ProcBowserFlame(struct SMB_actor *actor);
#define ProcBowserFlame smb2j_ProcBowserFlame

void smb2j_RunFireworks(struct SMB_actor *actor);
#define RunFireworks smb2j_RunFireworks

void smb2j_RunStarFlagObj(struct SMB_actor *actor);
#define RunStarFlagObj smb2j_RunStarFlagObj

void smb2j_GameTimerFireworks(struct SMB_actor *actor);
#define GameTimerFireworks smb2j_GameTimerFireworks

void smb2j_AwardTimerCastle(void);
#define AwardTimerCastle smb2j_AwardTimerCastle

void smb2j_EndAreaPoints(i32 amount);
#define EndAreaPoints smb2j_EndAreaPoints

void smb2j_DrawStarFlag(const struct SMB_actor *actor);
#define DrawStarFlag smb2j_DrawStarFlag

void smb2j_MovePiranhaPlant(struct SMB_actor *actor);
#define MovePiranhaPlant smb2j_MovePiranhaPlant

void smb2j_BalancePlatform(struct SMB_actor *actor);
#define BalancePlatform smb2j_BalancePlatform

void smb2j_InitPlatformFall(const struct SMB_actor *actor1, struct SMB_actor *actor2);
#define InitPlatformFall smb2j_InitPlatformFall

void smb2j_StopPlatforms(struct SMB_actor *actor1, struct SMB_actor *actor2);
#define StopPlatforms smb2j_StopPlatforms

void smb2j_PlatformFall(struct SMB_actor *actor1, struct SMB_actor *actor2);
#define PlatformFall smb2j_PlatformFall

void smb2j_YMovingPlatform(struct SMB_actor *actor);
#define YMovingPlatform smb2j_YMovingPlatform

void smb2j_ChkYPCollision(const struct SMB_actor *actor);
#define ChkYPCollision smb2j_ChkYPCollision

void smb2j_XMovingPlatform(struct SMB_actor *actor);
#define XMovingPlatform smb2j_XMovingPlatform

void smb2j_PositionPlayerOnHPlat(const struct SMB_actor *actor, const i8 param_2);
#define PositionPlayerOnHPlat smb2j_PositionPlayerOnHPlat

void smb2j_DropPlatform(struct SMB_actor *actor);
#define DropPlatform smb2j_DropPlatform

void smb2j_RightPlatform(struct SMB_actor *actor);
#define RightPlatform smb2j_RightPlatform

void smb2j_MoveLargeLiftPlat(struct SMB_actor *actor);
#define MoveLargeLiftPlat smb2j_MoveLargeLiftPlat

void smb2j_MoveSmallPlatform(struct SMB_actor *actor);
#define MoveSmallPlatform smb2j_MoveSmallPlatform

void smb2j_MoveLiftPlatforms(struct SMB_actor *actor);
#define MoveLiftPlatforms smb2j_MoveLiftPlatforms

void smb2j_ChkSmallPlatCollision(const struct SMB_actor *actor);
#define ChkSmallPlatCollision smb2j_ChkSmallPlatCollision

void smb2j_OffscreenBoundsCheck(struct SMB_actor *actor);
#define OffscreenBoundsCheck smb2j_OffscreenBoundsCheck

void smb2j_FireballEnemyCollision(struct SMB_fireball *fireball);
#define FireballEnemyCollision smb2j_FireballEnemyCollision

void smb2j_HandleEnemyFBallCol(struct SMB_actor *actor);
#define HandleEnemyFBallCol smb2j_HandleEnemyFBallCol

void smb2j_ShellOrBlockDefeat(struct SMB_actor *actor);
#define ShellOrBlockDefeat smb2j_ShellOrBlockDefeat

void smb2j_EnemySmackScore(const u8 param_1, struct SMB_actor *actor);
#define EnemySmackScore smb2j_EnemySmackScore

void smb2j_PlayerHammerCollision(struct SMB_misc *misc);
#define PlayerHammerCollision smb2j_PlayerHammerCollision

void smb2j_HandlePowerUpCollision(struct SMB_actor *actor);
#define HandlePowerUpCollision smb2j_HandlePowerUpCollision

void smb2j_PlayerEnemyCollision(struct SMB_actor *actor);
#define PlayerEnemyCollision smb2j_PlayerEnemyCollision

void smb2j_InjurePlayer(void);
#define InjurePlayer smb2j_InjurePlayer

void smb2j_ForceInjury(void);
#define ForceInjury smb2j_ForceInjury

void smb2j_SetBounce(const struct SMB_actor *actor);
#define SetBounce smb2j_SetBounce

bool smb2j_EnemyFacePlayer(struct SMB_actor *actor);
#define EnemyFacePlayer smb2j_EnemyFacePlayer

void smb2j_SetupFloateyNumber(const u8 param_1, struct SMB_actor *actor);
#define SetupFloateyNumber smb2j_SetupFloateyNumber

void smb2j_EnemiesCollision(struct SMB_actor *actor);
#define EnemiesCollision smb2j_EnemiesCollision

void smb2j_ProcEnemyCollisions(struct SMB_actor *actor1, struct SMB_actor *actor2);
#define ProcEnemyCollisions smb2j_ProcEnemyCollisions

void smb2j_EnemyTurnAround(struct SMB_actor *actor);
#define EnemyTurnAround smb2j_EnemyTurnAround

void smb2j_LargePlatformCollision(struct SMB_actor *actor);
#define LargePlatformCollision smb2j_LargePlatformCollision

void smb2j_SmallPlatformCollision(struct SMB_actor *actor);
#define SmallPlatformCollision smb2j_SmallPlatformCollision

void smb2j_ProcLPlatCollisions(const struct SMB_actor *actor1, const u8 param_3, struct SMB_actor *actor2);
#define ProcLPlatCollisions smb2j_ProcLPlatCollisions

void smb2j_PositionPlayerOnS_Plat(const u8 param_1, const struct SMB_actor *actor);
#define PositionPlayerOnS_Plat smb2j_PositionPlayerOnS_Plat

void smb2j_PositionPlayerOnVPlat(const struct SMB_actor *actor);
#define PositionPlayerOnVPlat smb2j_PositionPlayerOnVPlat

bool smb2j_CheckPlayerVertical(void);
#define CheckPlayerVertical smb2j_CheckPlayerVertical

void smb2j_PlayerBGCollision(void);
#define PlayerBGCollision smb2j_PlayerBGCollision

void smb2j_HandleClimbing(const enum SMB_metatile mt, const u8 param_2, const u16 mt_x);
#define HandleClimbing smb2j_HandleClimbing

bool smb2j_ChkInvisibleMTiles(const enum SMB_metatile mt);
#define ChkInvisibleMTiles smb2j_ChkInvisibleMTiles

void smb2j_ChkForLandJumpSpring(const enum SMB_metatile mt);
#define ChkForLandJumpSpring smb2j_ChkForLandJumpSpring

bool smb2j_ChkJumpspringMetatiles(const enum SMB_metatile mt);
#define ChkJumpspringMetatiles smb2j_ChkJumpspringMetatiles

void smb2j_HandlePipeEntry(u8 param_1,u8 param_2);
#define HandlePipeEntry smb2j_HandlePipeEntry

void smb2j_ImpedePlayerMove(u8 param_1);
#define ImpedePlayerMove smb2j_ImpedePlayerMove

bool smb2j_CheckForSolidMTiles(const enum SMB_metatile mt);
#define CheckForSolidMTiles smb2j_CheckForSolidMTiles

bool smb2j_CheckForClimbMTiles(const enum SMB_metatile mt);
#define CheckForClimbMTiles smb2j_CheckForClimbMTiles

bool smb2j_CheckForCoinMTiles(const enum SMB_metatile mt);
#define CheckForCoinMTiles smb2j_CheckForCoinMTiles

void smb2j_EnemyToBGCollisionDet(struct SMB_actor *actor);
#define EnemyToBGCollisionDet smb2j_EnemyToBGCollisionDet

void smb2j_ChkToStunEnemies(struct SMB_actor *actor);
#define ChkToStunEnemies smb2j_ChkToStunEnemies

void smb2j_SetStun2(struct SMB_actor *actor);
#define SetStun2 smb2j_SetStun2

void smb2j_ChkForRedKoopa(struct SMB_actor *actor);
#define ChkForRedKoopa smb2j_ChkForRedKoopa

void smb2j_DoEnemySideCheck(struct SMB_actor *actor);
#define DoEnemySideCheck smb2j_DoEnemySideCheck

void smb2j_ChkForBump_HammerBroJ(struct SMB_actor *actor);
#define ChkForBump_HammerBroJ smb2j_ChkForBump_HammerBroJ

struct_ncr00 smb2j_PlayerEnemyDiff(const struct SMB_actor *actor);
#define PlayerEnemyDiff smb2j_PlayerEnemyDiff

void smb2j_EnemyLanding(struct SMB_actor *actor);
#define EnemyLanding smb2j_EnemyLanding

void smb2j_EnemyJump(struct SMB_actor *actor);
#define EnemyJump smb2j_EnemyJump

void smb2j_HammerBroBGColl(struct SMB_actor *actor);
#define HammerBroBGColl smb2j_HammerBroBGColl

bool smb2j_ChkForNonSolids(u8 param_1);
#define ChkForNonSolids smb2j_ChkForNonSolids

void smb2j_FireballBGCollision(struct SMB_fireball *fireball);
#define FireballBGCollision smb2j_FireballBGCollision

void smb2j_GetFireballBoundBox(struct SMB_fireball *fireball);
#define GetFireballBoundBox smb2j_GetFireballBoundBox

void smb2j_GetMiscBoundBox(struct SMB_misc *misc);
#define GetMiscBoundBox smb2j_GetMiscBoundBox

void smb2j_GetEnemyBoundBox(struct SMB_actor *actor);
#define GetEnemyBoundBox smb2j_GetEnemyBoundBox

void smb2j_SmallPlatformBoundBox(struct SMB_actor *actor);
#define SmallPlatformBoundBox smb2j_SmallPlatformBoundBox

void smb2j_GetMaskedOffScrBits(struct SMB_actor *actor, const u8 param_2, const u8 param_3);
#define GetMaskedOffScrBits smb2j_GetMaskedOffScrBits

void smb2j_LargePlatformBoundBox(struct SMB_actor *actor);
#define LargePlatformBoundBox smb2j_LargePlatformBoundBox

void smb2j_SetupEOffsetFBBox(struct SMB_actor *actor);
#define SetupEOffsetFBBox smb2j_SetupEOffsetFBBox

void smb2j_MoveBoundBoxOffscreen(struct SMB_actor *actor);
#define MoveBoundBoxOffscreen smb2j_MoveBoundBoxOffscreen

struct blockbuffer_colli_result smb2j_BlockBufferCollision_coords(u8 param_3, u16 xpos, u16 ypos);
#define BlockBufferCollision_coords smb2j_BlockBufferCollision_coords

void smb2j_DrawVine(u8 param_1);
#define DrawVine smb2j_DrawVine

void smb2j_DrawHammer(struct SMB_misc *misc);
#define DrawHammer smb2j_DrawHammer

void smb2j_FlagpoleGfxHandler(const struct SMB_actor *actor);
#define FlagpoleGfxHandler smb2j_FlagpoleGfxHandler

void smb2j_DrawLargePlatform(const struct SMB_actor *actor);
#define DrawLargePlatform smb2j_DrawLargePlatform

void smb2j_JCoinGfxHandler(struct SMB_misc *misc);
#define JCoinGfxHandler smb2j_JCoinGfxHandler

void smb2j_DrawPowerUp(struct SMB_actor *actor);
#define DrawPowerUp smb2j_DrawPowerUp

void smb2j_EnemyGfxHandler(struct SMB_actor *actor);
#define EnemyGfxHandler smb2j_EnemyGfxHandler

void smb2j_SprObjectOffscrChk(struct SMB_actor *actor);
#define SprObjectOffscrChk smb2j_SprObjectOffscrChk

void smb2j_DrawBlock(const struct SMB_block *block);
#define DrawBlock smb2j_DrawBlock

void smb2j_DrawBrickChunks(const struct SMB_block *block);
#define DrawBrickChunks smb2j_DrawBrickChunks

void smb2j_DrawFireball(const struct SMB_fireball *fireball);
#define DrawFireball smb2j_DrawFireball

void smb2j_DrawFirebar(u8 param_1);
#define DrawFirebar smb2j_DrawFirebar

void smb2j_DrawExplosion_Fireball(struct SMB_fireball *fireball);
#define DrawExplosion_Fireball smb2j_DrawExplosion_Fireball

void smb2j_DrawExplosion_Fireworks(u8 param_1,u8 param_2);
#define DrawExplosion_Fireworks smb2j_DrawExplosion_Fireworks

void smb2j_DrawSmallPlatform(const struct SMB_actor *actor);
#define DrawSmallPlatform smb2j_DrawSmallPlatform

void smb2j_DrawBubble(const struct SMB_bubble *bubble);
#define DrawBubble smb2j_DrawBubble

void smb2j_PlayerGfxHandler(void);
#define PlayerGfxHandler smb2j_PlayerGfxHandler

void smb2j_DrawPlayer_Intermediate(void);
#define DrawPlayer_Intermediate smb2j_DrawPlayer_Intermediate

void smb2j_RelativePlayerPosition(void);
#define RelativePlayerPosition smb2j_RelativePlayerPosition

void smb2j_RelativeBubblePosition(const struct SMB_bubble *bubble);
#define RelativeBubblePosition smb2j_RelativeBubblePosition

void smb2j_RelativeFireballPosition(const struct SMB_fireball *fireball);
#define RelativeFireballPosition smb2j_RelativeFireballPosition

void smb2j_RelativeMiscPosition(const struct SMB_misc *misc);
#define RelativeMiscPosition smb2j_RelativeMiscPosition

void smb2j_RelativeEnemyPosition(const struct SMB_actor *actor);
#define RelativeEnemyPosition smb2j_RelativeEnemyPosition

void smb2j_RelativeBlockPosition(const struct SMB_block *block);
#define RelativeBlockPosition smb2j_RelativeBlockPosition

void smb2j_GetPlayerOffscreenBits(void);
#define GetPlayerOffscreenBits smb2j_GetPlayerOffscreenBits

void smb2j_GetFireballOffscreenBits(const struct SMB_fireball *fireball);
#define GetFireballOffscreenBits smb2j_GetFireballOffscreenBits

void smb2j_GetBubbleOffscreenBits(const struct SMB_bubble *bubble);
#define GetBubbleOffscreenBits smb2j_GetBubbleOffscreenBits

void smb2j_GetMiscOffscreenBits(const struct SMB_misc *misc);
#define GetMiscOffscreenBits smb2j_GetMiscOffscreenBits

void smb2j_GetEnemyOffscreenBits(const struct SMB_actor *actor);
#define GetEnemyOffscreenBits smb2j_GetEnemyOffscreenBits

void smb2j_GetBlockOffscreenBits(const struct SMB_block *block);
#define GetBlockOffscreenBits smb2j_GetBlockOffscreenBits

u8 smb2j_GetXOffscreenBits(u16 param_1);
#define GetXOffscreenBits smb2j_GetXOffscreenBits

u8 smb2j_GetYOffscreenBits(u16 param_1);
#define GetYOffscreenBits smb2j_GetYOffscreenBits

void smb2j_TitleScreenMode(void);
#define TitleScreenMode smb2j_TitleScreenMode

void smb2j_HardWorldsCheckpoint(void);
#define HardWorldsCheckpoint smb2j_HardWorldsCheckpoint

void smb2j_LoadHardWorlds(void);
#define LoadHardWorlds smb2j_LoadHardWorlds

void smb2j_AttractModeDiskRoutines(void);
#define AttractModeDiskRoutines smb2j_AttractModeDiskRoutines

void smb2j_LoadWorlds1Thru4(void);
#define LoadWorlds1Thru4 smb2j_LoadWorlds1Thru4

void smb2j_GameModeDiskRoutines(void);
#define GameModeDiskRoutines smb2j_GameModeDiskRoutines

void smb2j_LoadWorlds5Thru8(void);
#define LoadWorlds5Thru8 smb2j_LoadWorlds5Thru8

void smb2j_VictoryModeDiskRoutines(void);
#define VictoryModeDiskRoutines smb2j_VictoryModeDiskRoutines

void smb2j_LoadEnding(void);
#define LoadEnding smb2j_LoadEnding

bool smb2j_CheckFileCount(u8 param_1);
#define CheckFileCount smb2j_CheckFileCount

void smb2j_DiskScreen(void);
#define DiskScreen smb2j_DiskScreen

void smb2j_WaitForEject(void);
#define WaitForEject smb2j_WaitForEject

void smb2j_WaitForReinsert(void);
#define WaitForReinsert smb2j_WaitForReinsert

void smb2j_ResetDiskVars(void);
#define ResetDiskVars smb2j_ResetDiskVars

void smb2j_DiskErrorHandler(u8 param_1);
#define DiskErrorHandler smb2j_DiskErrorHandler

void smb2j_GameOverMenu(void);
#define GameOverMenu smb2j_GameOverMenu

void smb2j_LoadPhysicsData(void);
#define LoadPhysicsData smb2j_LoadPhysicsData

void smb2j_LoadMarioPhysics(void);
#define LoadMarioPhysics smb2j_LoadMarioPhysics

void smb2j_ChangeHalfwayPages(void);
#define ChangeHalfwayPages smb2j_ChangeHalfwayPages

void smb2j_GameMenuRoutine(void);
#define GameMenuRoutine smb2j_GameMenuRoutine

void smb2j_DrawMushroomIcon(void);
#define DrawMushroomIcon smb2j_DrawMushroomIcon

bool smb2j_DemoEngine(void);
#define DemoEngine smb2j_DemoEngine

void smb2j_InitializeGame(void);
#define InitializeGame smb2j_InitializeGame

void smb2j_PrimaryGameSetup(void);
#define PrimaryGameSetup smb2j_PrimaryGameSetup

void smb2j_PatchPlayerNamePal(void);
#define PatchPlayerNamePal smb2j_PatchPlayerNamePal

void smb2j_MoveUpsideDownPiranhaP(struct SMB_actor *actor);
#define MoveUpsideDownPiranhaP smb2j_MoveUpsideDownPiranhaP

void smb2j_BlowPlayerAround(void);
#define BlowPlayerAround smb2j_BlowPlayerAround

void smb2j_SimulateWind(void);
#define SimulateWind smb2j_SimulateWind

void smb2j_ScreenSubsForFinalRoom(void);
#define ScreenSubsForFinalRoom smb2j_ScreenSubsForFinalRoom

void smb2j_PrintVictoryMsgsForWorld8(void);
#define PrintVictoryMsgsForWorld8 smb2j_PrintVictoryMsgsForWorld8

void smb2j_EraseEndingCounters(void);
#define EraseEndingCounters smb2j_EraseEndingCounters

void smb2j_AwardExtraLives(void);
#define AwardExtraLives smb2j_AwardExtraLives

void smb2j_FadeToBlue(void);
#define FadeToBlue smb2j_FadeToBlue

void smb2j_EraseLivesLines(void);
#define EraseLivesLines smb2j_EraseLivesLines

void smb2j_RunMushroomRetainers(void);
#define RunMushroomRetainers smb2j_RunMushroomRetainers

void smb2j_BackToNormal(void);
#define BackToNormal smb2j_BackToNormal

void smb2j_EndingDiskRoutines(void);
#define EndingDiskRoutines smb2j_EndingDiskRoutines

void smb2j_MushroomRetainersForW8(void);
#define MushroomRetainersForW8 smb2j_MushroomRetainersForW8

void smb2j_WriteNameToVictoryMsg(void);
#define WriteNameToVictoryMsg smb2j_WriteNameToVictoryMsg


// area

void smb2j_AreaParserTaskHandler(void);
#define AreaParserTaskHandler smb2j_AreaParserTaskHandler

void smb2j_AreaParserTaskHandler_all(void);
#define AreaParserTaskHandler_all smb2j_AreaParserTaskHandler_all

void smb2j_LoadAreaPointer(void);
#define LoadAreaPointer smb2j_LoadAreaPointer

void smb2j_GetAreaDataAddrs(void);
#define GetAreaDataAddrs smb2j_GetAreaDataAddrs

void smb2j_AltHard_GetAreaDataAddrs(void);
#define AltHard_GetAreaDataAddrs smb2j_AltHard_GetAreaDataAddrs


// sound

void smb2j_SoundEngine(void);
#define SoundEngine smb2j_SoundEngine

void smb2j_AlternateSoundEngine(void);
#define AlternateSoundEngine smb2j_AlternateSoundEngine

#endif
