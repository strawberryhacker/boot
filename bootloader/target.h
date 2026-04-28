#ifndef TARGET_H
#define TARGET_H

//------------------------------------------------------------------------------
#include <xil_types.h>
#include <stdbool.h>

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
  const char* name;

  bool has_voter;
  bool has_reset_bug;
  int flash_size;

  int num_regions;
  region_t regions[MAX_REGIONS];

  int num_images;
  image_t images[MAX_IMAGES];
} target_t;

//------------------------------------------------------------------------------
extern const target_t g_targets[TARGET_CNT];

#endif
