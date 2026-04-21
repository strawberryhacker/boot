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

// Regbus
#define REGBUS_BASE_ADDR            XPAR_REGBUS_BASEADDR
#define REGBUS_SPIO_OFFSET          0x00004000
#define REGBUS_TIMER_OFFSET         0x00005000

// SPIO - reconfiguration
#define SPIO_RECONFIGURE_ME         (REGBUS_SPIO_OFFSET + 0x0018)
#define RECONFIGURE_ME_PATTERN       0xCF6DCF6D

// Timer
#define TIMER_STOPWATCH0_LSB        (REGBUS_TIMER_OFFSET + 0x0100)
#define TIMER_STOPWATCH0_RESET      (REGBUS_TIMER_OFFSET + 0x0108)

// NOR Flash low-level
#define NORFLASH_BASE_ADDR          XPAR_NOR_CTRL_BASEADDR
#if defined(SBVT_HW)
#define NORFLASH_SIZE               0x10000000
#else
#define NORFLASH_SIZE               0x08000000
#endif
#define NORFLASH_CTRL_BASE_ADDR     (NORFLASH_BASE_ADDR + NORFLASH_SIZE)

#define NORFLASH_CTRL_NOR_RESET             0x00000004
#define NORFLASH_CTRL_NOR_CHIP_SELECT       0x00000008
#define NORFLASH_CTRL_CFG_STATUS            0x00000024

// Chip select patterns
#define NORFLASH_CS_NONE_PATTERN            0x0C5F0C5F
#define NORFLASH_CS_NOR0_PATTERN            0x01C501C5
#define NORFLASH_CS_NOR1_PATTERN            0x512C512C
#define NORFLASH_CS_NOR2_PATTERN            0xC523C523
#define NORFLASH_CS_ALL_PATTERN             0xFE5CFE5C

#define NORFLASH_RESET_ACTIVATE_PATTERN     0xAC71AC71

// Uncomment line below to enable FW copy from booted MRAM
//#define COPY_FROM_SINGLE_NORFLASH

// Image control
#ifdef ASRx50_HW
# define NORFLASH_NUM_IMAGES         7
# define NORFLASH_OFFSET_APP0        0x07000000
# define NORFLASH_SIZE_FW_APP        0x00240000
#elif ASRc50_HW
# define NORFLASH_NUM_IMAGES         NUM_IMAGES
const u32 cNOR_FLASH_FW_BASE_ADDR[NUM_IMAGES] = {
  0x07000000,
  0x07200000,
  0x07400000,
  0x07600000,
  0x07800000,
  0x07A00000,
  0x07C00000
};
#elif VSTx50_HW
# define NORFLASH_NUM_IMAGES         NUM_IMAGES
// const u32 cNOR_FLASH_FW_BASE_ADDR[NUM_IMAGES] = {
//   0x07900000,
//   0x07B00000,
//   0x07D00000,
//   0x07F00000
// };

const u32 cNOR_FLASH_FW_BASE_ADDR[NUM_IMAGES] = {
    0x07900000,
    0x07D00000,
  };

#else
# define NORFLASH_NUM_IMAGES         NUM_IMAGES
const u32 cNOR_FLASH_FW_BASE_ADDR[NUM_IMAGES] = {
  0x022C0000,
  0x04880000,
  0x06E40000,
  0x09400000,
  0x0B9C0000,
  0x0DF80000
};
#endif

//------------------------------------------------------------------------------
static char *errors[] = {
    "",
    "Error while copying executable image into RAM",
    "Error while reading an SREC line from flash",
    "SREC line is corrupted",
    "SREC has invalid checksum."
};


//------------------------------------------------------------------------------
#define regbus_writeReg(regOffset, data) \
        Xil_Out32((REGBUS_BASE_ADDR) + (regOffset), (u32)(data))

#define regbus_readReg(regOffset) \
        Xil_In32((REGBUS_BASE_ADDR) + (regOffset))

#define norCtrl_writeReg(regOffset, data) \
            Xil_Out32((NORFLASH_CTRL_BASE_ADDR) + (regOffset), (u32)(data))

#define norCtrl_readReg(regOffset) \
            Xil_In32((NORFLASH_CTRL_BASE_ADDR) + (regOffset))

