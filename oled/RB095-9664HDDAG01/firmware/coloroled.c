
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

#define SSDELAY Delay_Us( 1 )
const uint8_t ssd1331_init_array[] = {
	0xae,
	0xa0, 0x72,
	0xa1, 0x00,
	0xa2, 0x00,
	0xa8, 63,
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
	0xaf
};

uint16_t framebuffer[96*64];

int last = 0;
void handle_debug_input( int numbytes, uint8_t * data )
{
	last = data[0];
}

void OLEDSend( int dc, const uint8_t * buffer, unsigned blen )
{
	funDigitalWrite( SSD1331_DC, dc ); // 0 Command mode, 1 Data mode (D/C#)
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


void OLEDFramebuffer( const uint16_t * buffer, unsigned blen )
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
		funDigitalWrite( SSD1331_E, 1 );
		SSDELAY;
		SSD1331_PORT->OUTDR = v>>8;
		SSDELAY;
		funDigitalWrite( SSD1331_E, 0 );
		SSDELAY;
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
	OLEDSend( 0, ssd1331_init_array, sizeof( ssd1331_init_array ) );

	for( int i = 0; i < sizeof( framebuffer )/2; i++ )
	{
		// brrrrrggg
		framebuffer[i] = 0x0200;
	}
	OLEDFramebuffer( framebuffer, sizeof( framebuffer )/2 );

#if 0
	funDigitalWrite( SSD1331_DC, 0 ); // C/D mode
	funDigitalWrite( SSD1331_WR, 0 );
	funDigitalWrite( SSD1331_E, 1 );
	funDigitalWrite( SSD1331_CS, 0 ); // Start transaction

	SSD1331_PORT->OUTDR = 0x00;
	SSDELAY;
	funDigitalWrite( SSD1331_E, 0 );
	SSDELAY;

	funDigitalWrite( SSD1331_WR, 1 );
	SSDELAY;
	SSD1331_PORT->CFGLR = 0x88888888; // Data bus GPIO_CNF_IN_PUPD = 8
	SSD1331_PORT->OUTDR = 0xaa;
	for( int i= 0; i < 10; i++ )
	{
		SSDELAY;
		funDigitalWrite( SSD1331_E, 0 );
		SSDELAY;
		printf( "%02x\n", SSD1331_PORT->INDR&0xff );
		funDigitalWrite( SSD1331_E, 1 );
	}
	funDigitalWrite( SSD1331_CS, 1 );
	funDigitalWrite( SSD1331_E, 1 );
#endif

	while(1)
	{
		
	}
}

