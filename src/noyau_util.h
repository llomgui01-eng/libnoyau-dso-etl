/*//////////////////////////////////////////////////////////////////////////*/
/* Inclure Comm.pc=>Comm.h pour typedef ORACLE PRO*C indispensable à tout	*/
/* programme utilisant le HEADER NoyUti17.h qui est CENTRAL !				*/
/*//////////////////////////////////////////////////////////////////////////*/
#ifndef COMMON
	#include "noyau_orac.h"
#endif

/* ------------------------------------------------------------------------	*/
/* ENVIRONNEMENT NT															*/
/* ------------------------------------------------------------------------	*/
#ifdef WIN32
	#include "C:\\Program Files\\Microsoft Visual Studio\\VC98\\Include\\stdlib.h"
	#include "C:\\Program Files\\Microsoft Visual Studio\\VC98\\Include\\stdio.h"
	#include "C:\\Program Files\\Microsoft Visual Studio\\VC98\\Include\\string.h"
	#include "C:\\Program Files\\Microsoft Visual Studio\\VC98\\Include\\time.h"
	#include "C:\\Program Files\\Microsoft Visual Studio\\VC98\\Include\\malloc.h"
	#include "C:\\Program Files\\Microsoft Visual Studio\\VC98\\Include\\stdarg.h"
	#include "C:\\Program Files\\Microsoft Visual Studio\\VC98\\Include\\math.h"
	#include "C:\\Program Files\\Microsoft Visual Studio\\VC98\\Include\\io.h"
	#include "C:\\Program Files\\Microsoft Visual Studio\\VC98\\Include\\conio.h"
	#include "C:\\Program Files\\Microsoft Visual Studio\\VC98\\Include\\fcntl.h"
	#include "C:\\Program Files\\Microsoft Visual Studio\\VC98\\Include\\process.h"

	#define LOGDIR  "C:\\SFRI1_GAP\\CMM\\Projet AGAPES P2\\PILOTE\\LOG\\"
	#define COMDIR  "C:\\SFRI1_GAP\\CMM\\Projet AGAPES P2\\PILOTE\\LOG\\"
#else
/* ------------------------------------------------------------------------	*/
/* ENVIRONNEMENT VAX-VMS													*/
/* ------------------------------------------------------------------------	*/
	#include <stdlib.h>
	#include <stdio.h>
	#include <string.h>
	#include <time.h>
	#include <stdarg.h>
	#include <math.h>
	#include <ctype.h>
	#include <unistd.h>
	#include <fcntl.h>
	/* #include <process.h> (Linux: unistd.h) */

	int stricmp(char *st1, char *st2);
	#ifndef __max
	#define __max(a,b) (((a) > (b)) ? (a) : (b))
	#endif
	#define _stricmp strcasecmp
	#define LOGDIR  "./"
	#define COMDIR  "./"
#endif

/*//////////////////////////////////////////////////////////////////////////*/
/* IMPORTS/EXPORTS.															*/
/*//////////////////////////////////////////////////////////////////////////*/
#ifndef NOYPROC
	#include "noyau_proc.h"
#endif

/* ------------------------------------------------------------------------	*/
/* Fonction externe d'allocation de zone de communication ORACLE PRO*C		*/
/* ------------------------------------------------------------------------	*/
extern struct SQLDA *sqlaldt(/*_ void*, int, size_t, size_t _*/ );

/* ------------------------------------------------------------------------	*/
/* DEFINES APPLICATIFS														*/
/* ------------------------------------------------------------------------	*/
#define MAX_ITEMS	250	/* Nombre maximum de colonnes selectionnées			*/
#define OK			0
#define KO			1
#define FIN			2	/* Indicateur de fin pour fichiers/curseurs			*/
#define FILTERED	3

#define YES			1
#define NO			0

#define TRUE		1
#define FALSE		0

#define	NR			2		/* pas de rupture	*/

#define	APPDEF  "DSO"	/* Nom application par défaut si non spécifiée		*/
#define	DEFUSE  "/"		/* User ORACLE par défaut							*/


#define         HAUT		1
#define         BAS			0
#define         GAUCHE		1
#define         DROITE		0

#define			FILT		1
#define			RGCB		2

/* ------------------------------------------------------------------------	*/
/* Définition de la taille maximum des buffers ORACLE.						*/
/* ------------------------------------------------------------------------	*/
#define	 MAXARRAY	12000
/* Indicateur de traces:			*/

/* ------------------------------------------------------------------------	*/
/*#define	 UTI_DBG	 1  Suivi du nombre de lignes lues à l'écran (DEBUG)*/
/* a mettre de préférence sur la ligne de compilation.						*/
/* ------------------------------------------------------------------------	*/
#define	 PRINT_HEURE     1		       /* Heure en début de chaque messsage	*/
/* ------------------------------------------------------------------------	*/
/* GESTION du démarrage des applicatifs:									*/
/* ------------------------------------------------------------------------	*/
#define	WAITIN		0	/* Heure trop tard=>attendre						*/
#define	LAUNCH		1	/* Heure convient=>lancer							*/
#define	NOEXEC		2	/* Ne pas lancer.									*/
#define	KOEXEC		3	/* Erreur stopper exécution							*/
/* ------------------------------------------------------------------------	*/
/* Types de données internes à ORACLE:										*/
/* ------------------------------------------------------------------------	*/
#define	ORA_INT		3	/* NUMBER(n)	=> long		*/
#define	ORA_FLO		4	/* NUMBER(n,p)	=> double	*/
#define	ORA_STR		5	/* VARCHAR2		=> char*	*/


#define DSO_PTR		10
#define DSO_LEC		11
#define	DSO_OBJ		12

#define	ORA_BOO		6
#define	ORA_NUL		-1

/* ------------------------------------------------------------------------	*/
/* Autres types de données (Applicatives):									*/
/* ------------------------------------------------------------------------	*/
#define	GROUP		6	/* OCCURs (début)			*/
#define	ENDGR		7	/* OCCURs (fin)				*/
/* ------------------------------------------------------------------------	*/
/* Autres types internes à ORACLE:											*/
/* ------------------------------------------------------------------------	*/
#define	ORACHAR		1	/* CHAR						*/
#define	ORANUMB		2	/* NUMBER					*/
#define	ORALONG		8	/* LONG						*/
#define	ORAROWI		11	/* ROWID					*/
#define	ORADATE		12	/* DATE						*/
#define	ORACRAW		23	/* RAW						*/
#define	ORALRAW		24	/* LONG RAW					*/
/* ------------------------------------------------------------------------	*/
/* Gestion des WARNINGS & ERREURS:											*/
/* ------------------------------------------------------------------------	*/
#define	WARNOFF 0		/* Warnings lecture inactifs*/
#define	WARNON  1		/* Warnings lecture actifs	*/
#define	WARNERR 2		/* Warnings as Errors		*/	
/* ------------------------------------------------------------------------	*/
/* LONGUEURS maximales:														*/
/* ------------------------------------------------------------------------	*/
#define MAX_VNAME_LEN	30	/* noms de colonnes		*/
#define MAX_INAME_LEN	30	/* noms de binds		*/
#define	STBIG			6001/* Requêtes allouées.	*/
#define	RQNAM			51	/* Noms Requêtes.		*/
/* ------------------------------------------------------------------------	*/
/* NULL_ON:																	*/
/* Selon que l'on veut ou non que les synchros renvoient l'état synchronisé	*/
/* lorsque l'on a que des NULLS de part et d'autre.							*/
/* - Si on le veut, NULL doit être considéré comme > à valeur				*/
/* - Si on le veut pas, NULL doit être considéré comme < à valeur			*/
/* Cela vient du fait qu'ORACLE renvoie en dernier les NULL dans			*/
/* l'ORDER BY. De plus il faut noter que pour ORACLE, NULL!=NULL			*/
/* On va mettre un define pour savoir comment les NULLS seront				*/
/* gérés.																	*/
/* ------------------------------------------------------------------------	*/
#define	 NULL_ON	 1
/* ------------------------------------------------------------------------	*/
/* ENUMS:																	*/
/* Types de lectures possibles:												*/
/* -Par FETCH d'une proc stock: FETCH.										*/
/* -Par lecture de FICHIER: FICHI.											*/
/* -Par lecture mémoire de LISTE ou BTREE (R.A.M.).							*/
/* ------------------------------------------------------------------------	*/
typedef enum {
	FETCH=0,
	FICHI=2,
	LISTE=4,
	FICWR=5,
	MEMRW=6
}TYP_LECT;
/* ------------------------------------------------------------------------	*/
/* LIMITES dans le NOMBRE des OBJETS simultanés:							*/
/* ------------------------------------------------------------------------	*/
#define	MAXCON		30	/* Nombre connexions/curseurs maxi simultanés		*/
#define	MAX_LECT	150	/* Nombre Maxi structures de communication ouvertes	*/
#define	MAX_SORT_COL	50		/* Nombre Maxi colonnes pour fonction SORT	*/

#define	AVL				1		/* C'est une AVL que l'on charge			*/
#define	LIST			0		/* C'est une Simple Liste que l'on charge	*/

/* ------------------------------------------------------------------------	*/
/* CODES définissant les types de REQUETES possibles:						*/
/* ------------------------------------------------------------------------	*/
#define INSERT	3
#define SELECT	4
#define UPDATE	5
#define DELETD	9
/* ------------------------------------------------------------------------	*/
/* CODES définissant les Autres REQUETES possibles:							*/
/* ces codes sont pour l'instant désactivés car les defines provoquent une	*/
/* définition multiple (voir pourquoi).										*/
/* ------------------------------------------------------------------------	*/
#define CREATE_TABLE				1
#define SET_ROLE					2
#define DROP_ROLE					6
#define DROP_VIEW					7
#define DROP_TABLE					8
#define CREATE_VIEW					10
#define DROP_USER					11
#define CREATE_ROLE					12
#define CREATE_SEQUENCE				13
#define ALTER_SEQUENCE				14
#define DROP_SEQUENCE				16
#define CREATE_SCHEMA				17
#define CREATE_CLUSTER				18
#define CREATE_USER					19
#define CREATE_INDEX				20
#define DROP_INDEX					21
#define DROP_CLUSTER				22
#define VALIDATE_INDEX				23
#define CREATE_PROCEDURE			24
#define ALTER_PROCEDURE				25
#define ALTER_TABLE					26
#define EXPLAIN						27
#define GRANT						28
#define REVOQUE						29
#define CREATE_SYNONYM				30
#define DROP_SYNONYM				31
#define ALTER_SYSTEM_SWITCH_LOG		32
#define SET_TRANSACTION				33
#define PL_SQL_EXECUTE				34
#define LOCK_TABLE					35
#define RENAME						37
#define COMMENT						38
#define AUDIT						39
#define NOAUDIT						40
#define ALTER_INDEX					41
#define CREATE_EXTERNAL_DATABASE	42
/*#define CREATE_EXTERNAL_DATABASE	43*/
#define CREATE_DATABASE				44
#define ALTER_DATABASE				45
#define CREATE_ROLLBACK_SEGMENT		46
#define ALTER_ROLLBACK_SEGMENT		47
#define DROP_ROLLBACK_SEGMENT		48
#define CREATE_TABLESPACE			49
#define ALTER_TABLESPACE			50
#define DROP_TABLESPACE				51
#define ALTER_SESSION				52
#define ALTER_USER					53
#define COMMIT						54
#define ROLLBACK					55
#define SAVEPOINT					56
#define CREATE_CONTROL_FILE			57
#define ALTER_TRACING				58
#define CREATE_TRIGGER				59
#define ALTER_TRIGGER				60
#define DROP_TRIGGER				61
#define ANALYZE_TABLE				62
#define ANALYZE_INDEX				63
#define ANALYZE_CLUSTER				64
#define CREATE_PROFILE				65
#define DROP_PROFILE				66
#define ALTER_PROFILE				67
#define DROP_PROCEDURE				68
#define ALTER_RESOURCE_COST			70
#define CREATE_SNAPSHOT_LOG			71
#define ALTER_SNAPSHOT_LOG			72
#define DROP_SNAPSHOT_LOG			73
#define CREATE_SNAPSHOT				74
#define ALTER_SNAPSHOT				75
#define DROP_SNAPSHOT				76
/* ------------------------------------------------------------------------	*/
/* ------------------------------------------------------------------------	*/
/* TYPES de DONNEES:														*/
/* ------------------------------------------------------------------------	*/
/* ------------------------------------------------------------------------	*/

/* ------------------------------------------------------------------------	*/
/* Type de données représentant un CURSEUR avec sa connexion indépendante.	*/
/* ------------------------------------------------------------------------	*/
typedef struct SCURSOR{
	SQLDA			*bind_dp;		/* Bind variables d'entrée de la requête*/
	SQLDA			*select_dp;		/* Colonnes selectionnées (describe)	*/
	SQL_CURSOR		cur;			/* Curseur variable						*/
	char			*DynStmt;		/* Requete associée au curseur			*/
	char			username[20];	/* Loggin name de connexion				*/
	char			password[20];	/* PassWord (crypté après connexion)	*/
	char			instance[100];	/* Instance ORACLE						*/
	sql_context		ctx;			/* Contexte du curseur					*/

	struct XPGEN	*refgen;		/* Référence à l'objet Application		*/
	struct LECT		*reflec;		/* Référence à objet de communication	*/
	char			table[100];		/* stockage nom table du curseur		*/
	long			typreq;			/* Type d'accès Fetch, Fic, Btree, List	*/
}SCur;
/* ------------------------------------------------------------------------	*/
/* Définition d'un type de données pour stocker les informations relatives	*/
/* aux différentes tâches ou sous-programmes de l'application.				*/
/* On y stockera notamment des infos relatives au nom, à la fonctionnalité,	*/
/* à la durée...															*/
/* Par la suite, on pourra s'en servir pour stocker d'autres informations.	*/
/* Les durées d'exécution permettront d'afficher des informations utiles au	*/
/* "TUNNING" de l'application dans les fichiers de sortie (LOG...), voire	*/
/* d'informer des tables de statistiques applicatives dans ORACLE.			*/
/* Les tâches sont "emboîtables" pour former tâches et sous-tâches.			*/
/* ------------------------------------------------------------------------	*/
typedef struct TASK{
	char	TaskName[50];	/* Nom de la tâche						*/
	time_t	BeginTime;		/* DateHeure de début					*/
	time_t	EndTime;		/* DateHeure de fin						*/
	int		niveau;			/* Niveau (zéro=+générale)				*/
	double	ellapsed;		/* Durée une fois terminée				*/
	char	DateDebut[100];	/* DateHeure Début sous forme lisible	*/
	char	DateFin[100];	/* DateHeure Fin sous forme lisible		*/
	short	codret;			/* Code Retour OK=0, et autres.			*/
	char	status[20];		/* A vérifier.							*/
}UTI_TASK;
/* ------------------------------------------------------------------------	*/
/* DEFINITION d'une structure de connexion multiple							*/
/* Cette structure représente l'Applicatif. A elle seule elle contient la	*/
/* majeure partie des informations nécessaires en tout point du programme,	*/
/* ce qui explique que dans la plupart des cas c'est quasiement le seul		*/
/* paramètre à passer aux fontions. Cela représente un gain de performances */
/* pour des raisons évidentes de pile (1 seul pointeur), et de plus permet	*/
/* d'orienter la LIB à la "façon Objet" même s'il s'agit de (C) ANSI		*/
/* ------------------------------------------------------------------------	*/
typedef struct XPGEN {
	struct LISTE    *lsparm;
	
	/* Paramêtres de connexion générale:									*/
	/* En effet, on peut avoir plusieurs connexion simultanées sur divers   */
	/* comptes et base, ce qui fait que l'on a les infos de connexion au	*/
	/* niveau des curseurs.													*/
	/* Cependant, en entrée du programme principal, on aura en paramêtre	*/
	/* soit "/" (connexion par défaut), soit 3 paramêtres de connexion.		*/
	/* Il s'agit ici de la CONNEXION PRICIPALE, désignant en fait			*/
	/* l'utilisateur qui est sensé lancer l'exécutable.						*/
	/* C'est à ce niveau que l'on stockera les infos du USER "propriétaire" */
	char	Executabl[100];
	char	NomModule[50];
	char	MainUname[20];
	char	MainPassw[20];
	char	MainInsta[100];

	char	DatTrt[20];					/* date de debut mois traitement.	*/
	char	DatNxt[20];					/* date de debut mois suivant.		*/
	
	/* Contient toutes les informations locales à l'appicatif sous forme	*/
	/* de BTREE d'objets applicatifs de la forme:							*/
	/* - ID		: clé														*/
	/* - Type	: pseudo structure, ORA_INT LONG DOUBLE, pointeurs divers	*/
	/*            et même AVLS.												*/
	/* Ainsi on pourra aller chercher un objet applicatif rapidement dans	*/
	/* une règle de gestion.*/
	struct AVLTree	*Infos;

	char	*libelle;	/* pointe sur le nom exact du fichier correspondant	*/
						/* au traitement courant:							*/
	char	appn[255];
	char	flog[255];
	char	fbad[255];
	char	ferr[255];
	FILE	*log;
	FILE	*bad;
	FILE	*err;
	/* Multiples connections pour Synchro multiples Fetchs:					*/
	SCur	*Curs[MAXCON];
	short	nbcnx;
	
	/* TbLect: Maintient liste des structures de lectures/écriture ouvertes	*/
	/* En effet, on a pas forcément de synchro pour maintenir une liste,	*/
	/* donc, ainsi, qq soit l'utilisation, on a à tout momment une liste des*/
	/* structures de lecture/écriture ouvertes càd "actives".				*/
	struct	LECT	*TbLect[MAX_LECT];
	short	nlect;
	short	codret;			/* Code Retour Applicatif						*/
	
	/* Pile des temps de traitements intermédiaires:						*/
	/* Il s'agit d'une liste de structures de type UTI_TASK.				*/
	/* q'on la gère ou non, elle est à disposition.							*/
	struct LISTE	*LsTasks;
	
	/* La procédure d'initialisation de l'Application fera le chargement    */
	/* de la liste des tables du USER PRINCIPAL dans une liste chaînée:		*/

	/* Les 2 objets suivants servent au suivi automatique des traitements	*/
	struct LISTE    *LstTBSuivTrt;
	struct LISTE    *LstNmSuivTrt;
	int   traceon;
}DSO_xGen ;

