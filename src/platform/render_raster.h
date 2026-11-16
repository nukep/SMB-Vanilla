#ifndef RENDER_RASTER
#define RENDER_RASTER

#include "smbcore/api.h"
#include "smbcore/base_public.h"

struct SMBraster;

usize SMBraster_sizeof(void);

SMB_BOOLFUNC bool SMBraster_init(struct SMBraster *r);
void SMBraster_deinit(struct SMBraster *r);

// Upload a list of 64 RGB values. The data is copied.
void SMBraster_provide_palette_lookup(struct SMBraster *r, const u8 *rgb);

void SMBraster_update_palette(struct SMBraster *r, const u8 *palette_indices);
void SMBraster_update_pattern_tables(struct SMBraster *r, const struct SMB_patternlist *patternlist);
void SMBraster_draw_tile(struct SMBraster *r, const struct SMB_tile *tile);

void SMBraster_set_buffer(struct SMBraster *r, u8 *rgb_pixels, int stride);
void SMBraster_clear(struct SMBraster *r);

// Allocates and initializes a SMBraster object.
// Returns a valid pointer, or nullptr if it failed.
static inline struct SMBraster *SMBraster_create(){
  SMB_API_CREATE_IMPL(SMBraster, (obj))
}

// Deinitializes and frees a SMBraster object.
// If the object is nullptr, it does nothing.
static inline void SMBraster_destroy(struct SMBraster *obj) {
  SMB_API_DESTROY_IMPL(SMBraster)
}

#endif
