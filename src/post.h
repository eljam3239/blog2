#ifndef POST_H
#define POST_H

#include <stddef.h>

#include "buf.h"

typedef struct {
	Buf source;             /* the whole .md file, owns all body memory */
	char *slug;             /* filename without .md */
	char *title;            /* frontmatter title, or the slug */
	char *date;             /* frontmatter date, "" when absent */
	char *excerpt;          /* frontmatter excerpt, NULL when absent */
	const char *body;       /* points into source, past the frontmatter */
	size_t body_len;
} Post;

/* Loads and parses `path`. Returns 0 on success, -1 if the file is unreadable. */
int post_load(Post *p, const char *path, const char *slug);
void post_free(Post *p);

/* Newest first; posts without a date sort last. Suitable for qsort. */
int post_cmp_newest(const void *a, const void *b);

/* Appends "April 17, 2025" for "2025-04-17", or the raw string if it does not
   parse as an ISO date. */
void post_date_human(Buf *out, const char *date);

#endif
