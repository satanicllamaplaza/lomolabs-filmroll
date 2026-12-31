#include "recipe.h"

#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "filters.h"

#define JSMN_STATIC
#include "jsmn.h"

#define MAX_TOKENS 1024

static void set_error(char *error, size_t error_size, const char *format, ...)
{
    if (error == NULL || error_size == 0) {
        return;
    }
    va_list args;
    va_start(args, format);
    vsnprintf(error, error_size, format, args);
    va_end(args);
}

static bool token_equals(const char *json, const jsmntok_t *token, const char *text)
{
    if (token->type != JSMN_STRING) {
        return false;
    }
    const size_t len = strlen(text);
    return (size_t)(token->end - token->start) == len &&
           memcmp(json + token->start, text, len) == 0;
}

static bool token_to_double(const char *json, const jsmntok_t *token, double *out)
{
    if (token->type != JSMN_PRIMITIVE) {
        return false;
    }
    const int len = token->end - token->start;
    if (len <= 0 || len >= 64) {
        return false;
    }
    char buffer[64];
    memcpy(buffer, json + token->start, (size_t)len);
    buffer[len] = '\0';

    char *end = NULL;
    errno = 0;
    const double value = strtod(buffer, &end);
    if (end == buffer || *end != '\0' || errno == ERANGE || !isfinite(value)) {
        return false;
    }
    *out = value;
    return true;
}

static bool token_to_string(const char *json, const jsmntok_t *token,
                            char *out, size_t out_size)
{
    if (token->type != JSMN_STRING) {
        return false;
    }
    const int len = token->end - token->start;
    if (len < 0 || (size_t)len >= out_size) {
        return false;
    }
    memcpy(out, json + token->start, (size_t)len);
    out[len] = '\0';
    return true;
}

/* Returns the token index immediately after this token's subtree. */
static int skip_value(const jsmntok_t *tokens, int index)
{
    const jsmntok_t *token = &tokens[index];
    if (token->type == JSMN_OBJECT) {
        int cursor = index + 1;
        for (int i = 0; i < token->size; i++) {
            cursor = skip_value(tokens, cursor); /* key */
            cursor = skip_value(tokens, cursor); /* value */
        }
        return cursor;
    }
    if (token->type == JSMN_ARRAY) {
        int cursor = index + 1;
        for (int i = 0; i < token->size; i++) {
            cursor = skip_value(tokens, cursor);
        }
        return cursor;
    }
    return index + 1;
}

static char *read_whole_file(const char *path, size_t *out_size)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0L, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }
    const long size = ftell(file);
    if (size < 0) {
        fclose(file);
        return NULL;
    }
    rewind(file);

    char *buffer = malloc((size_t)size + 1);
    if (buffer == NULL) {
        fclose(file);
        return NULL;
    }
    const size_t read_size = fread(buffer, 1, (size_t)size, file);
    fclose(file);
    if (read_size != (size_t)size) {
        free(buffer);
        return NULL;
    }
    buffer[size] = '\0';
    *out_size = (size_t)size;
    return buffer;
}

const char *filter_type_name(filter_type_t type)
{
    switch (type) {
        case FILTER_BLACK_AND_WHITE:
            return "black_and_white";
        case FILTER_EXPIRED_FILM:
            return "expired_film";
        case FILTER_FLIP_THE_BROWNIE:
            return "flip_the_brownie";
        case FILTER_FILM_SOUP:
            return "film_soup";
        default:
            return "invalid";
    }
}

