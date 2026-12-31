# Assets

`graphic_stacks/` holds the PNG wash layers used by the film-style filters:

```
graphic_stacks/
  expired_film_flares/    # picked at random by expired_film
  film_soups/
    beer/
    gin/
    rose/
    rum/
    whiskey/
```

These are the original assets recovered from the old Python prototype and are
kept **out of git** by default (about 285 MB). They live locally in this folder
so the CLI can run with `--assets assets/graphic_stacks`.

If you later decide to version them, use Git LFS or downscaled copies.
