#include <portab.h>
#include <stdio.h>
#include <string.h>
#include <tos.h>
#include <sys_gem2.h>

#include "global.h"
#include "laufwerk.h"
#include "rsc/hpc301.h"


/*-----------------------------------------------------------------------*/
/* Global variable                                                       */

OBJECT *menu_tree, *copy_tree, *bpb_tree, *ff_tree;
OBJECT **alertmsg_tree;
PARAMETER par;													  	/* Programmparameter			   */

char *prog_name;

/*-----------------------------------------------------------------------*/

/*-----------------------------------------------------------------------*/
/* Interne Variablen																										 */


/*-----------------------------------------------------------------------*/
/* Funktionen  																										       */

static int init_prg ( void );
static void Init_SysGem ( void );
static void init_rsc ( void );
static void exit_prg ( void );

static int handle_menue ( int *msg, int item);
static void zeige_copyright ( void );
static int handle_copyright ( int msg, int button, DIALOG_INFO *inf );
static void zeige_BPB ( void );
static int handle_BPB ( int msg, int button, DIALOG_INFO *inf );

/*-----------------------------------------------------------------------*/

void main ( void )
{

  if(InitGem("",'H301',"HPC301 Portfolio Memory Card Reader")>0)
  {
  	GetParStruct(&par);										/* Parameterstruktur ermitteln */
  	if( par.acc_entry == -2 ) 						/* Als Programm gestartet ?		 */
  	{

			if( LoadResource ( "hpc301.rsc", FALSE ) >= 0 )
			{
				if( init_prg() )									/* Variablen init								*/
				{
   				HandleSysGem();
    		}
    	}
    	else
    		form_alert (1, "[3][Error:|Can not Read RSC.][ OK ]" );
    }
    exit_prg();
    ExitGem();
  }
}


/*-----------------------------------------------------------------------*/
/* Initalisierung verschiedener Dinge am anfang des Programms						 */
/* Rckgabe: 0=Fehler aufgetreten, 1=Alles OK														 */

int init_prg ( void )
{
	Pdomain(1);

	Init_SysGem ();
	init_rsc ();
	init_option ();

  SetDeskTopMenu ( menu_tree, handle_menue );	/* Men setzen und anzeigen*/

	outb ( 0, Adr2 );			             			/* Laufwerk init              */
	outb ( 0, Adr3 );
	outb ( 0x20, Adr4 );

	myBPB.recsiz = 0x80;										/* Defaultwert								*/

	return TRUE;
}

/*-----------------------------------------------------------------------*/
/* Initialisiert SysGem																									 */

void Init_SysGem ( void )
{
	SetLanguage      ( FALSE );						/* Deutsche Sprache							 */
	SetUnknownEvent  ( zusatz_event ); 		/* Falls unbekannte Messages komm*/
	SetProgramName   ( "[HPC301]" );
	SetIconifyName   ( "HPC301" );
	SetAlertTitle    ( "|[HPC301]" );
	TellKeyStrokes   ( TRUE );
	SetMonoEditFrame ( TRUE );
	UseRoundButtons  ( TRUE );
	DialPosXY        ( TRUE );
	SetReturn        ( FALSE );
	Enable3D         ( );
}

/*-----------------------------------------------------------------------*/
/* Resourcen init																												 */

void init_rsc ( void )
{
	rsrc_gaddr(R_TREE, MENU, &menu_tree);
	rsrc_gaddr(R_TREE, COPYRIGHT, &copy_tree);
	rsrc_gaddr(R_TREE,BPB_DIALOG,&bpb_tree);
	rsrc_gaddr(R_TREE,FF_INFO,&ff_tree);
	rsrc_gaddr(R_FRSTR,ALERT_SCHREIBSCHUTZ,&alertmsg_tree);	

	NewDialog ( copy_tree );
	NewDialog ( bpb_tree );
	NewDialog ( ff_tree );

#if _MILAN_
  SetText(copy_tree,CHARDWARE,"ISA-Bus");
#else
  SetText(copy_tree,CHARDWARE,"EtherNEC");
#endif
  SetText(copy_tree,CVERSION,VERSIONNR);	  /* Versionsnummer eintragen	 */
  SetText(copy_tree,CDATUM,__DATE__);				/* Versionsdatum eintragen   */
  SetText(copy_tree,SYSGEM,SysGemVerStr(0));	/* SysGem Version eintragen*/

	menu_ienable( menu_tree, MOPTION, DISABLED );

}

