#include "include/core/map_loader.h"
#include "include/core/rl/raylib.h"
#include "include/core/tile.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CORE_FILE_META_TOKEN "[META]"
#define CORE_FILE_SPAWN_TOKEN "[SPAWN]"
#define CORE_FILE_SECTOR_TOKEN "[SECTOR]"
#define CORE_FILE_TILES_TOKEN "TILES="
#define CORE_FILE_MAX_KEY_SIZE 256
#define CORE_FILE_MAX_VALUE_SIZE 256

typedef enum {
    FILE_SECTION_UNDEFINED = 0,
    FILE_SECTION_META,
    FILE_SECTION_SPAWN,
    FILE_SECTION_SECTOR,
    FILE_SECTION_SECTOR_TILES,

} FileSection;

typedef struct {
    char key[CORE_FILE_MAX_KEY_SIZE];
    char value[CORE_FILE_MAX_VALUE_SIZE];

} KeyValuePair;

// *************************************
// Static functions declarated.
// *************************************
static void read_file(Map **map_ptr, const char *file_path);
static bool close_file_section(Map *map, FileSection section, int tiles_row);
static bool validate_map_data(const Map *map);
static int find_sector_index(const Map *map, int sector_id);

static bool is_empty_line(const char *line);
static FileSection get_file_section_by_line(const char *line);
static const char *file_section_name(FileSection section);

static bool allocate_tiles(Sector *const sector, const char *line, int y);
static bool parse_key_value(KeyValuePair *pair, const char *line);
static bool text_to_float(const char *text, float *field);
static bool text_to_int(const char *text, int *field);
static bool copy_text(const char *src, char *dest, size_t dest_size);
static bool append_sector(Sector **sectors_ptr, int *count);

static bool save_field_meta(Meta *const meta, KeyValuePair *pair);
static bool save_field_spawn(Spawn *const spawn, KeyValuePair *pair);
static bool save_field_sector(Sector *const sector, KeyValuePair *pair);

// *************************************
// Public functions implemented.
// *************************************

Map *map_load(const char *file_path) {
    Map *map = NULL;

    read_file(&map, file_path);
    if (!map) {
        TraceLog(LOG_ERROR, "[Map] Could not load map '%s'.", file_path ? file_path : "(null)");
    }

    return map;
}

void map_unload(Map **map_ptr) {
    if (!map_ptr || !(*map_ptr)) {
        return;
    }

    if ((*map_ptr)->sectors) {
        for (int i = 0; i < (*map_ptr)->sectors_count; ++i) {
            if ((*map_ptr)->sectors[i].tiles) {
                free((*map_ptr)->sectors[i].tiles);
                (*map_ptr)->sectors[i].tiles = NULL;
            }
        }

        free((*map_ptr)->sectors);
        (*map_ptr)->sectors = NULL;
        (*map_ptr)->sectors_count = 0;
    }

    free(*map_ptr);
    *map_ptr = NULL;
}

