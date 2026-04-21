#include <xparameters.h>
#include <xil_io.h>
#include <xuartns550_l.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "errors.h"
#include "srec.h"
#include "mram.h"
#include "setup.h"

//------------------------------------------------------------------------------
#define STDOUT_BASE_ADDR            XPAR_UART_DEBUG_BASEADDR
#define STDOUT_CLK_FREQUENCY        XPAR_UART_DEBUG_CLOCK_FREQ_HZ
#define STDOUT_BAUD_RATE            115200

#define REGBUS_BASE_ADDR            XPAR_REGBUS_BASEADDR
#define REGBUS_SPIO_OFFSET          0x00004000
#define REGBUS_TIMER_OFFSET         0x00005000

#define SPIO_RECONFIGURE_ME         (REGBUS_SPIO_OFFSET + 0x0018)
#define RECONFIGURE_ME_PATTERN       0xCF6DCF6D

#define TIMER_STOPWATCH0_LSB        (REGBUS_TIMER_OFFSET + 0x0100)
#define TIMER_STOPWATCH0_RESET      (REGBUS_TIMER_OFFSET + 0x0108)

#define NORFLASH_BASE_ADDR          XPAR_NOR_CTRL_BASEADDR
#define NORFLASH_CTRL_BASE_ADDR     (NORFLASH_BASE_ADDR + NORFLASH_SIZE)

#define NORFLASH_CTRL_NOR_RESET             0x00000004
#define NORFLASH_CTRL_NOR_CHIP_SELECT       0x00000008
#define NORFLASH_CTRL_CFG_STATUS            0x00000024

#define NORFLASH_CS_NONE_PATTERN            0x0C5F0C5F
#define NORFLASH_CS_NOR0_PATTERN            0x01C501C5
#define NORFLASH_CS_NOR1_PATTERN            0x512C512C
#define NORFLASH_CS_NOR2_PATTERN            0xC523C523
#define NORFLASH_CS_ALL_PATTERN             0xFE5CFE5C

#define NORFLASH_RESET_ACTIVATE_PATTERN     0xAC71AC71

#define COPY_FROM_SINGLE_NORFLASH  1

//------------------------------------------------------------------------------
enum
{
  TARGET_ASRx50,
  TARGET_ASRc50,
  TARGET_VSTx50,
  TARGET_SBVT,
  TARGET_CNT,
};

//------------------------------------------------------------------------------
typedef struct
{
  u32 offset;
  u32 size;
} image_t;

typedef struct
{
  bool has_voter;
  bool has_reset_bug;
  int flash_size;
  int image_cnt;
  image_t images[8];
} target_info_t;

//------------------------------------------------------------------------------
static target_info_t g_target_info[TARGET_CNT] =
{
  [TARGET_ASRx50] =
  {
    .has_voter = false,
    .has_reset_bug = true,
    .flash_size = 0x08000000,
    .image_cnt = 0,
  },

  [TARGET_ASRc50] =
  {
    .has_voter = true,
    .has_reset_bug = false,
    .flash_size = 0x08000000,
    .image_cnt = 7,
    .images =
    {
      {0x07000000, 0x200000},
      {0x07200000, 0x200000},
      {0x07400000, 0x200000},
      {0x07600000, 0x200000},
      {0x07800000, 0x200000},
      {0x07A00000, 0x200000},
      {0x07C00000, 0x100000},
    },
  },

  [TARGET_VSTx50] =
  {
    .has_voter = true,
    .has_reset_bug = false,
    .flash_size = 0x08000000,
    .image_cnt = 4,
    .images =
    {
      {0x07900000, 0x200000},
      {0x07B00000, 0x200000},
      {0x07C00000, 0x200000},
      {0x07F00000, 0x100000},
    },
  },

  [TARGET_SBVT] =
  {
    .has_voter = false,
    .has_reset_bug = false,
    .flash_size = 0x10000000,
    .image_cnt = 0,
  },
};

static char* g_target_str[TARGET_CNT] =
{
  [TARGET_ASRx50] = "ASRx50",
  [TARGET_ASRc50] = "ASRc50",
  [TARGET_VSTx50] = "VSTx50",
  [TARGET_SBVT] = "SBVT",
};

static char *errors[] = {
    "",
    "Error while copying executable image into RAM",
    "Error while reading an SREC line from flash",
    "SREC line is corrupted",
    "SREC has invalid checksum."
};


//------------------------------------------------------------------------------
static void regbus_write(u32 offset, u32 data)
{
  Xil_Out32(REGBUS_BASE_ADDR + offset, data);
}

//------------------------------------------------------------------------------
static u32 regbus_read(u32 offset)
{
  return Xil_In32(REGBUS_BASE_ADDR + offset);
}

//------------------------------------------------------------------------------
static void start_reconfiguration()
{ 
  regbus_write(SPIO_RECONFIGURE_ME, RECONFIGURE_ME_PATTERN)
}

//------------------------------------------------------------------------------
static void stopwatch_start()
{
  regbus_write(TIMER_STOPWATCH0_RESET, 1);
}

//------------------------------------------------------------------------------
static u32 stopwatch_read()
{
  return regbus_read(TIMER_STOPWATCH0_LSB);
}

//------------------------------------------------------------------------------
static void nor_write(u32 offset, u32 data)
{
  Xil_Out32(NORFLASH_CTRL_BASE_ADDR + offset, data);
}

//------------------------------------------------------------------------------
static u32 nor_read(u32 offset)
{
  return Xil_In32(NORFLASH_CTRL_BASE_ADDR + offset);
}

//------------------------------------------------------------------------------
static void nor_set_chip_select(u32 cs)
{
  nor_write(NORFLASH_CTRL_NOR_CHIP_SELECT, cs);
}

