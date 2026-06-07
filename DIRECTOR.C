#include <scan.h>
#include <string.h>
#include <sys_gem2.h>

#include "global.h"
#include "laufwerk.h"
#include "sektor.h"
#include "rsc/hpc301.h"

/*------------------------------------------------------------------------*/
/* Strukturen	    																									     	*/

typedef struct
{
	long root;													/* TRUE, wenn gerade das Root-			*/
																			/* Directory angezeigt wird					*/
	char path[256];											/* aktueller Pfad des Fensters			*/
} WINDOW_USER;

/*------------------------------------------------------------------------*/

#define WINDOW_FLAG	NAME|CLOSER|FULLER|MOVER|INFO|SIZER|UPARROW|DNARROW|VSLIDE|LFARROW|RTARROW|HSLIDE

/*------------------------------------------------------------------------*/
/* Interne Variablen																										 	*/

static WINDOW_USER window_user;

/*------------------------------------------------------------------------*/

static int update_folder ( long win_id );
static int read_folder_dir ( long win_id, FILINFO *fno );
static int read_root_dir ( long win_id );
static void set_infozeile ( long win_id, int dateien );
static int dir_string ( char *text, FILINFO *fno );
static void datum_string(char *str,unsigned int datum,unsigned int zeit);
static int handle_main(int msg,WINDOW_INFO *inf);
static void handle_click ( WINDOW_INFO *inf );
static void handle_dragdrop ( WINDOW_INFO *inf );
static void InvertiereZeile ( long win_id, long Line, int State);

static void zeige_FF_info ( FILINFO *fno );
static int handle_FF ( int msg, int button, DIALOG_INFO *inf );


/*------------------------------------------------------------------------*/
/* L”scht den Inhalt eine Textfensters, mit Freigabe der user Zeiger     	*/
/* win_id =  Fenster-Id des Textfensters                                 	*/

void clear_window ( long win_id )
{
	long count, i;
	void *user;

	count = CountLines ( win_id );
	if ( count == 0 )
		return;

	BeginListUpdate ( win_id );
	for ( i = count-1; i >= 0; i-- )
	{
		user = GetListUserPtr ( win_id, (unsigned int) i );
		if ( user != NULL )
			free ( user );
	}
	DelCompleteList ( win_id );
	EndListUpdate ( win_id );
	SetWindowInfo ( GetHandle ( win_id ), "" );
}


/*------------------------------------------------------------------------*/
/* Verzeichnis neu einlesen																								*/

int update_folder ( long win_id )
{
	char path[256];
	int  ret;
	int  dateien;
	WINDOW_USER *user;
	FRESULT stat;
	DIR dp;
	FILINFO fno, *fno_hilfs;

	user = GetWinUser ( win_id );

	/* Aktuellen Pfad setzen */
	strcpy ( path, user->path );

	if ( user->root == 1 )												/* Root 									*/
	{
		read_root_dir ( win_id );
		return TRUE;
	}

	/* jetzt k”nnen die Zeiger gel”scht werden */
	clear_window ( win_id );

	BeginListUpdate ( win_id );

	ret = FALSE;

	stat = f_opendir ( 	&dp, path );
	if	( stat == FR_OK )
	{
		user->root = 0;															/* Unterordner angezeigt	*/
		strcpy ( user->path, path );

		/* Pseudoeintrag anlegen	*/	
		fno_hilfs = (FILINFO *)	malloc ( sizeof ( FILINFO ) );
		if ( fno_hilfs == NULL )
			return FALSE;
		strcpy ( fno_hilfs->fname, ".." );
		fno_hilfs->fattrib = AM_DIR;
		strcpy ( path,"\007 .." );
		if ( xLinkList ( win_id, path, 0, (void *) fno_hilfs ) == NULL )
			return FALSE;

		dateien = 0;

		for (;;)
		{
			stat = f_readdir ( &dp, &fno);
			if ( stat != FR_OK || fno.fname[0] == 0 )
				break;

			if ( dir_string ( &path[0], &fno ) )
			{
				fno_hilfs = (FILINFO *)	malloc ( sizeof ( FILINFO ) );
				if ( fno_hilfs == NULL )
					break;
				*fno_hilfs = fno;

				xAddToList ( win_id, path, 0, (void *) fno_hilfs );

				dateien++;
			}
		}
		f_closedir (&dp);

		set_infozeile ( win_id, dateien );

		ret = TRUE;
	}
	else
		Alert(ALERT_STOP, 1, (BYTE *)alertmsg_tree[ALERT_DIRECTORY_ERROR_MC]);

	EndListUpdate ( win_id );
	
	return ret;

}

