#include "include/core/map.h"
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
#define CORE_FILE_CONNECTION_TOKEN "[CONNECTION]"
#define CORE_FILE_TILES_TOKEN "TILES="
#define CORE_FILE_MAX_KEY_SIZE 256
#define CORE_FILE_MAX_VALUE_SIZE 256
#define CORE_MAP_EPSILON 0.0001f

typedef enum {
    FILE_SECTION_UNDEFINED = 0,
    FILE_SECTION_META,
    FILE_SECTION_SPAWN,
    FILE_SECTION_SECTOR,
    FILE_SECTION_SECTOR_TILES,
    FILE_SECTION_CONNECTION,

} FileSection;

typedef struct {
    char key[CORE_FILE_MAX_KEY_SIZE];
    char value[CORE_FILE_MAX_VALUE_SIZE];

} KeyValuePair;

typedef struct {
    bool has_id;
    bool has_from;
    bool has_to;
    bool has_type;
    bool has_width;
    bool has_length;
    bool has_x;
    bool has_z;
    bool has_bottom;
    bool has_top;
    bool has_depth;

} ConnectionFlags;

// *************************************
// Static functions declarated.
// *************************************
static void read_file(Map **map_ptr, const char *file_path);
static bool close_file_section(Map *map, FileSection section, int tiles_row,
                               const ConnectionFlags *flags);
static bool validate_map_data(const Map *map);
static int find_sector_index(const Map *map, int sector_id);

static bool is_empty_line(const char *line);
static FileSection get_file_section_by_line(const char *line);
static const char *file_section_name(FileSection section);
static const char *connection_type_name(ConnectionType type);

static bool allocate_tiles(Sector *const sector, const char *line, int y);
static bool parse_key_value(KeyValuePair *pair, const char *line);
static bool text_to_float(const char *text, float *field);
static bool text_to_int(const char *text, int *field);
static bool text_to_connection_type(const char *text, ConnectionType *type);
static bool copy_text(const char *src, char *dest, size_t dest_size);
static bool append_sector(Sector **sectors_ptr, int *count);
static bool append_connection(Connection **connection_ptr, int *count);

static bool save_field_meta(Meta *const meta, KeyValuePair *pair);
static bool save_field_spawn(Spawn *const spawn, KeyValuePair *pair);
static bool save_field_sector(Sector *const sector, KeyValuePair *pair);
static bool save_field_connection(Connection *const connection, KeyValuePair *pair,
                                  ConnectionFlags *const flags);

static bool finalize_connection(Map *map, Connection *conn, const ConnectionFlags *flags);
static bool finalize_wall_connection(Connection *conn, const ConnectionFlags *flags,
                                     const Sector *from, const Sector *to, float unit);
static bool finalize_vertical_connection(Connection *conn, const ConnectionFlags *flags,
                                         const Sector *from, const Sector *to, float unit);

// *************************************
// Public functions implemented.
// *************************************

Map *map_load(const char *file_path) {
    Map *map = NULL;

    read_file(&map, file_path);
    if (!map) {
        fprintf(stderr, "[Map] Could not load map '%s'.\n",
                file_path ? file_path : "(null)");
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
    }

    free((*map_ptr)->connections);
    (*map_ptr)->connections = NULL;
    (*map_ptr)->connections_count = 0;
    (*map_ptr)->sectors_count = 0;

    free(*map_ptr);
    *map_ptr = NULL;
}

