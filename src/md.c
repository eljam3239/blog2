#include "md.h"

#include <ctype.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* small helpers                                                       */
/* ------------------------------------------------------------------ */

static int is_space(char c)
{
	return c == ' ' || c == '\t';
}

static size_t indent_of(const char *s, size_t n)
{
	size_t i = 0;
	while (i < n && is_space(s[i]))
		i++;
	return i;
}

static int line_is_blank(const char *s, size_t n)
{
	return indent_of(s, n) == n;
}

static size_t trim_right(const char *s, size_t n)
{
	while (n > 0 && (is_space(s[n - 1]) || s[n - 1] == '\n' || s[n - 1] == '\r'))
		n--;
	return n;
}

static void escape(Buf *out, const char *s, size_t n, int quotes)
{
	size_t i, start = 0;

	for (i = 0; i < n; i++) {
		const char *rep = NULL;

		switch (s[i]) {
		case '&': rep = "&amp;"; break;
		case '<': rep = "&lt;"; break;
		case '>': rep = "&gt;"; break;
		case '"': if (!quotes) continue; rep = "&quot;"; break;
		default: continue;
		}

		buf_write(out, s + start, i - start);
		buf_puts(out, rep);
		start = i + 1;
	}
	buf_write(out, s + start, n - start);
}

void md_escape(Buf *out, const char *s, size_t n)
{
	escape(out, s, n, 0);
}

void md_escape_attr(Buf *out, const char *s, size_t n)
{
	escape(out, s, n, 1);
}

void md_slug(Buf *out, const char *s, size_t n)
{
	size_t i;
	int pending_dash = 0;
	int wrote_any = 0;

	for (i = 0; i < n; i++) {
		unsigned char c = (unsigned char)s[i];

		if (isalnum(c)) {
			if (pending_dash && wrote_any)
				buf_putc(out, '-');
			buf_putc(out, (char)tolower(c));
			pending_dash = 0;
			wrote_any = 1;
		} else {
			pending_dash = 1;
		}
	}
}

/* ------------------------------------------------------------------ */
/* inline rendering                                                    */
/* ------------------------------------------------------------------ */

static int can_open_emphasis(const char *s, size_t n, size_t i, size_t run)
{
	char c = s[i];
	size_t after = i + run;

	if (after >= n || is_space(s[after]) || s[after] == '\n')
		return 0;

	/* '_' only opens at a word boundary, so snake_case survives intact. */
	if (c == '_' && i > 0 && isalnum((unsigned char)s[i - 1]))
		return 0;

	return 1;
}

static int can_close_emphasis(const char *s, size_t n, size_t i, size_t run)
{
	char c = s[i];
	size_t after = i + run;

	if (i == 0 || is_space(s[i - 1]) || s[i - 1] == '\n')
		return 0;

	if (c == '_' && after < n && isalnum((unsigned char)s[after]))
		return 0;

	return 1;
}

static size_t run_length(const char *s, size_t n, size_t i)
{
	size_t j = i;
	while (j < n && s[j] == s[i])
		j++;
	return j - i;
}

/* Finds the closing delimiter run for emphasis opened at `from` with `want`
   characters of `delim`. Returns n when there is no valid closer. */
static size_t find_emphasis_close(const char *s, size_t n, size_t from,
                                  char delim, size_t want)
{
	size_t i = from;

	while (i < n) {
		if (s[i] == '\\') {
			i += 2;
			continue;
		}
		if (s[i] == '`') {
			/* Skip over code spans so `a * b` cannot close emphasis. */
			size_t j = i + 1;
			while (j < n && s[j] != '`')
				j++;
			i = (j < n) ? j + 1 : n;
			continue;
		}
		if (s[i] == delim) {
			size_t run = run_length(s, n, i);
			if (run >= want && can_close_emphasis(s, n, i, want))
				return i;
			i += run;
			continue;
		}
		i++;
	}
	return n;
}

/* Finds the matching close bracket for the one at `open`, honouring nesting.
   Returns n if unmatched. */
static size_t find_matching(const char *s, size_t n, size_t open,
                            char oc, char cc)
{
	size_t i;
	int depth = 0;

	for (i = open; i < n; i++) {
		if (s[i] == '\\') {
			i++;
			continue;
		}
		if (s[i] == oc) {
			depth++;
		} else if (s[i] == cc) {
			depth--;
			if (depth == 0)
				return i;
		}
	}
	return n;
}

