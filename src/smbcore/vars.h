#ifndef SMBCORE_VARS_H
#define SMBCORE_VARS_H

#include "base_public.h"

struct SMB_boundingbox {
  u8 tl_x;
  u8 tl_y;
  u8 br_x;
  u8 br_y;
};

struct SMB_vars {
  // Pointers. Points to ROM data
  const u8 *AreaData;
  const u8 *EnemyData;
  const u8 *MusicData;

  // Temporary

  // This is a variable in the original SMB2J.
  // This port also reuses it for SMB1, but it doesn't correspond to any variable in the original. It reflects the contents of what used to be Mirror_PPU_CTRL_REG1.
  u8 NameTableSelect;

  // SMB2J only
  // This is almost always equal to CurrentPlayer
  // see GetPlayerColors() for more details
  u8 PatchCurrentPlayer;


  /* common ----------------------- */
  u8 FrameCounter;
  u8 A_B_Buttons;
  u8 Up_Down_Buttons;
  u8 Left_Right_Buttons;
  u8 PreviousA_B_Buttons;
  u8 GameEngineSubroutine;
  u8 Enemy_Flag[6];
  u8 Enemy_ID[6];
  u8 Player_State;
  u8 Enemy_State[6];
  u8 Fireball_State[2];
  u8 Block_State[4];
  u8 Misc_State[9];
  u8 PlayerFacingDir;
  u8 FirebarSpinDirection[5];

  u8 PowerUpType;
  bool FireballBouncingFlag[2];
  u8 HammerBroJumpTimer[6];      // as many as Enemy_ID
  u8 Player_MovingDir;
  u8 Enemy_MovingDir[6];         // as many as Enemy_ID

  u16 Player_X;
  u16 Enemy_X[6];
  u16 Fireball_X[2];
  u16 Block_X[4];
  u16 Misc_X[9];
  u16 Bubble_X[3];

  u16 Player_Y;
  u16 Enemy_Y[6];
  u16 Fireball_Y[2];
  u16 Block_Y[4];
  u16 Misc_Y[9];
  u16 Bubble_Y[3];

  u8 Player_Y_frac;
  u8 Enemy_Y_frac[6];
  u8 Fireball_Y_frac[2];
  u8 Block_Y_frac[4];
  u8 Misc_Y_frac[9];
  u8 Bubble_Y_frac[3];

  i8 Player_X_Speed;
  union {
    i8 Enemy_X_Speed[6];
    // temporary, just so it doesn't inherit the signedness
    u8 Unsigned_0x58[6];
  };
  i8 Fireball_X_Speed[2];
  i8 Block_X_Speed[4];
  i8 Misc_X_Speed[9];

  i8 Player_Y_Speed;
  union {
    i8 Enemy_Y_Speed[6];
    // temporary, just so it doesn't inherit the signedness
    u8 Unsigned_0xA0[6];
  };
  i8 Fireball_Y_Speed[2];
  i8 Block_Y_Speed[4];
  i8 Misc_Y_Speed[9];

  i8 Player_Y_Speed_frac;
  union {
    i8 Enemy_Y_Speed_frac[6];
    // temporary, just so it doesn't inherit the signedness
    u8 Unsigned_0x434[6];
  };
  i8 Fireball_Y_Speed_frac[2];
  i8 Block_Y_Speed_frac[4];
  i8 Misc_Y_Speed_frac[9];

  u8 Player_SprAttrib;
  u8 Enemy_SprAttrib[6];

  u8 Player_BoundBoxCtrl;
  u8 Enemy_BoundBoxCtrl[6];
  u8 Fireball_BoundBoxCtrl[2];
  u8 Misc_BoundBoxCtrl[9];

  u8 Player_Rel_XPos;
  u8 Enemy_Rel_XPos;
  u8 Fireball_Rel_XPos;
  u8 Bubble_Rel_XPos;
  u8 Block_Rel_XPos;
  u8 Block_Rel_XPos_2;
  u8 Misc_Rel_XPos;

  u8 Player_Rel_YPos;
  u8 Enemy_Rel_YPos;
  u8 Fireball_Rel_YPos;
  u8 Bubble_Rel_YPos;
  u8 Block_Rel_YPos;
  u8 Block_Rel_YPos_2;
  u8 Misc_Rel_YPos;

  // rEF is a temporary variable, but is used in Setup_Vine due to a glitch
  u8 rEF;

