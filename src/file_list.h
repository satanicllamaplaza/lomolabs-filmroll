#ifndef FILM_ROLL_FILE_LIST_H
#define FILM_ROLL_FILE_LIST_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    char **items;
    size_t count;
} string_list_t;

/* Lists regular files in dir (not directories), sorted by name. */
bool list_files(const char *dir, string_list_t *out);
void string_list_free(string_list_t *list);

/* Caller owns the returned string. */
char *path_join(const char *dir, const char *name);

/* True if path ends in .jpg, .jpeg, or .png (case-insensitive). */
bool is_image_filename(const char *name);

#endif
