#include <stdio.h>
#include <sys_gem2.h>
#include <tos.h>

#include "global.h"
#include "laufwerk.h"
#include "sektor.h"

/*----------------------------------------------------------------*/
/* externe Variablen                                              */

extern BPB myBPB;
extern long Adr1, Adr2, Adr3, Adr4;

/*----------------------------------------------------------------*/
/* Lesen von Block  																							*/
/* Start:	Erster Sektor der gelesen werden soll										*/
/* Anz  :	Anzahl der Sektoren die gelesen werden sollen.					*/
/* Buf:	: Adresse eine Buffers in den die Sektoren lesen werden		*/
/* Return: E_OK = alles in Ordnung																*/
/*			 	 EERROR = Fehler beim lesen															*/

int Read (int Start, int Anz, unsigned char *Buf )
{
	int i, ret;

	ret = E_OK;
	for ( i = 0; i < Anz; i++)
	{
		if ( LeseSektor ( Start, Buf ) != E_OK )
		{
			ret = EERROR;
			break;
		}
		Start++;
		Buf += myBPB.recsiz;
	}
	
	return ret;
}

/*----------------------------------------------------------------*/
/* Lese Sektor                                                    */
/* sector: Nummer des Sektor der gelesen werden soll							*/
/* Buf	 : Adresse ab der der Inhalt des Sektor abgelegt wird			*/
/* Return: E_OK = alles in Ordnung																*/
/*			 	 EERROR = Fehler beim lesen															*/

int LeseSektor ( int sector, unsigned char *Buf )
{
	int i;

	if ( TestStatus () == EERROR )
	{
		beep ();
		return EERROR;
	}

	SetzeSektor ( sector );

	for ( i = 0; i < myBPB.recsiz; i++)
	{
		*Buf = inb ( Adr1 );
		Buf++;
	}

	return E_OK;	
}


/*----------------------------------------------------------------*/
/*----------------------------------------------------------------*/
/* Alle nachfolgenden Funktion sind zum setzen der Adresse auf    */
/* Memory Card                                                    */

/*----------------------------------------------------------------*/
/* Tausche ax mit dx																							*/

static void xchg ( unsigned int *ax, unsigned int *dx )
{
	int h;

	h = *dx;
	*dx = *ax;
	*ax = h;
}

/*----------------------------------------------------------------*/

static void sub_608 ( unsigned char hilfs )
{
	Adr4_with_0x20 ( 0 );
	Adr2_Adr3_with_int ( 0xa );

	outb ( hilfs, Adr1 );
}

/*----------------------------------------------------------------*/
/* Original 'sub_5A8'                                             */

void SetzeSektor ( int sector )
{
	unsigned int ax, dx, bx;

	dx = 0;
	ax = sector;

	if ( ax != 0 )
	{
		bx = myBPB.recsiz;		/* mov	bx, cs:SectorSize 							*/
		bx >>= 7;							/* mov	cl, 7; shr	bx, cl							*/
		ax = 0x400 - bx;			/* mov	ax, 400h (1024); sub	ax, bx		*/
		ax = ax / bx;					/* div	bx															*/
		bx = ax;							/* mov	bx, ax													*/
		ax = sector - 1;			/* pop	ax; dec	ax											*/
		dx = ax % bx;
		ax = ax / bx;
		dx++;
	}

	sub_608 ( (unsigned char) ax );
	ax = myBPB.recsiz;
	ax *= dx;
	/* šberlauf testen */
	{
		unsigned long i;
		
		i = (unsigned long)myBPB.recsiz * (unsigned long)dx;
		if ( i - ax != 0)
		{
			i -=ax;
			dx = (unsigned int) (i/ 0x10000L);
		}
		else
			dx = 0;
	}

	xchg ( &ax, &dx );
	Adr4_with_0x20 ( ax );
	Adr4_and_1 ();
	xchg ( &ax, &dx );
	Adr2_Adr3_with_int ( ax );
}
