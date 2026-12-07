#include "minichlink.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#define DMDATA0_ADDRESS (0xe00000f4)
#define DMDATA1_ADDRESS (0xe00000f8)


struct MiniChlinkFunctions * mcf;

int deviceCount;

void * dev;

// These are OVERLY cautious.
// Can probably speed it up a lot.
int CarefulWrite( uint32_t address, uint32_t value )
{
	MCF.WriteReg32( dev, DMDATA0, address );           // Address.
	MCF.WriteReg32( dev, DMCOMMAND, 0x0023100b );      // Copy data to x11
	MCF.WriteReg32( dev, DMDATA0, value );             // Value.
	MCF.WriteReg32( dev, DMCOMMAND, 0x00231009 );      // Copy data to x9
	MCF.WriteReg32( dev, DMPROGBUF0, 0x9002c184 );     // c.sw x9,0(x11); c.nop;
	MCF.WriteReg32( dev, DMCOMMAND, 0x00240000 ); // Execute.
	uint32_t reg = 0xffffffff;
retry:
	MCF.ReadReg32( dev, DMABSTRACTCS, &reg );
	if( reg & (1<<12) ) goto retry;

	if( reg & 0x700 )
	{
		fprintf( stderr, "Abstractcs error: %d\n", (reg&0x700)>>8 );
		return -5;
	}
	return 0;
}

int CarefulRead( uint32_t address, uint32_t * reg )
{
	MCF.WriteReg32( dev, DMDATA0, address );           // x10 is address.
	MCF.WriteReg32( dev, DMCOMMAND, 0x0023100a );      // 
	MCF.WriteReg32( dev, DMDATA0, DMDATA1_ADDRESS );   // x11 = &DATA1
	MCF.WriteReg32( dev, DMCOMMAND, 0x0023100b );      // Copy data to x11
	MCF.WriteReg32( dev, DMPROGBUF0, 0x4104c184 );     // c.sw x9,0(x11); c.lw x9, 0(x10)
	MCF.WriteReg32( dev, DMPROGBUF1, 0x90029002 );     // c.ebreak
	MCF.WriteReg32( dev, DMCOMMAND, 0x00240000 );      // Execute.
	uint32_t cs = 0xffffffff;
retry:
	MCF.ReadReg32( dev, DMABSTRACTCS, &cs );
	if( cs & (1<<12) ) goto retry;
	if( cs & 0x700 )
	{
		fprintf( stderr, "Abstractcs error: %d\n", (cs&0x700)>>8 );
		return -1;
	}
	MCF.ReadReg32( dev, DMDATA1, reg );
	return 0;
}

int WriteBlob( uint8_t * blob, uint32_t address, int len )
{
	int words = (len+3)/4;
	for( int i = 0; i < words; i++ )
	{
		uint32_t word = (blob[0]) | (blob[1]<<8) | (blob[2]<<16) | (blob[3]<<24);
		CarefulWrite( address, word );
		uint32_t wb = ~word;
		CarefulRead( address, &wb );
		if( word != wb )
		{
			printf( "%08x: %08x // %08x\n", address, word, wb );
			return -5;
		}
		blob += 4;
		address += 4;
	}
	return 0;
}

void SearchForProcessors( int level, uint8_t * inmask, uint8_t * invalue )
{
	uint8_t thisMask[16];
	uint8_t thisValue[16];
	memcpy( thisMask, inmask, 16 );
	memcpy( thisValue, invalue, 16 );

	int lby = level / 8;

	int debug = 0;
	int i;


	if(debug)
	{
		printf( "%2d VALUE: ", level );
		for( i = 0; i <16; i++ ) printf( "%02x", thisValue[i] );
		printf( " %% " );
		for( i = 0; i <16; i++ ) printf( "%02x", thisMask[i] );
	}

	uint32_t reg;
	do
	{
		MCF.ReadReg32( dev, DMDATA1, &reg );
	}
	while( ( reg & 0xff ) != 0xff );

	if( debug )
	{
		printf( " %08x ", reg );
	}

	if( level != 0 && reg & 0x1000000 )
	{
		// None Present
		return;
	}

	if( level == 128 )
	{

		printf( "Found " );
		for( i = 0; i <4; i++ ) printf( "%02x", thisValue[i] );
		printf( " with ID: " );
		for( i = 4; i <16; i++ ) printf( "%02x", thisValue[i] );
		printf ("\n" );
		deviceCount++;
		return;
	}

	thisMask[level/8] |= 1<<(level%8);
	MCF.WriteReg32( dev, DMDATA1, (thisValue[level/8] << 24) | (thisMask[level/8]<<16) | ((level/8)<<8) | 0x01 );
	MCF.FlushLLCommands( dev );
	SearchForProcessors( level + 1, thisMask, thisValue );

	thisValue[level/8] |= 1<<(level%8);
	MCF.WriteReg32( dev, DMDATA1, (thisValue[level/8] << 24) | (thisMask[level/8]<<16) | ((level/8)<<8) | 0x01 );
	MCF.FlushLLCommands( dev );
	SearchForProcessors( level + 1, thisMask, thisValue );

	thisMask[level/8] &= ~(1<<(level%8));
	thisValue[level/8] &= ~(1<<(level%8));
	MCF.WriteReg32( dev, DMDATA1, (thisValue[level/8] << 24) | (thisMask[level/8]<<16) | ((level/8)<<8) | 0x01 );
	MCF.FlushLLCommands( dev );

	// Clear out before going back a level.
	//MCF.WriteReg32( dev, DMDATA1, (invalue[lby] << 24) | (inmask[lby]<<16) | (lby<<8) | 0x01 );
	//MCF.FlushLLCommands( dev );
}

