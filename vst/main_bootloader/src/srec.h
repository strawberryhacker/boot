#ifndef SREC_H
#define SREC_H

//------------------------------------------------------------------------------
#include <xparameters.h>
#include "region.h"

//------------------------------------------------------------------------------
enum
{
	SREC_ERR_NONE,
	SREC_ERR_CRC,
	SREC_ERR_HEX,
	SREC_ERR_TERMINATION,
	SREC_ERR_NO_ENTRY,
	SREC_ERR_FORMAT,
	SREC_ERR_CNT,
};

//------------------------------------------------------------------------------
extern const char* g_srec_err_str[SREC_ERR_CNT];

//------------------------------------------------------------------------------
int srec_load(const u16* srec, int srec_words, const region_t* regions, int num_regions, u32* entry_addr);

#endif