/*------------------------------------------------------------------------*/
/* Lesen eines Ordners                                                   	*/
/* Return: 0 = Fehler aufgetreten                                        	*/
/*         1 = Alles OK                                                 	*/

int read_folder_dir ( long win_id, FILINFO *dir )
{
	char path[256];
	int  ret;
	int  dateien;
	WINDOW_USER *user;
	FRESULT stat;
	DIR dp;
	FILINFO fno, *fno_hilfs;

	user = GetWinUser ( win_id );

	/* Neuer Pfad setzen */
	strcpy ( path, user->path );
	if ( strcmp ( dir->fname, ".." ) == 0	)				/* Eine Ebene h”her				*/
	{
		char *ptr;

		ptr = strrchr( path, '/');
		*ptr = '\0';
		if ( strcmp ( path, "/" ) == 0 )						/* Root erreicht					*/
		{
			read_root_dir ( win_id );
			return TRUE;
		}
	}
	else
	{
		strcat ( path, "/" );
		strcat ( path, dir->fname );
	}

	/* jetzt k”nnen die Zeiger gel”scht werden */
	clear_window ( win_id );

	BeginListUpdate ( win_id );

	ret = FALSE;

	stat = f_opendir ( 	&dp, path );
	if	( stat == FR_OK )
	{
		user->root = 0;															/* Unterordner angezeigt	*/
		strcpy ( user->path, path );

		/* Pseudoeintrag anlegen	*/	
		fno_hilfs = (FILINFO *)	malloc ( sizeof ( FILINFO ) );
		if ( fno_hilfs == NULL )
			return FALSE;
		strcpy ( fno_hilfs->fname, ".." );
		fno_hilfs->fattrib = AM_DIR;
		strcpy ( path,"\007 .." );
		if ( xLinkList ( win_id, path, 0, (void *) fno_hilfs ) == NULL )
			return FALSE;

		dateien = 0;

		for (;;)
		{
			stat = f_readdir ( &dp, &fno);
			if ( stat != FR_OK || fno.fname[0] == 0 )
				break;

			if ( dir_string ( &path[0], &fno ) )
			{
				fno_hilfs = (FILINFO *)	malloc ( sizeof ( FILINFO ) );
				if ( fno_hilfs == NULL )
					break;
				*fno_hilfs = fno;

				xAddToList ( win_id, path, 0, (void *) fno_hilfs );

				dateien++;
			}
		}
		f_closedir (&dp);

		set_infozeile ( win_id, dateien );

		ret = TRUE;
	}
	else
		Alert(ALERT_STOP, 1, (BYTE *)alertmsg_tree[ALERT_DIRECTORY_ERROR_MC]);

	EndListUpdate ( win_id );
	
	return ret;
}


/*-----------------------------------------------------------------------*/
/* Lesen des Rootdirectory                                               */
/* Return: 0 = Fehler aufgetreten                                        */
/*         1 = Alles OK                                                  */

