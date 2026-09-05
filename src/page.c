#include "page.h"

#include "config.h"
#include "md.h"

#include <string.h>

/* Which nav link, if any, should be marked as the current page. */
typedef enum {
	NAV_NONE,
	NAV_HOME,
	NAV_POSTS
} NavItem;

static void nav_link(Buf *out, const char *root, const char *file,
                     const char *label, int current)
{
	buf_printf(out, "<a href=\"%s%s\"", root, file);
	if (current)
		buf_puts(out, " aria-current=\"page\"");
	buf_printf(out, ">%s</a>\n", label);
}

/* Every page is one document: head, header, main, footer. `root` prefixes the
   stylesheet and nav links so post pages can live one directory down. */
static void page_open(Buf *out, const char *root, const char *title,
                      const char *description, NavItem current)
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

	buf_printf(out, "<link rel=\"icon\" type=\"image/svg+xml\" href=\"%sfavicon.svg\" />\n", root);
	buf_printf(out, "<link rel=\"stylesheet\" href=\"%sstyle.css\" />\n", root);
	buf_puts(out, "</head>\n<body>\n");

	buf_puts(out, "<header class=\"site-header\">\n");
	buf_printf(out, "<a class=\"site-title\" href=\"%sindex.html\">", root);
	md_escape(out, SITE_TITLE, strlen(SITE_TITLE));
	buf_puts(out, "</a>\n<nav class=\"site-nav\">\n");
	nav_link(out, root, "posts.html", "Posts", current == NAV_POSTS);
	buf_puts(out, "</nav>\n</header>\n<main>\n");
}

static void page_close(Buf *out, int signoff)
{
	buf_puts(out, "</main>\n<footer class=\"site-footer\">\n");
	if (signoff)
		buf_puts(out, "<p class=\"signoff\">:wq</p>\n");
	buf_puts(out, "<p>&copy; ");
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

/* The frontmatter excerpt when there is one, otherwise the opening of the post. */
static void render_excerpt(Buf *out, const Post *p)
{
	if (p->excerpt)
		md_render_inline(out, p->excerpt, strlen(p->excerpt));
	else
		md_excerpt(out, p->body, p->body_len, EXCERPT_CHARS);
}

static void render_title_link(Buf *out, const Post *p, const char *root)
{
	buf_printf(out, "<a href=\"%sposts/", root);
	md_escape_attr(out, p->slug, strlen(p->slug));
	buf_puts(out, ".html\">");
	md_render_inline(out, p->title, strlen(p->title));
	buf_puts(out, "</a>");
}

void page_render_post(Buf *out, const Post *p)
{
	Buf desc;

	buf_init(&desc);
	render_excerpt(&desc, p);

	page_open(out, "../", p->title, desc.data ? desc.data : "", NAV_NONE);
	buf_free(&desc);

	buf_puts(out, "<article class=\"post\">\n<header class=\"post-header\">\n<h1>");
	md_render_inline(out, p->title, strlen(p->title));
	buf_puts(out, "</h1>\n");
	render_date(out, p);
	buf_puts(out, "</header>\n");

	md_render(out, p->body, p->body_len);

	buf_puts(out, "</article>\n");
	buf_puts(out, "<p class=\"back\"><a href=\"../posts.html\">&larr; All posts</a></p>\n");
	page_close(out, 0);
}

void page_render_index(Buf *out, const Post *posts, size_t count)
{
	size_t i;

	page_open(out, "", SITE_TITLE, SITE_TAGLINE, NAV_HOME);

	buf_puts(out, "<p class=\"tagline\">");
	md_escape(out, SITE_TAGLINE, strlen(SITE_TAGLINE));
	buf_puts(out, "</p>\n");

	buf_puts(out, "<h2 class=\"section-title\">Posts</h2>\n<ul class=\"post-index\">\n");

	for (i = 0; i < count; i++) {
		buf_puts(out, "<li>\n<span class=\"title\">");
		render_title_link(out, &posts[i], "");
		buf_puts(out, "</span>\n");
		render_date(out, &posts[i]);
		buf_puts(out, "</li>\n");
	}

	buf_puts(out, "</ul>\n");
	page_close(out, 1);
}

void page_render_post_list(Buf *out, const Post *posts, size_t count)
{
	size_t i;

	page_open(out, "", "Posts \xC2\xB7 " SITE_TITLE, SITE_TAGLINE, NAV_POSTS);

	buf_puts(out, "<h1 class=\"page-title\">Posts</h1>\n<ul class=\"post-list\">\n");

	for (i = 0; i < count; i++) {
		buf_puts(out, "<li class=\"post-item\">\n<h2>");
		render_title_link(out, &posts[i], "");
		buf_puts(out, "</h2>\n");
		render_date(out, &posts[i]);
		buf_puts(out, "<p class=\"excerpt\">");
		render_excerpt(out, &posts[i]);
		buf_puts(out, "</p>\n</li>\n");
	}

	buf_puts(out, "</ul>\n");
	page_close(out, 0);
}
