#ifndef SMBCORE_VARS_REDEFS_H
#define SMBCORE_VARS_REDEFS_H

// Defines aliases to the game variables, for convenience

#include "interface.h"


#define AreaData                         VAR(AreaData)
#define EnemyData                        VAR(EnemyData)
#define MusicData                        VAR(MusicData)

#define PatchCurrentPlayer               VAR(PatchCurrentPlayer)
#define NameTableSelect                  VAR(NameTableSelect)
/* common ----------------------- */
#define Actors                           VAR(Actors)
#define Fireballs                        VAR(Fireballs)
#define Blocks                           VAR(Blocks)
#define Miscs                            VAR(Miscs)
#define Bubbles                          VAR(Bubbles)
#define Cannons                          VAR(Cannons)

#define FrameCounter                     VAR(FrameCounter)
#define A_B_Buttons                      VAR(A_B_Buttons)
#define Up_Down_Buttons                  VAR(Up_Down_Buttons)
#define Left_Right_Buttons               VAR(Left_Right_Buttons)
#define PreviousA_B_Buttons              VAR(PreviousA_B_Buttons)
#define GameEngineSubroutine             VAR(GameEngineSubroutine)
#define Player_State                     VAR(Player_State)
#define PlayerFacingDir                  VAR(PlayerFacingDir)
#define FirebarSpinDirection             VAR_array(FirebarSpinDirection)
#define PowerUpType                      VAR(PowerUpType)
#define Player_MovingDir                 VAR(Player_MovingDir)

#define Player_X_Speed                   VAR(Player_X_Speed)

// union'd


#define Player_Y_Speed                   VAR(Player_Y_Speed)

// union'd


#define Player_Y_Speed_frac              VAR(Player_Y_Speed_frac)

// union'd


#define Unsigned_0x58                    VAR_array(Unsigned_0x58)

#define Player_X                         VAR(Player_X)

#define Player_Y                         VAR(Player_Y)

#define Player_Y_frac                    VAR(Player_Y_frac)

// union'd


#define rEF                              VAR(rEF)
#define NoteLenLookupTblOfs              VAR(NoteLenLookupTblOfs)
#define Square1SoundBuffer               VAR(Square1SoundBuffer)
#define Square2SoundBuffer               VAR(Square2SoundBuffer)
#define NoiseSoundBuffer                 VAR(NoiseSoundBuffer)
#define AreaMusicBuffer                  VAR(AreaMusicBuffer)
#define MusicOffset_Square2              VAR(MusicOffset_Square2)
#define MusicOffset_Square1              VAR(MusicOffset_Square1)
#define MusicOffset_Triangle             VAR(MusicOffset_Triangle)
#define PauseSoundQueue                  VAR(PauseSoundQueue)
#define AreaMusicQueue                   VAR(AreaMusicQueue)
#define EventMusicQueue                  VAR(EventMusicQueue)
#define NoiseSoundQueue                  VAR(NoiseSoundQueue)
#define Square2SoundQueue                VAR(Square2SoundQueue)
#define Square1SoundQueue                VAR(Square1SoundQueue)
#define VerticalFlipFlag                 VAR(VerticalFlipFlag)
#define FlagpoleFNum_Y_f                 VAR(FlagpoleFNum_Y_f)
#define FlagpoleScore                    VAR(FlagpoleScore)
#define Sprite_Data                      VAR_array(Sprite_Data)
#define VRAM_Data1                       VAR_array(VRAM_Data1)
#define VRAM_Data2                       VAR_array(VRAM_Data2)
#define BowserBodyControls               VAR(BowserBodyControls)
#define BowserFeetCounter                VAR(BowserFeetCounter)
#define BowserMovementSpeed              VAR(BowserMovementSpeed)
#define BowserOrigXPos                   VAR(BowserOrigXPos)
#define BowserFlameTimerCtrl             VAR(BowserFlameTimerCtrl)
#define BowserFront_Offset               VAR(BowserFront_Offset)
#define BridgeCollapseOffset             VAR(BridgeCollapseOffset)
#define BowserGfxFlag                    VAR(BowserGfxFlag)
#define FirebarSpinSpeed                 VAR_array(FirebarSpinSpeed)
#define VineFlagOffset                   VAR(VineFlagOffset)
#define VineHeight                       VAR(VineHeight)
#define VineObjOffset                    VAR_array(VineObjOffset)
#define VineStart_Y_Position             VAR(VineStart_Y_Position)
#define BalPlatformAlignment             VAR(BalPlatformAlignment)
#define Platform_X_Scroll                VAR(Platform_X_Scroll)
#define PlatformCollisionFlag            VAR_array(PlatformCollisionFlag)
#define SprObject_Rel_XPos               VAR_array(SprObject_Rel_XPos)
#define SprObject_Rel_YPos               VAR_array(SprObject_Rel_YPos)

