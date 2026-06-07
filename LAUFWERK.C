#include <stdio.h>
#include <sys_gem2.h>
#include <string.h>

#include "global.h"
#include "laufwerk.h"
#include "sektor.h"

/*-----------------------------------------------------------------------*/
/* Global variable                                                       */

FATFS fs;

struct Bootsector BootS;
BPB myBPB;

/*-----------------------------------------------------------------------*/

extern long Adr1, Adr2, Adr3, Adr4;

/*-----------------------------------------------------------------*/

void Adr2_Adr3_with_int ( unsigned int data )
{
	unsigned char hilfs;

	hilfs = (	unsigned char ) (data & 0x00ff);
  outb ( hilfs, Adr2 );
	hilfs = (	unsigned char ) ((data & 0xff00) >> 8 );
  outb ( hilfs, Adr3 );
}


/*-----------------------------------------------------------------*/
/* Schreibe "or al, 20h"	in Adr4                                  */

void Adr4_with_0x20 ( unsigned char data )
{
  unsigned char hilfs;

	hilfs = data | 0x20;
  outb ( hilfs, Adr4 );
}

/*-----------------------------------------------------------------*/

void Adr4_and_1 ( void )
{
	unsigned char hilfs;
	
	hilfs = inb(Adr4);
	hilfs &= 0x01;
	outb ( hilfs, Adr4 );
}


/*-----------------------------------------------------------------*/
/* Teste den Schreibschutz                                         */
/* Return: 1 = Schreibschutz vorhanden                             */
/*         0 = Kein Schreibschutz vorhanden                        */

int WriteProtect ( void )
{
	unsigned char data, hilfs, hilfs1;

	outb ( 0, Adr2 );
	outb ( 0, Adr3 );
	outb ( 0x20, Adr4 );

	data = inb ( Adr1 );								/* Read data									*/

	hilfs = 255 - data;
	outb ( hilfs, Adr1 );

	hilfs1 = inb ( Adr1 );

	outb ( data, Adr1 );						/* Restore old data */

	if ( hilfs1 == ( 255 - data  ) )
		return 0;

	return 1;
}

/*-----------------------------------------------------------------*/
/* Testet den Status des Laufwerkes																 */
/* Return: E_OK = Laufwerk OK                                      */
/*         EERROR = Fehler                                          */

int TestStatus ( void )
{
	unsigned char data;

	data = inb ( Adr4 );

	if ( (data & 0x10) == 0 )
		return E_OK;

	return EERROR;
}

/*-----------------------------------------------------------------------*/

FRESULT BildBPB ( void )
{
	int i;
	unsigned char buffer[25];
	FRESULT stat;

	stat = f_mount ( &fs, "", 1 );

	SetzeSektor ( 0 );
 
	Adr2_Adr3_with_int ( 0x0b );						/* 0x0b = 11						  */

	for ( i = 0; i <= 24; i++)
		buffer[i] = inb ( Adr1 );

	BootS.BPS 	= (buffer[1] << 8 ) | buffer[0];
	BootS.SPC   = buffer[2];
	BootS.RES   = (buffer[4] << 8 ) | buffer[3];
	BootS.FAT   = buffer[5];
	BootS.NDIRS = (buffer[7] << 8 ) | buffer[6];
	BootS.SEC   = (buffer[9] << 8 ) | buffer[8];
	BootS.MEDIA = buffer[10];
	BootS.SPF   = (buffer[12] << 8 ) | buffer[11];
	BootS.SPT   = buffer[13];
	BootS.SIDE   = (buffer[15] << 8 ) | buffer[14];
	BootS.HIDE   = (buffer[17] << 8 ) | buffer[16];

	myBPB.recsiz = BootS.BPS;
	myBPB.clsiz = BootS.SPC;
	myBPB.clsizb = myBPB.recsiz * myBPB.clsiz;
	myBPB.rdlen = (BootS.NDIRS * 32) / myBPB.recsiz;
	myBPB.fsiz = BootS.SPF;
	myBPB.fatrec = BootS.RES + (BootS.FAT-1) * BootS.SPF;
	myBPB.datrec = myBPB.fatrec + BootS.SPF + myBPB.rdlen;
	myBPB.numcl = (BootS.SEC - myBPB.datrec) / myBPB.clsiz;
	myBPB.bflags = 0;

	return stat;
}
