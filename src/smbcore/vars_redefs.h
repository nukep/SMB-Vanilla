#ifndef SMBCORE_VARS_REDEFS_H
#define SMBCORE_VARS_REDEFS_H

// Defines aliases to the game variables, for convenience

#include "interface.h"


#define AreaData_addr_lo                 VAR(AreaData_addr_lo)
#define AreaData_addr_hi                 VAR(AreaData_addr_hi)
#define EnemyData_addr_lo                VAR(EnemyData_addr_lo)
#define EnemyData_addr_hi                VAR(EnemyData_addr_hi)
#define MusicData_addr_lo                VAR(MusicData_addr_lo)
#define MusicData_addr_hi                VAR(MusicData_addr_hi)
#define NameTableSelectSMB1              VAR(NameTableSelectSMB1)
/* common ----------------------- */
#define FrameCounter                     VAR(FrameCounter)
#define A_B_Buttons                      VAR(A_B_Buttons)
#define Up_Down_Buttons                  VAR(Up_Down_Buttons)
#define Left_Right_Buttons               VAR(Left_Right_Buttons)
#define PreviousA_B_Buttons              VAR(PreviousA_B_Buttons)
#define GameEngineSubroutine             VAR(GameEngineSubroutine)
#define Enemy_Flag                       VAR_array(Enemy_Flag)
#define Enemy_ID                         VAR_array(Enemy_ID)
#define Player_State                     VAR(Player_State)
#define Enemy_State                      VAR_array(Enemy_State)
#define Fireball_State                   VAR_array(Fireball_State)
#define Block_State                      VAR_array(Block_State)
#define Misc_State                       VAR_array(Misc_State)
#define PlayerFacingDir                  VAR(PlayerFacingDir)
#define FirebarSpinDirection             VAR_array(FirebarSpinDirection)
#define PowerUpType                      VAR(PowerUpType)
#define FireballBouncingFlag             VAR_array(FireballBouncingFlag)
#define HammerBroJumpTimer               VAR_array(HammerBroJumpTimer)
#define Player_MovingDir                 VAR(Player_MovingDir)
#define Enemy_MovingDir                  VAR_array(Enemy_MovingDir)
#define SprObject_X_Speed                VAR_array(SprObject_X_Speed)
#define Unsigned_0x57                    VAR_array(Unsigned_0x57)
#define SprObject_PageLoc                VAR_array(SprObject_PageLoc)
#define SprObject_X_Position             VAR_array(SprObject_X_Position)
#define SprObject_Y_Speed                VAR_array(SprObject_Y_Speed)
#define Unsigned_0x9F                    VAR_array(Unsigned_0x9F)
#define SprObject_Y_HighPos              VAR_array(SprObject_Y_HighPos)
#define SprObject_Y_Position             VAR_array(SprObject_Y_Position)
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
#define FlagpoleFNum_Y_Pos               VAR(FlagpoleFNum_Y_Pos)
#define FlagpoleFNum_YMFDummy            VAR(FlagpoleFNum_YMFDummy)
#define FlagpoleScore                    VAR(FlagpoleScore)
#define FloateyNum_Control               VAR_array(FloateyNum_Control)
#define FloateyNum_X_Pos                 VAR_array(FloateyNum_X_Pos)
#define FloateyNum_Y_Pos                 VAR_array(FloateyNum_Y_Pos)
#define ShellChainCounter                VAR_array(ShellChainCounter)
#define FloateyNum_Timer                 VAR_array(FloateyNum_Timer)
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
#define SprObject_Attrib                 VAR_array(SprObject_Attrib)
#define Player_OffscreenBits             VAR(Player_OffscreenBits)
#define Enemy_OffscreenBits              VAR(Enemy_OffscreenBits)
#define FBall_OffscreenBits              VAR(FBall_OffscreenBits)
#define Bubble_OffscreenBits             VAR(Bubble_OffscreenBits)
#define Block_OffscreenBits              VAR(Block_OffscreenBits)
#define Misc_OffscreenBits               VAR(Misc_OffscreenBits)
#define EnemyOffscrBitsMasked            VAR_array(EnemyOffscrBitsMasked)
#define Block_Orig_YPos                  VAR_array(Block_Orig_YPos)
#define Block_BBuf_Low                   VAR_array(Block_BBuf_Low)
#define Block_Metatile                   VAR_array(Block_Metatile)
#define Block_PageLoc2                   VAR_array(Block_PageLoc2)
#define Block_RepFlag                    VAR_array(Block_RepFlag)
#define BlockOffsetToggle                VAR(BlockOffsetToggle)
#define Block_ResidualCounter            VAR(Block_ResidualCounter)
#define Block_Orig_XPos                  VAR_array(Block_Orig_XPos)
#define AttributeBuffer                  VAR_array(AttributeBuffer)
#define SprObject_X_MoveForce            VAR_array(SprObject_X_MoveForce)
#define Unsigned_0x400                   VAR_array(Unsigned_0x400)
#define SprObject_YMF_Dummy              VAR_array(SprObject_YMF_Dummy)
#define Bubble_YMF_Dummy                 VAR_array(Bubble_YMF_Dummy)
#define SprObject_Y_MoveForce            VAR_array(SprObject_Y_MoveForce)
#define Unsigned_0x433                   VAR_array(Unsigned_0x433)
#define MaximumLeftSpeed                 VAR(MaximumLeftSpeed)
#define MaximumRightSpeed                VAR(MaximumRightSpeed)
#define Cannon_Or_Whirlpool_Offset       VAR(Cannon_Or_Whirlpool_Offset)
#define Cannon_PageLoc                   VAR_array(Cannon_PageLoc)
#define Cannon_X_Position                VAR_array(Cannon_X_Position)
#define Cannon_Y_Position                VAR_array(Cannon_Y_Position)
#define Cannon_Timer                     VAR_array(Cannon_Timer)
#define BowserHitPoints                  VAR(BowserHitPoints)
#define StompChainCounter                VAR(StompChainCounter)
#define Player_CollisionBits             VAR(Player_CollisionBits)
#define Enemy_CollisionBits              VAR_array(Enemy_CollisionBits)
#define SprObj_BoundBoxCtrl              VAR_array(SprObj_BoundBoxCtrl)
#define BoundingBoxCoords                VAR_array(BoundingBoxCoords)
#define Block_Buffers                    VAR_array(Block_Buffers)
#define BlockBufferColumnPos             VAR(BlockBufferColumnPos)
#define MetatileBuffer                   VAR_array(MetatileBuffer)
#define HammerEnemyOffset                VAR_array(HammerEnemyOffset)
#define JumpCoinMiscOffset               VAR(JumpCoinMiscOffset)
#define BrickCoinTimerFlag               VAR(BrickCoinTimerFlag)
#define Misc_Collision_Flag              VAR_array(Misc_Collision_Flag)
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
#define SprDataOffset                    VAR_array(SprDataOffset)
#define SavedJoypadBits1                 VAR(SavedJoypadBits1)
#define SavedJoypadBits2                 VAR(SavedJoypadBits2)
#define Player_X_Scroll                  VAR(Player_X_Scroll)
#define Player_XSpeedAbsolute            VAR(Player_XSpeedAbsolute)
#define FrictionAdderHigh                VAR(FrictionAdderHigh)
#define FrictionAdderLow                 VAR(FrictionAdderLow)
#define RunningSpeed                     VAR(RunningSpeed)
#define SwimmingFlag                     VAR(SwimmingFlag)
#define Player_X_MoveForce               VAR(Player_X_MoveForce)
#define DiffToHaltJump                   VAR(DiffToHaltJump)
#define JumpOrigin_Y_HighPos             VAR(JumpOrigin_Y_HighPos)
#define JumpOrigin_Y_Position            VAR(JumpOrigin_Y_Position)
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
#define PrimaryMsgCounter                VAR(PrimaryMsgCounter)
#define ScreenLeft_PageLoc               VAR(ScreenLeft_PageLoc)
#define ScreenRight_PageLoc              VAR(ScreenRight_PageLoc)
#define ScreenLeft_X_Pos                 VAR(ScreenLeft_X_Pos)
#define ScreenRight_X_Pos                VAR(ScreenRight_X_Pos)
#define ColumnSets                       VAR(ColumnSets)
#define AreaParserTaskNum                VAR(AreaParserTaskNum)
#define CurrentNTAddr_High               VAR(CurrentNTAddr_High)
#define CurrentNTAddr_Low                VAR(CurrentNTAddr_Low)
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
#define SecondaryMsgCounter              VAR(SecondaryMsgCounter)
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
#define EnemyFrameTimer                  VAR_array(EnemyFrameTimer)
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
#define MsgFractional                    VAR(MsgFractional)
#define EndControlCntr                   VAR(EndControlCntr)
#define BlueColorOfs                     VAR(BlueColorOfs)
#define BlueDelayFlag                    VAR(BlueDelayFlag)
#define MushroomRetDelay                 VAR(MushroomRetDelay)
#define NameTableSelect                  VAR(NameTableSelect)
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

