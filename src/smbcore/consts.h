#ifndef SMBCORE_CONSTS_H
#define SMBCORE_CONSTS_H

#include "base.h"

struct SMB_consts_boundedarray {
  const u8 *data;
  usize size;
};

struct SMB_consts_boundedarray_mutable {
  u8 *data;
  usize size;
};

struct SMB_consts {
  // Temporary, used for rom_ptr() lookups
  const u8 *rom;

  // Temporary, used for rom_ptr() lookups
  usize offset1, offset2, offset3, offset4;
  usize org1, org2, org3, org4;

  struct SMB_consts_boundedarray array_VRAM_AddrTable_Low;
  struct SMB_consts_boundedarray array_VRAM_AddrTable_High;
  struct SMB_consts_boundedarray array_DemoActionData;
  struct SMB_consts_boundedarray array_DemoTimingData;
  struct SMB_consts_boundedarray array_WarpZoneNumbers;
  struct SMB_consts_boundedarray array_MetatileGraphics_Low;
  struct SMB_consts_boundedarray array_MetatileGraphics_High;

  struct SMB_consts_boundedarray array_HalfwayPageNybbles;
  struct SMB_consts_boundedarray array_StaircaseHeightData;
  struct SMB_consts_boundedarray array_StaircaseRowData;
  struct SMB_consts_boundedarray array_AreaDataOfsLoopback;

  struct SMB_consts_boundedarray array_WorldAddrOffsets;
  struct SMB_consts_boundedarray array_AreaAddrOffsets;
  struct SMB_consts_boundedarray array_EnemyAddrHOffsets;
  struct SMB_consts_boundedarray array_EnemyDataAddrLow;
  struct SMB_consts_boundedarray array_EnemyDataAddrHigh;
  struct SMB_consts_boundedarray array_EnemyDataAddrs;    // smb2j
  struct SMB_consts_boundedarray array_AreaDataHOffsets;
  struct SMB_consts_boundedarray array_AreaDataAddrLow;
  struct SMB_consts_boundedarray array_AreaDataAddrHigh;
  struct SMB_consts_boundedarray array_AreaDataAddrs;     // smb2j

  // smb2j worlds a-d
  struct SMB_consts_boundedarray array_WorldAddrOffsets_wAtoD;
  struct SMB_consts_boundedarray array_AreaAddrOffsets_wAtoD;
  struct SMB_consts_boundedarray array_EnemyAddrHOffsets_wAtoD;
  struct SMB_consts_boundedarray array_EnemyDataAddrs_wAtoD;
  struct SMB_consts_boundedarray array_AreaDataHOffsets_wAtoD;
  struct SMB_consts_boundedarray array_AreaDataAddrs_wAtoD;

  struct SMB_consts_boundedarray array_Hidden1UpCoinAmts;

  struct SMB_consts_boundedarray array_LoopCmdWorldNumber;
  struct SMB_consts_boundedarray array_LoopCmdPageNumber;
  struct SMB_consts_boundedarray array_LoopCmdYPosition;

  struct SMB_consts_boundedarray array_BowserIdentities;

  struct SMB_consts_boundedarray array_EnemyGraphicsTable;

  struct SMB_consts_boundedarray array_MusicHeaderData;
  struct SMB_consts_boundedarray array_MusicLengthLookupTbl;

  struct SMB_consts_boundedarray array_EndOfCastleMusicEnvData;
  struct SMB_consts_boundedarray array_AreaMusicEnvData;
  struct SMB_consts_boundedarray array_WaterEventMusEnvData;


  // SMB2J only

  // VRAM addr ctrl memory
  struct SMB_consts_boundedarray_mutable array_ThankYouMessage;
  struct SMB_consts_boundedarray_mutable array_MenuCursorTemplate;
  struct SMB_consts_boundedarray_mutable array_TitleScreenGfxData;
  struct SMB_consts_boundedarray_mutable array_ThankYouMessageFinal;
  struct SMB_consts_boundedarray_mutable array_HurrahMsg;

  struct SMB_consts_boundedarray array_VRAM_AddrTable;

  struct SMB_consts_boundedarray array_MultiLoopCount;

