#ifndef SMBCORE_CTX_H
#define SMBCORE_CTX_H

#ifdef __cplusplus
extern "C" {
#endif

#include "api.h"
#include "base.h"

#include "interface.h"

#ifdef SMB1_MODE
#include "smb1.h"
#endif

#ifdef SMB2J_MODE
#include "smb2j.h"
#endif

#include "consts_redefs.h"
#include "vars_redefs.h"
#include "consts.h"
#include "consts2.h"
#include "tiles.h"
#include "types.h"
#include "drawlist.h"
#include "util.h"

#ifdef __cplusplus
}
#endif

#endif