// *************************************
// Static functions implemented.
// *************************************
static void read_file(Map **map_ptr, const char *file_path) {
    if (!map_ptr || !file_path || !*file_path) {
        TraceLog(LOG_ERROR, "[Map] read_file received an invalid file path or null map_ptr.");
        return;
    }

    FILE *file = fopen(file_path, "r");
    if (!file) {
        int saved_errno = errno;
        TraceLog(LOG_ERROR, "[Map] Cannot open map file '%s': %s.", file_path,
                 strerror(saved_errno));
        return;
    }

    *(map_ptr) = malloc(sizeof(**map_ptr));
    if (!(*map_ptr)) {
        int saved_errno = errno;
        TraceLog(LOG_ERROR, "[Map] Cannot allocate Map (%zu bytes) for '%s': %s.",
                 sizeof(**map_ptr), file_path, strerror(saved_errno));
        fclose(file);
        (*map_ptr) = NULL;
        return;
    }
    (**map_ptr) = (Map){0};

    char line[256];
    FileSection current_section = FILE_SECTION_UNDEFINED;
    KeyValuePair pair = {0};
    bool has_error = false;
    int tiles_row = 0;
    size_t line_number = 0;

    while (!has_error && fgets(line, sizeof(line), file) != NULL) {
        ++line_number;
        line[strcspn(line, "\n\r")] = '\0';

        if (is_empty_line(line)) {
            continue;
        }

        if (line[0] == '[' || strcmp(line, CORE_FILE_TILES_TOKEN) == 0) {
            if (!close_file_section(*map_ptr, current_section, tiles_row)) {
                has_error = true;
                continue;
            }

            current_section = get_file_section_by_line(line);
            tiles_row = 0;

            if (current_section == FILE_SECTION_UNDEFINED) {
                TraceLog(LOG_ERROR, "[Map] Unknown section header at line %zu in '%s': '%s'.",
                         line_number, file_path, line);
            } else if (current_section == FILE_SECTION_SECTOR) {
                has_error = !append_sector(&(*map_ptr)->sectors, &(*map_ptr)->sectors_count);
            } else if (current_section == FILE_SECTION_SECTOR_TILES) {
                if ((*map_ptr)->sectors_count <= 0) {
                    TraceLog(LOG_ERROR,
                             "[Map] TILES= block without a preceding [SECTOR] at line %zu.",
                             line_number);
                    has_error = true;
                } else {
                    Sector *sector = &(*map_ptr)->sectors[(*map_ptr)->sectors_count - 1];
                    if (sector->tiles != NULL) {
                        TraceLog(LOG_ERROR,
                                 "[Map] Duplicate TILES block for sector id %d at line %zu.",
                                 sector->id, line_number);
                        has_error = true;
                    }
                }
            }

            continue;
        }

        if (current_section == FILE_SECTION_SECTOR_TILES) {
            int index = (*map_ptr)->sectors_count - 1;
            if (index < 0) {
                TraceLog(LOG_ERROR,
                         "[Map] Tile row found without an open sector at line %zu: '%s'.",
                         line_number, line);
                has_error = true;
                continue;
            }

            has_error = !allocate_tiles(&(*map_ptr)->sectors[index], line, tiles_row);
            if (!has_error) {
                ++tiles_row;
            }
            continue;
        }

        has_error = !parse_key_value(&pair, line);
        if (has_error) {
            continue;
        }

        bool field_ok = true;
        switch (current_section) {
            case FILE_SECTION_META:
                field_ok = save_field_meta(&(*map_ptr)->meta, &pair);
                break;
            case FILE_SECTION_SPAWN:
                field_ok = save_field_spawn(&(*map_ptr)->spawn, &pair);
                break;
            case FILE_SECTION_SECTOR: {
                int index = (*map_ptr)->sectors_count - 1;
                if (index < 0) {
                    TraceLog(LOG_ERROR,
                             "[Map] Sector field without an open sector at line %zu (key '%s').",
                             line_number, pair.key);
                    has_error = true;
                    break;
                }

                field_ok = save_field_sector(&(*map_ptr)->sectors[index], &pair);
                break;
            }
            default:
                TraceLog(LOG_WARNING,
                         "[Map] Ignoring key outside a known section at line %zu: '%s'.",
                         line_number, pair.key);
                break;
        }

        if (!field_ok) {
            TraceLog(LOG_ERROR, "[Map] Invalid field at line %zu in [%s]: key='%s', value='%s'.",
                     line_number, file_section_name(current_section), pair.key, pair.value);
            has_error = true;
        }

        pair = (KeyValuePair){0};
    }

    if (!has_error) {
        has_error = !close_file_section(*map_ptr, current_section, tiles_row);
    }
    if (!has_error) {
        has_error = !validate_map_data(*map_ptr);
    }
    if (!has_error && ferror(file)) {
        TraceLog(LOG_ERROR, "[Map] File read error in '%s' near line %zu.", file_path,
                 line_number + 1);
        has_error = true;
    }

    if (fclose(file) != 0) {
        TraceLog(LOG_ERROR, "[Map] Error closing file '%s'.", file_path);
        has_error = true;
    }

    if (has_error) {
        TraceLog(LOG_ERROR,
                 "[Map] Map loading aborted for '%s' at line %zu (section %s). Partial data freed.",
                 file_path, line_number, file_section_name(current_section));
        map_unload(map_ptr);
    }
}

static bool close_file_section(Map *map, FileSection section, int tiles_row) {
    if (!map) {
        TraceLog(LOG_ERROR, "[Map] close_file_section received a null argument.");
        return false;
    }

    if (section == FILE_SECTION_SECTOR_TILES) {
        if (map->sectors_count <= 0) {
            TraceLog(LOG_ERROR, "[Map] Closed TILES block with no open sector.");
            return false;
        }

        const Sector *sector = &map->sectors[map->sectors_count - 1];
        if (tiles_row != sector->height) {
            TraceLog(LOG_ERROR, "[Map] Sector id %d expected %d tile rows but found %d.",
                     sector->id, sector->height, tiles_row);
            return false;
        }
    }

    return true;
}

