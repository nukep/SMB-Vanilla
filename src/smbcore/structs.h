#ifndef SMBCORE_STRUCTS_H
#define SMBCORE_STRUCTS_H

#include "base.h"

// SOUND

typedef struct struct_az struct_az;

struct struct_az {
  u8 a;
  bool z;
};


typedef struct struct_ay struct_ay;

struct struct_ay {
  u8 a;
  u8 y;
};


typedef struct struct_axy struct_axy;

struct struct_axy {
  u8 a;
  u8 x;
  u8 y;
};


// OTHER

typedef struct struct_ncr00 struct_ncr00;

struct struct_ncr00 {
  bool n;
  bool c;
  u8 r00;
};


typedef struct struct_ayz struct_ayz;

struct struct_ayz {
  u8 a;
  u8 y;
  bool z;
};


typedef struct struct_yc struct_yc;

struct struct_yc {
  u8 y;
  bool c;
};

#endif
