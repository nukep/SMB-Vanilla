#ifndef SMBCORE_AREADATA_H
#define SMBCORE_AREADATA_H

#include "base_public.h"
#include "consts.h"

void parse_areadata(struct SMB_area *area, const u8 *areadata);
void areaobject_deserialize(struct SMB_areaobject *obj, const u8 data0, const u8 data1);

#endif