//! Activates chip enable signal for specified NOR Flash chip(s)
#define NORFLASH_CHIP_ENABLE(chipPattern) \
    norCtrl_writeReg(NORFLASH_CTRL_NOR_CHIP_SELECT, chipPattern);

#define NORFLASH_CHIP_DISABLE() \
    norCtrl_writeReg(NORFLASH_CTRL_NOR_CHIP_SELECT, NORFLASH_CS_NONE_PATTERN)


#define TRIGGER_RECONFIGURATION()   regbus_writeReg(SPIO_RECONFIGURE_ME, RECONFIGURE_ME_PATTERN)

#if defined(SBVT_HW)
#define GET_CONFIG_STATUS(imageNo) \
    norCtrl_readReg((NORFLASH_CTRL_CFG_STATUS | ((imageNo & 0x07) << 25)))
#else
#define GET_CONFIG_STATUS(imageNo) \
    norCtrl_readReg((NORFLASH_CTRL_CFG_STATUS | ((imageNo & 0x07) << 24)))
#endif

#define NOR_FLASH_HW_RESET_ACTIVATE() \
    norCtrl_writeReg(NORFLASH_CTRL_NOR_RESET, NORFLASH_RESET_ACTIVATE_PATTERN)


#define stopWatch_start()   regbus_writeReg(TIMER_STOPWATCH0_RESET, 1)

#define stopWatch_read()    regbus_readReg(TIMER_STOPWATCH0_LSB)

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


/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/
static u8 copy_program(u32 chipPattern, u32 image_size_max);
static u8 flash_get_srec_line(u8 *buf);

// We don't use interrupts/exceptions.
// Dummy definitions to reduce code size on MicroBlaze
void _interrupt_handler () {}
void _exception_handler () {}
void _hw_exception_handler () {}


#ifndef GOLDEN_BOOTLOADER

