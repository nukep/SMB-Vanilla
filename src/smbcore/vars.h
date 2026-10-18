#ifndef SMBCORE_VARS_H
#define SMBCORE_VARS_H

#include "base_public.h"

struct SMB_vars {
  // Pointers
  // Note: The port accesses data using pointers stored elsewhere instead of the 16-bit values here,
  // but we still store the 16-bit 6502 pointers to support save states (for now).
  // These are pointers to ROM.

  u8 AreaData_addr_lo;
  u8 AreaData_addr_hi;
  u8 EnemyData_addr_lo;
  u8 EnemyData_addr_hi;
  u8 MusicData_addr_lo;
  u8 MusicData_addr_hi;

  // Temporary

  // This address is Mirror_PPU_CTRL_REG1 in SMB1,
  // but we're currently reusing it to act more like SMB2J's NameTableSelect
  // TODO - move this to a better place
  u8 NameTableSelectSMB1;


  /* common ----------------------- */
  u8 FrameCounter;
  u8 A_B_Buttons;
  u8 Up_Down_Buttons;
  u8 Left_Right_Buttons;
  u8 PreviousA_B_Buttons;
  u8 GameEngineSubroutine;
  u8 Enemy_Flag[6+1];            // + 1, because SpawnHammerObj regularly accesses Enemy_Flag[6].
  u8 Enemy_ID[6];
  u8 Player_State;
  u8 Enemy_State[6];
  u8 Fireball_State[2];
  u8 Block_State[2];
  u8 Misc_State[9];
  u8 PlayerFacingDir;
  u8 FirebarSpinDirection[5];

  u8 PowerUpType;
  bool FireballBouncingFlag[2];
  u8 HammerBroJumpTimer[6];      // as many as Enemy_ID
  u8 Player_MovingDir;
  u8 Enemy_MovingDir[6];         // as many as Enemy_ID

  union {
    i8 SprObject_X_Speed[22];
    // temporary, just so it doesn't inherit the signedness
    u8 Unsigned_0x57[22];
  };

  u8 SprObject_PageLoc[25];      // 3 more, because of bubbles

  u8 SprObject_X_Position[25];   // 3 more, because of bubbles

  union {
    i8 SprObject_Y_Speed[22];
    // temporary, just so it doesn't inherit the signedness
    u8 Unsigned_0x9F[22];
  };

  u8 SprObject_Y_HighPos[25];    // 3 more, because of bubbles

  u8 SprObject_Y_Position[25];   // 3 more, because of bubbles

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
  u8 FlagpoleFNum_Y_Pos;
  u8 FlagpoleFNum_YMFDummy;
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


  u8 SprObject_Rel_XPos[7];

  u8 SprObject_Rel_YPos[7];

  u8 SprObject_Attrib[7];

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

  union {
    i8 SprObject_X_MoveForce[22];
    u8 Unsigned_0x400[22];
  };

  u8 SprObject_YMF_Dummy[22];

  u8 Bubble_YMF_Dummy[3];
  union {
    i8 SprObject_Y_MoveForce[22];
    u8 Unsigned_0x433[22];
  };
  i8 MaximumLeftSpeed;
  i8 MaximumRightSpeed;

  u8 Cannon_Or_Whirlpool_Offset;
  u8 Cannon_PageLoc[6];
  u8 Cannon_X_Position[6];
  u8 Cannon_Y_Position[6];
  u8 Cannon_Timer[6];

  u8 BowserHitPoints;
  u8 StompChainCounter;
  u8 Player_CollisionBits;

  u8 Enemy_CollisionBits[6];

  u8 SprObj_BoundBoxCtrl[18];
  u8 BoundingBoxCoords[21*4];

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
  u8 SprDataOffset[24];
  u8 SavedJoypadBits1;
  u8 SavedJoypadBits2;
  i8 Player_X_Scroll;
  u8 Player_XSpeedAbsolute;
  u8 FrictionAdderHigh;
  u8 FrictionAdderLow;
  i8 RunningSpeed;
  bool SwimmingFlag;
  i8 Player_X_MoveForce;
  u8 DiffToHaltJump;
  u8 JumpOrigin_Y_HighPos;
  u8 JumpOrigin_Y_Position;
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
  u8 PrimaryMsgCounter;

  // Sometimes screen-left can be negative. It's rare, but it happens.
  // World 5-3 in SMB2J loops back to the start of the level, which causes a negative screen-left.

  u8 ScreenLeft_PageLoc;
  u8 ScreenRight_PageLoc;
  u8 ScreenLeft_X_Pos;
  u8 ScreenRight_X_Pos;

  i8 ColumnSets;
  u8 AreaParserTaskNum;
  u8 CurrentNTAddr_High;
  u8 CurrentNTAddr_Low;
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
  u8 SecondaryMsgCounter;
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
  u8 MsgFractional;
  u8 EndControlCntr;
  u8 BlueColorOfs;
  u8 BlueDelayFlag;
  u8 MushroomRetDelay;
  u8 NameTableSelect;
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
