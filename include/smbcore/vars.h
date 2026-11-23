#ifndef SMBCORE_VARS_H
#define SMBCORE_VARS_H

#include "base_public.h"
#include "consts.h"

struct SMB_boundingbox {
  u8 tl_x;
  u8 tl_y;
  u8 br_x;
  u8 br_y;
};

struct SMB_player {
  u16 x;
  u16 y;
  u8 x_frac;
  u8 y_frac;

  enum SMB_playerstate state;

  u8 bbox_ctrl;
  struct SMB_boundingbox bbox;

  u8 sprite_index;

  i8 x_speed;
  i8 x_speed_frac;
  i8 y_speed;
  i8 y_speed_frac;

  u8 moving_dir;
  u8 collision_bits;

  bool sprite_draw_behind;
  u8 sprite_palette;

  u8 facing_dir;
  u8 x_speed_absolute;
  bool is_changing_size;
  u8 anim_timer;
  u8 anim_timer_set;
  u8 anim_ctrl;
  bool is_small;
  bool is_crouching;
  enum SMB_playerstatus status;

  // See FirebarCollision() for details
  u8 old_rel_x_workaround_for_firebar;
};

struct SMB_actor {
  u8 flag;
  enum SMB_actor_kind kind;

  u16 x;
  u16 y;
  union {
    u8 x_frac;

    u8 redptroopa_orig_x;
    u8 yplatform_top_y;
  };
  union {
    u8 y_frac;

    u8 bowser_flame_rng;
    u8 piranha_plant_up_y;
  };

  u8 state;

  u8 bbox_ctrl;
  struct SMB_boundingbox bbox;

  u8 sprite_index;

  union {
    i8 x_speed;

    i8 bloober_move_speed;
    u8 cheepcheep_move_mflag;
    u8 explosion_gfx_counter;
    u8 firebar_spin_state_low;
    u8 jumpspring_fixed_y;
    i8 lakitu_move_speed;
    i8 piranha_plant_y_speed;
    u8 redptroopa_center_y;
    u8 xmove_secondary_counter;
    u8 yplatform_center_y;
  };

  union {
    i8 y_speed;

    u8 bloober_move_counter;
    u8 explosion_timer_counter;
    u8 firebar_spin_state_high;
    u8 lakitu_move_direction;
    u8 piranha_plant_move_flag;
    u8 xmove_primary_counter;
  };

  union {
    i8 y_speed_frac;

    u8 cheepcheep_orig_y;
    u8 piranha_plant_down_y;
  };

  u8 moving_dir;
  u8 collision_bits;

  bool sprite_powerup_draw_behind;

  u8 floateynum_control;
  u8 floateynum_x;
  u8 floateynum_y;
  u8 shell_chain_counter;
  u8 floateynum_timer;

  u8 offscr_bits_masked;

  u8 frame_timer;
  u8 hammerbro_jump_timer;

  // Note: firebar_spin_direction and powerup_type occupy the same memory address in the original.
  // This port splits them for type safety.

  u8 firebar_spin_direction;
  enum SMB_powerup powerup_type;

  i8 firebar_spin_speed;

  union {
    u8 platform_collision_flag;
    u8 hammer_throwing_timer;
  };

  u8 interval_timer;

  // The index to refer to this object, i.e. Actors[self_idx].
  // Used to support anything that relies on the offset within that table.
  u8 self_idx;
};

struct SMB_fireball {
  u16 x;
  u16 y;
  u8 x_frac;
  u8 y_frac;

  u8 state;

  u8 bbox_ctrl;
  struct SMB_boundingbox bbox;

  u8 sprite_index;

  // Note: This is specific to this port.
  // Original behavior has this equality: Fireballs[i].sprite_explosion_index = Blocks[i].sprite_index
  u8 sprite_explosion_index;

  i8 x_speed;
  i8 y_speed;
  i8 y_speed_frac;

  bool is_bounced;
};

struct SMB_block {
  u16 x;
  u16 y;
  u8 x_frac;
  u8 y_frac;

  enum SMB_block_state state;

  u8 sprite_index;

  i8 x_speed;
  i8 y_speed;
  i8 y_speed_frac;