  u8 NoteLenLookupTblOfs;
  u8 Square1SoundBuffer;
  u8 Square2SoundBuffer;
  u8 NoiseSoundBuffer;
  u8 AreaMusicBuffer;
  u8 MusicOffset_Square2;
  u8 MusicOffset_Square1;
  u8 MusicOffset_Triangle;
  u8 PauseSoundQueue;
  u8 AreaMusicQueue;
  u8 EventMusicQueue;
  u8 NoiseSoundQueue;
  u8 Square2SoundQueue;
  u8 Square1SoundQueue;
  u8 VerticalFlipFlag;
  u16 FlagpoleFNum_Y_f;
  u8 FlagpoleScore;

  u8 FloateyNum_Control[6];
  u8 FloateyNum_X_Pos[6];
  u8 FloateyNum_Y_Pos[6];
  u8 ShellChainCounter[6];
  u8 FloateyNum_Timer[6];

  u8 Sprite_Data[0x100];

  u8 VRAM_Data1[0x63];

  // goes up to 35E inclusive, if the game is rendering 1 column at a time.
  // goes up to 3D1 inclusive, if the game is rendering 4 columns at a time
  u8 VRAM_Data2[0xC0];

  u8 BowserBodyControls;
  u8 BowserFeetCounter;
  i8 BowserMovementSpeed;
  u8 BowserOrigXPos;
  u8 BowserFlameTimerCtrl;
  u8 BowserFront_Offset;
  u8 BridgeCollapseOffset;
  u8 BowserGfxFlag;
  i8 FirebarSpinSpeed[5];
  u8 VineFlagOffset;
  u8 VineHeight;
  u8 VineObjOffset[2];
  u8 VineStart_Y_Position;
  i8 BalPlatformAlignment;
  i8 Platform_X_Scroll;

  u8 PlatformCollisionFlag[5];


  u8 Player_OffscreenBits;
  u8 Enemy_OffscreenBits;
  u8 FBall_OffscreenBits;
  u8 Bubble_OffscreenBits;
  u8 Block_OffscreenBits;
  //
  u8 Misc_OffscreenBits;

  u8 EnemyOffscrBitsMasked[6];
  u8 Block_Orig_YPos[2];
  u8 Block_BBuf_Low[2];
  u8 Block_Metatile[2];
  u8 Block_PageLoc2[2];
  u8 Block_RepFlag[2];
  bool BlockOffsetToggle;        // Called SprDataOffset_Ctrl in doppelganger disasm
  u8 Block_ResidualCounter;
  u8 Block_Orig_XPos[2];
  u8 AttributeBuffer[7];

  u8 Player_X_frac;
  u8 Enemy_X_frac[6];
  u8 Fireball_X_frac[2];
  u8 Block_X_frac[4];
  u8 Misc_X_frac[9];

  i8 MaximumLeftSpeed;
  i8 MaximumRightSpeed;

  u8 Cannon_Or_Whirlpool_Offset;
  u16 Cannon_X[6];
  u8 Cannon_Y[6];
  u8 Cannon_Timer[6];

  u8 BowserHitPoints;
  u8 StompChainCounter;
  u8 Player_CollisionBits;

  u8 Enemy_CollisionBits[6];

  struct SMB_boundingbox Player_BoundingBox;
  struct SMB_boundingbox Enemy_BoundingBox[6];
  struct SMB_boundingbox Fireball_BoundingBox[2];
  struct SMB_boundingbox Misc_BoundingBox[9];

  u8 Block_Buffers[0x1A0];

  u8 BlockBufferColumnPos;
  u8 MetatileBuffer[13];         // note: this overflows rarely. but MetatileBuffer[13] is accessed in World 4-3 in this TAS: https://tasvideos.org/6913S
  u8 HammerEnemyOffset[9];
  u8 JumpCoinMiscOffset;
  bool BrickCoinTimerFlag;
  bool Misc_Collision_Flag[9];
  u8 Unused_0x6C7[4];            // exists as an array to handle the get_metatile() overflow case
  u8 EnemyFrenzyBuffer;
  bool SecondaryHardMode;
  u8 EnemyFrenzyQueue;
  u8 FireballCounter;
  u8 DuplicateObj_Offset;
  u8 LakituReappearTimer;
  u8 NumberofGroupEnemies;
  u8 ColorRotateOffset;
  u8 WarpZoneControl;
  u8 FireworksCounter;
  u8 MultiLoopCorrectCntr;
  u8 MultiLoopPassCntr;
  i8 JumpspringForce;
  u8 MaxRangeFromOrigin;
  u8 BitMFilter;
  u8 ChangeAreaTimer;
  u8 SprShuffleAmtOffset;
  u8 SprShuffleAmt[3];