int read_root_dir ( long win_id )
{
	char text[256];
	int ret;
	int first, dateien;
	WINDOW_USER *user;
	FRESULT stat;
	DIR dp;
	FILINFO fno, *fno_hilfs;
	
	if ( TestStatus () == EERROR )
	{
		Alert(ALERT_STOP, 1, (BYTE *)alertmsg_tree[ALERT_DRIVE_NOT_OK]);
		return FALSE;
	}

	if ( BildBPB () != FR_OK )
	{
		Alert(ALERT_STOP, 1, (BYTE *)alertmsg_tree[ALERT_MOUNT_ERROR]);
		return FALSE;
	}

	ret = FALSE;

	clear_window ( win_id );

	BeginListUpdate ( win_id );

	stat = f_opendir ( 	&dp, "/" );
	if	( stat == FR_OK )
	{
		user = GetWinUser ( win_id );
		user->root = TRUE;
		strcpy ( user->path, "/" );

		first = TRUE;
		dateien = 0;

		for (;;)
		{
			stat = f_readdir ( &dp, &fno);
			if ( stat != FR_OK || fno.fname[0] == 0 )
				break;

			if ( dir_string ( &text[0], &fno ) )
			{
				fno_hilfs = (FILINFO *)	malloc ( sizeof ( FILINFO ) );
				if ( fno_hilfs == NULL )
					break;
				*fno_hilfs = fno;

				if ( first )
				{
					if ( xLinkList ( win_id, text, 0, (void *) fno_hilfs ) == NULL )
						;
					first = FALSE;
				}
				else
					xAddToList ( win_id, text, 0, (void *) fno_hilfs );

				dateien++;
			}
		}
		f_closedir (&dp);

		set_infozeile ( win_id, dateien );

		ret = TRUE;
	}
	else
		Alert(ALERT_STOP, 1, (BYTE *)alertmsg_tree[ALERT_DIRECTORY_ERROR_MC]);

	EndListUpdate ( win_id );
	
	return ret;
}

/*------------------------------------------------------------------------*/
/* Setzt den Fenster Infozeile																						*/

void set_infozeile ( long win_id, int dateien )
{
	char text[50];
	long frei;

	dfree ( &frei );	
	sprintf ( &text[0], " %i / %li frei", dateien, frei );
	SetWindowInfo ( GetHandle ( win_id ), &text[0] );
}

/*------------------------------------------------------------------------*/
/* Wandelt einen Directory Eintrag in eine Textzeile um                  	*/
/* text  : Zeiger auf den String in dem der Text liegt.                  	*/
/* entry : Zeiger auf den Directoryeintrag                               	*/
/* Return: TURE ein Text ist vorhanden                                   	*/

int dir_string ( char *text, FILINFO *fno )
{
	char *ptr;
	int i;
	
	if ( (fno->fattrib & AM_VOLUME ) == AM_VOLUME )	/* Diskettenname   			*/
		return 0;
	
	if ( (fno->fattrib & AM_DIR ) == AM_DIR )		/* Ordner	         					*/
		strcpy ( text,"\007 " );
	else
		strcpy ( text,"  " );

	ptr = strrchr( fno->fname, '.');
	if ( ptr == NULL )
	{
		strcpy ( &text[2], fno->fname );
		i = (int) strlen (	fno->fname );
		for ( ; i < 16; i++ )
			text[2+i] =  ' ';
	}
	else
	{
		strncpy(&text[2], fno->fname, ptr-fno->fname);
		i = (int)(ptr-fno->fname);
		for ( ; i < 8; i++ )
			text[2+i] =  ' ';
		text[10] = '.';
		strncpy ( &text[11], ptr+1, 3);
		i = (int) strlen (	ptr+1 );
		for ( ; i < 3; i++ )
			text[11+i] =  ' ';
		text[14] = ' ';
		text[15] = ' ';
	}
	text[16] = '\0';

  datum_string( &text[16], fno->fdate, fno->ftime);
	
	return TRUE;
}


/*-----------------------------------------------------------------------*/
/* Wandelt die TOS interne Datumsangabe in einen String um.							 */
/* str		: Adresse des Strings																					 */
/* datum	: Datum im TOS format																					 */
/* zeit		: Zeit im TOS format																					 */

void datum_string(char *str,unsigned int datum,unsigned int zeit)
{
	int jahr, monat, tag;
	int stunden, minuten, sekunden;

	jahr = (datum >> 9) + 1980;            				/* Jahr               	 */
	monat = ((datum & 0x1e0) >> 5);          			/* Monat                 */
	tag = (datum & 0x1f);                  				/* Tag                   */
	
  stunden = (int)((zeit & 0xf800) >> 11);				/* Stunden       				 */
  minuten = (int)((zeit & 0x7e0) >> 5);  				/* Minuten            	 */
	sekunden = (int)((zeit & 0x1F) * 2 );					/* Sekunden              */

	sprintf ( str, "%02i.%02i.%i  %02i:%02i:%02i", tag, monat, jahr, stunden, minuten, sekunden);
}

