#ifndef SREC_H
#define SREC_H

//------------------------------------------------------------------------------
enum
{
  SREC_ERR_NONE,
  SREC_ERR_PARSE,
  SREC_ERR_TERM,
  SREC_ERR_HEX,
  SREC_ERR_CRC,
};

//------------------------------------------------------------------------------
void srec_load(const uint8_t* image, uint32_t image_size_max, const region_t* regions, int region_cnt, uint32_t* entry_addr);

#endif
