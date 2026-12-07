/* Small example showing how to use the SWIO programming pin to 
   do printf through the debug interface */

#include "ch32fun.h"
#include <stdio.h>

int main()
{
	//SystemInit();


	uint8_t checkmask[16] = { 0 };
	uint8_t checkmatch[16] = { 0 };
	uint8_t esig[16] = { 0 };

	memcpy( esig, (void*)INFO_BASE, 4 );
	memcpy( esig+4, (void*)&ESIG->UNIID1, 12 );

	while(1)
	{
		uint32_t dmd1 = *DMDATA1;
		int op = dmd1 & 0xff;
		if( op && op != 0xff )
		{
			uint8_t byteplace = (dmd1 >> 8) & 0xff;
			uint8_t value = (dmd1 >> 16) & 0xff;
			uint8_t hi = (dmd1 >> 24) & 0xff;
			switch( op )
			{
			case 0:
				// No op.
				break;
			case 1:
				checkmask[byteplace] = value;
				checkmatch[byteplace] = hi;
				break;
			case 2:
				break;
			}

			int match = 1;
			int i;
			for( i = 0; i < 16; i++ )
			{
				if( (esig[i] & checkmask[i]) != (checkmatch[i] & checkmask[i]) )
				{
					match = 0;
				}
			}
			*DMDATA1 = match ? 0xf0ffffff : 0xf1ffffff;
		}
	}
}

