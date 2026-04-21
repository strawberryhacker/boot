#include "srec_loader.h"

//------------------------------------------------------------------------------
#define SREC_TERM 0x0a0d
#define SREC_START 0x53
#define SREC_LINE_SIZE 255

//------------------------------------------------------------------------------
static u8 g_line[255];
static int g_line_len;
static u8 g_crc;

static const u16* g_word_ptr;
static int g_word_cnt;

//------------------------------------------------------------------------------
static u8 byte_to_hex(char c)
{
  if ('0' <= c && c <= '9')
    return c - '0';
  else if ('A' <= c && c <= 'F')
    return c - 'A' + 10;
  else
    return 0xff;
}

//------------------------------------------------------------------------------
static int read_u8(u8* out_byte)
{
  if (g_word_cnt == 0)
    return SREC_ERR_PARSE;

  u16 word = g_word_ptr[0];

  g_word_ptr++;
  g_word_cnt--;
    
  u8 hi = byte_to_hex((u8)(word >> 0));
  u8 lo = byte_to_hex((u8)(word >> 8));

  if (hi == 0xff || lo == 0xff)
    return SREC_ERR_HEX;

  *out_byte = hi << 4 | lo;
  return SREC_ERR_NONE;
}

//------------------------------------------------------------------------------
static int read_value(int bytes, u32* out_word)
{
  u32 word = 0;

  for (int i = 0; i < bytes; i++)
  {
    u8 byte;
    int ret = read_u8(ptr, end, &byte);

    if (ret != SREC_ERR_NONE)
      return ret;

    word = word << 8 | byte;
  }

  *out_word = word;
  return SREC_ERR_NONE;
}

//------------------------------------------------------------------------------
static int read_data(u8* buf, int cnt)
{
  for (int i = 0; i < cnt; i++)
  {
    u8 byte;
    int ret = read_u8(&byte);

    if (ret != SREC_ERR_NONE)
      return ret;

    *buf++ = byte;
  }

  return SREC_ERR_NONE;
}

//------------------------------------------------------------------------------
void srec_load(const u16* words, uint32_t image_size_max, const region_t* regions, int region_cnt, u32* entry_addr)
{
  g_word_ptr = words;
  g_word_cnt = image_size_max;

  while (g_word_cnt > 1)
  {
    u8 type;
    
    if (buf_len < 1)
      return SREC_ERR_PARSE;

    u8 size = buf_ptr[0];

    buf_ptr++;
    buf_len--;

    if (buf_len != size)
      return SREC_ERR_PARSE;

    u32 addr;

    
  }
}


u8 eatup_srec_line (u8 *bufs, u8 count)
{
    int i;
    u8 cksum = 0;

    for (i=0; i < count; i++) {
        cksum += grab_hex_byte(bufs);
        bufs += 2;
    }

    return cksum;
}


static u8 from_hex(u8 hi, u8 lo)
{

}

//------------------------------------------------------------------------------
static u8 char_to_hex(char c)
{
  if ('0' <= c && c <= '9')
    return c - '0';
  else if ('A' <= c && c <= 'F')
    return c - 'A' + 10;
  else
    return 0xff;
}

//------------------------------------------------------------------------------
static bool hex_decode_byte(const char* ptr, u8* res)
{
  char hi = hex_to_int(ptr[0]);
  char lo = hex_to_int(ptr[1]);

  if (hi == 0xff || lo == 0xff)
    return false;

  *res = hi << 4 | lo;
  return true;
}

//------------------------------------------------------------------------------
static bool line_decode_value(const char* ptr, u8 bytes, u32* res)
{
  u32 val = 0;
  for (int i = 0; i < bytes; i++)
  {
    u8 byte;
    if (!hex_decode_byte(ptr, &byte))
      return false;

    val = val << 8 | byte;
    ptr += 2;
  }

  *res = val;
  return true;
}

//------------------------------------------------------------------------------
static bool hex_decode_num(char** ptr, int len, u32* out)
{
  u32 val = 0;
  char* data = *ptr;

  for (int i = 0; i < len; i++)
  {
    u8 nibble = hex_to_int(*data++);
    if (nibble == 0xff)
      return false;

    val = (val << 4) | nibble;
  }
  
  *ptr = data;
  *out = val;

  return true;
}

//------------------------------------------------------------------------------
static bool hex_decode_data(char** ptr, int len, u8* buf)

//------------------------------------------------------------------------------
static void from_hex_str(const u8* src, int num)
{

}


//------------------------------------------------------------------------------
void func(const u8* line, int max_len)
{

}

//------------------------------------------------------------------------------
static u8 g_buf[SREC_MAX_BYTES];
static int g_buf_len;

//------------------------------------------------------------------------------
typedef struct
{
  const u8* ptr;
  int len;
} slice_t;

//------------------------------------------------------------------------------
static bool is_term(char c)
{
  return c == '\n' || c == '\r';
}