int main()
{
	const init_hints_t h = { 0 };

	dev = MiniCHLinkInitAsDLL( &mcf, &h );

	if( !dev )
	{
		fprintf( stderr, "Error: can't init minichlink as a DLL\n" );
		return -5;
	}

	//mcf->SetupInterface(dev);
	//mcf->ResetInterface(dev);

	// Force SWDIO mode (only works on ch570funprog)
	mcf->VendorCommand( dev, "d3" );

	int i;
	for( i = 0; i < 10; i++ )
	{
		MCF.WriteReg32( dev, DMSHDWCFGR, 0x5aa50000 | (1<<10) ); // Shadow Config Reg
		MCF.WriteReg32( dev, DMCFGR, 0x5aa50000 | (1<<10) ); // CFGR (1<<10 == Allow output from slave)
		MCF.FlushLLCommands( dev );
		MCF.WriteReg32( dev, DMCONTROL, 0x80000001 ); // Make the debug module work properly.
		MCF.FlushLLCommands( dev );
	}

	// Read back chip status.  This is really basic.
	uint32_t reg = 0;
	int r = MCF.ReadReg32( dev, DMSTATUS, &reg );
	if( r || ( reg & 0xfffcffff ) != 0x004c0382 )
	{
		fprintf( stderr, "WARNING: Chip Status in invalid state: %d - %08x\n", r, reg );
	}

	// Release
	MCF.WriteReg32( dev, DMCONTROL, 0x00000001 );

	// Wipe out any abstractcs errors
	MCF.WriteReg32( dev, DMABSTRACTCS, 0x00000700 );

	//CarefulWrite( 0x20000000, 0x1234AAAA );
	//CarefulRead( 0x20000000, &reg );
	//printf( "Value Back: %08x\n", reg );

	// First Load Firmware.
	{
		FILE * firmware = fopen( "idfirmware/idfirmware.bin", "rb" );
		if( !firmware )
		{
			fprintf( stderr, "Error: Can't open firmware blob\n" );
			exit( -5 );
		}
		fseek( firmware, 0, SEEK_END );
		int len = ftell( firmware );
		fseek( firmware, 0, SEEK_SET );
		uint8_t blob[len];
		if( fread( blob, len, 1, firmware ) != 1 )
		{
			fprintf( stderr, "Error: Can't read firmware blob\n" );
			exit( -5 );
		}
		fclose( firmware );
		if( WriteBlob( blob, 0x20000000, len ) )
		{
			fprintf( stderr, "Error with blob write\n" );
		}
	}

	printf( "Firmware written to RAM\n" );

	MCF.WriteReg32( dev, DMDATA0, 0x20000000 ); // DPC set to beginning of RAM.
	MCF.WriteReg32( dev, DMCOMMAND, 0x002307b1 ); // Set DPC.

	MCF.WriteReg32( dev, DMDATA0, 0x00000003 ); // No issues just go.
	MCF.WriteReg32( dev, DMCOMMAND, 0x002307b0 ); // Set DCSR.

	MCF.WriteReg32( dev, DMCONTROL, 0x40000001 ); // Resume
	MCF.WriteReg32( dev, DMCONTROL, 0x40000001 ); // Resume
	MCF.FlushLLCommands( dev );

	MCF.ReadReg32( dev, DMABSTRACTCS, &reg );
	if( reg & 0x700 )
	{
		fprintf( stderr, "Abstractcs error: %d\n", (reg&0x700)>>8 );
		return -5;
	}

	uint8_t mask[16] = { 0x00, 0x00, 0x00, /*...*/ };
	uint8_t value[16] = { 0 };
	SearchForProcessors( 0, mask, value );

	printf( "Found %d processors\n", deviceCount );
}

