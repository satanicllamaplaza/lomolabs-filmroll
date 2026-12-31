#include "filters.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file_list.h"

static unsigned char clamp_u8(double value)
{
    if (value <= 0.0) {
        return 0;
    }
    if (value >= 255.0) {
        return 255;
    }
    return (unsigned char)(value + 0.5);
}

static bool ends_with_ci(const char *text, const char *suffix)
{
    const size_t text_len = strlen(text);
    const size_t suffix_len = strlen(suffix);
    if (text_len < suffix_len) {
        return false;
    }
    const char *tail = text + text_len - suffix_len;
    for (size_t i = 0; i < suffix_len; i++) {
        char a = tail[i];
        char b = suffix[i];
        if (a >= 'A' && a <= 'Z') {
            a = (char)(a - 'A' + 'a');
        }
        if (b >= 'A' && b <= 'Z') {
            b = (char)(b - 'A' + 'a');
        }
        if (a != b) {
            return false;
        }
    }
    return true;
}

static bool pick_random_png(const char *dir, rng_t *rng, char **out_path,
                            char *error, size_t error_size)
{
    string_list_t files;
    if (!list_files(dir, &files)) {
        snprintf(error, error_size, "cannot read asset directory: %s", dir);
        return false;
    }

    size_t png_count = 0;
    for (size_t i = 0; i < files.count; i++) {
        if (ends_with_ci(files.items[i], ".png")) {
            png_count++;
        }
    }
    if (png_count == 0) {
        snprintf(error, error_size, "no PNG assets in: %s", dir);
        string_list_free(&files);
        return false;
    }

    const uint32_t target = rng_below(rng, (uint32_t)png_count);
    const char *chosen = NULL;
    size_t seen = 0;
    for (size_t i = 0; i < files.count; i++) {
        if (!ends_with_ci(files.items[i], ".png")) {
            continue;
        }
        if (seen == target) {
            chosen = files.items[i];
            break;
        }
        seen++;
    }

    char *path = path_join(dir, chosen);
    string_list_free(&files);
    if (path == NULL) {
        snprintf(error, error_size, "out of memory while choosing asset");
        return false;
    }
    *out_path = path;
    return true;
}

bool filter_black_and_white(image_t *image, double fade_intensity,
                            char *error, size_t error_size)
{
    (void)error;
    (void)error_size;

    if (image == NULL || image->pixels == NULL) {
        return false;
    }

    double strength = fade_intensity / 100.0;
    if (strength < 0.0) {
        strength = 0.0;
    }
    if (strength > 1.0) {
        strength = 1.0;
    }

    const size_t pixels = (size_t)image->width * (size_t)image->height;
    for (size_t i = 0; i < pixels; i++) {
        unsigned char *p = image->pixels + i * 4;
        const double gray = 0.299 * p[0] + 0.587 * p[1] + 0.114 * p[2];
        for (int c = 0; c < 3; c++) {
            p[c] = clamp_u8((1.0 - strength) * p[c] + strength * gray);
        }
    }
    return true;
}

