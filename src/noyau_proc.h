/* ======================================================================== */
/* Defines de précompilation selon environnement VAX ou NT:					*/
/* ======================================================================== */
#ifdef WIN32
	/* Pour DLL WIN/XP	*/
	#ifdef TOOLSEXP
		#define DLLSO	__declspec(dllexport)
	#else
		#define DLLSO	__declspec(dllimport)
	#endif
#else
	/* UNIX	*/
	#define DLLSO
#endif
/*//////////////////////////////////////////////////////////////////////////*/
/* Inclusion de NOYUTI (DLLSO export ou import) et internaldesc.			*/
/* Selon que AVANT l'include de NoyProc.h on a posé:						*/
/* - Un #define TOOLSEXP ou													*/
/* - Un #undef  TOOLSEXP on exportera /resp inportera les symbole.			*/
/*//////////////////////////////////////////////////////////////////////////*/
/*//////////////////////////////////////////////////////////////////////////*/

#ifndef NULL
	#define NULL  0
#endif
/*//////////////////////////////////////////////////////////////////////////*/
/* Includes ORCALE.															*/
/*//////////////////////////////////////////////////////////////////////////*/
#include <sqlca.h>
#include <sqlda.h>
#include <oraca.h>
#include <sqlcpr.h>

/* ---------------------------------------------------------------------------- */
char    sysdate[250];		/* Date système (globale)							*/
/* ---------------------------------------------------------------------------- */
#define NOYPROC