/* Renders `[text](url)` or `![alt](src)` starting at `i`. On success writes the
   element and returns the index just past it; otherwise returns i unchanged. */
static size_t render_link(Buf *out, const char *s, size_t n, size_t i)
{
	int is_image = (s[i] == '!');
	size_t lb = is_image ? i + 1 : i;
	size_t rb, lp, rp;

	if (lb >= n || s[lb] != '[')
		return i;

	rb = find_matching(s, n, lb, '[', ']');
	if (rb == n)
		return i;

	lp = rb + 1;
	if (lp >= n || s[lp] != '(')
		return i;

	rp = find_matching(s, n, lp, '(', ')');
	if (rp == n)
		return i;

	if (is_image) {
		buf_puts(out, "<img src=\"");
		md_escape_attr(out, s + lp + 1, rp - lp - 1);
		buf_puts(out, "\" alt=\"");
		md_escape_attr(out, s + lb + 1, rb - lb - 1);
		buf_puts(out, "\" />");
	} else {
		buf_puts(out, "<a href=\"");
		md_escape_attr(out, s + lp + 1, rp - lp - 1);
		buf_puts(out, "\">");
		md_render_inline(out, s + lb + 1, rb - lb - 1);
		buf_puts(out, "</a>");
	}
	return rp + 1;
}

void md_render_inline(Buf *out, const char *s, size_t n)
{
	size_t i = 0;

	while (i < n) {
		char c = s[i];

		if (c == '\\' && i + 1 < n && ispunct((unsigned char)s[i + 1])) {
			md_escape(out, s + i + 1, 1);
			i += 2;
			continue;
		}

		if (c == '`') {
			size_t run = run_length(s, n, i);
			size_t j = i + run;
			size_t close = n;

			while (j < n) {
				if (s[j] == '`' && run_length(s, n, j) == run) {
					close = j;
					break;
				}
				j++;
			}
			if (close != n) {
				buf_puts(out, "<code>");
				md_escape(out, s + i + run, close - i - run);
				buf_puts(out, "</code>");
				i = close + run;
				continue;
			}
		}

		if (c == '[' || (c == '!' && i + 1 < n && s[i + 1] == '[')) {
			size_t next = render_link(out, s, n, i);
			if (next != i) {
				i = next;
				continue;
			}
		}

		if (c == '<') {
			/* Autolink: <https://example.com> */
			size_t j = i + 1;
			while (j < n && s[j] != '>' && !is_space(s[j]) && s[j] != '\n')
				j++;
			if (j < n && s[j] == '>' && j > i + 1 &&
			    (strncmp(s + i + 1, "http://", 7) == 0 ||
			     strncmp(s + i + 1, "https://", 8) == 0)) {
				buf_puts(out, "<a href=\"");
				md_escape_attr(out, s + i + 1, j - i - 1);
				buf_puts(out, "\">");
				md_escape(out, s + i + 1, j - i - 1);
				buf_puts(out, "</a>");
				i = j + 1;
				continue;
			}
		}

		if (c == '*' || c == '_') {
			size_t run = run_length(s, n, i);
			size_t want = run >= 2 ? 2 : 1;

			if (can_open_emphasis(s, n, i, want)) {
				size_t close = find_emphasis_close(s, n, i + want, c, want);
				if (close != n) {
					const char *open_tag = want == 2 ? "<strong>" : "<em>";
					const char *close_tag = want == 2 ? "</strong>" : "</em>";

					buf_puts(out, open_tag);
					md_render_inline(out, s + i + want, close - i - want);
					buf_puts(out, close_tag);
					i = close + want;
					continue;
				}
			}
		}

		if (c == '\n') {
			/* Two or more trailing spaces mean a hard line break. */
			size_t spaces = 0;
			while (spaces < i && s[i - 1 - spaces] == ' ')
				spaces++;
			if (spaces >= 2)
				buf_puts(out, "<br />");
			buf_putc(out, '\n');
			i++;
			continue;
		}

		md_escape(out, &c, 1);
		i++;
	}
}

/* ------------------------------------------------------------------ */
/* block rendering                                                     */
/* ------------------------------------------------------------------ */

typedef struct {
	const char *p;
	const char *end;
} Lines;

