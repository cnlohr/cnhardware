#ifndef FUNPROG_PORT_H
#define FUNPROG_PORT_H

#define FUNPROG_BUFFER_NEED_ALIGN 1

#if DEBUG_PRINT
#define FUN_PRINTF_DEBUG(format, args...) printf(format, ##args)
#else
#define FUN_PRINTF_DEBUG(format, args...)
#endif

#define STATUS_LED_ON
#define STATUS_LED_OFF

#define POWER_SETUP do {funPinMode( PIN_TARGETPOWER, PIN_TARGETPOWER_MODE ); \
                        funDigitalWrite( PIN_TARGETPOWER, POWER_ON_POLARITY );} while(0)

#define POWER_ON do {funPinMode( PIN_TARGETPOWER, PIN_TARGETPOWER_MODE ); \
                     funDigitalWrite( PIN_TARGETPOWER, POWER_ON_POLARITY );} while(0)

#define POWER_OFF do {funDigitalWrite( PIN_TARGETPOWER, POWER_OFF_POLARITY ); \
                      funDigitalWrite( PIN_SWD, 0 );} while(0)

#define DELAY_MS(n) Delay_Ms(n)
#define DELAY_US(n) Delay_Us(n)

// Platform dependatnt attribute to put functions in RAM
// using .srodata instead of .highcode saves some space
// adding "used" trades some space (260 bytes) for increased performance
#define IRAM __attribute__((section(".srodata"), used))

void EnableMCO( int use_apll, int sdm0, int sdm1, int sdm2, int odiv )
{
	return;
}

void VendorCommand( const char * buffer, int len ); //Forward declaration

static void ExitProgrammer()
{
}

#endif
