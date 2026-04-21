#include "mram.h"

//------------------------------------------------------------------------------
#define MRAM_BASE_ADDR              XPAR_MRAM_CTRL_S_AXI_MEM0_BASEADDR

#define SYSCONFIG_BASE_OFFSET       0x00300000
#define SYSCONFIG_BASE_ADDR         (MRAM_BASE_ADDR + SYSCONFIG_BASE_OFFSET)

//------------------------------------------------------------------------------
static mram_sysconf_t* g_sysconf = (mram_sysconf_t*)SYSCONFIG_BASE_ADDR;

//------------------------------------------------------------------------------
u8 mram_sysconf_get_default_image()
{
	return g_sysconf->default_image;
}
