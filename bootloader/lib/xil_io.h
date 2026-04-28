#ifndef XIL_IO_H
#define XIL_IO_H

//------------------------------------------------------------------------------
#include <stdio.h>
#include <stdarg.h>
#include <xil_types.h>

//------------------------------------------------------------------------------
static inline int xil_printf(const char* fmt, ...)
{
  va_list va;
  va_start(va, fmt);
  int len = vprintf(fmt, va);
  va_end(va);
  return len;
}

//------------------------------------------------------------------------------
static inline void Xil_Out32(u32 addr, u32 val)
{
}

//------------------------------------------------------------------------------
static inline u32 Xil_In32(u32 addr)
{
  return 0;
}

#endif