/* ------------------------------------------------------------------------	*/
/* Module de traitement tel que défini dans le modèle conceptuel de suivi	*/
/* des traitements et tel qu'il est chargé depuis le référentiel de la base */
/* de suivi.																*/
/* ------------------------------------------------------------------------	*/
typedef struct SMODULE{
	char *nom_objet;
	char *type_objet;
	char *module;
	char *typ_trt;
	char *libelle;
	char *periodicite;
}MODULE;
/* ------------------------------------------------------------------------	*/
/* Structure encapsulant les fichiers système. Des champs utiles ont étés	*/
/* Ajoutés à ceux présents dans les structures C FILE (struct system file).	*/
/* ------------------------------------------------------------------------	*/
typedef struct SFIC{
	long	NbEnreg;		/* Nombre de lignes lues	*/
	FILE	*hFichier;		/* Handle					*/
	char	nomfic[255];	/* Nom sans le répertoire.	*/
	char	nomrep[255];	/* Nom du répertoire		*/
	char	nomtot[255];	/* Nom complet.				*/
}s_Fichier;



/* ------------------------------------------------------------------------	*/
#define MAXRUPT 10      /* Nombre maxi de champs pour les ruptures:			*/
#define RUPTOF  0		/* Pas de rupture									*/
#define RUPTON  1		/* Signife qu'il y a rupture						*/
#define RUPTOR  2		/* Rupture su un au moins des champs.				*/
#define RUPTQQ  3		/* Contrairement à RUPTOR, RUPTQQ signifie que l'on	*/
						/* ne se soucie pas du champs: il ne change pas		*/
						/* l'évaluation.									*/

#define MAXEVNT		 3	/* Nombre max d'evnt de synchro						*/
#define MAX_FILTERS	100	/* Nombre maxi filtres (ligne) pour 1 strut lect/ecr*/

/* ------------------------------------------------------------------------	*/
/* Tableau de masques des ruptures RUPTON; RUPTOR ...						*/
/* et qui génère des actions si ce masque est vérifié.						*/
/* ------------------------------------------------------------------------	*/
typedef int MASK[MAXRUPT];

/* ------------------------------------------------------------------------	*/
/* type de données pour décrire fonction de réaction lors de rupture		*/
/* ------------------------------------------------------------------------	*/
typedef int (*UTI_FCTRUPT)(struct LECT *l, int evS);
/* ------------------------------------------------------------------------	*/
/* type de données pour décrire fonction de règle de gestion				*/
/* ------------------------------------------------------------------------	*/
typedef int (*UTI_PFCTRG) (struct LECT *l, int evS, long j);

/* ------------------------------------------------------------------------	*/
/* Définition d'un type filtre (niveau LIGNE conditions sur colonnes).		*/
/* Les conditions sont définies en clair sous forme de texte,				*/
/* (voir user doc) et peuvent être complexes et être définies à l'aide de	*/
/* multiples sources de données et cobinées avec des OR des NOT des AND ...	*/
/* L'analyse de la chaîne de caractères représentant cette condition est	*/
/* faite à la création du filtre (idem voir user doc), remplissant ainsi	*/
/* automatiquement l'arbre syntaxique dont la racine est stockée dans:		*/
/* 'struct wh* Filtre'.														*/
/* Name et Id sont aussi déterminés à la création du filtre: il s'agit resp	*/
/* du nom donné au filtre par l'utilisateur/programmeur de la librairie,	*/
/* ainsi que son identifiant, qui peut être égal au nom, mais qui doit être	*/
/* unique au sein de l'ensemble des filtres de l'application.				*/
/* ------------------------------------------------------------------------	*/
typedef struct Filter{
	char	Id[100];		/* Id du filtre (peut être=au nom)				*/
	char	Name[100];		/* Nom donné au filtre							*/
	char	instruc[STBIG];	/* texte du filtre								*/
	long	filtered;		/* Nombre de lignes filtrées					*/
	struct	wh*	Filtre;		/* Adresse du filtre arbre syntaxique précompilé*/

	/* Addresse d'un fonction spécifique qui filtrera ou non la ligne		*/
	/* ou NULL. C'est la fonction FilterLINE qui posera ce pointeur			*/
	UTI_PFCTRG	pFctFiltre;

	/* -------------------------------------------------------------------- */
	/* Type d'objet puisque l'on regroupe sous l'appelation FILTRE en fait	*/
	/* tous les objets effectuant:											*/
	/* - Soit un filtrage des données (de la ligne).						*/
	/* - Soit l'appel d'une règle de gestion/Callback						*/
	/* Le point commun étant le fait de faire quelque chose lorsque la		*/
	/* condition est vérifiée.												*/
	/*																		*/
	/* Ce sera soit FILT (1) soit RGCB (2)									*/
	/* -------------------------------------------------------------------- */
	int		type;
}UTI_FILTER;




/* ________________________________________________________________________ */
/* ------------------------------------------------------------------------	*/
/* A faire: faire de TreeCond un talbleau, et permettre au structures de	*/
/* lecture de changer de format FmtI[] en cours de lecture, ainsi on peut	*/
/* lire et écrire plusieurs type de requêtes, lecture en une seule passe.	*/
/* Du coup, RGFilterFile, changera de gestion.								*/
/* Remarque: cela n'empêche pas le loader d'effectuer cette tâche, mais il	*/
/* le fait en plusieurs passes.												*/
/* ________________________________________________________________________ */
/* ------------------------------------------------------------------------	*/

/* ------------------------------------------------------------------------	*/
/* Definition d'une structure de definition du type de lecture/ecriture.	*/
/* generique:																*/
/* Cela regroupe aussi bien des requètes que des lectures sur fichiers, SGBD*/
/* C'est la structure centrale de la librairie.								*/
/* ------------------------------------------------------------------------	*/
typedef struct LECT{
	s_Fichier	*Handle;		/* handle de fichier de Lecture:			*/
	TYP_LECT	TypeLecture;    /* FETCH ou FICHI							*/
	DSO_xGen	*pGen;
	long		NbLigne;
	/* Pointeur sur la methode de lecture par FETCH ou par FICHIER selon    */
	/* La manière dont a ete initialise le membre TYP_LECT de la structure. */
	int	(*FetchOrRead)(struct LECT *pTLect);
	int	(*UpdatOrWrit)(struct LECT *to, int evnS, int status);
	/* Pointeur de méthode de transformation après bloc mais avant			*/
	/* conversion: le PostFetch prépare le bloc de données. Il peut notament*/
	/* servir par exemple à charger des arbres référentiels ou tout autre	*/
	/* traitement sur les lignes AVANT les appels éventuels à Convert()		*/
	int	(*PostFetch)(struct LECT *pTLect);
	int	(*PostTrans)(struct LECT *pTLect);

	UTI_PFCTRG	WHEN;		/* Pointeur de méthode de filtre (fichier)		*/
	int			Nchp;		/* Nombre de champs a lire.						*/
	int			NfmtI;		/* Nombre fmt en lecture.						*/
	int		NfmtO;			/* Nombre fmt en ecriture.						*/
	short	NWarnErr;		/* Que fait on lorsque le Nelt ne colle pas.	*/
	short	LWarnErr;		/* Que fait on lorsque le Lng ne colle pas		*/
							/* et que malgre tout il y a un Sep.			*/
	struct	TYPI	*FmtI;	/* Tableau de format de lecture(genre .fmt)		*/
	struct	TYPO	*FmtO;	/* Tableau de format de lecture(genre .fmt)		*/

	void	**SrcMem;		/* HANDLE MEMOIRE pour tableaux					*/
	long	MemOffset;		/* MEMOIRE comme pour FIC il faut 1 compteur	*/
	long	Ndatas;			/* Nombre de lignes du tableau peut être>MAXARRA*/

	void	***Data;		/* Structure Receptrice des données lues		*/
	int		Curline;		/* Position dans le Buffer des structures		*/
	int		Nbuf;			/* nombre d'elts significatifs chargés ds buffer*/
	int		Maxbuf;			/* nb maxi chargés par un fetch pour cette Lect */

	char	*tampon;
	char	*buffer;
	int		nglu;
	/* Gestion des connexions multiples:    */
	int		cnx;
	int		poslect;

	/* Gestion des ruptures:												*/
	void	***SDat;			/* tampon sauvegrd lecture précédente		*/
	short	LastSD[MAXEVNT];	/* tableau d'indicateur=1 si on a chargé	*/
								/* qq chose dans SDat pour l'evnt de		*/
								/*Synchro n° e 0 sinon.						*/

	int		NRupt;				/* Nombre de chps de rupture				*/
	short	TbRupt[MAXRUPT];	/* Flags Ruptures:							*/
	int		*OrdeRupt;			/* N° des champs de rupture dans l'ordre	*/
	MASK	*MaskRupt;			/* tableau de masques de ruptures.			*/
	short	Nevnt;				/* tableau des évènements pour chaque		*/
	UTI_FCTRUPT		*EvnRupt;	/* masque de rupture vérifié.				*/

	short	op[MAXRUPT];		/* Pour chaque calcul automatique, on stocke*/
								/* l'opération SUM, CNT, CUM, INI ou AXI.	*/
	int		CalcAuto[MAXRUPT];	/* Pour chaque calcul automatique, on stocke*/
								/* l'indice de la variable correspondante	*/
								/* et créé en fin de structure de lecture et*/
								/* ce afin de savoir comment les référencer	*/
								/* lors de l'appel des CallBacks "Autos"	*/
	short	NevtAuto;			/* Nombre de variables à calculer de façon	*/
								/* automatique et stockées dans les talbeaux*/
								/* op[] et CalcAuto[].						*/


	short	status;				/* Status de la lecture individuelle		*/
								/* OK FIN ou KO:							*/
	char	*ReqName;

	/* Partie Loader:														*/
	/* Racine de l'arbre syntaxique: ce champ n'est valable que pour		*/
	/* les structures de lecture participant au Loader:						*/
	struct	wh	*TreeCond;
	
	/* Le champ CTLLink sert dans les structures de lecture et		*/
	/* d'écriture du LOADER:										*/
	/*																*/
	/* Dans les structures d'écriture:								*/
	/* Lorsque l'on doit décider de transférer ou non la dernière   */
	/* ligne lue vers le buffer d'écriture, on doit savoir quelle   */
	/* est la structure de lecture associée pour tester le flag		*/
	/* VRAI/FAUX issu de l'analyse de l'arbre syntaxique et de		*/
	/* la ligne lue. Or pour l'instant, le Loader associe une UNIQUE*/
	/* structure de lecture par TABLE du Loader. Du coup, à			*/
	/* l'analyse du fichier CTL et lorsque l'on crée les structures */
	/* de lecture et d'écriture du Loader, on stocke l'indice de la */
	/* structure de lecture associée à la structure d'écriture dans */
	/* la table.													*/
	/* Remarque: on aurait aussi pu procéder différement, car dans  */
	/* la fonction CopyDatToBind, on peut avoir plusieurs sources de*/
	/* lecture différentes pour alimenter la buffer d'écriture. On  */
	/* a donc une boucle, qui pour chaque champ d'écriture FmtO,    */
	/* récupère l'indice de la structure de lecture associée à la   */
	/* colonne (expression to->FmtO[i].poslect).					*/
	/* Donc, si l'on décide que pour une table donnée du Loader, les*/
	/* colonnes peuvent être alimentées par des sources différentes */
	/* (plusieurs fichiers différents par table), on pourrait se    */
	/* passer de ce champ. MAIS alors, pour que la ligne courrante  */
	/* doive être écrite, il faudrait tester TOUS les champs		*/
	/* verified de chaque source de lecture. De plus, il faudrait   */
	/* une syntaxe dans le fichier CTL pour spécifier de quelle		*/
	/* source provient tel ou tel champ. En plus, il faudrait une   */
	/* règle de SYNCHRONISATION des sources de lecture participant  */
	/* au chargement d'une même table.								*/
	/*																*/
	/* Dans les structures de lecture:								*/
	/* CTLLink est alors un lien vers la structure d'écriture		*/
	/* correspondante qui sert simplement à savoir quelle structure	*/
	/* d'écriture utiliser conjointement à la structure de lecture.	*/
	struct  LECT    *CTLLink;
	/* remarque: on a un relation (1,1) entre les structures du CTL */
	/* mais cela ne signifie pas que l'on ne peut pas écrire dans   */
	/* plusieurs tables différentes avec un seul fichier. Simplement*/
	/* on ouvre autant de fois que necéssaire le fichier en lecture.*/
	
	FILE	*Bad;
	FILE	*Dis;
	/* Le paramètre MODE indique ce que l'on doit faire lorsqu'une  */
	/* ligne est rejettée à cause d'une ERREUR ORACLE. On peut:		*/
	/* - Reprendre le chargement à la ligne suivante de celle ayant	*/
	/*   provoqué l'erreur.											*/
	/* - Arrêter tout.												*/
	/* - Continuer simplement en rejettant le buffer contenant la   */
	/*   C'est alors tout le buffer courrant qui sera DUMPE dans le */
	/*   fichier BAD.												*/
	short   MODE;

	short   nHead;	/* Nombre de lignes à ignorer en début fichier	*/
	short   nTail;	/* Nombre de lignes à ignorer en fin fichier	*/
	/* Liste de filtres de règles de gestion permettant de rejetter */
	/* Ou de traiter le façon spécifique une ligne possédant la		*/
	/* structure adéquate (contrairement aux lignes rejettés dans un*/
	/* Loader. Ces règle typiquement, interviendront comme filtres  */
	/* à l'écriture.												*/
	UTI_FILTER	*Filtres[MAX_FILTERS];	/* filtres niveau ligne		*/
	short	nfilters;					/* nombre de flitres		*/

	int		SyncOrder;		/* adresse du n° de source si appartient*/
							/* à une synchro et null sinon. Cela    */
							/* permet avec juste une structure de   */
							/* lecture de savoir si elle fait partie*/
							/* de la synchro, et d'accéder à ses    */
							/* paramètres.							*/
	struct SYNC		*refsync;/* référence de synchro si existe		*/
	struct LISTE	*memlist;/* Pour les sources mémoires.			*/
	struct AVLTree	*avl;	 /* Arbre AVL alternative à memlist		*/

	/* tableau de positions représentant la clé d'index mémoire		*/
	short			*mempos;
	short			nmempos; /* nombre d'elts du tableau			*/
	sql_context		refctx;

}UTI_LECT;

/* ------------------------------------------------------------------------	*/
/* Description du format et nom de donnée en entrée:						*/
/* ------------------------------------------------------------------------	*/
typedef struct TYPI{
	short	posI;	/* Position de référence si le champ est "calculé"      */
					/* par rapport à un autre champ d'une autre				*/
					/* structure ou de la même. < 0 si ne se réfère à       */
					/* aucune autre variable.								*/
	int		poslect;/* position de la source de référence (pour une			*/
					/* "calculée") dans la liste globale des sources de     */
					/* lecture.												*/
	short	Type;	/* type de la donnee à lire:							*/
	int		Lng;	/* longueur de la donnee a lire en caracteres:			*/

	/* Pointeur de méthode de conversion:									*/
	int	(*Convert)(UTI_LECT *pTLect, int elt, long curline);

	char	*Sep;	/* Separateur du champ:									*/
	char	*Name;	/* Nom de la colonne ou du champ.						*/
	short	Suiv;	/* et indice de reprise pour ENDGR.						*/
	
	/* Champ spécifiques pour les expression SQL dans SQLLOADER:			*/
	/* Ce champ ne sert que dans la phase préparatoire du LOADER, aussi, il */
	/* n'aura pas besoin d'être recopié et géré dynamiquement dans la		*/
	/* création de la source de lecture.									*/
	char	*SQLExpr;
}UTI_TYPI;

