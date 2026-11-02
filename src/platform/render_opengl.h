#ifndef RENDER_OPENGL
#define RENDER_OPENGL

#include "smbcore/base_public.h"

struct SMBgl;

size_t SMBgl_size(void);

typedef void (*SMBgl_functionptr_f)(void);
typedef SMBgl_functionptr_f SMBgl_GetProcAddress_f(const char *name);

SMB_BOOLFUNC bool SMBgl_init(struct SMBgl *gl, SMBgl_GetProcAddress_f get_proc_address);
void SMBgl_fini(struct SMBgl *gl);

// Upload a list of 64 RGB values. The data is copied.
void SMBgl_provide_palette_lookup(struct SMBgl *gl, const unsigned char *rgb);

void SMBgl_update_palette(struct SMBgl *gl, const unsigned char *palette_indices);
void SMBgl_update_pattern_tables(struct SMBgl *gl, const unsigned char *chrrom);
void SMBgl_draw_tile(struct SMBgl *gl, const struct SMB_tile tile);

SMB_BOOLFUNC bool SMBgl_render_frame(struct SMBgl *gl);

#endif
