#include <target.h>

//------------------------------------------------------------------------------
const target_t g_targets[TARGET_CNT] =
{
  [TARGET_ASRx50] =
  {
    .name = "ASRx50",
    .has_voter = false,
    .has_reset_bug = true,
    .flash_size = 0x08000000,
    .num_images = 0,
    .num_regions = 0,
  },

  [TARGET_ASRc50] =
  {
    .name = "ASRc50",
    .has_voter = true,
    .has_reset_bug = false,
    .flash_size = 0x08000000,

    .num_regions = 4,
    .regions =
    {
      {0x22000000, 0x00200000},
		  {0x00000050, 0x00003fb0},
		  {0x00000000, 0x00000050},
		  {0x00100000, 0x00001000},
    },

    .num_images = 7,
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
    .name = "VSTx50",
    .has_voter = true,
    .has_reset_bug = false,
    .flash_size = 0x08000000,

    .num_regions = 4,
    .regions =
    {
      {0x22000000, 0x00200000},
		  {0x00000050, 0x00003fb0},
		  {0x00000000, 0x00000050},
		  {0x00100000, 0x00001000},
    },

    .num_images = 4,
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
    .name = "SBVT",
    .has_voter = false,
    .has_reset_bug = false,
    .flash_size = 0x10000000,
    .num_images = 0,
  },
};