#define Player_Rel_XPos                  VAR(Player_Rel_XPos)
#define Enemy_Rel_XPos                   VAR(Enemy_Rel_XPos)
#define Fireball_Rel_XPos                VAR(Fireball_Rel_XPos)
#define Bubble_Rel_XPos                  VAR(Bubble_Rel_XPos)
#define Block_Rel_XPos                   VAR(Block_Rel_XPos)
#define Block_Rel_XPos_2                 VAR(Block_Rel_XPos_2)
#define Misc_Rel_XPos                    VAR(Misc_Rel_XPos)

#define Player_Rel_YPos                  VAR(Player_Rel_YPos)
#define Enemy_Rel_YPos                   VAR(Enemy_Rel_YPos)
#define Fireball_Rel_YPos                VAR(Fireball_Rel_YPos)
#define Bubble_Rel_YPos                  VAR(Bubble_Rel_YPos)
#define Block_Rel_YPos                   VAR(Block_Rel_YPos)
#define Block_Rel_YPos_2                 VAR(Block_Rel_YPos_2)
#define Misc_Rel_YPos                    VAR(Misc_Rel_YPos)

#define Player_SprAttrib                 VAR(Player_SprAttrib)
#define Player_OffscreenBits             VAR(Player_OffscreenBits)
#define Enemy_OffscreenBits              VAR(Enemy_OffscreenBits)
#define FBall_OffscreenBits              VAR(FBall_OffscreenBits)
#define Bubble_OffscreenBits             VAR(Bubble_OffscreenBits)
#define Block_OffscreenBits              VAR(Block_OffscreenBits)
#define Misc_OffscreenBits               VAR(Misc_OffscreenBits)
#define Block_Orig_YPos                  VAR_array(Block_Orig_YPos)
#define Block_BBuf_Low                   VAR_array(Block_BBuf_Low)
#define Block_Metatile                   VAR_array(Block_Metatile)
#define Block_PageLoc2                   VAR_array(Block_PageLoc2)
#define Block_RepFlag                    VAR_array(Block_RepFlag)
#define BlockOffsetToggle                VAR(BlockOffsetToggle)
#define Block_ResidualCounter            VAR(Block_ResidualCounter)
#define Block_Orig_XPos                  VAR_array(Block_Orig_XPos)
#define AttributeBuffer                  VAR_array(AttributeBuffer)
#define Player_X_frac                    VAR_array(Player_X_frac)

// union'd

#define MaximumLeftSpeed                 VAR(MaximumLeftSpeed)
#define MaximumRightSpeed                VAR(MaximumRightSpeed)
#define Cannon_Or_Whirlpool_Offset       VAR(Cannon_Or_Whirlpool_Offset)
#define BowserHitPoints                  VAR(BowserHitPoints)
#define StompChainCounter                VAR(StompChainCounter)
#define Player_CollisionBits             VAR(Player_CollisionBits)

#define Player_BoundBoxCtrl              VAR(Player_BoundBoxCtrl)

#define Player_BoundingBox               VAR(Player_BoundingBox)
#define Enemy_BoundingBox                VAR_array(Enemy_BoundingBox)
#define Fireball_BoundingBox             VAR_array(Fireball_BoundingBox)
#define Misc_BoundingBox                 VAR_array(Misc_BoundingBox)

