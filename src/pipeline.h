#ifndef FILM_ROLL_PIPELINE_H
#define FILM_ROLL_PIPELINE_H

#include <stdbool.h>
#include <stddef.h>

#include "image.h"
#include "recipe.h"
#include "rng.h"

/* Applies a recipe to a working image in order. The caller keeps the
   original image separately if it needs it untouched (batch mode reloads). */
bool pipeline_apply(const recipe_t *recipe, image_t *image,
                    const char *assets_dir, rng_t *rng,
                    char *error, size_t error_size);

#endif
