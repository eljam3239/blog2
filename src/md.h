#ifndef MD_H
#define MD_H

#include <stddef.h>

#include "buf.h"

/* Renders markdown `src` (length `len`) as HTML, appended to `out`. */
void md_render(Buf *out, const char *src, size_t len);

/* Renders a single run of inline markdown (emphasis, code, links). */
void md_render_inline(Buf *out, const char *s, size_t n);

/* Appends `s` with &, < and > escaped, for use as element text. */
void md_escape(Buf *out, const char *s, size_t n);

/* Same, and also escapes ", for use inside a double-quoted attribute. */
void md_escape_attr(Buf *out, const char *s, size_t n);

/* Appends a url-and-id-safe slug of `s`: lowercase, alphanumerics kept,
   every other run collapsed to a single '-'. */
void md_slug(Buf *out, const char *s, size_t n);

/* Appends plain, escaped text from the first paragraph of `src`, truncated to
   roughly `max_chars` on a word boundary. Used for index page excerpts. */
void md_excerpt(Buf *out, const char *src, size_t len, size_t max_chars);

#endif
