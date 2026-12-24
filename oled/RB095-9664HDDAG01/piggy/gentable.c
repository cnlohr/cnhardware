
#include <stdint.h>
#include <stdio.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

FILE * fo;

void PrintFile( const char * fname )
{
	int w, h, n;
	unsigned char *data = stbi_load( fname, &w, &h, &n, 4);
	int j;
	fprintf( fo, "\t{ " );
	for( j = 0; j < w*h; j++ )
	{
		uint8_t r = data[j*4+0] >> 3;
		uint8_t g = data[j*4+1] >> 2;
		uint8_t b = data[j*4+2] >> 3;
		uint8_t a = data[j*4+3];
		uint16_t val = (r<<11)|(g<<5)|b;
		if( a < 128 ) val = 0xaaaa; // Transparent color
		fprintf( fo, "0x%04x,%s", val, ((j&0x7)==7)?"\n\t  ":" " );
	}
	fprintf( fo, "}\n" );
	stbi_image_free( data );
}

int main()
{
	fo = fopen( "piggy.h", "w" );
	fprintf( fo, "#pragma once\n" );
	fprintf( fo, "#include <stdint.h>\n" );
	fprintf( fo, "const uint16_t pig[4][64*64] = { \n" );
	for( int i = 0; i < 4; i++ )
	{
		char fname[128];
		sprintf( fname, "pig%d.png", i );
		PrintFile( fname );
		fprintf( fo, "," );
	}
	fprintf( fo, "};\n" );
	fprintf( fo, "const uint16_t heart[64*64] = \n " );
	PrintFile( "heart.png" );
	fprintf( fo, ";\n" );
	return 0;
}
