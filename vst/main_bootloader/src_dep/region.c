#include "region.h"

//------------------------------------------------------------------------------
bool region_check_section(const region_t* regions, int cnt, u32 addr, u32 size)
{
	for (int i = 0; i < cnt; i++)
	{
		const region_t* reg = &regions[i];

		if (addr >= reg->addr && (addr + size) <= (reg->addr + reg->size))
			return true;
	}

	return false;
}

//------------------------------------------------------------------------------
bool region_check_address(const region_t* regions, int cnt, u32 addr)
{
	return region_check_section(regions, cnt, addr, 0);
}
