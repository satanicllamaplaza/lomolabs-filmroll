#ifndef FILM_ROLL_FILTERS_H
#define FILM_ROLL_FILTERS_H

#include <stdbool.h>
#include <stddef.h>

#include "image.h"
#include "rng.h"

bool filter_black_and_white(image_t *image, double fade_intensity,
                            char *error, size_t error_size);

bool filter_expired_film(image_t *image, const char *assets_dir, rng_t *rng,
                         char *error, size_t error_size);

bool filter_flip_the_brownie(image_t *image, double blur_radius,
                             char *error, size_t error_size);

bool filter_film_soup(image_t *image, const char *soup, double soak_time,
                      const char *assets_dir, rng_t *rng,
                      char *error, size_t error_size);

bool film_soup_is_valid(const char *soup);

#endif
