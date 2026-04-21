#include "srec.h"

//------------------------------------------------------------------------------
#define SREC_START 0x53

//------------------------------------------------------------------------------
typedef struct
{
	u32 addr;
	u8 data[255];
	u8 len;
	u8 type;
} record_t;

//------------------------------------------------------------------------------
const char* g_srec_err_str[SREC_ERR_CNT]
{
	[SREC_ERR_NONE]        = "SREC_ERR_NONE",
	[SREC_ERR_CRC]         = "SREC_ERR_CRC",
	[SREC_ERR_HEX]         = "SREC_ERR_HEX",
	[SREC_ERR_TERMINATION] = "SREC_ERR_TERMINATION",
	[SREC_ERR_NO_ENTRY]    = "SREC_ERR_NO_ENTRY",
	[SREC_ERR_FORMAT]      = "SREC_ERR_FORMAT",
	[SREC_ERR_CNT]         = "SREC_ERR_CNT",
};

//------------------------------------------------------------------------------
static const u16* g_ptr;
static int g_len;

static const region_t* g_regions;
static int g_num_regions;

static u32 g_entry_addr;
static bool g_entry_valid;

//------------------------------------------------------------------------------
static u8 byte_to_hex(u8 byte)
{
	char c = (char)byte;

  if ('0' <= c && c <= '9')
    return c - '0';
  else if ('A' <= c && c <= 'F')
    return c - 'A' + 10;
  else
    return 0xff;
}

//------------------------------------------------------------------------------
static int get_type(u8* out_type)
{
	if (g_len == 0)
		return SREC_ERR_FORMAT;

	u16 tmp = *g_ptr;

	g_ptr++;
	g_len--;

	u8 start = (u8)tmp;
	u8 type = (u8)(tmp >> 8);

	if (start != SREC_START)
		return SREC_ERR_FORMAT;

	*out_type = type;
	return SREC_ERR_NONE;
}

//------------------------------------------------------------------------------
static int get_hexbyte(u8* byte, u8* crc)
{
	if (g_len == 0)
		return SREC_ERR_FORMAT;

	u16 tmp = *g_ptr;

	g_ptr++;
	g_len--;

	u8 hi = byte_to_hex((u8)tmp);
	u8 lo = byte_to_hex((u8)(tmp >> 8));

	if (hi == 0xff || lo == 0xff)
		retun SREC_ERR_HEX;

	u8 res = hi << 4 | lo;

	*byte = res;
	*crc += res;

	return SREC_ERR_NONE;
}

//------------------------------------------------------------------------------
static int get_hexbytes(u8* data, int len, u8* crc)
{
	int i;
	for (i = 0; i < len; i++)
	{
		int err = get_hexbyte(&data[i], crc);
		if (err)
			return err;
	}

	return SREC_ERR_NONE;
}

//------------------------------------------------------------------------------
static int process_line_()
{
	u8 data[256];
	int err;
	u8 type;
	u8 cnt;
	u8 crc = 0;

	err = get_type(&type);
	if (err)
		return err;

	err = get_hexbyte(&cnt, &crc);
	if (err)
		return err;

	err = get_hexbytes(data, cnt, &crc);
	if (err)
		return err;

	if (++crc)
		return SREC_ERR_CRC;

	if (cnt-- == 0)
		return SREC_ERR_FORMAT;

	
}


//------------------------------------------------------------------------------
static int process_line()
{
	if (g_len < 3)
		return SREC_ERR_FORMAT;

	u16 tmp = *g_ptr;
	g_ptr++;
	g_len--;
	
	u8 start = (u8)tmp;
	u8 type = ((u8)(tmp >> 8)) - (u8)'0';

	if (start != SREC_START)
		return SREC_ERR_FORMAT;

	bool write_data = false;
	bool write_addr = false;

	u8 tot_len;
	int data_len;
	int addr_len;

	switch (type)
	{
		case 0:
			addr_len = 2;
			break;

		case 1:
			addr_len = 2;
			write_data = true;
			break;

		case 2:
			addr_len = 3;
			write_data = true;
			break;

		case 3:
			addr_len = 4;
			write_data = true;
			break;

		case 5:
			addr_len = 2;
			break;

		case 7:
			addr_len = 4;
			write_addr = true;
			break;

		case 8:
			addr_len = 3;
			write_addr = true;
			break;

		case 9:
			addr_len = 2;
			write_addr = true;
			break;

		default:
			return SREC_ERR_FORMAT;
	}

	u8 crc = 0;
	int err = get_hexbyte(&tot_len, &crc);
	if (err)
		return err;

	data_len = tot_len - addr_len - 1;

	if (data_len < 0)
		return SREC_ERR_FORMAT;

	u32 addr;
	u8 data[256];

	err = get_addr_data(&addr, addr_len, data, data_len, &crc);
	if (err)
		return err;

	u8 dummy;
	err = get_hexbyte(&dummy, &crc);
	if (err)
		return err;

	if (++crc)
		return SREC_ERR_CRC;

	if (write_addr)
	{

	}
	else if (write_data)
	{

	}
}

//------------------------------------------------------------------------------
int srec_load(const u16* srec, int srec_words, const region_t* regions, int num_regions, u32* entry_addr)
{
	g_ptr = srec;
	g_len = srec_words;
	g_regions = regions;
	g_num_regions = num_regions;
	g_addr_valid = false;

	while (!g_addr_valid)
	{
		int ret = process_line();

		if (ret != SREC_ERR_NONE)
			return ret;
	}

	*entry_addr = g_entry_addr;
	return SREC_ERR_NONE;
}