#define Block_Buffers                    VAR_array(Block_Buffers)
#define BlockBufferColumnPos             VAR(BlockBufferColumnPos)
#define MetatileBuffer                   VAR_array(MetatileBuffer)
#define JumpCoinMiscOffset               VAR(JumpCoinMiscOffset)
#define BrickCoinTimerFlag               VAR(BrickCoinTimerFlag)
#define Unused_0x6C7                     VAR_array(Unused_0x6C7)
#define EnemyFrenzyBuffer                VAR(EnemyFrenzyBuffer)
#define SecondaryHardMode                VAR(SecondaryHardMode)
#define EnemyFrenzyQueue                 VAR(EnemyFrenzyQueue)
#define FireballCounter                  VAR(FireballCounter)
#define DuplicateObj_Offset              VAR(DuplicateObj_Offset)
#define LakituReappearTimer              VAR(LakituReappearTimer)
#define NumberofGroupEnemies             VAR(NumberofGroupEnemies)
#define ColorRotateOffset                VAR(ColorRotateOffset)
#define WarpZoneControl                  VAR(WarpZoneControl)
#define FireworksCounter                 VAR(FireworksCounter)
#define MultiLoopCorrectCntr             VAR(MultiLoopCorrectCntr)
#define MultiLoopPassCntr                VAR(MultiLoopPassCntr)
#define JumpspringForce                  VAR(JumpspringForce)
#define MaxRangeFromOrigin               VAR(MaxRangeFromOrigin)
#define BitMFilter                       VAR(BitMFilter)
#define ChangeAreaTimer                  VAR(ChangeAreaTimer)
#define SprShuffleAmtOffset              VAR(SprShuffleAmtOffset)
#define SprShuffleAmt                    VAR_array(SprShuffleAmt)

#define Player_SprDataOffset             VAR(Player_SprDataOffset)
#define Enemy_SprDataOffset              VAR_array(Enemy_SprDataOffset)
#define Block_SprDataOffset              VAR_array(Block_SprDataOffset)

#define SavedJoypadBits1                 VAR(SavedJoypadBits1)
#define SavedJoypadBits2                 VAR(SavedJoypadBits2)
#define Player_X_Scroll                  VAR(Player_X_Scroll)
#define Player_XSpeedAbsolute            VAR(Player_XSpeedAbsolute)
#define FrictionAdderHigh                VAR(FrictionAdderHigh)
#define FrictionAdderLow                 VAR(FrictionAdderLow)
#define RunningSpeed                     VAR(RunningSpeed)
#define SwimmingFlag                     VAR(SwimmingFlag)
#define Player_X_Speed_frac              VAR(Player_X_Speed_frac)
#define DiffToHaltJump                   VAR(DiffToHaltJump)
#define JumpOrigin_Y                     VAR(JumpOrigin_Y)
#define VerticalForce                    VAR(VerticalForce)
#define VerticalForceDown                VAR(VerticalForceDown)
#define PlayerChangeSizeFlag             VAR(PlayerChangeSizeFlag)
#define PlayerAnimTimerSet               VAR(PlayerAnimTimerSet)
#define PlayerAnimCtrl                   VAR(PlayerAnimCtrl)
#define JumpspringAnimCtrl               VAR(JumpspringAnimCtrl)
#define FlagpoleCollisionYPos            VAR(FlagpoleCollisionYPos)
#define PlayerEntranceCtrl               VAR(PlayerEntranceCtrl)
#define FireballThrowingTimer            VAR(FireballThrowingTimer)
#define DeathMusicLoaded                 VAR(DeathMusicLoaded)
#define FlagpoleSoundQueue               VAR(FlagpoleSoundQueue)
#define CrouchingFlag                    VAR(CrouchingFlag)
#define GameTimerSetting                 VAR(GameTimerSetting)
#define DisableCollisionDet              VAR(DisableCollisionDet)
#define DemoAction                       VAR(DemoAction)
#define DemoActionTimer                  VAR(DemoActionTimer)
#define MsgCounter                       VAR(MsgCounter)