static bool validate_map_data(const Map *map) {
    if (!map) {
        TraceLog(LOG_ERROR, "[Map] validate_map_data received a null map.");
        return false;
    }

    if (!isfinite(map->meta.unit) || map->meta.unit <= 0.0f) {
        TraceLog(LOG_ERROR, "[Map] META UNIT must be a positive finite number (got %g).",
                 (double)map->meta.unit);
        return false;
    }

    if (!isfinite(map->meta.step) || map->meta.step <= 0.0f) {
        TraceLog(LOG_ERROR, "[Map] META STEP must be a positive finite number (got %g).",
                 (double)map->meta.step);
        return false;
    }

    if (map->sectors_count <= 0 || !map->sectors) {
        TraceLog(LOG_ERROR, "[Map] Map must contain at least one [SECTOR].");
        return false;
    }

    for (int i = 0; i < map->sectors_count; ++i) {
        const Sector *sector = &map->sectors[i];
        if (sector->width <= 0 || sector->height <= 0 || !sector->tiles) {
            TraceLog(LOG_ERROR, "[Map] Sector id %d has invalid dimensions or missing TILES.",
                     sector->id);
            return false;
        }

        if (!isfinite(sector->floor) || !isfinite(sector->ceiling) ||
            sector->ceiling <= sector->floor) {
            TraceLog(LOG_ERROR,
                     "[Map] Sector id %d must satisfy CEILING > FLOOR (floor=%g, ceiling=%g).",
                     sector->id, (double)sector->floor, (double)sector->ceiling);
            return false;
        }

        for (int j = i + 1; j < map->sectors_count; ++j) {
            if (sector->id == map->sectors[j].id) {
                TraceLog(LOG_ERROR, "[Map] Duplicate sector ID: %d.", sector->id);
                return false;
            }
        }
    }

    if (find_sector_index(map, map->spawn.sector_id) < 0) {
        TraceLog(LOG_ERROR, "[Map] SPAWN references unknown sector ID %d.", map->spawn.sector_id);
        return false;
    }

    return true;
}

static int find_sector_index(const Map *map, int sector_id) {
    if (!map || !map->sectors) {
        return -1;
    }

    for (int i = 0; i < map->sectors_count; ++i) {
        if (map->sectors[i].id == sector_id) {
            return i;
        }
    }

    return -1;
}

static bool is_empty_line(const char *line) {
    if (!line) {
        return true;
    }

    while (*line) {
        if (!isspace((unsigned char)*line)) {
            return false;
        }

        ++line;
    }

    return true;
}

static FileSection get_file_section_by_line(const char *line) {
    if (!line) {
        return FILE_SECTION_UNDEFINED;
    }

    if (strcmp(line, CORE_FILE_META_TOKEN) == 0) {
        return FILE_SECTION_META;
    } else if (strcmp(line, CORE_FILE_SPAWN_TOKEN) == 0) {
        return FILE_SECTION_SPAWN;
    } else if (strcmp(line, CORE_FILE_SECTOR_TOKEN) == 0) {
        return FILE_SECTION_SECTOR;
    } else if (strcmp(line, CORE_FILE_TILES_TOKEN) == 0) {
        return FILE_SECTION_SECTOR_TILES;
    }

    return FILE_SECTION_UNDEFINED;
}

static const char *file_section_name(FileSection section) {
    switch (section) {
        case FILE_SECTION_META:
            return "META";
        case FILE_SECTION_SPAWN:
            return "SPAWN";
        case FILE_SECTION_SECTOR:
            return "SECTOR";
        case FILE_SECTION_SECTOR_TILES:
            return "TILES";
        case FILE_SECTION_UNDEFINED:
            return "UNDEFINED";
        default:
            return "UNKNOWN";
    }
}

