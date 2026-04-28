#ifndef NOR_FLASH_H
#define NOR_FLASH_H

//------------------------------------------------------------------------------
#include <xil_types.h>
#include <stdbool.h>

//------------------------------------------------------------------------------
#define NORFLASH_BASE_ADDR       XPAR_NOR_CTRL_BASEADDR
#define NORFLASH_CTRL_BASE_ADDR  (NORFLASH_BASE_ADDR + NORFLASH_SIZE)

#define NORFLASH_CTRL_NOR_RESET        0x00000004
#define NORFLASH_CTRL_NOR_CHIP_SELECT  0x00000008
#define NORFLASH_CTRL_CFG_STATUS       0x00000024

#define NORFLASH_CS_NONE_PATTERN  0x0c5f0c5f
#define NORFLASH_CS_NOR0_PATTERN  0x01c501c5
#define NORFLASH_CS_NOR1_PATTERN  0x512c512c
#define NORFLASH_CS_NOR2_PATTERN  0xc523c523
#define NORFLASH_CS_ALL_PATTERN   0xfe5cfe5c

#define NORFLASH_RESET_ACTIVATE_PATTERN  0xac71ac71

//------------------------------------------------------------------------------


#endif
