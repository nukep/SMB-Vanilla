#ifndef SMBCORE_CONSTS2_H
#define SMBCORE_CONSTS2_H

#include "base.h"
#include "consts.h"

// The original reuses the green koopa value for EnemyFrenzyQueue
#define FRENZYQUEUE_EMPTY A_GREEN_KOOPA

// The original reuses the green koopa value for EnemyFrenzyBuffer
#define FRENZYBUFFER_EMPTY A_GREEN_KOOPA

static inline bool is_gameroutine_valid(const u8 gr) {
  return gr <= GR_FIREFLOWER;
}

static inline bool is_areatype_valid(const u8 areatype) {
  return areatype <= AREA_CASTLE;
}

#endif
