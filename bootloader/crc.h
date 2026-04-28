#ifndef CRC_H
#define CRC_H

//------------------------------------------------------------------------------
#include <xil_types.h>
#include <stdbool.h>

//------------------------------------------------------------------------------
bool crc32_verify(const void* ptr, int size, u32 expected_crc);

#endif
