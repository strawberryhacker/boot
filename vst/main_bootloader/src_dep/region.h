#ifndef REGION_H
#define REGION_H

//------------------------------------------------------------------------------
#include <xparameters.h>

//------------------------------------------------------------------------------
typedef struct
{
	uint32_t addr;
	uint32_t size;
} region_t;

//------------------------------------------------------------------------------
bool region_check_section(const region_t* regions, int cnt, u32 addr, u32 size);
bool region_check_address(const region_t* regions, int cnt, u32 addr);

#endif
