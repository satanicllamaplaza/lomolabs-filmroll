# Architecture

Film Roll is intentionally small and plain C11. The goal is a headless batch
engine that can later sit behind a CLI or web API without rewriting the
filters.

## Layers

```
src/main.c        CLI: parse args, walk input folder, report results
src/pipeline.c    ordered filter stack execution
src/filters.c     image effects (pure pixel work + asset loading)
src/recipe.c      JSON recipe -> recipe_t (C structs)
src/image.c       load/save RGBA image using stb_image
src/rng.c         seeded xoshiro256** PRNG + filename hash
src/file_list.c   sorted folder listing / path helpers
```

## Data model

- An `image_t` is always RGBA8, row-major.
- A recipe is an ordered array of `filter_step_t`. Each step has a
  `filter_type_t` tag plus a C `union` of POD parameter structs. Order is the
  array index; moves in the array change output because effects are not
  commutative.
- `pipeline_apply()` walks steps in order and calls the matching filter.
- Filters mutate the working image in place; the caller decides whether to
  keep the original (the CLI reloads each photo from disk).

## Randomness and reproducibility

Batch lomo processing should feel random per photo but remain reproducible:

- `--seed` sets the batch seed. If omitted, a seed is generated and printed.
- Each photo gets `rng_seed(base_seed ^ fnv1a_hash(filename))`, so outputs do
  not depend on directory iteration order.
- Every random choice inside a filter (wash layer, channel shuffle, pixel
  factors, soup layer) uses that photo's `rng_t`.
- Returned seed should be logged with the batch. Later, the CLI can write a
  sidecar recipe recording exact choices per photo.

## Assets

Filters that need artwork resolve paths relative to the assets directory:

```
<assets_dir>/expired_film_flares/*.png
<assets_dir>/film_soups/<soup>/*.png
```

Asset directory defaults to `assets/graphic_stacks`.

## Filter translation notes

The filters are ports of the Python prototype preserved in
`reference/python_prototype/`:

- `black_and_white`: Rec.601 grayscale blended by `fade_intensity / 100`.
- `expired_film`: random wash blended with `0.45 * alpha`, then a random
  channel shuffle and per-pixel channel scaling (`0.4..1.0`, `1.0..1.3`).
- `flip_the_brownie`: Gaussian blur with radials mask; sharp center
  (`min(w,h)/4`), quadratic falloff to blurred edges.
- `film_soup`: random soup layer blended by brightness (`brightness^1.25`)
  times `soak_time / 100`; dark pixels keep more of the original.

Differences from the old code (intentional): fixed the undefined variable in
the old `expired_film` path, deterministic sorted asset selection, and
bilinear resizing in C instead of PIL resampling.

## Not here yet

- Parallel batch processing
- Web wrapping (the old Flask app in `reference/` is reference only)
- Saving per-photo choice metadata
- More recipes/tests