/*-----------------------------------------------------------------------*/

void open_dir_window ( void )
{

	OpenWindow ( 'MAIN', "MC\:", " ", WINDOW_FLAG, NULL, 8, TRUE,
              	8, 8, 8L, 8L, 100, 100, 400, 300,
              	&window_user, (RPROC) NULL, handle_main );

	if ( read_root_dir ( 'MAIN' ) == FALSE )
		CloseWindowById ( 'MAIN' );

}

/*-----------------------------------------------------------------------*/
/* Benutzeraktivit„ten bearbeiten                                        */

static int handle_main(int msg, WINDOW_INFO *inf)
{
	int m_x, m_y, bstate, kstate;
	long count, k;
	FILINFO *fno;

  switch(msg)
  {
  	case SG_LCLICK1:										/* Einfachklick linke Maustaste	 */
			graf_mkstate(&m_x, &m_y, &bstate, &kstate);
			if ( bstate & 1 )											/* Ist die Taste noch gedrckt?	*/
			{
				handle_click ( inf );
				return SG_CONT;
			}

  		if(inf->line != -1)								/* Textzeile angeklick						*/
 				InvertiereZeile( inf->id, inf->line, inf->state);
  		else
  		{																	/* Ausserhalb einer Zeile 			 	*/
				count=CountLines(inf->id);
				if(count==0)
					break;
				for( k=count-1; k>=0; k--)
					SetLineFlags (inf->id, (unsigned int) k, 0 );
				return SG_REDRAW;
  		}
  	break;
  	case SG_LCLICK2:										/* Doppelclick linke Maustaste	 	*/
  		if(inf->line != -1)								/* Textzeile angeklick						*/
  		{
  			fno = (FILINFO *) inf->line_user;
				if ( (fno->fattrib & AM_DIR ) == AM_DIR )	/* Ordner				  			*/
				{
					if ( read_folder_dir ( inf->id, fno ) == FALSE )
						return SG_CLOSE;
				}
  		}
		break;
  	case SG_RCLICK1:
  		if(inf->line != -1)								/* Textzeile angeklick						*/
  		{
  			if(inf->line_user != NULL)
					zeige_FF_info ( (FILINFO *)inf->line_user );
			} 
  	break;
    case SG_KEY:
  		if( inf->key == (int) ESC ) 			/* ESC  													*/
  		{																	/* Karte neu lesen								*/
				if ( read_root_dir ( inf->id ) == FALSE )
  				return SG_CLOSE;
  		}
  		else
  		{
  			if( inf->key == (int) CNTRL_A )
  			{																/* Alle Zeilen invertieren				*/
					count=CountLines(inf->id);
					if(count==0)
						return SG_KEYUSED;
					for( k=count-1; k>=0; k--)
						SetLineFlags (inf->id, (unsigned int) k, 1 );
					k = GetHandle( inf->id );
					RedrawWindow ( (int) k );
					return SG_KEYUSED;
				}
			}
    	return SG_KEYCONT;
    case SG_DRAGDROP:
			handle_dragdrop ( inf );
    break;
  	case SG_END:
    	return SG_CLOSE;
    case SG_QUIT:
			clear_window ( inf->id );
    break;
    case SG_INVISIBLE:
    break;
  }
  return SG_CONT;
}

/*------------------------------------------------------------------------*/
/* Verarbeitet dauerhaft gedrckte Maustasten														 	*/

