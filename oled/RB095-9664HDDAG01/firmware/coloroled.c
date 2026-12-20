
#include "ch32fun.h"
#include <stdio.h>

// For parallel-mode SSD1331

#define SSD1331_RST    PB8
#define SSD1331_BS1    PC14
#define SSD1331_BS2    PC15
#define SSD1331_E      PC6
#define SSD1331_WR     PC7
#define SSD1331_DC     PC8
#define SSD1331_CS     PC9
#define SSD1331_PORT   GPIOA

#define SSDELAY

const uint8_t ssd1331_init_array[] = {
	0xae,
	0xa0, 0x72,
	0xa1, 0x00,
	0xa2, 0x00,
	0xa8, 63,    // Normally 63
	0xad, 0x8e,
	0xb0, 0x0b,
	0xb1, 0x31, // Phase 2, Phase 1 period in DCLK. (was 0x31)
	0xb3, 0xf0,
	0x8a, 100,
	0x8b, 100,
	0x8c, 100,
	0xbb, 0x3a,
	0xbe, 0x3e,
	0x87, 0xff, // Was 0x0f
	0x2e,
	0x81, 150,
	0x82, 150,
	0x83, 150,
	0xa4,
	0xa0, 0x32,
	0xaf
};

uint8_t framebuffer[96*64];

int last = 0;
void handle_debug_input( int numbytes, uint8_t * data )
{
	last = data[0];
}

void OLEDSend( const uint8_t * buffer, unsigned blen )
{
	funDigitalWrite( SSD1331_DC, 0 ); // 0 Command mode, 1 Data mode (D/C#)
	SSDELAY;
	funDigitalWrite( SSD1331_WR, 0 );  // 0 Write, 1 Read
	SSDELAY;
	funDigitalWrite( SSD1331_CS, 0 );
	SSDELAY;

	while( blen-- )
	{
		SSDELAY;
		funDigitalWrite( SSD1331_E, 1 );
		SSDELAY;
		SSD1331_PORT->OUTDR = *(buffer++);
		SSDELAY;
		funDigitalWrite( SSD1331_E, 0 );
	}

	SSDELAY;
	funDigitalWrite( SSD1331_WR, 1 );
	SSDELAY;
	funDigitalWrite( SSD1331_CS, 1 );
}


void OLEDFramebuffer( const uint8_t * buffer, unsigned blen )
{
	funDigitalWrite( SSD1331_DC, 1 ); // 0 Command mode, 1 Data mode (D/C#)
	SSDELAY;
	funDigitalWrite( SSD1331_WR, 0 );  // 0 Write, 1 Read
	SSDELAY;
	funDigitalWrite( SSD1331_CS, 0 );
	SSDELAY;

	while( blen-- )
	{
		uint16_t v =  *(buffer++);
		SSDELAY;
/*
		funDigitalWrite( SSD1331_E, 1 );
		SSDELAY;
		SSD1331_PORT->OUTDR = v>>8;
		SSDELAY;
		funDigitalWrite( SSD1331_E, 0 );
		SSDELAY;
*/
		funDigitalWrite( SSD1331_E, 1 );
		SSDELAY;
		SSD1331_PORT->OUTDR = v & 0xff;
		SSDELAY;
		funDigitalWrite( SSD1331_E, 0 );
	}

	SSDELAY;
	funDigitalWrite( SSD1331_WR, 1 );
	SSDELAY;
	funDigitalWrite( SSD1331_CS, 1 );
}


int lastx, lasty;