#define ScreenLeft                       VAR(ScreenLeft)
#define ScreenRight                      VAR(ScreenRight)

#define ColumnSets                       VAR(ColumnSets)
#define AreaParserTaskNum                VAR(AreaParserTaskNum)
#define CurrentNTAddr                    VAR(CurrentNTAddr)
#define ScrollLock                       VAR(ScrollLock)
#define CurrentPageLoc                   VAR(CurrentPageLoc)
#define CurrentColumnPos                 VAR(CurrentColumnPos)
#define TerrainControl                   VAR(TerrainControl)
#define BackloadingFlag                  VAR(BackloadingFlag)
#define AreaObjectPageLoc                VAR(AreaObjectPageLoc)
#define AreaObjectPageSel                VAR(AreaObjectPageSel)
#define AreaDataOffset                   VAR(AreaDataOffset)
#define AreaObjOffsetBuffer              VAR_array(AreaObjOffsetBuffer)
#define AreaObjectLength                 VAR_array(AreaObjectLength)
#define AreaStyle                        VAR(AreaStyle)
#define StaircaseControl                 VAR(StaircaseControl)
#define MushroomLedgeHalfLen             VAR_array(MushroomLedgeHalfLen)
#define EnemyDataOffset                  VAR(EnemyDataOffset)
#define EnemyObjectPageLoc               VAR(EnemyObjectPageLoc)
#define EnemyObjectPageSel               VAR(EnemyObjectPageSel)
#define ScreenRoutineTask                VAR(ScreenRoutineTask)
#define ScrollThirtyTwo                  VAR(ScrollThirtyTwo)
#define HorizontalScroll                 VAR(HorizontalScroll)
#define VerticalScroll                   VAR(VerticalScroll)
#define ForegroundScenery                VAR(ForegroundScenery)
#define BackgroundScenery                VAR(BackgroundScenery)
#define CloudTypeOverride                VAR(CloudTypeOverride)
#define BackgroundColorCtrl              VAR(BackgroundColorCtrl)
#define LoopCommand                      VAR(LoopCommand)
#define StarFlagTaskControl              VAR(StarFlagTaskControl)
#define TimerControl                     VAR(TimerControl)
#define CoinTallyFor1Ups                 VAR(CoinTallyFor1Ups)
#define JoypadBitMask1                   VAR(JoypadBitMask1)
#define JoypadBitMask2                   VAR(JoypadBitMask2)
#define AreaType                         VAR(AreaType)
#define AreaAddrsLOffset                 VAR(AreaAddrsLOffset)
#define AreaPointer                      VAR(AreaPointer)
#define EntrancePage                     VAR(EntrancePage)
#define AltEntranceControl               VAR(AltEntranceControl)
#define CurrentPlayer                    VAR(CurrentPlayer)
#define PlayerSize                       VAR(PlayerSize)
#define Player_Pos_ForScroll             VAR(Player_Pos_ForScroll)
#define PlayerStatus                     VAR(PlayerStatus)
#define FetchNewGameTimerFlag            VAR(FetchNewGameTimerFlag)
#define JoypadOverride                   VAR(JoypadOverride)
#define GameTimerExpiredFlag             VAR(GameTimerExpiredFlag)
#define NumberofLives                    VAR(NumberofLives)
#define HalfwayPage                      VAR(HalfwayPage)
#define LevelNumber                      VAR(LevelNumber)
#define Hidden1UpFlag                    VAR(Hidden1UpFlag)
#define CoinTally                        VAR(CoinTally)
#define WorldNumber                      VAR(WorldNumber)
#define AreaNumber                       VAR(AreaNumber)
#define ScrollFractional                 VAR(ScrollFractional)
#define DisableIntermediate              VAR(DisableIntermediate)
#define PrimaryHardMode                  VAR(PrimaryHardMode)
#define WorldSelectNumber                VAR(WorldSelectNumber)
#define OperMode                         VAR(OperMode)
#define OperMode_Task                    VAR(OperMode_Task)
#define VRAM_Buffer_AddrCtrl             VAR(VRAM_Buffer_AddrCtrl)
#define DisableScreenFlag                VAR(DisableScreenFlag)
#define ScrollAmount                     VAR(ScrollAmount)
#define GamePauseStatus                  VAR(GamePauseStatus)
#define GamePauseTimer                   VAR(GamePauseTimer)
#define IntervalTimerControl             VAR(IntervalTimerControl)
#define SelectTimer                      VAR(SelectTimer)
#define PlayerAnimTimer                  VAR(PlayerAnimTimer)
#define JumpSwimTimer                    VAR(JumpSwimTimer)
#define RunningTimer                     VAR(RunningTimer)
#define BlockBounceTimer                 VAR(BlockBounceTimer)
#define SideCollisionTimer               VAR(SideCollisionTimer)
#define JumpspringTimer                  VAR(JumpspringTimer)
#define GameTimerCtrlTimer               VAR(GameTimerCtrlTimer)
#define ClimbSideTimer                   VAR(ClimbSideTimer)
#define BowserFireBreathTimer            VAR(BowserFireBreathTimer)
#define StompTimer                       VAR(StompTimer)
#define AirBubbleTimer                   VAR(AirBubbleTimer)
#define UnusedTimer1                     VAR(UnusedTimer1)
#define UnusedTimer2                     VAR(UnusedTimer2)
#define ScrollIntervalTimer              VAR(ScrollIntervalTimer)
#define EnemyIntervalTimer               VAR_array(EnemyIntervalTimer)
#define BrickCoinTimer                   VAR(BrickCoinTimer)
#define InjuryTimer                      VAR(InjuryTimer)
#define StarInvincibleTimer              VAR(StarInvincibleTimer)
#define ScreenTimer                      VAR(ScreenTimer)
#define WorldEndTimer                    VAR(WorldEndTimer)
#define DemoTimer                        VAR(DemoTimer)
#define UnusedTimer3                     VAR(UnusedTimer3)
#define PseudoRandomBitReg               VAR_array(PseudoRandomBitReg)
#define MusicOffset_Noise                VAR(MusicOffset_Noise)
#define EventMusicBuffer                 VAR(EventMusicBuffer)
#define PauseSoundBuffer                 VAR(PauseSoundBuffer)
#define Squ2_NoteLenBuffer               VAR(Squ2_NoteLenBuffer)
#define Squ2_NoteLenCounter              VAR(Squ2_NoteLenCounter)
#define Squ2_EnvelopeDataCtrl            VAR(Squ2_EnvelopeDataCtrl)
#define Squ1_NoteLenCounter              VAR(Squ1_NoteLenCounter)
#define Squ1_EnvelopeDataCtrl            VAR(Squ1_EnvelopeDataCtrl)
#define Tri_NoteLenBuffer                VAR(Tri_NoteLenBuffer)
#define Tri_NoteLenCounter               VAR(Tri_NoteLenCounter)
#define Noise_BeatLenCounter             VAR(Noise_BeatLenCounter)
#define Squ1_SfxLenCounter               VAR(Squ1_SfxLenCounter)
#define Squ2_SfxLenCounter               VAR(Squ2_SfxLenCounter)
#define Sfx_SecondaryCounter             VAR(Sfx_SecondaryCounter)
#define Noise_SfxLenCounter              VAR(Noise_SfxLenCounter)
#define DAC_Counter                      VAR(DAC_Counter)
#define NoiseDataLoopbackOfs             VAR(NoiseDataLoopbackOfs)
#define NoteLengthTblAdder               VAR(NoteLengthTblAdder)
#define AreaMusicBuffer_Alt              VAR(AreaMusicBuffer_Alt)
#define PauseModeFlag                    VAR(PauseModeFlag)
#define GroundMusicHeaderOfs             VAR(GroundMusicHeaderOfs)
#define AltRegContentFlag                VAR(AltRegContentFlag)

