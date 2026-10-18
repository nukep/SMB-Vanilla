#ifndef SMBCORE_VARS_H
#define SMBCORE_VARS_H

#include "base_public.h"

struct SMB_vars {
  // Pointers
  // Note: The port accesses data using pointers stored elsewhere instead of the 16-bit values here,
  // but we still store the 16-bit 6502 pointers to support save states (for now).
  // These are pointers to ROM.

  u8 AreaData_addr_lo;           // 0x00E7
  u8 AreaData_addr_hi;           // 0x00E8
  u8 EnemyData_addr_lo;          // 0x00E9
  u8 EnemyData_addr_hi;          // 0x00EA
  u8 MusicData_addr_lo;          // 0x00F5
  u8 MusicData_addr_hi;          // 0x00F6

  // Temporary

  // This address is Mirror_PPU_CTRL_REG1 in SMB1,
  // but we're currently reusing it to act more like SMB2J's NameTableSelect
  // TODO - move this to a better place
  u8 NameTableSelectSMB1;        // 0x0778


  /* common ----------------------- */
  u8 FrameCounter;               // 0x0009
  u8 A_B_Buttons;                // 0x000A
  u8 Up_Down_Buttons;            // 0x000B
  u8 Left_Right_Buttons;         // 0x000C
  u8 PreviousA_B_Buttons;        // 0x000D
  u8 GameEngineSubroutine;       // 0x000E
  u8 Enemy_Flag[6+1];            // 0x000F - + 1, because SpawnHammerObj regularly accesses Enemy_Flag[6].
  u8 Enemy_ID[6];                // 0x0016
  u8 Player_State;               // 0x001D
  u8 Enemy_State[6];             // 0x001E
  u8 Fireball_State[2];          // 0x0024
  u8 Block_State[2];             // 0x0026
  u8 Misc_State[9];              // 0x002A
  u8 PlayerFacingDir;            // 0x0033
  u8 FirebarSpinDirection[5];    // 0x0034

  u8 PowerUpType;                // 0x0039
  bool FireballBouncingFlag[2];  // 0x003A
  u8 HammerBroJumpTimer[6];      // 0x003C - as many as Enemy_ID
  u8 Player_MovingDir;           // 0x0045
  u8 Enemy_MovingDir[6];         // 0x0046 - as many as Enemy_ID

  union {
    i8 SprObject_X_Speed[22];      // 0x0057
    // temporary, just so it doesn't inherit the signedness
    u8 Unsigned_0x57[22];          // 0x0057
  };

  u8 SprObject_PageLoc[25];      // 0x006D - 3 more, because of bubbles

  u8 SprObject_X_Position[25];   // 0x0086 - 3 more, because of bubbles

  union {
    i8 SprObject_Y_Speed[22];      // 0x009F
    // temporary, just so it doesn't inherit the signedness
    u8 Unsigned_0x9F[22];          // 0x009F
  };

  u8 SprObject_Y_HighPos[25];    // 0x00B5 - 3 more, because of bubbles

  u8 SprObject_Y_Position[25];   // 0x00CE - 3 more, because of bubbles

  // rEF is a temporary variable, but is used in Setup_Vine due to a glitch
  u8 rEF;                        // 0x00EF

  u8 NoteLenLookupTblOfs;        // 0x00F0
  u8 Square1SoundBuffer;         // 0x00F1
  u8 Square2SoundBuffer;         // 0x00F2
  u8 NoiseSoundBuffer;           // 0x00F3
  u8 AreaMusicBuffer;            // 0x00F4
  u8 MusicOffset_Square2;        // 0x00F7
  u8 MusicOffset_Square1;        // 0x00F8
  u8 MusicOffset_Triangle;       // 0x00F9
  u8 PauseSoundQueue;            // 0x00FA
  u8 AreaMusicQueue;             // 0x00FB
  u8 EventMusicQueue;            // 0x00FC
  u8 NoiseSoundQueue;            // 0x00FD
  u8 Square2SoundQueue;          // 0x00FE
  u8 Square1SoundQueue;          // 0x00FF
  u8 VerticalFlipFlag;           // 0x0109
  u8 FlagpoleFNum_Y_Pos;         // 0x010D
  u8 FlagpoleFNum_YMFDummy;      // 0x010E
  u8 FlagpoleScore;              // 0x010F

