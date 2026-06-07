#include <portab.h>
#include <sys_gem2.h>

#include "global.h"
#include "laufwerk.h"
#include "rsc/hpc301.h"

/*-----------------------------------------------------------------------*/
/* Global variable                                                       */

long Adr1, Adr2, Adr3, Adr4;

/*-----------------------------------------------------------------------*/
/* Interne Variablen																										 */

/*-----------------------------------------------------------------------*/
/* Funktionen  																										       */

/*-----------------------------------------------------------------------*/

void init_option ( void )
{
	Adr1 = ISA_Adr1;
	Adr2 = ISA_Adr2;
	Adr3 = ISA_Adr3;
	Adr4 = ISA_Adr4;
	
}