/* Peeks at the next line without consuming it. Returns 0 at end of input. */
static int lines_peek(const Lines *ls, const char **line, size_t *len)
{
	const char *nl;

	if (ls->p >= ls->end)
		return 0;

	nl = memchr(ls->p, '\n', (size_t)(ls->end - ls->p));
	*line = ls->p;
	*len = nl ? (size_t)(nl - ls->p) : (size_t)(ls->end - ls->p);
	if (*len > 0 && (*line)[*len - 1] == '\r')
		(*len)--;
	return 1;
}

static void lines_next(Lines *ls)
{
	const char *nl = memchr(ls->p, '\n', (size_t)(ls->end - ls->p));
	ls->p = nl ? nl + 1 : ls->end;
}

static int is_hr(const char *s, size_t n)
{
	size_t i = indent_of(s, n);
	char c;
	int count = 0;

	if (i >= n)
		return 0;
	c = s[i];
	if (c != '-' && c != '*' && c != '_')
		return 0;

	for (; i < n; i++) {
		if (s[i] == c)
			count++;
		else if (!is_space(s[i]))
			return 0;
	}
	return count >= 3;
}

static int heading_level(const char *s, size_t n)
{
	size_t i = indent_of(s, n);
	int level = 0;

	if (i > 3)
		return 0;
	while (i < n && s[i] == '#' && level < 6) {
		level++;
		i++;
	}
	if (level == 0 || i >= n || !is_space(s[i]))
		return 0;
	return level;
}

static int fence_len(const char *s, size_t n)
{
	size_t i = indent_of(s, n);
	size_t run;

	if (i > 3 || i >= n || (s[i] != '`' && s[i] != '~'))
		return 0;
	run = run_length(s, n, i);
	return run >= 3 ? (int)run : 0;
}

/* Returns the width of a list marker ("- ", "1. ") at the start of the line's
   content, or 0 if the line does not start a list item. `ordered` is set. */
static size_t list_marker(const char *s, size_t n, int *ordered)
{
	size_t i = indent_of(s, n);
	size_t start = i;

	if (i >= n)
		return 0;

	if (s[i] == '-' || s[i] == '*' || s[i] == '+') {
		if (is_hr(s, n))
			return 0;
		i++;
		*ordered = 0;
	} else if (isdigit((unsigned char)s[i])) {
		while (i < n && isdigit((unsigned char)s[i]))
			i++;
		if (i >= n || (s[i] != '.' && s[i] != ')'))
			return 0;
		i++;
		*ordered = 1;
	} else {
		return 0;
	}

	if (i >= n || !is_space(s[i]))
		return 0;
	while (i < n && is_space(s[i]))
		i++;
	return i - start;
}

static int starts_other_block(const char *s, size_t n)
{
	int ordered;
	size_t i = indent_of(s, n);

	if (heading_level(s, n) || is_hr(s, n) || fence_len(s, n))
		return 1;
	if (list_marker(s, n, &ordered))
		return 1;
	if (i < n && s[i] == '>')
		return 1;
	return 0;
}

static void flush_paragraph(Buf *out, Buf *para)
{
	size_t n;

	if (para->len == 0)
		return;

	n = trim_right(para->data, para->len);
	if (n > 0) {
		buf_puts(out, "<p>");
		md_render_inline(out, para->data, n);
		buf_puts(out, "</p>\n");
	}
	buf_reset(para);
}

static void render_heading(Buf *out, const char *s, size_t n, int level)
{
	size_t i = indent_of(s, n);
	size_t end = trim_right(s, n);

	i += (size_t)level;
	while (i < n && is_space(s[i]))
		i++;

	/* Strip an optional closing run of '#'. */
	while (end > i && s[end - 1] == '#')
		end--;
	end = trim_right(s, end);

	buf_printf(out, "<h%d id=\"", level);
	md_slug(out, s + i, end - i);
	buf_puts(out, "\">");
	md_render_inline(out, s + i, end - i);
	buf_printf(out, "</h%d>\n", level);
}

