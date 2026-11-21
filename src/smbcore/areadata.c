#include "areadata.h"
#include "interface.h"

struct area_parser_ctx {
  u8 page;
  bool page_sel;
};

void parse_areadata(struct SMB_area *area, const u8 *areadata) {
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
    .page_sel = false
  };

  for (usize i = 0; i < num_objects; i++) {
    const u8 data0 = *areadata++;
    const u8 data1 = *areadata++;

    areaobject_deserialize(&objects[i], data0, data1, &ctx);
  }

  area->num_objects = num_objects;
  area->objects = objects;
}


void areaobject_deserialize(struct SMB_areaobject *obj, const u8 data0, const u8 data1, struct area_parser_ctx *ctx) {
  struct area_parser_ctx tmpctx = { .page=0, .page_sel=false };
  if (ctx == nullptr) {
    // temporary
    ctx = &tmpctx;
  }

  const bool next_page = (data1 & 0x80) != 0;

  obj->kind = AO_INVALID;
  obj->mt_y = data0 & 0xf;
  obj->next_page = next_page;

  poison_u8(obj->attr);

  obj->attr = data1 & 0x7f;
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
      break;
    }

    case 1:
      obj->kind = AO_AREASTYLE;
      obj->attr = data1 & 0x7f;
      break;
    case 2:
      obj->kind = AO_ROWOFBRICKS;
      obj->attr = data1 & 0x7f;
      break;
    case 3:
      obj->kind = AO_ROWOFSOLIDBLOCKS;
      obj->attr = data1 & 0x7f;
      break;
    case 4:
      obj->kind = AO_ROWOFCOINS;
      obj->attr = data1 & 0x7f;
      break;
    case 5:
      obj->kind = AO_COLUMNOFBRICKS;
      obj->attr = data1 & 0x7f;
      break;
    case 6:
      obj->kind = AO_COLUMNOFSOLIDBLOCKS;
      obj->attr = data1 & 0x7f;
      break;
    case 7:
      obj->kind = AO_VERTICALPIPE;
      obj->attr = data1 & 0x7f;
      break;
    }

  } else if (mt_y == 0xc) {

    switch ((data1 >> 4) & 7) {
    case 0:
      obj->kind = AO_HOLE;
      obj->attr = data1 & 0x7f;
      break;
    case 1:
      obj->kind = AO_PULLEYROPE;
      obj->attr = data1 & 0x7f;
      break;
    case 2:
      obj->kind = AO_BRIDGE_HIGH;
      obj->attr = data1 & 0x7f;
      break;
    case 3:
      obj->kind = AO_BRIDGE_MIDDLE;
      obj->attr = data1 & 0x7f;
      break;
    case 4:
      obj->kind = AO_BRIDGE_LOW;
      obj->attr = data1 & 0x7f;
      break;
    case 5:
      obj->kind = AO_HOLE_WATER;
      obj->attr = data1 & 0x7f;
      break;
    case 6:
      obj->kind = AO_QUESTIONBLOCKROW_HIGH;
      obj->attr = data1 & 0x7f;
      break;
    case 7:
      obj->kind = AO_QUESTIONBLOCKROW_LOW;
      obj->attr = data1 & 0x7f;
      break;
    }

  } else if (mt_y == 0xd) {

    enum SMB_areaobject_kind kind = AO_INVALID;

    if ((data1 & 0x40) == 0) {
      kind = AO_GOTOPAGE;
      // next_page takes priority
      if (!next_page) {
        ctx->page_sel = true;
        ctx->page = data1 & 0x1f;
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
          case 0x0c: kind = AO_ALTERAREAATTRIBUTES_GLITCH; break;
        }
      } else {
        switch (data1 & 0x3f) {
          case 0x0c: kind = AO_WINDON; break;
          case 0x0d: kind = AO_WINDOFF; break;
                     // not encountered normally, but here as an edge case
          case 0x0e: kind = AO_ALTERAREAATTRIBUTES_GLITCH; break;
        }
      }
    }

    obj->kind = kind;

  } else if (mt_y == 0xe) {

    obj->kind = AO_ALTERAREAATTRIBUTES;

  } else if (mt_y == 0xf) {

    switch ((data1 >> 4) & 7) {
    case 0:
      obj->kind = AO_ENDLESSROPE;
      obj->attr = data1 & 0x7f;
      break;
    case 1:
      obj->kind = AO_BALANCEPLATROPE;
      obj->attr = data1 & 0x7f;
      break;
    case 2:
      obj->kind = AO_CASTLEOBJECT;
      obj->attr = data1 & 0x7f;
      break;
    case 3:
      obj->kind = AO_STAIRCASEOBJECT;
      obj->attr = data1 & 0x7f;
      break;
    case 4:
      obj->kind = AO_EXITPIPE;
      obj->attr = data1 & 0x7f;
      break;
    case 5:
      obj->kind = AO_FLAGBALLS;
      obj->attr = data1 & 0x7f;
      break;
    }

    if (SMB1_ONLY) {
      switch ((data1 >> 4) & 7) {
      // items after this point are not encountered normally,
      // but are here as an edge case
      case 6:
        obj->kind = AO_QB_POWERUP;
        obj->attr = data1 & 0x7f;
        break;
      case 7:
        obj->kind = AO_QB_1COIN;
        obj->attr = data1 & 0x7f;
        break;
      }
    } else {
      switch ((data1 >> 4) & 7) {
      case 6:
        obj->kind = AO_UPSIDEDOWNPIPE_HIGH;
        obj->attr = data1 & 0x7f;
        break;
      case 7:
        obj->kind = AO_UPSIDEDOWNPIPE_LOW;
        obj->attr = data1 & 0x7f;
        break;
      }
    }

  }

  if (!ctx->page_sel) {
    if (next_page) {
      ctx->page_sel = true;
      ctx->page += 1;
    }
  }


  obj->mt_x = ctx->page * 16 + (data0 >> 4);

  ctx->page_sel = false;
}

