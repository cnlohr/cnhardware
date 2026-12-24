
#include "ch32fun.h"
#include <stdio.h>
#include "piggy.h"

#include "iSLER.h"

#define PHY_MODE       PHY_1M
#define ACCESS_ADDRESS 0xa5c73a5a // Picked randomly but does follow the rules.
int currentChannel = 7;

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
	0xa0, 0x72 ^ 0x12, // rotate image 180
	0xa1, 0x00,
	0xa2, 0x00,
	0xa8, 63,    // Normally 63
	0xad, 0x8e,
	0xb0, 0x0b,
	0xb1, 0x11, // Standard timing is 0x31 - we are reducing the precharge
	0xb3, 0xf0,
	0x8a, 100, // was 100 Set Second Pre-charge Speed
	0x8b, 100, // was 100 Set Second Pre-charge Speed
	0x8c, 100, // was 100 Set Second Pre-charge Speed
	0xbb, 0x3a, // Controls phase 2. (Was 3a) (no visible difference)
	0xbe, 0x3e,
	0x87, 0x00, // Was 0x0f  (00 dimmer than 0x0f)
	0x2e, // Deactivate scrolling
	0x81, 150, // Contrast (???)
	0x82, 150,
	0x83, 150,
	0xa4, // Normal display

//	0xa0, 0x32, // Lots of config -> Horizontal Increment, invert column. Scan + Color Format.

	// Not useful
	//0xab, // Configure dim mode setting
	//0xff, 0, 0, 0 ,31,

	0xaf
};

uint16_t framebuffer[96*64];

int last = 0;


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
		SSD1331_PORT->OUTDR = v >> 8;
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


uint8_t rainbow( unsigned v )
{
	unsigned rhue = (v&0xff);
	if( rhue < 43 ) return 0x01;
	if( rhue < 85 ) return 0x03;
	if( rhue < 128 ) return 0x02;
	if( rhue < 171 ) return 0x06;
	if( rhue < 231 ) return 0x04;
	else return 0x05;
}

uint8_t adv_data[] = {
	0x02, 0x0c, // header for LL: PDU + frame length
	0x66, 0x55, 0x44, 0x33, 0x22, 0x11, // MAC (reversed)
	0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa,
	0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, }; // Payload

void SetupRadio()
{
	//memcpy( &adv_data[2], ROM_CFG_MAC_ADDR, 6 );
	iSLERInit(LL_TX_POWER_0_DBM);
	iSLERRX(ACCESS_ADDRESS, currentChannel, PHY_MODE);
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
		framebuffer[i] = 0x0000;//(i % 97 == 0) ? (1<<(i&0x7)) : 0;
	}
	OLEDFramebuffer( framebuffer, sizeof( framebuffer ) / sizeof( framebuffer[0] ));

	// Significantly reduce GS1..GS63 timings.
	// This speeds up the display a ton.
	// Shrinking these numbers speeds up the display
	// but decreases brightness.
#if 0
	static uint8_t gsconfig[64];
	gsconfig[0] = 0xb8;
	int i;
	for( i = 1; i < 64; i++ )
		gsconfig[i] = (i>4)?7:0;
	OLEDSend( gsconfig, sizeof( gsconfig ) / sizeof( gsconfig[0] ));


	// Enable single-row mode.
	static uint8_t rcmd_a[] = {
		0xa8, 1, // MUX ratio = 1
		0x75, 0, 0, // Only update line 0.
	};
	OLEDSend( rcmd_a, sizeof( rcmd_a ) / sizeof( rcmd_a[0] ));
#endif
	unsigned frame = 0;
	static unsigned heartTimeX[32] = { 
		-15, 48, 37, 22, 38, 10, 23, 43, -8, 29, 14, -1, 42, 30, 24,
		8, 43, 14, 37, -10, 20, 19, 9, 45, 13, -4, 35, 1, 15, 18,
	 };
	static unsigned heartTime[32] = {
 100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,
 100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,
 };
	unsigned heartTimePlace = 0;
	uint32_t clksper = Ticks_from_Ms( 50 );
	uint32_t next = SysTick->CNT;

	SetupRadio();

	while(1)
	{
		int x, y;

		memset( framebuffer, 0, sizeof( framebuffer ) );
		const uint16_t * piggyimg = pig[(frame>>2)&3];
		for( y = 0; y < 64; y++ )
		for( x = 0; x < 64; x++ )
		{
			int xo = x+16;
			int yo = y;
			uint16_t px = *(piggyimg++);
			if( px == 0xaaaa ) continue;
			framebuffer[xo+yo*96] = px;
		}

		for( int h = 0; h < 32; h++ )
		{
			int ht = heartTime[h]++;
			const uint16_t * heartimg = heart;
			for( y = 0; y < 64; y++ )
			for( x = 0; x < 64; x++ )
			{
				int xo = x+heartTimeX[h];
				int yo = 44+y-ht;
				uint16_t px = *(heartimg++);
				if( px == 0xaaaa ) continue;
				if( yo < 0 || yo > 63 || xo < 0 || xo > 95 ) continue;
				framebuffer[xo+yo*96] = px;
			}
		}

		OLEDFramebuffer( framebuffer, sizeof( framebuffer ) / sizeof( framebuffer[0] ));

		do
		{
			if( rx_ready )
			{
				uint8_t *frame = (uint8_t*)LLE_BUF;
				//int rssi = iSLERRSSI();
				if( iSLERCRCOK() )
				{
					static int lastpayload;
					uint32_t payload1 = *(uint32_t*)(frame+8);
					uint32_t payload2 = *(uint32_t*)(frame+12);

					if( payload1 != lastpayload && payload1 == ~payload2 )
					{
						heartTime[(heartTimePlace++)&0x1f] = 0;
						lastpayload = payload1;
					}
				}
				iSLERRX(ACCESS_ADDRESS, currentChannel, PHY_MODE);
			}
		} while( TimeElapsed32( SysTick->CNT, next ) < 0 );
		next += clksper;
		poll_input();
		frame++;
	}
}