bool filter_expired_film(image_t *image, const char *assets_dir, rng_t *rng,
                         char *error, size_t error_size)
{
    if (image == NULL || image->pixels == NULL) {
        return false;
    }

    char *asset_dir = path_join(assets_dir, "expired_film_flares");
    if (asset_dir == NULL) {
        snprintf(error, error_size, "out of memory");
        return false;
    }

    char *wash_path = NULL;
    if (!pick_random_png(asset_dir, rng, &wash_path, error, error_size)) {
        free(asset_dir);
        return false;
    }
    free(asset_dir);

    image_t wash;
    if (!image_load(wash_path, &wash)) {
        snprintf(error, error_size, "cannot load wash image: %s", wash_path);
        free(wash_path);
        return false;
    }
    free(wash_path);

    image_t resized;
    if (!image_resize_bilinear(&wash, image->width, image->height, &resized)) {
        snprintf(error, error_size, "cannot resize wash image");
        image_free(&wash);
        return false;
    }
    image_free(&wash);

    const size_t pixels = (size_t)image->width * (size_t)image->height;
    for (size_t i = 0; i < pixels; i++) {
        unsigned char *p = image->pixels + i * 4;
        const unsigned char *w = resized.pixels + i * 4;
        const double factor = 0.45 * ((double)w[3] / 255.0);
        for (int c = 0; c < 3; c++) {
            p[c] = clamp_u8((double)p[c] * (1.0 - factor) + (double)w[c] * factor);
        }
        p[3] = 255;
    }
    image_free(&resized);

    int channels[3] = {0, 1, 2};
    for (int i = 2; i > 0; i--) {
        const int j = (int)rng_below(rng, (uint32_t)(i + 1));
        const int tmp = channels[i];
        channels[i] = channels[j];
        channels[j] = tmp;
    }

    for (size_t i = 0; i < pixels; i++) {
        unsigned char *p = image->pixels + i * 4;
        const double reduce = rng_uniform(rng, 0.4, 1.0);
        const double enhance_1 = rng_uniform(rng, 1.0, 1.3);
        const double enhance_2 = rng_uniform(rng, 1.0, 1.3);
        p[channels[0]] = clamp_u8((double)p[channels[0]] * reduce);
        p[channels[1]] = clamp_u8((double)p[channels[1]] * enhance_1);
        p[channels[2]] = clamp_u8((double)p[channels[2]] * enhance_2);
    }
    return true;
}

static float *make_gaussian_kernel(double sigma, int *out_radius)
{
    int radius = (int)ceil(3.0 * sigma);
    if (radius < 1) {
        radius = 1;
    }
    const int size = radius * 2 + 1;
    float *kernel = malloc((size_t)size * sizeof(float));
    if (kernel == NULL) {
        return NULL;
    }

    double sum = 0.0;
    for (int i = -radius; i <= radius; i++) {
        const double value = exp(-((double)i * (double)i) / (2.0 * sigma * sigma));
        kernel[i + radius] = (float)value;
        sum += value;
    }
    for (int i = 0; i < size; i++) {
        kernel[i] = (float)(kernel[i] / sum);
    }
    *out_radius = radius;
    return kernel;
}

static bool gaussian_blur_rgb(const image_t *src, double sigma, image_t *dst)
{
    int radius = 0;
    float *kernel = make_gaussian_kernel(sigma, &radius);
    if (kernel == NULL) {
        return false;
    }

    const int width = src->width;
    const int height = src->height;
    const size_t pixels = (size_t)width * (size_t)height;
    float *temp = malloc(pixels * 3 * sizeof(float));
    unsigned char *out_pixels = malloc(pixels * 4);
    if (temp == NULL || out_pixels == NULL) {
        free(kernel);
        free(temp);
        free(out_pixels);
        return false;
    }

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            double sums[3] = {0.0, 0.0, 0.0};
            for (int k = -radius; k <= radius; k++) {
                int sx = x + k;
                if (sx < 0) {
                    sx = 0;
                } else if (sx >= width) {
                    sx = width - 1;
                }
                const unsigned char *p = src->pixels + ((size_t)y * width + sx) * 4;
                const float weight = kernel[k + radius];
                for (int c = 0; c < 3; c++) {
                    sums[c] += (double)p[c] * weight;
                }
            }
            float *out = temp + ((size_t)y * width + x) * 3;
            for (int c = 0; c < 3; c++) {
                out[c] = (float)sums[c];
            }
        }
    }

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            double sums[3] = {0.0, 0.0, 0.0};
            for (int k = -radius; k <= radius; k++) {
                int sy = y + k;
                if (sy < 0) {
                    sy = 0;
                } else if (sy >= height) {
                    sy = height - 1;
                }
                const float *p = temp + ((size_t)sy * width + x) * 3;
                const float weight = kernel[k + radius];
                for (int c = 0; c < 3; c++) {
                    sums[c] += (double)p[c] * weight;
                }
            }
            unsigned char *out = out_pixels + ((size_t)y * width + x) * 4;
            for (int c = 0; c < 3; c++) {
                out[c] = clamp_u8(sums[c]);
            }
            out[3] = 255;
        }
    }

    free(kernel);
    free(temp);
    dst->width = width;
    dst->height = height;
    dst->pixels = out_pixels;
    return true;
}