  struct SMB_consts_boundedarray array_MenuCursorTiles;
  struct SMB_consts_boundedarray array_PlayerNameMario;
  struct SMB_consts_boundedarray array_PlayerNameLuigi;

  struct SMB_consts_boundedarray array_EndPlayerName_Mario;
  struct SMB_consts_boundedarray array_EndPlayerName_Luigi;
  struct SMB_consts_boundedarray array_ModTableData;
  struct SMB_consts_boundedarray array_MusicHeaderData_smb2jalt;
  struct SMB_consts_boundedarray array_VictoryMusEnvData;
  struct SMB_consts_boundedarray array_WaveformEntries;
  struct SMB_consts_boundedarray array_AltSound_MusicLengthLookupTbl;
  struct SMB_consts_boundedarray array_AltHard_EnemyAddrHOffsets;
  struct SMB_consts_boundedarray array_AltHard_EnemyDataAddrs;
  struct SMB_consts_boundedarray array_AltHard_AreaDataHOffsets;
  struct SMB_consts_boundedarray array_AltHard_AreaDataAddrs;
  struct SMB_consts_boundedarray array_AtoDHalfwayPages;
};

struct SMB_music_pattern {
  const u8 *note_length_lookups;
  const u8 *note_length_lookups_faster;
  const u8 *triangle;
  const u8 *square1;
  const u8 *square2;
  const u8 *noise;
};

struct SMB_area {
  u8 area_type;
  u8 area_pointer;
  u8 area_loffset;
  bool intermission;
  const u8 *area_data;
  const u8 *enemy_data;
};


enum SMB_actor_id {
  A_GREEN_KOOPA=0,
  A_RED_KOOPA_GREENLIKE,        // red, but falls off ledges
  A_BUZZY_BEETLE,
  A_RED_KOOPA,
  A_PIRANHA_PLANT_SMB2J,
  A_HAMMER_BRO,
  A_GOOMBA,
  A_BLOOBER,
  A_BULLET_BILL,
  A_GREEN_PARATROOPA_INPLACE,   // flies in place (doesn't move)
  A_CHEEPCHEEP_GRAY,
  A_CHEEPCHEEP_RED,
  A_PODOBOO,
  A_PIRANHA_PLANT,
  A_GREEN_PARATROOPA,           // hops horizontally
  A_RED_PARATROOPA,             // flies vertically
  A_GREEN_PARATROOPA_HORIZONTAL,
  A_LAKITU,
  A_SPINY,
  A_UNK_0x13,                   // corrupted graphics
  A_FLYING_CHEEPCHEEP,
  A_BOWSER_FLAME,
  A_FIREWORKS,
  A_BULLET_BILL_OR_CHEEPCHEEP_FRENZY,
  A_STOP_FRENZY,
  A_UNK_0x19,
  A_UNK_0x1A,
  A_FIREBAR_1,
  A_FIREBAR_2,
  A_FIREBAR_3,
  A_FIREBAR_4,
  A_FIREBAR_5,
  A_FIREBAR_6,
  A_FIREBAR_7,
  A_FIREBAR_8,
  A_UNK_0x23,
  A_LARGEPLATFORM_BALANCE,
  A_LARGEPLATFORM_Y_MOVING,
  A_LARGEPLATFORM_LIFT1,
  A_LARGEPLATFORM_LIFT2,
  A_LARGEPLATFORM_X_MOVING,
  A_LARGEPLATFORM_DROP,
  A_LARGEPLATFORM_RIGHT,
  A_SMALLPLATFORM_1,
  A_SMALLPLATFORM_2,
  A_BOWSER,
  A_POWERUP,
  A_VINE,
  A_FLAGPOLE,
  A_STARFLAG,
  A_JUMPSPRING,
  A_BULLET_BILL_CANNON,
  A_WARPZONE,
  A_RETAINER,
  A_UNK_0x36,
};

// The original reuses the green koopa value for EnemyFrenzyQueue
#define FRENZYQUEUE_EMPTY A_GREEN_KOOPA

// The original reuses the green koopa value for EnemyFrenzyBuffer
#define FRENZYBUFFER_EMPTY A_GREEN_KOOPA

#include "tiles.h"

