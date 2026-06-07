#include <string.h>
#include <sys_gem2.h>

#include "global.h"
#include "laufwerk.h"
#include "sektor.h"

/*------------------------------------------------------------------------*/
/* Globale Definitionen																										*/

static unsigned char *fat1;

/*------------------------------------------------------------------------*/
/* Bearbeitet alle invertieren Zeilen eines Fenster                      	*/
/* win_id		: ID des Fenster                                             	*/

void mc_work_delete ( long win_id )
{
	long count, i, k;
	FILINFO *fno;

	count=CountLines( win_id );
	if(count==0)
		return;

	ShowRotor ( );
	for ( i = count-1; i >= 0; i-- )
	{
			k = SetLineFlags (win_id, (UWORD) i, -1 );
			if( ( k & 0x0001) == 0x0001)					/* Zeile invertiert					 	*/
			{
				fno = (FILINFO *) GetListUserPtr ( win_id, (unsigned int) i );
				
				if ( (fno->fattrib & AM_DIR ) == 0 )	/* kein Ordner       	*/
					/*mc_file_delete ( entry ) */;
				else
				{
					if ( (fno->attribut & AM_DIR ) == AM_DIR )	/* Ordner  	*/
						;
				}
			}
	}
	EndRotor ( );

}


/*------------------------------------------------------------------------*/
/* L”scht eine Datei von der MC																						*/