/* ------------------------------------------------------------------------	*/
/* Description du format de la donnée en Sortie:							*/
/* ------------------------------------------------------------------------	*/
typedef struct TYPO{
	short	posO;			/* Position de sortie (si < 0 pas de sortie)	*/
							/* ou position de BindVar dans cas des requêtes	*/
							/* dans ce cas c'est la pos dans la struc source*/
	int		poslect;		/* position de source dans la liste globale des */
							/* sources. Source possédant la bind à écrire	*/
	short	Type;			/* type de la donnee à lire:					*/
	int		Lng;			/* longueur de la donnee a lire en caracteres:	*/
	/* Pointeur de methode d'affichage:										*/
	short	(*Affich)(UTI_LECT *pTLect, FILE *ficout, short elt);
	char	*Sep;			/* Separateur de sortie du champ:				*/
	char	*Name;			/* Nom de la colonne ou du champ.				*/
	short	Leng;			/* Nombre de digits								*/
	short	Prec;			/* nb de decimales								*/
}UTI_TYPO;


/* ------------------------------------------------------------------------	*/
/* Valeurs pour TypPos:														*/
/* Ce sont les modes de gestion des séparation de champs.					*/
/* liées aux évaluations d'arbres syntaxiques dans les loaders et lectures.	*/
/* ------------------------------------------------------------------------	*/
#define	NOSEPARATOR     0	/* Par position de caractère sur ligne texte	*/
#define	CHSEPARATOR     1	/* Par n° de champ avec un séparateur unique	*/
#define	FIELDSNAMES     2	/* Par le nom du champ pseudo-structure.		*/
#define	FIELDSLISTS		3	/* Par comparaison clé composite et AVL			*/
#define	ALLTRUE			4	/* Cas dummy TRUE								*/

/* ------------------------------------------------------------------------	*/
/* Nombre Maxi de clauses WHEN dans les Loaders:							*/
#define MAXWHEN	 32
/* ------------------------------------------------------------------------	*/
/* ------------------------------------------------------------------------	*/
/* Structure de condition pour les SQLLoader								*/
/* ------------------------------------------------------------------------	*/
typedef struct wh{
	int		PosTst;	/* Position en caractères ou en champ de l'élément TEST */

	/* TypPos peut prendre les valeurs suivantes:							*/
	/* - NOSEPARATOR:														*/
	/* - CHSEPARATOR:														*/
	/* - FIELDSNAMES:														*/
	/* - FIELDSLISTS: nouveau créé pour gérer les comparaisons de clés		*/
	/*                composites recherchées dans un AVL.					*/
	int		TypPos;

	char	NomChp[30];
	/* si CHAMP=> position en n° de champ dans fichier						*/
	/* valeur constante qui déclenche le chargement par WHEN				*/
	char	ValTst[100];
	int		verified;       /* VRAI si condition verifiée pour cette ligne.	*/

	struct	wh	*pere;
	struct	wh	*filg;
	struct	wh	*fild;

	/* Si SEPARATOR, on pointe pour la RACINE uniquement sur le     */
	char    *Sep;
	/* Séparateur de CTL:											*/

	/* Opérateur logique binaire OR AND...									*/
	/* Sert à l'évaluation logique des 2 Nodes fils. Par exemple:			*/
	/* Fils Gauche OR fils Droit (VARI ou FAUX).							*/
	/* Cet opérateur n'intervient donc pas au même niveau que le champ		*/
	/* Operator et n'est pas de la même nature (logique binaire) dans		*/
	/* l'arbre syntaxique.													*/
	char    op[10];
	
	/* Opérateur relationnels (=, <, >, !=, ...								*/
	/* Est actif au niveau même d'un Node. C'est à dire qu'il sert à		*/
	/* l'évaluation de l'expresion logique (VRAI ou FAUX) au niveau de		*/
	/* PosVar et TstVar (stocké dans verified = VRAI ou FAUX).				*/
	char    Operator;

	/* -------------------------------------------------------------------- */
	/* Ce qui suit ne sert qu'au filtre hors SQLLoader: des regles de		*/
	/* gestion sont contrôllées par ligne au momment de CopyDatToBind,		*/
	/* alors que le loader filtre											*/
	/* à la lecture du fichier, les lignes pouvant être hétérogènes.		*/

	/* PosVar est toujours une variable au sens pseudo-structure et ayant	*/
	/* une valeur renseignée. La comparaison avec TstVar se fera soit avec	*/
	/* TstVar constante, soit TstVar également une pseudo-structure.		*/
	UTI_TYPO	*PosVar;
	int			nkey;		/* nombre d'elts de PosVar.						*/
	/* Dans le cas ou ce n'est pas un SQLLoad, mais une règle de Gestion	*/
	/* multi-sources, definit la source de l'operation de comparaison.		*/

	/* TstVar: c'est la valeur à comparer:									*/
	/* - soit une constante (dans ce cas TstVar->Name est vide)				*/
	/* - soit une autre variable (dans ce cas TstVar->Name est renseignée)	*/
	/* - Dans le cas d'une recherche AVL avec une clé, on pourra pas exemple*/
	/*   mettre simplement "#" dans le nom de variable ce qui fera tout de	*/
	/*   suite comprendre que l'on a affaire à une source de lecture		*/
	/*   spéciale. Dans ce cas on aura poslec qui sera simplement l'indice	*/
	/*   de l'AVL dans lequel la recherche se fera.							*/
	UTI_TYPO	TstVar;
    /* Dans ce même cas, le membre de droite à comparer peut être aussi une	*/
	/* variable lue et non une constante.									*/
}When;

/* ------------------------------------------------------------------------	*/
/* Mode de chargement: correspond au champ MODE des structures d'écriture	*/
/* du LOADER.																*/
/* EXIT_ON_ERROR: on ne réessaye pas les lignes suivantes et on sort en		*/
/* erreur du loader et on EXIT du programme.								*/
/* CANCEL_BLOCK: on continue, mais on vide le buffer dans le fichier BAD, et*/
/* aucune des lignes du buffer contenant la ligne incriminée ne sera chargée*/
/* CANCEL_LINE: on écrit la ligne incriminée dans le fichier BAD et on		*/
/* reprend à la ligne suivante.												*/
/* TRY_TO_UPDATE: si l'erreur est une erreur de duplicate key, la ligne sera*/
/* stockée dans le buffer d'une structure d'écriture de type UPDATE. Cette	*/
/* option est compliquée à gérer et ne sera pas mise à disposition pour		*/
/* l'instant: elle nécessite en effet, de créer 2 structures d'écriture par	*/
/* table (clause WHEN du fichier CTL), une pour INSERT et une pour UPDATE,	*/
/* et de générer outre une requête INSERT, une requête UPDATE adhoc. Il faut*/
/* ensuite surveiller le code erreur de l'insertion et transférer la ligne	*/
/* incirminée du buffer d'insert au buffer d'UPDATE lorsque le problème est	*/
/* du à la clé primaire.													*/
/* ------------------------------------------------------------------------	*/
#define	 EXIT_ON_ERROR   0
#define	 CANCEL_BLOCK    1
#define	 CANCEL_LINE	 2
#define	 TRY_TO_UPDATE   3

static short DefaultMode = EXIT_ON_ERROR;

/* ------------------------------------------------------------------------	*/
/* definition d'un type pointeur sur fonction de comparaison pour synchro	*/
/* qui doit renvoyer 1=synchro 0=inférieur.									*/
/* La fonction compare deux UTI_LECT* dont l'un est le maitre				*/
/* On passe des indices.													*/
/* ------------------------------------------------------------------------	*/
typedef int   (*UTI_FCTSYNC)(struct SYNC *S, int i, int j);

/* ------------------------------------------------------------------------	*/
/* Action de l'évènement: prend une information de synchro. Comme cette		*/
/* dernière possède les pointeurs de lecture ainsi donc que les structures	*/
/* de lecture... elle est à même de déclencher par exemple l'écriture des	*/
/* données lues (et éventuellement modifiées) dans un fichier...			*/
/* ------------------------------------------------------------------------	*/
typedef short   (*UTI_FCTACTI)(struct SYNC *S);


#define MAXSYNC MAXCON+8	/* Nombre d'éléments de synchro maximum		*/

#define	ASC				1		/* Tri ascendant pour la colonne concernée	*/
#define	DESC			0		/* Tri descendant pour la colonne concernée	*/
#define	BINF			2
#define	BSUP			3

#define	AVLEDIT		0		/* Comportement RANGE pour INSERT et DELETE	*/
#define	AVLFIND		1		/* Comportement RANGE pour recherche		*/

#define SYNCHRO	 1			/* les sources sont synchronisées			*/
#define SYNCINF	 0			/* le maître est inférieure aux esclaves	*/
#define SYNCSUP	 2			/* le maître est supérieur aux esclaves		*/
#define SYNCNUL	 3

#define INACTIV	 0			/* Flag d'activation d'action (CallBack) OFF*/
#define ISACTIV	 1			/* Flag d'activation d'action (CallBack) ON	*/


/* ------------------------------------------------------------------------	*/
/* Definition d'un type de donnee pour les évènements de SYNCHRO			*/
/* Un évènement est un tableau de Sy->ns triplet au maximum     où chaque	*/
/* triplet contient:														*/
/* - l'indice de la source n°i												*/
/* - l'indice de la source n°j												*/
/* - la valeur du flag pour ce couple (SYNCHRO, SYNCINF, SYNCSUP).			*/
/*																			*/
/* Remarques:																*/
/* => Pour ns sources:														*/
/* => Il n'est besoin que ns-1 triplets le ns ième étant déduit par			*/
/*    transitivité.															*/
/* => Il existe nboper puissance ns-1 évènements disjoints (complémentaires)*/
/*    partitionnant l'ensemble des évènements possible, avec nboper=3, car	*/
/*    il y a 3 opérateurs >,<,= (SYNCHRO, SINCSUP, SINCINF)					*/
/* => Soit 3 puissance 1 = 3 pour 2 sources, et 3 puissance 2 = 9 pour 3	*/
/*    sources. Ce qui ne signifie pas que l'on est obligés de tous les		*/
/*    traiter.																*/
/* ------------------------------------------------------------------------	*/
typedef struct TRIPLET{
	/* Le type réél de la donnée 'est', qui est un 'void*' dépend en fait	*/
	/* du contexte où se trouve l'objet:									*/
	/* 1) A la création, c'est un 'char*' alloué sur le tas, dont le contenu*/
	/*    est le nom, ou ID, de la structure de lecture/ecriture associée.	*/
	/*    Cela permet, d'associer facilement un nom qui "parle"				*/
	/*    fonctionellement à un n° interne de source de synchro				*/
	/* 2) A l'utilisation dans l'algorithme de la synchro, il est déjà		*/
	/*    transformé en 'short*', n° interne.								*/
	/* 3) Si ce n'est déjà fait, l'association entre le "ID nom" et le n°	*/
	/*    interne doit être procédé dans l'idéal, par identification par	*/
	/*    dictionnaire "mémoire", à clé d'index sur le nom (arbre binaire,	*/
	/*    et AVL en particulier.											*/
	/* 4) Le champ 'avec' fonctionne de la même façon.						*/

	void*	est;
	short	flg;		/* Valeur flag: (SYNCHRO, SYNCINF, SYNCSUP)			*/
	void*	avec;		/* n° de source de synchro							*/
} UTI_TRIPLET;
/* ------------------------------------------------------------------------	*/
/* Définition des evènements déclenchant une action.						*/
/* ------------------------------------------------------------------------	*/
typedef struct EVNT{
	UTI_TRIPLET		*lsflag;		/* Autant de triplets que d'évts Synchro*/
	UTI_FCTACTI		DoEvnt;			/* Pointeur d'action déclenchée			*/
	short			IsActiv;
} UTI_EVNT;

#define MAXEVNT	 3

/* ------------------------------------------------------------------------	*/
/* Definition d'un type de donnee pour les SYNCHRO							*/
/* C'est l'objet central pour les synchros.									*/
/* ------------------------------------------------------------------------	*/
typedef struct SYNC{
	/* Table des sources à synchroniser:									*/
	UTI_LECT	*ToSync[MAXSYNC];
	/* Table des méthodes de comparaison:									*/
	UTI_FCTSYNC	TbCmpS[MAXSYNC][MAXSYNC];
	/* Table des indicateurs de synchro:									*/
	int			IsSync[MAXSYNC][MAXSYNC];
	int			ns;			/* nombre de sources:							*/
	UTI_EVNT	*Events;	/* tableau d'évènements							*/
	int			NEvts;		/* Nombre d'évènements à surveiller				*/
	/* Tableau des états de chaque source (OK, KO, FIN):					*/
	int		SyState[MAXSYNC];
	/* Tableau des états de chaque évènements de la synchro					*/
	/* 1: vérifié 0 :non vérifié											*/
	int		EvState[MAX_LECT][MAXEVNT];

	/* Connaître les rutpures qui n'ont pas encore été validées en fin		*/
	int		FlushRu[MAXEVNT];

	int		LastEv;
	int		Ev;

	/* Nombre de champs de synchro pour les synchros simples:				*/
	int			nchps;
	/* Indice des champs de synchro:										*/
	/* Pour chaque source, on l'indice de chaque colonne participant		*/
	/* à la synchro: exe codbanqu est le n°0 dans la sorce 1 mais le		*/
	/* n°2 dans la seconde...												*/
	/* On prend le même nb max que pour ruptures:							*/
	int		IChps[MAXSYNC][MAXRUPT];
	/* Facon de traiter les comparaisons contenant des NULL:				*/
	int			null_on;

	int			lastsource;		/* dernière source lue -1 intialement		*/
								/* n° stocké dans TbPos[]					*/
	int			first;
} UTI_SYNC;

/* ________________________________________________________________________	*/
/* ------------------------------------------------------------------------	*/
/*                          LISTES  CHAINEES                                */
/* Structures participant à la définition des objets LISTES chaînées:		*/
/* Les listes chaînées sont gérées de façon "double" car cela fonctionne +	*/
/* rapidement. Cependant, les listes chaînées sont nettement - performantes	*/
/* que les Arbres AVL ou "Dictionnaires de recherche".						*/
/* ------------------------------------------------------------------------	*/

/* ------------------------------------------------------------------------	*/
/* Structure CELLULE: c'est un élément de la liste chaînée qui peut contenir*/
/* n'importe quel type d'objet dans son pointeur data.						*/
/* ------------------------------------------------------------------------	*/
typedef struct CELLULE{
	void	*data;
	struct	CELLULE*	next;
	struct	CELLULE*	prec;
}UTI_CEL;

/* ------------------------------------------------------------------------	*/
/* Pointeur de fonction servant à definir comment on remplit la donnée		*/
/* ------------------------------------------------------------------------	*/
typedef int		(*PTR_FILL_OBJ)(UTI_CEL* newcel, void *data);
typedef int		(*PTR_DELL_OBJ)(UTI_CEL* newcel, void *data);
typedef UTI_CEL*	(*PTR_FIND_OBJ)(UTI_TYPI *fmt, int nfmt, struct LISTE *lst, ...);

/* ------------------------------------------------------------------------	*/
/* Strcture LISTE: elle se compose:											*/
/* - du nombre d'objets stockés.											*/
/* - d'un pointeur sur le premier élément.									*/
/* - d'un pointeur sur le dernier élément.									*/
/* - d'un pointeur sur l'élément courant.									*/
/* - d'une méthode de remplissage.											*/
/* - d'une méthode de destruction.											*/
/* - d'une méthode de recherche.											*/
/* ------------------------------------------------------------------------	*/
typedef struct LISTE{
	long    nb;
	struct  CELLULE*	first;
	struct  CELLULE*	last;
	struct  CELLULE*	cur;
	PTR_FILL_OBJ	    fill;
	PTR_DELL_OBJ	    dell;
	PTR_FIND_OBJ	    find;
}UTI_LST;


/* ________________________________________________________________________	*/
/* ------------------------------------------------------------------------	*/
/*                          OBJETS ORACLE                                   */
/* Ces objets sont des structures C, "collant" aux tables système ORACLE.	*/
/* Ces structures sont très pratiques dans bien des cas: elles permettent	*/
/* de consulter de façon intelligible des requètes sur les tables système.	*/
/* Notamlent, ils permettent de charger la définition ORACLE complète d'une	*/
/* table de l'applicatif, avec:												*/
/* - toutes ses colonnes													*/
/* - tous ses INDEXS.														*/
/* - toutes ses colonnes d'index(s).										*/
/* - toutes ses contraintes (PK, FK et autres...)							*/
/* - ainsi que les colonnes associées à ces contraintes.					*/
/* - de charger la définition STORAGE de chaque objet ou objet lié.			*/
/*																			*/
/* AINSI, on peut en une seule instruction, charger toute la définition de	*/
/* la table désirée, et la reproduire non moins simplement, soit dans un	*/
/* fichier script SQL, ou bien en effectuer une copie etc ...				*/
/* ________________________________________________________________________	*/
/* ------------------------------------------------------------------------	*/