//------------------------------------------------------------------------------
static int hex_decode(const char** data, int* size, u8* buf, int buf_size, int* buf_len)
{
  const char* ptr = *data;
  int len = *size;
  int idx = 0;
  u8 crc = 0;

  while (len >= 2 && !is_term(ptr[0]))
  {
    u8 hi = char_to_hex(ptr[0]);
    u8 lo = char_to_hex(ptr[1]);
    
    ptr += 2;
    len -= 2;

    if (hi == 0xff || lo == 0xff)
      return SREC_ERR_HEX;

    if (idx >= buf_size)
      return SREC_ERR_PARSE;

    u8 val = hi << 4 | lo;
    buf[idx++] = val;
    crc += val;
  }

  if (++crc)
    return SREC_ERR_CRC;

  if (!is_term(ptr[0]))
    return SREC_ERR_TERM;

  

  if (len < 2 || ptr[0] != '\r' || ptr[1] != '\n')
    return SREC_ERR_TERM;

  *data = ptr + 2;
  *size = len - 2;
  *buf_len = idx;

  return SREC_ERR_NONE;
}

//------------------------------------------------------------------------------
int srec_load(const uint8_t* image, uint32_t image_size_max, const region_t* regions, int region_cnt, uint32_t* entry_addr)
{
  uint8_t* start = image;
  uint8_t* end = image + image_size_max;
  uint8_t* it = image;

  u32 len = image_size_max;
  u8 csum = 0;

  const char* line = (void*)image;

  while (len > 4)
  {
    u8 count;
    u8 start = line[0];
    u8 type = line[1] - '0';

    if (start != 'S')
      return SREC_ERR_PARSE;

    if (!hex_decode_byte(&line[2], &count))
      return SREC_ERR_HEX;

    if (2 * count > len)
      return SREC_ERR_PARSE;

    line += 4;
    len -= 4;

    




    
    if (s != 'S')
      return SREC_ERR_FORMAT;

    if (size > len)
      return SREC_ERR_STREAM;

    csum = size;


  }
}




u8 decode_srec_line (u8 *sr_buf, srec_info_t *info)
{
    u8 count;
    u8 *bufs;
    u8 cksum = 0, skip;
    int type;

    bufs = sr_buf;

    // For debug purposes on errors
    srec_line++;

    if (*bufs != 'S') {
        //xil_printf("FIRST BYTE ERROR: srec_line=%d: %x %x %x %x", srec_line, *sr_buf, *(sr_buf+1), *(sr_buf+2), *(sr_buf+3));
        return SREC_PARSE_ERROR;
    }
    
    type = *++bufs - '0';
    count = grab_hex_byte(++bufs);
    bufs += 2;
    cksum = count;

    switch (type) {

        case 0: 
            info->type = SREC_TYPE_0;
            info->dlen = count;
            cksum += eatup_srec_line(bufs, count);
            break;

        case 1: 
            info->type = SREC_TYPE_1;
            skip = 3;
            info->addr = (u8*)(u32)grab_hex_word(bufs);
            info->dlen = count - skip;
            cksum += decode_srec_data(bufs, info->sr_data, count, skip);
            break;

        case 2: 
            info->type = SREC_TYPE_2;
            skip = 4;
            info->addr = (u8*)(u32)grab_hex_word24(bufs);
            info->dlen = count - skip;
            cksum += decode_srec_data(bufs, info->sr_data, count, skip);
            break;

        case 3: 
            info->type = SREC_TYPE_3;
            skip = 5;
            info->addr = (u8*)(u32)grab_hex_dword(bufs);
            info->dlen = count - skip;
            cksum += decode_srec_data(bufs, info->sr_data, count, skip);
            break;

        case 5:
            info->type = SREC_TYPE_5;
            info->addr = (u8*)(u32)grab_hex_word(bufs);
            cksum += eatup_srec_line(bufs, count);
            break;

        case 7:
            info->type = SREC_TYPE_7;
            info->addr = (u8*)(u32)grab_hex_dword(bufs);
            cksum += eatup_srec_line(bufs, count);
            break;

        case 8:
            info->type = SREC_TYPE_8;
            info->addr = (u8*)(u32)grab_hex_word24(bufs);
            cksum += eatup_srec_line(bufs, count);
            break;

        case 9:
            info->type = SREC_TYPE_9;
            info->addr = (u8*)(u32)grab_hex_word(bufs);
            cksum += eatup_srec_line(bufs, count);
            break;

        default:
            //xil_printf("case DEFAULT: srec_line=%d, type=%d, count=%d %x %x %x %x", srec_line, type, count, *sr_buf, *(sr_buf+1), *(sr_buf+2), *(sr_buf+3));
            return SREC_PARSE_ERROR;

    }

    if (++cksum) {
        return SREC_CKSUM_ERROR;
    }
   
    return 0;
}


