#include "areadata.h"
#include "consts.h"
#include "interface.h"
#include "types.h"

struct area_parser_ctx {
  u8 page;
};

static void areaobject_deserialize(struct SMB_areaobject *obj, const u8 data0, const u8 data1, struct area_parser_ctx *ctx);


void parse_areadata(struct SMB_area *area, const u8 *areadata, const u8 *actordata) {
  area->timer = 0;
  area->player_entrance_ctrl = 0;
  area->background_scenery = 0;
  area->foreground_scenery = 0;
  area->background_color_ctrl = 0;
  area->style = 0;
  area->cloud_type_override = false;
  area->terrain_ctrl = 0;
  area->num_objects = 0;
  area->objects = nullptr;
  area->num_actorobjects = 0;
  area->actorobjects = nullptr;

  const u8 area_data_0 = *areadata++;
  // gg ppp fff

  const u8 area_data_1 = *areadata++;
  // aa bb tttt

  const u8 gg = area_data_0 >> 6;
  const u8 ppp = (area_data_0 & 0x38) >> 3;
  const u8 fff = area_data_0 & 7;

  const u8 aa = area_data_1 >> 6;
  const u8 bb = (area_data_1 & 0x30) >> 4;
  const u8 tttt = area_data_1 & 0xf;

  area->timer = gg;
  area->player_entrance_ctrl = ppp;

  if (fff >= 4) {
    area->foreground_scenery = 0;
    area->background_color_ctrl = fff;
  } else {
    area->foreground_scenery = fff;
    area->background_color_ctrl = 0;
  }

  area->terrain_ctrl = tttt;
  area->background_scenery = bb;

  if (aa == 3) {
    area->style = 0;
    area->cloud_type_override = true;
  } else {
    area->style = aa;
  }

  usize num_objects = 0;

  for (const u8 *tmp_data = areadata; *tmp_data != 0xfd; tmp_data += 2) {
    num_objects += 1;
  }

  struct SMB_areaobject *objects = malloc(num_objects * sizeof(struct SMB_areaobject));

  struct area_parser_ctx ctx = {
    .page = 0,
  };

  for (usize i = 0; i < num_objects; i++) {
    const u8 data0 = *areadata++;
    const u8 data1 = *areadata++;

    areaobject_deserialize(&objects[i], data0, data1, &ctx);
  }

  area->num_objects = num_objects;
  area->objects = objects;

  usize num_actorobjects = 0;
  for (const u8 *tmp_data = actordata; *tmp_data != 0xff; ) {
    num_actorobjects += 1;

    // Each items is 2 bytes, with the sole exception of a "change area" object
    if ((tmp_data[0] & 0xf) == 0xe) {
      tmp_data += 3;
    } else {
      tmp_data += 2;
    }
  }

  struct SMB_area_actorobject *actorobjects = malloc(num_actorobjects * sizeof(struct SMB_area_actorobject));

  bool pagesel = false;
  u8 pageloc = 0;

  for (usize i = 0; i < num_actorobjects; i++) {
    struct SMB_area_actorobject *obj = &actorobjects[i];

    const u8 data0 = *actordata++;
    const u8 data1 = *actordata++;

    const u8 a_x = data0 >> 4;
    const u8 a_y = data0 & 0xf;

    const bool next_page = (data1 & 0x80) != 0;

    if (!pagesel) {
      if (next_page) {
        pagesel = true;
        pageloc += 1;
      }

      if (!next_page && a_y == 0xf) {
        pagesel = true;
        pageloc = data1 & 0x3f;

        // HACKHACKHACK
        // Should be handled better
        i -= 1;
        num_actorobjects -= 1;
        continue;
      }
    }

    obj->x = pageloc * 0x100 + a_x * 16;
    obj->y = 0x100 + a_y * 16;

    if (a_y == 0xe) {
      const u8 data2 = *actordata++;

      obj->kind = AOA_JUMP;
      obj->world_number = data2 >> 5;
      obj->entrance_page = data2 & 0x1f;
      obj->area_pointer = data1;
    } else {
      obj->kind = AOA_ACTOR;
      obj->hardmode = (data1 & 0x40) != 0;
      obj->num_actors = 1;

      const u8 raw = data1 & 0x3f;

      if (raw >= 0x37 && raw <= 0x3e) {
        // 0..7 inclusive
        const u8 group_data = raw - 0x37;

        enum SMB_actor_kind kind = (group_data & 4) ? A_GREEN_KOOPA : A_GOOMBA;
        const u16 y = (group_data & 2) ? 0x170 : 0x1b0;
        const u8 num_actors = (group_data & 1) ? 3 : 2;

        obj->actor_kind = kind;
        obj->y = y;
        obj->num_actors = num_actors;
      } else {
        enum SMB_actor_kind kind = actor_id_deserialize(raw);
        obj->actor_kind = kind;
      }
    }

    pagesel = false;
  }

  area->num_actorobjects = num_actorobjects;
  area->actorobjects = actorobjects;
}

