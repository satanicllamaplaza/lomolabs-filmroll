#ifndef FILM_ROLL_RECIPE_H
#define FILM_ROLL_RECIPE_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    FILTER_BLACK_AND_WHITE,
    FILTER_EXPIRED_FILM,
    FILTER_FLIP_THE_BROWNIE,
    FILTER_FILM_SOUP,
    FILTER_INVALID
} filter_type_t;

typedef struct {
    double fade_intensity; /* 0..100 */
} black_and_white_params_t;

typedef struct {
    double blur; /* Gaussian blur radius in pixels */
} flip_the_brownie_params_t;

typedef struct {
    char soup[16];
    double soak_time; /* 0..100, used as blend strength */
} film_soup_params_t;

typedef struct {
    filter_type_t type;
    union {
        black_and_white_params_t black_and_white;
        flip_the_brownie_params_t flip_the_brownie;
        film_soup_params_t film_soup;
    } params;
} filter_step_t;

typedef struct {
    filter_step_t *steps;
    size_t count;
} recipe_t;

bool recipe_load(const char *path, recipe_t *out, char *error, size_t error_size);
void recipe_free(recipe_t *recipe);
const char *filter_type_name(filter_type_t type);

#endif
