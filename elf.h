#ifndef ELF_H
#define ELF_H

//------------------------------------------------------------------------------
#include <xil_types.h>
#include <region.h>
#include <stdbool.h>

//------------------------------------------------------------------------------
bool elf_load(const void* data, u32 size, const region_t* regions, int region_cnt, u32* entry_addr);

#endif
