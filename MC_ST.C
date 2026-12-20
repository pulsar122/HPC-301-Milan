#include <string.h>
#include <sys_gem2.h>

#include "global.h"
#include "laufwerk.h"
#include "sektor.h"
#include "rsc/hpc301.h"

/*------------------------------------------------------------------------*/
/* Kopiert eine Datei von der MC in einen Path                           	*/
/* 																																				*/

void mc_file_copy ( FILINFO *fno, char *src, char *dest )
{
	char src_path[256], dest_path[256];
	int handle;
	long ret, pos_buf;
	unsigned long size, size_hilfs, size_sub;
	UINT nlen;
	void *buf, *buf_hilfs;
	FRESULT stat;
	FIL fsrc;
	DOSTIME old;
	
	UpdateRotor ();

	strcpy ( dest_path, dest );
	strcat ( dest_path, fno->fname );

	strcpy ( src_path, src );
	strcat ( src_path, "/" );
	strcat ( src_path, fno->fname );

/* printf ( "mc_file_copy: dest_path=%s\r\n", dest_path ); */
/* printf ( "mc_file_copy: src_path =%s\r\n", src_path ); */

	stat = f_open ( &fsrc, src_path, FA_READ );
	if ( stat != FR_OK )
	{
		Alert(ALERT_STOP, 1, (BYTE *)alertmsg_tree[ALERT_FILE_ERROR_MC]);
		return;
	}
	else
	{
		size = f_size ( &fsrc );
		buf = malloc ( size );
		if ( buf == NULL )
			return;
		buf_hilfs = buf;

/* printf ( "mc_file_copy: size =%lu\r\n", size ); */

		pos_buf = 0;
		size_hilfs = size;
		if ( size_hilfs > 65000L )
			size_sub = 65000L;
		else
			size_sub = size_hilfs;
/*
		do
		{
*/
			(char *)buf_hilfs += pos_buf;
			stat = f_read ( &fsrc, buf_hilfs, (UINT)size_sub, &nlen );
			size_sub = (unsigned long)nlen;
			pos_buf = pos_buf + size_sub;

/*
printf ( "mc_file_copy: nlen = %u\r\n", nlen );
printf ( "mc_file_copy: size_sub = %lu\r\n", size_sub );
printf ( "mc_file_copy: pos_buf = %li\r\n", pos_buf );
*/
			size_hilfs -= size_sub;

/*
printf ( "mc_file_copy: 2: nlen = %u\r\n", nlen );
printf ( "mc_file_copy: 2: size_hilfs = %lu\r\n", size_hilfs );
*/

		if ( size_hilfs > 65000L )
			size_sub = 65000L;
		else
			size_sub = size_hilfs;

/*
printf ( "mc_file_copy: 3: nlen = %u\r\n", nlen );
printf ( "mc_file_copy: 3: size_hilfs = %lu\r\n", size_hilfs );
printf ( "mc_file_copy: 3: size_sub = %lu\r\n", size_sub );
*/
			(char *)buf_hilfs += pos_buf;
			stat = f_read ( &fsrc, buf_hilfs, (UINT)size_sub, &nlen );

/* printf ( "mc_file_copy: 4: nlen =%lu\r\n", nlen ); */


/*
		}while ( size > 0 );
*/		
		f_close ( &fsrc );

/* printf ( "mc_file_copy: stat =%i\r\n", stat ); */

		if ( stat != FR_OK /* || size != (long)nlen */ )
		{
			free ( buf );
			return;
		}
	}
	

	ret = 	(int) Fcreate ( dest_path, 0 );
	if ( ret > 0 )
	{
		handle = (int) ret;
		Fwrite ( handle, size, buf );

		Fclose (handle );
	
		/* Alte Datum und Zeit setzen */
		ret = Fopen ( dest_path, FO_RW );
		if ( ret > 0 )
		{
			handle = (int) ret;
			old.time = fno->ftime;
			old.date = fno->fdate;
			Fdatime ( &old, handle, 1 );
			Fclose (handle );
		}

		/* Alte Attribute setzen */
		Fattrib ( dest_path, 1, (int)fno->fattrib);
		
	}
	free ( buf );
}

/*-----------------------------------------------------------------------*/
/* Kopiert einen Ordner von der MC in einen Path                         */

void mc_ordner_copy ( FILINFO *fno, char *src, char *dest )
{
	char src_path[256], dest_path[256];
	FRESULT stat;
	DIR dp;
	FILINFO fno_d;
	
	UpdateRotor ();

	strcpy ( dest_path, dest );
	strcat ( dest_path, fno->fname );

	if ( Dcreate ( dest_path ) != E_OK )
		return;
	strcat ( dest_path, "\\" );

	
	strcpy ( src_path, src );
	strcat ( src_path, "/" );
	strcat ( src_path, fno->fname );

	stat = f_opendir ( 	&dp, src_path );
	if	( stat == FR_OK )
	{
		for (;;)
		{
			stat = f_readdir ( &dp, &fno_d);
			if ( stat != FR_OK || fno_d.fname[0] == 0 )
				break;

			if ( (fno_d.fattrib & AM_DIR ) == 0 )		/* kein Ordner       				*/
				mc_file_copy ( &fno_d, src_path, dest_path );
			else
			{
				if ( (fno_d.fattrib & AM_DIR ) == AM_DIR ) /* Ordner							*/
					mc_ordner_copy ( &fno_d, src_path, dest_path );
			}
		}
		f_closedir (&dp);
	}
	else
		Alert(ALERT_STOP, 1, (BYTE *)alertmsg_tree[ALERT_DIRECTORY_ERROR_MC]);
}


/*------------------------------------------------------------------------*/
/* Bearbeitet alle invertieren Zeilen eines Fenster                      	*/
/* win_id		: ID des Fenster                                             	*/
/* src			:																															*/
/* dest			: Path angabe                                                	*/

void mc_work_copy ( long win_id, char *src, char *dest )
{
	char dest_path[256];
	long count, i, k;
	int msg[8];
	FILINFO *fno;

	if ( dest == NULL)
		return;

	count=CountLines( win_id );
	if(count==0)
		return;
	strcpy ( dest_path, dest );

	ShowRotor ( );

	for ( i = count-1; i >= 0; i-- )
	{
			k = SetLineFlags (win_id, (UWORD) i, -1 );
			if( ( k & 0x0001) == 0x0001)						/* Zeile invertiert				 	*/
			{
				fno = (FILINFO *) GetListUserPtr ( win_id, (unsigned int) i );
				
				if ( (fno->fattrib & AM_DIR ) == 0 )	/* kein Ordner       				*/
					mc_file_copy ( fno, src, dest_path );
				else
				{
					if ( (fno->fattrib & AM_DIR ) == AM_DIR &&
							strcmp ( fno->fname, ".." ) != 0 )	/* Ordner  							*/
						mc_ordner_copy ( fno, src, dest_path );
				}
			}
	}
	EndRotor ( );
	if ( par.AVServer != -1 )
	{
		msg[0] = AV_PATH_UPDATE;
		msg[1] = par.appl_id;
		msg[2] = 0;
	  msg[3] = (WORD)(((LONG) dest_path >> 16) & 0x0000ffff);
	  msg[4] = (WORD)((LONG) dest_path & 0x0000ffff);
		appl_write( par.AVServer, 16, &msg[0] );
	}
}
