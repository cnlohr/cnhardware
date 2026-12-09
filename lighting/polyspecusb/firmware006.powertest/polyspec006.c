#include "ch32fun.h"
#include <stdio.h>


#define TIMESLOTS 1024
#define LEDS 10

uint8_t cmask[TIMESLOTS];
uint8_t dmask[TIMESLOTS];

uint16_t maxConducts[LEDS] = {
	150, // Violet @ 2.5W -> May want to push UV sliiightly deeper
	168, // Blue @ 2.5W -> May want to make this the Royal Blue. It might be too green.
	160, // Turquoise @ 2.5W
	160, // Emerald Green @ 2.5W
	140, // Green (maybe too yellow) @ 2.5W.  Maybe it's fine.
	110, // Deep red @ 2.5W.  It could be deeper.
	145, // Center Yellowy Green @ 2.5W.  Probably not required.
	130, // Center red (top row) @ 2.5W. Very bright.
	193, // Amber (395?) @  2.5W
	208, // Right center yellow @ 2.5W.  Maybe too much Amber.  Definitely join this and center yellowy green. Also very dim.
};
uint16_t curConductTimes[LEDS];

void UpdateDMAMap()
{
	int i;
	for( i = 0; i < LEDS; i++ )
	{
		int ct = curConductTimes[i];
		int rv = 0;

		uint8_t * ptr = (i < 8)?cmask:dmask;
		unsigned mask = (i < 8)?(1<<i):(1<<(i-8+2));
		unsigned maskinv = ~mask;

		// Go backwards so we never accidentally race, and reduces chance of on-times collding.
		for( int t = TIMESLOTS-1; t >= 0; t-- )
		{
			if( rv >= TIMESLOTS-1 )
			{
				*(ptr++) |= mask;
				rv -= TIMESLOTS;
			}
			else
			{
				*(ptr++) &= maskinv;
			}
			rv += ct;
		}
	}
}

void SetIntensity( int led, int conducttime )
{
	curConductTimes[led] = conducttime;
}

int GammaRamp( int led, int ramp )
{
	// Where return is
	//          0 for ramp < 0
	//  log for 1 to 65535
	//  solid for 65536 to 131071
	//  log for 131072 to 196607
	///         0 for 196608+

	uint32_t rv;
#if 0
	if( ramp < 0 || ramp >= 196608 ) return 0;
	if( ramp < 65536 )
		rv = ramp;
	else if( ramp < 131072 )
		rv = 65535;
	else
		rv = 196607 - ramp;
#else
	if( ramp < 0 || ramp >= 262144 ) return 0;
	if( ramp < 131072 )
		rv = ramp>>1;
	else
		rv = (262143-ramp)>>1;
#endif

	// rv = 0 to 65535 (inclusive)
	// Square power.
	//uint32_t rvsq = rv * rv;

	uint32_t power = (maxConducts[led] * (uint64_t)rv)>>16;

	return power;
}

