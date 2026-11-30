/* The firmware's functions that apps/instant_mix_file.c calls, for its host
   test */
#include <string.h>
#include <zlib.h>
#include "covers_table.h"
#include "pathfuncs.h"

/* covers_table.c's sum is zlib's CRC-32 */
uint32_t covers_crc32(uint32_t crc, const void *data, size_t size)
{
    return crc32(crc, data, size);
}

/* "/<HDD0>/iPod_Control/..." is volume 0's "/iPod_Control/...", and a path
   without "/<...>" at its start has no volume: as pathfuncs.c has them,
   greedy or not, for paths with one separator after the volume */
int path_strip_volume(const char *name, const char **nameptr, bool greedy)
{
    (void)greedy;
    const char *end = name[0] == '/' && name[1] == '<'
                      ? strchr(name + 2, '>') : NULL;
    if (end && (end[1] == '/' || end[1] == '\0')
        && !memchr(name + 2, '/', end - (name + 2)))
    {
        if (nameptr)
            *nameptr = end + 1;
        return 0;
    }
    if (nameptr)
        *nameptr = name;
    return ROOT_VOLUME;
}