/* ------------------------------------------------------------------------	*/
/* Colonne ORACLE (table).													*/
/* ------------------------------------------------------------------------	*/
typedef struct COLONNE{
	char	*column_name;
	char	*data_type;
	double	*data_length;
	double	*data_precision;
	double	*data_scale;
	char	*nullable;
	double	*column_id;
	char	*data_default;
}UTI_COL;

/* ------------------------------------------------------------------------	*/
/* Colonne ORACLE (index).													*/
/* ------------------------------------------------------------------------	*/
typedef struct IDX_COL{
	char	*index_owner;
	char	*index_name;
	char	*table_owner;
	char	*table_name;
	char	*column_name;
	double	*column_position;
	double	*column_length;
}UTI_COL_IDX;

/* ------------------------------------------------------------------------	*/
/* Colonne ORACLE (contrainte).												*/
/* ------------------------------------------------------------------------	*/
typedef struct CTR_COL{
	char    *owner;
	char    *constraint_name;
	char    *table_name;
	char    *column_name;
	double  *position;
}UTI_COL_CTR;

/* ------------------------------------------------------------------------	*/
/* Contrainte ORACLE.														*/
/* ------------------------------------------------------------------------	*/
typedef struct CONSTRAINT{
	char	*owner;
	char	*constraint_name;
	/* Type de contrainte:						*/
	/* - 'C' : CHECK (NOT NULL).				*/
	/* - 'O' : je ne sais pas					*/
	/* - 'P' : PRIMARY							*/
	/* - 'R' : RULE (FOREIGN)					*/
	/* - 'U' : UNIQUE							*/
	/* - 'V' : ?								*/
	char	*constraint_type;
	/* table_name: utile si on charge la contrainte independament d'une		*/
	/* structure UTI_TABLE:													*/
	char	*table_name;
	char	*search_condition;
	char	*r_owner;
	/* Lorsque constraint_type='R' (foreign), nom de l'index de				*/
	/* PK, permettant de composer la liste des colonnes:					*/
	/* REFERENCES table(col1, col2...)										*/
	char	*r_constraint_name;
	char	*delete_rule;				/* 'CASCADE' ou 'NO ACTION'			*/
	char	*status;					/* 'ENABLED' 'DISABLED'				*/
	char	*deferrable;				/* 'NOT DEFERRABLE' ou 'DEFERRABLE'	*/
	char	*deferred;					/* 'IMMEDIATE' ou 'DEFERRED'		*/
	char	*validated;					/* 'NOT VALIDATED' ou 'VALIDATED'	*/
	char	*generated;					/* 'GENERATED NAME' ou 'USER NAME'	*/
	char	*bad;						/* '' ou '' ??						*/
	char	*last_change;				/* DATE								*/

	/* Le champ qui suit est la liste des colonnes de la contrainte chargée	*/
	/* automatiquement, lorsque l'on appelle une fonction de description	*/
	/* mémoire de la table ORACLE.											*/
	UTI_LST	*Columns;

	/* Le champ qui suit est une liste à un seul élément qui pointe sur la	*/
	/* contrainte de clé primaire lorsque la contrainte est une FOREIGN KEY.*/
	/* Dans ce cas en effet, on a une contrainte liée à une autre contrainte*/
	UTI_LST	*r_Constraint;

	/* Texte, script de duplication de l'objet ORACLE:						*/
	char    *Create;

}UTI_CONSTRAINT;

/* ------------------------------------------------------------------------	*/
/* Table ORACLE: format interne.											*/
/* ------------------------------------------------------------------------	*/
typedef struct TBL{
	char	*owner;
	char	*table_name;
	char	*tablespace_name;
	char	*cluster_name;
	char	*iot_name;
	double	*pct_free;
	double	*pct_used;
	double	*ini_trans;
	double	*max_trans;
	double	*initial_extent;
	double	*next_extent;
	double	*min_extent;
	double	*max_extent;
	double	*pct_increase;
	double	*freelists;
	double	*freelist_groups;
	char	*logging;
	char	*backed_up;
	double	*num_rows;
	double	*blocks;
	double	*empty_blocks;
	double	*avg_space;
	double	*chain_cnt;
	double	*avg_row_len;
	double	*avg_space_freelist_blocks;
	double	*num_freelist_blocks;
	char	*degree;
	char	*instances;
	char	*cache;
	char	*table_lock;
	double	*sample_size;
	char	*last_analyzed;
	char	*partitioned;
	char	*iot_type;
	char	*temporary;
	char	*nested;
	char	*buffer_pool;
}DBA_TBL;

/* ------------------------------------------------------------------------	*/
/* Table ORACLE: format exportable (pour duplication ou génération de		*/
/* scripts SQL). Mais on peut aussi utiliser ces fonctionalités pour accéder*/
/* aux informations sans dupliquer quoi que ce soit.						*/
/* ------------------------------------------------------------------------	*/
typedef struct TABLE{

	char	table_name[30];
	char	owner[30];
	char	tbspace[30];
	/* Le champ qui suit contient toutes les caractéristiques de STORAGE ..	*/
	UTI_LST	*Infos;

	/* Le champ qui suit contient la lliste des colonnes chargée de façon	*/
	/* automatique, avec tous les détails que l'on peut obtenir des tables	*/
	/* système ORACLE.														*/
	UTI_LST	 *LstCols;

	/* Le champ qui suit contient la description de format standard			*/
	/* librairie UTI_TYPI, pemettant de "Mapper" les données internes ORACLE*/
	/* aux structures intelligibles C. L'utilisateur n'a ni à intevenir, ni	*/
	/* à comprendre la façon dont est renseigné ce champ.					*/
	UTI_TYPI	*FmtCols;
	/* Nombre de champs décrivant une structure de description de colonne:	*/
	short	   nfmt;

	/* Le champ qui suit est rempli automatiquement (comme tous les autres)	*/
	/* et contient une liste de description complète des indexs ORACLE de	*/
	/* la table correspondante: liste d'UTI_INDEX							*/
	UTI_LST	 *Indexes;

	/* Le champ qui suit est rempli automatiquement (comme tous les autres)	*/
	/* et contient une liste de description complète des contraintes ORACLE	*/
	/* de la table correspondante: liste d'UTI_CONSTRAINT					*/
	UTI_LST	 *Constraints;

	/* Texte de génération ou duplication de l'objet ORACLE, soit le script	*/
	/* de création de la table à l'identique dans ses moindres détails.		*/
	char	    *Create;
}UTI_TABLE;

/* ------------------------------------------------------------------------	*/
/* Index ORACLE: format exportable (pour duplication ou génération de		*/
/* scripts SQL). Mais on peut aussi utiliser ces fonctionalités pour accéder*/
/* aux informations sans dupliquer quoi que ce soit.						*/
/* ------------------------------------------------------------------------	*/
typedef struct INDEX{
	char	*owner;
	char	*index_name;
	char	*index_type;
	char	*table_owner;
	char	*table_name;
	char	*table_type;
	char	*uniqueness;
	char	*tablespace_name;
	double	*ini_trans;
	double	*max_trans;
	double	*initial_extent;
	double	*next_extent;
	double	*min_extent;
	double	*max_extent;
	double	*pct_increase;
	double	*pct_threshold;
	long	*include_column;
	double	*freelists;
	double	*freelist_groups;
	double	*pct_free;
	char	*logging;
	double	*blevel;
	double	*leaf_blocks;
	double	*distinct_keys;
	double	*avg_leaf_blocks_per_key;
	double	*avg_data_blocks_per_key;
	double	*clustering_factor;
	char	*status;
	double	*num_rows;
	double	*sample_size;
	char	*last_analyzed;
	char	*degree;
	char	*instances;
	char	*partitioned;
	char	*temporary;
	char	*generated;
	char	*buffer_pool;

	/* Le champ qui suit est rempli automatiquement et contient la liste	*/
	/* des colonnes de l'index ORACLE.										*/
	UTI_LST *Columns;

	/* Texte de génération ou duplication de l'objet ORACLE, soit le script	*/
	/* de création de l'index à l'identique dans ses moindres détails.		*/
	char    *Create;
}UTI_INDEX;

/* ------------------------------------------------------------------------	*/
/* TableSpace ORACLE:														*/
/* ------------------------------------------------------------------------	*/
typedef struct TABLESPACE {
	char	*tablespace_name;
	long	*initial_extent;
	long	*next_extent;
	long	*min_extents;
	long	*max_extents;
	double	*pct_increase;
	long	*min_extlen;
	char	*status;
	char	*contents;
	char	*logging;

	/* Le champ qui suit représente la liste des segments ORACLE constituant*/
	/* le tablespace.														*/
	UTI_LST	*Segments;
} UTI_TABLESPACE;


/* ------------------------------------------------------------------------	*/
/* SEGMENT d'un TABLESPACE ORACLE (donc un index ou une table).				*/
/*																			*/
/* Rem: segment_type peut être du type:										*/
/* - CACHE																	*/
/* - CLUSTER																*/
/* - INDEX																	*/
/* - LOBINDEX																*/
/* - LOBSEGMENT																*/
/* - ROLLBACK																*/
/* - TABLE																	*/
/* ------------------------------------------------------------------------	*/
typedef struct SEGMENT{
	char	*owner;
	char	*segment_name;
	char	*partition_name;
	char	*segment_type;
	char	*tablespace_name;
	long	*header_file;
	long	*header_block;
	long	*bytes;
	long	*blocks;
	long	*extents;
	long	*initial_extent;
	long	*next_extent;
	long	*min_extents;
	long	*max_extents;
	double	*pct_increase;
	long	*freelists;
	long	*freelist_groups;
	long	*relative_fno;
	char	*buffer_pool;
} UTI_SEGMENT;


/* ________________________________________________________________________	*/
/* ------------------------------------------------------------------------	*/
/* Structures relatives à la gestion des arbres binaires de recherche, ou	*/
/* encore "Dictionnaires". Ceux-ci sont générés par des arbres dits "AVL"	*/
/* très performants, qui sont un cas particulier de ce qu'on nomme souvent	*/
/* "BTREEs" et peut être même plus rapide que les arbres Btree du type arbre*/
/* B ou encore arbre (A,B), qui sont déjà fort efficace.					*/
/*																			*/
/* Ces arbres ont 2 fonctions:												*/
/* - Permettre un accès instantané à un objet de clé (composite ou non)		*/
/*   dans une grande liste mémoire, ce qui permet de remplacer par exemple	*/
/*   des triggers peu performant par une simple règle de gestion effectuant	*/
/*   une recherche dans le dictionnaire addhoc.								*/
/* - Effectuer des tri externes (de gros fichier).							*/
/* - Charger des indexs ORACLE en mémoire.									*/
/* - Ecrire des index fichier (donc permettant de nombreuses lignes), qui	*/
/*   permettent le parcours non séquentiel d'un fichier (par index), ce qui	*/
/*   n'est pas possible habituellement en C, et qui permet de re-parcourir	*/
/*   un fichier, autant de fois que l'on veut, avec un accès quasi-immédiat	*/
/*   même sur des fichiers possédant des centaines de milliers de lignes.	*/
/*   Il est par ailleurs possible non seulement d'avoir des indexs multi	*/
/*   critères, mais aussi de créer de multiples indexs différents sur un	*/
/*   même fichier. Ces possibilités font de ce module un outil très puissant*/
/*   pour examiner de gros fichiers comme s'il s'agissait de tables ORACLE.	*/
/*   L'avantage étant bien sûr, que l'on pourra se connecter en "multi base"*/
/*   et "multi système", la seule limite étant les librairies mises à		*/
/*   disposition par les divers SGBD.										*/
/*   => SYBASE possède des librairies C en UNIX, WINDOWS ...				*/
/*   => Le présent ORACLE évidemment.										*/
/*   => DB2 possède des librairies C en UNIX, WINDOWS ...					*/
/* ________________________________________________________________________	*/
/* ------------------------------------------------------------------------	*/


/* ________________________________________________________________________	*/
/* ------------------------------------------------------------------------	*/
/*                       ARBRES/DICO MEMOIRE                                */
/* ________________________________________________________________________	*/
/* ------------------------------------------------------------------------	*/

/* ------------------------------------------------------------------------	*/
/* DEFINITION d'un TAS: Un tas est défini par un Node RACINE.				*/
/* Les TAS seront utilisés pour effectuer les tris rapides internes ou		*/
/* "Externes" (par exemple pour les tris de gros fichiers).					*/
/* ------------------------------------------------------------------------	*/
typedef struct Node{
	struct	Node	*p;		/* Pointeur sur le Node père du TAS ou NULL:	*/
	struct	Node	*fg;	/* Pointeur sur le Node fils Gauche ou NULL:	*/
	struct	Node	*fd;	/* Pointeur sur le Node fils Droite ou NULL:	*/

	/* Valeur de la clé: c'est une "pseudo structure" comme tout le reste	*/
	/* des lectures qu'elles proviennent du SGBD, ou bien de fichiers.		*/
	/* A titre de rappel, une pseudo-structure est une table de pointeurs	*/
	/* dans les champs duquel sont stockées automatiquement les valeurs		*/
	/* extraites quelqu'en soit la source.									*/
	/* Seulement un sous ensemble des champs de la pseudo-structure défini	*/
	/* la clé. Un tableau de position défini l'odre de chaque champ dans	*/
	/* l'index. Chaque champ peut intervenir en ASCendant ou en DESCendant	*/
	/* selon lle signe de son indice (+ si ASC - si DESC)					*/
	void		**key;

	/* La liste suivante est la liste des "lignes ORACLE" ou fichier stockée*/
	/* au format standard "pseudo-structure", possédant la même valeur de	*/
	/* clé. En effet, un index n'est pas forcément 'UNIQUE'.				*/

	/* Sour chaque NODE, on une liste 'lsdate' qui est une liste de			*/
	/* pseudo-structures/lignes partageant la valeur de clé contenue dans	*/
	/* la pseudo-structure courante 'key'.									*/
	/* Par contre, dans la liste générale de l4AVL 'lsnodes',on aura autant	*/
	/* d'éléments dans la liste qu'il y a de clés distinctes dans la		*/
	/* table/fichier/liste...										*/
	/* Sous chaque clé, comme c'est également le cas pour des tables ORACLE,*/
	/* on a une liste de "lignes" (ou en C, des pseudo-structures,			*/
	/* tableaux de pointeurs équivalents à une colonne).					*/
	UTI_LST		 *lsdata;

	/* Référence à la cellule supportant la clé courante dans la liste		*/
	/* générale ordonnée et linéraire de 'AVL->lsnodes'.				    */
	/* Pointeur à ne pas libérer (référence)								*/
	/* Cette celllule fait forcément partie de la liste ci-dessus lsdata.	*/
	UTI_CEL		 *refcel;

	/* Valeur de profondeur du sous-ARBRE AVL: c'est la pronfondeur du NODE	*/
	/* courant, laquelle est indispensable au fonctionnment de l'objet		*/
	/* mathématique/algorithmique que représente un arbre AVL optimisé/		*/
	/* A titre indicatif, il peut être instructif d'essayer ce comprendre le*/
	/* fonctionemment de ces algorithmes.									*/
	short   LsA;
}NODE;


/* ________________________________________________________________________	*/
/* ------------------------------------------------------------------------	*/
/*                       ARBRES/DICO FICHIER                                */
/*																			*/
/* Définition d'un Node AVL "fichier". C'est l'équivalent d'un 'NODE'		*/
/* "normal", mais servant aux tris de fichiers ou bien à la génération de	*/
/* fichier d'index dans le cadre de lectures indexées.						*/
/* La différence tient du fait qu'il n'y a pas de pointeurs (mémoire vive)	*/
/* mais des offsets (pointeurs de fichiers).								*/
/* ________________________________________________________________________	*/
/* ------------------------------------------------------------------------	*/
#define	NULLF	-1

/* ------------------------------------------------------------------------	*/
/* Version fichier du type de structure NODE: les pointeurs sont remplacés	*/
/* par des Offsets dans le fichier, ce qui revient au même mais sans gérer	*/
/* de mémoire vive.															*/
/* ------------------------------------------------------------------------	*/
typedef struct FNode{
	long	p;				/* Offset fichier sur le Node père ou -1		*/
	long	fg;				/* Offset fichier sur le Node fils Gauche ou -1	*/
	long	fd;				/* Offset fichier sur le Node fils Droite ou -1	*/

	/* Valeur de profondeur du sous-ARBRE AVL:								*/
	short	LsA;

	/* Attention: les 3 dernier champs doivent rester en dernier car on		*/
	/* écrit dans le fichier de tri en fonction de cette position!!!		*/
	long	fpos;
	long	key;			/* Offset fichier sur le début de ligne de la	*/
							/* pseudo structure clé, donc dans le fichier	*/
							/* source et non le fichier temporaire de tri.	*/

	long	lsdata;			/* Offset fichier sur la liste des données de	*/
							/* key (dans le fichier temporaire)				*/
}FNODE;

