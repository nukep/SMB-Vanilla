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
#include "smb1_romarrays.h"
#endif

#ifdef SMB2J_MODE
#include "smb2j.h"
#include "smb2j_romarrays.h"
#endif

#include "vars_redefs.h"
#include "consts.h"
#include "types.h"
#include "drawlist.h"

#ifdef __cplusplus
}
#endif

#endif
