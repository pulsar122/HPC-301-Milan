#include <aes.h>

/*-----------------------------------------------------------------------*/
/* Versionsnummer                                                        */

#define VERSIONNR "0.03"

/*-----------------------------------------------------------------------*/
/* Defines fÅr SysGem                                                    */

#define SetObjX(x,y,z)       ( x[y].ob_x=z )
#define SetObjY(x,y,z)       ( x[y].ob_y=z )


/*-----------------------------------------------------------------------*/
/* Definitonen fÅr Cluster                                               */

#define CLFREE			( 0L)
#define CLLAST			(-1L)
#define CLBAD 			(-2L)
#define CLILLEGAL		(-3L)
#define CLUSED			(-4L)

/*-----------------------------------------------------------------------*/
/* Strukturen	    																									     */

typedef struct 
{
	char name[11];
	char attribut;
	char res[10];
	unsigned int  time;
	unsigned int  date;
	unsigned int  start_cluster;
	unsigned long len;
} DIR_ENTRY;


/*-----------------------------------------------------------------------*/
/* Externe Variablen                                                     */

extern int AVServer;
extern OBJECT *ff_tree;
extern OBJECT **alertmsg_tree;
extern PARAMETER par;												/* Programmparameter			   */

/*-----------------------------------------------------------------------*/
/* Prototypen                                                            */

/* main.c */
void beep ( void );


/* copy.c */
void mc_work_copy ( long win_id, char *src, char *dest );


/* delete.c */
void mc_work_delete ( long win_id );


/* event.c */
void zusatz_event(int *msg);


/* director.c */
void open_dir_window ( void );


/* fat.c */
int dfree( long *frei );
int cluster2sek ( unsigned int cluster );
long get_cluster( unsigned int cluster, unsigned char *buffer );

/* hilfs.c */
void split_filename(char *fullname, char *path, char *name);


/* intel.c */
extern unsigned int bswap16 (unsigned int  x);
extern unsigned long bswap32 ( unsigned long x);


/* option.c */
void init_option ( void );