void PlotAt( int x, int y, int color )
{
	color = ((color&1)?0xe0:0x00) | ((color&2)?0x1c:0) | ((color&4)?0x03:0);


	#define CLOCKDATA( x ) \
		funDigitalWrite( SSD1331_E, 1 ); \
		ADD_N_NOPS(1); \
		SSD1331_PORT->OUTDR = (x); \
		ADD_N_NOPS(1); \
		funDigitalWrite( SSD1331_E, 0 );

	funDigitalWrite( SSD1331_DC, 0 ); // 0 Command mode, 1 Data mode (D/C#)
	funDigitalWrite( SSD1331_WR, 0 );  // 0 Write, 1 Read
	funDigitalWrite( SSD1331_CS, 0 );

	#define VERTDUB 1
	//#define VERTDUB 1

	for( int offset = 0; offset < VERTDUB; offset++ )
	{
		// Zero out both line and bit
		funDigitalWrite( SSD1331_DC, 0 ); // 0 Command mode, 1 Data mode (D/C#)
		CLOCKDATA( 0x75 );
		CLOCKDATA( lasty+offset );
		CLOCKDATA( 0 );
		CLOCKDATA( 0x15 );
		CLOCKDATA( lastx );
		CLOCKDATA( 0 );
		funDigitalWrite( SSD1331_DC, 1 ); // 0 Command mode, 1 Data mode (D/C#)
		CLOCKDATA( 0 );
	}
	funDigitalWrite( SSD1331_CS, 1 );

	// Update the new location and prepare for write.
	funDigitalWrite( SSD1331_DC, 0 );
	funDigitalWrite( SSD1331_CS, 0 );
	CLOCKDATA( 0xa1 );
	CLOCKDATA( y );
	CLOCKDATA( 0xa2 );
	CLOCKDATA( y );

	for( int offset = 0; offset < VERTDUB; offset++ )
	{
		funDigitalWrite( SSD1331_DC, 0 );
		CLOCKDATA( 0x75 );
		CLOCKDATA( y + offset );
		CLOCKDATA( 0 );
		CLOCKDATA( 0x15 );
		CLOCKDATA( x );
		CLOCKDATA( 0 );
		funDigitalWrite( SSD1331_DC, 1 );
		CLOCKDATA( color );
	}
	funDigitalWrite( SSD1331_CS, 1 );
	lastx = x;
	lasty = y;
}

// X, Y are in 1/256ths of a pixel.
void PlotAtSubpixel( int xd256, int yd256, int color )
{
	static int residualX, residualY;

	residualX += xd256;
	int x3 = residualX;
	int x = residualX>>8;
	residualX -= x<<8;

	residualY += yd256;
	int y = residualY>>8;
	residualY -= y<<8;

	// y is now sub-selected.
	int colorF = 0;
	int colorS = 0;

	int x3d = x3 & 0xff;

	if( y >= 0 && y < 64 && x >= 0 && x < 91 )
	{
		if( x3d < 85 )
		{
			// RGB in base cell
			colorF = color;
		}
		else if( x3d < 171 )
		{
			// GB in first cell, R in second
			colorF = color & 6;
			colorS = color & 1;
		}
		else
		{
			// B in first cell RG in second.
			colorF = color & 4;
			colorS = color & 3;
		}
	}

	colorF = ((colorF&1)?0xe0:0x00) | ((colorF&2)?0x1c:0) | ((colorF&4)?0x03:0);
	colorS = ((colorS&1)?0xe0:0x00) | ((colorS&2)?0x1c:0) | ((colorS&4)?0x03:0);

	#define CLOCKDATA( VAL ) \
		funDigitalWrite( SSD1331_E, 1 ); \
		ADD_N_NOPS(0); \
		SSD1331_PORT->OUTDR = (VAL); \
		ADD_N_NOPS(0); \
		funDigitalWrite( SSD1331_E, 0 );

	funDigitalWrite( SSD1331_DC, 0 ); // 0 Command mode, 1 Data mode (D/C#)
	funDigitalWrite( SSD1331_WR, 0 );  // 0 Write, 1 Read
	funDigitalWrite( SSD1331_CS, 0 );

	#define VERTDUB 1
	//#define VERTDUB 1

	for( int offset = 0; offset < VERTDUB; offset++ )
	{
		// Zero out both line and bit
		funDigitalWrite( SSD1331_DC, 0 ); // 0 Command mode, 1 Data mode (D/C#)
		CLOCKDATA( 0x75 );
		CLOCKDATA( lasty+offset );
		CLOCKDATA( 0 );
		CLOCKDATA( 0x15 );
		CLOCKDATA( lastx );
		CLOCKDATA( lastx+1 );
		funDigitalWrite( SSD1331_DC, 1 ); // 0 Command mode, 1 Data mode (D/C#)
		CLOCKDATA( 0 );
		CLOCKDATA( 0 );
	}
	funDigitalWrite( SSD1331_CS, 1 );

	// Update the new location and prepare for write.
	funDigitalWrite( SSD1331_DC, 0 );
	funDigitalWrite( SSD1331_CS, 0 );
	CLOCKDATA( 0xa1 );
	CLOCKDATA( y );
	CLOCKDATA( 0xa2 );
	CLOCKDATA( y );

	for( int offset = 0; offset < VERTDUB; offset++ )
	{
		funDigitalWrite( SSD1331_DC, 0 );
		CLOCKDATA( 0x75 );
		CLOCKDATA( y + offset );
		CLOCKDATA( 0 );
		CLOCKDATA( 0x15 );
		CLOCKDATA( x );
		CLOCKDATA( x+1 );
		funDigitalWrite( SSD1331_DC, 1 );
		CLOCKDATA( colorF );
		CLOCKDATA( colorS );
	}
	funDigitalWrite( SSD1331_CS, 1 );
	lastx = x;
	lasty = y;
}


