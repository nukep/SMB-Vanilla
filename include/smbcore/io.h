#ifndef SMBCORE_IO_H
#define SMBCORE_IO_H

#include "base_public.h"

struct SMB_istream_class {
  // Reads `size` bytes into `buf`, by reading the stream at address `offset`.
  // Returns true if successful, false on error
  bool (*read)(void *userdata, usize offset, u8 *buf, usize size);

  // Returns the size of the stream.
  usize (*size)(void *userdata);

  // Destroys the userdata of the stream.
  void (*destroy)(void *userdata);
};

struct SMB_istream {
  const struct SMB_istream_class *stream_class;
  void *stream_userdata;
};

// Creates a new stream by opening a read-only file at "path".
// Returns true if successful, false if failure.
SMB_BOOLFUNC bool SMB_istream_file(struct SMB_istream *stream, const char *path);

// Creates a new stream from a read-only buffer.
// The byte buffer is not copied, and must exist for the entire lifetime of the stream.
// Returns true if successful, false if failure.
SMB_BOOLFUNC bool SMB_istream_buffer(struct SMB_istream *stream, const u8 *buf, usize size);

// Reads `size` bytes into `buf`, by reading the stream at address `offset`.
// Returns true if successful, false on error
SMB_BOOLFUNC static inline bool SMB_istream_read(const struct SMB_istream *stream, usize offset, u8 *buf, usize size) {
  return stream->stream_class->read(stream->stream_userdata, offset, buf, size);
}

// Returns the size of the stream.
static inline usize SMB_istream_size(const struct SMB_istream *stream) {
  return stream->stream_class->size(stream->stream_userdata);
}

// Destroys the userdata of the stream.
static inline void SMB_istream_destroy(const struct SMB_istream *stream) {
  return stream->stream_class->destroy(stream->stream_userdata);
}

#endif
