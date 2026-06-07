/*-----------------------------------------------------------------*/
#include <stdio.h>

void ausgabe0 (unsigned char *ausgabe, int len )
{
	int i,k;
	FILE *hndl;
	
	k = 0x0b;
	hndl = fopen ( "c:\\CLIPBRD\\ausgabe0.txt", "wb" );
	if ( hndl != NULL )
	{
		for (i = 0; i < len; i++)
		{
			fprintf ( hndl, "%04i: %02x, %c\r\n", k, (int) *ausgabe, *ausgabe);
			ausgabe++;
			k ++;
		}
		fclose ( hndl );
	}
}

void ausgabe1 (unsigned char *ausgabe, int len )
{
	int i;
	FILE *hndl;
	
	hndl = fopen ( "c:\\CLIPBRD\\ausgabe1.txt", "wb" );
	if ( hndl != NULL )
	{
		for (i = 0; i < len; i++)
		{
			fprintf ( hndl, "%03i: %02x, %c\r\n", i, (int) *ausgabe, *ausgabe);
			ausgabe++;
		}
		fclose ( hndl );
	}
}

void ausgabe2 (unsigned char *ausgabe, int len )
{
	int i;
	FILE *hndl;
	
	hndl = fopen ( "c:\\CLIPBRD\\ausgabe2.txt", "wb" );
	if ( hndl != NULL )
	{
		for (i = 0; i < len; i++)
		{
			fprintf ( hndl, "%03i: %02x, %c\r\n", i, (int) *ausgabe, *ausgabe);
			ausgabe++;
		}
		fclose ( hndl );
	}
}