int main()
{
	SystemInit();
	Delay_Ms( 1800 );
	// Enable GPIOs + timer1
	RCC->APB2PCENR = RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOC | RCC_APB2Periph_TIM1 | RCC_APB2Periph_GPIOA;

	GPIOC->CFGLR = 0x11111111;
	GPIOD->CFGLR = 0x44441144; // PD2..3 outputs
	RCC->AHBPCENR = RCC_AHBPeriph_SRAM | RCC_AHBPeriph_DMA1;

	// 2.2MHz is typically stable for one channel.  We will target 2 channels, each at 1MHz. TODO: Revisit.

	// DMA1CH2 corresponds to T1C1
	DMA1_Channel2->CNTR = sizeof(cmask) / sizeof(cmask[0]);
	DMA1_Channel2->MADDR = (uint32_t)cmask;
	DMA1_Channel2->PADDR = (uint32_t)&GPIOC->OUTDR; // This is the output register for out buffer.
	DMA1_Channel2->CFGR =
		DMA_CFGR1_DIR |                      // MEM2PERIPHERAL
		DMA_CFGR1_PL |                       // High priority.
		0 |                                  // 8-bit memory
		0 |                                  // 8-bit peripheral
		DMA_CFGR1_MINC |                     // Increase memory.
		DMA_CFGR1_CIRC |                     // Circular mode.
		0 |                                  // Half-trigger
		0 |                                  // Whole-trigger
		DMA_CFGR1_EN;                        // Enable
	DMA1_Channel2->CFGR |= DMA_CFGR1_EN;

	// DMA1CH3 corresponds to T1C2
	DMA1_Channel3->CNTR = sizeof(dmask) / sizeof(dmask[0]);
	DMA1_Channel3->MADDR = (uint32_t)dmask;
	DMA1_Channel3->PADDR = (uint32_t)&GPIOD->OUTDR; // This is the output register for out buffer.
	DMA1_Channel3->CFGR =
		DMA_CFGR1_DIR |                      // MEM2PERIPHERAL
		DMA_CFGR1_PL |                       // High priority.
		0 |                                  // 8-bit memory
		0 |                                  // 8-bit peripheral
		DMA_CFGR1_MINC |                     // Increase memory.
		DMA_CFGR1_CIRC |                     // Circular mode.
		0 |                                  // Half-trigger
		0 |                                  // Whole-trigger
		DMA_CFGR1_EN;                        // Enable
	DMA1_Channel3->CFGR |= DMA_CFGR1_EN;


	// NOTE: You can also hook up DMA1 Channel 3 to T1C2,
	// if you want to output to multiple IO ports at
	// at the same time.  Just be aware you have to offset
	// the time they read at by at least 1/8Mth of a second.

	// Setup Timer1.
	RCC->APB2PRSTR = RCC_APB2Periph_TIM1;    // Reset Timer
	RCC->APB2PRSTR = 0;

	// Timer 1 setup.
	TIM1->PSC = 0x0000;                      // Prescaler
	TIM1->ATRLR = 23;                        // Auto Reload - sets period (48MHz/this)
	TIM1->SWEVGR = TIM1_SWEVGR_UG | TIM1_SWEVGR_TG;          // Reload immediately + Trigger DMA
	TIM1->CCER = TIM1_CCER_CC1E | TIM1_CCER_CC1P | TIM1_CCER_CC2E | TIM1_CCER_CC2P;        // Enable CH1+2 output, positive pol
	TIM1->CHCTLR1 = TIM1_CHCTLR1_OC1M_2 | TIM1_CHCTLR1_OC1M_1 | TIM1_CHCTLR1_OC2M_2 | TIM1_CHCTLR1_OC2M_1; // CH1+2 Mode is output, PWM1 (CC1S = 00, OC1M = 110)
	TIM1->CH1CVR = 1;                        // Set the Capture Compare Register value to 50% initially
	TIM1->CH2CVR = 13;                        // Set the Capture Compare Register value to 50% initially
	TIM1->BDTR = TIM1_BDTR_MOE;                    // Enable TIM1 outputs
	TIM1->CTLR1 = TIM1_CTLR1_CEN;                   // Enable TIM1
	TIM1->DMAINTENR = TIM1_DMAINTENR_UDE | TIM1_DMAINTENR_CC1DE | TIM1_DMAINTENR_CC2DE;   // Trigger DMA on TC match 1 (DMA Ch2) and TC match 2 (DMA Ch3)

	uint32_t UpdateTimeAt = SysTick->CNT + Ticks_from_Ms( 10 );
	int phase = 0;

	// Wild purple.
	//SetIntensity( 0, 200 ); 	SetIntensity( 5, 200 ); 	UpdateDMAMap();
	//while(1);



	while(1)
	{
//	SetIntensity( 0, 400 ); // 400mA
//	SetIntensity( 1, 410 ); // 400mA
//	SetIntensity( 2, 400 ); // 400mA
//	SetIntensity( 3, 400 ); // 400mA
//	SetIntensity( 4, 400 ); // 400mA
//	SetIntensity( 5, 355 ); // 400mA
//	SetIntensity( 6, 390 ); // 400mA
//	SetIntensity( 7, 325 ); // 400mA
//	SetIntensity( 8, 338 ); // 400mA
//	SetIntensity( 9, 390 ); // 400mA
	UpdateDMAMap();
Delay_Ms(500);
#if 0
		if( TimeElapsed32( SysTick->CNT, UpdateTimeAt ) >= 0 )
		{
			phase++;

			int ledOrder[LEDS] = { 5, 7, 8, /*9,*/ 6, 4, 3, 2, 1, 0 };

			for( int led = 0; led < LEDS; led++ )
			{
				unsigned led_disp = 80000;
				unsigned rv = (phase * 300)+led*led_disp;
				rv = rv % (led_disp*LEDS);
				int p = GammaRamp( led, rv ); 
				SetIntensity( ledOrder[LEDS-led-1], p );
			}

			UpdateDMAMap();
			UpdateTimeAt += Ticks_from_Ms( 10 );
		}
#endif
/*
		GPIOC->OUTDR = LEDMASK;
		GPIOD->OUTDR = (LEDMASK>>8)<<2;
		ADD_N_NOPS( 15 );
		GPIOC->OUTDR = 0x00;
		GPIOD->OUTDR = 0b0000;
		ADD_N_NOPS( 300 );
*/
	}
}

