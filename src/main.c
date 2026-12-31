#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "file_list.h"
#include "image.h"
#include "pipeline.h"
#include "recipe.h"
#include "rng.h"

static void print_usage(const char *program)
{
    fprintf(stderr,
            "Usage: %s --recipe <file> --input <dir> --output <dir> [options]\n"
            "\n"
            "Options:\n"
            "  --recipe <file>   JSON recipe describing the filter stack\n"
            "  --input <dir>     folder of photos to develop\n"
            "  --output <dir>    folder for processed photos\n"
            "  --assets <dir>    graphic_stacks directory (default: assets/graphic_stacks)\n"
            "  --seed <number>   seed for reproducible batch randomness\n"
            "  -h, --help        show this help\n",
            program);
}

static char *make_output_name(const char *input_name)
{
    const char *dot = strrchr(input_name, '.');
    const size_t stem_len = dot != NULL ? (size_t)(dot - input_name) : strlen(input_name);
    const char *extension = dot != NULL ? dot : ".jpg";
    const char *suffix = "_film_roll";
    const size_t suffix_len = strlen(suffix);
    const size_t extension_len = strlen(extension);

    char *name = malloc(stem_len + suffix_len + extension_len + 1);
    if (name == NULL) {
        return NULL;
    }
    memcpy(name, input_name, stem_len);
    memcpy(name + stem_len, suffix, suffix_len);
    memcpy(name + stem_len + suffix_len, extension, extension_len + 1);
    return name;
}

static bool parse_u64(const char *text, uint64_t *out)
{
    if (text == NULL || *text == '\0' || *text == '-') {
        return false;
    }
    char *end = NULL;
    errno = 0;
    const unsigned long long value = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0') {
        return false;
    }
    *out = (uint64_t)value;
    return true;
}

int main(int argc, char **argv)
{
    const char *recipe_path = NULL;
    const char *input_dir = NULL;
    const char *output_dir = NULL;
    const char *assets_dir = "assets/graphic_stacks";
    uint64_t seed = 0;
    bool have_seed = false;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "--recipe") == 0 && i + 1 < argc) {
            recipe_path = argv[++i];
        } else if (strcmp(argv[i], "--input") == 0 && i + 1 < argc) {
            input_dir = argv[++i];
        } else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc) {
            output_dir = argv[++i];
        } else if (strcmp(argv[i], "--assets") == 0 && i + 1 < argc) {
            assets_dir = argv[++i];
        } else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            if (!parse_u64(argv[++i], &seed)) {
                fprintf(stderr, "error: --seed expects a non-negative integer\n");
                return 2;
            }
            have_seed = true;
        } else {
            fprintf(stderr, "error: unknown or incomplete option: %s\n\n", argv[i]);
            print_usage(argv[0]);
            return 2;
        }
    }

    if (recipe_path == NULL || input_dir == NULL || output_dir == NULL) {
        fprintf(stderr, "error: --recipe, --input, and --output are required\n\n");
        print_usage(argv[0]);
        return 2;
    }

    char error[512] = {0};
    recipe_t recipe;
    if (!recipe_load(recipe_path, &recipe, error, sizeof(error))) {
        fprintf(stderr, "error: %s\n", error);
        return 1;
    }
    if (recipe.count == 0) {
        fprintf(stderr, "error: recipe has no filters: %s\n", recipe_path);
        recipe_free(&recipe);
        return 1;
    }

    if (!have_seed) {
        seed = (uint64_t)time(NULL) ^ ((uint64_t)getpid() << 32);
    }

    if (mkdir(output_dir, 0755) != 0 && errno != EEXIST) {
        fprintf(stderr, "error: cannot create output directory %s: %s\n",
                output_dir, strerror(errno));
        recipe_free(&recipe);
        return 1;
    }

    string_list_t inputs;
    if (!list_files(input_dir, &inputs)) {
        fprintf(stderr, "error: cannot read input directory: %s\n", input_dir);
        recipe_free(&recipe);
        return 1;
    }

    printf("film_roll: recipe=%s seed=%llu\n", recipe_path,
           (unsigned long long)seed);

    size_t processed = 0;
    size_t failed = 0;
    size_t seen_images = 0;

    for (size_t i = 0; i < inputs.count; i++) {
        const char *name = inputs.items[i];
        if (!is_image_filename(name)) {
            continue;
        }
        seen_images++;

        char *input_path = path_join(input_dir, name);
        char *output_name = make_output_name(name);
        char *output_path = output_name != NULL ? path_join(output_dir, output_name) : NULL;
        if (input_path == NULL || output_name == NULL || output_path == NULL) {
            fprintf(stderr, "error: out of memory for %s\n", name);
            free(input_path);
            free(output_name);
            free(output_path);
            failed++;
            continue;
        }
        free(output_name);

        image_t image;
        if (!image_load(input_path, &image)) {
            fprintf(stderr, "skip %s: could not load image\n", name);
            free(input_path);
            free(output_path);
            failed++;
            continue;
        }

        /* Each photo gets its own deterministic stream derived from the
           batch seed and filename, so output does not depend on file order. */
        rng_t rng;
        rng_seed(&rng, seed ^ fnv1a_hash(name));

        if (!pipeline_apply(&recipe, &image, assets_dir, &rng, error, sizeof(error))) {
            fprintf(stderr, "skip %s: %s\n", name, error);
            image_free(&image);
            free(input_path);
            free(output_path);
            failed++;
            continue;
        }

        if (!image_save(output_path, &image)) {
            fprintf(stderr, "skip %s: could not save %s\n", name, output_path);
            image_free(&image);
            free(input_path);
            free(output_path);
            failed++;
            continue;
        }

        printf("wrote %s\n", output_path);
        image_free(&image);
        free(input_path);
        free(output_path);
        processed++;
    }

    string_list_free(&inputs);
    recipe_free(&recipe);

    if (seen_images == 0) {
        fprintf(stderr, "error: no .jpg, .jpeg, or .png files found in %s\n", input_dir);
        return 1;
    }

    printf("film_roll: processed %zu, failed %zu\n", processed, failed);
    return failed == 0 ? 0 : 1;
}