  u16 x_2;
  u16 y_2;
  u8 x_frac_2;
  u8 y_frac_2;

  i8 x_speed_2;
  i8 y_speed_2;
  i8 y_speed_frac_2;

  bool is_metatile_replacement_queued;

  // Note: these two replace bbuf_lo, orig_x, and orig_y, which were representations of the metatile coordinates below
  // bbuf_lo was under-detailed, and orig_y was over-detailed
  u16 mt_x;
  u16 mt_y;

  enum SMB_metatile metatile;
};

struct SMB_misc {
  u16 x;
  u16 y;
  u8 x_frac;
  u8 y_frac;

  u8 state;

  u8 bbox_ctrl;
  struct SMB_boundingbox bbox;

  u8 sprite_index;

  i8 x_speed;
  i8 y_speed;
  i8 y_speed_frac;

  u8 hammerenemy_offset;
  bool collision_flag;

  // The index to refer to this object, i.e. Miscs[self_idx].
  // Used to support the quirk in GetMiscBoundBox().
  u8 self_idx;
};

struct SMB_bubble {
  u16 x;
  u16 y;
  u8 y_frac;
  u8 sprite_index;
};

struct SMB_cannon {
  u16 x;
  u8 y;
  u8 timer;
};

struct SMB_music_pattern {
  const u8 *note_length_lookups;
  const u8 *note_length_lookups_faster;
  const u8 *triangle;
  const u8 *square1;
  const u8 *square2;
  const u8 *noise;
};

struct SMB_areaobject_renderstate {
  i16 remaining_length;
  const struct SMB_areaobject *obj;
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
  struct SMB_player Player;
  struct SMB_actor Actors[6];
  struct SMB_fireball Fireballs[2];
  struct SMB_block Blocks[2];
  struct SMB_misc Miscs[9];
  struct SMB_bubble Bubbles[3];
  struct SMB_cannon Cannons[6];

  u8 FrameCounter;
  u8 A_B_Buttons;
  u8 Up_Down_Buttons;
  u8 Left_Right_Buttons;
  u8 PreviousA_B_Buttons;
  enum SMB_gameroutine GameEngineSubroutine;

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
  enum SMB_sound_sq1 Square1SoundBuffer;
  enum SMB_sound_sq2 Square2SoundBuffer;
  enum SMB_sound_noise NoiseSoundBuffer;
  enum SMB_musicarea AreaMusicBuffer;
  u8 MusicOffset_Square2;
  u8 MusicOffset_Square1;
  u8 MusicOffset_Triangle;
  u8 PauseSoundQueue;
  enum SMB_musicarea AreaMusicQueue;
  enum SMB_musicevent EventMusicQueue;
  enum SMB_sound_noise NoiseSoundQueue;
  enum SMB_sound_sq2 Square2SoundQueue;
  enum SMB_sound_sq1 Square1SoundQueue;
  u8 VerticalFlipFlag;
  u16 FlagpoleFNum_Y_f;
  u8 FlagpoleScore;


  u8 Sprite_Data[0x100];

  u8 VRAM_Buffer1_Offset;
  u8 VRAM_Buffer1[0x100];

  u8 VRAM_Buffer2_Offset;
  // goes up to 35E inclusive, if the game is rendering 1 column at a time.
  // goes up to 3D1 inclusive, if the game is rendering 4 columns at a time
  u8 VRAM_Buffer2[0x100];

  u8 BowserBodyControls;
  u8 BowserFeetCounter;
  i8 BowserMovementSpeed;
  u8 BowserOrigXPos;
  u8 BowserFlameTimerCtrl;
  u8 BowserFront_Offset;
  u8 BridgeCollapseOffset;
  u8 BowserGfxFlag;
  u8 VineFlagOffset;
  u8 VineHeight;
  u8 VineObjOffset[2];
  u8 VineStart_Y_Position;
  i8 BalPlatformAlignment;
  i8 Platform_X_Scroll;

  u8 Player_OffscreenBits;
  u8 Enemy_OffscreenBits;
  u8 FBall_OffscreenBits;
  u8 Bubble_OffscreenBits;
  u8 Block_OffscreenBits;
  //
  u8 Misc_OffscreenBits;

