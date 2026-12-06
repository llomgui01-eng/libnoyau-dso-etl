
/* Result Sets Interface */
#ifndef SQL_CRSR
#  define SQL_CRSR
  struct sql_cursor
  {
    unsigned int curocn;
    void *ptr1;
    void *ptr2;
    unsigned long magic;
  };
  typedef struct sql_cursor sql_cursor;
  typedef struct sql_cursor SQL_CURSOR;
#endif /* SQL_CRSR */

/* Thread Safety */
typedef void * sql_context;
typedef void * SQL_CONTEXT;

/* Object support */
struct sqltvn
{
  unsigned char *tvnvsn; 
  unsigned short tvnvsnl; 
  unsigned char *tvnnm;
  unsigned short tvnnml; 
  unsigned char *tvnsnm;
  unsigned short tvnsnml;
};
typedef struct sqltvn sqltvn;

struct sqladts
{
  unsigned int adtvsn; 
  unsigned short adtmode; 
  unsigned short adtnum;  
  sqltvn adttvn[1];       
};
typedef struct sqladts sqladts;

static struct sqladts sqladt = {
  1,1,0,
};

/* Binding to PL/SQL Records */
struct sqltdss
{
  unsigned int tdsvsn; 
  unsigned short tdsnum; 
  unsigned char *tdsval[1]; 
};
typedef struct sqltdss sqltdss;
static struct sqltdss sqltds =
{
  1,
  0,
};

/* File name & Package Name */
struct sqlcxp
{
  unsigned short fillen;
           char  filnam[48];
};
static const struct sqlcxp sqlfpn =
{
    47,
    "c:\\sfri1_gap\\devunix\\pilote\\noyau\\noyau_orac.pc"
};


static unsigned long sqlctx = 152426429;


static struct sqlexd {
   unsigned int   sqlvsn;
   unsigned int   arrsiz;
   unsigned int   iters;
   unsigned int   offset;
   unsigned short selerr;
   unsigned short sqlety;
   unsigned int   occurs;
      const short *cud;
   unsigned char  *sqlest;
      const char  *stmt;
   sqladts *sqladtp;
   sqltdss *sqltdsp;
            void  **sqphsv;
   unsigned int   *sqphsl;
            int   *sqphss;
            void  **sqpind;
            int   *sqpins;
   unsigned int   *sqparm;
   unsigned int   **sqparc;
   unsigned short  *sqpadto;
   unsigned short  *sqptdso;
            void  *sqhstv[1];
   unsigned int   sqhstl[1];
            int   sqhsts[1];
            void  *sqindv[1];
            int   sqinds[1];
   unsigned int   sqharm[1];
   unsigned int   *sqharc[1];
   unsigned short  sqadto[1];
   unsigned short  sqtdso[1];
} sqlstm = {10,1};

/* SQLLIB Prototypes */
extern void sqlcxt (void **, unsigned long *,
                    struct sqlexd *, const struct sqlcxp *);
extern void sqlcx2t(void **, unsigned long *,
                    struct sqlexd *, const struct sqlcxp *);
extern void sqlbuft(void **, char *);
extern void sqlgs2t(void **, char *);
extern void sqlorat(void **, unsigned long *, void *);

/* Forms Interface */
static const int IAPSUCC = 0;
static const int IAPFAIL = 1403;
static const int IAPFTL  = 535;
#ifdef _WIN32
extern void sqliem(char *, int *);
#endif

typedef struct { unsigned short len; unsigned char arr[1]; } VARCHAR;
typedef struct { unsigned short len; unsigned char arr[1]; } varchar;

/* cud (compilation unit data) array */
static const short sqlcud0[] =
{10,4146,0,0,0,
};


/*//////////////////////////////////////////////////////////////////////////*/
/* BLOC commun PC pour avoir accès aux TYPEDEF PRO*C. Cela évite d'être		*/
/* obligés de précompiler NOYUTI17.C dans lequel on s'est embêté à enlever	*/
/* tous les EXEC SQL pour en faire un VRAI (C) et afin de ne pas avoir à	*/
/* précompiler à chaque fois NOYUTI17.C pour des modification ne concernant	*/
/* pas le PRO*C.															*/
/*																			*/
/* Par contre, les fichiers													*/
/*	- NoyPROC.pc et															*/
/*	- NoyPROC.h			forment un tout en PRO*C							*/
/* On y a donc regroupé toutes les fonction à "EXEC SQL"					*/
/*																			*/
/* Quand à:																	*/
/*	- NoyTST.pc et NoyTST.h sont des PRO*C, tant que l'on souhaite utiliser	*/
/*    du PRO*C dans le source principal, ce qui n'est pas forcément le cas,	*/
/*    puisque l'on peut se contenter d'utiliser la DLL librairie (dans ce	*/
/*    cas le module principal devient un simple C/H mais qui doit inclure	*/
/*    NoyUti17.h car les typedef doivent exister. Or de + les typedef		*/
/*    utilisant des types ORACLE, il est nécessaire pour que NoyUti17.h		*/
/*    soit "incluable" que ce soit une petit .PC vide que l'on précompile en*/
/*    .H à inclure ce qui est un peu tordu je le concède mais fonctionne	*/
/*    très bien et évite de re précompiler tout source n'ayant pas de PC.	*/
/*//////////////////////////////////////////////////////////////////////////*/
/*//////////////////////////////////////////////////////////////////////////*/
/* ------------------------------------------------------------------------ */
/* inclusion des HEADERS PRO*C												*/
/* ------------------------------------------------------------------------ */
#include <sqlca.h>
#include <sqlda.h>
#include <oraca.h>

#ifndef NULL
	#define NULL  0
#endif
/* ------------------------------------------------------------------------ */
char    sysdate[250];		/* Date système (globale)						*/
/* ------------------------------------------------------------------------ */

/* Comme ce petit PC a pour but de générer un .H avec les simples entêtes	*/
/* déclaratives nécessaire à tout fichier C ou H utilisant les types		*/
/* SQL_CURSOR, SQL_CONTEXT ..., on lui associe le define NOYPROC			*/
/* qui permettra à chaque module de n'inclure qu'une fois les communs		*/
/* car sinon cela ne compile plus.											*/

#define COMMON