static void handle_click ( WINDOW_INFO *inf )
{
	char src[256];
	int oldFlags, d;
	int m_x, m_y;
	int bstate, kstate;
	int x, y, h, w;
	int msg[8];
	EVENT  multi;
	WINDOW_USER *user;
	
	if ( inf->line == -1)											/* keine Textzeile angeklick */
  	return;

	oldFlags = SetLineFlags (inf->id, (UWORD) inf->line, -1 );
	if( ( oldFlags & 0x0001) == 0)						/* Zeile nicht invertiert    */
		InvertiereZeile ( inf->id, inf->line, 0);

	graf_mkstate(&m_x, &m_y, &bstate, &kstate);

	x = m_x-10; 	y = m_y-10; 	w = 100; 	h = 20;

	graf_mouse ( FLAT_HAND, NULL);
	graf_dragbox (w, h, x, y, par.desktop.x, par.desktop.y, par.desktop.w,
							  par.desktop.h, &d, &d);
	graf_mouse ( ARROW, NULL );
	graf_mkstate(&m_x, &m_y, &bstate, &kstate);

	user = GetWinUser ( inf->id );
	strcpy ( src, user->path );

	msg[0] = AV_WHAT_IZIT;
	msg[1] = par.appl_id;
	msg[2] = 0;
	msg[3] = m_x;
	msg[4] = m_y;
	appl_write( par.AVServer, 16, &msg[0] );

	multi.ev_mflags = MU_MESAG | MU_TIMER;
	multi.ev_mtlocount = 3000;
	multi.ev_mthicount = 0; 
	
	do
	{
		d = EvntMulti( &multi );
		if ( d == MU_MESAG && multi.ev_mmgpbuf[0] == VA_THAT_IZIT )
		{
			char *dest;
		
			dest = *(BYTE **) &multi.ev_mmgpbuf[5];

			switch ( multi.ev_mmgpbuf[4] )
			{
				case VA_OB_TRASHCAN:
				case VA_OB_SHREDDER:
					mc_work_delete ( inf->id );
				break;
				case VA_OB_FOLDER:
					mc_work_copy ( inf->id, src, dest );
				break;
			}
			break;
		}
	}while ( d != MU_TIMER );

}

/*-----------------------------------------------------------------------*/

static void handle_dragdrop ( WINDOW_INFO *inf )
{
	char *buf;
	char name[20], dest[256];
	UINT bw;
	long attrib;
	long handle, file_size, file_size_read;
	DOSTIME timeptr;
	FIL fil;
	FILINFO fno;
	FRESULT fr;
		
	attrib = Fattrib ( inf->dd->data, 0, 0 );
	
printf ("%s\r\n" , inf->dd->data );
printf ("handle_dragdrop: attrib=%x\r\n", attrib );

	handle = Fopen ( inf->dd->data, FO_READ );
	if ( handle >= 0 )
	{
		file_size = Fseek ( 0, (int) handle, 2 );
		Fseek ( 0, (int) handle, 0 );
		buf = malloc ( file_size );
		if ( buf == NULL )
		{
			Fclose ( (int) handle );
			return;
		}
		file_size_read = Fread ( (int) handle, file_size, buf );
		Fclose ( (int) handle );

		Fopen ( inf->dd->data, FO_READ );
		Fdatime ( &timeptr, (int) handle, 0 );
		Fclose ( (int) handle );

		if ( file_size_read != file_size )
		{
			free ( buf );
			return;
		}

		split_filename(inf->dd->data, NULL, name);
	
		strcpy ( dest ,"" );
		strcat ( dest, name );
		
		fr = f_open ( &fil, dest, FA_WRITE | FA_CREATE_NEW );
		if ( fr == FR_OK )
		{
			fr = f_write ( &fil, buf, (UINT) file_size, &bw );
printf ("handle_dragdrop: fr = %i\r\n", fr );
			f_close ( &fil );
			fno.fdate = timeptr.date;
			fno.ftime = timeptr.time;
printf ("handle_dragdrop: date: %i = %i; time: %i = %i\r\n", timeptr.date, fno.fdate, timeptr.time, fno.ftime);
			fr = f_utime ( dest, &fno );
			if ( fr != FR_OK )
				printf ("handle_dragdrop: f_utime = %i\r\n", fr );
				
			if ( file_size != bw )
				printf ("handle_dragdrop: Fehler beim schreiben\r\n" );
		}
		else
			printf ("handle_dragdrop: Fehler beim erzeugen (MC) " );
		free ( buf );
	}
	else
		printf ("handle_dragdrop: Fehler beim ”ffnen (Atari)\r\n" );
	
	update_folder ( inf->id );
}


