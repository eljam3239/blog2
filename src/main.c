#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "buf.h"
#include "config.h"
#include "md.h"
#include "page.h"
#include "post.h"

#define MAX_POSTS 1024

static int ensure_dir(const char *path)
{
	if (mkdir(path, 0755) == 0 || errno == EEXIST)
		return 0;
	fprintf(stderr, "ssg: cannot create %s: %s\n", path, strerror(errno));
	return -1;
}

static int has_suffix(const char *s, const char *suffix)
{
	size_t ls = strlen(s), lsuf = strlen(suffix);
	return ls >= lsuf && strcmp(s + ls - lsuf, suffix) == 0;
}

static int write_page(const Buf *page, const char *path)
{
	if (buf_write_file(page, path) != 0) {
		fprintf(stderr, "ssg: cannot write %s: %s\n", path, strerror(errno));
		return -1;
	}
	return 0;
}

static int copy_file(const char *src, const char *dst)
{
	Buf b;
	int rc = 0;

	buf_init(&b);
	if (buf_read_file(&b, src) != 0) {
		buf_free(&b);
		return -1;
	}
	rc = buf_write_file(&b, dst);
	buf_free(&b);
	return rc;
}

/* Loads every *.md in `dir` into `posts`. Returns the count, or -1. */
static int load_posts(const char *dir, Post *posts, size_t max)
{
	DIR *d;
	struct dirent *ent;
	size_t count = 0;

	d = opendir(dir);
	if (!d) {
		fprintf(stderr, "ssg: cannot open %s: %s\n", dir, strerror(errno));
		return -1;
	}

	while ((ent = readdir(d)) != NULL) {
		char path[4096];
		char slug[256];
		size_t slug_len;

		if (ent->d_name[0] == '.' || !has_suffix(ent->d_name, ".md"))
			continue;

		if (count == max) {
			fprintf(stderr, "ssg: more than %zu posts, ignoring the rest\n", max);
			break;
		}

		slug_len = strlen(ent->d_name) - 3;
		if (slug_len >= sizeof slug) {
			fprintf(stderr, "ssg: skipping %s: name too long\n", ent->d_name);
			continue;
		}
		memcpy(slug, ent->d_name, slug_len);
		slug[slug_len] = '\0';

		snprintf(path, sizeof path, "%s/%s", dir, ent->d_name);

		if (post_load(&posts[count], path, slug) != 0) {
			fprintf(stderr, "ssg: cannot read %s: %s\n", path, strerror(errno));
			continue;
		}
		count++;
	}

	closedir(d);
	return (int)count;
}

static void usage(const char *prog)
{
	fprintf(stderr,
	        "usage: %s [-i posts-dir] [-o out-dir] [-a assets-dir]\n"
	        "  -i  directory of markdown posts (default: posts)\n"
	        "  -o  output directory            (default: dist)\n"
	        "  -a  directory copied verbatim   (default: assets)\n",
	        prog);
}

int main(int argc, char **argv)
{
	const char *in_dir = "posts";
	const char *out_dir = "dist";
	const char *assets_dir = "assets";
	Post posts[MAX_POSTS];
	Buf page;
	char path[4096];
	int count, i, rc = 0;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-i") == 0 && i + 1 < argc)
			in_dir = argv[++i];
		else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc)
			out_dir = argv[++i];
		else if (strcmp(argv[i], "-a") == 0 && i + 1 < argc)
			assets_dir = argv[++i];
		else {
			usage(argv[0]);
			return 2;
		}
	}

	count = load_posts(in_dir, posts, MAX_POSTS);
	if (count < 0)
		return 1;
	if (count == 0) {
		fprintf(stderr, "ssg: no .md files in %s\n", in_dir);
		return 1;
	}

	qsort(posts, (size_t)count, sizeof posts[0], post_cmp_newest);

	if (ensure_dir(out_dir) != 0)
		return 1;
	snprintf(path, sizeof path, "%s/posts", out_dir);
	if (ensure_dir(path) != 0)
		return 1;

	buf_init(&page);

	for (i = 0; i < count; i++) {
		buf_reset(&page);
		page_render_post(&page, &posts[i]);
		snprintf(path, sizeof path, "%s/posts/%s.html", out_dir, posts[i].slug);
		if (write_page(&page, path) != 0)
			rc = 1;
	}

	buf_reset(&page);
	page_render_index(&page, posts, (size_t)count);
	snprintf(path, sizeof path, "%s/index.html", out_dir);
	if (write_page(&page, path) != 0)
		rc = 1;

	buf_free(&page);

	snprintf(path, sizeof path, "%s/style.css", assets_dir);
	{
		char dst[4096];
		snprintf(dst, sizeof dst, "%s/style.css", out_dir);
		if (copy_file(path, dst) != 0)
			fprintf(stderr, "ssg: warning: no stylesheet at %s\n", path);
	}

	for (i = 0; i < count; i++)
		post_free(&posts[i]);

	printf("ssg: %d post%s -> %s\n", count, count == 1 ? "" : "s", out_dir);
	return rc;
}
