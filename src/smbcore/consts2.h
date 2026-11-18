#ifndef SMBCORE_CONSTS2_H
#define SMBCORE_CONSTS2_H

#include "base.h"
#include "consts.h"

// The original reuses the green koopa value for EnemyFrenzyQueue
#define FRENZYQUEUE_EMPTY A_GREEN_KOOPA

// The original reuses the green koopa value for EnemyFrenzyBuffer
#define FRENZYBUFFER_EMPTY A_GREEN_KOOPA

enum screenroutinetask {
  SRT_UNK_0=125,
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
  SRT_W8SMB2J_UNK_0=150,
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
