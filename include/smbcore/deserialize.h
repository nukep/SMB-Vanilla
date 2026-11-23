#ifndef SMBCORE_DESERIALIZE_H
#define SMBCORE_DESERIALIZE_H

#include "base_public.h"
#include "consts.h"
#include "vars.h"

enum SMB_metatile SMB_metatile_deserialize_smb1(const u8 val);
enum SMB_metatile SMB_metatile_deserialize_smb2j(const u8 val);
enum SMB_powerup SMB_powerup_deserialize(const u8 val);
enum SMB_playerstate SMB_playerstate_deserialize(const u8 val);
enum SMB_sound_sq1 SMB_sound_sq1_deserialize(const u8 val);
enum SMB_sound_sq2 SMB_sound_sq2_deserialize(const u8 val);
enum SMB_musicevent SMB_musicevent_deserialize(const u8 val);
enum SMB_musicarea SMB_musicarea_deserialize(const u8 val);
enum SMB_starflagtask SMB_starflagtask_deserialize(const u8 val);
enum SMB_opermode SMB_opermode_deserialize(const u8 val);
enum SMB_vram_addrctrl SMB_vram_addrctrl_deserialize(const u8 val);
enum SMB_playerstatus SMB_playerstatus_deserialize(const u8 val);
enum SMB_areatype SMB_areatype_deserialize(const u8 val);
enum SMB_actor_kind SMB_actor_kind_deserialize_smb1(const u8 val);
enum SMB_actor_kind SMB_actor_kind_deserialize_smb2j(const u8 val);
u8 SMB_actor_kind_serialize_smb1(const enum SMB_actor_kind val);
u8 SMB_actor_kind_serialize_smb2j(const enum SMB_actor_kind val);
enum SMB_block_state SMB_block_state_deserialize(const u8 val);
enum SMB_gameroutine SMB_gameroutine_deserialize(const u8 val);
enum SMB_sound_noise SMB_sound_noise_deserialize(const u8 val);
enum SMB_tilesprite SMB_tilesprite_deserialize_smb1(const u8 val);
enum SMB_tilesprite SMB_tilesprite_deserialize_smb2j(const u8 val);
u8 SMB_tilesprite_serialize_smb1(const enum SMB_tilesprite val);
u8 SMB_tilesprite_serialize_smb2j(const enum SMB_tilesprite val);

#endif

