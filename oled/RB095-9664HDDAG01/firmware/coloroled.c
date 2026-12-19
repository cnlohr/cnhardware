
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
	// Delay_Us( 1 )
const uint8_t ssd1331_init_array[] = {
	0xae,
	0xa0, 0x72,
	0xa1, 0x00,
	0xa2, 0x00,
	0xa8, 63,    // Normally 63
	0xad, 0x8e,
	0xb0, 0x0b,
	0xb1, 0x31,
	0xb3, 0xf0,
	0x8a, 100,
	0x8b, 100,
	0x8c, 100,
	0xbb, 0x3a,
	0xbe, 0x3e,
	0x87, 0x0f,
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


void PlotAt( int x, int y, int color )
{
	static int lastx, lasty;

	static uint8_t rcmd0[] = { 0x75, 0x00 /*Y Coordinate */, 0x00, 0x15, 0x00 /* X coordinate */, 0x00, };
	rcmd0[1] = lasty;
	rcmd0[4] = lastx;
	OLEDSend( rcmd0, sizeof( rcmd0 ) / sizeof( rcmd0[0] ));

	uint8_t mybuffer[2] = { };
	mybuffer[0] = 0;
	mybuffer[1] = 0;
	OLEDFramebuffer( mybuffer, 2 );

	rcmd0[1] = lasty+1;
	rcmd0[4] = lastx;
	OLEDSend( rcmd0, sizeof( rcmd0 ) / sizeof( rcmd0[0] ));
	OLEDFramebuffer( mybuffer, 2 );


	static uint8_t rcmd[] = {
		0xa1, 0x00 /*1*/,
		0xa2, 0x10 /*3 (Y)*/,
		0x75, 0x00 /*5*/, 0x00,
		0x15, 0x00 /*8*/, 0x00,
	};
	rcmd[5] = y;
	rcmd[8] = x;
	rcmd[1] = y;//((frame>>8)&0x3f);
	rcmd[3] = y;//((frame>>8)&0x3f);
	OLEDSend( rcmd, sizeof( rcmd ) / sizeof( rcmd[0] ));

	mybuffer[0] = color;
	mybuffer[1] = color;
	OLEDFramebuffer( mybuffer, 2 );

	rcmd[5] = y+1;
	OLEDSend( rcmd, sizeof( rcmd ) / sizeof( rcmd[0] ));

	mybuffer[0] = color;
	mybuffer[1] = color;
	OLEDFramebuffer( mybuffer, 2 );

	lastx = x;
	lasty = y;
}

uint8_t rainbow( unsigned v )
{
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

	for( int i = 0; i < sizeof( framebuffer ) / sizeof( framebuffer[0] ); i++ )
	{
		// brrrrrggg
		framebuffer[i] =  0;//(i % 97 == 0) ? (1<<(i&0x7)) : 0;
	}
	OLEDFramebuffer( framebuffer, sizeof( framebuffer ) / sizeof( framebuffer[0] ));


	int frame = 0;

/* Leave framebuffer mode */

#if 1
	static uint8_t rcmd_a[] = {
		0xa8, 1 // MUX ratio = 1
	};
	OLEDSend( rcmd_a, sizeof( rcmd_a ) / sizeof( rcmd_a[0] ));
#endif



	int a = 0;
	int b = 15<<16;

	int aPrime = 0;
	int bPrime = 15<<16;

	while(1)
	{

		int lastb = b;
		int lastbPrime = bPrime;

		// 1>>5 = 0.031250 -> 3.1415926*2.0 / 0.031250 = 201.06176
		// Instead I want to target 6*32 or 96*2 edges... well 95*2. -> (b>>5)+(b>>9)-(b>>13)
		// What about 10*32?
		a = a + ((b>>5)+(b>>12));
		b = b - ((a>>5)+(a>>12));

		aPrime = aPrime + ((bPrime>>8));
		bPrime = bPrime - ((aPrime>>8));

		int sPrime = (aPrime)>>16;
		int cPrime = (bPrime+lastbPrime)>>17;

		int s = (a)>>17;
		int c = (b+last)>>17;

		int x = 48 + s+sPrime;
		int y = 32 + c+cPrime;

		PlotAt( x, y, rainbow((frame*30000)>>16) );
		frame++;
		Delay_Us(50);
	}
}

