#ifndef PAGE_H
#define PAGE_H

#include <stddef.h>

#include "buf.h"
#include "post.h"

/* Renders the full HTML document for one post. `root` is the relative path
   back to the output root ("" for the index, "../" for a post page). */
void page_render_post(Buf *out, const Post *p);

/* Renders the index: site header plus every post, newest first. */
void page_render_index(Buf *out, const Post *posts, size_t count);

#endif