/* ------------------------------------------------------------------------	*/
/* Version fichier du type UTI_CEL: les pointeurs sont remplacés par des	*/
/* Offsets dans le fichier, ce qui revient au même mais sans gérer de		*/
/* mémoire vive.															*/
/* ------------------------------------------------------------------------	*/
typedef struct FCel{
	long	data;	/* Offset fichier source du début de ligne ou se situe	*/
					/* la pseudo-structure.									*/
	long	next;	/* Offset fichier temporaire cellule suivante.			*/
	long	prec;	/* Offset fichier temporaire cellule précédente.		*/
}UTI_FCEL;

/* ------------------------------------------------------------------------	*/
/* Liste stockée dans un fichier: les pointeurs sont remplacés par des		*/
/* Offsets dans le fichier, ce qui revient au même mais sans gérer de		*/
/* mémoire vive.															*/
/* ------------------------------------------------------------------------	*/
typedef struct FListe{
	long	nb;		/* Nombre d'éléments						.			*/
	long	first;	/* Offset 1ère cellule de la liste.						*/
	long	last;	/* Offset dernière cellule de la liste.					*/
	long	cur;	/* Offset cellule courante de la liste.					*/
}UTI_FLST;




/* ------------------------------------------------------------------------	*/
/* Defines TEST et variables statiques pour les statistiques et le tuning	*/
/* des performances.														*/
/* ------------------------------------------------------------------------	*/
#define NBLEVELS	12			/* 4096			*/
#define NBLEVEL2	6			/* 64			*/
/* Les variables statiques qui suivent ne servent qu'à suivre les stats de	*/
/* performance des algorithmes utilisés dans la gestion des arbres binaires	*/
/* de recherche.															*/
static int NbDbls;	/* Nombre de valeurs doublons:							*/
static int NRotat;	/* Nombre d'opérations de rotation total				*/
static int NPermu;	/* Nombre d'opérations de permutation total				*/
static int NRotOp;	/* Nombre d'opérations de rotation de la clé			*/
static int NPerOp;	/* Nombre d'opérations de permutation de clé			*/
static int NbCles;	/* Nombre de clés distinctes:							*/


/* ------------------------------------------------------------------------	*/
/* Arbres binaires de recherche, encore appelé dictionnaires et +			*/
/* précisément arbres AVL (une variante de Btree et de (AB)Tree				*/
/* Arbre binaire de recherche AVL dit "complet" et équilibré.				*/
/* Idéal pour dictionnaire performant et multi-critères.					*/
/*																			*/
/* Toutes les opérations, insertion, destruction, recherche s'opèrent en	*/
/* O.log(n).																*/
/*																			*/
/* L'utilisateur n'a pas besoin de comprendre ni les structures ni les		*/
/* algorithmes utilisés car ils sont d'assez haut niveau. Par intérêt il	*/
/* peut toujours se documenter dans divers cours de Maîtrise en				*/
/* algorithmique informatique.												*/
/*																			*/
/* Par contre l'utilsation est fort simple et passe par des fonctions de	*/
/* haut niveau du genre:													*/
/* - Charger dictionnaire AVL (fichier, définition de l'index)				*/
/* - Charger dictionnaire AVL (requète ORACLE, définition de l'index)		*/
/* - Rechercher dans dictionnaire (clé)										*/
/* - Détruire clé															*/
/* - insérer clé															*/
/* - Détruire dictionnaire													*/
/* - Trier fichier (définition format fichier, définition clé).				*/
/* ------------------------------------------------------------------------	*/
typedef struct AVLTree{
	NODE	*root;		/* Racine de l'arbre AVL.							*/
	long	NbCles;		/* Nombre total de clés, ou Nodes.					*/

	/* La liste suivante est pratique car elle est linéaire et possède		*/
	/* tous les éléments ordonnés selon l'index du 1er au dernier.			*/
	/* Ce qui évite de parcourir l'arbre par des algorithme en "profondeur"	*/
	/* ce qui n'empèche que la structure arborscente liée permet d'autres	*/
	/* opérations comme les recherches ... de façon ultra-rapide.			*/
	UTI_LST *lsnodes;

	/* tableau des formats initialisé à la création de l'objet AVLTree.		*/
	/* - lorsqu'il s'agit de charger des données SGBD, ce format est extrait*/
	/*   automatiquement de l'analyse de la requète et des colonness ORACLE	*/
	/*   associées.															*/
	/* - lorsqu'il s'agit d'unu fichier, on utilise la description standarde*/
	/*   du format de fichier, avec ou sans séparateurs ... (voir user DOC) */
	UTI_TYPI *fmt;
	
	/* Référence (pointeur), sur l'objet de lecture utilisé.				*/
	UTI_LECT *lec;

	/* tbpos et nelt sont défini eux aussi à l'initialisation de l'arbre	*/
	/* AVL, pour dire où chercher champs de comparaison de clés (indices)	*/
	int		*tbpos;

	/* ---------------------------------------------------------------------*/
	/* Modifiers ("ASC" = 1, "DESC" = 2, "[" = 3 "]" = 4					*/
	/* Remarque: il y a plusieurs types de "modifiers" et ce n'est pas sans	*/
	/* impact sur les procédures d'insertion et d recherche dans les AVL.	*/
	/* - En effet [ signifie par exemple borne inférieure (comprise) et ]	*/
	/*   signifie borne supérieure (exclue). MAIS ces 2 modifiers n'on rien	*/
	/*   à voir voir avec ASC ou DESC. En effet:							*/
	/*																		*/
	/* * A L'INSERTION: ces modifiers spéciaux ne doivent se comporter que	*/
	/*   comme ASC ou DESC car ce sont les valeurs exactes qui déterminent	*/
	/*   en fin de compte si un objet (rowid) doit être placé sous la même	*/
	/*   clé ou pas.														*/
	/* * ALORS qu'à la recherche lorsque la valeur recherchée pour bsup est	*/
	/*   égale à la born e supérieure, on simule un SYNCINF pour dire qu'il	*/
	/*   faut poursuivre en allant à droit vers les + grandes valeurs		*/
	/*   d'intervalles. Alors qu'en fait pour insertion BSUP si strictement	*/
	/*   EGAL, doit être mis exactement sous la même clé !!					*/
	/*																		*/
	/* Comme c'est la même fonction qui compare à l'insertion et à la		*/
	/* recherche, on va mettre un falg MODE qui sera en recherche ou en		*/
	/* insertion ou suppression.											*/
	/* ---------------------------------------------------------------------*/
	int		*modif;
	int		MODE;		/* AVLEDIT ou AVLFIND								*/
	int		 nelt;

	/* Méthodes de comparaison de clés indispensable à l'insertion, la		*/
	/* Plusieurs méthodes sont définies bien que une seule soit vraiement	*/
	/* utilsée. Cependant, l'utilisateur n'a pas à se préocuper de la		*/
	/* gestion d'aucun des champs de la présente structure.					*/
	/*																		*/
	/* suppression et la recherche qui renvoie une des valeurs suivantes:	*/
	/* - SYNCINF: l'objet st1 est inférieur à st2							*/
	/* - SYNCSUP: l'objet st1 est suppérieur à st2							*/
	/* - SYNCHRO: les objets st1 et st2 sont <=>							*/
	/* st1 et st2 sont des pseudo-structures								*/
	/* li est un pointeur sur la structure de lecture associée:				*/
	int	(*Cmp1)(UTI_LECT *li, void **st1, void **st2, int *tbpos, int *modif, int nelt);

	/* Cmp2: idem cmp1, mais on est pas obligé d'avoir une structure de		*/
	/* lecture définie, mais il faut au minimum avoir un tableau de format.	*/
	int	(*Cmp2)(struct AVLTree *avl, void **st1, void **st2);

	/* Méthode lorsque l'on utilise un AVL écrit sur disque pour les tris	*/
	/*externes																*/
	int	(*Cmp3)(UTI_LECT *li, long offset1, long offset2, int *tbpos, int *modif, int nelt);

	
	int	(*Cmp4)(UTI_LECT *li, void **st1, void **treesd, long offset2, int *tbpos, int *modif, int nelt);

	/* Pointeur sur une arbre AVL dit "secondaire" servant de buffer de tri	*/
	/* pour les fichiers.													*/
	struct AVLTree	*miniavl;
}AVLT;












/****************************************************************************/
/* ----------------remarques sur les loaders--------------------------------*/
/****************************************************************************/
/*
 Remarque1:
 pour l'instant on n'autorise que un WHEN par clause INTO TABLE
 Si on veut plusieurs WHEN pour la même table, on répète le INTO TABLE,
 suivi de sa clause WHEN. En effet, dans le cas contraire, il faudrait
 gérer une liste de filtres de condition.
 En plus pour 2 WHEN, on peut avoir 2 pseudos-structures différentes même
 si on pointe sur la même table, donc 2 structures de lectures différentes.

Remarque2:
 On peut autoriser la répétition des clauses typload (REPLACE, INSERT ...)
 jusqu'à une par table. Ainsi on est pas obligé de faire un truncate pour
 toutes les clauses INTO TABLE ...

Remarque3:
 pour l'instant nous n'avons droit qu'à un fichier de INFILE. On pourrait envisager
 comme pour typload de permettre jusqu'à un fichier IN par clause INTO.
 Par contre, permettre plusieurs fichier dans une clause INTO, necessiterait un langage
 plus complexe pour déterminer comment lier les fichiers entre eux pour ne faire plus
 qu'une source de données finale destinée à remplir la clause INTO table.

 Si on permet un fichier par INTO table clause, alors on doit aussi permettre de
 répéter la clause FIELDS TERMINATED BY et donc avoir un séparateur par INTO table
 clause.

Remarque4:
Ce n'est pas parceque on a 1 seule structure de lecture et 1 seule structure d'écriture par 

CLAUSE, que l'on est pas capables de "mapper" une même ligne sur plusieurs tables.
Il suffit de créer plusieurs clauses avec les même conditions, INTO des table différentes
et en prenant divers champs de la même ligne.
De plus ouvir plusieurs fois le même fichier en lecture ne pose pas de problème
fondamental car on lit de toute manière une ligne à la fois et pas en même temps.
Par contre, il est vrai que quand la structure de lecture est identique dans 2 clauses
INTO avec des WHEN différents, on lit 2 fois la même ligne en appliquant un filtre != à
chaque fois, au lieu de lire une seule et même ligne 1 fois et en appliquent 2 filtres
différents. Le problème est de savoir comment reconnaître que les structures sont identiques
et qu'il n'y a que le WHEN qui change!!!!

exemple:
--------
en faisant comme suit, on peut idiquer au loader que l'on doit charger tbanque1 lorsque
When1 est vérifié et banque2 lorsque when2 est vérifié MAIS avec la mêmm structure de
lecture et 2 arbres de conditions différents.
Cela veut dire générer 2 structures d'écritures différentes pour une structure de lecture,
et maintenir 2 arbres de conditions. ET poser 2 filtres

RG_FILTER_FILE("(2) = '1'", w1);
RG_FILTER_FILE("(2) = 'A'", w2);

INTO TABLE banque1
  WHEN (2) = '1'
INTO TABLE banque2
  WHEN (2) = 'A'
  (
    codbanqu POSITION(3:7)   INTEGER EXTERNAL,
    sigetabl POSITION(8:14)  CHAR,
    raissoci POSITION(15:54) CHAR,
    desreban POSITION(55:64) CHAR
  )
CCL: pour l'instant c'est trop compliqué donc on ne permettra pas cette façon de faire!!!
*/
/****************************************************************************/
/* ----------------FIN remarques sur les loaders----------------------------*/
/****************************************************************************/


/****************************************************************************/
/* les 2 typedef suivants ne sont pas pour l'instant utilisés. A terme ils	*/
/* devraient l'être pour alléger le CODE de la fonction UtiSQLLoader( ).	*/
/****************************************************************************/
/* ------------------------------------------------------------------------	*/
/* Définition d'une structure type pour les SQLLoaders						*/
/* ------------------------------------------------------------------------	*/
typedef struct Loader{
	char	*badfile;
	char	*disfile;
	
	/* Après il faut un tableau ou une liste de tables pour les		*/
	/* clauses INTO table.											*/
	/* Pour chacune de ces clauses, il faut:						*/
	/* -Une tableName si 'INTO TABLE', un FileName si 'INTO FILE'.	*/
	/* -Une structure de lecture ad-hoc (car le format de lecture	*/
	/*  peut changer selon les WHEN)								*/
	/* -Une structure d'écriture associée:							*/
	/* -Un arbre d'évaluation syntaxique de la condition WHEN		*/

	struct	Into*	tbload[MAXWHEN];
	long	nbwh;
}UTI_LOAD;

/* ------------------------------------------------------------------------	*/
/* Définition d'une structure type INTO destination (table ou fichier) pour	*/
/* les SQLLoaders.															*/
/* On aura une structure de ce type par clause INTO TABLE du CTL du loader	*/
/* ------------------------------------------------------------------------	*/
typedef struct Into{
	char		*typload;		/* REPLACE TRUNCATE INSERT APPEND			*/
	char		*datfile;		/* Fichier Dat en entrée					*/
	struct wh	*TreeCond;
	char		*TablName;
	char		*Separate;		/* Séparateur utilisé pour cette clause		*/
	UTI_TYPI	tbt[MAXWHEN];	/* description structure temporaire			*/
	UTI_LECT	*l;				/* structure lecture associée CLAUSE		*/
	UTI_LECT	*w;				/* structure d'écriture INTO table			*/
}UTI_INTO;


/* ________________________________________________________________________	*/
/* ------------------------------------------------------------------------	*/
/*                       GESTION de'arbre des ACCESS						*/
/*					 1) Arbres des ID de Lecture/ecriture					*/
/*																			*/
/* ________________________________________________________________________	*/
/* ------------------------------------------------------------------------	*/


/* ------------------------------------------------------------------------	*/
/* structures ARBRES pour gestion interne de Module Partagé.				*/
/* ------------------------------------------------------------------------	*/
/* ------------------------------------------------------------------------	*/
/* Structure d'accés aux structure I/O stockées dans un arbre 				*/
/* ------------------------------------------------------------------------	*/
typedef struct TNodeLect{
	char		*IdLect;	/* nom unique (par client donné à l'accesseur)	*/
	long		*NumIdL;	/* Id interne de la structure de lecture		*/
	UTI_LECT	**PtrLec;	/* Pointeur de UTI_LECT							*/
}NodeLect;
/* ------------------------------------------------------------------------	*/
static UTI_TYPI	FmtTbLect[3]=
{
	{0, 0, ORA_STR,	20,	NULL,			 NULL,		"IdLect",		0},
	{0, 0, ORA_INT,	12,	NULL,			 NULL,		"NumIdL",		0},
	{0, 0, DSO_LEC,	8,	NULL,			 NULL,		"PtrLec",		0}
};
/* ------------------------------------------------------------------------	*/
/*                       GESTION de'arbre des PROCESS						*/
/*					 1) Arbres des PID et autres attributs					*/
/*																			*/
/* ________________________________________________________________________	*/
/*//////////////////////////////////////////////////////////////////////////*/
/* Structure CLIENT ou PROCESS appelant (on peut rajouter des champs de		*/
/* de communication (arbre porteur d'un pGen et indexé).					*/
/*//////////////////////////////////////////////////////////////////////////*/
typedef struct TNodeApplication{
	long	*ProcId;	/* Process id de l'appelant							*/
	char	*SystUs;	/* login name de l'appelant							*/
	long	*PtrApp;	/* Pointeur DSO_xGen créé sur requête d'appelant	*/
}NodeApplication;
/*//////////////////////////////////////////////////////////////////////////*/
static UTI_TYPI	FmtProcess[3]=
{
	{0, 0, ORA_INT,	12,	NULL,			 NULL,		"ProcId",		0},
	{0, 0, ORA_STR,	20,	NULL,			 NULL,		"SystUs",		0},
	{0, 0, DSO_PTR,	8,	NULL,			 NULL,		"PtrApp",		0}
};
/*//////////////////////////////////////////////////////////////////////////*/
/* ENSUITE il faudra gérer des arbres divers:								*/
/* Arbre des structures descriptrices de flux pour un même fichier,			*/
/* Arbre des CURSEURS														*/
/* Arbre des CONTEXT														*/
/* ect ...																	*/
/* ------------------------------------------------------------------------	*/

/*//////////////////////////////////////////////////////////////////////////*/
/* Structures de stockage des objets applicatifs stockés dans le champ AVL	*/
/* Info des pGen afin de communiquer d'autres infos que les infos standardes*/
/* C'est la structure standarde sous jacente au stockage/indexation des		*/
/* objets applicatifs.														*/
/*//////////////////////////////////////////////////////////////////////////*/
typedef struct TNodeObjApp{
	char		*IdObj;		/* nom unique (par client donné à l'accesseur)	*/
	long		*PtrObj;	/* Pointeur de void mais ensuite de  AppObj		*/
}NodeObjApp;
/*//////////////////////////////////////////////////////////////////////////*/
static UTI_TYPI	FmtAppObj[2]=
{
	{0, 0, ORA_STR,	20,	NULL,			 NULL,		"IdObj",		0},
	{0, 0, DSO_OBJ,	8,	NULL,			 NULL,		"PtrObj",		0}
};
/* La structure suivante n'est plus utilisée (donc à vérifier puis supprimer*/
/* si tel est bien le cas.													*/
typedef struct STAppObj{
	long		typobj;
	void		*PtrObj;	/* Pointeur de UTI_LECT							*/
}AppObj;