enum SMB_block_state {
  BLOCK_STATE_NONE = 0x00,
  BLOCK_STATE_BUMPED_2 = 0x01,
  BLOCK_STATE_SHATTERED_2 = 0x02,
  BLOCK_STATE_BUMPED_1 = 0x11,
  BLOCK_STATE_SHATTERED_1 = 0x12,
};

enum SMB_opermode {
  OM_UNK_0=0,
  OM_UNK_1,
  OM_UNK_2,
  OM_UNK_3,
};

enum opermodetask_0 {
  OMT_0_START=0,
#ifdef SMB1_MODE
  OMT_0_UNK_0=OMT_0_START,
#endif
#ifdef SMB2J_MODE
  OMT_0_UNK_4=OMT_0_START,
  OMT_0_UNK_0,
#endif
  OMT_0_UNK_1,
  OMT_0_UNK_2,
  OMT_0_UNK_3,
#ifdef SMB2J_MODE
  OMT_0_UNK_5,
#endif
  _OMT_0_NUM,
};

enum opermodetask_1 {
  OMT_1_START=0,
#ifdef SMB1_MODE
  OMT_1_UNK_0=OMT_1_START,
#endif
#ifdef SMB2J_MODE
  OMT_1_UNK_4=OMT_1_START,
  OMT_1_UNK_0,
#endif
  OMT_1_UNK_1,
  OMT_1_UNK_2,
  OMT_1_UNK_3,
  _OMT_1_NUM,
};

enum opermodetask_2 {
  OMT_2_UNK_0,
  OMT_2_UNK_1,
  OMT_2_UNK_2,
  OMT_2_UNK_3,
#ifdef SMB2J_MODE
  OMT_2_UNK_5,
#endif
  OMT_2_UNK_4,
  _OMT_2_NUM,
};

enum opermodetask_2_world8_smb2j {
  OMT_2_W8SMB2J_UNK_0 = OMT_2_UNK_0,
  OMT_2_W8SMB2J_UNK_1 = OMT_2_UNK_1,
  OMT_2_W8SMB2J_UNK_2 = OMT_2_UNK_2,

  OMT_2_W8SMB2J_UNK_3 = 3,
  OMT_2_W8SMB2J_UNK_4,
  OMT_2_W8SMB2J_UNK_5,
  OMT_2_W8SMB2J_UNK_6,
  OMT_2_W8SMB2J_UNK_7,
  OMT_2_W8SMB2J_UNK_8,
  OMT_2_W8SMB2J_UNK_9,
  OMT_2_W8SMB2J_UNK_10,
  OMT_2_W8SMB2J_UNK_11,
  OMT_2_W8SMB2J_UNK_12,
  OMT_2_W8SMB2J_UNK_13,
  _OMT_2_W8SMB2J_NUM,
};

enum opermodetask_3 {
  OMT_3_UNK_0,
  OMT_3_UNK_1,
  OMT_3_UNK_2,
  _OMT_3_NUM,
};

enum screenroutinetask {
  SRT_UNK_0,
  SRT_UNK_1,
  SRT_UNK_2,
  SRT_UNK_3,
  SRT_UNK_4,
  SRT_UNK_5,
  SRT_UNK_6,
#ifdef SMB2J_MODE
  SRT_UNK_15,
#endif
  SRT_UNK_7,
  SRT_UNK_8,
  SRT_UNK_9,
  SRT_UNK_10,
  SRT_UNK_11,
  SRT_UNK_12,
  SRT_UNK_13,
  SRT_UNK_14,
};

enum screenroutinetask_world8_smb2j {
  SRT_W8SMB2J_UNK_0,
  SRT_W8SMB2J_UNK_1,
  SRT_W8SMB2J_UNK_2,
  SRT_W8SMB2J_UNK_3,
  SRT_W8SMB2J_UNK_4,
  SRT_W8SMB2J_UNK_5,
  SRT_W8SMB2J_UNK_6,
};


enum SMB_gameroutine {
  GR_UNK_0,
  GR_UNK_1,
  GR_UNK_2,
  GR_UNK_3,
  GR_UNK_4,
  GR_UNK_5,
  GR_UNK_6,
  GR_UNK_7,
  GR_UNK_8,
  GR_UNK_9,
  GR_UNK_10,
  GR_UNK_11,
  GR_UNK_12,
};


