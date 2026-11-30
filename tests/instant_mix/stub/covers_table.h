/* apps/covers_table.c's CRC-32, zlib's sum (stubs.c): taken in first
   (-include), so that the real header, beside instant_mix_file.c, adds
   nothing */
#ifndef _COVERS_TABLE_H_
#define _COVERS_TABLE_H_
#include <stdint.h>
#include <stddef.h>
uint32_t covers_crc32(uint32_t crc, const void *data, size_t size);
#endif