int main()
{
    u8 ret;
    u8 currentImage = 0;
    u8 defaultImage = 0;
    u8 i;
    u8 badImages[NORFLASH_NUM_IMAGES];
#if defined(VSTx50_HW) || defined(ASRc50_HW)
    u8 currentNorFlash = 0;
    u8 voterVersion = 0;
#endif
    u32 chipPattern = NORFLASH_CS_ALL_PATTERN;


    // Initialize UART
    XUartNs550_SetBaud(STDOUT_BASE_ADDR, STDOUT_CLK_FREQUENCY, STDOUT_BAUD_RATE);
    XUartNs550_SetLineControlReg(STDOUT_BASE_ADDR, XUN_LCR_8_DATA_BITS);

#ifdef ASRx50_HW
    xil_printf("\r\n\r\nKSX ASRx50 SREC Main Bootloader v%d.%02d.%02d\r\n",
            VERSION_RELEASE, VERSION_UPDATE, VERSION_BUGFIX);
#elif ASRc50_HW
    xil_printf("\r\n\r\nKSX ASRc50 SREC Main Bootloader v%d.%02d.%02d\r\n",
            VERSION_RELEASE, VERSION_UPDATE, VERSION_BUGFIX);
#elif VSTx50_HW
    xil_printf("\r\n\r\nKSX VSTx50 SREC Main Bootloader v%d.%02d.%02d\r\n",
            VERSION_RELEASE, VERSION_UPDATE, VERSION_BUGFIX);
#else
    xil_printf("\r\n\r\nKSX SBVT SREC Main Bootloader v%d.%02d.%02d\r\n",
            VERSION_RELEASE, VERSION_UPDATE, VERSION_BUGFIX);
#endif


    // Read image status SPIOs
    for (i = 0; i < 8; i++) {
        u8 norStatus = (u8)GET_CONFIG_STATUS(i);
        xil_printf("NOR status %d: 0x%x\r\n", i, norStatus);
        if (i < NORFLASH_NUM_IMAGES) {
            if (norStatus & 0x01) {
                currentImage = i;
            }
            if (norStatus & 0x02) {
                badImages[i] = 1;
            }
            else {
                badImages[i] = 0;
            }
        }
#if defined(VSTx50_HW) || defined(ASRc50_HW)
        if (i >= 4) {
            voterVersion |= ((norStatus & 0x04) >> 2) << (i-4);
        }
        else if (norStatus & 0x04) {
            currentNorFlash = i;
        }
#endif
    }


    // Read default image setting
    defaultImage = sysConfig_getDefaultImage();
    if (defaultImage >= NORFLASH_NUM_IMAGES) {
        defaultImage = 0;
    }

#if defined(VSTx50_HW) || defined(ASRc50_HW)
    xil_printf("Voter FPGA v%d\r\n", voterVersion);
    xil_printf("Current NOR flash: %d\r\n", currentNorFlash);  // 0-2=NOR flash ID, 3=Voted data
#endif
    xil_printf("Images: current=%d, default=%d\r\n", currentImage, defaultImage);


    // If default image is greater than current image AND not corrupt -> trigger reconfig
    if ((defaultImage > currentImage) && (badImages[defaultImage] == 0)) {
        xil_printf("Triggering reconfiguration from image %d...\r\n", defaultImage);

#ifdef ASRx50_HW
        // We must set the NOR FLASH RESET line active before triggering reconfiguration
        // This is because of the "too short reset pulse" bug.
        NOR_FLASH_HW_RESET_ACTIVATE();
#endif

        // Select image, and trigger reconfig
        (void)GET_CONFIG_STATUS(defaultImage);
        TRIGGER_RECONFIGURATION();

        // No while(1) here. If the reconfiguration for some reason fails,
        // it is better to attempt to start current image instead.
    }



    // Set FW application image start address
#ifdef ASRx50_HW
    flbuf = (u16 *)(NORFLASH_BASE_ADDR + NORFLASH_SIZE_FW_APP*currentImage + NORFLASH_OFFSET_APP0);
#else
    flbuf = (u16 *)(NORFLASH_BASE_ADDR + cNOR_FLASH_FW_BASE_ADDR[currentImage]);
#endif
    xil_printf("Flash FW application start address = 0x%x\r\n", (u32)flbuf);
    uint32_t image_size_max = (currentImage == NUM_IMAGES - 1) ? 512 * 1024 : 2 * 1024 * 1024;


    // Start timer
    stopWatch_start();

    // Copy program from Flash to MRAM
#ifdef COPY_FROM_SINGLE_NORFLASH
#if defined(VSTx50_HW) || defined(ASRc50_HW)
    // Read from active NOR flash
    switch (currentNorFlash) {
        case 0:
            chipPattern = NORFLASH_CS_NOR0_PATTERN;
            break;
        case 1:
            chipPattern = NORFLASH_CS_NOR1_PATTERN;
            break;
        case 2:
            chipPattern = NORFLASH_CS_NOR2_PATTERN;
            break;
        default: // do nothing;
            break;
    }
#endif
#endif  // COPY_FROM_SINGLE_NORFLASH
    ret = copy_program(chipPattern, image_size_max);

    // Get execution time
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


    // Start FW Application
    (*loadAddr)();



    // If we reach here, an error has occurred
    return ret;
}


#include "../../../elf_loader.h"


static u8 copy_program(u32 chipPattern, u32 image_size_max)
{
    u8 ret = PARSE_UNKNOWN_ERROR;
    bool done = false;

    srinfo.sr_data = sr_data_buf;

    // Enable Flash chip select
    NORFLASH_CHIP_ENABLE(chipPattern);

    uint32_t magic = *(uint32_t*)flbuf;

    if (magic == 0xf1a20000) // Use ELF loader
    {
        // Hack size zero
        uint32_t entry_addr;
        if (!elf_load(flbuf, image_size_max, NULL, 0, &entry_addr))
            return PARSE_UNKNOWN_ERROR;

        loadAddr = (void (*)())entry_addr;
        return 0;
    }

    //xil_printf("start of fw app: 0x%02x 0x%02x 0x%02x 0x%02x\r\n", *flbuf, *(flbuf+1), *(flbuf+2), *(flbuf+3));

    while (!done) {
        if ((ret = flash_get_srec_line(sr_buf)) != 0) {
            //xil_printf("flash_get_srec_line returned %d", ret);
            break;
        }

        if ((ret = decode_srec_line(sr_buf, &srinfo)) != 0) {
            //xil_printf("decode_srec_line returned %d", ret);
            break;
        }

        switch (srinfo.type) {
            case SREC_TYPE_0:
                break;
            case SREC_TYPE_1:
            case SREC_TYPE_2:
            case SREC_TYPE_3:
                memcpy((void*)srinfo.addr, (void*)srinfo.sr_data, srinfo.dlen);
                break;
            case SREC_TYPE_5:
                break;
            case SREC_TYPE_7:
            case SREC_TYPE_8:
            case SREC_TYPE_9:
                loadAddr = (void (*)())srinfo.addr;
                done = true;
                ret = 0;
                break;
        }
    }

    //xil_printf("Finished? nBytesRead = %d\r\n", nBytesRead);

    // Disable Flash chip select
    NORFLASH_CHIP_DISABLE();

    return ret;
}