static bool parse_filter_object(const char *json, const jsmntok_t *tokens,
                                int object_index, filter_step_t *step,
                                char *error, size_t error_size)
{
    bool has_name = false;
    char name[64] = {0};
    double fade_intensity = 100.0;
    double blur = 10.0;
    double soak_time = 100.0;
    char soup[16] = {0};
    bool has_soup = false;

    const int pairs = tokens[object_index].size;
    int cursor = object_index + 1;
    for (int p = 0; p < pairs; p++) {
        const jsmntok_t *key = &tokens[cursor];
        const jsmntok_t *value = &tokens[cursor + 1];

        if (token_equals(json, key, "filter_name")) {
            if (!token_to_string(json, value, name, sizeof(name))) {
                set_error(error, error_size, "invalid filter_name");
                return false;
            }
            has_name = true;
        } else if (token_equals(json, key, "fade_intensity")) {
            if (!token_to_double(json, value, &fade_intensity)) {
                set_error(error, error_size, "fade_intensity must be a number");
                return false;
            }
        } else if (token_equals(json, key, "blur")) {
            if (!token_to_double(json, value, &blur)) {
                set_error(error, error_size, "blur must be a number");
                return false;
            }
        } else if (token_equals(json, key, "soup")) {
            if (!token_to_string(json, value, soup, sizeof(soup))) {
                set_error(error, error_size, "soup must be a short string");
                return false;
            }
            has_soup = true;
        } else if (token_equals(json, key, "soak_time")) {
            if (!token_to_double(json, value, &soak_time)) {
                set_error(error, error_size, "soak_time must be a number");
                return false;
            }
        } else {
            set_error(error, error_size, "unknown recipe key: %.*s",
                      key->end - key->start, json + key->start);
            return false;
        }

        cursor = skip_value(tokens, cursor + 1);
    }

    if (!has_name) {
        set_error(error, error_size, "filter is missing filter_name");
        return false;
    }

    memset(step, 0, sizeof(*step));
    if (strcmp(name, "black_and_white") == 0) {
        if (fade_intensity < 0.0 || fade_intensity > 100.0) {
            set_error(error, error_size, "fade_intensity must be between 0 and 100");
            return false;
        }
        step->type = FILTER_BLACK_AND_WHITE;
        step->params.black_and_white.fade_intensity = fade_intensity;
    } else if (strcmp(name, "expired_film") == 0) {
        step->type = FILTER_EXPIRED_FILM;
    } else if (strcmp(name, "flip_the_brownie") == 0) {
        if (blur < 0.0) {
            set_error(error, error_size, "blur must be zero or greater");
            return false;
        }
        step->type = FILTER_FLIP_THE_BROWNIE;
        step->params.flip_the_brownie.blur = blur;
    } else if (strcmp(name, "film_soup") == 0) {
        if (!has_soup || !film_soup_is_valid(soup)) {
            set_error(error, error_size,
                      "film_soup needs soup set to beer, gin, rose, rum, or whiskey");
            return false;
        }
        if (soak_time < 0.0 || soak_time > 100.0) {
            set_error(error, error_size, "soak_time must be between 0 and 100");
            return false;
        }
        step->type = FILTER_FILM_SOUP;
        snprintf(step->params.film_soup.soup, sizeof(step->params.film_soup.soup), "%s", soup);
        step->params.film_soup.soak_time = soak_time;
    } else {
        set_error(error, error_size, "unknown filter_name: %s", name);
        return false;
    }

    return true;
}

bool recipe_load(const char *path, recipe_t *out, char *error, size_t error_size)
{
    out->steps = NULL;
    out->count = 0;

    size_t size = 0;
    char *json = read_whole_file(path, &size);
    if (json == NULL) {
        set_error(error, error_size, "cannot read recipe file: %s", path);
        return false;
    }

    jsmntok_t *tokens = calloc(MAX_TOKENS, sizeof(jsmntok_t));
    if (tokens == NULL) {
        free(json);
        set_error(error, error_size, "out of memory");
        return false;
    }

    jsmn_parser parser;
    jsmn_init(&parser);
    const int token_count = jsmn_parse(&parser, json, size, tokens, MAX_TOKENS);
    if (token_count < 0) {
        set_error(error, error_size, "invalid JSON in recipe: %s", path);
        free(tokens);
        free(json);
        return false;
    }
    if (token_count == 0 || tokens[0].type != JSMN_ARRAY) {
        set_error(error, error_size, "recipe must be a JSON array of filters");
        free(tokens);
        free(json);
        return false;
    }

    const int count = tokens[0].size;
    filter_step_t *steps = NULL;
    if (count > 0) {
        steps = calloc((size_t)count, sizeof(filter_step_t));
        if (steps == NULL) {
            set_error(error, error_size, "out of memory");
            free(tokens);
            free(json);
            return false;
        }
    }

    int cursor = 1;
    for (int i = 0; i < count; i++) {
        if (tokens[cursor].type != JSMN_OBJECT) {
            set_error(error, error_size, "filter at index %d must be an object", i);
            free(steps);
            free(tokens);
            free(json);
            return false;
        }
        if (!parse_filter_object(json, tokens, cursor, &steps[i], error, error_size)) {
            free(steps);
            free(tokens);
            free(json);
            return false;
        }
        cursor = skip_value(tokens, cursor);
    }

    free(tokens);
    free(json);

    out->steps = steps;
    out->count = (size_t)count;
    return true;
}

void recipe_free(recipe_t *recipe)
{
    if (recipe == NULL) {
        return;
    }
    free(recipe->steps);
    recipe->steps = NULL;
    recipe->count = 0;
}
