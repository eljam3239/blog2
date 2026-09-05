#include "post.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *dup_range(const char *s, size_t n)
{
	char *out = malloc(n + 1);

	if (!out)
		return NULL;
	memcpy(out, s, n);
	out[n] = '\0';
	return out;
}

static size_t trim(const char **s, size_t n)
{
	while (n > 0 && isspace((unsigned char)**s)) {
		(*s)++;
		n--;
	}
	while (n > 0 && isspace((unsigned char)(*s)[n - 1]))
		n--;

	/* Frontmatter values may be quoted; the quotes are not part of the value. */
	if (n >= 2 && ((**s == '"' && (*s)[n - 1] == '"') ||
	               (**s == '\'' && (*s)[n - 1] == '\''))) {
		(*s)++;
		n -= 2;
	}
	return n;
}

/* Consumes a leading `---` frontmatter block, filling in the post's fields.
   Returns the offset of the body within `src`. */
static size_t parse_frontmatter(Post *p, const char *src, size_t len)
{
	size_t i = 0;

	if (len < 4 || strncmp(src, "---", 3) != 0)
		return 0;

	i = 3;
	while (i < len && (src[i] == ' ' || src[i] == '\r'))
		i++;
	if (i >= len || src[i] != '\n')
		return 0;
	i++;

	while (i < len) {
		const char *line = src + i;
		const char *nl = memchr(line, '\n', len - i);
		size_t llen = nl ? (size_t)(nl - line) : len - i;
		size_t next = i + llen + (nl ? 1 : 0);
		const char *colon;
		const char *key, *val;
		size_t klen, vlen;

		if (llen >= 3 && strncmp(line, "---", 3) == 0)
			return next;

		colon = memchr(line, ':', llen);
		if (!colon) {
			i = next;
			continue;
		}

		key = line;
		klen = (size_t)(colon - line);
		klen = trim(&key, klen);

		val = colon + 1;
		vlen = (size_t)(llen - (size_t)(colon - line) - 1);
		vlen = trim(&val, vlen);

		if (vlen == 0) {
			/* An empty value is the same as an absent key. */
			i = next;
			continue;
		}

		if (klen == 5 && strncmp(key, "title", 5) == 0) {
			free(p->title);
			p->title = dup_range(val, vlen);
		} else if (klen == 4 && strncmp(key, "date", 4) == 0) {
			free(p->date);
			p->date = dup_range(val, vlen);
		} else if (klen == 7 && strncmp(key, "excerpt", 7) == 0) {
			free(p->excerpt);
			p->excerpt = dup_range(val, vlen);
		}
		/* Any other key is ignored for now. */

		i = next;
	}
	return len;
}

int post_load(Post *p, const char *path, const char *slug)
{
	size_t offset;

	memset(p, 0, sizeof *p);
	buf_init(&p->source);

	if (buf_read_file(&p->source, path) != 0) {
		buf_free(&p->source);
		return -1;
	}

	p->slug = dup_range(slug, strlen(slug));
	offset = parse_frontmatter(p, p->source.data ? p->source.data : "",
	                           p->source.len);

	p->body = (p->source.data ? p->source.data : "") + offset;
	p->body_len = p->source.len - offset;

	if (!p->title)
		p->title = dup_range(slug, strlen(slug));
	if (!p->date)
		p->date = dup_range("", 0);

	return 0;
}

void post_free(Post *p)
{
	buf_free(&p->source);
	free(p->slug);
	free(p->title);
	free(p->date);
	free(p->excerpt);
	memset(p, 0, sizeof *p);
}

int post_cmp_newest(const void *a, const void *b)
{
	const Post *pa = a, *pb = b;
	int undated_a = pa->date[0] == '\0';
	int undated_b = pb->date[0] == '\0';
	int c;

	if (undated_a != undated_b)
		return undated_a ? 1 : -1;

	c = strcmp(pb->date, pa->date);
	if (c != 0)
		return c;
	return strcmp(pa->title, pb->title);
}

void post_date_human(Buf *out, const char *date)
{
	static const char *months[] = {
		"January", "February", "March", "April", "May", "June",
		"July", "August", "September", "October", "November", "December"
	};
	int y, m, d;

	if (sscanf(date, "%4d-%2d-%2d", &y, &m, &d) != 3 || m < 1 || m > 12) {
		buf_puts(out, date);
		return;
	}
	buf_printf(out, "%s %d, %d", months[m - 1], d, y);
}
