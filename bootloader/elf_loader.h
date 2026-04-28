#ifndef ELF_LOADER_H
#define ELF_LOADER_H

//------------------------------------------------------------------------------
#include <xil_types.h>
#include <region.h>
#include <stdbool.h>

//------------------------------------------------------------------------------
#define ELF_TAG  0xf1a20000

//------------------------------------------------------------------------------
bool elf_load(const void* data, u32 size, const region_t* regions, int num_regions, u32* entry_addr);

#endif
