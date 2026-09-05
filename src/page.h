#ifndef PAGE_H
#define PAGE_H

#include <stddef.h>

#include "buf.h"
#include "post.h"

/* Renders the full HTML document for one post. */
void page_render_post(Buf *out, const Post *p);

/* Renders the home page: tagline, then a compact "Posts" list of titles and
   dates, newest first. */
void page_render_index(Buf *out, const Post *posts, size_t count);

/* Renders the posts page linked from the site nav: the same list, with an
   excerpt under each title. */
void page_render_post_list(Buf *out, const Post *posts, size_t count);

#endif
