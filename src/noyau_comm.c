/* ------------------------------------------------------------------------	*/
/*						Interface Monitoring                                */
/*																			*/
/* Intégration des fontions de MONITORING transmises par Chris.TRUTTMANN	*/
/* ------------------------------------------------------------------------	*/
#define TOOLSEXP

#ifndef NOYUTI
	#include "noyau_util.h"
#endif


#ifndef MONITORING
	#include "noyau_comm.h"
#endif



/* -------------------------------------------------------------------------*/
/* Variables monitoring														*/
/* -------------------------------------------------------------------------*/
#define TRT_EN_COURS 1
#define TRT_FINI 2
#define TRT_EN_ERREUR 3
#define TRT_BLOQUE  7
#define TRT_EN_ATTENTE 8

#define REJ_ERR 1			/* Erreur par defaut */
#define REJ_ERR_DBL 2		/* Erreur Doublon */		
#define REJ_ERR_FIC 3		/* Erreur de lecture sur un fichier */
#define REJ_ERR_INT 4		/* Erreur interne au monitoring */
#define REJ_ERR_DOS 5		/* Erreur sur un dossier */
#define REJ_ERR_SQL 6		/* Erreur SQL */
#define REJ_ERR_REF 7		/* Erreur de référentiel */
#define REJ_ERR_CTR 8		/* Erreur sur un contrat */
#define REJ_ERR_SS_DOS 9	/* Erreur sur un sous dossier */
#define REJ_ERR_COHE 10		/* Erreur de cohérence des données */

/* -------------------------------------------------------------------------*/
/* Requêtes utilisées par le PILOTE											*/
/* -------------------------------------------------------------------------*/
char	*mon1="\
INSERT into suivi_trt\
(id_trt, dt_debut_trt, etat_trt, id_util, id_typ_trt, dt_val) VALUES \
(%d, sysdate, 1, 1, 1, to_date(sysdate,'DD/MM/RRRR'))";

char	*mon2="UPDATE suivi_trt set etat_trt=%d WHERE id_trt=%d";

char	*mon3="\
INSERT into suivi_trt_trace(id_trt, lb_trc) VALUES \
(%d, '%s')";

/* requete qui verifie qu'un traitement n'est pas déja en cours */
char	*mon4="\
SELECT count(*) from suivi_trt WHERE id_typ_trt=%d \
AND etat_trt!=3 AND etat_trt!=2 AND \
to_char(dt_val,'DD/MM/RRRR')='%s' ";

/* requete qui verifie les exclusions mutuelles sur un traitement */
char	*mon5="\
SELECT count(*) from suivi_trt WHERE  \
(etat_trt=1 OR etat_trt=6) AND \
id_typ_trt in ( \
        select id_typ_trt2 from SUIVI_REF_EXCLUSION_MUTUELLE \
        WHERE id_typ_trt1=%d UNION \
        select id_typ_trt1 from SUIVI_REF_EXCLUSION_MUTUELLE \
        WHERE id_typ_trt2=%d) ";

/* Insertion d'un rejet dans la table du monitoring */
char	*mon6="\
INSERT INTO SUIVI_REJET (ID_REJET, ID_TRT, ID_CD_REJET, LB_REJET, VAL_REJET) VALUES \
(%f, %d, %d, '%s', '%s')";

/* Insertion d'un warning dans la table du monitoring */
char	*mon7="\
INSERT INTO SUIVI_WARNING (ID_WARNING, ID_TRT, CD_WARNING, LB_WARNING, VAL_WARNING) \
values (SUIVI_SEQ_ID_WARNING.nextval, %d, '%s','%s', '%s')";

/* Insertion d'un rejet fils dans la table du monitoring */
char	*mon8="\
INSERT INTO SUIVI_REJET_DEP (ID_REJET_DEP, ID_REJET, ID_REJET_FILS) VALUES \
(SUIVI_SEQ_ID_REJET_DEP.nextval, %f, %f)";


typedef struct ST_S{
	double	*curseq;
}curval;

typedef struct ST_N{
	double	*nxtseq;
}nxtval;


