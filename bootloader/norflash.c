#include <norflash.h>

//------------------------------------------------------------------------------
static void norflash_write(u32 offset, u32 data)
{
  Xil_Out32(NORFLASH_CTRL_BASE_ADDR + offset, data);
}

//------------------------------------------------------------------------------
static u32 norflash_read(u32 offset)
{
  return Xil_In32(NORFLASH_CTRL_BASE_ADDR + offset);
}

//------------------------------------------------------------------------------
static void norflash_set_chip_select(u32 chip_select)
{
  norflash_write(NORFLASH_CTRL_NOR_CHIP_SELECT, chip_select);
}

//------------------------------------------------------------------------------
static u32 norflash_get_config_status(int target, u32 image)
{
  u32 bit = (target == TARGET_SBVT) ? 25 : 24;
  u32 offset = NORFLASH_CTRL_CFG_STATUS | (image & 0x7) << bit;
  return norflash_read(offset);
}

//------------------------------------------------------------------------------
static void norflash_reset()
{
  norflash_write(NORFLASH_CTRL_NOR_RESET, NORFLASH_RESET_ACTIVATE_PATTERN);
}

//------------------------------------------------------------------------------
static u32 norflash_get_single_chip_select(u32 flash)
{
  switch (flash)
  {
    case 0:  return NORFLASH_CS_NOR0_PATTERN;
    case 1:  return NORFLASH_CS_NOR1_PATTERN;
    case 2:  return NORFLASH_CS_NOR2_PATTERN;
    default: return NORFLASH_CS_ALL_PATTERN;
  }
}