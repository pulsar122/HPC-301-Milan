/*-----------------------------------------------------------------------*/

#include <tos.h>

#include "ff\ff.h"

/*-----------------------------------------------------------------------*/
/* ISA Bus Adressen und I/O Funktionen                                   */

#if _MILAN_
	/* Register zum lesen und schreiben der Daten */
	#define ISA_Adr1 0x310
	
	/* Register zum setzen der Adresse */
	#define ISA_Adr2 0x311
	#define ISA_Adr3 0x312
	
	/* Status Register */
	/*   Bit 5 = Status des Laufwerks 0 = OK, 1 = Fehler  */
	#define ISA_Adr4 0x313
	
	
	/* ISA I/O functions */
	#define inb(port) (*(volatile unsigned char *)(0xC0000000L + (port)))
	#define outb(data, port) *(volatile unsigned char *)(0xC0000000L + (port)) = data;

#else

	/* The basis ISA-Adress is 0x300 */
	
	#define ISA_Adr1 0x0010
	#define ISA_Adr2 0x0011
	#define ISA_Adr3 0x0012
	#define ISA_Adr4 0x0013
	
	/* romport.s */
	unsigned char inb ( long adr );
	void outb ( unsigned char data, long adr );
	
#endif

extern long Adr1, Adr2, Adr3, Adr4;

/*-----------------------------------------------------------------------*/
/* Strukturen	    																									     */

struct Bootsector
{
	int           BPS;
	unsigned char	SPC;
	int		        RES;
	unsigned char	FAT;
	int		        NDIRS;
	int		        SEC;
	unsigned char	MEDIA;
	int		        SPF;
	int		        SPT;
	int           SIDE;
	int           HIDE;
};

/*-----------------------------------------------------------------------*/
/* Prototypen                                                            */

/* laufwerk.c */
extern struct Bootsector BootS;
extern BPB myBPB;
extern FATFS fs;

void Adr2_Adr3_with_int ( unsigned int data );
void Adr4_with_0x20 ( unsigned char data );
void Adr4_and_1 ( void );
int WriteProtect ( void );
int TestStatus ( void );
FRESULT BildBPB ( void );
