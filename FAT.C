#include <sys_gem2.h>

#include "global.h"
#include "laufwerk.h"
#include "sektor.h"

/*-----------------------------------------------------------------------*/

#define MINCL 		2
#define MAXCL			myBPB.numcl+2

#define FAT_VALID12(cl)	(((cl) >= MINCL) && ((cl) <= MAXCL))
#define FAT_VALID16(cl)	(((cl) >= MINCL) && ((cl) <= MAXCL))

#define FAT_LAST12(cl)	((cl) > 0x00000ff7L)
#define FAT_LAST16(cl)	((cl) > 0x0000fff7L)

#define FAT_BAD12(cl)		(((cl) > 0x00000fefL) && ((cl) < 0x00000ff8L))
#define FAT_BAD16(cl)		(((cl) > 0x0000ffefL) && ((cl) < 0x0000fff8L))

#define FAT_FREE(cl)		((cl) == 0)

/*-----------------------------------------------------------------------*/
long test_cluster( long wert );


/*------------------------------------------------------------------------*/
/* Ermittelt die noch zurverfÅgung stehende KapazitÑt 										*/
/* eines Laufwerkes mit 16Bit-FAT oder 12Bit-FAT.     										*/
/* frei	: Adresse im die ermittelte	Wert gelegt wird											*/

int dfree( long *frei )
{
/*	int fat_typ; */
  unsigned char *fat;
  unsigned int cl, anzahl;

  fat=(unsigned char *)malloc( (long)myBPB.recsiz * ((long) myBPB.fsiz) );
	if ( fat == NULL )
		return EERROR;

/*
	if ( (myBPB.bflags & 0x01) == 0x01 )
		fat_typ=1;																/* 16-Bit										*/
	else
		fat_typ=2;																/* 12-Bit										*/
*/

	if ( Read (myBPB.fatrec, myBPB.fsiz, (unsigned char *)fat ) != E_OK )
	{
		free ( fat );
		return EERROR;
	}
	anzahl = 0;
	for ( cl=2; cl < myBPB.numcl; cl++)
	{
		if ( get_cluster ( cl, fat ) == CLFREE)		/* leere Cluster ermittel		*/
			++anzahl;
	}

	free ( fat );

	*frei = anzahl * myBPB.clsiz * myBPB.recsiz;
	
	
	return E_OK;
}


/*-----------------------------------------------------------------------*/
/* Wandelt einen Cluster zu einem logischen Sektor										   */

int cluster2sek ( unsigned int cluster )
{
	return (( cluster - 2 ) * myBPB.clsiz + myBPB.datrec);
}


/*------------------------------------------------------------------------*/
/* Inhalt eines Clusters ermittel                           						 	*/
/* cluster: Nummer des Clusters des Inhalt erwÅnscht ist								 	*/
/* buffer : Zeiger auf den Speicher fÅr einer FAT, falls NULL liest die		*/
/*					Funktion die FAT selbst ein.																	*/
/* RÅckgabe : Inhalt des Clusters																				 	*/

long get_cluster( unsigned int cluster, unsigned char *buffer )
{
	unsigned char *fat_buffer;
	int fat_pos;
	long new_cluster;

	if ( buffer == NULL )
	{
  	fat_buffer=(unsigned char *)malloc( (long)myBPB.recsiz * ((long) myBPB.fsiz) );
		if ( fat_buffer == NULL )
			return CLILLEGAL;

		if ( Read (myBPB.fatrec, myBPB.fsiz, (unsigned char *)fat_buffer ) != E_OK )
			return CLILLEGAL;
	}
	else
		fat_buffer = buffer;
		
  fat_pos = cluster + cluster/2;		  /* FAT-Position ermittel          */
  new_cluster  =((int)*(fat_buffer + fat_pos));
  new_cluster +=(int)*(fat_buffer + fat_pos+1) << 8;
  if(cluster%2 != 0)                	/* Cluster ungerade               */
		new_cluster >>=4;                	/* Ja, nach rechts Schieben       */
  new_cluster &=0x0fff;              	/* relevante Bits ausmarkieren    */

	if ( buffer == NULL )
		free ( fat_buffer );

	if ( !FAT_VALID12 (new_cluster) )
	{
		long ret;

		FAT_FREE (new_cluster) ? (ret = CLFREE) :
			FAT_LAST12 (new_cluster) ? (ret = CLLAST) :
				FAT_BAD12  (new_cluster) ? (ret = CLBAD) : (ret = CLILLEGAL);
		return ret;
	}

  return new_cluster;
}


/*-----------------------------------------------------------------------*/
/* Wert an eine FAT-Position eintragen                          	       */
/* fat		: fat Zeiger auf Puffer der die FAT enthÑlt								     */
/* cluster: Nummer des Clusters des Inhalt erwÅnscht ist						     */
/* inhalt : Wert der eingetragen werden soll												     */

void set_cluster(unsigned char *fat,unsigned int cluster,unsigned int inhalt )
{
	int fatp;
	unsigned int z;

  fatp=cluster + cluster/2;		       	/* FAT-Position ermittel          */
  z  =(int)*(fat+fatp);
  z +=(int)*(fat+fatp+1) << 8;
  if(cluster%2 != 0)                	/* Cluster ungerade               */
  {
	 	z &=0x000f;												/* relevante Bits ausmarkieren    */
   	inhalt &=0x0fff;									/* relevante Bits ausmarkieren    */
   	inhalt <<=4;											/* nach links schieben						*/
   	z |=inhalt;
  }
  else																/* Cluster gerade									*/
  {
  	z &=0xf000;                      	/* relevante Bits ausmarkieren    */
    inhalt &=0x0fff;									/* relevante Bits ausmarkieren    */
    z |=inhalt;
  }
  *(fat+fatp)	 = z & 0x00ff;
  *(fat+fatp+1)= z >>8;
}

/*-----------------------------------------------------------------------*/
/* öberprÅft Wert ob er im Sinne eines Clusterinhaltes bestimmte				 */
/* Bedinnungen erfÅllt.																									 */
/* RÅckgabe : CLFREE = nicht belegt, frei																 */
/*						CLBAD  = unmîglich																				 */
/*						CLUSED = belegt, zeigt auf nÑchsten Cluster								 */
/*						CLLAST = Ende der Datei																		 */

long test_cluster( long wert )
{
	long art;

	if( wert == 0x0000 )									/* nicht belegt, frei						 */
		return CLFREE;
	if( wert == 0x0001 )									/* nicht erlaubt								 */
		return CLBAD;
	art=0;
  if(wert>0x0001 && wert<0x0fef)			  /* Zeiger auf nÑchsten Cluster	 */
  	art = CLUSED;											  /* Cluster belegt								 */
  if(wert>0x0ff0 && wert<=0x0ff7)			  /* defekter Cluster							 */
   	art = CLBAD;
  if(wert>0x0ff8 && wert<=0x0fff)			  /* Ende der Datei								 */
   	art = CLLAST;

  return art;
}