/****************************************************************************/
/****************************************************************************/
/*						      PROTOTYPES									*/
/****************************************************************************/
/****************************************************************************/
/* ------------------------------------------------------------------------	*/
/*                            Externes                                      */
/* Prototypes externes au sens propre du terme, c'est à dire linkés depuis	*/
/* des librairies externes comme la SQLLIB.									*/
/*																			*/
/* ------------------------------------------------------------------------	*/
extern void sqlnul();
extern SQLDA *sqlald();
extern SQLDA *sqlaldt();
extern void sqlclu();
extern void sqlnul();
extern void sqlprc();


/* ------------------------------------------------------------------------	*/
/*                            Internes                                      */
/*																			*/
/* C'est à dire ne servant qu'à l'interieur de la LIBRAIRIE et non aux		*/
/* programmes applicatifs.													*/
/* Attention: cela ne signifie pas que l'utilisateur averti ne peut pas		*/
/* utiliser ces fonctions si il en maîtrise l'usage, puisqu'elle figurent	*/
/* dans ce header. C'est simplement que ce ne sont pas des fonctions:		*/
/* "ready to use".															*/
/* ------------------------------------------------------------------------	*/
char*	SysGetDateTime();
char*	SysGetTime(char *format);
void	sql_error(SCur *pCur);
void	sqlerror(DSO_xGen *pGen, char *msg, void *ctx);
DLLSO	int		oracle_connect(SCur *Cur);
int		alloc_descriptors(SCur *Cur, int size, int max_vname_len, int max_iname_len);
int		get_dyn_statement(SCur *Cur);
int		set_bind_variables(SCur *Cur);
int		process_select_list(SCur *Cur);
int		FetchLine(UTI_LECT *pTLect);
int		WriteLine(UTI_LECT *to, int evnS, int status);

int		ListeLine(UTI_LECT *pl);
int		BTreeLine(UTI_LECT *pl);
int		prepare_select_list(SCur *Cur);
DLLSO	int		OpenCursor(SCur *Cur);
DLLSO	int		CloseCursor(SCur *Cur, short should_release, short should_commit);
DLLSO	SCur*	NewCursor(UTI_LECT *pLect, char *user, char *pass, char *base, char *DynStmt);
int		ReadLine(UTI_LECT *pTLect);
int		MemNextDat(UTI_LECT *pl);
int		InitStruc(UTI_LECT *pTLect, int e);
int		LectFetchLine(SCur *Cur);
short	BindFetchLine(UTI_LECT *to, short evnS, short status);
short	SmplFetchLine(UTI_LECT *pl);



int		MajRel (UTI_SYNC *Sy);
int		SyncFindSmall (UTI_SYNC *Sy);
int		SyncReactiv(int small, UTI_SYNC *Sy);
int		ComputeRupt(UTI_LECT    *l, short evnS);	/* Ruptures (interne)	*/
int		ListParms(DSO_xGen *pGen);
/* ------------------------------------------------------------------------	*/
/* Configurer la liaison entre une colonne/champ de fichier d'une source de	*/
/* lecture quelconque et la'espace mémoire du buffer d'écriture ORACLE.		*/
/* les liasons entre sources peuvent être multiples, il suffit de préfixer	*/
/* par le nom de la source #SOURCE.colonne|champ.							*/
/* ------------------------------------------------------------------------	*/
int ConfigBindVar(DSO_xGen  *pGen, UTI_TYPO *typo, char *LectName);


/* ------------------------------------------------------------------------	*/
/*                            Utilitaires                                   */
/* Prototypes utilisés de manière interne mais accessibles à l'extérieur et	*/
/* même utiles dans de ombreuses circonstances.								*/
/*																			*/
/* ------------------------------------------------------------------------	*/
char	*All_Trim(char  *st);
char	*Right_Trim(char	*st);
char	*Left_Trim(char *st);

DLLSO	char	*Lower(char     *st);

DLLSO	char	*Upper(char     *st);
char	*Sup_Trim(char  *st);
char	*XRight_Trim(char *st, char *tosup);
char	*XLeft_Trim(char *st, char *tosup);
char	*XAll_TrimALL(char *st, char *tosup, char *open_litteral, char *clos_litteral, ...);
void	InfosRequ(SCur *pCur);
void	Encrypt(char *pass);
short	SpoolBAD(SCur *pCur, int first, int nb);

/* ------------------------------------------------------------------------	*/
/*                            Interface                                     */
/*																			*/
/* C'est à dire servant aux programmes applicatifs et qui figureraient dans	*/
/* la DLL (NT) ou la lib.so.a (UNIX), dnas le cadre d'une compilation		*/
/* partagée ou en "shared object".											*/
/* ------------------------------------------------------------------------	*/

DLLSO	int		DSO_FinApp(DSO_xGen *pGen);
DLLSO	int		DSO_InitApp(DSO_xGen *pGen , char *optstr, int argc, char **argv);
DLLSO	int		DSO_Trace(DSO_xGen *pGen, short level, char* format,...);
DLLSO	int		DSO_Message(DSO_xGen *pGen, short level, char* format,...);
DLLSO	int		DSO_Erreur(DSO_xGen *pGen, char* format,...);
DLLSO	int		DSO_Anomalie(DSO_xGen *pGen, char* format,...);

DLLSO	int		UtiLectDelete(UTI_LECT *This);

DLLSO	short UtiWriteCreateFic(
			UTI_LECT	**t,
			DSO_xGen	*pGen,
			short		NfmtO,
			UTI_TYPO	*FmtO,
			char		*Stmt,
			char		*ReqName,
			short		Whead);

DLLSO	short   UtiLectCreateFic
					(       UTI_LECT	**This,
						char		*FicRep,
						char		*FicDat,
						DSO_xGen	*pGen,
						short		NfmtI,
						UTI_TYPI	*FmtI,
						short		Maxbuf,
						char		*ReqName,
						short		nHead,
						short		nTail);

DLLSO	int	UtiLectCreateListReq
					(
						char		*user,
						char		*pass,
						char		*base,
						UTI_LECT	**t,
						DSO_xGen	*pGen,
						char		*DynStmt,
						char		*ReqName,
						short		isavl,...);

DLLSO	int	UtiLectCreateAVLReq
					(
						char		*user,
						char		*pass,
						char		*base,
						UTI_LECT	**t,
						DSO_xGen	*pGen,
						char		*DynStmt,
						char		*ReqName,
						int			nkey,
						char		**tbkey
						);

DLLSO	int   UtiLectCreateListFic
					(
						UTI_LECT	**t,
						char		*FicRep, char *FicDat,
						DSO_xGen	*pGen,
						short		NfmtI,
						UTI_TYPI	*FmtI,
						short		Maxbuf,
						char		*ReqName,
						short		nHead,
						short		nTail,
						short		isavl,	/* liste si 0 et Avl si 1		*/
						...					/* liste des nom champs index	*/
						);
DLLSO	int	UtiLectCreatAVLOnly
					(
						UTI_LECT	**t,
						DSO_xGen	*pGen,
						char		*ReqName,
						int			nkey,		/* nombre de champs d'indexs*/
						char		**tbkey,
						UTI_TYPI	*fmti,
						int			nfmti
						);

DLLSO	int		SyncCreateAll (UTI_SYNC *Sy, int nsrc, UTI_LECT *l1, UTI_FCTSYNC f1,...);
DLLSO	UTI_SYNC*	SyncCreateByName (int nsrc, int nchp, int nevt, UTI_EVNT* tbev,...);
DLLSO	int		SyncInit (UTI_SYNC *Sy);
DLLSO	int		Synchronize (UTI_SYNC *Sy);

/* ------------------------------------------------------------------------	*/
/*      Regles de converstion standardes (base d'une règle de gestion)		*/
/*      ==============================================================		*/
/* Les règles de gestion standardes sont l'adresse d'une fonction qui		*/
/* effectue tout le travail pour faire pointer le pointeur du bon champ dans*/
/* les "pseudo strctures" (tableau  de pointeurs donc chacun représente un	*/
/* champ/colonne.															*/
/* - Il y en a une par type "primaire" ORACLE pouvant être "mappé" sur des	*/
/*   tableaux de pointeurs d'un type valide C.								*/
/* - Si l'on veut au passage qu'une règle de gestion soit détournée pour	*/
/*   faire un calcul ou une transformation de la donnée lue, en fonction	*/
/*   d'une constante ou en fonction d'autres colonnes lues dans la			*/
/*   pseudo-structure, il suffit d'écrire une fonction de même prototype	*/
/*   que la fonction de base, d'appeler la fonction de base pour obtenir le	*/
/*   pointeur duement renseigné par le type de base lu en entrée,			*/
/*   (SGBD/fichier), puis coder son code spécifique de transformation de	*/
/*   en fonction des autres champs/colonnes déjà lues: C'est de qu'on		*/
/*   appelle :Règle de Gestion.												*/
/*   Règle de niveau le plus bas (une fois lu le champs sur la ligne du		*/
/*   fichier.																*/
/* C'est de là que sortent bien formattées les plages de texte de chaque	*/
/* ligne, transformées en "pseudo-structures" bien renseignées.				*/
/* ------------------------------------------------------------------------	*/


/* ------------------------------------------------------------------------	*/
/* Règle de gestion standarde d'allocation et de renseignement d'un char*	*/
/* La règle correspond aux VARCHAR2(n) d'ORACLE.							*/
/* On récupère une "chaîne de caractères ORACLE", zéro terminated, allouée	*/
/* en mémoire vive et libre de transformer cette lectures.					*/
/* ------------------------------------------------------------------------	*/
DLLSO	int	StdConvChar(UTI_LECT *pTLect, int elt, long j);


/* ------------------------------------------------------------------------	*/
/* Règle de gestion standarde d'allocation et de renseignement d'un int:	*/
/* Un int et un long pour ORACLE, correspond en sortie (SELECT) à un "long"	*/
/* du langage C, comme si c'était un NUMBER(n,0)							*/
/* On utilisae plus souvent "StdConvLong()", car là encore ORACLE dépasse C	*/
/* ------------------------------------------------------------------------	*/
DLLSO	int	StdConvInt(UTI_LECT *pTLect, int elt, long j);
/* ------------------------------------------------------------------------	*/
/* Règle de gestion standarde d'allocation et de renseignement d'un long:	*/
/* C'est la règle de gestion de base ppur lire simplement un entier ORACLE.	*/
/* En étant long, on a le moins de chances possibles de déborder par rapport*/
/* à un 'int'.																*/
/* ------------------------------------------------------------------------	*/
DLLSO	int	StdConvLong(UTI_LECT *pTLect, int elt, long j);


/* ------------------------------------------------------------------------	*/
/* Règle de gestion standarde d'allocation et de renseignement d'un double:	*/
/* Le "Double" correspond à un NUMBER de oracle (maximm de longueur et de	*/
/* précision), ou à un NUMBER(n,d) ORACLE. Il faut savoir quand même qu'à	*/
/* l'heure actuelle, ORACLE va + loin que C, pour coder des chiffres à		*/
/* vrigule. En conséquence, au delà d'un certain chiffre C peut être débordé*/
/* Au programmeur de se renseigner sur les limites de son compilateur en	*/
/* terme de taille de F.p (Floating point).									*/
/* En tout cas le language C permet de coder de gros chiffres, et assez		*.
/* précisément. Il suffit donc à preiori pour la plupart des applications	*/
/* d'aujourd'hui.															*/
/* Règle de gestion standarde d'allocation et de renseignement d'un double:	*/
/* ------------------------------------------------------------------------	*/
DLLSO	int	StdConvDouble(UTI_LECT *pTLect, int elt, long j);

/* ------------------------------------------------------------------------	*/
/* Règle de gestion convertissant en double + facteur /100, souvent utilisé	*/
/* sur les fichiers IBM														*/
/* ------------------------------------------------------------------------	*/
DLLSO	int	Div100ConvDouble(UTI_LECT *l, int elt, long j);

/* ------------------------------------------------------------------------	*/
/* Regle de gestion de contrôle du format de la date:						*/
/* Attention: aucune gestion d'année bisextile n'a eu le temps d'être mise	*/
/* en place, donc la vérifiecation est limitée aux cas les + courants.		*/
/* Remarque: une chaîne ORACLZ arrive sous forme de N caractères, dépendants*/
/* de la configuration du poste client. En général, les dates sont renvoyées*/
/* sous forme de 7 octets. Mais on pêux aussi dans le "SELECT SQL" mettre	*/
/* un TO_CHAR('dd/mm/rrrr') pour s'assurer de la valeur récupérée.			*/
/* ------------------------------------------------------------------------	*/
DLLSO	short	ConvDateRRRRMMDD(UTI_LECT *pTLect, short elt, long j);

/* ------------------------------------------------------------------------	*/
/* Règles de sortie standarde: à implémenter plus profondément.				*/
/* C'est comme une règle de gestion qui marcherait depuis des données lues	*/
/* dans un SGBD ou bien dans un fichier ...vers des représentations dans	*/
/* le(s) fichier(s) de sortie.												*/
/* Pour l'instant, peut de choses ont été écrites sur la sorties des		*/
/* données sur fichier. La destination privilégiée jusqu'à résent était le	*/
/* SGBD.																	*/
/* Il reste donc beaucoup à faire dans ce  domaine comme dans d'autres.		*/
/* ------------------------------------------------------------------------	*/
DLLSO	short	StdPrinChar(UTI_LECT *pTLect, FILE *ficout, short elt);
DLLSO	short	StdPrinInt(UTI_LECT *pTLect, FILE *ficout, short elt);
DLLSO	short	StdPrinLong(UTI_LECT *pTLect, FILE *ficout, short elt);
DLLSO	short	StdPrinDouble(UTI_LECT *pTLect, FILE *ficout, short elt);
DLLSO	short	PadPrinDouble(UTI_LECT *pTLect, FILE *ficout, short elt);
DLLSO	short	PadPrinChar(UTI_LECT *pTLect, FILE *ficout, short elt);

/* ------------------------------------------------------------------------	*/
/* Gestion des listes chaînées. On peut considérer cela comme des fonctions	*/
/* Internes, mais qui méritent de figurer dans l'interface.					*/
/* Elles permettent:														*/
/* - d'initialiser une "liste chaînée".										*/
/* - d'ajouter des éléments à une liste chaînée.							*/
/* - de remplir, ou d'indiquer une méthode de remplissage pour les objets	*/
/*   de la liste.															*/
/* - De détruire le contenu d'une cellule ou une cellule en entière.		*/
/* - De rechercher certains éléments dans une liste châinée munis de		*/
/*   certains "critères".													*/
/* Ne pas oublier: il y a un pointeur par action dans la liste.				*/
/* - méthode remplir.														*/
/* - méthode détruire.														*/
/* - méthode chercher.														*/
/* ------------------------------------------------------------------------	*/
DLLSO	void		DelFirst (UTI_LST *lst, void *data);
DLLSO	void	    DeleteListe (UTI_LST *lst, void *data);
DLLSO	UTI_LST*	NewListF( PTR_FILL_OBJ fillO, PTR_DELL_OBJ dellO, PTR_FIND_OBJ findO);
DLLSO	UTI_LST*	NewListV( );
DLLSO	UTI_CEL*	AppendCelO(PTR_FILL_OBJ fillO, void *data, UTI_LST *lst);
DLLSO	UTI_CEL*	AppendCelS(void *data, UTI_LST *lst);
DLLSO	void		DelOne (UTI_LST *lst, UTI_CEL *elt, void *data);
DLLSO	void		Detach(UTI_LST *list, UTI_CEL *elt);
DLLSO	int			StdFillO(UTI_CEL* newcel, void *data);
DLLSO	int			StdDellO(UTI_CEL* newcel, void *data);
DLLSO	int			AVLDellO(UTI_CEL* newcel, void *data);
DLLSO	int			DeleteDSO(DSO_xGen * app);
DLLSO	UTI_LST		*NewListA( );

DLLSO	UTI_CEL*	DelLastCelO(PTR_DELL_OBJ dellO, void *data, UTI_LST *lst);
DLLSO	int			NodeDellO(UTI_CEL* newcel, void *data);
DLLSO	int			LstDellO(UTI_CEL* newcel, void *data);
DLLSO	UTI_CEL*	StdFindO(UTI_TYPI *fmt, int nfmt, UTI_LST *lst, ...);
DLLSO	UTI_CEL*	InsBef(UTI_LST *list, UTI_CEL *bef, void *data);
DLLSO	UTI_CEL*	InsAft(UTI_LST *list, UTI_CEL *aft, void *data);
DLLSO	int			SmplFillO(UTI_CEL* newcel, void *data);
DLLSO	UTI_CEL*	SmplFindO(UTI_TYPI *l, short unused, UTI_LST *lst, ...);
DLLSO	int			SmplDellO(UTI_CEL* newcel, void *data);
DLLSO	UTI_CEL*	TaskFindO(UTI_TYPI *l, int unused, UTI_LST *lst, ...);
DLLSO	int			TaskDellO(UTI_CEL* newcel, void *data);
		int			LoadCorrespTGTCART(DSO_xGen	*pGen);