/*-----------------------------------------------------------------------*/

void exit_prg ( void )
{
}

/*-----------------------------------------------------------------------*/
/* Menzeile bearbeiten	  																							 */

int handle_menue ( int *msg, int item)
{
	switch (item)
  {
  	case MPROGRAMMINFO:
	 		zeige_copyright (); 
  	break;

		case MOPEN:
			open_dir_window ();
		break;
		case MINFO:
			zeige_BPB ();
		break;
		case MOPTION:
			/*option () */;
		break;
  	case MENDE:													/* Programm beenden										*/
  		return SG_TERM;
  }
	return SG_CONT;
}


/*-----------------------------------------------------------------------*/
/*-----------------------------------------------------------------------*/
/* Zeigt den Copyright-Dialog an																				 */

void zeige_copyright ( void )
{
	WindowDialog('COPY',-1,-1,"Copyright","",FALSE,FALSE,copy_tree,NULL,0,NULL,handle_copyright);
}

/*-----------------------------------------------------------------------*/
/* Bearbeiten der Reaktion auf den Copyrightdialog											 */

int handle_copyright ( int msg, int button, DIALOG_INFO *inf )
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

/*-----------------------------------------------------------------------*/
/*-----------------------------------------------------------------------*/
/* Den BPB der Karte an																				           */

void zeige_BPB ( void )
{
	char ZStr[100];
	
	if ( TestStatus () == EERROR )
	{
		Alert(ALERT_STOP, 1, (BYTE *)alertmsg_tree[ALERT_DRIVE_NOT_OK]);
		return;
	}

	BildBPB ();

	sprintf ( ZStr, "%i", myBPB.recsiz );
	SetText( bpb_tree, BPB_RECSIZ, ZStr);
	sprintf ( ZStr, "%i", myBPB.clsiz );
	SetText( bpb_tree, BPB_CLSIZ, ZStr);
	sprintf ( ZStr, "%i", myBPB.clsizb );
	SetText( bpb_tree, BPB_CLSIZB, ZStr);
	sprintf ( ZStr, "%i", BootS.RES );
	SetText( bpb_tree, BPB_RES, ZStr);
	sprintf ( ZStr, "%i", myBPB.rdlen );
	SetText( bpb_tree, BPB_RDLEN, ZStr);
	sprintf ( ZStr, "%i", myBPB.fsiz );
	SetText( bpb_tree, BPB_FSIZ, ZStr);
	sprintf ( ZStr, "%i", BootS.FAT );
	SetText( bpb_tree, BPB_FAT, ZStr);
	sprintf ( ZStr, "%i", myBPB.fatrec );
	SetText( bpb_tree, BPB_FATREC, ZStr);
	sprintf ( ZStr, "%i", myBPB.datrec );
	SetText( bpb_tree, BPB_DATREC, ZStr);
	sprintf ( ZStr, "%i", myBPB.numcl );
	SetText( bpb_tree, BPB_NUMCL, ZStr);
	
	if ( WriteProtect () )
		strcpy ( ZStr, "Ja" );
	else
		strcpy ( ZStr, "Nein" );
	SetText( bpb_tree, BPB_SCHREIBSCHUTZ, ZStr);

	WindowDialog('BPB',-1,-1,"BPB","",FALSE,TRUE,bpb_tree,NULL,0,NULL,handle_BPB);
}

/*-----------------------------------------------------------------------*/
/* Bearbeiten der Reaktion auf den BPB Dialog     											 */

int handle_BPB ( int msg, int button, DIALOG_INFO *inf )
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


/*-----------------------------------------------------------------------*/

void beep ( void )
{
	Bconout (2, 0x07 /* BEL */);
}