#else // GOLDEN_BOOTLOADER






int main()
{
    u8 ret;
    u8 currentImage = 0;
    u8 i;
#if defined(VSTx50_HW) || defined(ASRc50_HW)
    u8 currentNorFlash = 0;
    u8 voterVersion = 0;
#endif
    u32 chipPattern = NORFLASH_CS_ALL_PATTERN;


    // Initialize UART
    XUartNs550_SetBaud(STDOUT_BASE_ADDR, STDOUT_CLK_FREQUENCY, STDOUT_BAUD_RATE);
    XUartNs550_SetLineControlReg(STDOUT_BASE_ADDR, XUN_LCR_8_DATA_BITS);

#ifdef ASRx50_HW
    xil_printf("\r\n\r\nKSX ASR-x50 SREC Golden Bootloader v%d.%02d.%02d\r\n",
                VERSION_RELEASE, VERSION_UPDATE, VERSION_BUGFIX);
#elif ASRc50_HW
    xil_printf("\r\n\r\nKSX ASRc50 SREC Golden Bootloader v%d.%02d.%02d\r\n",
            VERSION_RELEASE, VERSION_UPDATE, VERSION_BUGFIX);
#elif VSTx50_HW
    xil_printf("\r\n\r\nKSX VSTx50 SREC Golden Bootloader v%d.%02d.%02d\r\n",
            VERSION_RELEASE, VERSION_UPDATE, VERSION_BUGFIX);
#else
    xil_printf("\r\n\r\nKSX SBVT SREC Golden Bootloader v%d.%02d.%02d\r\n",
            VERSION_RELEASE, VERSION_UPDATE, VERSION_BUGFIX);
#endif


    // Read image status SPIOs
    for (i = 0; i < 8; i++) {
        u8 norStatus = (u8)GET_CONFIG_STATUS(i);
        xil_printf("NOR status %d: 0x%x\r\n", i, norStatus);
        if (i < NORFLASH_NUM_IMAGES) {
            if (norStatus & 0x01) {
                currentImage = i;
            }
        }
#if defined(VSTx50_HW) || defined(ASRc50_HW)
        if (i >= 4) {
            voterVersion |= ((norStatus & 0x04) >> 2) << (i-4);
        }
        else if (norStatus & 0x04) {
            currentNorFlash = i;
        }
#endif
    }


#if defined(VSTx50_HW) || defined(ASRc50_HW)
    xil_printf("Voter FPGA v%d\r\n", voterVersion);
    xil_printf("Current NOR flash: %d\r\n", currentNorFlash);  // 0-2=NOR flash ID, 3=Voted data
#endif
    xil_printf("Image: current=%d\r\n", currentImage);


    // Set FW application image start address
    // Address could probably have been hard-coded, but is not - to support different locations for golden image.
#ifdef ASRx50_HW
    flbuf = (u16 *)(NORFLASH_BASE_ADDR + NORFLASH_SIZE_FW_APP*currentImage + NORFLASH_OFFSET_APP0);
#else
    flbuf = (u16 *)(NORFLASH_BASE_ADDR + cNOR_FLASH_FW_BASE_ADDR[currentImage]);
#endif
    xil_printf("Flash FW application start address = 0x%x\r\n", (u32)flbuf);


    // Start timer
    stopWatch_start();

    // Copy program from Flash to MRAM
#ifdef COPY_FROM_SINGLE_NORFLASH
#if defined(VSTx50_HW) || defined(ASRc50_HW)
    // Read from active NOR flash
    switch (currentNorFlash) {
        case 0:
            chipPattern = NORFLASH_CS_NOR0_PATTERN;
            break;
        case 1:
            chipPattern = NORFLASH_CS_NOR1_PATTERN;
            break;
        case 2:
            chipPattern = NORFLASH_CS_NOR2_PATTERN;
            break;
        default: // do nothing;
            break;
    }
#endif
#endif  // COPY_FROM_SINGLE_NORFLASH
    ret = copy_program(chipPattern, 0);

    // Get execution time
    u32 stopWatch = stopWatch_read();


    // If copy failed, wait for config watchdog to trigger wd-configuration from (current + 1)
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

        // Golden: Report error (debug print), but continue anyway
    }



    xil_printf("Bootloader exec time = %d clk\r\n", stopWatch);
    xil_printf("Executing program starting at address: 0x%08x\r\n\n", (u32)loadAddr);


    // Start FW Application
    (*loadAddr)();



    // If we reach here, an error has occurred
    return ret;
}