bool filter_flip_the_brownie(image_t *image, double blur_radius,
                             char *error, size_t error_size)
{
    if (image == NULL || image->pixels == NULL) {
        return false;
    }
    if (blur_radius <= 0.0) {
        return true;
    }

    image_t blurred;
    if (!gaussian_blur_rgb(image, blur_radius, &blurred)) {
        snprintf(error, error_size, "cannot allocate blur buffers");
        return false;
    }

    const int width = image->width;
    const int height = image->height;
    const double cx = (double)width / 2.0;
    const double cy = (double)height / 2.0;
    const double center_radius = (double)(width < height ? width : height) / 4.0;
    const double max_distance = hypot(cx, cy);
    const double denominator = max_distance - center_radius;

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const size_t offset = ((size_t)y * width + x) * 4;
            unsigned char *p = image->pixels + offset;
            const unsigned char *b = blurred.pixels + offset;
            const double distance = hypot((double)x - cx, (double)y - cy);

            double falloff = 0.0;
            if (denominator > 0.0) {
                falloff = (distance - center_radius) / denominator;
                if (falloff < 0.0) {
                    falloff = 0.0;
                } else if (falloff > 1.0) {
                    falloff = 1.0;
                }
                falloff *= falloff;
            } else {
                falloff = 1.0;
            }

            const double sharp = 1.0 - falloff;
            for (int c = 0; c < 3; c++) {
                p[c] = clamp_u8((double)p[c] * sharp + (double)b[c] * (1.0 - sharp));
            }
        }
    }

    image_free(&blurred);
    return true;
}

bool film_soup_is_valid(const char *soup)
{
    static const char *const valid[] = {"beer", "gin", "rose", "rum", "whiskey"};
    if (soup == NULL) {
        return false;
    }
    for (size_t i = 0; i < sizeof(valid) / sizeof(valid[0]); i++) {
        if (strcmp(soup, valid[i]) == 0) {
            return true;
        }
    }
    return false;
}

bool filter_film_soup(image_t *image, const char *soup, double soak_time,
                      const char *assets_dir, rng_t *rng,
                      char *error, size_t error_size)
{
    if (image == NULL || image->pixels == NULL) {
        return false;
    }
    if (!film_soup_is_valid(soup)) {
        snprintf(error, error_size, "unknown soup type: %s", soup != NULL ? soup : "(null)");
        return false;
    }

    char *soups_dir = path_join(assets_dir, "film_soups");
    if (soups_dir == NULL) {
        snprintf(error, error_size, "out of memory");
        return false;
    }
    char *soup_dir = path_join(soups_dir, soup);
    free(soups_dir);
    if (soup_dir == NULL) {
        snprintf(error, error_size, "out of memory");
        return false;
    }

    char *soup_path = NULL;
    if (!pick_random_png(soup_dir, rng, &soup_path, error, error_size)) {
        free(soup_dir);
        return false;
    }
    free(soup_dir);

    image_t layer;
    if (!image_load(soup_path, &layer)) {
        snprintf(error, error_size, "cannot load soup image: %s", soup_path);
        free(soup_path);
        return false;
    }
    free(soup_path);

    image_t resized;
    if (!image_resize_bilinear(&layer, image->width, image->height, &resized)) {
        snprintf(error, error_size, "cannot resize soup image");
        image_free(&layer);
        return false;
    }
    image_free(&layer);

    double strength = soak_time / 100.0;
    if (strength < 0.0) {
        strength = 0.0;
    }
    if (strength > 1.0) {
        strength = 1.0;
    }

    const size_t pixels = (size_t)image->width * (size_t)image->height;
    for (size_t i = 0; i < pixels; i++) {
        unsigned char *p = image->pixels + i * 4;
        const unsigned char *s = resized.pixels + i * 4;
        const double brightness = ((double)p[0] + (double)p[1] + (double)p[2]) / (3.0 * 255.0);
        const double dominance = strength * pow(brightness, 1.25);
        for (int c = 0; c < 3; c++) {
            p[c] = clamp_u8((double)p[c] * (1.0 - dominance) + (double)s[c] * dominance);
        }
    }

    image_free(&resized);
    return true;
}