/* ------------------------------------------------------------------------	*/
/* Ruptures:																*/
/* Initialisatioon d'une rupture par l'utilisteur:							*/
/* (voir exmples).															*/
/* ------------------------------------------------------------------------	*/
DLLSO	short   UtiLectInitRupt(
				UTI_LECT *l, void ***SDat, short NRupt,
				int *OrdeRupt, MASK *MaskRupt, UTI_FCTRUPT *EnvRupt,
				short Nevnt);

/* ------------------------------------------------------------------------	*/
/* Divers Utilitaires: charge une requète danns une liste chaîné en une		*/
/* seule instruction.														*/
/* ------------------------------------------------------------------------	*/
DLLSO	UTI_LECT *LoadTable(DSO_xGen *pGen, UTI_LST **lst, char *user, char *passwd, char * base, char *req, char *ID);
/* ------------------------------------------------------------------------	*/
/* Création d'une structure de lecture par paquets sur un serveur ORACLE	*/
/* les lectures sont optimisées par un buffer de MARXARRAY lignes			*/
/* récupérées par transfert réseau:											*/
/* - Une seule affectation de curseur.										*/
/* - Une seule compilation d'ordre SQL.										*/
/* - Un seul ordre "Fetch"pour rapatrier 2000, 3000 ou + de lignes à la		*/
/*   seconde.																*/
/* seule instruction.														*/
/* ------------------------------------------------------------------------	*/
DLLSO	short   UtiLectCreateFAuto(
			char		*user,
			char		*pass,
			char		*base,
			UTI_LECT	**This,
			DSO_xGen	*pGen,
			char		*DynStmt,
			char		*ReqName);

/* ------------------------------------------------------------------------	*/
/* Détruit le curseur dont le connexion ID est cnx.						*/
/* ------------------------------------------------------------------------	*/
DLLSO	int		DeleteCursor(DSO_xGen *pGen, int cnx);
/* ------------------------------------------------------------------------	*/
/* Fonction de comparaison standarde de tous champs de 2 pseudo-structures	*/
/* contenues dans 2 lsources de lecture différentes, impliquées au sein		*/
/* d'une même Synchro, et donc possédant une certain nombre de champs en	*/
/* commun dans des fichiers triés selon ces clés.							*/
/* ------------------------------------------------------------------------	*/
DLLSO	int	StdCmp(struct SYNC *S, int i, int j);

/* ------------------------------------------------------------------------	*/
/* Copie en mémoire dynamique, une structure statique de destription		*/
/* utilisateur de sa structure fichier à lire								*/
/* (pour les requètes SQL, la construction de la description est			*/
/* automatique) car contenue par ORACLE.									*/
/* ------------------------------------------------------------------------	*/
DLLSO	UTI_TYPI *FmtICopy(UTI_TYPI *to, UTI_TYPI *FmtI, int n);

/* ------------------------------------------------------------------------	*/
/* Après destruction d'une structure de lecture, écrire les informations	*/
/* dans la base suivi.														*/
/* ------------------------------------------------------------------------	*/
DLLSO	int RapportLecture(UTI_LECT     *l);

/* ------------------------------------------------------------------------	*/
/* Création d'une structure d'inteface pour les écritures en SGBD.			*/
/* ------------------------------------------------------------------------	*/
DLLSO	short   UtiWriteCreateFAuto(
		char		*user,
		char		*pass,
		char		*base,
		UTI_LECT	**t,
		DSO_xGen	*pGen,
		char		*DynStmt,
		char		*ReqName
);
/* ------------------------------------------------------------------------	*/
/* Fonction d'écriture d'une information (lignes SGBD ou ligne de fichier)	*/
/* dans:																	*/
/* - Un tampon d'écriture si le buffer OUT n'est pas plein,					*/
/* - Exécuter une écriture multiple sur le serveur ORACLE (une seule		*/
/*   instruction.															*/
/* ------------------------------------------------------------------------	*/
DLLSO	int	UtiWrite(UTI_LECT *to, int evnS, int status);

/* ------------------------------------------------------------------------	*/
/* Fonction d'écriture effective du buffer vers ORACLE.						*/
/* ------------------------------------------------------------------------	*/
DLLSO	int	LectWriteLine(SCur *Cur);
DLLSO	int	FicWriteLine(UTI_LECT *to);

/* ------------------------------------------------------------------------	*/
/* Fonction initialisation d'une rupture sur une source.					*/
/* Dès que la rupture sur la source est détéctée, elle déclanche l'action	*/
/* fixée par l'utilisateur dans sa définition du CallBack.					*/
/* ------------------------------------------------------------------------	*/
DLLSO	int	UtiLectInitRupt2(
			UTI_LECT *l,
			short Nevnt, MASK *MaskRupt, UTI_FCTRUPT *EvnRupt,
			short NRupt, short NCalc, ...

);

DLLSO	int UtiLectInitRupt3(
			UTI_LECT *l,
			short Nevnt, MASK *MaskRupt, UTI_FCTRUPT *EvnRupt,
			short NRupt, short NCalc, ...

);

/* ------------------------------------------------------------------------	*/
/* Fonction de création d'une requète evant exécution (interne).			*/
/* ------------------------------------------------------------------------	*/
DLLSO	int   UtiCreateRequ(
			char		*user,
			char		*pass,
			char		*base,
			UTI_LECT	**t,
			DSO_xGen	*pGen,
			char		*DynStmt,
			char		*ReqName,
			int			Maxbuf
);
/* ------------------------------------------------------------------------	*/
/* Fonction d'exécution d'une requète créée.								*/
/* ------------------------------------------------------------------------	*/
DLLSO	int UtiExeRequ(
			DSO_xGen	*pGen,
			char		*user, char *password, char *base,
			char		*dynstmt
);
/* ------------------------------------------------------------------------	*/
/* Génération d'un fichier de format standard, à l'aide d'une requète.		*/
/* Pour flémards qui ne veulent pas écrire la liste d"champs retourné par	*/
/* la requète ou ont peur de se tromper de type.							*/
/* ------------------------------------------------------------------------	*/
DLLSO	int UtiGenStruct(
		DSO_xGen	*pGen,
		char		*user,  char *password, char *base,     char *dynstmt,
		char		*StrName,
		char		*filename,
		short		fmti
);
/* ------------------------------------------------------------------------	*/
/* Comparaison basique entre 2 "pseudos-structures".						*/
/* ------------------------------------------------------------------------	*/
DLLSO	int StdStructCmp(
		UTI_TYPI	*fmt,
		int			nfmt,
		void		**dati,
		void		**datj,
		short		*msk
);
/* ------------------------------------------------------------------------	*/
/* Faire pointer la règle de gestion standarde vers une règle maison.		*/
/* ------------------------------------------------------------------------	*/
DLLSO	int SetRGestion(UTI_LECT *l, char *col, UTI_PFCTRG fct);


/* ------------------------------------------------------------------------	*/
/* Non documentée pour l'instant à finir.									*/
/* ------------------------------------------------------------------------	*/
DLLSO	int GenWHENClause(DSO_xGen *pGen, char *whenfic);

/* ------------------------------------------------------------------------	*/
/* Retrouver une structure de lecture/écriture par son nom.					*/
/* ------------------------------------------------------------------------	*/
DLLSO	UTI_LECT * FindStrRW(DSO_xGen *pGen, char *Nom);
/* ------------------------------------------------------------------------	*/
/* Fonction d'exécution d'une requète mais la structure R/W n'est pas déjà	*/
/* crée.																	*/
/* ------------------------------------------------------------------------	*/
DLLSO	int UtiExeRequ2(UTI_LECT *l, char *dynstmt);

/* ------------------------------------------------------------------------	*/
/* Fonction d'analyse de syntaxe d'une condition complexe: retourne			*/
/* une structure When, qui est la base de l'arbre syntaxique à évaluer.		*/
/* On retrouve cette fonction dans les LOADERS, les Filtres LIGNES, les		*/
/* FILTRE de niveau FICHIER.												*/
/* ------------------------------------------------------------------------	*/
DLLSO	When*   SyntaxAnalyze(DSO_xGen  *pGen, char     *instruc, int line);

/* ------------------------------------------------------------------------	*/
/* Fonction de parcour/évaluation de l'arbre syntaxique.					*/
/* retourne VARI ou faux selon que la chaîne tampon est vérifiée ou non du	*/
/* point de vue de l'arbre syntaxique 'TreeCond'.							*/
/* Tampon ne sert que pour les arbres syntaxiques fonctionnant au niveau	*/
/* chaîned de caractères et pas dans le cas de conditions sur des champs	*/
/* dejà lus et stockés.														*/
/* ------------------------------------------------------------------------	*/
DLLSO	int		ConditionTree(DSO_xGen *pGen, char *tampon, When *TreeCond, int evnS);
DLLSO	double	CmpAVL(DSO_xGen *pGen, When *ni, int evnS);
DLLSO	double	CmpFields(DSO_xGen *pGen, When *ni, int evnS);

/* ------------------------------------------------------------------------	*/
/* SQLLoader "Maison". Fonctionne comme les autres loaders en simple.		*/
/* - ficctl : fichier CTL.													*/
/* - puis login ORACLE.														*/
/* ------------------------------------------------------------------------	*/
DLLSO	int   UtiSQLLoader(DSO_xGen   *pGen, char     *ficctl, char *user, char *passwd,char *base);

/* ------------------------------------------------------------------------	*/
/* Initialiser le début d'une tâche ou sous tâche.							*/
/* ------------------------------------------------------------------------	*/
DLLSO	int UTI_BeginTask(DSO_xGen *pGen, char *taskname, int level);
/* ------------------------------------------------------------------------	*/
/* Finir une tâche ou sous tâche dont le nom est passé en paramètre.		*/
/* ------------------------------------------------------------------------	*/
DLLSO	int UTI_EndTaskName(DSO_xGen *pGen, char *taskname);
/* ------------------------------------------------------------------------	*/
/* Finir une tâche ou sous tâche dont l'adresse est passée en paramètre.	*/
/* ------------------------------------------------------------------------	*/
DLLSO	int UTI_EndTaskAddr(DSO_xGen *pGen, UTI_TASK *taski);

/* ------------------------------------------------------------------------	*/
/* Récupérer la colonne dont le nom est passé en paramètre.					*/
/* Après description de table en mémoire.									*/
/* ------------------------------------------------------------------------	*/
DLLSO	UTI_COL *GetTableCol(DSO_xGen   *pGen, UTI_TABLE *table, char *nomcol);
/* ------------------------------------------------------------------------	*/
/* Description de table en mémoire.											*/
/* ------------------------------------------------------------------------	*/
DLLSO	UTI_TABLE *DescTable(DSO_xGen   *pGen, char *table, char *owner, char *user, char *passwd, char * base);
/* ------------------------------------------------------------------------	*/
/* Copie rappide d'une table d'un serveur vers un autre.					*/
/* ------------------------------------------------------------------------	*/
DLLSO	int CopyTableInterServer(DSO_xGen     *pGen, char *owner,
						   char *tabfr, char *userfr, char *pwdfr, char *bdfr,
						   char *tabto, char *userto, char *pwdto, char *bdto,
						   char *Where, char *Format);

/* ------------------------------------------------------------------------	*/
/* Connexion au contexte principal.											*/
/* ------------------------------------------------------------------------	*/
DLLSO	int OConnect(char *user, char *pass, char*inst);
/* ------------------------------------------------------------------------	*/
/* Information en cas d'erreur de format d'appel de la librairie.			*/
/* ------------------------------------------------------------------------	*/
DLLSO	void DSO_Usage(char **argv, char *stropt);
/* ------------------------------------------------------------------------	*/
/* Chargement des informations sur les traitements (modules) applicatifs.	*/
/* ------------------------------------------------------------------------	*/
DLLSO	int UTI_LoadDSOTRT(DSO_xGen   *pGen);
/* ------------------------------------------------------------------------	*/
/* Récupération de la date de traitement (DSO).								*/
/* ------------------------------------------------------------------------	*/
DLLSO	int DSO_GetDateTrt(DSO_xGen *pGen);
/* ------------------------------------------------------------------------	*/
/* Mise à jour en fin de tâche des informations de suivi de traitement		*/
/* dans les tables de suivi des traitements.								*/
/* ------------------------------------------------------------------------	*/
DLLSO	int UTI_UpdEndTask(DSO_xGen *pGen, long nlignes, int typreq, char *nomtable);
/* ------------------------------------------------------------------------	*/
/* Destruction d'un objet de synchronisation et de tous les sous-objets		*/
/* dépendants.																*/
/* ------------------------------------------------------------------------	*/
DLLSO	int DSO_SyncDelete(UTI_SYNC *sy);
/* ------------------------------------------------------------------------	*/
/* Récupération d'un paramètre de la ligne de commande.						*/
/* ------------------------------------------------------------------------	*/
DLLSO	char *GetParm(DSO_xGen *pGen, char *nmopt);
/* ------------------------------------------------------------------------	*/
/* Ajout d'un paramètre à la liste des couples paramètre valeur disponibles	*/
/* ------------------------------------------------------------------------	*/
DLLSO	short AddParm(DSO_xGen *pGen, char *nmopt, char *valopt);
/* ------------------------------------------------------------------------	*/
/* Destructioin d'un arbre syntaxique.										*/
/* ------------------------------------------------------------------------	*/
DLLSO	void DelTreeCond(struct wh      *TreeCond);
/* ------------------------------------------------------------------------	*/
/* Pose d'un filtre de niveau fichier.										*/
/* ------------------------------------------------------------------------	*/
DLLSO	short RGFilterFILE(char *expr, UTI_PFCTRG pfct, UTI_LECT *l, short nw, UTI_LECT *w1, ...);
DLLSO	short FilterLINE(char *name, UTI_PFCTRG pfct, UTI_LECT *w1);

/* ------------------------------------------------------------------------	*/
/* Pose d'un filtre de niveau Ligne.										*/
/* ------------------------------------------------------------------------	*/
DLLSO	short RGFilterLINE(char *name, char *expr, int type, UTI_PFCTRG callback, short nw, UTI_LECT *w1, ...);

/* ------------------------------------------------------------------------	*/
/* Chargement de la liste des colonnes d'une contrainte ORACLE.				*/
/* ------------------------------------------------------------------------	*/
DLLSO	UTI_LST *LoadCtrCols(
					DSO_xGen	*pGen,
					char *table, char *contrainte, char *owner,
					char *user, char *passwd, char * base);

/* ------------------------------------------------------------------------	*/
/* Chargement de la liste des colonnes d'un index ORACLE.					*/
/* ------------------------------------------------------------------------	*/
DLLSO	UTI_LST *LoadIndCols(
					DSO_xGen	*pGen,
					char *table, char *index, char *owner,
					char *user, char *passwd, char * base);

/* ------------------------------------------------------------------------	*/
/* Génération d'une structure d'un index ORACLE.							*/
/* ------------------------------------------------------------------------	*/
DLLSO	int GenIndex(DSO_xGen *pGen, UTI_INDEX	*ixi);
/* ------------------------------------------------------------------------	*/
/* Génération d'une structure d'une constrainte ORACLE.						*/
/* ------------------------------------------------------------------------	*/
DLLSO	int GenConstraint(DSO_xGen *pGen, UTI_CONSTRAINT      *cti, char *user, char *passwd, char * base);
/* ------------------------------------------------------------------------	*/
/* Génération des indexs d'une table ORACLE.								*/
/* ------------------------------------------------------------------------	*/
DLLSO	int GenIndexS(DSO_xGen *pGen, UTI_TABLE       *Table);
/* ------------------------------------------------------------------------	*/
/* Génération d'un ou plusieurs index ORACLE dans une structure table		*/
/* ORACLE.																	*/
/* ------------------------------------------------------------------------	*/
DLLSO	short LoadIdxTable(
				   DSO_xGen     *pGen, UTI_TABLE *table,
				   char *user, char *passwd, char * base,
				   char *index);
/* ------------------------------------------------------------------------	*/
/* Génération d'une ou plusieurs contraintes ORACLE dans une structure table*/
/* ORACLE.																	*/
/* ------------------------------------------------------------------------	*/
DLLSO	short LoadCtrTable(
				   DSO_xGen     *pGen, UTI_TABLE *table,
				   char *user, char *passwd, char * base,
				   char *contrainte);

/* ------------------------------------------------------------------------	*/
/* Chargement complet de la desciption des objets et sous-objets définissant*/
/* une structure représetnant une table ORACLE.								*/
/* ------------------------------------------------------------------------	*/
DLLSO	short LoadAllTable(
				DSO_xGen *pGen,
				char *table, char *owner, char *index,
				char *user, char *passwd, char * base,
				UTI_TABLE **Table);

