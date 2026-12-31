#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "filters.h"
#include "recipe.h"
#include "rng.h"

static void test_rng_determinism(void)
{
    rng_t a;
    rng_t b;
    rng_seed(&a, 12345);
    rng_seed(&b, 12345);
    for (int i = 0; i < 32; i++) {
        assert(rng_next(&a) == rng_next(&b));
    }

    rng_t c;
    rng_seed(&c, 54321);
    rng_seed(&a, 12345);
    assert(rng_next(&a) != rng_next(&c));

    rng_t low;
    rng_seed(&low, 7);
    for (int i = 0; i < 100; i++) {
        const uint32_t value = rng_below(&low, 5);
        assert(value < 5);
    }
}

static void test_recipe(const char *path)
{
    char error[256] = {0};
    recipe_t recipe;
    assert(recipe_load(path, &recipe, error, sizeof(error)));
    assert(recipe.count == 4);
    assert(recipe.steps[0].type == FILTER_BLACK_AND_WHITE);
    assert(fabs(recipe.steps[0].params.black_and_white.fade_intensity - 100.0) < 1e-9);
    assert(recipe.steps[1].type == FILTER_EXPIRED_FILM);
    assert(recipe.steps[2].type == FILTER_FLIP_THE_BROWNIE);
    assert(fabs(recipe.steps[2].params.flip_the_brownie.blur - 17.0) < 1e-9);
    assert(recipe.steps[3].type == FILTER_FILM_SOUP);
    assert(strcmp(recipe.steps[3].params.film_soup.soup, "beer") == 0);
    assert(fabs(recipe.steps[3].params.film_soup.soak_time - 60.0) < 1e-9);
    recipe_free(&recipe);
}

static void test_black_and_white(void)
{
    unsigned char pixels[8] = {255, 0, 0, 255, 0, 255, 0, 255};
    image_t image = {.width = 2, .height = 1, .pixels = pixels};
    char error[128] = {0};

    assert(filter_black_and_white(&image, 100.0, error, sizeof(error)));
    for (int c = 0; c < 3; c++) {
        assert(pixels[c] == 76);          /* red luminance */
        assert(pixels[4 + c] == 150);     /* green luminance */
    }
    assert(pixels[3] == 255);
    assert(pixels[7] == 255);

    assert(filter_black_and_white(&image, 0.0, error, sizeof(error)));
    assert(pixels[0] == 76);              /* 0% should leave image unchanged */
}

int main(int argc, char **argv)
{
    assert(argc >= 2);
    test_rng_determinism();
    test_recipe(argv[1]);
    test_black_and_white();
    printf("test_core: ok\n");
    return 0;
}