static bool allocate_tiles(Sector *const sector, const char *line, int y) {
    if (!sector || !line) {
        TraceLog(LOG_ERROR, "[Map] allocate_tiles received a null argument.");
        return false;
    }

    if (sector->width <= 0 || sector->height <= 0) {
        TraceLog(LOG_ERROR,
                 "[Map] Invalid sector dimensions for sector id %d: width=%d, height=%d.",
                 sector->id, sector->width, sector->height);
        return false;
    }

    size_t width = (size_t)sector->width;
    size_t height = (size_t)sector->height;

    if (height > SIZE_MAX / width) {
        TraceLog(LOG_ERROR,
                 "[Map] Tile buffer size overflow for sector id %d: width=%d, height=%d.",
                 sector->id, sector->width, sector->height);
        return false;
    }

    size_t line_length = strlen(line);
    if (line_length != width) {
        TraceLog(LOG_ERROR,
                 "[Map] Invalid tile row length in sector id %d at row %d: expected %d, got %zu.",
                 sector->id, y, sector->width, line_length);
        return false;
    }

    if (y < 0 || (size_t)y >= height) {
        TraceLog(LOG_ERROR, "[Map] Tile row index %d out of range (sector id %d height %d).", y,
                 sector->id, sector->height);
        return false;
    }

    size_t size = width * height;

    if (!sector->tiles) {
        Tile *tmp = malloc(sizeof(*tmp) * size);
        if (!tmp) {
            int saved_errno = errno;
            TraceLog(LOG_ERROR, "[Map] Cannot allocate %zu bytes for tiles of sector id %d: %s.",
                     size, sector->id, strerror(saved_errno));
            return false;
        }

        sector->tiles = tmp;
        memset(sector->tiles, 0, size);
    }

    for (size_t x = 0; x < width; ++x) {
        size_t index = (size_t)y * width + x;
        if (index >= size) {
            TraceLog(LOG_ERROR,
                     "[Map] Tile index %zu out of bounds (buffer size %zu) in sector id %d.", index,
                     size, sector->id);
            return false;
        }

        if (!is_tile_valid(line[x])) {
            TraceLog(LOG_ERROR, "[Map] Tile is not valid %c in sector id %d.", line[x], sector->id);
            return false;
        }

        sector->tiles[index] = line[x];
    }

    return true;
}

static bool parse_key_value(KeyValuePair *pair, const char *line) {
    if (!pair || !line) {
        TraceLog(LOG_ERROR, "[Map] parse_key_value received a null argument.");
        return false;
    }

    const char *separator = strchr(line, '=');
    if (!separator) {
        TraceLog(LOG_ERROR, "[Map] Malformed line (missing '='): '%s'.", line);
        return false;
    }

    size_t key_length = (size_t)(separator - line);
    size_t value_length = strlen(separator + 1);

    if (key_length == 0) {
        TraceLog(LOG_ERROR, "[Map] Empty key in line: '%s'.", line);
        return false;
    }

    if (key_length >= sizeof(pair->key) || value_length >= sizeof(pair->value)) {
        TraceLog(LOG_ERROR, "[Map] Key/value too long (key: %zu/%zu, value: %zu/%zu bytes).",
                 key_length, sizeof(pair->key) - 1, value_length, sizeof(pair->value) - 1);
        return false;
    }

    memcpy(pair->key, line, key_length);
    pair->key[key_length] = '\0';
    memcpy(pair->value, separator + 1, value_length);
    pair->value[value_length] = '\0';

    return true;
}

static bool text_to_float(const char *text, float *field) {
    if (!text || !field) {
        TraceLog(LOG_ERROR, "[Map] text_to_float received a null argument.");
        return false;
    }

    errno = 0;
    char *end = NULL;
    float value = strtof(text, &end);

    if (end == text) {
        TraceLog(LOG_ERROR, "[Map] Invalid float value (no numeric value): '%s'.", text);
        return false;
    }
    if (errno == ERANGE) {
        TraceLog(LOG_ERROR, "[Map] Float value out of range: '%s'.", text);
        return false;
    }
    if (*end != '\0') {
        TraceLog(LOG_ERROR, "[Map] Invalid float value (trailing text '%s' in '%s').", end, text);
        return false;
    }
    if (!isfinite(value)) {
        TraceLog(LOG_ERROR, "[Map] Float value is not finite (nan/inf): '%s'.", text);
        return false;
    }

    *field = value;
    return true;
}

static bool text_to_int(const char *text, int *field) {
    if (!text || !field) {
        TraceLog(LOG_ERROR, "[Map] text_to_int received a null argument.");
        return false;
    }

    errno = 0;
    char *end = NULL;
    long value = strtol(text, &end, 10);

    if (end == text) {
        TraceLog(LOG_ERROR, "[Map] Invalid integer value (no numeric value): '%s'.", text);
        return false;
    }
    if (errno == ERANGE) {
        TraceLog(LOG_ERROR, "[Map] Integer value out of range of long: '%s'.", text);
        return false;
    }
    if (*end != '\0') {
        TraceLog(LOG_ERROR, "[Map] Invalid integer value (trailing text '%s' in '%s').", end, text);
        return false;
    }

    if (value < INT_MIN || value > INT_MAX) {
        TraceLog(LOG_ERROR, "[Map] Integer value out of range of int (%ld): '%s'.", value, text);
        return false;
    }

    *field = (int)value;
    return true;
}