#define Player_X_Speed                   SprObject_X_Speed[0]
#define Enemy_X_Speed                    (SprObject_X_Speed + 1)
#define Fireball_X_Speed                 (SprObject_X_Speed + 7)
#define Block_X_Speed                    (SprObject_X_Speed + 9)
#define Misc_X_Speed                     (SprObject_X_Speed + 13)

#define BlooperMoveSpeed                 Enemy_X_Speed
#define Unsigned_0x58                    (Unsigned_0x57+1)
#define CheepCheepMoveMFlag              Unsigned_0x58
#define ExplosionGfxCounter              Unsigned_0x58
#define FirebarSpinState_Low             Unsigned_0x58
#define Jumpspring_FixedYPos             Unsigned_0x58
#define LakituMoveSpeed                  Enemy_X_Speed
#define PiranhaPlant_Y_Speed             Enemy_X_Speed
#define RedPTroopaCenterYPos             Unsigned_0x58
#define XMoveSecondaryCounter            Unsigned_0x58
#define YPlatformCenterYPos              Unsigned_0x58

#define Player_PageLoc                   SprObject_PageLoc[0]
#define Enemy_PageLoc                    (SprObject_PageLoc + 1)
#define Fireball_PageLoc                 (SprObject_PageLoc + 7)
#define Block_PageLoc                    (SprObject_PageLoc + 9)
#define Misc_PageLoc                     (SprObject_PageLoc + 13)
#define Bubble_PageLoc                   (SprObject_PageLoc + 22)
#define Player_X_Position                SprObject_X_Position[0]
#define Enemy_X_Position                 (SprObject_X_Position + 1)
#define Fireball_X_Position              (SprObject_X_Position + 7)
#define Block_X_Position                 (SprObject_X_Position + 9)
#define Misc_X_Position                  (SprObject_X_Position + 13)
#define Bubble_X_Position                (SprObject_X_Position + 22)
#define Player_Y_Speed                   SprObject_Y_Speed[0]
#define Enemy_Y_Speed                    (SprObject_Y_Speed + 1)
#define Fireball_Y_Speed                 (SprObject_Y_Speed + 7)
#define Block_Y_Speed                    (SprObject_Y_Speed + 9)
#define Misc_Y_Speed                     (SprObject_Y_Speed + 13)

