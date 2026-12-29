#ifndef CORE_MAP_H
#define CORE_MAP_H

#define CORE_MAX_STRING_SIZE 256

typedef struct {
    char name[CORE_MAX_STRING_SIZE];
    char version[CORE_MAX_STRING_SIZE];
    float unit; // World units per tile horizontally.
    float step; // Reference vertical increment for stairs.

} Meta;

typedef struct {
    float x;
    float y;
    float z;
    float yaw;
    int sector_id;

} Spawn;

// World axes: X and Z horizontal, Y vertical. Coordinates are in world units.
// Sector footprint: X in [x, x + width * unit], Z in [z, z + height * unit].
// Sector vertical span: [floor, ceiling], absolute world Y coordinates.
typedef struct {
    float x;
    float z;
    float ceiling;
    float floor;
    int id;
    int width;
    int height;
    char *tiles;

} Sector;

typedef enum {
    CONNECTION_TYPE_UNDEFINED = 0,
    CONNECTION_TYPE_PASS,
    CONNECTION_TYPE_STAIRS,
    CONNECTION_TYPE_RAMP,
    CONNECTION_TYPE_LADDER,
    CONNECTION_TYPE_HOLE,

} ConnectionType;

// Resolved connection data (defaults are already computed by map_load).
// x, z: world-space horizontal center C.
// width: opening width in world units.
// length: horizontal run in world units (STAIRS, RAMP; 0 otherwise).
// bottom, top: vertical span in world Y (PASS: opening span; others: min/max linked floors).
// depth: horizontal mouth size along Z (LADDER, HOLE; 0 otherwise).
typedef struct {
    int id;
    int from;
    int to;
    ConnectionType type;
    float x;
    float z;
    float width;
    float length;
    float bottom;
    float top;
    float depth;

} Connection;

// Expected section order: [META], [SPAWN], [SECTOR]..., [CONNECTION]...
// Blank lines are ignored as whitespace; sections end at the next header.
typedef struct {
    Meta meta;
    Spawn spawn;
    Sector *sectors;
    int sectors_count;

    Connection *connections;
    int connections_count;

} Map;

#if defined(__cplusplus)
extern "C" {
#endif

// Returns a new Map or NULL on error (errors are reported to stderr).
Map *map_load(const char *file_path);
void map_unload(Map **map_ptr);

#if defined(__cplusplus)
}
#endif

#endif // CORE_MAP_H
