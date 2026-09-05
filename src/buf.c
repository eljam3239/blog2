#include "buf.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void die_oom(void)
{
	fprintf(stderr, "ssg: out of memory\n");
	exit(1);
}

void buf_init(Buf *b)
{
	b->data = NULL;
	b->len = 0;
	b->cap = 0;
}

void buf_free(Buf *b)
{
	free(b->data);
	buf_init(b);
}

void buf_reset(Buf *b)
{
	b->len = 0;
	if (b->data)
		b->data[0] = '\0';
}

static void buf_grow(Buf *b, size_t need)
{
	size_t cap;

	if (b->cap >= b->len + need + 1)
		return;

	cap = b->cap ? b->cap : 256;
	while (cap < b->len + need + 1)
		cap *= 2;

	b->data = realloc(b->data, cap);
	if (!b->data)
		die_oom();
	b->cap = cap;
}

void buf_write(Buf *b, const char *bytes, size_t n)
{
	if (n == 0)
		return;
	buf_grow(b, n);
	memcpy(b->data + b->len, bytes, n);
	b->len += n;
	b->data[b->len] = '\0';
}

void buf_puts(Buf *b, const char *s)
{
	buf_write(b, s, strlen(s));
}

void buf_putc(Buf *b, char c)
{
	buf_write(b, &c, 1);
}

void buf_printf(Buf *b, const char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vsnprintf(NULL, 0, fmt, ap);
	va_end(ap);

	if (n < 0)
		return;

	buf_grow(b, (size_t)n);

	va_start(ap, fmt);
	vsnprintf(b->data + b->len, (size_t)n + 1, fmt, ap);
	va_end(ap);

	b->len += (size_t)n;
}

int buf_read_file(Buf *b, const char *path)
{
	FILE *f;
	char chunk[8192];
	size_t n;

	f = fopen(path, "rb");
	if (!f)
		return -1;

	while ((n = fread(chunk, 1, sizeof chunk, f)) > 0)
		buf_write(b, chunk, n);

	if (ferror(f)) {
		fclose(f);
		return -1;
	}
	fclose(f);
	return 0;
}

int buf_write_file(const Buf *b, const char *path)
{
	FILE *f;
	size_t n;

	f = fopen(path, "wb");
	if (!f)
		return -1;

	n = b->len ? fwrite(b->data, 1, b->len, f) : 0;
	if (n != b->len) {
		fclose(f);
		return -1;
	}
	if (fclose(f) != 0)
		return -1;
	return 0;
}
