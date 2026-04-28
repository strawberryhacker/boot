#include <srec_loader.h>
#include <string.h>

//------------------------------------------------------------------------------
#define SREC_START 0x53
#define SREC_TERM  0x0a0d

//------------------------------------------------------------------------------
const char* g_srec_err_str[SREC_ERR_CNT] =
{
	[SREC_ERR_NONE]        = "",
	[SREC_ERR_ADDR]        = "address out of range",
	[SREC_ERR_CRC]         = "incorrect record crc",
	[SREC_ERR_HEX]         = "invalid hex value",
	[SREC_ERR_TERMINATION] = "missing termination",
	[SREC_ERR_NO_ENTRY]    = "no entry point",
	[SREC_ERR_FORMAT]      = "file format error",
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
	else if ('a' <= c && c <= 'f')
		return c - 'a' + 10;
  else
    return 0xff;
}

//------------------------------------------------------------------------------
static int get_word(u16* word)
{
	if (g_len == 0)
		return SREC_ERR_FORMAT;

	*word = *g_ptr;

	g_ptr++;
	g_len--;

	return SREC_ERR_NONE;
}

//------------------------------------------------------------------------------
static int get_type(u8* out_type)
{
	u16 tmp;
	int err = get_word(&tmp);
	if (err)
		return err;

	u8 start = (u8)tmp;
	u8 type = (u8)(tmp >> 8);

	if (start != SREC_START)
		return SREC_ERR_FORMAT;

	*out_type = type - (u8)'0';
	return SREC_ERR_NONE;
}

//------------------------------------------------------------------------------
static int get_byte(u8* byte, u8* crc)
{
	u16 tmp;
	int err = get_word(&tmp);
	if (err)
		return err;

	u8 hi = byte_to_hex((u8)tmp);
	u8 lo = byte_to_hex((u8)(tmp >> 8));

	if (hi == 0xff || lo == 0xff)
		return SREC_ERR_HEX;

	u8 res = hi << 4 | lo;

	*byte = res;
	*crc += res;

	return SREC_ERR_NONE;
}

//------------------------------------------------------------------------------
static int get_data(u8* data, int len, u8* crc)
{
	int i;
	for (i = 0; i < len; i++)
	{
		int err = get_byte(&data[i], crc);
		if (err)
			return err;
	}

	return SREC_ERR_NONE;
}

//------------------------------------------------------------------------------
static int get_addr(u32* addr, int len, u8* crc)
{
	u8 byte;
	u32 val = 0;

	int i;
	for (i = 0; i < len; i++)
	{
		int err = get_byte(&byte, crc);
		if (err)
			return err;

		val = val << 8 | byte;
	}

	*addr = val;
	return SREC_ERR_NONE;
}

//------------------------------------------------------------------------------
static int get_addr_and_data(u32* addr, int addr_len, u8* data, int data_len, u8* crc)
{
	if (addr_len)
	{
		int err = get_addr(addr, addr_len, crc);
		if (err)
			return err;
	}

	if (data_len)
	{
		int err = get_data(data, data_len, crc);
		if (err)
			return err;
	}

	return SREC_ERR_NONE;
}

//------------------------------------------------------------------------------
static int process_line()
{
	u8 crc = 0;
	u8 type;

	int err = get_type(&type);
	if (err)
		return err;
	
	int addr_len;
	bool write_data = false;
	bool write_addr = false;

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
	
	u8 tot_len;
	err = get_byte(&tot_len, &crc);
	if (err)
		return err;

	int data_len = tot_len - addr_len - 1;
	if (data_len < 0)
		return SREC_ERR_FORMAT;

	u32 addr;
	u8 data[256];

	err = get_addr_and_data(&addr, addr_len, data, data_len, &crc);
	if (err)
		return err;

	// Read CRC byte
	u8 dummy;
	err = get_byte(&dummy, &crc);
	if (err)
		return err;

	if (++crc)
		return SREC_ERR_CRC;
	
	u16 term;
	err = get_word(&term);
	if (err)
		return err;

	if (term != SREC_TERM)
		return SREC_ERR_TERMINATION;

	if (write_addr)
	{
		g_entry_addr = addr;
		g_entry_valid = true;
	}
	else if (write_data)
	{
		if (!region_check_section(g_regions, g_num_regions, addr, data_len))
			return SREC_ERR_ADDR;

		void* dst = (void*)(uintptr_t)addr;
		memcpy(dst, data, data_len);
	}

	return SREC_ERR_NONE;
}

//------------------------------------------------------------------------------
int srec_load(const u16* data, u32 size, const region_t* regions, int num_regions, u32* entry_addr)
{
	g_ptr = data;
	g_len = size;
	g_regions = regions;
	g_num_regions = num_regions;
	g_entry_valid = false;

	while (!g_entry_valid)
	{
		int err = process_line();
		if (err)
			return err;
	}

	*entry_addr = g_entry_addr;
	return SREC_ERR_NONE;
}
