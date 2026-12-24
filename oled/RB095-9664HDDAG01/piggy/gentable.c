
#include <stdint.h>
#include <stdio.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

int main()
{
	FILE * fo = fopen( "piggy.h", "w" );
	fprintf( fo, "#pragma once\n" );
	fprintf( fo, "#include <stdint.h>\n" );
	fprintf( fo, "uint16_t pig[4][64*64] = { \n" );
	for( int i = 0; i < 4; i++ )
	{
		char fname[128];
		sprintf( fname, "pig%d.png", i );
		int w, h, n;
		unsigned char *data = stbi_load( fname, &w, &h, &n, 4);
		int j;
		fprintf( fo, "\t{ " );
		for( j = 0; j < w*h; j++ )
			fprintf( fo, "0x%04x, ", data[j] );
		fprintf( fo, "}," );
		stbi_image_free( data );
	}
	fprintf( fo, "};\n" );
	return 0;
}
