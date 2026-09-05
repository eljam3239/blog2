# blog2

A static site generator in C, with no dependencies beyond libc. It reads
markdown files from `posts/` and writes a complete, plain HTML site to `dist/`.

## Build and run

```sh
make build          # compile ./ssg and generate dist/
make serve          # generate, then serve dist/ at http://localhost:8000
make clean          # remove objects, the binary and dist/
```

Or drive the binary directly:

```sh
./ssg -i posts -o dist -a assets
```

| flag | meaning | default |
|------|---------|---------|
| `-i` | directory of markdown posts | `posts` |
| `-o` | output directory | `dist` |
| `-a` | directory copied verbatim into the output | `assets` |

## Output

```
dist/
├── index.html          home: tagline + "Posts" list of titles and dates
├── posts.html          the same list, with an excerpt under each title
├── style.css           }  copied verbatim from assets/
├── favicon.svg         }
└── posts/<slug>.html   one page per markdown file
```

The site nav links to `posts.html`; the home page keeps its list compact so it
stays scannable as posts accumulate.

The slug is the markdown filename without its extension, so `posts/smolov.md`
becomes `dist/posts/smolov.html`. Only `dist/` needs to be deployed.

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

Every regular file in `assets/` is copied into the output root, so dropping in
an image or a `robots.txt` needs no code change.