/*-----------------------------------------------------------------------*/
/* Bearbeitet alles im zusammenhang mit dem Invertieren von Zeilen			 */
/* Line : Zeile die im Fenster angeklickt wurde													 */
/* State: Status der Sondertasten 0x0001=Shift-rechts,                   */
/* 0x0002 = Shift-links, 0x0004 = Control, 0x0008 = Alternate						 */

static void InvertiereZeile ( long win_id, long Line, int State)
{
	int handle;
	long count, i;
	int oldFlags;
	
	handle = GetHandle( win_id );
	if(State == 0)												 /* Keine Shift-Taste gedrckt	 */
	{
		count=CountLines( win_id );
		oldFlags=SetLineFlags ( win_id, (unsigned int) Line, -1 );
		if(count==0)
			return;
		for( i=count-1; i>=0; i--)
			SetLineFlags ( win_id, (unsigned int) i, 0 );
		if( ( oldFlags & 0x0001) == 0)
			SetLineFlags ( win_id, (unsigned int) Line, 1 );
		RedrawWindow ( handle );
		return;
	}
	else
	{
		if( (State & 0x0001)== 0x0001 || (State & 0x0002)== 0x0002)	/* Shift */
		{
			if( (SetLineFlags ( win_id, (UWORD) Line, -1 ) & 0x0001) == 0)
				SetLineFlags ( win_id, (unsigned int) Line, 1 );
			else
				SetLineFlags ( win_id, (unsigned int) Line, 0 );
			RedrawLine( win_id, (unsigned int) Line);
			return;
		}
	}
}

/*-----------------------------------------------------------------------*/
/*-----------------------------------------------------------------------*/
/* Ordner und File Info                                                  */

void zeige_FF_info ( FILINFO *fno )
{
	char ZStr[100];
		
	dir_string ( ZStr, fno );
	ZStr[14] = '\0';
	SetText( ff_tree, FF_INFO_NAME, &ZStr[2]);

	sprintf ( ZStr, "%#x", (int) fno->fattrib);
	SetText( ff_tree, FF_INFO_ATTRUBUT, ZStr);

  datum_string( ZStr, fno->fdate, fno->ftime);
	SetText( ff_tree, FF_INFO_TIME, &ZStr[12]);
	ZStr[10] = '\0';
	SetText( ff_tree, FF_INFO_DATE, ZStr);

	sprintf ( ZStr, "%lu", fno->fsize );
	SetText( ff_tree, FF_INFO_GROESSE, ZStr);

	sprintf ( ZStr, "%u", 9999 );
	SetText( ff_tree, FF_INFO_START_CLUSTER, ZStr);

	WindowDialog('FFI',-1,-1,"Ordner/File","",FALSE,TRUE,ff_tree,NULL,0,NULL,handle_FF);
}

/*-----------------------------------------------------------------------*/
/* Bearbeiten der Reaktion auf den BPB Dialog     											 */

int handle_FF ( int msg, int button, DIALOG_INFO *inf )
{
	switch(msg)
	{
    case SG_NOWIN:															/* Kein Fenster mehr frei			*/
		break;
    case SG_UNDO:																/* Undo-Taste bet„tigt				*/
			return SG_CLOSE;
		case SG_HELP:																/* Help-Taste bet„tigt.				*/
 		break;
 		case SG_START:
 		break;
		case SG_END:
				return SG_CLOSE;
		case SG_KEY:																/* Taste gedrckt							*/
    		return SG_KEYUSED;
		case SG_POSX:
			SetObjX(inf->tree,0,button);							/* Wegen SysGem-Bug						*/
		break;
		case SG_POSY:
			SetObjY(inf->tree,0,button);							/* Wegen SysGem-Bug						*/
		break;
	}
	return SG_CONT;
}