#define Unsigned_0xA0                    (Unsigned_0x9F+1)
#define BlooperMoveCounter               Unsigned_0xA0
#define ExplosionTimerCounter            Unsigned_0xA0
#define FirebarSpinState_High            Unsigned_0xA0
#define LakituMoveDirection              Unsigned_0xA0
#define PiranhaPlant_MoveFlag            Unsigned_0xA0
#define XMovePrimaryCounter              Unsigned_0xA0

#define Player_Y_HighPos                 SprObject_Y_HighPos[0]
#define Enemy_Y_HighPos                  (SprObject_Y_HighPos + 1)
#define Fireball_Y_HighPos               (SprObject_Y_HighPos + 7)
#define Block_Y_HighPos                  (SprObject_Y_HighPos + 9)
#define Misc_Y_HighPos                   (SprObject_Y_HighPos + 13)
#define Bubble_Y_HighPos                 (SprObject_Y_HighPos + 22)
#define Player_Y_Position                SprObject_Y_Position[0]
#define Enemy_Y_Position                 (SprObject_Y_Position + 1)
#define Fireball_Y_Position              (SprObject_Y_Position + 7)
#define Block_Y_Position                 (SprObject_Y_Position + 9)
#define Misc_Y_Position                  (SprObject_Y_Position + 13)
#define Bubble_Y_Position                (SprObject_Y_Position + 22)