/* ------------------------------------------------------------------------	*/
/* destruction d'une structure représetnant une table ORACLE.				*/
/* ------------------------------------------------------------------------	*/
DLLSO	short DelInfosTable(UTI_TABLE *Table);
/* ------------------------------------------------------------------------	*/
/* libération d'une structure de format de elcture/écriture.				*/
/* ------------------------------------------------------------------------	*/
DLLSO	void FmtIDel(UTI_TYPI *fmt, int n);
/* ------------------------------------------------------------------------	*/
/* récupération de l'adresse d'une structure de lecture/écriture à partir	*/
/* de son nom.																*/
/* ------------------------------------------------------------------------	*/
DLLSO	UTI_LECT	*GetRWStruct(DSO_xGen *pGen, char *ReqName);
/* ------------------------------------------------------------------------	*/
/* récupération de l'adresse d'une structure de lecture/écriture figurant	*/
/* dans une synchro à partir de son nom.									*/
/* ------------------------------------------------------------------------	*/
DLLSO	UTI_LECT	*GetSYStruct(UTI_SYNC *Sy, char *ReqName);

/* ------------------------------------------------------------------------	*/
/* Traitement commun et standard d'une entête DSO.							*/
/* normalement ce  CallBack devrait plutôt être mis dans la partie			*/
/* spécifique DSO.															*/
/* ------------------------------------------------------------------------	*/
DLLSO	int   TailHead(UTI_LECT *to, int evnS);
/* ------------------------------------------------------------------------	*/
/* CallBack standard analysant simplement le résultat de l'arbre syntaxique	*/
/* spécifique DSO.															*/
/* ------------------------------------------------------------------------	*/
DLLSO	int   StdWhen(UTI_LECT *to, int evnS, long j);
/* ------------------------------------------------------------------------	*/
/* Génération d'un script de duplication d'un ou plusieurs indexs d'1 table	*/
/* ------------------------------------------------------------------------	*/
DLLSO	int LoadWriteIndexes(DSO_xGen* pGen,
		       char *user, char *passwd,
		       char *base, char *owner, char *table, char *ficsql, ...);
/* ------------------------------------------------------------------------	*/
/* Attente pendant un délai de nbhours en heures (la chîne est un float)	*/
/* ------------------------------------------------------------------------	*/
DLLSO	int Waiting(char      *nbhours);
/* ------------------------------------------------------------------------	*/
/* Compare 2 date sous un meêm format et stockées dans des chaînes.			*/
/* ------------------------------------------------------------------------	*/
DLLSO	int CompareDate(char * date1, char * date2);

/* ------------------------------------------------------------------------	*/
/* Génère un script de copie des toute une table ORACLE, de ses indexs, ses	*/
/* constraintes...															*/
/* ------------------------------------------------------------------------	*/
DLLSO	short CopyAllTable(DSO_xGen *pGen,
					   char *owner,
					   char *user, char *passwd,
					   char *base, char *table, char *ficsql);

/* ------------------------------------------------------------------------	*/
/* Génération d'un CLAUSE SELECT .... FROM [+WHERE] à partir de toutes les	*/
/* colonnes d'une TABLE.													*/
/* ------------------------------------------------------------------------	*/
DLLSO	char *GenFromClause(
			DSO_xGen	*pGen,
			char		*owner,
			char		*tabfr,
			char		*userfr,
			char		*pwdfr,
			char		*bdfr,
			char		*date_format,
			char		*Where);
/* ------------------------------------------------------------------------	*/
/* Recherche d'une cellule dans une liste par une liste de valeurs chaînes	*/
/* de caractères.															*/
/* ------------------------------------------------------------------------	*/
DLLSO	UTI_CEL *StrFindO(UTI_TYPI *l, int unused, UTI_LST *lst, ...);


/* ------------------------------------------------------------------------	*/
/* Fonctions de comparaisons:												*/
/* internes.																*/
/* ------------------------------------------------------------------------	*/
int	StdUCmp(UTI_LECT *li, int *tbpos, int nelt, int evnx);
int	StdXCmp(UTI_LECT *li, void **st1, void **st2, int *tbpos, int *modif, int nelt);
int	StdYCmp(AVLT *avl, void **st1, void **st2);
int	StdZCmp(UTI_LECT *li, void **st1, void **treesd, long offset2, int *tbpos, int *modif, int nelt);

/* ------------------------------------------------------------------------	*/
/* Insertion d'un élément dans un dictionnaire AVL.							*/
/* ------------------------------------------------------------------------	*/
DLLSO	int   AVLInsert(AVLT *avl, NODE *newcle);
/* ------------------------------------------------------------------------	*/
/* Insertion d'un élément dans un dictionnaire AVL fichier.					*/
/* ------------------------------------------------------------------------	*/
DLLSO	int	AVLFInsert(AVLT *avl, FNODE *newcle, FILE *ftmp);
/* ------------------------------------------------------------------------	*/
/* destruction d'un élément dans un dictionnaire AVL fichier.				*/
/* ------------------------------------------------------------------------	*/
DLLSO	int	DelKey(void **DelKey, AVLT *avl);

/* ------------------------------------------------------------------------	*/
/* recherche d'un objet complexe dans un dictionnaire AVL.					*/
/* A FAIRE:créer une méthode pour faire des requêtes avecc des signes < >=	*/
/* ------------------------------------------------------------------------	*/
DLLSO	NODE	*AVLFindO(AVLT *avl, ...);
DLLSO	NODE	*AVLRangO(AVLT *avl, ...);
DLLSO	NODE	*AVLFindX(AVLT *avl, int nkey, char **tbname, void **tbkeys);
/* ------------------------------------------------------------------------	*/
/* Copie d'une peseudo-strucutre.											*/
/* ------------------------------------------------------------------------	*/
DLLSO	void    **CopyPseudoStru(UTI_LECT *l);
/* ------------------------------------------------------------------------	*/
/* Libération d'un dictionnaire AVL.										*/
/* ------------------------------------------------------------------------	*/
DLLSO	short   FreeWalk(NODE *racine);
/* ------------------------------------------------------------------------	*/
/* recherche d'un objet pseudo-structure dans un dictionnaire AVL.			*/
/* ------------------------------------------------------------------------	*/
DLLSO	NODE*   AVLFind(AVLT *avl, void** tofind);
/* ------------------------------------------------------------------------	*/
/* libération d'une peseudo-strucutre.										*/
/* ------------------------------------------------------------------------	*/
DLLSO	short	DelPseudoStruc(UTI_LECT *t, void **Data);
/* ------------------------------------------------------------------------	*/
/* TRI avec Indexation d'un fichier.										*/
/* ------------------------------------------------------------------------	*/
DLLSO	int	UtiLectSortFic
					(
						char		*FicRep, char *FicDat,
						char		*OutRep, char *OutFic,
						DSO_xGen	*pGen,
						short		NfmtI,
						UTI_TYPI	*FmtI,
						short		Maxbuf,
						long		MaxNode,
						char		*ReqName,
						short		nHead,
						short		nTail, ...
						);
/* ------------------------------------------------------------------------	*/
/* Fonctions internes AVL.													*/
/* ------------------------------------------------------------------------	*/
int		SimpleRotateLeft(NODE *x, NODE *u, NODE **racine);
int		SimpleRotateRight(NODE *x, NODE *u, NODE **racine);
int		RotateLeftAndRight(NODE *x, NODE *u, NODE *v, NODE **racine);
int		RotateRightAndLeft(NODE *x, NODE *u, NODE *v, NODE **racine);
int		DelMovLeaf(NODE *clecur, NODE *DelLeaf, NODE **racine);
int		GetLevel(NODE *Node);
int		SetLevel( NODE *Node);
int		DelSecondaryTreeLV(short minlevel, AVLT *avl, FILE *ftmp, long nelt);
int		FlushhSecondaryTreeLV(AVLT *miniavl, FILE *ftmp);
FNODE	*NewFNODE(long offset, FNODE*old, FILE *ftmp);
int		WriteWalkUp(FNODE *racine, FILE *ftmp, AVLT *avl, FILE *outfic);
int		RecurWriteWalkUp(FNODE *racine, FILE *ftmp, FILE *infic, FILE *outfic, char *tampon);
int		ListToDesti(long lsdata, FILE *ftmp, FILE *from, FILE *dest, char *tampon);
int		AVLSmplInsert(FNODE *fadd, AVLT *avl, NODE *newcle);
int		AddSecondaryKey(AVLT *avl, FNODE *newcle);
int		RestContext(UTI_LECT *li, void **sd, long s1, long s3, long s4);
void**	SaveContext(UTI_LECT *li, long *s1, long *s3, long *s4);
FNODE*	ReadNODE(long offset, FILE *ftmp, NODE *porteur, AVLT *avl, void*** psd);
long	FNewListV( FILE *ftmp, UTI_FLST *newlst);
long	FAppendCelS( UTI_LECT *lect, FNODE *newcle, FILE *ftmp, UTI_FLST *newlst, long key);
long	AppendFcle(FILE *ftmp, FNODE *newcle);
short	MajFNODES(int nb, AVLT *avl, FILE *ftmp, ...);
void	SearchPPParent(char *st, char **pc1, char **pc2);




/* Pour compatibilité avec NT et éviter un WARNING:	*/
#ifdef _WIN32
extern void sqlglm( char*, size_t*, size_t* );
#endif



/* -----------------------------------------------------------------------	*/
/* DENNIERS ajouts au 23.12.2003.											*/
/* Il y a de nouvellles fonctions à préserver de la version du 23 12 2003	*/
/* MAIS il faut aussi garder les Evolutions primordiales qui sont dans le	*/
/* projet courrant (tris de fichier, filtres dynmaiques, écriture			*/
/* automatique dans des fichiers plutôt que dans ORACLE.					*/
/* pas implémentés dans la versddion/
/* _______________________________________________________________________	*/
/* -----------------------------------------------------------------------	*/
DLLSO	void sup_comments(char *from, char *to);


/* -----------------------------------------------------------------------	*/
/* Format de base pour les Objets Applicatid qui sont stockés dans le DICO	*/
/* de tous les objets applicatifs utilisés par le module, si l'on veut qu'il*/
/* soit géné en automatique.												*/
/*																			*/
/* L'objet Applicatif contient pour l'instanbt peu d'informations:			*/
/* - Nom littéraire.														*/
/* - CharID sous forme de chaîne unique déterminée par le programmeur.		*/
/* - LongID sous forme de long unique déterminée par le programmeur ou bien	*/
/*   statique incrémental selon la configuration.							*/
/* - Type de l'Objet Applicatif. Cela peut être:							*/
/*    => LECTURE FICHIER													*/
/*    => ECRITURE FICHIER													*/
/*    => LECTURE FETCH														*/
/*    => ECRITURE FETCH														*/
/*    => LECTURE MEMOIRE													*/
/* Enfin, on laisse la fonctionnalité mais ce saura à determiner + tard.	*/
/* D'autres champs pourraient être envisagés.								*/



/* Pour l'instant, un index sur le CharID nous suffit.						*/
/* -----------------------------------------------------------------------	*/


int	 CallSUM(UTI_LECT *l, int evS);
int	 CallCNT(UTI_LECT *l, int evS);
int	 CallCUM(UTI_LECT *l, int evS);
int	 CallINI(UTI_LECT *l, int evS);
int	 CallAXI(UTI_LECT *l, int evS);
int	 CallCumul(UTI_LECT *l, int evS);


/*//////////////////////////////////////////////////////////////////////////*/
/* Frabrique un noeud avec une structure fonctionnel au format "descripteur	*/
/* de flux, puis y mets les infos de la structure dans la liste chaînee des	*/
/* infos ayant même clé d'index.											*/
/* En din de fonction , on a un Node prêt à être inséré dans l'arbre.		*/
/* Puisqu'un descripteur standard est associé à la structure à insérer, il	*/
/* suffit de passer une liste de couples (nom ptr de champ, valeur) suvie	*/
/* enfin d'un NULL terminateur.												*/
/*																			*/
/* Il faut juste faire attention de passer:									*/
/* - une chaîne de caractères pour ORA_STR. exemples: "ID1"					*/
/* - mais un pointeur de long. exmemple &a pour: a long;					*/
/* - et un pointeur de pointeur. exmemple &f1 pour: UTI_LECT *f1			*/
/*																			*/
/*//////////////////////////////////////////////////////////////////////////*/
DLLSO	NODE *MakeNode(AVLT *avl, ...);
/* -----------------------------------------------------------------------	*/
/* Création d'un AVL pour raisons fonctionnelles:							*/
/* - En entrée:																*/
/*		* pointeur général													*/
/*		* format descripteur standard.										*/
/*		* nombre d'éléments du descripteur.									*/
/* Ensuite suit n couples de (nom colonnes, "ASC"|"DESC") qui serviront		*/
/* d'index composite aux structures dévrivant de cette clé mais avec en plus*/
/* des pointeurs sur d'autres informations:									*/
/*																			*/
/* Exemple																	*/
/* struct{																	*/
/*   char *clé1																*/
/*   long *clé2																*/
/*   /* autres pointeurs sur les attributs de l'objet)						*/
/* }																		*/
/*																			*/
/* L'index peut être UNIQUE ou NON, donc les noeuds gèrent une liste		*/
/* d'occurences par clé.													*/
/* La fonction initialise un AVL sabs initialisaer de structure UTI_LECT,	*/
/* Car ICI il n'y acune notion de SGBD, il s'agit seulmement d'ajouter des	*/
/* objets structurés et applicatif mémoire dans un ensemble constemment		*/
/* Ordonné.																	*/
/* -----------------------------------------------------------------------	*/
DLLSO	AVLT	*UtiLectCreatSAVLOnly
					(
						DSO_xGen	*pGen,
						UTI_TYPI	*fmti,
						short		nfmti, ...
						);
/* -----------------------------------------------------------------------	*/
/* ALLOC des AVL systeme.													*/
/* -----------------------------------------------------------------------	*/
DLLSO	AVLT *AllocAVLLect(DSO_xGen *pGen);
DLLSO	AVLT *AllocAVLPrID(DSO_xGen *pGen);
DLLSO	int AddUpdProcessRQ(long PID, DSO_xGen *srcg, AVLT	*clients);
DLLSO	UTI_LECT * GetLect(DSO_xGen *pGen, AVLT *avl, char *KeyVal);
DLLSO	DSO_xGen * GetpGen(DSO_xGen *pGen, AVLT *avl, long *KeyVal);
DLLSO	UTI_FILTER *RGTreeLINE(char *name, char *expr, UTI_LECT *l1);
DLLSO	int FromIntoclause(
			DSO_xGen	*pGen,
			char		*owner,
			char		*tabfr,
			char		*userfr,
			char		*pwdfr,
			char		*bdfr,
			char		*tabto,
			char		*Format,
			char		*RqFrom,
			char		*RqInto,
			char		*identif,
			char		*prefix,
			int			*nchamps
			);
DLLSO	int FromIntoclause2(
			DSO_xGen	*pGen,
			char		*owner,
			char		*tabfr,
			char		*userfr,
			char		*pwdfr,
			char		*bdfr,
			char		*tabto,
			char		*Format,
			char		*RqFrom,
			char		*RqInto,
			char		*identif,
			char		*prefix,
			int		*nchamps,
			char		*FileTo,
			char		*SourceForFile,
			char		*WriteInto
			);
DLLSO	int UtiGenStructFMTO(
			DSO_xGen	*pGen,
			char		*user,
			char		*password,
			char		*base,
			char		*dynstmt,
			char		*StrName,
			char		*filename,
			short		fmti,
			char		*table);

DLLSO	void	*GetAppObj(DSO_xGen *pGen, char *KeyVal);
DLLSO	AVLT *AllocAVLPrObj(DSO_xGen *pGen);
DLLSO	char *SetParm(DSO_xGen *pGen, char *nmopt, char *valopt);
DLLSO	void	*GetRefID(UTI_LECT *l, long li, char *Nom);
DLLSO	int		SetRefID(UTI_LECT *l, long li, char *Nom, void *ptrval);

DLLSO	void	**GetFirst(NODE *nd);
DLLSO	void	**GetNext(NODE *nd);
DLLSO	void	**GetLast(NODE *nd);
DLLSO	int		CallRGCols(UTI_LECT *reflec);
DLLSO	int CopyDatToBind(UTI_LECT *to, int evnS);
DLLSO	int	UtiLectCreateAVLAdd
					(
						UTI_LECT	**t,
						DSO_xGen	*pGen,
						char		*ReqName,
						int			nkey,		/* nombre de champs d'indexs*/
						char		**tbkey,
						UTI_TYPI	*FmtI,
						int			NfmtI
						);

DLLSO	int	ExisteTable(
			DSO_xGen	*pGen,
			char		*user,
			char		*pass,
			char		*base,
			char		*owne,
			char		*tabl
			);
DLLSO	char*	FormatteSQL(int tb, char *text);
DLLSO	char *AsAlias(char *type, char *cnst);

/*//////////////////////////////////////////////////////////////////////////*/
/* NOYuti17.h chargé.														*/
/*//////////////////////////////////////////////////////////////////////////*/
#define NOYUTI