static inline bool is_gameroutine_valid(const u8 gr) {
  return gr <= GR_UNK_12;
}

enum SMB_playerstate {
  PLAYERSTATE_UNK_0,
  PLAYERSTATE_UNK_1,
  PLAYERSTATE_UNK_2,
  PLAYERSTATE_UNK_3,
};

enum SMB_playerstatus {
  PLAYERSTATUS_SMALL,
  PLAYERSTATUS_BIG,
  PLAYERSTATUS_FIREFLOWER,
};

enum SMB_powerup {
  POWERUP_MUSHROOM,
  POWERUP_FIREFLOWER,
  POWERUP_STAR,
  POWERUP_1UP,
#ifdef SMB2J_MODE
  POWERUP_POISONSHROOM,
#endif
};

enum SMB_areatype {
  AREA_WATER,
  AREA_GROUND,
  AREA_UNDERGROUND,
  AREA_CASTLE
};

static inline bool is_areatype_valid(const u8 areatype) {
  return areatype <= AREA_CASTLE;
}

enum SMB_starflagtask {
  STARFLAGTASK_UNK_0,
  STARFLAGTASK_UNK_1,
  STARFLAGTASK_UNK_2,
  STARFLAGTASK_UNK_3,
  STARFLAGTASK_UNK_4,
  STARFLAGTASK_UNK_5
};

enum SMB_sound_sq1 {
  SOUND_SQ1_JUMP_SMALL      = 0x80,
  SOUND_SQ1_FLAGPOLE        = 0x40,
  SOUND_SQ1_FIREBALL        = 0x20,
  SOUND_SQ1_PIPE_OR_INJURY  = 0x10,
  SOUND_SQ1_KICK            = 0x08,
  SOUND_SQ1_SWIM_OR_SQUISH  = 0x04,
  SOUND_SQ1_BUMP            = 0x02,
  SOUND_SQ1_JUMP_BIG        = 0x01,
  SOUND_SQ1_NONE            = 0
};

enum SMB_sound_sq2 {
  SOUND_SQ2_BOWSERFALL      = 0x80,
  SOUND_SQ2_1UP             = 0x40,
  SOUND_SQ2_POWERUP_GRAB    = 0x20,
  SOUND_SQ2_TIMER_TICK      = 0x10,
  SOUND_SQ2_KABOOM          = 0x08,
  SOUND_SQ2_VINE            = 0x04,
  SOUND_SQ2_POWERUP_BLOCK   = 0x02,
  SOUND_SQ2_COIN            = 0x01,
  SOUND_SQ2_NONE            = 0
};

enum SMB_sound_noise {
  SOUND_NOISE_SKID           = 0x80,   // SMB2J only
  SOUND_NOISE_WIND           = 0x04,   // SMB2J only
  SOUND_NOISE_BOWSERFLAME    = 0x02,
  SOUND_NOISE_BRICKSHATTER   = 0x01,
  SOUND_NOISE_NONE           = 0
};

enum SMB_musicevent {
  MUSIC_EVENT_STOP           = 0x80,
  MUSIC_EVENT_TIMERUNNINGOUT = 0x40,
  MUSIC_EVENT_LEVELEND       = 0x20,
  MUSIC_EVENT_BOWSERVICTORY  = 0x08,
  MUSIC_EVENT_PRINCESS       = 0x04,
  MUSIC_EVENT_GAMEOVER       = 0x02,
  MUSIC_EVENT_DEATH          = 0x01,
  MUSIC_EVENT_NONE           = 0
};

enum SMB_musicarea {
  MUSIC_AREA_SILENCE     = 0x80,
  MUSIC_AREA_STAR        = 0x40,
  MUSIC_AREA_PIPEINTRO   = 0x20,
  MUSIC_AREA_CLOUD       = 0x10,
  MUSIC_AREA_CASTLE      = 0x08,
  MUSIC_AREA_UNDERGROUND = 0x04,
  MUSIC_AREA_WATER       = 0x02,
  MUSIC_AREA_GROUND      = 0x01,
  MUSIC_AREA_NONE        = 0
};

static inline bool sound_noise_is_valid_smb1(const enum SMB_sound_noise noise) {
  const u8 v = (u8)noise;
  return (v & ~(SOUND_NOISE_BRICKSHATTER | SOUND_NOISE_BOWSERFLAME)) == 0;
}

