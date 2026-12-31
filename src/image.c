#include "image.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

static bool has_extension_ci(const char *path, const char *extension)
{
    const size_t path_len = strlen(path);
    const size_t ext_len = strlen(extension);
    if (path_len < ext_len) {
        return false;
    }

    const char *tail = path + path_len - ext_len;
    for (size_t i = 0; i < ext_len; i++) {
        char a = tail[i];
        char b = extension[i];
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

bool image_load(const char *path, image_t *out)
{
    out->width = 0;
    out->height = 0;
    out->pixels = NULL;

    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char *pixels = stbi_load(path, &width, &height, &channels, 4);
    if (pixels == NULL || width <= 0 || height <= 0) {
        stbi_image_free(pixels);
        return false;
    }

    out->width = width;
    out->height = height;
    out->pixels = pixels;
    return true;
}

bool image_save(const char *path, const image_t *image)
{
    if (image == NULL || image->pixels == NULL) {
        return false;
    }

    if (has_extension_ci(path, ".png")) {
        return stbi_write_png(path, image->width, image->height, 4,
                              image->pixels, image->width * 4) != 0;
    }

    /* JPEG has no alpha channel. */
    const size_t pixel_count = (size_t)image->width * (size_t)image->height;
    unsigned char *rgb = malloc(pixel_count * 3);
    if (rgb == NULL) {
        return false;
    }

    for (size_t i = 0; i < pixel_count; i++) {
        rgb[i * 3 + 0] = image->pixels[i * 4 + 0];
        rgb[i * 3 + 1] = image->pixels[i * 4 + 1];
        rgb[i * 3 + 2] = image->pixels[i * 4 + 2];
    }

    const int ok = stbi_write_jpg(path, image->width, image->height, 3, rgb, 92);
    free(rgb);
    return ok != 0;
}

bool image_copy(const image_t *src, image_t *dst)
{
    if (src == NULL || src->pixels == NULL) {
        return false;
    }

    const size_t size = (size_t)src->width * (size_t)src->height * 4;
    unsigned char *pixels = malloc(size);
    if (pixels == NULL) {
        return false;
    }
    memcpy(pixels, src->pixels, size);

    dst->width = src->width;
    dst->height = src->height;
    dst->pixels = pixels;
    return true;
}

void image_free(image_t *image)
{
    if (image == NULL) {
        return;
    }
    free(image->pixels);
    image->pixels = NULL;
    image->width = 0;
    image->height = 0;
}

bool image_resize_bilinear(const image_t *src, int width, int height, image_t *dst)
{
    if (src == NULL || src->pixels == NULL || width <= 0 || height <= 0) {
        return false;
    }

    unsigned char *pixels = malloc((size_t)width * (size_t)height * 4);
    if (pixels == NULL) {
        return false;
    }

    for (int y = 0; y < height; y++) {
        double sy = ((double)y + 0.5) * (double)src->height / (double)height - 0.5;
        if (sy < 0.0) {
            sy = 0.0;
        }
        if (sy > (double)(src->height - 1)) {
            sy = (double)(src->height - 1);
        }
        const int y0 = (int)sy;
        const int y1 = (y0 + 1 < src->height) ? y0 + 1 : y0;
        const double fy = sy - (double)y0;

        for (int x = 0; x < width; x++) {
            double sx = ((double)x + 0.5) * (double)src->width / (double)width - 0.5;
            if (sx < 0.0) {
                sx = 0.0;
            }
            if (sx > (double)(src->width - 1)) {
                sx = (double)(src->width - 1);
            }
            const int x0 = (int)sx;
            const int x1 = (x0 + 1 < src->width) ? x0 + 1 : x0;
            const double fx = sx - (double)x0;

            const unsigned char *p00 = src->pixels + ((size_t)y0 * src->width + x0) * 4;
            const unsigned char *p10 = src->pixels + ((size_t)y0 * src->width + x1) * 4;
            const unsigned char *p01 = src->pixels + ((size_t)y1 * src->width + x0) * 4;
            const unsigned char *p11 = src->pixels + ((size_t)y1 * src->width + x1) * 4;
            unsigned char *out = pixels + ((size_t)y * width + x) * 4;

            for (int c = 0; c < 4; c++) {
                const double top = (1.0 - fx) * p00[c] + fx * p10[c];
                const double bottom = (1.0 - fx) * p01[c] + fx * p11[c];
                double value = (1.0 - fy) * top + fy * bottom;
                if (value < 0.0) {
                    value = 0.0;
                }
                if (value > 255.0) {
                    value = 255.0;
                }
                out[c] = (unsigned char)(value + 0.5);
            }
        }
    }

    dst->width = width;
    dst->height = height;
    dst->pixels = pixels;
    return true;
}