  bool BlockOffsetToggle;        // Called SprDataOffset_Ctrl in doppelganger disasm
  u8 Block_ResidualCounter;

  u8 AttributeBuffer[7];


  i8 MaximumLeftSpeed;
  i8 MaximumRightSpeed;

  u8 Cannon_Or_Whirlpool_Offset;

  u8 BowserHitPoints;
  u8 StompChainCounter;


  enum SMB_metatile Block_Buffers[0x1A0];

  // Where on the screen to draw area tiles, represented as pixels.
  // Replaces CurrentPageLoc, CurrentColumnPos, BlockBufferColumnPos, CurrentNTAddr from the original games
  u16 AreaDrawCursorRight_X;

  enum SMB_metatile MetatileBuffer[13];
  u8 JumpCoinMiscOffset;
  bool BrickCoinTimerFlag;
  u8 Unused_0x6C7[4];            // exists as an array to handle the get_metatile() overflow case
  bool SecondaryHardMode;
  enum SMB_actor_kind EnemyFrenzyBuffer;
  enum SMB_actor_kind EnemyFrenzyQueue;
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

  // Would be Actors[6].sprite_index, but it's not that long
  // This is a workaround to correctly implement behavior in SpriteShuffler()
  u8 Actor_sprite_index_extra;

  u8 SavedJoypadBits1;
  u8 SavedJoypadBits2;
  i8 Player_X_Scroll;
  u8 FrictionAdderHigh;
  u8 FrictionAdderLow;
  i8 RunningSpeed;
  bool SwimmingFlag;
  u8 DiffToHaltJump;
  u16 JumpOrigin_Y;
  u8 VerticalForce;
  u8 VerticalForceDown;
  u8 JumpspringAnimCtrl;
  u8 FlagpoleCollisionYPos;
  u8 PlayerEntranceCtrl;
  u8 FireballThrowingTimer;
  bool DeathMusicLoaded;
  enum SMB_sound_sq1 FlagpoleSoundQueue;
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

  u8 ScrollLock;
  u8 TerrainControl;
  bool BackloadingFlag;          // behaves as a boolean. values are many values (up to about 17) in the original, and is tested for 0/non-0
  u8 AreaDataIndex;               // half of the original "AreaDataOffset". Specific to this port.
  struct SMB_areaobject_renderstate AreaObjectRenderState[3];    // Provides state for the objects being rendered. Replaces AreaObjOffsetBuffer and AreaObjectLength.
  u8 AreaStyle;
  u8 StaircaseControl;
  u8 EnemyDataOffset;
  u8 EnemyObjectPageLoc;
  bool EnemyObjectPageSel;
  enum SMB_screenroutinetask ScreenRoutineTask;
  u8 ScrollThirtyTwo;
  u8 HorizontalScroll;
  u8 VerticalScroll;
  u8 ForegroundScenery;
  u8 BackgroundScenery;
  bool CloudTypeOverride;        // behaves as a boolean. values are 0 and 3, and is tested for 0/non-0
  u8 BackgroundColorCtrl;
  u8 LoopCommand;
  enum SMB_starflagtask StarFlagTaskControl;
  u8 TimerControl;
  u8 CoinTallyFor1Ups;
  u8 JoypadBitMask1;
  u8 JoypadBitMask2;
  enum SMB_areatype AreaType;
  u8 AreaAddrsLOffset;

  struct SMB_area LoadedArea;   // replaces AreaPointer
  struct SMB_area ActiveArea;

  u8 EntrancePage;
  u8 AltEntranceControl;
  u8 CurrentPlayer;
  u8 Player_Pos_ForScroll;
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
  enum SMB_opermode OperMode;
  enum SMB_opermodetask OperMode_Task;
  enum SMB_vram_addrctrl VRAM_Buffer_AddrCtrl;
  bool DisableScreenFlag;        // this behaves like a boolean. the original would set values to 0, and then set to truthy by incrementing (e.g. DisableScreenFlag += 1). i don't believe there's a pathological way to wrap back to 0, so such increments are replaced with "true".
  u8 ScrollAmount;
  u8 GamePauseStatus;
  u8 GamePauseTimer;
  u8 IntervalTimerControl;