static void render_fence(Buf *out, Lines *ls, const char *open, size_t open_len)
{
	size_t indent = indent_of(open, open_len);
	size_t run = (size_t)fence_len(open, open_len);
	char delim = open[indent];
	size_t info_start = indent + run;
	size_t info_end = trim_right(open, open_len);
	const char *line;
	size_t len;

	lines_next(ls);

	buf_puts(out, "<pre><code");
	if (info_end > info_start) {
		buf_puts(out, " class=\"language-");
		md_escape_attr(out, open + info_start, info_end - info_start);
		buf_putc(out, '"');
	}
	buf_puts(out, ">");

	while (lines_peek(ls, &line, &len)) {
		size_t li = indent_of(line, len);

		if (li < len && line[li] == delim &&
		    run_length(line, len, li) >= run &&
		    trim_right(line, len) == li + run_length(line, len, li)) {
			lines_next(ls);
			break;
		}

		/* Strip the fence's own indentation from each content line. */
		if (len >= indent && indent_of(line, len) >= indent) {
			line += indent;
			len -= indent;
		}
		md_escape(out, line, len);
		buf_putc(out, '\n');
		lines_next(ls);
	}

	buf_puts(out, "</code></pre>\n");
}

static void render_blockquote(Buf *out, Lines *ls)
{
	Buf inner;
	const char *line;
	size_t len;

	buf_init(&inner);

	while (lines_peek(ls, &line, &len)) {
		size_t i = indent_of(line, len);

		if (i < len && line[i] == '>') {
			i++;
			if (i < len && line[i] == ' ')
				i++;
			buf_write(&inner, line + i, len - i);
			buf_putc(&inner, '\n');
		} else if (line_is_blank(line, len)) {
			break;
		} else if (starts_other_block(line, len)) {
			break;
		} else {
			/* Lazy continuation of the quoted paragraph. */
			buf_write(&inner, line, len);
			buf_putc(&inner, '\n');
		}
		lines_next(ls);
	}

	buf_puts(out, "<blockquote>\n");
	md_render(out, inner.data ? inner.data : "", inner.len);
	buf_puts(out, "</blockquote>\n");
	buf_free(&inner);
}

/* An item is rendered as blocks when it holds more than a single paragraph;
   otherwise its text goes straight inside <li> without a <p> wrapper. */
static void render_list_item(Buf *out, Buf *item)
{
	size_t n = trim_right(item->data, item->len);
	int multiblock = 0;
	size_t i;

	for (i = 0; i + 1 < n; i++) {
		if (item->data[i] == '\n' &&
		    (item->data[i + 1] == '\n' ||
		     starts_other_block(item->data + i + 1, n - i - 1))) {
			multiblock = 1;
			break;
		}
	}

	buf_puts(out, "<li>");
	if (multiblock) {
		buf_putc(out, '\n');
		md_render(out, item->data, n);
	} else {
		md_render_inline(out, item->data, n);
	}
	buf_puts(out, "</li>\n");
	buf_reset(item);
}

static void render_list(Buf *out, Lines *ls, int ordered, size_t base_indent)
{
	Buf item;
	const char *line;
	size_t len;
	int have_item = 0;
	int pending_blank = 0;
	size_t content_col = base_indent + 2;

	buf_init(&item);
	buf_puts(out, ordered ? "<ol>\n" : "<ul>\n");

	while (lines_peek(ls, &line, &len)) {
		size_t indent = indent_of(line, len);
		int line_ordered;
		size_t marker;

		if (line_is_blank(line, len)) {
			/* A blank line ends the list unless the next line continues it. */
			Lines look = *ls;
			const char *nline;
			size_t nlen;

			lines_next(&look);
			if (!lines_peek(&look, &nline, &nlen) || line_is_blank(nline, nlen))
				break;
			if (indent_of(nline, nlen) < base_indent + 1 &&
			    !list_marker(nline, nlen, &line_ordered))
				break;

			pending_blank = 1;
			lines_next(ls);
			continue;
		}

		marker = list_marker(line, len, &line_ordered);

		if (marker && indent <= base_indent + 1) {
			if (line_ordered != ordered && !have_item)
				ordered = line_ordered;
			if (line_ordered != ordered)
				break;
			if (have_item)
				render_list_item(out, &item);
			have_item = 1;
			pending_blank = 0;
			content_col = indent + marker;
			buf_write(&item, line + indent + marker, len - indent - marker);
			buf_putc(&item, '\n');
			lines_next(ls);
			continue;
		}

		if (!have_item)
			break;

		if (indent >= base_indent + 2) {
			/* Indented continuation: dedent to the item's content column. */
			size_t strip = indent < content_col ? indent : content_col;
			if (pending_blank)
				buf_putc(&item, '\n');
			pending_blank = 0;
			buf_write(&item, line + strip, len - strip);
			buf_putc(&item, '\n');
			lines_next(ls);
			continue;
		}

		if (pending_blank || starts_other_block(line, len))
			break;

		/* Lazy continuation of the item's paragraph. */
		buf_write(&item, line, len);
		buf_putc(&item, '\n');
		lines_next(ls);
	}

	if (have_item)
		render_list_item(out, &item);

	buf_puts(out, ordered ? "</ol>\n" : "</ul>\n");
	buf_free(&item);
}

