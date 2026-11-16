#ifndef RENDER_OPENGL
#define RENDER_OPENGL

#include "smbcore/api.h"

struct SMBgl;

usize SMBgl_sizeof(void);

typedef void (*SMBgl_functionptr_f)(void);
typedef SMBgl_functionptr_f SMBgl_GetProcAddress_f(const char *name);

SMB_BOOLFUNC bool SMBgl_init(struct SMBgl *gl, SMBgl_GetProcAddress_f get_proc_address);
void SMBgl_deinit(struct SMBgl *gl);

// Upload a list of 64 RGB values. The data is copied.
void SMBgl_provide_palette_lookup(struct SMBgl *gl, const u8 *rgb);

void SMBgl_update_palette(struct SMBgl *gl, const u8 *palette_indices);
void SMBgl_update_pattern_tables(struct SMBgl *gl, const struct SMB_patternlist *patternlist);
void SMBgl_draw_tile(struct SMBgl *gl, const struct SMB_tile *tile);

SMB_BOOLFUNC bool SMBgl_render_frame(struct SMBgl *gl);

// Allocates and initializes a SMBgl object.
// Returns a valid pointer, or nullptr if it failed.
static inline struct SMBgl *SMBgl_create(SMBgl_GetProcAddress_f get_proc_address){
  SMB_API_CREATE_IMPL(SMBgl, (obj, get_proc_address))
}

// Deinitializes and frees a SMBgl object.
// If the object is nullptr, it does nothing.
static inline void SMBgl_destroy(struct SMBgl *obj) {
  SMB_API_DESTROY_IMPL(SMBgl)
}

#endif