  u8 SelectTimer;
  u8 JumpSwimTimer;
  u8 RunningTimer;
  u8 BlockBounceTimer;
  u8 SideCollisionTimer;
  u8 JumpspringTimer;
  u8 GameTimerCtrlTimer;
  u8 ClimbSideTimer;
  u8 BowserFireBreathTimer;
  u8 StompTimer;
  u8 AirBubbleTimer;
  u8 UnusedTimer1;
  u8 UnusedTimer2;
  u8 ScrollIntervalTimer;
  u8 BrickCoinTimer;
  u8 InjuryTimer;
  u8 StarInvincibleTimer;
  u8 ScreenTimer;
  u8 WorldEndTimer;
  u8 DemoTimer;
  u8 UnusedTimer3;

  u8 PseudoRandomBitReg[7];

  u8 MusicOffset_Noise;
  enum SMB_musicevent EventMusicBuffer;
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
  enum SMB_musicarea AreaMusicBuffer_Alt;
  bool PauseModeFlag;            // If the music is paused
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
  union {
    u8 BlueColorOfs;
    u8 MRetainerOffset;
  };
  union {
    u8 BlueDelayFlag;
    u8 CurrentFlashMRet;
  };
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

  // SMB2J ending alternate sound engine only

  bool AltSoundEngineLoaded;
  bool Sm2Data3Loaded;

  // Used by the test runner only.
  // When it's set, the test runner ignores certain values in memory.
  // This is set from the start of the SMB2J ending sequence, until the title screen or "Fantasy World 9" screen.
  // The original SMB2J ending sequence reuses memory from other parts of the game.
  // However, this port separates them into distinct variables, so the tests on them will fail.
  // The game doesn't read the reused memory during this moment, so it doesn't affect the correctness of the game.
  bool Testrunner_Smb2jMemoryTainted;

  const u8 *MusicData_smb2jalt;
  u8 MusicOffset_Noise_smb2jalt;
  u8 MusicOffset_Square1_smb2jalt;
  u8 MusicOffset_Square2_smb2jalt;
  u8 MusicOffset_Triangle_smb2jalt;
  u8 NoiseDataLoopbackOfs_smb2jalt;
  u8 Noise_BeatLenCounter_smb2jalt;
  u8 NoteLengthTblAdder_smb2jalt;
  u8 Squ1_EnvelopeDataCtrl_smb2jalt;
  u8 Squ1_NoteLenCounter_smb2jalt;
  u8 Squ2_EnvelopeDataCtrl_smb2jalt;
  u8 Squ2_NoteLenBuffer_smb2jalt;
  u8 Squ2_NoteLenCounter_smb2jalt;
  u8 Tri_NoteLenBuffer_smb2jalt;
  u8 Tri_NoteLenCounter_smb2jalt;


  const u8 *FDSSND_VolumeEnvData;
  const u8 *FDSSND_SweepModData;
  u8 FDSSND_LenCounter;
  u8 FDSSND_LenBuffer;
  u8 FDSSND_MasterEnvTimer;
  u8 FDSSND_ModTableNumber;
  u8 FDSSND_MasterEnvSet;
  u8 FDSSND_VolumeEnvTimer;
  u8 FDSSND_VolumeEnvOffset;
  u8 FDSSND_SweepModTimer;
  u8 FDSSND_SweepModOffset;
  enum SMB_musicarea AltMusicBuffer;
  u8 PatternNumber;
  u8 MusicOffset_FDSSND;

  // Leaves positions - SMB2J only
  // Note: The original SMB2J would modify the lookups.
  // This port treats them as variables.

  u8 LeavesXPos[12];
  u8 LeavesYPos[12];

  // SMB2J only. The original game modifies an instruction opcode
  u8 PhysicsInstructionOpcode;

  // SMB2J only. The original game modifies an instruction operand
  u8 PiranhaPlantCompareOperand;

  // SMB2J only
  u8 GamesBeatenCount;
};

#endif