uint8_t rainbow( unsigned v )
{
	unsigned rhue = (v&0xff);
	if( rhue < 43 ) return 0x01;
	if( rhue < 85 ) return 0x03;
	if( rhue < 128 ) return 0x02;
	if( rhue < 171 ) return 0x06;
	if( rhue < 231 ) return 0x04;
	else return 0x05;
#if 0
	unsigned rhue = (v&0xff)*6;
	int r = 0;
	int g = 0;
	int b = 0;
	if( rhue < 256 )
	{
		r = 255;
		g = 255 - rhue; // Yellow -> Red
	}
	else if( rhue < 512 )
	{
		r = 255;    // Red -> Purple
		b = rhue - 256;
	}
	else if( rhue < 768 )
	{
		b = 255;    // Purple -> Blue
		r = 255 - (rhue - 512);
	}
	else if( rhue < 1024 )
	{
		b = 255;    // Blue -> Cyan
		g = (rhue - 768);
	}
	else if( rhue < 1280 )
	{
		g = 255;    // Cyan -> Green
		b = 255 - (rhue - 1024);
	}
	else
	{
		g = 255;    // Green -> Yellow
		r = (rhue - 1280);
	}

	return ((r>>5) << 5) | (g>>5)<<2 | (b>>6);
#endif
}