#define VRAM_Buffer1_Offset              VRAM_Data1[0]
#define VRAM_Buffer1                     (VRAM_Data1 + 1)
#define VRAM_Buffer2_Offset              VRAM_Data2[0]

// This is accessed exclusively by the area subroutines, and removing coins/axes.
// Writes might overwrite the other variables below on level start,
// but a page clear ($0300-$03FF) happens afterwards on SecondaryGameSetup
#define VRAM_Buffer2                     (VRAM_Data2 + 1)

#define HammerThrowingTimer PlatformCollisionFlag

#define Player_Rel_XPos                  SprObject_Rel_XPos[0]
#define Enemy_Rel_XPos                   SprObject_Rel_XPos[1]
#define Fireball_Rel_XPos                SprObject_Rel_XPos[2]
#define Bubble_Rel_XPos                  SprObject_Rel_XPos[3]
#define Block_Rel_XPos                   SprObject_Rel_XPos[4]
#define Block_Rel_XPos_2                 SprObject_Rel_XPos[5]
#define Misc_Rel_XPos                    SprObject_Rel_XPos[6]

#define Player_Rel_YPos                  SprObject_Rel_YPos[0]
#define Enemy_Rel_YPos                   SprObject_Rel_YPos[1]
#define Fireball_Rel_YPos                SprObject_Rel_YPos[2]
#define Bubble_Rel_YPos                  SprObject_Rel_YPos[3]
#define Block_Rel_YPos                   SprObject_Rel_YPos[4]
#define Block_Rel_YPos_2                 SprObject_Rel_YPos[5]
#define Misc_Rel_YPos                    SprObject_Rel_YPos[6]

#define Player_SprAttrib                 SprObject_Attrib[0]
#define Enemy_SprAttrib                  (SprObject_Attrib + 1)

#define Enemy_X_MoveForce                (SprObject_X_MoveForce + 1)
#define Unsigned_0x401                   (Unsigned_0x400+1)
#define RedPTroopaOrigXPos               Unsigned_0x401
#define YPlatformTopYPos                 Unsigned_0x401

#define Player_YMF_Dummy   SprObject_YMF_Dummy[0]
#define Enemy_YMF_Dummy                  (SprObject_YMF_Dummy + 1)

#define BowserFlamePRandomOfs            Enemy_YMF_Dummy
#define PiranhaPlantUpYPos               Enemy_YMF_Dummy

#define Player_Y_MoveForce               SprObject_Y_MoveForce[0]
#define Enemy_Y_MoveForce                (SprObject_Y_MoveForce + 1)
#define Block_Y_MoveForce                (SprObject_Y_MoveForce + 9)

#define Unsigned_0x434                   (Unsigned_0x433+1)
#define CheepCheepOrigYPos               Unsigned_0x434
#define PiranhaPlantDownYPos             Unsigned_0x434

// the whirlpools reuse memory from the cannons (or vice-versa)
#define Whirlpool_PageLoc                Cannon_PageLoc
#define Whirlpool_X_Position             Cannon_X_Position
#define Whirlpool_Length                 Cannon_Y_Position
#define Whirlpool_Flag                   Cannon_Timer[0]

#define Player_BoundBoxCtrl              SprObj_BoundBoxCtrl[0]
#define Enemy_BoundBoxCtrl               (SprObj_BoundBoxCtrl + 1)
#define Fireball_BoundBoxCtrl            (SprObj_BoundBoxCtrl + 7)
#define Misc_BoundBoxCtrl                (SprObj_BoundBoxCtrl + 9)

#define Player_SprDataOffset             SprDataOffset[0]
#define Enemy_SprDataOffset              (SprDataOffset + 1)
#define Block_SprDataOffset              (SprDataOffset + 8)
#define Alt_SprDataOffset                Block_SprDataOffset
#define Bubble_SprDataOffset             (SprDataOffset + 10)
#define FBall_SprDataOffset              (SprDataOffset + 13)
#define Misc_SprDataOffset               (SprDataOffset + 15)

#define FrenzyEnemyTimer                 EnemyFrameTimer[5]

#define GameTimerDisplay                 (TimerDigits + 3)

#define CoinDisplay                      (CoinDigits_Player1 + 4)


#endif
