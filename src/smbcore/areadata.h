#ifndef SMBCORE_AREADATA_H
#define SMBCORE_AREADATA_H

#include "base_public.h"
#include "consts.h"

struct area_parser_ctx;

void parse_areadata(struct SMB_area *area, const u8 *areadata);
void areaobject_deserialize(struct SMB_areaobject *obj, const u8 data0, const u8 data1, struct area_parser_ctx *ctx);

#endif
