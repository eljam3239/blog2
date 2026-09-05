#include "page.h"

#include "config.h"
#include "md.h"

#include <string.h>

/* Every page is one document: head, header, main, footer. `root` prefixes the
   stylesheet and nav links so post pages can live one directory down. */
static void page_open(Buf *out, const char *root, const char *title,
                      const char *description)
{
	buf_puts(out, "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n");
	buf_puts(out, "<meta charset=\"utf-8\" />\n");
	buf_puts(out, "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\" />\n");

	buf_puts(out, "<title>");
	md_escape(out, title, strlen(title));
	buf_puts(out, "</title>\n");

	if (description && description[0]) {
		buf_puts(out, "<meta name=\"description\" content=\"");
		md_escape_attr(out, description, strlen(description));
		buf_puts(out, "\" />\n");
	}

	buf_printf(out, "<link rel=\"stylesheet\" href=\"%sstyle.css\" />\n", root);
	buf_puts(out, "</head>\n<body>\n");

	buf_puts(out, "<header class=\"site-header\">\n<a class=\"site-title\" href=\"");
	buf_printf(out, "%sindex.html\">", root);
	md_escape(out, SITE_TITLE, strlen(SITE_TITLE));
	buf_puts(out, "</a>\n</header>\n<main>\n");
}

static void page_close(Buf *out)
{
	buf_puts(out, "</main>\n<footer class=\"site-footer\">\n<p>&copy; ");
	md_escape(out, SITE_AUTHOR, strlen(SITE_AUTHOR));
	buf_puts(out, "</p>\n</footer>\n</body>\n</html>\n");
}

static void render_date(Buf *out, const Post *p)
{
	if (!p->date[0])
		return;

	buf_puts(out, "<time datetime=\"");
	md_escape_attr(out, p->date, strlen(p->date));
	buf_puts(out, "\">");
	post_date_human(out, p->date);
	buf_puts(out, "</time>\n");
}

void page_render_post(Buf *out, const Post *p)
{
	Buf desc;

	buf_init(&desc);
	if (p->excerpt)
		buf_puts(&desc, p->excerpt);
	else
		md_excerpt(&desc, p->body, p->body_len, EXCERPT_CHARS);

	page_open(out, "../", p->title, desc.data ? desc.data : "");
	buf_free(&desc);

	buf_puts(out, "<article class=\"post\">\n<header class=\"post-header\">\n<h1>");
	md_render_inline(out, p->title, strlen(p->title));
	buf_puts(out, "</h1>\n");
	render_date(out, p);
	buf_puts(out, "</header>\n");

	md_render(out, p->body, p->body_len);

	buf_puts(out, "</article>\n");
	buf_puts(out, "<p class=\"back\"><a href=\"../index.html\">&larr; All posts</a></p>\n");
	page_close(out);
}

void page_render_index(Buf *out, const Post *posts, size_t count)
{
	size_t i;

	page_open(out, "", SITE_TITLE, SITE_TAGLINE);

	buf_puts(out, "<p class=\"tagline\">");
	md_escape(out, SITE_TAGLINE, strlen(SITE_TAGLINE));
	buf_puts(out, "</p>\n<ul class=\"post-list\">\n");

	for (i = 0; i < count; i++) {
		const Post *p = &posts[i];

		buf_puts(out, "<li class=\"post-item\">\n");
		render_date(out, p);
		buf_puts(out, "<h2><a href=\"posts/");
		md_escape_attr(out, p->slug, strlen(p->slug));
		buf_puts(out, ".html\">");
		md_render_inline(out, p->title, strlen(p->title));
		buf_puts(out, "</a></h2>\n<p class=\"excerpt\">");

		if (p->excerpt)
			md_render_inline(out, p->excerpt, strlen(p->excerpt));
		else
			md_excerpt(out, p->body, p->body_len, EXCERPT_CHARS);

		buf_puts(out, "</p>\n</li>\n");
	}

	buf_puts(out, "</ul>\n");
	page_close(out);
}