  u8 FloateyNum_Control[6];      // 0x0110
  u8 FloateyNum_X_Pos[6];        // 0x0117
  u8 FloateyNum_Y_Pos[6];        // 0x011E
  u8 ShellChainCounter[6];       // 0x0125
  u8 FloateyNum_Timer[6];        // 0x012C

  u8 Sprite_Data[0x100];         // 0x0200

  u8 VRAM_Data1[0x63];           // 0x0300

  // goes up to 35E inclusive, if the game is rendering 1 column at a time.
  // goes up to 3D1 inclusive, if the game is rendering 4 columns at a time
  u8 VRAM_Data2[0xC0];           // 0x0340

  u8 BowserBodyControls;         // 0x0363
  u8 BowserFeetCounter;          // 0x0364
  i8 BowserMovementSpeed;        // 0x0365
  u8 BowserOrigXPos;             // 0x0366
  u8 BowserFlameTimerCtrl;       // 0x0367
  u8 BowserFront_Offset;         // 0x0368
  u8 BridgeCollapseOffset;       // 0x0369
  u8 BowserGfxFlag;              // 0x036A
  i8 FirebarSpinSpeed[5];        // 0x0388
  u8 VineFlagOffset;             // 0x0398
  u8 VineHeight;                 // 0x0399
  u8 VineObjOffset[2];           // 0x039A
  u8 VineStart_Y_Position;       // 0x039D
  i8 BalPlatformAlignment;       // 0x03A0
  i8 Platform_X_Scroll;          // 0x03A1

  u8 PlatformCollisionFlag[5];   // 0x03A2


  u8 SprObject_Rel_XPos[7];      // 0x03AD

  u8 SprObject_Rel_YPos[7];      // 0x03B8

  u8 SprObject_Attrib[7];        // 0x03C4

  u8 Player_OffscreenBits;       // 0x03D0
  u8 Enemy_OffscreenBits;        // 0x03D1
  u8 FBall_OffscreenBits;        // 0x03D2
  u8 Bubble_OffscreenBits;       // 0x03D3
  u8 Block_OffscreenBits;        // 0x03D4
  //
  u8 Misc_OffscreenBits;         // 0x03D6

  u8 EnemyOffscrBitsMasked[6];   // 0x03D8
  u8 Block_Orig_YPos[2];         // 0x03E4
  u8 Block_BBuf_Low[2];          // 0x03E6
  u8 Block_Metatile[2];          // 0x03E8
  u8 Block_PageLoc2[2];          // 0x03EA
  u8 Block_RepFlag[2];           // 0x03EC
  bool BlockOffsetToggle;        // 0x03EE - Called SprDataOffset_Ctrl in doppelganger disasm
  u8 Block_ResidualCounter;      // 0x03F0
  u8 Block_Orig_XPos[2];         // 0x03F1
  u8 AttributeBuffer[7];         // 0x03F9

  union {
    i8 SprObject_X_MoveForce[22];  // 0x0400
    u8 Unsigned_0x400[22];         // 0x0400
  };

  u8 SprObject_YMF_Dummy[22];    // 0x0416

  u8 Bubble_YMF_Dummy[3];        // 0x042C
  union {
    i8 SprObject_Y_MoveForce[22];  // 0x0433
    u8 Unsigned_0x433[22];         // 0x0433
  };
  i8 MaximumLeftSpeed;           // 0x0450
  i8 MaximumRightSpeed;          // 0x0456

  u8 Cannon_Or_Whirlpool_Offset; // 0x046A
  u8 Cannon_PageLoc[6];          // 0x046B
  u8 Cannon_X_Position[6];       // 0x0471
  u8 Cannon_Y_Position[6];       // 0x0477
  u8 Cannon_Timer[6];            // 0x047D

  u8 BowserHitPoints;            // 0x0483
  u8 StompChainCounter;          // 0x0484
  u8 Player_CollisionBits;       // 0x0490

  u8 Enemy_CollisionBits[6];     // 0x0491

  u8 SprObj_BoundBoxCtrl[18];    // 0x0499
  u8 BoundingBoxCoords[21*4];    // 0x04AC

  u8 Block_Buffers[0x1A0];       // 0x0500

