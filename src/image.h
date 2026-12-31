#ifndef FILM_ROLL_IMAGE_H
#define FILM_ROLL_IMAGE_H

#include <stdbool.h>

/* Always 8-bit RGBA, 4 bytes per pixel, row-major. */
typedef struct {
    int width;
    int height;
    unsigned char *pixels;
} image_t;

bool image_load(const char *path, image_t *out);
bool image_save(const char *path, const image_t *image);
bool image_copy(const image_t *src, image_t *dst);
void image_free(image_t *image);

bool image_resize_bilinear(const image_t *src, int width, int height, image_t *dst);

#endif