static bool copy_text(const char *src, char *dest, size_t dest_size) {
    if (!src || !dest || dest_size == 0) {
        TraceLog(LOG_ERROR, "[Map] copy_text received an invalid argument.");
        return false;
    }

    size_t length = strlen(src);
    if (length >= dest_size) {
        TraceLog(LOG_ERROR, "[Map] Text too long: %zu characters for a %zu-byte buffer.", length,
                 dest_size);
        return false;
    }

    memcpy(dest, src, length + 1);

    return true;
}

static bool append_sector(Sector **sectors_ptr, int *count) {
    if (!sectors_ptr || !count) {
        TraceLog(LOG_ERROR, "[Map] append_sector received a null argument.");
        return false;
    }

    if (*count < 0) {
        TraceLog(LOG_ERROR, "[Map] Invalid negative sector count: %d.", *count);
        return false;
    }

    size_t new_count = (size_t)*count + 1;
    if (new_count > SIZE_MAX / sizeof(Sector)) {
        TraceLog(LOG_ERROR, "[Map] Sector array size overflow (count=%d).", *count);
        return false;
    }

    Sector *tmp = realloc(*sectors_ptr, sizeof(Sector) * new_count);
    if (!tmp) {
        int saved_errno = errno;
        TraceLog(LOG_ERROR, "[Map] Cannot grow sectors array to %zu sectors: %s.", new_count,
                 strerror(saved_errno));
        return false;
    }

    *sectors_ptr = tmp;
    (*sectors_ptr)[*count] = (Sector){0};
    ++(*count);
    return true;
}

static bool save_field_meta(Meta *const meta, KeyValuePair *pair) {
    if (!meta || !pair) {
        TraceLog(LOG_ERROR, "[Map] save_field_meta received a null argument.");
        return false;
    }

    if (strcmp(pair->key, "NAME") == 0) {
        return copy_text(pair->value, meta->name, sizeof(meta->name));
    } else if (strcmp(pair->key, "VERSION") == 0) {
        return copy_text(pair->value, meta->version, sizeof(meta->version));
    } else if (strcmp(pair->key, "UNIT") == 0) {
        return text_to_float(pair->value, &meta->unit);
    } else if (strcmp(pair->key, "STEP") == 0) {
        return text_to_float(pair->value, &meta->step);
    }

    TraceLog(LOG_ERROR, "[Map] Unknown key in [META]: '%s'.", pair->key);
    return false;
}

static bool save_field_spawn(Spawn *const spawn, KeyValuePair *pair) {
    if (!spawn || !pair) {
        TraceLog(LOG_ERROR, "[Map] save_field_spawn received a null argument.");
        return false;
    }

    if (strcmp(pair->key, "X") == 0) {
        return text_to_float(pair->value, &spawn->x);
    } else if (strcmp(pair->key, "Y") == 0) {
        return text_to_float(pair->value, &spawn->y);
    } else if (strcmp(pair->key, "Z") == 0) {
        return text_to_float(pair->value, &spawn->z);
    } else if (strcmp(pair->key, "YAW") == 0) {
        return text_to_float(pair->value, &spawn->yaw);
    } else if (strcmp(pair->key, "SECTOR") == 0) {
        return text_to_int(pair->value, &spawn->sector_id);
    }

    TraceLog(LOG_ERROR, "[Map] Unknown key in [SPAWN]: '%s'.", pair->key);
    return false;
}

static bool save_field_sector(Sector *const sector, KeyValuePair *pair) {
    if (!sector || !pair) {
        TraceLog(LOG_ERROR, "[Map] save_field_sector received a null argument.");
        return false;
    }

    if (strcmp(pair->key, "ID") == 0) {
        return text_to_int(pair->value, &sector->id);
    } else if (strcmp(pair->key, "X") == 0) {
        return text_to_float(pair->value, &sector->x);
    } else if (strcmp(pair->key, "Z") == 0) {
        return text_to_float(pair->value, &sector->z);
    } else if (strcmp(pair->key, "WIDTH") == 0) {
        return text_to_int(pair->value, &sector->width);
    } else if (strcmp(pair->key, "HEIGHT") == 0) {
        return text_to_int(pair->value, &sector->height);
    } else if (strcmp(pair->key, "FLOOR") == 0) {
        return text_to_float(pair->value, &sector->floor);
    } else if (strcmp(pair->key, "CEILING") == 0) {
        return text_to_float(pair->value, &sector->ceiling);
    }

    TraceLog(LOG_ERROR, "[Map] Unknown key in [SECTOR]: '%s'.", pair->key);
    return false;
}
