#include "page.h"

#include "config.h"
#include "md.h"

#include <string.h>

/* Brand marks, drawn on a 24x24 grid and inked with currentColor. */
#define ICON_GITHUB \
	"M12 .297c-6.63 0-12 5.373-12 12 0 5.303 3.438 9.8 8.205 11.385.6.113.82-.258.82-.577 0-.285-.01-1.04-.015-2.04-3.338.724-4.042-1.61-4.042-1.61C4.422 18.07 3.633 17.7 3.633 17.7c-1.087-.744.084-.729.084-.729 1.205.084 1.838 1.236 1.838 1.236 1.07 1.835 2.809 1.305 3.495.998.108-.776.417-1.305.76-1.605-2.665-.3-5.466-1.332-5.466-5.93 0-1.31.465-2.38 1.235-3.22-.135-.303-.54-1.523.105-3.176 0 0 1.005-.322 3.3 1.23.96-.267 1.98-.399 3-.405 1.02.006 2.04.138 3 .405 2.28-1.552 3.285-1.23 3.285-1.23.645 1.653.24 2.873.12 3.176.765.84 1.23 1.91 1.23 3.22 0 4.61-2.805 5.625-5.475 5.92.42.36.81 1.096.81 2.22 0 1.606-.015 2.896-.015 3.286 0 .315.21.69.825.57C20.565 22.092 24 17.592 24 12.297c0-6.627-5.373-12-12-12"
#define ICON_YOUTUBE \
	"M23.498 6.186a3.016 3.016 0 0 0-2.122-2.136C19.505 3.545 12 3.545 12 3.545s-7.505 0-9.377.505A3.017 3.017 0 0 0 .502 6.186C0 8.07 0 12 0 12s0 3.93.502 5.814a3.016 3.016 0 0 0 2.122 2.136c1.871.505 9.376.505 9.376.505s7.505 0 9.377-.505a3.015 3.015 0 0 0 2.122-2.136C24 15.93 24 12 24 12s0-3.93-.502-5.814zM9.545 15.568V8.432L15.818 12l-6.273 3.568z"

#define ICON_LINKEDIN \
	"M20.447 20.452h-3.554v-5.569c0-1.328-.027-3.037-1.852-3.037-1.853 0-2.136 1.445-2.136 2.939v5.667H9.351V9h3.414v1.561h.046c.477-.9 1.637-1.85 3.37-1.85 3.601 0 4.267 2.37 4.267 5.455v6.286zM5.337 7.433a2.062 2.062 0 0 1-2.063-2.065 2.064 2.064 0 1 1 2.063 2.065zm1.782 13.019H3.555V9h3.564v11.452zM22.225 0H1.771C.792 0 0 .774 0 1.729v20.542C0 23.227.792 24 1.771 24h20.451C23.2 24 24 23.227 24 22.271V1.729C24 .774 23.2 0 22.225 0z"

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

static void icon_link(Buf *out, const char *href, const char *label,
                      const char *path)
{
	if (!href || !href[0])
		return;

	buf_puts(out, "<a class=\"icon-link\" href=\"");
	md_escape_attr(out, href, strlen(href));
	buf_puts(out, "\" title=\"");
	md_escape_attr(out, label, strlen(label));
	buf_puts(out, "\" aria-label=\"");
	md_escape_attr(out, label, strlen(label));
	buf_puts(out, "\" rel=\"me noopener\" target=\"_blank\">");
	buf_puts(out, "<svg viewBox=\"0 0 24 24\" width=\"17\" height=\"17\" "
	              "aria-hidden=\"true\" focusable=\"false\"><path fill=\"currentColor\" d=\"");
	buf_puts(out, path);
	buf_puts(out, "\" /></svg></a>\n");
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
	buf_puts(out, "<span class=\"nav-icons\">\n");
	icon_link(out, SITE_GITHUB, "GitHub", ICON_GITHUB);
	icon_link(out, SITE_YOUTUBE, "YouTube", ICON_YOUTUBE);
	icon_link(out, SITE_LINKEDIN, "LinkedIn", ICON_LINKEDIN);
	buf_puts(out, "</span>\n</nav>\n</header>\n<main>\n");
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
