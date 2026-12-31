# AGENTS.md — film_roll

## Root boundary (hard rule)

This repository root (`filmroll/`) is the entire world you may touch.

- Never read, write, list, or execute anything outside `filmroll/`.
- No absolute paths outside root, no `..` traversal, no `~`, no `/tmp`, no `/etc`.
- Shell cwd is always `filmroll/`. Do not `cd` out of it.
- If a task seems to need a file outside `filmroll/`, stop and ask the owner.

## What this repo is

**Film Roll** (display name **LomoLabs Film Roll**) is the batch lomo photo
editor: point it at a folder of photos, choose a film recipe, and every photo
gets the same look with seeded per-photo randomness. Its sibling product is
`dead_pixel` (display name **LomoLabs DeadPixel**); the two share the Lomo Labs
brand only — no shared repo, no shared code.

- Language: **C11** (no C++; this is the owner's learning-C project)
- Image I/O: vendored `stb_image.h` / `stb_image_write.h`
- Recipe JSON: vendored `jsmn.h`
- Build: CMake
- Future: CLI now, web UI/API later reusing the same recipe format

## Current state

Working first-pass pipeline:

- `src/main.c` — CLI: args, input folder walk, per-photo seed, output
- `src/pipeline.c` — applies ordered recipe steps
- `src/filters.c` — `black_and_white`, `expired_film`,
  `flip_the_brownie`, `film_soup`
- `src/recipe.c` — JSON recipe -> `recipe_t` (tagged union of params)
- `src/image.c` — RGBA image load/save/resize
- `src/rng.c` — seeded xoshiro256** PRNG, filename hash
- `src/file_list.c` — sorted directory listing / path helpers
- `tests/test_core.c` — CTest smoke tests
- `recipes/example_recipe.json` — working example stack
- `reference/python_prototype/` — old Python code kept for reference only
- `docs/architecture.md` — data model, randomness, filter notes
- `assets/graphic_stacks/` — wash-layer PNGs (local only, gitignored,
  ~285 MB)
- `third_party/` — vendored single-header libraries

## Product / design requirements

- The CLI/banner must display **`LomoLabs Film Roll`** somewhere.
- On startup, show the Film Roll logo characters/ASCII art (a cute sushi roll
  is the intended mascot; exact art TBD — current README has a placeholder).
- Batch folder in -> folder out. Inputs: `.jpg`, `.jpeg`, `.png`.
- Recipes are ordered JSON filter stacks; script order matters.
- Randomness is per-photo and **must remain reproducible** from a seed:
  - `--seed` sets the batch seed; if omitted, generate and print it.
  - Each photo derives its own stream from seed XOR filename hash, so output
    does not depend on directory iteration order.
  - Every random choice (wash layer, channel shuffle, soup layer, pixel
    factors) goes through that photo's `rng_t`.
- Roadmap direction: per-photo sidecar metadata recording exact choices,
  parallel batch processing, more stock recipes, web UI/API reusing recipes.
- Keep the large wash assets out of plain git unless the owner decides on
  Git LFS or downscaled copies.

## Architecture rules

- Plain C11, small modules, no C++.
- An `image_t` is always RGBA8 row-major.
- A recipe is an ordered array of `filter_step_t`; each step has a
  `filter_type_t` tag plus a C `union` of POD parameter structs. Order is the
  array index.
- Filters mutate the working image in place; original immutability is the
  caller's responsibility.
- Asset paths are resolved relative to `<assets_dir>`:
  - `expired_film_flares/*.png`
  - `film_soups/<soup>/*.png`
  - default `assets/graphic_stacks`
- Keep the old Python prototype in `reference/` as reference only; do not run
  it as part of the build.
- Keep the CLI and future web layer thin over the core recipe/pipeline code.

## File and directory naming

- Use lowercase `snake_case` (`word_word`) for all file and directory names.
- Never use spaces in file or directory names.
- Do not use hyphens as word separators; use `_` instead (not kebab-case).
- Hyphens are allowed only when grammatically part of a compound term or
  required by a tool/vendor identifier; asset files recovered from the old
  prototype are the only expected exception. Never use them as generic
  separators.
- Established uppercase names (`README.md`, `AGENTS.md`, `*_TEMPLATE.md`)
  follow the same underscore rule.
- This applies to all new film_roll files and directories.

## Build, test, run

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Run from `filmroll/` so default assets resolve:

```sh
./build/film_roll \
  --recipe recipes/example_recipe.json \
  --input path/to/photos \
  --output path/to/developed \
  --seed 1234
```

## Working style

- Do not run `git push`, `git commit --amend`, or rewrite history without
  asking.
- Do not read or write outside this repository; ask the owner if a task seems
  to need something outside `filmroll/`.