void parse_alterarea(struct SMB_areaobject_alterarea *aa, const u8 data1) {
  aa->change_terrain = (data1 & 0x40) == 0;

  if (aa->change_terrain) {
    aa->terrain_ctrl = data1 & 0xf;
    aa->background_scenery = (data1 >> 4) & 0x3;

    // These two are unused
    aa->foreground_scenery = 0;
    aa->background_color_ctrl = 0;
  } else {
    if (data1 & 0x4) {
      aa->foreground_scenery = 0;
      aa->background_color_ctrl = data1 & 0x7;
    } else {
      aa->foreground_scenery = data1 & 0x3;
      aa->background_color_ctrl = 0;
    }
  }
}


static void areaobject_deserialize(struct SMB_areaobject *obj, const u8 data0, const u8 data1, struct area_parser_ctx *ctx) {
  const bool next_page = (data1 & 0x80) != 0;

  obj->kind = AO_INVALID;
  obj->mt_y = data0 & 0xf;

  poison_u8(obj->length);

  const u8 mt_y = obj->mt_y;

  if (mt_y < 0xc) {

    switch ((data1 >> 4) & 7) {
    case 0: {
      // _000 ____
      // Attribute-less objects

      enum SMB_areaobject_kind kind = AO_INVALID;

      if (SMB1_ONLY) {
        switch (data1 & 0xf) {
        case 0x0: kind = AO_QB_POWERUP; break;
        case 0x1: kind = AO_QB_1COIN; break;
        case 0x2: kind = AO_QB_HIDDENCOIN; break;
        case 0x3: kind = AO_QB_HIDDEN1UP; break;
        case 0x4: kind = AO_BRICK_POWERUP; break;
        case 0x5: kind = AO_BRICK_VINE; break;
        case 0x6: kind = AO_BRICK_STAR; break;
        case 0x7: kind = AO_BRICK_COINS; break;
        case 0x8: kind = AO_BRICK_1UP; break;
        case 0x9: kind = AO_WATERPIPE; break;
        case 0xa: kind = AO_EMPTYBLOCK; break;
        case 0xb: kind = AO_JUMPSPRING; break;

        // items after this point are not encountered normally,
        // but are here as an edge case

        case 0xc: kind = AO_INTROPIPE; break;
        case 0xd: kind = AO_FLAGPOLEOBJECT; break;
        case 0xe: kind = AO_BRIDGEAXE; break;
        case 0xf: kind = AO_BRIDGECHAIN; break;
        }
      } else {
        switch (data1 & 0xf) {
        case 0x0: kind = AO_QB_POWERUP; break;
        case 0x1: kind = AO_QB_POISONSHROOM; break;
        case 0x2: kind = AO_QB_1COIN; break;
        case 0x3: kind = AO_QB_HIDDENCOIN; break;
        case 0x4: kind = AO_QB_HIDDEN1UP; break;
        case 0x5: kind = AO_QB_HIDDENPOISONSHROOM; break;
        case 0x6: kind = AO_QB_HIDDENPOWERUP; break;
        case 0x7: kind = AO_BRICK_POWERUP; break;
        case 0x8: kind = AO_BRICK_POISONSHROOM; break;
        case 0x9: kind = AO_BRICK_VINE; break;
        case 0xa: kind = AO_BRICK_STAR; break;
        case 0xb: kind = AO_BRICK_COINS; break;
        case 0xc: kind = AO_BRICK_1UP; break;
        case 0xd: kind = AO_WATERPIPE; break;
        case 0xe: kind = AO_EMPTYBLOCK; break;
        case 0xf: kind = AO_JUMPSPRING; break;
        }
      }

      obj->kind = kind;
      obj->length = 0;
      break;
    }

    case 1:
      obj->kind = AO_LEDGE_OR_CANNON;
      obj->length = data1 & 0xf;
      break;
    case 2:
      obj->kind = AO_ROWOFBRICKS;
      obj->length = data1 & 0xf;
      break;
    case 3:
      obj->kind = AO_ROWOFSOLIDBLOCKS;
      obj->length = data1 & 0xf;
      break;
    case 4:
      obj->kind = AO_ROWOFCOINS;
      obj->length = data1 & 0xf;
      break;
    case 5:
      obj->kind = AO_COLUMNOFBRICKS;
      obj->length = data1 & 0xf;
      break;
    case 6:
      obj->kind = AO_COLUMNOFSOLIDBLOCKS;
      obj->length = data1 & 0xf;
      break;
    case 7:
      obj->kind = AO_VERTICALPIPE;
      obj->verticalpipe.decorative = (data1 & 0x08) == 0;
      obj->verticalpipe.length = data1 & 0x7;
      break;
    }

  } else if (mt_y == 0xc) {

    switch ((data1 >> 4) & 7) {
    case 0:
      obj->kind = AO_HOLE;
      obj->length = data1 & 0xf;
      break;
    case 1:
      obj->kind = AO_PULLEYROPE;
      obj->length = data1 & 0xf;
      break;
    case 2:
      obj->kind = AO_BRIDGE_HIGH;
      obj->length = data1 & 0xf;
      break;
    case 3:
      obj->kind = AO_BRIDGE_MIDDLE;
      obj->length = data1 & 0xf;
      break;
    case 4:
      obj->kind = AO_BRIDGE_LOW;
      obj->length = data1 & 0xf;
      break;
    case 5:
      obj->kind = AO_HOLE_WATER;
      obj->length = data1 & 0xf;
      break;
    case 6:
      obj->kind = AO_QUESTIONBLOCKROW_HIGH;
      obj->length = data1 & 0xf;
      break;
    case 7:
      obj->kind = AO_QUESTIONBLOCKROW_LOW;
      obj->length = data1 & 0xf;
      break;
    }

  } else if (mt_y == 0xd) {

    enum SMB_areaobject_kind kind = AO_INVALID;

    if ((data1 & 0x40) == 0) {
      kind = AO_GOTOPAGE;
      // next_page takes priority
      if (!next_page) {
        ctx->page = data1 & 0x1f;
      } else {
        // This never occurs in normal level data.
        // It's possible to set the next_page bit with the AO_GOTOPAGE object through hacks or glitches, though.
        kind = AO_GOTOPAGE_GLITCH;
      }
    } else {
      switch (data1 & 0x3f) {
        case 0x00: kind = AO_INTROPIPE; break;
        case 0x01: kind = AO_FLAGPOLEOBJECT; break;
        case 0x02: kind = AO_BRIDGEAXE; break;
        case 0x03: kind = AO_BRIDGECHAIN; break;
        case 0x04: kind = AO_BRIDGEBLOCK; break;
        case 0x05: kind = AO_SCROLLLOCK_WARP; break;
        case 0x06: kind = AO_SCROLLLOCK; break;
        case 0x07: kind = AO_SCROLLLOCK; break;
        case 0x08: kind = AO_FLYING_CHEEPCHEEPS; break;
        case 0x09: kind = AO_BULLETBILLS_OR_CHEEPCHEEPS; break;
        case 0x0a: kind = AO_STOPFRENZY; break;
        case 0x0b: kind = AO_LOOP; break;
      }

      if (SMB1_ONLY) {
        switch (data1 & 0x3f) {
        // not encountered normally, but here as an edge case
        case 0x0c:
          kind = AO_ALTERAREAATTRIBUTES_GLITCH;
          parse_alterarea(&obj->alterarea, data1);
          break;
        }
      } else {
        switch (data1 & 0x3f) {
          case 0x0c: kind = AO_WINDON; break;
          case 0x0d: kind = AO_WINDOFF; break;
                     // not encountered normally, but here as an edge case
          case 0x0e:
            kind = AO_ALTERAREAATTRIBUTES_GLITCH;
            parse_alterarea(&obj->alterarea, data1);
            break;
        }
      }
    }

    obj->kind = kind;

  } else if (mt_y == 0xe) {

    obj->kind = AO_ALTERAREAATTRIBUTES;

    parse_alterarea(&obj->alterarea, data1);

  } else if (mt_y == 0xf) {

    switch ((data1 >> 4) & 7) {
    case 0:
      obj->kind = AO_ENDLESSROPE;
      obj->length = data1 & 0xf;
      break;
    case 1:
      obj->kind = AO_BALANCEPLATROPE;
      obj->length = data1 & 0xf;
      break;
    case 2:
      obj->kind = AO_CASTLEOBJECT;
      obj->length = data1 & 0xf;
      break;
    case 3:
      obj->kind = AO_STAIRCASEOBJECT;
      obj->length = data1 & 0xf;
      break;
    case 4:
      obj->kind = AO_EXITPIPE;
      obj->length = data1 & 0xf;
      break;
    case 5:
      obj->kind = AO_FLAGBALLS;
      obj->length = data1 & 0xf;
      break;
    }

    if (SMB1_ONLY) {
      switch ((data1 >> 4) & 7) {
      // items after this point are not encountered normally,
      // but are here as an edge case
      case 6:
        obj->kind = AO_QB_POWERUP;
        break;
      case 7:
        obj->kind = AO_QB_1COIN;
        break;
      }
    } else {
      switch ((data1 >> 4) & 7) {
      case 6:
        obj->kind = AO_UPSIDEDOWNPIPE_HIGH;
        obj->length = data1 & 0x7;
        break;
      case 7:
        obj->kind = AO_UPSIDEDOWNPIPE_LOW;
        obj->length = data1 & 0x7;
        break;
      }
    }
  }

  if (next_page) {
    ctx->page += 1;
  }

  obj->mt_x = ctx->page * 16 + (data0 >> 4);
}