//------------------------------------------------------------------------------
static void nor_get_config_status(int target, u32 image)
{
  u32 bit = (target == TARGET_SBVT) ? 25 : 24;
  u32 offset = NORFLASH_CTRL_CFG_STATUS | (image & 0x7) << bit;
  return nor_read(offset);
}

//------------------------------------------------------------------------------
static void nor_reset()
{
  nor_write(NORFLASH_CTRL_NOR_RESET, NORFLASH_RESET_ACTIVATE_PATTERN);
}

//------------------------------------------------------------------------------
static u32 nor_get_single_chip_select(u32 flash)
{
  switch (flash)
  {
    case 0:  return NORFLASH_CS_NOR0_PATTERN;
    case 1:  return NORFLASH_CS_NOR1_PATTERN;
    case 2:  return NORFLASH_CS_NOR2_PATTERN;
    default: return NORFLASH_CS_ALL_PATTERN;
  }
}

//------------------------------------------------------------------------------
#define TRIGGER_RECONFIGURATION()   regbus_writeReg(SPIO_RECONFIGURE_ME, RECONFIGURE_ME_PATTERN)

//------------------------------------------------------------------------------
extern int srec_line;

static void (*loadAddr)();
static srec_info_t srinfo;
static u8 sr_buf[SREC_MAX_BYTES];
static u8 sr_data_buf[SREC_DATA_MAX_BYTES];

static u16 *flbuf;

const u8 VERSION_RELEASE    = 0;
const u8 VERSION_UPDATE     = 0;
const u8 VERSION_BUGFIX     = 5;

//------------------------------------------------------------------------------
void _interrupt_handler () {}
void _exception_handler () {}
void _hw_exception_handler () {}


//------------------------------------------------------------------------------
int main()
{
  u8 ret;
  u8 currentImage = 0;
  u8 defaultImage = 0;
  u8 i;
  u8 badImages[NORFLASH_NUM_IMAGES];
  u8 currentNorFlash = 0;
  u8 voterVersion = 0;
  u32 chipPattern = NORFLASH_CS_ALL_PATTERN;
  int target = VSTx50_HW;
  target_info_t* info = &g_target_info[target];

  XUartNs550_SetBaud(STDOUT_BASE_ADDR, STDOUT_CLK_FREQUENCY, STDOUT_BAUD_RATE);
  XUartNs550_SetLineControlReg(STDOUT_BASE_ADDR, XUN_LCR_8_DATA_BITS);


  // Print version information
  xil_printf("\r\n\r\nKSX %s SREC Main Bootloader v%d.%02d.%02d\r\n",
    g_target_str[target], VERSION_RELEASE, VERSION_UPDATE, VERSION_BUGFIX);

  // Read image status SPIOs
  for (i = 0; i < 8; i++)
  {
    u8 status = (u8)nor_get_config_status(target, i);
    xil_printf("NOR status %d: 0x%02x\r\n", i, status);

    if (i < info->image_cnt)
    {
        if (norStatus & 0x01)
            currentImage = i;
        if (norStatus & 0x02)
            badImages[i] = 1;
        else
            badImages[i] = 0;
    }

    if (info->has_voter)
    {
      if (i >= 4) {
        voterVersion |= ((norStatus & 0x04) >> 2) << (i-4);
      }
      else if (norStatus & 0x04) {
        currentNorFlash = i;
      }
    }
  }

  // Read default image setting
  defaultImage = sysConfig_getDefaultImage();
  if (defaultImage >= info->image_cnt)
    defaultImage = 0;

  if (info->has_voter)
  {
    xil_printf("Voter FPGA v%d\r\n", voterVersion);
    xil_printf("Current NOR flash: %d\r\n", currentNorFlash); // 0-2=NOR flash ID, 3=Voted data
  }

  xil_printf("Images: current=%d, default=%d\r\n", currentImage, defaultImage);

  // Do we need to reconfigure?
  if (defaultImage > currentImage && badImages[defaultImage] == 0)
  {
    xil_printf("Triggering reconfiguration from image %d...\r\n", defaultImage);

    if (info->has_reset_bug)
      nor_reset();

    nor_get_config_status(target, defaultImage);
    start_reconfiguration();
  }

  u32 image_addr = NORFLASH_BASE_ADDR + info->images[currentImage].offset;
  u32 image_size = info->images[currentImage].size;

  stopwatch_start();

  u32 cs = NORFLASH_CS_ALL_PATTERN;
  if (COPY_FROM_SINGLE_NORFLASH && info->has_voter)
    cs = nor_get_single_chip_select(currentNorFlash);

  nor_set_chip_select(cs);
  ret = copy_program(chipPattern, image_size_max);
  nor_set_chip_select(NORFLASH_CS_ALL_PATTERN);

  u32 stopWatch = stopWatch_read();

  // If copy failed, or CRC is not OK,
  // wait for config watchdog to trigger wd-configuration from (current + 1)
  if (ret != 0) {
      if (ret > LD_SREC_LINE_ERROR) {
          xil_printf("ERROR in SREC line 0x%x: ", srec_line);
          xil_printf(errors[ret]);
          xil_printf("\r\n");
      }
      else if (ret > 0) {
          xil_printf("ERROR: ");
          xil_printf(errors[ret]);
          xil_printf("\r\n");
      }

      // Wait for watchdog timeout
      while(1);
  }

  xil_printf("Bootloader exec time = %d clk\r\n", stopWatch);
  xil_printf("Executing program starting at address: 0x%08x\r\n\n", (u32)loadAddr);



  void (*entry)() = (void(*)())entry_addr;
  entry();

  return ret;
}