  u8 BlockBufferColumnPos;       // 0x06A0
  u8 MetatileBuffer[13];         // 0x06A1 - note: this overflows rarely. but MetatileBuffer[13] is accessed in World 4-3 in this TAS: https://tasvideos.org/6913S
  u8 HammerEnemyOffset[9];       // 0x06AE
  u8 JumpCoinMiscOffset;         // 0x06B7
  bool BrickCoinTimerFlag;       // 0x06BC
  bool Misc_Collision_Flag[9];   // 0x06BE
  u8 Unused_0x6C7[4];            // 0x06C7 - exists as an array to handle the get_metatile() overflow case
  u8 EnemyFrenzyBuffer;          // 0x06CB
  bool SecondaryHardMode;        // 0x06CC
  u8 EnemyFrenzyQueue;           // 0x06CD
  u8 FireballCounter;            // 0x06CE
  u8 DuplicateObj_Offset;        // 0x06CF
  u8 LakituReappearTimer;        // 0x06D1
  u8 NumberofGroupEnemies;       // 0x06D3
  u8 ColorRotateOffset;          // 0x06D4
  u8 WarpZoneControl;            // 0x06D6
  u8 FireworksCounter;           // 0x06D7
  u8 MultiLoopCorrectCntr;       // 0x06D9
  u8 MultiLoopPassCntr;          // 0x06DA
  i8 JumpspringForce;            // 0x06DB
  u8 MaxRangeFromOrigin;         // 0x06DC
  u8 BitMFilter;                 // 0x06DD
  u8 ChangeAreaTimer;            // 0x06DE
  u8 SprShuffleAmtOffset;        // 0x06E0
  u8 SprShuffleAmt[3];           // 0x06E1
  u8 SprDataOffset[24];          // 0x06E4
  u8 SavedJoypadBits1;           // 0x06FC
  u8 SavedJoypadBits2;           // 0x06FD
  i8 Player_X_Scroll;            // 0x06FF
  u8 Player_XSpeedAbsolute;      // 0x0700
  u8 FrictionAdderHigh;          // 0x0701
  u8 FrictionAdderLow;           // 0x0702
  i8 RunningSpeed;               // 0x0703
  bool SwimmingFlag;             // 0x0704
  i8 Player_X_MoveForce;         // 0x0705
  u8 DiffToHaltJump;             // 0x0706
  u8 JumpOrigin_Y_HighPos;       // 0x0707
  u8 JumpOrigin_Y_Position;      // 0x0708
  u8 VerticalForce;              // 0x0709
  u8 VerticalForceDown;          // 0x070A
  bool PlayerChangeSizeFlag;     // 0x070B
  u8 PlayerAnimTimerSet;         // 0x070C
  u8 PlayerAnimCtrl;             // 0x070D
  u8 JumpspringAnimCtrl;         // 0x070E
  u8 FlagpoleCollisionYPos;      // 0x070F
  u8 PlayerEntranceCtrl;         // 0x0710
  u8 FireballThrowingTimer;      // 0x0711
  bool DeathMusicLoaded;         // 0x0712
  u8 FlagpoleSoundQueue;         // 0x0713
  bool CrouchingFlag;              // 0x0714 - behaves as a boolean. values are 0 and 4 in the original, and is tested for 0/non-0
  u8 GameTimerSetting;           // 0x0715
  bool DisableCollisionDet;      // 0x0716
  u8 DemoAction;                 // 0x0717
  u8 DemoActionTimer;            // 0x0718
  u8 PrimaryMsgCounter;          // 0x0719

  // Sometimes screen-left can be negative. It's rare, but it happens.
  // World 5-3 in SMB2J loops back to the start of the level, which causes a negative screen-left.

  u8 ScreenLeft_PageLoc;         // 0x071A
  u8 ScreenRight_PageLoc;        // 0x071B
  u8 ScreenLeft_X_Pos;           // 0x071C
  u8 ScreenRight_X_Pos;          // 0x071D