// *************************************
// Static functions implemented.
// *************************************
static void read_file(Map **map_ptr, const char *file_path) {
    if (!map_ptr || !file_path || !*file_path) {
        fprintf(stderr, "[Map] read_file received an invalid file path or null map_ptr.\n");
        return;
    }

    FILE *file = fopen(file_path, "r");
    if (!file) {
        int saved_errno = errno;
        fprintf(stderr, "[Map] Cannot open map file '%s': %s\n", file_path, strerror(saved_errno));
        return;
    }

    *(map_ptr) = malloc(sizeof(**map_ptr));
    if (!(*map_ptr)) {
        int saved_errno = errno;
        fprintf(stderr, "[Map] Cannot allocate Map (%zu bytes) for '%s': %s\n",
                sizeof(**map_ptr), file_path, strerror(saved_errno));
        fclose(file);
        (*map_ptr) = NULL;
        return;
    }
    (**map_ptr) = (Map){0};

    char line[256];
    FileSection current_section = FILE_SECTION_UNDEFINED;
    KeyValuePair pair = {0};
    ConnectionFlags conn_flags = {0};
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
            if (!close_file_section(*map_ptr, current_section, tiles_row, &conn_flags)) {
                has_error = true;
                continue;
            }

            current_section = get_file_section_by_line(line);
            conn_flags = (ConnectionFlags){0};
            tiles_row = 0;

            if (current_section == FILE_SECTION_UNDEFINED) {
                fprintf(stderr, "[Map] Unknown section header at line %zu in '%s': '%s'\n",
                        line_number, file_path, line);
            } else if (current_section == FILE_SECTION_SECTOR) {
                has_error = !append_sector(&(*map_ptr)->sectors, &(*map_ptr)->sectors_count);
            } else if (current_section == FILE_SECTION_CONNECTION) {
                has_error = !append_connection(&(*map_ptr)->connections,
                                               &(*map_ptr)->connections_count);
            } else if (current_section == FILE_SECTION_SECTOR_TILES) {
                if ((*map_ptr)->sectors_count <= 0) {
                    fprintf(stderr, "[Map] TILES= block without a preceding [SECTOR] at line %zu.\n",
                            line_number);
                    has_error = true;
                } else {
                    Sector *sector = &(*map_ptr)->sectors[(*map_ptr)->sectors_count - 1];
                    if (sector->tiles != NULL) {
                        fprintf(stderr, "[Map] Duplicate TILES block for sector id %d at line %zu.\n",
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
                fprintf(stderr, "[Map] Tile row found without an open sector at line %zu: '%s'\n",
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
                    fprintf(stderr,
                            "[Map] Sector field without an open sector at line %zu (key '%s').\n",
                            line_number, pair.key);
                    has_error = true;
                    break;
                }

                field_ok = save_field_sector(&(*map_ptr)->sectors[index], &pair);
                break;
            }
            case FILE_SECTION_CONNECTION: {
                int index = (*map_ptr)->connections_count - 1;
                if (index < 0) {
                    fprintf(stderr,
                            "[Map] Connection field without an open connection at line %zu "
                            "(key '%s').\n",
                            line_number, pair.key);
                    has_error = true;
                    break;
                }

                field_ok = save_field_connection(&(*map_ptr)->connections[index], &pair,
                                                 &conn_flags);
                break;
            }
            default:
                fprintf(stderr, "[Map] Ignoring key outside a known section at line %zu: '%s'\n",
                        line_number, pair.key);
                break;
        }

        if (!field_ok) {
            fprintf(stderr, "[Map] Invalid field at line %zu in [%s]: key='%s', value='%s'\n",
                    line_number, file_section_name(current_section), pair.key, pair.value);
            has_error = true;
        }

        pair = (KeyValuePair){0};
    }

    if (!has_error) {
        has_error = !close_file_section(*map_ptr, current_section, tiles_row, &conn_flags);
    }
    if (!has_error) {
        has_error = !validate_map_data(*map_ptr);
    }
    if (!has_error && ferror(file)) {
        fprintf(stderr, "[Map] File read error in '%s' near line %zu.\n", file_path,
                line_number + 1);
        has_error = true;
    }

    if (fclose(file) != 0) {
        fprintf(stderr, "[Map] Error closing file '%s'.\n", file_path);
        has_error = true;
    }

    if (has_error) {
        fprintf(stderr,
                "[Map] Map loading aborted for '%s' at line %zu (section %s). Partial data freed.\n",
                file_path, line_number, file_section_name(current_section));
        map_unload(map_ptr);
    }
}

static bool close_file_section(Map *map, FileSection section, int tiles_row,
                               const ConnectionFlags *flags) {
    if (!map || !flags) {
        fprintf(stderr, "[Map] close_file_section received a null argument.\n");
        return false;
    }

    if (section == FILE_SECTION_SECTOR_TILES) {
        if (map->sectors_count <= 0) {
            fprintf(stderr, "[Map] Closed TILES block with no open sector.\n");
            return false;
        }

        const Sector *sector = &map->sectors[map->sectors_count - 1];
        if (tiles_row != sector->height) {
            fprintf(stderr, "[Map] Sector id %d expected %d tile rows but found %d.\n",
                    sector->id, sector->height, tiles_row);
            return false;
        }
    } else if (section == FILE_SECTION_CONNECTION) {
        if (map->connections_count <= 0) {
            fprintf(stderr, "[Map] Closed [CONNECTION] block with no connection entry.\n");
            return false;
        }

        return finalize_connection(map, &map->connections[map->connections_count - 1], flags);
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

static bool validate_map_data(const Map *map) {
    if (!map) {
        fprintf(stderr, "[Map] validate_map_data received a null map.\n");
        return false;
    }

    if (!isfinite(map->meta.unit) || map->meta.unit <= 0.0f) {
        fprintf(stderr, "[Map] META UNIT must be a positive finite number (got %g).\n",
                (double)map->meta.unit);
        return false;
    }

    if (!isfinite(map->meta.step) || map->meta.step <= 0.0f) {
        fprintf(stderr, "[Map] META STEP must be a positive finite number (got %g).\n",
                (double)map->meta.step);
        return false;
    }

    if (map->sectors_count <= 0 || !map->sectors) {
        fprintf(stderr, "[Map] Map must contain at least one [SECTOR].\n");
        return false;
    }

    for (int i = 0; i < map->sectors_count; ++i) {
        const Sector *sector = &map->sectors[i];
        if (sector->width <= 0 || sector->height <= 0 || !sector->tiles) {
            fprintf(stderr, "[Map] Sector id %d has invalid dimensions or missing TILES.\n",
                    sector->id);
            return false;
        }

        if (!isfinite(sector->floor) || !isfinite(sector->ceiling) ||
            sector->ceiling <= sector->floor) {
            fprintf(stderr, "[Map] Sector id %d must satisfy CEILING > FLOOR (floor=%g, ceiling=%g).\n",
                    sector->id, (double)sector->floor, (double)sector->ceiling);
            return false;
        }

        for (int j = i + 1; j < map->sectors_count; ++j) {
            if (sector->id == map->sectors[j].id) {
                fprintf(stderr, "[Map] Duplicate sector ID: %d.\n", sector->id);
                return false;
            }
        }
    }

    if (find_sector_index(map, map->spawn.sector_id) < 0) {
        fprintf(stderr, "[Map] SPAWN references unknown sector ID %d.\n", map->spawn.sector_id);
        return false;
    }

    return true;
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
    } else if (strcmp(line, CORE_FILE_CONNECTION_TOKEN) == 0) {
        return FILE_SECTION_CONNECTION;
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
        case FILE_SECTION_CONNECTION:
            return "CONNECTION";
        case FILE_SECTION_UNDEFINED:
            return "UNDEFINED";
        default:
            return "UNKNOWN";
    }
}

static const char *connection_type_name(ConnectionType type) {
    switch (type) {
        case CONNECTION_TYPE_PASS:
            return "PASS";
        case CONNECTION_TYPE_STAIRS:
            return "STAIRS";
        case CONNECTION_TYPE_RAMP:
            return "RAMP";
        case CONNECTION_TYPE_LADDER:
            return "LADDER";
        case CONNECTION_TYPE_HOLE:
            return "HOLE";
        case CONNECTION_TYPE_UNDEFINED:
            return "UNDEFINED";
        default:
            return "UNKNOWN";
    }
}

static bool parse_key_value(KeyValuePair *pair, const char *line) {
    if (!pair || !line) {
        fprintf(stderr, "[Map] parse_key_value received a null argument.\n");
        return false;
    }

    const char *separator = strchr(line, '=');
    if (!separator) {
        fprintf(stderr, "[Map] Malformed line (missing '='): '%s'\n", line);
        return false;
    }

    size_t key_length = (size_t)(separator - line);
    size_t value_length = strlen(separator + 1);

    if (key_length == 0) {
        fprintf(stderr, "[Map] Empty key in line: '%s'\n", line);
        return false;
    }

    if (key_length >= sizeof(pair->key) || value_length >= sizeof(pair->value)) {
        fprintf(stderr, "[Map] Key/value too long (key: %zu/%zu, value: %zu/%zu bytes).\n",
                key_length, sizeof(pair->key) - 1, value_length, sizeof(pair->value) - 1);
        return false;
    }

    memcpy(pair->key, line, key_length);
    pair->key[key_length] = '\0';
    memcpy(pair->value, separator + 1, value_length);
    pair->value[value_length] = '\0';

    return true;
}

static bool save_field_meta(Meta *const meta, KeyValuePair *pair) {
    if (!meta || !pair) {
        fprintf(stderr, "[Map] save_field_meta received a null argument.\n");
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

    fprintf(stderr, "[Map] Unknown key in [META]: '%s'\n", pair->key);
    return false;
}

static bool save_field_spawn(Spawn *const spawn, KeyValuePair *pair) {
    if (!spawn || !pair) {
        fprintf(stderr, "[Map] save_field_spawn received a null argument.\n");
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

    fprintf(stderr, "[Map] Unknown key in [SPAWN]: '%s'\n", pair->key);
    return false;
}

static bool save_field_sector(Sector *const sector, KeyValuePair *pair) {
    if (!sector || !pair) {
        fprintf(stderr, "[Map] save_field_sector received a null argument.\n");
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

    fprintf(stderr, "[Map] Unknown key in [SECTOR]: '%s'\n", pair->key);
    return false;
}

static bool save_field_connection(Connection *const connection, KeyValuePair *pair,
                                  ConnectionFlags *const flags) {
    if (!connection || !pair || !flags) {
        fprintf(stderr, "[Map] save_field_connection received a null argument.\n");
        return false;
    }

    if (strcmp(pair->key, "ID") == 0) {
        if (flags->has_id) {
            fprintf(stderr, "[Map] Duplicate key in [CONNECTION]: 'ID'\n");
            return false;
        }
        flags->has_id = true;
        return text_to_int(pair->value, &connection->id);
    } else if (strcmp(pair->key, "FROM") == 0) {
        if (flags->has_from) {
            fprintf(stderr, "[Map] Duplicate key in [CONNECTION]: 'FROM'\n");
            return false;
        }
        flags->has_from = true;
        return text_to_int(pair->value, &connection->from);
    } else if (strcmp(pair->key, "TO") == 0) {
        if (flags->has_to) {
            fprintf(stderr, "[Map] Duplicate key in [CONNECTION]: 'TO'\n");
            return false;
        }
        flags->has_to = true;
        return text_to_int(pair->value, &connection->to);
    } else if (strcmp(pair->key, "TYPE") == 0) {
        if (flags->has_type) {
            fprintf(stderr, "[Map] Duplicate key in [CONNECTION]: 'TYPE'\n");
            return false;
        }
        flags->has_type = true;
        return text_to_connection_type(pair->value, &connection->type);
    } else if (strcmp(pair->key, "WIDTH") == 0) {
        if (flags->has_width) {
            fprintf(stderr, "[Map] Duplicate key in [CONNECTION]: 'WIDTH'\n");
            return false;
        }
        flags->has_width = true;
        return text_to_float(pair->value, &connection->width);
    } else if (strcmp(pair->key, "LENGTH") == 0) {
        if (flags->has_length) {
            fprintf(stderr, "[Map] Duplicate key in [CONNECTION]: 'LENGTH'\n");
            return false;
        }
        flags->has_length = true;
        return text_to_float(pair->value, &connection->length);
    } else if (strcmp(pair->key, "X") == 0) {
        if (flags->has_x) {
            fprintf(stderr, "[Map] Duplicate key in [CONNECTION]: 'X'\n");
            return false;
        }
        flags->has_x = true;
        return text_to_float(pair->value, &connection->x);
    } else if (strcmp(pair->key, "Z") == 0) {
        if (flags->has_z) {
            fprintf(stderr, "[Map] Duplicate key in [CONNECTION]: 'Z'\n");
            return false;
        }
        flags->has_z = true;
        return text_to_float(pair->value, &connection->z);
    } else if (strcmp(pair->key, "BOTTOM") == 0) {
        if (flags->has_bottom) {
            fprintf(stderr, "[Map] Duplicate key in [CONNECTION]: 'BOTTOM'\n");
            return false;
        }
        flags->has_bottom = true;
        return text_to_float(pair->value, &connection->bottom);
    } else if (strcmp(pair->key, "TOP") == 0) {
        if (flags->has_top) {
            fprintf(stderr, "[Map] Duplicate key in [CONNECTION]: 'TOP'\n");
            return false;
        }
        flags->has_top = true;
        return text_to_float(pair->value, &connection->top);
    } else if (strcmp(pair->key, "DEPTH") == 0) {
        if (flags->has_depth) {
            fprintf(stderr, "[Map] Duplicate key in [CONNECTION]: 'DEPTH'\n");
            return false;
        }
        flags->has_depth = true;
        return text_to_float(pair->value, &connection->depth);
    }

    fprintf(stderr, "[Map] Unknown key in [CONNECTION]: '%s'\n", pair->key);
    return false;
}

static bool text_to_connection_type(const char *text, ConnectionType *type) {
    if (!text || !type) {
        fprintf(stderr, "[Map] text_to_connection_type received a null argument.\n");
        return false;
    }

    if (strcmp(text, "PASS") == 0) {
        *type = CONNECTION_TYPE_PASS;
    } else if (strcmp(text, "STAIRS") == 0) {
        *type = CONNECTION_TYPE_STAIRS;
    } else if (strcmp(text, "RAMP") == 0) {
        *type = CONNECTION_TYPE_RAMP;
    } else if (strcmp(text, "LADDER") == 0) {
        *type = CONNECTION_TYPE_LADDER;
    } else if (strcmp(text, "HOLE") == 0) {
        *type = CONNECTION_TYPE_HOLE;
    } else {
        fprintf(stderr,
                "[Map] Unknown TYPE '%s' (expected PASS, STAIRS, RAMP, LADDER or HOLE).\n",
                text);
        return false;
    }

    return true;
}

static bool text_to_float(const char *text, float *field) {
    if (!text || !field) {
        fprintf(stderr, "[Map] text_to_float received a null argument.\n");
        return false;
    }

    errno = 0;
    char *end = NULL;
    float value = strtof(text, &end);

    if (end == text) {
        fprintf(stderr, "[Map] Invalid float value (no numeric value): '%s'\n", text);
        return false;
    }
    if (errno == ERANGE) {
        fprintf(stderr, "[Map] Float value out of range: '%s'\n", text);
        return false;
    }
    if (*end != '\0') {
        fprintf(stderr, "[Map] Invalid float value (trailing text '%s' in '%s')\n", end, text);
        return false;
    }
    if (!isfinite(value)) {
        fprintf(stderr, "[Map] Float value is not finite (nan/inf): '%s'\n", text);
        return false;
    }

    *field = value;
    return true;
}

static bool copy_text(const char *src, char *dest, size_t dest_size) {
    if (!src || !dest || dest_size == 0) {
        fprintf(stderr, "[Map] copy_text received an invalid argument.\n");
        return false;
    }

    size_t length = strlen(src);
    if (length >= dest_size) {
        fprintf(stderr, "[Map] Text too long: %zu characters for a %zu-byte buffer.\n",
                length, dest_size);
        return false;
    }

    memcpy(dest, src, length + 1);

    return true;
}

static bool text_to_int(const char *text, int *field) {
    if (!text || !field) {
        fprintf(stderr, "[Map] text_to_int received a null argument.\n");
        return false;
    }

    errno = 0;
    char *end = NULL;
    long value = strtol(text, &end, 10);

    if (end == text) {
        fprintf(stderr, "[Map] Invalid integer value (no numeric value): '%s'\n", text);
        return false;
    }
    if (errno == ERANGE) {
        fprintf(stderr, "[Map] Integer value out of range of long: '%s'\n", text);
        return false;
    }
    if (*end != '\0') {
        fprintf(stderr, "[Map] Invalid integer value (trailing text '%s' in '%s')\n", end, text);
        return false;
    }

    if (value < INT_MIN || value > INT_MAX) {
        fprintf(stderr, "[Map] Integer value out of range of int (%ld): '%s'\n", value, text);
        return false;
    }

    *field = (int)value;
    return true;
}

static bool allocate_tiles(Sector *const sector, const char *line, int y) {
    if (!sector || !line) {
        fprintf(stderr, "[Map] allocate_tiles received a null argument.\n");
        return false;
    }

    if (sector->width <= 0 || sector->height <= 0) {
        fprintf(stderr, "[Map] Invalid sector dimensions for sector id %d: width=%d, height=%d.\n",
                sector->id, sector->width, sector->height);
        return false;
    }

    size_t width = (size_t)sector->width;
    size_t height = (size_t)sector->height;

    if (height > SIZE_MAX / width) {
        fprintf(stderr, "[Map] Tile buffer size overflow for sector id %d: width=%d, height=%d.\n",
                sector->id, sector->width, sector->height);
        return false;
    }

    size_t line_length = strlen(line);
    if (line_length != width) {
        fprintf(stderr,
                "[Map] Invalid tile row length in sector id %d at row %d: expected %d, got %zu.\n",
                sector->id, y, sector->width, line_length);
        return false;
    }

    if (y < 0 || (size_t)y >= height) {
        fprintf(stderr, "[Map] Tile row index %d out of range (sector id %d height %d).\n",
                y, sector->id, sector->height);
        return false;
    }

    size_t size = width * height;

    if (!sector->tiles) {
        char *tmp = malloc(size);
        if (!tmp) {
            int saved_errno = errno;
            fprintf(stderr, "[Map] Cannot allocate %zu bytes for tiles of sector id %d: %s\n",
                    size, sector->id, strerror(saved_errno));
            return false;
        }

        sector->tiles = tmp;
        memset(sector->tiles, 0, size);
    }

    for (size_t x = 0; x < width; ++x) {
        size_t index = (size_t)y * width + x;
        if (index >= size) {
            fprintf(stderr, "[Map] Tile index %zu out of bounds (buffer size %zu) in sector id %d.\n",
                    index, size, sector->id);
            return false;
        }

        sector->tiles[index] = line[x];
    }

    return true;
}

static bool append_sector(Sector **sectors_ptr, int *count) {
    if (!sectors_ptr || !count) {
        fprintf(stderr, "[Map] append_sector received a null argument.\n");
        return false;
    }

    if (*count < 0) {
        fprintf(stderr, "[Map] Invalid negative sector count: %d.\n", *count);
        return false;
    }

    size_t new_count = (size_t)*count + 1;
    if (new_count > SIZE_MAX / sizeof(Sector)) {
        fprintf(stderr, "[Map] Sector array size overflow (count=%d).\n", *count);
        return false;
    }

    Sector *tmp = realloc(*sectors_ptr, sizeof(Sector) * new_count);
    if (!tmp) {
        int saved_errno = errno;
        fprintf(stderr, "[Map] Cannot grow sectors array to %zu sectors: %s\n",
                new_count, strerror(saved_errno));
        return false;
    }

    *sectors_ptr = tmp;
    (*sectors_ptr)[*count] = (Sector){0};
    ++(*count);
    return true;
}

static bool append_connection(Connection **connection_ptr, int *count) {
    if (!connection_ptr || !count) {
        fprintf(stderr, "[Map] append_connection received a null argument.\n");
        return false;
    }

    if (*count < 0) {
        fprintf(stderr, "[Map] Invalid negative connection count: %d.\n", *count);
        return false;
    }

    size_t new_count = (size_t)*count + 1;
    if (new_count > SIZE_MAX / sizeof(Connection)) {
        fprintf(stderr, "[Map] Connection array size overflow (count=%d).\n", *count);
        return false;
    }

    Connection *tmp = realloc(*connection_ptr, sizeof(Connection) * new_count);
    if (!tmp) {
        int saved_errno = errno;
        fprintf(stderr, "[Map] Cannot grow connections array to %zu elements: %s\n",
                new_count, strerror(saved_errno));
        return false;
    }

    *connection_ptr = tmp;
    (*connection_ptr)[*count] = (Connection){0};
    ++(*count);
    return true;
}

static bool finalize_connection(Map *map, Connection *conn, const ConnectionFlags *flags) {
    if (!map || !conn || !flags) {
        fprintf(stderr, "[Map] finalize_connection received a null argument.\n");
        return false;
    }

    if (!flags->has_id || !flags->has_from || !flags->has_to || !flags->has_type ||
        !flags->has_width) {
        fprintf(stderr,
                "[Map] Incomplete [CONNECTION] block (required keys: ID, FROM, TO, TYPE, WIDTH).\n");
        return false;
    }

    for (int i = 0; i < map->connections_count - 1; ++i) {
        if (map->connections[i].id == conn->id) {
            fprintf(stderr, "[Map] Duplicate connection ID: %d.\n", conn->id);
            return false;
        }
    }

    int from_index = find_sector_index(map, conn->from);
    if (from_index < 0) {
        fprintf(stderr,
                "[Map] Connection %d references unknown FROM sector ID %d (define [SECTOR] "
                "sections before [CONNECTION]).\n",
                conn->id, conn->from);
        return false;
    }

    int to_index = find_sector_index(map, conn->to);
    if (to_index < 0) {
        fprintf(stderr,
                "[Map] Connection %d references unknown TO sector ID %d (define [SECTOR] "
                "sections before [CONNECTION]).\n",
                conn->id, conn->to);
        return false;
    }

    if (conn->from == conn->to) {
        fprintf(stderr, "[Map] Connection %d cannot link sector %d to itself.\n",
                conn->id, conn->from);
        return false;
    }

    if (conn->width <= 0.0f) {
        fprintf(stderr, "[Map] Connection %d WIDTH must be > 0 (got %g).\n",
                conn->id, (double)conn->width);
        return false;
    }

    float unit = map->meta.unit;
    const Sector *from = &map->sectors[from_index];
    const Sector *to = &map->sectors[to_index];

    switch (conn->type) {
        case CONNECTION_TYPE_PASS:
        case CONNECTION_TYPE_STAIRS:
        case CONNECTION_TYPE_RAMP:
            return finalize_wall_connection(conn, flags, from, to, unit);
        case CONNECTION_TYPE_LADDER:
        case CONNECTION_TYPE_HOLE:
            return finalize_vertical_connection(conn, flags, from, to, unit);
        case CONNECTION_TYPE_UNDEFINED:
        default:
            fprintf(stderr, "[Map] Connection %d has undefined TYPE (%d).\n",
                    conn->id, (int)conn->type);
            return false;
    }
}

static bool finalize_wall_connection(Connection *conn, const ConnectionFlags *flags,
                                     const Sector *from, const Sector *to, float unit) {
    if (!conn || !flags || !from || !to || unit <= 0.0f) {
        fprintf(stderr, "[Map] finalize_wall_connection received an invalid argument.\n");
        return false;
    }

    float ax0 = from->x;
    float ax1 = from->x + (float)from->width * unit;
    float az0 = from->z;
    float az1 = from->z + (float)from->height * unit;
    float bx0 = to->x;
    float bx1 = to->x + (float)to->width * unit;
    float bz0 = to->z;
    float bz1 = to->z + (float)to->height * unit;

    float ox0 = fmaxf(ax0, bx0);
    float ox1 = fminf(ax1, bx1);
    float oz0 = fmaxf(az0, bz0);
    float oz1 = fminf(az1, bz1);

    bool wall_on_z_plane = false;
    float wall_coord = 0.0f;
    float dir_x = 0.0f;
    float dir_z = 0.0f;
    float seg_min = 0.0f;
    float seg_max = 0.0f;

    if (fabsf(az1 - bz0) <= CORE_MAP_EPSILON && (ox1 - ox0) > CORE_MAP_EPSILON) {
        wall_on_z_plane = true;
        wall_coord = 0.5f * (az1 + bz0);
        dir_z = 1.0f;
        seg_min = ox0;
        seg_max = ox1;
    } else if (fabsf(az0 - bz1) <= CORE_MAP_EPSILON && (ox1 - ox0) > CORE_MAP_EPSILON) {
        wall_on_z_plane = true;
        wall_coord = 0.5f * (az0 + bz1);
        dir_z = -1.0f;
        seg_min = ox0;
        seg_max = ox1;
    } else if (fabsf(ax1 - bx0) <= CORE_MAP_EPSILON && (oz1 - oz0) > CORE_MAP_EPSILON) {
        wall_on_z_plane = false;
        wall_coord = 0.5f * (ax1 + bx0);
        dir_x = 1.0f;
        seg_min = oz0;
        seg_max = oz1;
    } else if (fabsf(ax0 - bx1) <= CORE_MAP_EPSILON && (oz1 - oz0) > CORE_MAP_EPSILON) {
        wall_on_z_plane = false;
        wall_coord = 0.5f * (ax0 + bx1);
        dir_x = -1.0f;
        seg_min = oz0;
        seg_max = oz1;
    } else {
        fprintf(stderr,
                "[Map] Connection %d (%s) requires a shared wall segment between sectors %d and "
                "%d. Use an intermediate corridor sector if they are separated by a gap.\n",
                conn->id, connection_type_name(conn->type), conn->from, conn->to);
        return false;
    }

    if (conn->type == CONNECTION_TYPE_PASS) {
        if (flags->has_length || flags->has_depth) {
            fprintf(stderr, "[Map] Connection %d: LENGTH and DEPTH are not valid for TYPE=PASS.\n",
                    conn->id);
            return false;
        }

        if (fabsf(from->floor - to->floor) > CORE_MAP_EPSILON) {
            fprintf(stderr,
                    "[Map] Connection %d (PASS) requires equal FLOOR heights (%g vs %g); use "
                    "STAIRS or RAMP for level changes.\n",
                    conn->id, (double)from->floor, (double)to->floor);
            return false;
        }

        if (wall_on_z_plane) {
            if (!flags->has_z) {
                conn->z = wall_coord;
            } else if (fabsf(conn->z - wall_coord) > CORE_MAP_EPSILON) {
                fprintf(stderr,
                        "[Map] Connection %d (PASS): Z must be on the shared wall plane (%.3f), "
                        "got %.3f.\n",
                        conn->id, (double)wall_coord, (double)conn->z);
                return false;
            }
            if (!flags->has_x) {
                conn->x = 0.5f * (seg_min + seg_max);
            }
        } else {
            if (!flags->has_x) {
                conn->x = wall_coord;
            } else if (fabsf(conn->x - wall_coord) > CORE_MAP_EPSILON) {
                fprintf(stderr,
                        "[Map] Connection %d (PASS): X must be on the shared wall plane (%.3f), "
                        "got %.3f.\n",
                        conn->id, (double)wall_coord, (double)conn->x);
                return false;
            }
            if (!flags->has_z) {
                conn->z = 0.5f * (seg_min + seg_max);
            }
        }

        float center_parallel = wall_on_z_plane ? conn->x : conn->z;
        float open_min = center_parallel - conn->width * 0.5f;
        float open_max = center_parallel + conn->width * 0.5f;
        if (open_min < seg_min - CORE_MAP_EPSILON || open_max > seg_max + CORE_MAP_EPSILON) {
            fprintf(stderr,
                    "[Map] Connection %d (PASS): opening along wall [%.3f, %.3f] does not fit "
                    "inside shared wall segment [%.3f, %.3f].\n",
                    conn->id, (double)open_min, (double)open_max, (double)seg_min,
                    (double)seg_max);
            return false;
        }

        if (!flags->has_bottom) {
            conn->bottom = from->floor;
        }
        if (!flags->has_top) {
            conn->top = from->ceiling;
        }

        float room_bottom = fmaxf(from->floor, to->floor);
        float room_top = fminf(from->ceiling, to->ceiling);
        if (conn->top <= conn->bottom || conn->bottom < room_bottom - CORE_MAP_EPSILON ||
            conn->top > room_top + CORE_MAP_EPSILON) {
            fprintf(stderr,
                    "[Map] Connection %d (PASS): invalid vertical span [%.3f, %.3f] (allowed "
                    "[%.3f, %.3f]).\n",
                    conn->id, (double)conn->bottom, (double)conn->top, (double)room_bottom,
                    (double)room_top);
            return false;
        }

        conn->length = 0.0f;
        conn->depth = 0.0f;
        return true;
    }

    // STAIRS or RAMP
    if (!flags->has_length || conn->length <= 0.0f) {
        fprintf(stderr, "[Map] Connection %d (%s) requires LENGTH > 0 (got %g).\n",
                conn->id, connection_type_name(conn->type), (double)conn->length);
        return false;
    }
    if (flags->has_bottom || flags->has_top || flags->has_depth) {
        fprintf(stderr,
                "[Map] Connection %d: BOTTOM, TOP and DEPTH are not valid for TYPE=%s.\n",
                conn->id, connection_type_name(conn->type));
        return false;
    }
    if (fabsf(to->floor - from->floor) <= CORE_MAP_EPSILON) {
        fprintf(stderr, "[Map] Connection %d (%s) requires different FLOOR heights.\n",
                conn->id, connection_type_name(conn->type));
        return false;
    }

    if (wall_on_z_plane) {
        if (!flags->has_z) {
            conn->z = wall_coord;
        }
        if (!flags->has_x) {
            conn->x = 0.5f * (seg_min + seg_max);
        }
    } else {
        if (!flags->has_x) {
            conn->x = wall_coord;
        }
        if (!flags->has_z) {
            conn->z = 0.5f * (seg_min + seg_max);
        }
    }

    float half_length = conn->length * 0.5f;
    float start_x = conn->x - dir_x * half_length;
    float start_z = conn->z - dir_z * half_length;
    float end_x = conn->x + dir_x * half_length;
    float end_z = conn->z + dir_z * half_length;

    if (start_x < ax0 - CORE_MAP_EPSILON || start_x > ax1 + CORE_MAP_EPSILON ||
        start_z < az0 - CORE_MAP_EPSILON || start_z > az1 + CORE_MAP_EPSILON) {
        fprintf(stderr,
                "[Map] Connection %d (%s) start (%.3f, %.3f) is outside FROM sector footprint "
                "X[%.3f, %.3f] Z[%.3f, %.3f]. Adjust LENGTH or C (X/Z).\n",
                conn->id, connection_type_name(conn->type), (double)start_x, (double)start_z,
                (double)ax0, (double)ax1, (double)az0, (double)az1);
        return false;
    }

    if (end_x < bx0 - CORE_MAP_EPSILON || end_x > bx1 + CORE_MAP_EPSILON ||
        end_z < bz0 - CORE_MAP_EPSILON || end_z > bz1 + CORE_MAP_EPSILON) {
        fprintf(stderr,
                "[Map] Connection %d (%s) end (%.3f, %.3f) is outside TO sector footprint "
                "X[%.3f, %.3f] Z[%.3f, %.3f]. Adjust LENGTH or C (X/Z).\n",
                conn->id, connection_type_name(conn->type), (double)end_x, (double)end_z,
                (double)bx0, (double)bx1, (double)bz0, (double)bz1);
        return false;
    }

    float half_width = conn->width * 0.5f;
    float perp_center = (dir_x != 0.0f) ? conn->z : conn->x;
    float from_perp_min = (dir_x != 0.0f) ? az0 : ax0;
    float from_perp_max = (dir_x != 0.0f) ? az1 : ax1;
    float to_perp_min = (dir_x != 0.0f) ? bz0 : bx0;
    float to_perp_max = (dir_x != 0.0f) ? bz1 : bx1;

    if (perp_center - half_width < from_perp_min - CORE_MAP_EPSILON ||
        perp_center + half_width > from_perp_max + CORE_MAP_EPSILON ||
        perp_center - half_width < to_perp_min - CORE_MAP_EPSILON ||
        perp_center + half_width > to_perp_max + CORE_MAP_EPSILON) {
        fprintf(stderr,
                "[Map] Connection %d (%s): width [%.3f, %.3f] exceeds FROM or TO lateral bounds.\n",
                conn->id, connection_type_name(conn->type),
                (double)(perp_center - half_width), (double)(perp_center + half_width));
        return false;
    }

    conn->bottom = fminf(from->floor, to->floor);
    conn->top = fmaxf(from->floor, to->floor);
    conn->depth = 0.0f;
    return true;
}

static bool finalize_vertical_connection(Connection *conn, const ConnectionFlags *flags,
                                         const Sector *from, const Sector *to, float unit) {
    if (!conn || !flags || !from || !to || unit <= 0.0f) {
        fprintf(stderr, "[Map] finalize_vertical_connection received an invalid argument.\n");
        return false;
    }

    if (flags->has_length || flags->has_bottom || flags->has_top) {
        fprintf(stderr,
                "[Map] Connection %d: LENGTH, BOTTOM and TOP are not valid for TYPE=%s.\n",
                conn->id, connection_type_name(conn->type));
        return false;
    }

    if (fabsf(to->floor - from->floor) <= CORE_MAP_EPSILON) {
        fprintf(stderr, "[Map] Connection %d (%s) requires different FLOOR heights.\n",
                conn->id, connection_type_name(conn->type));
        return false;
    }

    float ax0 = from->x;
    float ax1 = from->x + (float)from->width * unit;
    float az0 = from->z;
    float az1 = from->z + (float)from->height * unit;
    float bx0 = to->x;
    float bx1 = to->x + (float)to->width * unit;
    float bz0 = to->z;
    float bz1 = to->z + (float)to->height * unit;

    float ox0 = fmaxf(ax0, bx0);
    float ox1 = fminf(ax1, bx1);
    float oz0 = fmaxf(az0, bz0);
    float oz1 = fminf(az1, bz1);

    if ((ox1 - ox0) <= CORE_MAP_EPSILON || (oz1 - oz0) <= CORE_MAP_EPSILON) {
        fprintf(stderr,
                "[Map] Connection %d (%s) requires overlapping footprints in X/Z between "
                "sectors %d and %d.\n",
                conn->id, connection_type_name(conn->type), conn->from, conn->to);
        return false;
    }

    if (!flags->has_x) {
        conn->x = 0.5f * (ox0 + ox1);
    }
    if (!flags->has_z) {
        conn->z = 0.5f * (oz0 + oz1);
    }
    if (!flags->has_depth) {
        conn->depth = conn->width;
    }

    if (conn->depth <= 0.0f) {
        fprintf(stderr, "[Map] Connection %d DEPTH must be > 0 (got %g).\n",
                conn->id, (double)conn->depth);
        return false;
    }

    float mx0 = conn->x - conn->width * 0.5f;
    float mx1 = conn->x + conn->width * 0.5f;
    float mz0 = conn->z - conn->depth * 0.5f;
    float mz1 = conn->z + conn->depth * 0.5f;

    if (mx0 < ox0 - CORE_MAP_EPSILON || mx1 > ox1 + CORE_MAP_EPSILON ||
        mz0 < oz0 - CORE_MAP_EPSILON || mz1 > oz1 + CORE_MAP_EPSILON) {
        fprintf(stderr,
                "[Map] Connection %d (%s) mouth X[%.3f, %.3f] Z[%.3f, %.3f] does not fit inside "
                "footprint overlap X[%.3f, %.3f] Z[%.3f, %.3f].\n",
                conn->id, connection_type_name(conn->type), (double)mx0, (double)mx1,
                (double)mz0, (double)mz1, (double)ox0, (double)ox1, (double)oz0, (double)oz1);
        return false;
    }

    conn->bottom = fminf(from->floor, to->floor);
    conn->top = fmaxf(from->floor, to->floor);
    conn->length = 0.0f;
    return true;
}