// In golden bootloader: If error in an srec line, continue with next line
// (instead of simply stopping the parsing, as for the main bootloader)
static u8 copy_program(u32 chipPattern, uint32_t image_size_max)
{
    u8 ret = PARSE_UNKNOWN_ERROR;
    bool done = false;

    srinfo.sr_data = sr_data_buf;

    // Enable Flash chip select
    NORFLASH_CHIP_ENABLE(chipPattern);

    //xil_printf("start of fw app: 0x%02x 0x%02x 0x%02x 0x%02x\r\n", *flbuf, *(flbuf+1), *(flbuf+2), *(flbuf+3));

    while (!done) {
        if ((ret = flash_get_srec_line(sr_buf)) != 0) {
            xil_printf("ERROR: flash_get_srec_line returned %d\r\n", ret);
            continue;
        }

        if ((ret = decode_srec_line(sr_buf, &srinfo)) != 0) {
            xil_printf("ERROR: decode_srec_line returned %d\r\n", ret);
            continue;
        }

        switch (srinfo.type) {
            case SREC_TYPE_0:
                break;
            case SREC_TYPE_1:
            case SREC_TYPE_2:
            case SREC_TYPE_3:
                memcpy((void*)srinfo.addr, (void*)srinfo.sr_data, srinfo.dlen);
                break;
            case SREC_TYPE_5:
                break;
            case SREC_TYPE_7:
            case SREC_TYPE_8:
            case SREC_TYPE_9:
                loadAddr = (void (*)())srinfo.addr;
                done = true;
                ret = 0;
                break;
        }
    }

    //xil_printf("Finished? nBytesRead = %d\r\n", nBytesRead);


    // Disable Flash chip select
    NORFLASH_CHIP_DISABLE();

    return ret;
}



#endif // GOLDEN_BOOTLOADER











/*static u8 flash_get_srec_line(u8 *buf)
{
    u8 c;
    int count = 0;

    while (1) {
        c  = *flbuf++;
        //crc16compute(c);
        if (c == 0xD) {
            // Eat up the 0xA too
            c = *flbuf++;
            //crc16compute(c);
            return 0;
        }

        *buf++ = c;
        count++;
        if (count > SREC_MAX_BYTES) {
            return LD_SREC_LINE_ERROR;
        }
    }
}*/


static u8 flash_get_srec_line(u8 *buf)
{
    u8 c1, c2;
    u16 w;
    int count = 0;

    while (1) {
        w = *flbuf++;
        c1 = (u8)w;
        c2 = (u8)(w >> 8);

        if ((c1 == 0xD) && (c2 == 0xA)) {
            return 0;
        }

        *buf++ = c1;
        *buf++ = c2;

        count += 2;
        if (count > SREC_MAX_BYTES) {
            //xil_printf("LD_SREC_LINE_ERROR... 0x%02x 0x%02x %d", c1, c2, count);
            return LD_SREC_LINE_ERROR;
        }
    }

    return PARSE_UNKNOWN_ERROR;
}


