#include <string.h>
#include <stdio.h>

#ifndef EOS
#define EOS					'\0'
#endif

/*----------------------------------------------------------------------------*/

void split_filename(char *fullname, char *path, char *name)
{
	char	*str;

	str = strrchr (fullname, '\\');

	if (path != NULL)
		path[0] = EOS;		/* schadet nix */
	if (name != NULL)
		name[0] = EOS;		/* ditto */

	if (str != NULL)
	{
		/* Dateinamen holen */
		if (name != NULL)
			strcpy(name, str+1);

		/* Pfad mit Laufwerk bestimmen */
		if (path != NULL)
		{
			int len =  (short)( str - (char *)fullname + 1);
			
			strncpy(path, fullname, len);
			path[len] = EOS;
		}
	}
}


/*
/*----------------------------------------------------------------------------*/
/* Holt vom Anwender einen Pfad																								*/
/* path :	Adresse wo der eingestellte bergeben wird.													*/
/* Titel:	Adresse der einm”glichen Titel fr die FSL-Box enth„lt							*/
/* ext	: Extension z.B. 'GEN'																								*/

int hole_pfad( char *path, char *Titel, char *ext)
{
	char hol_pfad[256], File[60];
	int i,exit_bttn;
	int ext_fsl;
	long c_wert;

	ext_fsl = GetCookie ( 'FSEL', &c_wert );	/* externe Dateiauswahl testen					*/
	File[0]=EOS;
	strcpy (hol_pfad, path );
	strcat ( hol_pfad, "*." );
	strcat ( hol_pfad, ext );
	if( par.tos_version>=0x0104 || ext_fsl )	/* Mit šberschrift m”glich?				*/
  	i = fsel_exinput ( hol_pfad, File, &exit_bttn, Titel );
	else
	  i = fsel_input( hol_pfad, File, &exit_bttn );	/* Ganz normale Dateiauswahl*/
	if( i==0 )
	{
		Alert( ALERT_NORM, 1, "[3][|Fehler bei der Dateiauswahlbox!][[Abbruch]" );
		return -1;
	}
	SplitFilename ( hol_pfad, path, NULL );
	return exit_bttn;
}
*/