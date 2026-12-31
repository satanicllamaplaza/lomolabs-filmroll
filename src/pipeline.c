#include "pipeline.h"

#include <stdio.h>

#include "filters.h"

bool pipeline_apply(const recipe_t *recipe, image_t *image,
                    const char *assets_dir, rng_t *rng,
                    char *error, size_t error_size)
{
    for (size_t i = 0; i < recipe->count; i++) {
        const filter_step_t *step = &recipe->steps[i];
        switch (step->type) {
            case FILTER_BLACK_AND_WHITE:
                if (!filter_black_and_white(image,
                                             step->params.black_and_white.fade_intensity,
                                             error, error_size)) {
                    return false;
                }
                break;
            case FILTER_EXPIRED_FILM:
                if (!filter_expired_film(image, assets_dir, rng, error, error_size)) {
                    return false;
                }
                break;
            case FILTER_FLIP_THE_BROWNIE:
                if (!filter_flip_the_brownie(image,
                                              step->params.flip_the_brownie.blur,
                                              error, error_size)) {
                    return false;
                }
                break;
            case FILTER_FILM_SOUP:
                if (!filter_film_soup(image,
                                       step->params.film_soup.soup,
                                       step->params.film_soup.soak_time,
                                       assets_dir, rng, error, error_size)) {
                    return false;
                }
                break;
            default:
                snprintf(error, error_size, "invalid filter step at index %zu", i);
                return false;
        }
    }
    return true;
}
