// Functions to render SMB to a 256x240 RGB buffer in software.
// About as simple as it gets.

#include "smbcore/api.h"
#include "render_raster.h"

#include <string.h>

struct pixel {
  u8 r,g,b;
};

struct pattern {
  u8 val[8][8];
};

struct SMBraster {
  struct pixel *pixels;
  usize pixels_stride;
  u8 palette_indices[32];
  struct pixel palette[0x40];

  usize num_patterns;
  struct pattern *patterns;
};

usize SMBraster_sizeof(void) {
  return sizeof(struct SMBraster);
}

bool SMBraster_init(struct SMBraster *r) {
  memset(r, 0, sizeof(struct SMBraster));
  return true;
}
void SMBraster_deinit(struct SMBraster *r) {
  if (r->patterns) {
    free(r->patterns);
  }
}

// Upload a list of 64 RGB values. The data is copied.
void SMBraster_provide_palette_lookup(struct SMBraster *r, const u8 *rgb) {
  memcpy(r->palette, rgb, sizeof(r->palette));
}

void SMBraster_update_palette(struct SMBraster *r, const u8 *palette_indices) {
  memcpy(r->palette_indices, palette_indices, 32);
}

void SMBraster_update_pattern_tables(struct SMBraster *r, const struct SMB_patternlist *pl) {
  if (r->patterns) {
    free(r->patterns);
  }

  const usize num_patterns = pl->num_patterns;

  r->num_patterns = num_patterns;
  r->patterns = malloc(sizeof(r->patterns[0]) * num_patterns);

  if (!r->patterns) {
    // Silently fail, have no patterns
    r->num_patterns = 0;
    return;
  }

  for (usize tileidx = 0; tileidx < num_patterns; tileidx++) {
    const struct SMB_pattern *pattern = &pl->patterns[tileidx];

    struct pattern *t = &r->patterns[tileidx];

    for (int i = 0; i < 8; i++) {
      for (int j = 0; j < 8; j++) {
        t->val[i][j] = pattern->pixel[i][j];
      }
    }
  }
}

void SMBraster_draw_tile(struct SMBraster *r, const struct SMB_tile *tile) {
  if (!r->pixels) {
    return;
  }

  if (tile->tileidx >= r->num_patterns) {
    return;
  }

  for (int i = 0; i < 8; i++) {
    for (int j = 0; j < 8; j++) {
      int ii = i;
      int jj = j;
      if (tile->flip_horz) {
        jj = 7 - jj;
      }
      if (tile->flip_vert) {
        ii = 7 - ii;
      }
      jj += tile->x;
      ii += tile->y;
      if (ii < 0 || ii >= 240) {
        continue;
      }
      if (jj < 0 || jj >= 256) {
        continue;
      }

      struct pixel *p = r->pixels + jj + ii * r->pixels_stride;
      u8 v = r->patterns[tile->tileidx].val[i][j];
      if (v == 0) {
        continue;
      }

      *p = r->palette[r->palette_indices[tile->paletteidx * 4 + v] & 0x3F];
    }
  }
}


void SMBraster_set_buffer(struct SMBraster *r, u8 *rgb_pixels, int stride) {
  r->pixels = (struct pixel *)rgb_pixels;
  r->pixels_stride = stride;
}

void SMBraster_clear(struct SMBraster *r) {
  // fill every pixel with the background color
  for (int i = 0; i < 256*240; i++) {
    r->pixels[i] = r->palette[r->palette_indices[0x10]];
  }
}
