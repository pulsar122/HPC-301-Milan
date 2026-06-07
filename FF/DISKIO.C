/*------------------------------------------------------------------------*/
/* Low level disk I/O module skeleton for FatFs     (C)ChaN, 2016        	*/
/*------------------------------------------------------------------------*/
/* If a working storage control module is available, it should be        	*/
/* attached to the FatFs via a glue function rather than modifying it.   	*/
/* This is an example of glue functions to attach various exsisting      	*/
/* storage control modules to the FatFs module with a defined API.       	*/
/*------------------------------------------------------------------------*/

#include "diskio.h"			/* FatFs lower layer API 													*/
#include "..\laufwerk.h"
#include "..\sektor.h"

/* Definitions of physical drive number for each drive */
#define DEV_RAM		0			/* Example: Map Ramdisk to physical drive 0 			*/
#define DEV_MMC		1			/* Example: Map MMC/SD card to physical drive 1  	*/
#define DEV_USB		2			/* Example: Map USB MSD to physical drive 2 			*/

/*------------------------------------------------------------------------*/
#pragma warn -par


/*------------------------------------------------------------------------*/

static int size_sector;

/*------------------------------------------------------------------------*/

static INT get_size_sector ( void )
{
	INT i;
	unsigned char buffer[25];

	SetzeSektor ( 0 );
	Adr2_Adr3_with_int ( 0x0b );							/* 0x0b = 11						  		*/
	for ( i = 0; i <= 24; i++)
		buffer[i] = inb ( Adr1 );
	size_sector	= (buffer[1] << 8 ) | buffer[0];	/* Sektorgr”že						*/

	return size_sector;
}

/*------------------------------------------------------------------------*/

static INT ReadSector ( int sector, unsigned char *Buf )
{
	int i;

	if ( TestStatus () == EERROR )
	{
		beep ();
		return EERROR;
	}

	SetzeSektor ( sector );

	for ( i = 0; i < size_sector; i++)
	{
		*Buf = inb ( Adr1 );
		Buf++;
	}

	return E_OK;	
}

/*------------------------------------------------------------------------*/

static INT WriteSector ( int sector, unsigned char *Buf )
{
	int i;

	if ( TestStatus () == EERROR )
	{
		beep ();
		return EERROR;
	}

	SetzeSektor ( sector );

	for ( i = 0; i < size_sector; i++)
	{
		outb ( *Buf, Adr1 );
		Buf++;
	}

	return E_OK;	
}


/*------------------------------------------------------------------------

		Public Functions

--------------------------------------------------------------------------*/


/*------------------------------------------------------------------------*/
/* Get Drive Status                                                      	*/
/*------------------------------------------------------------------------*/

DSTATUS disk_status (
	BYTE pdrv		/* Physical drive nmuber to identify the drive */
)
{
	DSTATUS stat;
	
	stat = STA_OK;
	if ( WriteProtect () )
		stat |= STA_PROTECT; 
	if ( TestStatus () != E_OK )
		stat |= STA_NOINIT; 

	if ( (stat & STA_NOINIT) == 0 )
		get_size_sector ();

	return stat;
}



/*-----------------------------------------------------------------------*/
/* Inidialize a Drive                                                    */
/*-----------------------------------------------------------------------*/

DSTATUS disk_initialize (
	BYTE pdrv				/* Physical drive nmuber to identify the drive */
)
{
	DSTATUS stat;

	stat = STA_OK;

	if ( WriteProtect () )
		stat |= STA_PROTECT; 
	if ( TestStatus () != E_OK )
		stat |= STA_NOINIT; 

	if ( (stat & STA_NOINIT) == 0 )
		get_size_sector ();

	return stat;
}



/*-----------------------------------------------------------------------*/
/* Read Sector(s)                                                        */
/*-----------------------------------------------------------------------*/

DRESULT disk_read (
	BYTE pdrv,		/* Physical drive nmuber to identify the drive */
	BYTE *buff,		/* Data buffer to store read data */
	DWORD sector,	/* Start sector in LBA */
	UINT count		/* Number of sectors to read */
)
{
	DRESULT res;
	UINT i;
	
	res = RES_OK;

	for ( i = 0; i < count; i++)
	{
		if ( ReadSector ( (INT)sector, buff ) != E_OK )
		{
			res = RES_ERROR;
			break;
		}
		sector++;
		buff += size_sector;
	}

	return res;
}



/*-----------------------------------------------------------------------*/
/* Write Sector(s)                                                       */
/*-----------------------------------------------------------------------*/

DRESULT disk_write (
	BYTE pdrv,			/* Physical drive nmuber to identify the drive */
	BYTE *buff,	/* Data to be written */
	DWORD sector,		/* Start sector in LBA */
	UINT count			/* Number of sectors to write */
)
{
	DRESULT res;
	UINT i;

	res = RES_OK;

	for ( i = 0; i < count; i++)
	{
		if ( WriteSector ( (INT)sector, buff ) != E_OK )
		{
			res = RES_WRPRT;
			break;
		}
		sector++;
		buff += size_sector;
	}

	return res;
}


/*------------------------------------------------------------------------*/
/* Miscellaneous Functions                                              	*/
/*------------------------------------------------------------------------*/

DRESULT disk_ioctl (
	BYTE pdrv,		/* Physical drive nmuber (0..) 														*/
	BYTE cmd,			/* Control code 																					*/
	void *buff		/* Buffer to send/receive control data 										*/
)
{
	DRESULT res;

	res = RES_OK;
	
	switch (cmd)
	{
		case CTRL_SYNC:										/* We do not need to sync anything	*/
			return res;
		case GET_SECTOR_SIZE:
		{
			*(INT *)buff = get_size_sector ();

			return res;
		}
		case GET_BLOCK_SIZE:
			*(INT *)buff = 1;

			return res;
	}

	return RES_PARERR;
}

/*------------------------------------------------------------------------*/
#pragma warn +par
