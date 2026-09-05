# blog2

A static site generator in C, with no dependencies beyond libc. It reads
markdown files from `posts/` and writes a complete, plain HTML site to `dist/`.

## Build and run

```sh
make build          # compile ./ssg and generate docs/
make serve          # generate, then serve docs/ at http://localhost:8000
make clean          # remove objects and the binary
make distclean      # also remove docs/
```

Or drive the binary directly:

```sh
./ssg -i posts -o docs -a assets
```

| flag | meaning | default |
|------|---------|---------|
| `-i` | directory of markdown posts | `posts` |
| `-o` | output directory | `docs` |
| `-a` | directory copied verbatim into the output | `assets` |

## Output

```
docs/
├── index.html          home: tagline + "Posts" list of titles and dates
├── posts.html          the same list, with an excerpt under each title
├── style.css           }
├── favicon.svg         }  copied verbatim from assets/
├── .nojekyll           }
└── posts/<slug>.html   one page per markdown file
```

The site nav links to `posts.html`; the home page keeps its list compact so it
stays scannable as posts accumulate.

The slug is the markdown filename without its extension, so `posts/smolov.md`
becomes `docs/posts/smolov.html`. `docs/` is committed, so `make build` before
committing a new post.

## Deploying to GitHub Pages

`docs/` is the published site. In the repo's **Settings -> Pages**, set the
source to **Deploy from a branch**, branch `main`, folder `/docs`. Every push
that includes a rebuilt `docs/` goes live at:

```
https://eljam3239.github.io/blog2/
```

All generated links are relative, so the `/blog2/` subpath works as-is. Renaming
the repo to `eljam3239.github.io` moves the site to the domain root with no code
change. The empty `.nojekyll` file stops Pages from running the output through
Jekyll.

## Frontmatter

Optional, delimited by `---` lines at the very top of a file:

```markdown
---
title: SMOLOV JR. 3 Week Bench Program
date: 2025-04-30
excerpt: "A brutal three week bench program, and what it cost me."
---
```

- `title` — falls back to the slug when missing.
- `date` — `YYYY-MM-DD`. Sorts the index; undated posts sort last.
- `excerpt` — the index blurb. When absent, the first paragraph of the post is
  trimmed to `EXCERPT_CHARS` (see `src/config.h`).

Unrecognised keys are ignored, so leftovers like `layout:` and `tags:` are
harmless. Tagging is not implemented yet.

Site name, tagline, author and the profile links in the nav all live in
`src/config.h`. Setting a profile URL to `""` hides that icon.

## Supported markdown

Headings (`#`–`######`, each given a slug `id`), paragraphs, `*em*`,
`**strong**`, `` `code` ``, fenced code blocks with a language class,
`[links](url)`, `![images](src)`, `<https://autolinks>`, blockquotes,
ordered and unordered lists (nesting and multi-paragraph items included),
horizontal rules, backslash escapes, and hard line breaks from two trailing
spaces. `_` only marks emphasis at word boundaries, so `snake_case` survives.

Everything else is passed through: a line starting with `<` begins a raw HTML
block that runs to the next blank line.

## Layout

| file | role |
|------|------|
| `src/buf.c` | growable byte buffer, file read/write |
| `src/md.c` | markdown to HTML: block parser and inline renderer |
| `src/post.c` | frontmatter parsing, date formatting, sorting |
| `src/page.c` | the HTML document templates |
| `src/main.c` | directory walk, ordering, output |
| `assets/style.css` | the whole stylesheet, light and dark |
| `assets/favicon.svg` | the `:wq` mark, also used as the home page sign-off |
| `assets/.nojekyll` | keeps GitHub Pages from running Jekyll on the output |

Every regular file in `assets/` is copied into the output root, so dropping in
an image or a `robots.txt` needs no code change.
