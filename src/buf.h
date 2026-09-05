#ifndef BUF_H
#define BUF_H

#include <stddef.h>

/* A growable byte buffer. Always NUL-terminated so `data` can be passed
   anywhere a C string is expected. */
typedef struct {
	char *data;
	size_t len;
	size_t cap;
} Buf;

void buf_init(Buf *b);
void buf_free(Buf *b);
void buf_reset(Buf *b);
void buf_write(Buf *b, const char *bytes, size_t n);
void buf_puts(Buf *b, const char *s);
void buf_putc(Buf *b, char c);
void buf_printf(Buf *b, const char *fmt, ...);

/* Reads a whole file into `b`. Returns 0 on success, -1 on failure. */
int buf_read_file(Buf *b, const char *path);

/* Writes `b` to `path`, creating it. Returns 0 on success, -1 on failure. */
int buf_write_file(const Buf *b, const char *path);

#endif