static int starts_html_block(const char *s, size_t n)
{
	size_t i = indent_of(s, n);
	return i < n && s[i] == '<' && i + 1 < n &&
	       (isalpha((unsigned char)s[i + 1]) || s[i + 1] == '!' || s[i + 1] == '/');
}

static void render_html_block(Buf *out, Lines *ls)
{
	const char *line;
	size_t len;

	while (lines_peek(ls, &line, &len)) {
		if (line_is_blank(line, len))
			break;
		buf_write(out, line, len);
		buf_putc(out, '\n');
		lines_next(ls);
	}
}

void md_render(Buf *out, const char *src, size_t len)
{
	Lines ls;
	Buf para;
	const char *line;
	size_t llen;

	ls.p = src;
	ls.end = src + len;
	buf_init(&para);

	while (lines_peek(&ls, &line, &llen)) {
		int level, ordered;

		if (line_is_blank(line, llen)) {
			flush_paragraph(out, &para);
			lines_next(&ls);
			continue;
		}

		if (fence_len(line, llen)) {
			flush_paragraph(out, &para);
			render_fence(out, &ls, line, llen);
			continue;
		}

		if (is_hr(line, llen)) {
			flush_paragraph(out, &para);
			buf_puts(out, "<hr />\n");
			lines_next(&ls);
			continue;
		}

		if ((level = heading_level(line, llen)) != 0) {
			flush_paragraph(out, &para);
			render_heading(out, line, llen, level);
			lines_next(&ls);
			continue;
		}

		if (indent_of(line, llen) < llen && line[indent_of(line, llen)] == '>') {
			flush_paragraph(out, &para);
			render_blockquote(out, &ls);
			continue;
		}

		if (list_marker(line, llen, &ordered)) {
			flush_paragraph(out, &para);
			render_list(out, &ls, ordered, indent_of(line, llen));
			continue;
		}

		if (para.len == 0 && starts_html_block(line, llen)) {
			render_html_block(out, &ls);
			continue;
		}

		buf_write(&para, line, llen);
		buf_putc(&para, '\n');
		lines_next(&ls);
	}

	flush_paragraph(out, &para);
	buf_free(&para);
}

/* ------------------------------------------------------------------ */
/* excerpts                                                            */
/* ------------------------------------------------------------------ */

void md_excerpt(Buf *out, const char *src, size_t len, size_t max_chars)
{
	Lines ls;
	Buf para;
	const char *line;
	size_t llen, i, count = 0, cut;
	int ordered;

	ls.p = src;
	ls.end = src + len;
	buf_init(&para);

	/* Find the first plain paragraph. */
	while (lines_peek(&ls, &line, &llen)) {
		if (line_is_blank(line, llen)) {
			if (para.len > 0)
				break;
			lines_next(&ls);
			continue;
		}
		if (para.len == 0 &&
		    (heading_level(line, llen) || is_hr(line, llen) ||
		     fence_len(line, llen) || list_marker(line, llen, &ordered) ||
		     starts_html_block(line, llen))) {
			lines_next(&ls);
			continue;
		}
		if (para.len > 0)
			buf_putc(&para, ' ');
		buf_write(&para, line, trim_right(line, llen));
		lines_next(&ls);
	}

	/* Strip inline markup down to readable text. */
	cut = para.len;
	for (i = 0, count = 0; i < para.len && count < max_chars; i++) {
		char c = para.data[i];

		if (c == '*' || c == '_' || c == '`' || c == '[' || c == ']')
			continue;
		if (c == '(' && i > 0 && para.data[i - 1] == ']') {
			/* Drop the url of a link, keeping its text. */
			while (i < para.len && para.data[i] != ')')
				i++;
			continue;
		}
		md_escape(out, &c, 1);
		count++;
		cut = i;
	}

	if (cut + 1 < para.len)
		buf_puts(out, "&hellip;");

	buf_free(&para);
}