  u8 Player_SprDataOffset;
  u8 Enemy_SprDataOffset[7];    // +1, because SpriteShuffler() reads Enemy_SprDataOffset[6]
  u8 Block_SprDataOffset[2];
  u8 Bubble_SprDataOffset[3];
  u8 FBall_SprDataOffset[2];
  u8 Misc_SprDataOffset[9];

  u8 SavedJoypadBits1;
  u8 SavedJoypadBits2;
  i8 Player_X_Scroll;
  u8 Player_XSpeedAbsolute;
  u8 FrictionAdderHigh;
  u8 FrictionAdderLow;
  i8 RunningSpeed;
  bool SwimmingFlag;
  i8 Player_X_Speed_frac;
  u8 DiffToHaltJump;
  u16 JumpOrigin_Y;
  u8 VerticalForce;
  u8 VerticalForceDown;
  bool PlayerChangeSizeFlag;
  u8 PlayerAnimTimerSet;
  u8 PlayerAnimCtrl;
  u8 JumpspringAnimCtrl;
  u8 FlagpoleCollisionYPos;
  u8 PlayerEntranceCtrl;
  u8 FireballThrowingTimer;
  bool DeathMusicLoaded;
  u8 FlagpoleSoundQueue;
  bool CrouchingFlag;              // behaves as a boolean. values are 0 and 4 in the original, and is tested for 0/non-0
  u8 GameTimerSetting;
  bool DisableCollisionDet;
  u8 DemoAction;
  u8 DemoActionTimer;

  u16 MsgCounter;

  // Sometimes screen-left can wraparound before 0. It's rare, but it happens.
  // World 5-3 in SMB2J loops back to the start of the level, which causes a negative screen-left.

  u16 ScreenLeft;
  u16 ScreenRight;

  i8 ColumnSets;
  u8 AreaParserTaskNum;
  u16 CurrentNTAddr;
  u8 ScrollLock;
  u8 CurrentPageLoc;
  u8 CurrentColumnPos;
  u8 TerrainControl;
  bool BackloadingFlag;          // behaves as a boolean. values are many values (up to about 17) in the original, and is tested for 0/non-0
  u8 AreaObjectPageLoc;
  bool AreaObjectPageSel;
  u8 AreaDataOffset;
  u8 AreaObjOffsetBuffer[3];
  u8 AreaObjectLength[3];
  u8 AreaStyle;
  u8 StaircaseControl;
  u8 MushroomLedgeHalfLen[3];
  u8 EnemyDataOffset;
  u8 EnemyObjectPageLoc;
  bool EnemyObjectPageSel;
  u8 ScreenRoutineTask;
  u8 ScrollThirtyTwo;
  u8 HorizontalScroll;
  u8 VerticalScroll;
  u8 ForegroundScenery;
  u8 BackgroundScenery;
  bool CloudTypeOverride;        // behaves as a boolean. values are 0 and 3, and is tested for 0/non-0
  u8 BackgroundColorCtrl;
  u8 LoopCommand;
  u8 StarFlagTaskControl;
  u8 TimerControl;
  u8 CoinTallyFor1Ups;
  u8 JoypadBitMask1;
  u8 JoypadBitMask2;
  u8 AreaType;
  u8 AreaAddrsLOffset;
  u8 AreaPointer;
  u8 EntrancePage;
  u8 AltEntranceControl;
  u8 CurrentPlayer;
  u8 PlayerSize;
  u8 Player_Pos_ForScroll;
  u8 PlayerStatus;
  bool FetchNewGameTimerFlag;    // this behaves like a boolean. the original would set values to 0, and then set to truthy by incrementing (e.g. FetchNewGameTimeFlag += 1). i don't believe there's a pathological way to wrap back to 0, so such increments are replaced with "true".
  u8 JoypadOverride;
  bool GameTimerExpiredFlag;
  u8 NumberofLives;
  u8 HalfwayPage;
  u8 LevelNumber;
  bool Hidden1UpFlag;            // this behaves like a boolean. the original would set values to 0, and then set to truthy by incrementing (e.g. Hidden1UpFlag += 1). i don't believe there's a pathological way to wrap back to 0 (not in official ROMs, anyway), so such increments are replaced with "true".
  u8 CoinTally;
  u8 WorldNumber;
  u8 AreaNumber;
  u8 ScrollFractional;
  bool DisableIntermediate;
  bool PrimaryHardMode;
  u8 WorldSelectNumber;
  u8 OperMode;
  u8 OperMode_Task;
  u8 VRAM_Buffer_AddrCtrl;
  bool DisableScreenFlag;        // this behaves like a boolean. the original would set values to 0, and then set to truthy by incrementing (e.g. DisableScreenFlag += 1). i don't believe there's a pathological way to wrap back to 0, so such increments are replaced with "true".
  u8 ScrollAmount;
  u8 GamePauseStatus;
  u8 GamePauseTimer;
  u8 IntervalTimerControl;