static inline bool sound_noise_is_valid_smb2j(const enum SMB_sound_noise noise) {
  const u8 v = (u8)noise;
  return (v & ~(SOUND_NOISE_SKID | SOUND_NOISE_WIND | SOUND_NOISE_BRICKSHATTER | SOUND_NOISE_BOWSERFLAME)) == 0;
}

static inline bool musicevent_is_valid(const enum SMB_musicevent music) {
  // Ensure they're mutually exclusive.
  // This is never used as actual bitflags
  return count_bits(music) <= 1 && music != 0x10;
}

static inline bool musicarea_is_valid(const enum SMB_musicarea music) {
  // Ensure they're mutually exclusive.
  // This is never used as actual bitflags
  return count_bits(music) <= 1;
}

#define MUSIC_AREA_SMB2JENDING MUSIC_AREA_GROUND


// SMB2J file identifiers

#define SMB2J_FILE_SAVE 0
#define SMB2J_FILE_MAIN 1
#define SMB2J_FILE_DATA2 2
#define SMB2J_FILE_DATA3 3
#define SMB2J_FILE_DATA4 4
#define SMB2J_FILE_CHAR1 5
#define SMB2J_FILE_CHAR2 6


enum SMB_vram_addrctrl {
  ADDRCTRL_VRAM_BUFFER1 = 0,
  ADDRCTRL_WATERPALETTEDATA,
  ADDRCTRL_GROUNDPALETTEDATA,
  ADDRCTRL_UNDERGROUNDPALETTEDATA,
  ADDRCTRL_CASTLEPALETTEDATA,
  ADDRCTRL_TITLESCREENGFXDATA,

  ADDRCTRL_VRAM_BUFFER2,
  ADDRCTRL_VRAM_BUFFER2_unused,

  ADDRCTRL_BOWSERPALETTEDATA,
  ADDRCTRL_DAYSNOWPALETTEDATA,
  ADDRCTRL_NIGHTSNOWPALETTEDATA,
  ADDRCTRL_MUSHROOMPALETTEDATA,

#ifdef SMB1_MODE
  ADDRCTRL_SMB1_THANKYOUMARIO = 12,
  ADDRCTRL_SMB1_THANKYOULUIGI,
  ADDRCTRL_SMB1_BUTOURPRINCESSISINANOTHERCASTLE,
  ADDRCTRL_SMB1_YOURQUESTISOVER,
  ADDRCTRL_SMB1_WEPRESENTYOUANEWQUEST,
  ADDRCTRL_SMB1_PUSHBUTTONB,
  ADDRCTRL_SMB1_TOSELECTAWORLD,
#endif

#ifdef SMB2J_MODE
  ADDRCTRL_SMB2J_THANKYOUMESSAGE = 12,
  ADDRCTRL_SMB2J_BUTOURPRINCESSISINANOTHERCASTLE,
  ADDRCTRL_SMB2J_UNUSEDATTRIBDATA,

  ADDRCTRL_SMB2J_FINALROOMPALETTE,
  ADDRCTRL_SMB2J_THANKYOUMESSAGEFINAL,
  ADDRCTRL_SMB2J_PEACEISPAVED,
  ADDRCTRL_SMB2J_WITHKINGDOMSAVED,
  ADDRCTRL_SMB2J_HURRAH,
  ADDRCTRL_SMB2J_OURONLYHERO,
  ADDRCTRL_SMB2J_THISENDSYOURTRIP,
  ADDRCTRL_SMB2J_OFALONGFRIENDSHIP,
  ADDRCTRL_SMB2J_POINTSADDED,
  ADDRCTRL_SMB2J_FOREACHPLAYERLEFT,

  ADDRCTRL_SMB2J_DISKERRORMAIN,     // note: unused in this port
  ADDRCTRL_SMB2J_DISKSCREENPALETTE,
  ADDRCTRL_SMB2J_PRINCESSPEACHSROOM,

  ADDRCTRL_SMB2J_MENUCURSORTEMPLATE,

  ADDRCTRL_SMB2J_FANTASYWORLD9,
  ADDRCTRL_SMB2J_SUPERPLAYER,
#endif
};


#endif
