#include <regbus.h>

//------------------------------------------------------------------------------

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
  regbus_write(SPIO_RECONFIGURE_ME, RECONFIGURE_ME_PATTERN);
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
static void start_reconfiguration()
{
  regbus_writeReg(SPIO_RECONFIGURE_ME, RECONFIGURE_ME_PATTERN);