  i8 ColumnSets;                 // 0x071E
  u8 AreaParserTaskNum;          // 0x071F
  u8 CurrentNTAddr_High;         // 0x0720
  u8 CurrentNTAddr_Low;          // 0x0721
  u8 ScrollLock;                 // 0x0723
  u8 CurrentPageLoc;             // 0x0725
  u8 CurrentColumnPos;           // 0x0726
  u8 TerrainControl;             // 0x0727
  bool BackloadingFlag;          // 0x0728 - behaves as a boolean. values are many values (up to about 17) in the original, and is tested for 0/non-0
  u8 AreaObjectPageLoc;          // 0x072A
  bool AreaObjectPageSel;        // 0x072B
  u8 AreaDataOffset;             // 0x072C
  u8 AreaObjOffsetBuffer[3];     // 0x072D
  u8 AreaObjectLength[3];        // 0x0730
  u8 AreaStyle;                  // 0x0733
  u8 StaircaseControl;           // 0x0734
  u8 MushroomLedgeHalfLen[3];    // 0x0736
  u8 EnemyDataOffset;            // 0x0739
  u8 EnemyObjectPageLoc;         // 0x073A
  bool EnemyObjectPageSel;       // 0x073B
  u8 ScreenRoutineTask;          // 0x073C
  u8 ScrollThirtyTwo;            // 0x073D
  u8 HorizontalScroll;           // 0x073F
  u8 VerticalScroll;             // 0x0740
  u8 ForegroundScenery;          // 0x0741
  u8 BackgroundScenery;          // 0x0742
  bool CloudTypeOverride;        // 0x0743 - behaves as a boolean. values are 0 and 3, and is tested for 0/non-0
  u8 BackgroundColorCtrl;        // 0x0744
  u8 LoopCommand;                // 0x0745
  u8 StarFlagTaskControl;        // 0x0746
  u8 TimerControl;               // 0x0747
  u8 CoinTallyFor1Ups;           // 0x0748
  u8 SecondaryMsgCounter;        // 0x0749
  u8 JoypadBitMask1;             // 0x074A
  u8 JoypadBitMask2;             // 0x074B
  u8 AreaType;                   // 0x074E
  u8 AreaAddrsLOffset;           // 0x074F
  u8 AreaPointer;                // 0x0750
  u8 EntrancePage;               // 0x0751
  u8 AltEntranceControl;         // 0x0752
  u8 CurrentPlayer;              // 0x0753
  u8 PlayerSize;                 // 0x0754
  u8 Player_Pos_ForScroll;       // 0x0755
  u8 PlayerStatus;               // 0x0756
  bool FetchNewGameTimerFlag;    // 0x0757 - this behaves like a boolean. the original would set values to 0, and then set to truthy by incrementing (e.g. FetchNewGameTimeFlag += 1). i don't believe there's a pathological way to wrap back to 0, so such increments are replaced with "true".
  u8 JoypadOverride;             // 0x0758
  bool GameTimerExpiredFlag;     // 0x0759
  u8 NumberofLives;              // 0x075A
  u8 HalfwayPage;                // 0x075B
  u8 LevelNumber;                // 0x075C
  bool Hidden1UpFlag;            // 0x075D - this behaves like a boolean. the original would set values to 0, and then set to truthy by incrementing (e.g. Hidden1UpFlag += 1). i don't believe there's a pathological way to wrap back to 0 (not in official ROMs, anyway), so such increments are replaced with "true".
  u8 CoinTally;                  // 0x075E
  u8 WorldNumber;                // 0x075F
  u8 AreaNumber;                 // 0x0760
  u8 ScrollFractional;           // 0x0768
  bool DisableIntermediate;      // 0x0769
  bool PrimaryHardMode;          // 0x076A
  u8 WorldSelectNumber;          // 0x076B
  u8 OperMode;                   // 0x0770
  u8 OperMode_Task;              // 0x0772
  u8 VRAM_Buffer_AddrCtrl;       // 0x0773
  bool DisableScreenFlag;        // 0x0774 - this behaves like a boolean. the original would set values to 0, and then set to truthy by incrementing (e.g. DisableScreenFlag += 1). i don't believe there's a pathological way to wrap back to 0, so such increments are replaced with "true".
  u8 ScrollAmount;               // 0x0775
  u8 GamePauseStatus;            // 0x0776
  u8 GamePauseTimer;             // 0x0777
  u8 IntervalTimerControl;       // 0x077F

  u8 SelectTimer;                // 0x780
  u8 PlayerAnimTimer;            // 0x781
  u8 JumpSwimTimer;              // 0x782
  u8 RunningTimer;               // 0x783
  u8 BlockBounceTimer;           // 0x784
  u8 SideCollisionTimer;         // 0x785
  u8 JumpspringTimer;            // 0x786
  u8 GameTimerCtrlTimer;         // 0x787
  u8 ClimbSideTimer;             // 0x789
  u8 EnemyFrameTimer[6];         // 0x78A
  u8 BowserFireBreathTimer;      // 0x790
  u8 StompTimer;                 // 0x791
  u8 AirBubbleTimer;             // 0x792
  u8 UnusedTimer1;               // 0x793
  u8 UnusedTimer2;               // 0x794
  u8 ScrollIntervalTimer;        // 0x795
  u8 EnemyIntervalTimer[7];      // 0x796
  u8 BrickCoinTimer;             // 0x79D
  u8 InjuryTimer;                // 0x79E
  u8 StarInvincibleTimer;        // 0x79F
  u8 ScreenTimer;                // 0x7A0
  u8 WorldEndTimer;              // 0x7A1
  u8 DemoTimer;                  // 0x7A2
  u8 UnusedTimer3;               // 0x7A3