/****************************************************************************/
/*																			*/
/****************************************************************************/
DLLSO	int DSO_BeginTraceBase(DSO_xGen *pGen, UTI_LECT *l1, long seq)
{
	int		Retour;
	char	rq[500];
	UTI_LECT	*l2=NULL;
	UTI_LECT	*l3=NULL;
	double		*cnt, **pcnt=&cnt;
	double		*cnt_exmut, **pcnt_exmut=&cnt_exmut; 


	/* On verifie que le traitement n'est pas deja en cours (mon4) */
	sprintf(rq, mon4, 1, "20/12/2005");
	Retour = UtiLectCreateFAuto(
		pGen->MainUname, pGen->MainPassw, pGen->MainInsta,
		&l2, pGen, rq, "ID1");
	l2->FetchOrRead(l2);
	pcnt		=	(double **)l2->Data[l2->Curline];
	if (**pcnt != 0)	{ /* Traitement deja en cours */
		Retour=3;  
		return Retour;
	}
	
	/* On verifie les exclusions mutuelles sur le traitement (mon5) */
	sprintf(rq, mon5, 1, 1);
	Retour = UtiLectCreateFAuto(
		pGen->MainUname, pGen->MainPassw, pGen->MainInsta,
		&l3, pGen, rq, "ID1");
	l3->FetchOrRead(l3);
	pcnt_exmut		=	(double **)l3->Data[l3->Curline];
	if (**pcnt_exmut != 0)	{ /* Traitement en exclusion mutuelle */
		Retour=4;  
		return Retour;
	}


	sprintf(rq, mon1, seq);
	/*UtiExeRequ(l1->pGen, pGen->MainUname, pGen->MainPassw, pGen->MainInsta, rq);*/
	Retour = UtiExeRequ2(l1, rq);
	
	return Retour;
}
/****************************************************************************/
/*																			*/
/****************************************************************************/
DLLSO	int DSO_EndTraceBase(UTI_LECT *l1, long seq, short etat)
{
	int		Retour;
	char	rq[200];

	sprintf(rq, mon2, etat, seq);
	Retour = UtiExeRequ2(l1, rq);
	return Retour;
}
/****************************************************************************/
/****************************************************************************/
DLLSO	int DSO_TraceBase(UTI_LECT *l1, char *msg, long seq)
{
	int		Retour;

	char	rq[200];

	sprintf(rq, mon3, seq, msg);

	Retour = UtiExeRequ2(l1, rq);
	return Retour;
}
/****************************************************************************/
/****************************************************************************/
DLLSO	int DSO_ErreurBase(DSO_xGen *pGen, UTI_LECT *l1,
					 long id_trt, double *id_rejet, short cd_rejet,
					 char *lib_rejet, char *val_rejet )
{
	int			Retour;
	double		*cnt_rej, **pcnt_rej=&cnt_rej;
	UTI_LECT	*l2=NULL;
	double		id_rejet_pere;

	char	rq[500];

	if (*id_rejet == 0.0) {
		id_rejet_pere = 0.0;
	}	
	else {
		id_rejet_pere=*id_rejet;
	}
	
	/* Allocation d'un nouveau numero de sequence pour le rejet */
	Retour = UtiLectCreateFAuto(
		pGen->MainUname, pGen->MainPassw, pGen->MainInsta,
		&l2, pGen, "select suivi_seq_id_rejet.nextval from dual", "ID1");
	l2->FetchOrRead(l2);
	pcnt_rej		=	(double **)l2->Data[l2->Curline];
	id_rejet = *pcnt_rej;


	DSO_Trace(pGen, 1, "*id_rejet %f",*id_rejet);

	sprintf(rq, mon6, *id_rejet, id_trt, cd_rejet, lib_rejet, val_rejet);
	Retour = UtiExeRequ2(l1, rq);
	
	if (id_rejet_pere != 0.0) {
		sprintf(rq, mon8, id_rejet_pere, id_rejet);
		Retour = UtiExeRequ2(l1, rq);
	}
	*id_rejet=12345;
	return Retour;
}
/****************************************************************************/
/****************************************************************************/
DLLSO	int DSO_WarningBase(
				UTI_LECT *l1, long id_trt,
				char *cd_warn, char *lib_warn, char *val_warn)
{
	int		Retour;

	char	rq[500];

	sprintf(rq, mon7, id_trt, cd_warn, lib_warn, val_warn);

	Retour = UtiExeRequ2(l1, rq);
	return Retour;
}
