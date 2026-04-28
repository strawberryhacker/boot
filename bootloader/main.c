#include <xil_types.h>
#include <xil_io.h>
#include <xuartns550_l.h>
#include <elf.h>
#include <srec.h>
#include <region.h>

//------------------------------------------------------------------------------
#ifndef TARGET
#define TARGET TARGET_VSTx50
#endif

//------------------------------------------------------------------------------
#define STDOUT_BAUD_RATE  115200

//------------------------------------------------------------------------------
#define COPY_FROM_SINGLE_NORFLASH  1

//------------------------------------------------------------------------------
#define MAX_REGIONS 16
#define MAX_IMAGES  8

//------------------------------------------------------------------------------
const u8 VERSION_RELEASE    = 0;
const u8 VERSION_UPDATE     = 0;
const u8 VERSION_BUGFIX     = 5;

//------------------------------------------------------------------------------
static void image_get_status(target_t* target, int* out_current_image, int* out_current_flash, int* out_voter_version)
{
  int current_image = 0;
  int current_flash = 0;
  int voter_version = 0;

  int i;
  for (i = 0; i < 8; i++)
  {
    u32 status = nor_get_config_status(target, i);

    if (i < target->num_images)
    {
      if (status & 0x01)
        current_image = i;
    }

    if (target->has_voter)
    {
      if (i >= 4)
        voter_version |= ((status >> 2) & 1) << (i - 4);
      else if (status & 0x04)
        current_flash = i;
    }

    xil_printf("NOR status %d: 0x%02x\r\n", i, status);
  }
}

//------------------------------------------------------------------------------
static bool image_is_bad(target_t* target, int image)
{
  u32 status = nor_get_config_status(target, image);
  return (status & 0x2) != 0;
}

//------------------------------------------------------------------------------
int main()
{
  const target_t* target = &g_target_info[TARGET];

  XUartNs550_SetBaud(XPAR_UART_DEBUG_BASEADDR, XPAR_UART_DEBUG_CLOCK_FREQ_HZ, STDOUT_BAUD_RATE);
  XUartNs550_SetLineControlReg(XPAR_UART_DEBUG_BASEADDR, XUN_LCR_8_DATA_BITS);

  xil_printf("\r\n\nKSX %s SREC Main Bootloader v%d.%02d.%02d\r\n",
    target->name, VERSION_RELEASE, VERSION_UPDATE, VERSION_BUGFIX);

  int current_image;
  int current_flash;
  int voter_version;

  image_get_status(target, &current_image, &current_flash, &voter_version);

  // Default image (default 0), 
  // 
  int default_image = sysConfig_getDefaultImage();
  if (default_image >= target->num_images)
    default_image = 0;

  if (target->has_voter)
  {
    xil_printf("Voter FPGA v%d\r\n", voter_version);
    xil_printf("Current NOR flash: %d\r\n", current_flash); // [1:2] = nor flash id, [3] = voted data
  }

  xil_printf("Images: current=%d, default=%d\r\n", current_image, default_image);

  // Do we need to reconfigure?
  if (default_image > current_image && !image_is_bad(target, default_image))
  {
    xil_printf("Triggering reconfiguration from image %d...\r\n", default_image);

    if (target->has_reset_bug)
      nor_reset();

    nor_get_config_status(target_type, default_image);
    start_reconfiguration();
  }

  u32 cs = NORFLASH_CS_ALL_PATTERN;
  if (COPY_FROM_SINGLE_NORFLASH && target->has_voter)
    cs = nor_get_single_chip_select(current_flash);
  nor_set_chip_select(cs);

  image_t* image = &target->images[current_image];
  u16* image_data = (u16*)(NORFLASH_BASE_ADDR + image->offset);
  u32 image_size = image->size;
  u32 entry_addr;

  stopwatch_start();

  if (*image_data == ELF_TAG)
  {
    int err = elf_load(image_data, image_size, target->regions, target->num_regions, &entry_addr);
    if (err == 0)
    {
      xil_printf("elf error: %s\n", "none");
      for (;;);
    }
  }
  else
  {
    int err = srec_load(image_data, image_size, target->regions, target->num_regions, &entry_addr);
    if (err)
    {
      xil_printf("srec error: %s\n", g_srec_err_str[err]);
      for (;;);
    }
  }

  
  u32 time = stopwatch_read();
  xil_printf("Loader exec time = %d clk\r\n", time);

  nor_set_chip_select(NORFLASH_CS_ALL_PATTERN);

  xil_printf("Executing at address: 0x%08x\r\n", entry_addr);
  void (*entry)() = (void(*)())entry_addr;
  entry();

  return 0;
}

//------------------------------------------------------------------------------
void _interrupt_handler () {}
void _exception_handler () {}
void _hw_exception_handler () {}