  u8 PseudoRandomBitReg[7];      // 0x07A7

  u8 MusicOffset_Noise;          // 0x7B0
  u8 EventMusicBuffer;           // 0x7B1
  u8 PauseSoundBuffer;           // 0x7B2
  u8 Squ2_NoteLenBuffer;         // 0x7B3
  u8 Squ2_NoteLenCounter;        // 0x7B4
  u8 Squ2_EnvelopeDataCtrl;      // 0x7B5
  u8 Squ1_NoteLenCounter;        // 0x7B6
  u8 Squ1_EnvelopeDataCtrl;      // 0x7B7
  u8 Tri_NoteLenBuffer;          // 0x7B8
  u8 Tri_NoteLenCounter;         // 0x7B9
  u8 Noise_BeatLenCounter;       // 0x7BA
  u8 Squ1_SfxLenCounter;         // 0x7BB
  u8 Squ2_SfxLenCounter;         // 0x7BD
  u8 Sfx_SecondaryCounter;       // 0x7BE
  u8 Noise_SfxLenCounter;        // 0x7BF
  u8 DAC_Counter;                // 0x7C0
  u8 NoiseDataLoopbackOfs;       // 0x7C1
  u8 NoteLengthTblAdder;         // 0x7C4
  u8 AreaMusicBuffer_Alt;        // 0x7C5
  bool PauseModeFlag;            // 0x7C6 - this behaves like a boolean. the original would set values to 0 1 2.
  u8 GroundMusicHeaderOfs;       // 0x7C7
  bool AltRegContentFlag;        // 0x7CA - this behaves like a boolean. the original sets to 0 and 0x94

  u8 ScoreDigits_Top[6];
  u8 ScoreDigits_Player1[6];
  u8 ScoreDigits_Player2[6];     // SMB1 only
  u8 CoinDigits_Player1[6];
  u8 CoinDigits_Player2[6];      // SMB1 only
  u8 TimerDigits[6];

  u8 WarmBootValidation;         // 0x07FF
  /* smb1 ----------------------- */
  bool Sprite0HitDetectFlag;     // 0x0722 - this behaves like a boolean. the original would set values to 0, and then set to truthy by incrementing (e.g. Sprite0HitDetectFlag += 1). i don't believe there's a pathological way to wrap back to 0, so such increments are replaced with "true".
  u8 OffScr_NumberofLives;       // 0x0761
  u8 OffScr_HalfwayPage;         // 0x0762
  u8 OffScr_LevelNumber;         // 0x0763
  bool OffScr_Hidden1UpFlag;     // 0x0764
  u8 OffScr_CoinTally;           // 0x0765
  u8 OffScr_WorldNumber;         // 0x0766
  u8 OffScr_AreaNumber;          // 0x0767
  u8 NumberOfPlayers;            // 0x077A
  bool WorldSelectEnableFlag;    // 0x07FC
  u8 ContinueWorld;              // 0x07FD
  /* smb2j ----------------------- */
  u8 FDSBIOS_IRQFlag;            // 0x0101
  u8 IRQUpdateFlag;              // 0x0722
  u8 MsgFractional;              // 0x0749
  u8 EndControlCntr;             // 0x0761
  u8 BlueColorOfs;               // 0x0762
  u8 BlueDelayFlag;              // 0x0763
  u8 MushroomRetDelay;           // 0x0764
  u8 NameTableSelect;            // 0x077A
  u8 IRQAckFlag;                 // 0x077B
  u8 FantasyW9MsgFlag;           // 0x07F5
  u8 FlagpoleMusicFlag;          // 0x07F6
  u8 FileListNumber;             // 0x07F7
  u8 ContinueMenuSelect;         // 0x07F8
  bool WindFlag;                 // 0x07F9
  u8 CompletedWorlds;            // 0x07FA
  bool HardWorldFlag;            // 0x07FB
  u8 DiskIOTask;                 // 0x07FC
  u8 NotColdFlag;                // 0x07FD
};

#endif