int main()
{
	SystemInit();
	funGpioInitAll();

	funPinMode( SSD1331_BS1, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP );
	funPinMode( SSD1331_BS2, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP );
	funPinMode( SSD1331_RST, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP );
	funPinMode( SSD1331_E,   GPIO_Speed_10MHz | GPIO_CNF_OUT_PP );
	funPinMode( SSD1331_WR,  GPIO_Speed_10MHz | GPIO_CNF_OUT_PP );
	funPinMode( SSD1331_DC,  GPIO_Speed_10MHz | GPIO_CNF_OUT_PP );
	funPinMode( SSD1331_CS,  GPIO_Speed_10MHz | GPIO_CNF_OUT_PP );

	// Force push-pull on data bus.
	SSD1331_PORT->CFGLR = 0x11111111; // GPIO_Speed_10MHz | GPIO_CNF_OUT_PP

	// BS3..0 = 0000 for SPI
	// BS1,2 = 11 = 68xx-parallel mode.
	// BS1,2 = 01 = 80xx-parallel mode.
	funDigitalWrite( SSD1331_BS1, 0 ); 
	funDigitalWrite( SSD1331_BS2, 1 ); // Why backwards???
	funDigitalWrite( SSD1331_RST, 0 );

	funDigitalWrite( SSD1331_E, 1 );
	funDigitalWrite( SSD1331_WR, 1 );
	funDigitalWrite( SSD1331_CS, 1 );
	Delay_Ms(10);
	funDigitalWrite( SSD1331_RST, 1 );
	Delay_Ms(10);

	// initialize OLED
	OLEDSend( ssd1331_init_array, sizeof( ssd1331_init_array ) );

	// Zero out framebuffer
	for( int i = 0; i < sizeof( framebuffer ) / sizeof( framebuffer[0] ); i++ )
	{
		// brrrrrggg
		framebuffer[i] =  0;//(i % 97 == 0) ? (1<<(i&0x7)) : 0;
	}
	OLEDFramebuffer( framebuffer, sizeof( framebuffer ) / sizeof( framebuffer[0] ));



	// Significantly reduce GS1..GS63 timings.
	// This speeds up the display a ton.
	// Shrinking these numbers speeds up the display
	// but decreases brightness.
	static uint8_t gsconfig[64];
	gsconfig[0] = 0xb8;
	int i;
	for( i = 1; i < 64; i++ )
		gsconfig[i] = (i>4)?7:0;
	OLEDSend( gsconfig, sizeof( gsconfig ) / sizeof( gsconfig[0] ));

	// Enable single-row mode.
	static uint8_t rcmd_a[] = {
		0xa8, 1 // MUX ratio = 1
	};
	OLEDSend( rcmd_a, sizeof( rcmd_a ) / sizeof( rcmd_a[0] ));

	unsigned frame;

	int a = 0;
	int b = 15<<16;

	int aPrime = 0;
	int bPrime = 15<<16;

	uint32_t clksper = Ticks_from_Us( 25 );
	uint32_t next = SysTick->CNT;

	while(1)
	{
		// Modes:
		//  0: flower
		//  1: scan
		//  2: line
		int mode = 0;
		if( mode == 0 )
		{
			int lastbPrime = bPrime;

			// 1>>5 = 0.031250 -> 3.1415926*2.0 / 0.031250 = 201.06176
			// Instead I want to target 6*32 or 96*2 edges... well 95*2. -> (b>>5)+(b>>9)-(b>>13)
			// What about 10*32?
			a = a + ((b>>5)+(b>>15));
			b = b - ((a>>5)+(a>>15));

			aPrime = aPrime + ((bPrime>>8));
			bPrime = bPrime - ((aPrime>>8));

			int sPrime = (aPrime)>>8;
			int cPrime = (bPrime+lastbPrime)>>9;

			int s = (a)>>9;
			int c = (b)>>9; // Wrong

			int x = (48<<8) + s+sPrime;
			int y = (32<<8) + c+cPrime;

			unsigned rr = frame * 1375521;
			PlotAtSubpixel( x, y, rainbow((frame*733)>>8) );
			frame++;

			clksper = Ticks_from_Us( 23 );
		}
		else if( mode == 1 )
		{
			int x, y;
			clksper = Ticks_from_Us( 23 );
			next = SysTick->CNT;
			for( y = 0; y < 64; y++ )
			for( x = 0; x < 96; x++ )
			{
				PlotAt( x, y, x );
				while( TimeElapsed32( SysTick->CNT, next ) < 0 );
				next += clksper;
			}
		}
		else if( mode == 2 )
		{
			int x, y;
			clksper = Ticks_from_Us( 46 );
			next = SysTick->CNT;

			int dx = 14;
			int dy = 43;
			x = 32*256;
			y = 2*256;
			for( int step = 0; step < 280; step++ )
			{
				PlotAtSubpixel( x, y, 0xff);//rainbow(step) );
				while( TimeElapsed32( SysTick->CNT, next ) < 0 );
				next += clksper;
				x += dx;
				y += dy;
			}

			dx = -47;
			dy = 33;
			x = 80*256;
			y = 10*256;
			for( int step = 0; step < 280; step++ )
			{
				PlotAtSubpixel( x, y, rainbow(step) );
				while( TimeElapsed32( SysTick->CNT, next ) < 0 );
				next += clksper;
				x += dx;
				y += dy;
			}
		}

		while( TimeElapsed32( SysTick->CNT, next ) < 0 );
		next += clksper;
	}
}

