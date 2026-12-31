#include "file_list.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int compare_names(const void *left, const void *right)
{
    const char *a = *(const char *const *)left;
    const char *b = *(const char *const *)right;
    return strcmp(a, b);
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

bool list_files(const char *dir, string_list_t *out)
{
    out->items = NULL;
    out->count = 0;

    DIR *handle = opendir(dir);
    if (handle == NULL) {
        return false;
    }

    size_t capacity = 0;
    struct dirent *entry = NULL;
    while ((entry = readdir(handle)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        char *full_path = path_join(dir, entry->d_name);
        if (full_path == NULL) {
            closedir(handle);
            string_list_free(out);
            return false;
        }

        struct stat info;
        const bool is_regular = stat(full_path, &info) == 0 && S_ISREG(info.st_mode);
        free(full_path);
        if (!is_regular) {
            continue;
        }

        if (out->count == capacity) {
            const size_t new_capacity = capacity == 0 ? 16 : capacity * 2;
            char **new_items = realloc(out->items, new_capacity * sizeof(char *));
            if (new_items == NULL) {
                closedir(handle);
                string_list_free(out);
                return false;
            }
            out->items = new_items;
            capacity = new_capacity;
        }

        char *copy = strdup(entry->d_name);
        if (copy == NULL) {
            closedir(handle);
            string_list_free(out);
            return false;
        }
        out->items[out->count++] = copy;
    }

    closedir(handle);
    if (out->count > 1) {
        qsort(out->items, out->count, sizeof(char *), compare_names);
    }
    return true;
}

void string_list_free(string_list_t *list)
{
    if (list == NULL) {
        return;
    }
    for (size_t i = 0; i < list->count; i++) {
        free(list->items[i]);
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
}

char *path_join(const char *dir, const char *name)
{
    const size_t dir_len = strlen(dir);
    const size_t name_len = strlen(name);
    const bool needs_slash = dir_len > 0 && dir[dir_len - 1] != '/';
    char *path = malloc(dir_len + (needs_slash ? 1 : 0) + name_len + 1);
    if (path == NULL) {
        return NULL;
    }
    memcpy(path, dir, dir_len);
    size_t offset = dir_len;
    if (needs_slash) {
        path[offset++] = '/';
    }
    memcpy(path + offset, name, name_len + 1);
    return path;
}

bool is_image_filename(const char *name)
{
    return ends_with_ci(name, ".jpg") || ends_with_ci(name, ".jpeg") ||
           ends_with_ci(name, ".png");
}
