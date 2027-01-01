> **AI disclosure:** Built as part of my personal learning program with heavy AI assistance. [Read the full AI disclosure](AI_DISCLAIMER.md).

```
        .-"""""-.
      .'  .-"""-.  '.
     /   /  ><>  \   \
    |   |  ><>    |   |
     \   \  ><>  /   /
      '.  '-----'  .'
        '-.....-'
```

# LomoLabs Film Roll

A batch lomo photo editor: point it at a folder of photos, pick a film recipe,
and every photo gets the same look with a little seeded randomness of its own.
Part of the Lomo Labs family (with Dead Pixel).

- Language: **C11** (no C++; this is the learning-C project)
- Image I/O: vendored `stb_image` / `stb_image_write`
- Recipe JSON: vendored `jsmn`
- Status: skeleton + working first-pass pipeline

## Display and branding

- The CLI/banner should display **`LomoLabs Film Roll`** somewhere.
- Startup should show the Film Roll logo characters/ASCII art; a cute sushi
  roll is the intended mascot (exact art TBD — placeholder at the top of this
  README).

## Layout

```
filmroll/
  AGENTS.md               agent instructions for this repo
  src/                    C sources (core library + CLI main)
  tests/                  CTest smoke tests
  recipes/                JSON filter stacks
  assets/graphic_stacks/  wash-layer PNGs (local only, gitignored, ~285 MB)
  docs/architecture.md    data model, randomness, filter notes
  reference/python_prototype/  old Python prototype kept for reference
  third_party/            vendored single-header libraries
```

## Build

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Run

From the `filmroll/` directory (so the default assets path resolves):

```sh
./build/film_roll \
  --recipe recipes/example_recipe.json \
  --input path/to/photos \
  --output path/to/developed \
  --seed 1234
```

Options:

- `--recipe <file>` — JSON filter stack
- `--input <dir>` — folder of `.jpg`, `.jpeg`, `.png`
- `--output <dir>` — created if missing; files written as `<name>_film_roll.<ext>`
- `--assets <dir>` — defaults to `assets/graphic_stacks`
- `--seed <n>` — omit for a random seed (printed to stdout)

## Recipe format

An ordered JSON array of filters. Order matters.

```json
[
  { "filter_name": "black_and_white", "fade_intensity": 100 },
  { "filter_name": "expired_film" },
  { "filter_name": "flip_the_brownie", "blur": 17 },
  { "filter_name": "film_soup", "soup": "beer", "soak_time": 60 }
]
```

Filters:

| name | parameters | notes |
|---|---|---|
| `black_and_white` | `fade_intensity` 0–100 | grayscale blend |
| `expired_film` | none | random flare wash + channel shifts |
| `flip_the_brownie` | `blur` pixels | sharp center, blurred edges |
| `film_soup` | `soup`, `soak_time` 0–100 | soup: beer, gin, rose, rum, whiskey |

## Roadmap

- [ ] Show `LomoLabs Film Roll` banner and startup sushi logo art (TBD)
- [ ] Per-photo choice metadata (sidecar recipe) for exact reproducibility
- [ ] Parallel batch processing
- [ ] More stock recipes
- [ ] Web UI/API reusing the same recipe format
- [ ] More filter ports from the old Python reference