#define ScoreDigits_Top                  VAR_array(ScoreDigits_Top)
#define ScoreDigits_Player1              VAR_array(ScoreDigits_Player1)
#define ScoreDigits_Player2              VAR_array(ScoreDigits_Player2)  // SMB1 only
#define CoinDigits_Player1               VAR_array(CoinDigits_Player1)
#define CoinDigits_Player2               VAR_array(CoinDigits_Player2)   // SMB1 only
#define TimerDigits                      VAR_array(TimerDigits)

#define WarmBootValidation               VAR(WarmBootValidation)
/* smb1 ----------------------- */
#ifdef SMB1_MODE
#define Sprite0HitDetectFlag             VAR(Sprite0HitDetectFlag)
#define OffScr_NumberofLives             VAR(OffScr_NumberofLives)
#define OffScr_HalfwayPage               VAR(OffScr_HalfwayPage)
#define OffScr_LevelNumber               VAR(OffScr_LevelNumber)
#define OffScr_Hidden1UpFlag             VAR(OffScr_Hidden1UpFlag)
#define OffScr_CoinTally                 VAR(OffScr_CoinTally)
#define OffScr_WorldNumber               VAR(OffScr_WorldNumber)
#define OffScr_AreaNumber                VAR(OffScr_AreaNumber)
#define NumberOfPlayers                  VAR(NumberOfPlayers)
#define WorldSelectEnableFlag            VAR(WorldSelectEnableFlag)
#define ContinueWorld                    VAR(ContinueWorld)
#endif
/* smb2j ----------------------- */
#ifdef SMB2J_MODE
#define FDSBIOS_IRQFlag                  VAR(FDSBIOS_IRQFlag)
#define IRQUpdateFlag                    VAR(IRQUpdateFlag)
#define EndControlCntr                   VAR(EndControlCntr)
#define BlueColorOfs                     VAR(BlueColorOfs)
#define BlueDelayFlag                    VAR(BlueDelayFlag)
#define MushroomRetDelay                 VAR(MushroomRetDelay)
#define IRQAckFlag                       VAR(IRQAckFlag)
#define FantasyW9MsgFlag                 VAR(FantasyW9MsgFlag)
#define FlagpoleMusicFlag                VAR(FlagpoleMusicFlag)
#define FileListNumber                   VAR(FileListNumber)
#define ContinueMenuSelect               VAR(ContinueMenuSelect)
#define WindFlag                         VAR(WindFlag)
#define CompletedWorlds                  VAR(CompletedWorlds)
#define HardWorldFlag                    VAR(HardWorldFlag)
#define DiskIOTask                       VAR(DiskIOTask)
#define NotColdFlag                      VAR(NotColdFlag)
#endif


// reuses memory

#define VictoryDestPageLoc               FirebarSpinDirection[0]
#define VictoryWalkControl               FirebarSpinDirection[1]

#define VRAM_Buffer1_Offset              VRAM_Data1[0]
#define VRAM_Buffer1                     (VRAM_Data1 + 1)
#define VRAM_Buffer2_Offset              VRAM_Data2[0]

// This is accessed exclusively by the area subroutines, and removing coins/axes.
// Writes might overwrite the other variables below on level start,
// but a page clear ($0300-$03FF) happens afterwards on SecondaryGameSetup
#define VRAM_Buffer2                     (VRAM_Data2 + 1)

#define HammerThrowingTimer PlatformCollisionFlag


// the whirlpools reuse memory from the cannons (or vice-versa)
#define Whirlpool_X                      Cannon_X
#define Whirlpool_Length                 Cannon_Y
#define Whirlpool_Flag                   Cannons[0].Cannon_Timer

#define Alt_SprDataOffset                Block_SprDataOffset

#define FrenzyEnemyTimer                 Actors[5].EnemyFrameTimer

#define GameTimerDisplay                 (TimerDigits + 3)

#define CoinDisplay                      (CoinDigits_Player1 + 4)

#endif