  u8 SelectTimer;
  u8 PlayerAnimTimer;
  u8 JumpSwimTimer;
  u8 RunningTimer;
  u8 BlockBounceTimer;
  u8 SideCollisionTimer;
  u8 JumpspringTimer;
  u8 GameTimerCtrlTimer;
  u8 ClimbSideTimer;
  u8 EnemyFrameTimer[6];
  u8 BowserFireBreathTimer;
  u8 StompTimer;
  u8 AirBubbleTimer;
  u8 UnusedTimer1;
  u8 UnusedTimer2;
  u8 ScrollIntervalTimer;
  u8 EnemyIntervalTimer[7];
  u8 BrickCoinTimer;
  u8 InjuryTimer;
  u8 StarInvincibleTimer;
  u8 ScreenTimer;
  u8 WorldEndTimer;
  u8 DemoTimer;
  u8 UnusedTimer3;

  u8 PseudoRandomBitReg[7];

  u8 MusicOffset_Noise;
  u8 EventMusicBuffer;
  u8 PauseSoundBuffer;
  u8 Squ2_NoteLenBuffer;
  u8 Squ2_NoteLenCounter;
  u8 Squ2_EnvelopeDataCtrl;
  u8 Squ1_NoteLenCounter;
  u8 Squ1_EnvelopeDataCtrl;
  u8 Tri_NoteLenBuffer;
  u8 Tri_NoteLenCounter;
  u8 Noise_BeatLenCounter;
  u8 Squ1_SfxLenCounter;
  u8 Squ2_SfxLenCounter;
  u8 Sfx_SecondaryCounter;
  u8 Noise_SfxLenCounter;
  u8 DAC_Counter;
  u8 NoiseDataLoopbackOfs;
  u8 NoteLengthTblAdder;
  u8 AreaMusicBuffer_Alt;
  bool PauseModeFlag;            // this behaves like a boolean. the original would set values to 0 1 2.
  u8 GroundMusicHeaderOfs;
  bool AltRegContentFlag;        // this behaves like a boolean. the original sets to 0 and 0x94

  u8 ScoreDigits_Top[6];
  u8 ScoreDigits_Player1[6];
  u8 ScoreDigits_Player2[6];     // SMB1 only
  u8 CoinDigits_Player1[6];
  u8 CoinDigits_Player2[6];      // SMB1 only
  u8 TimerDigits[6];

  u8 WarmBootValidation;
  /* smb1 ----------------------- */
  bool Sprite0HitDetectFlag;     // this behaves like a boolean. the original would set values to 0, and then set to truthy by incrementing (e.g. Sprite0HitDetectFlag += 1). i don't believe there's a pathological way to wrap back to 0, so such increments are replaced with "true".
  u8 OffScr_NumberofLives;
  u8 OffScr_HalfwayPage;
  u8 OffScr_LevelNumber;
  bool OffScr_Hidden1UpFlag;
  u8 OffScr_CoinTally;
  u8 OffScr_WorldNumber;
  u8 OffScr_AreaNumber;
  u8 NumberOfPlayers;
  bool WorldSelectEnableFlag;
  u8 ContinueWorld;
  /* smb2j ----------------------- */
  u8 FDSBIOS_IRQFlag;
  u8 IRQUpdateFlag;
  u8 EndControlCntr;
  u8 BlueColorOfs;
  u8 BlueDelayFlag;
  u8 MushroomRetDelay;
  u8 IRQAckFlag;
  u8 FantasyW9MsgFlag;
  u8 FlagpoleMusicFlag;
  u8 FileListNumber;
  u8 ContinueMenuSelect;
  bool WindFlag;
  u8 CompletedWorlds;
  bool HardWorldFlag;
  u8 DiskIOTask;
  u8 NotColdFlag;
};

#endif
