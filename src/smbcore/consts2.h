#ifndef SMBCORE_CONSTS2_H
#define SMBCORE_CONSTS2_H

#include "base.h"
#include "consts.h"

// The original reuses the green koopa value for EnemyFrenzyQueue
#define FRENZYQUEUE_EMPTY A_GREEN_KOOPA

// The original reuses the green koopa value for EnemyFrenzyBuffer
#define FRENZYBUFFER_EMPTY A_GREEN_KOOPA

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
  OMT_2_UNK_5,    // SMB2J only. would come after OMT_2_UNK_3
#endif
  OMT_2_UNK_4,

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
  SRT_UNK_7,
  SRT_UNK_8,
  SRT_UNK_9,
  SRT_UNK_10,
  SRT_UNK_11,
  SRT_UNK_12,
  SRT_UNK_13,
  SRT_UNK_14,

  SRT_UNK_15,   // SMB2J only. would come directly after SRT_UNK_6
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


static inline bool is_gameroutine_valid(const u8 gr) {
  return gr <= GR_UNK_12;
}

static inline bool is_areatype_valid(const u8 areatype) {
  return areatype <= AREA_CASTLE;
}

#endif
