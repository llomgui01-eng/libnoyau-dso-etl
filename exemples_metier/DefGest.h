/****************************************************************************/
/****************************************************************************/
/*                         -- GEST --										*/
/****************************************************************************/
/****************************************************************************/

/****************************************************************************/
/*(1)************** Structures Formats Entêtes et Fin ***********************/
/****************************************************************************/

/* -------------------------------------------------------------------------*/
/* Infos Entête fichiers:													*/
/* -------------------------------------------------------------------------*/
#define	NFMTHEAD_GEST	9
UTI_TYPI	FmtHead[NFMTHEAD_GEST]=
{
	{0, 0, ORA_STR,	2,	NULL,			NULL,		"enr_cd",		0},
	{0, 0, ORA_STR,	2,	NULL,			NULL,		"mtrt",			0},
	{0, 0, ORA_STR,	4,	NULL,			NULL,		"atrt",			0},
	{0, 0, ORA_STR,	2,	NULL,			NULL,		"jj",			0},
	{0, 0, ORA_STR,	2,	NULL,			NULL,		"mm",			0},
	{0, 0, ORA_STR,	2,	NULL,			NULL,		"ss",			0},
	{0, 0, ORA_STR,	2,	NULL,			NULL,		"aa",			0},
	{0, 0, ORA_STR,	2,	NULL,			NULL,		"hetrre",		0},
	{0, 0, ORA_STR,	2,	NULL,			NULL,		"metrre",		0}
};
/* -------------------------------------------------------------------------*/
/* Infos Fin fichiers:														*/
/* -------------------------------------------------------------------------*/
#define	NFMTTAIL_GEST	4
UTI_TYPI	FmtTail[NFMTTAIL_GEST]=
{
	{0, 0, ORA_STR,	2,	NULL,			NULL,		"enr_cd",		0},
	{0, 0, ORA_INT,	7,	NULL,			NULL,		"nber04",		0},
	{0, 0, ORA_STR,	8,	NULL,			NULL,		"datrre",		0},
	{0, 0, ORA_STR,	4,	NULL,			NULL,		"hetrre",		0}
};

/****************************************************************************/
/*(2)****************** Structures Formats Fichiers *************************/
/****************************************************************************/
/* -------------------------------------------------------------------------*/
/* Contrat:																	*/
/* cd_enr=code 01.															*/
/* -------------------------------------------------------------------------*/
#define NFMTCONTRAT_GEST 40
UTI_TYPI	FmtContrat[NFMTCONTRAT_GEST]=
{
	// Partie commune aux divers code lignes
	{0, 0, ORA_INT,	2,	NULL,			 NULL,		"typ_enr",		0},
//	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"nu_sieg",		0},
//	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"nu_cont",		0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"id_ext1",		0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"id_ext2",		0},

	{0, 0, ORA_STR,	13,	NULL,			 NULL,		"nu_eng",		0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typcont",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_cont",	0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif",		0},
	// Spécifique Contrats code 01:
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_val",	0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"cle_cont",		0},
//	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"src",			0},
	{0, 0, ORA_INT,	2,	NULL,			 NULL,		"id_src",		0},

	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"nu_grp",		0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"code_eco",		0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"seg_clt",		0},
	{0, 0, ORA_STR,	4,	NULL,			 NULL,		"dev",			0},
	{0, 0, ORA_STR,	23,	NULL,			 NULL,		"rib_inv",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_dep",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"ind_cre_riq",	0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"code_pcs",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"code_ent",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"i_int_prepo",	0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mt_pret",		0},
	{0, 0, ORA_INT,	2,	NULL,			 NULL,		"nu_ass",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_ech",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_ouv",		0},
	{0, 0, ORA_STR,	4,	NULL,			 NULL,		"dure",			0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"nat_eng",		0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"typamo",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"i_rev89",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"i_conv",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"i_conf",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fin_vie",	0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_prm_ver",	0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"role",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"i_reno",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"i_infine",		0},
	{0, 0, ORA_FLO,	15,	Div100ConvDouble,NULL,		"mt_prm_ver",	0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"cd_mot_ouv",	0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"num_phase",	0},
	{0, 0, ORA_STR,	9,	NULL,			 NULL,		"siren",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"cd_agt",		0}
};

char	*RqIns =
 "INSERT INTO GUI_TMP_CONT(\
    ID_EXT1, ID_EXT2, DT_ECH, RIB_INV, ID_SRC, DT_VALID, DT_SITU, ID_CONT, ID_NAT_ENG) VALUES(\
	:FCONTRAT#ID_EXT1, :FCONTRAT#ID_EXT2, to_date(:FCONTRAT#DT_ECH,'YYYY-MM-DD'), \
	:FCONTRAT#RIB_INV, 3, sysdate, sysdate, APP_SCHEMA.GUI_TMP_SEQ_CONT.NEXTVAL, :FCONTRAT#NAT_ENG)";

char	*RqUdp =
"UPDATE GUI_TMP_CONT SET \
  ID_EXT1=:FCONTRAT#ID_EXT1,\
  ID_EXT2=:FCONTRAT#ID_EXT2,\
  DT_ECH=to_date(:FCONTRAT#DT_ECH,'YYYY-MM-DD'),\
  RIB_INV=:FCONTRAT#RIB_INV,\
  ID_SRC=3,\
  DT_VALID=sysdate,\
  DT_SITU=sysdate,\
  ID_CONT=1 WHERE ID_EXT1=:FCONTRAT#ID_EXT1 and ID_EXT2=:FCONTRAT#ID_EXT2 and ID_SRC=3";

char *RqSel =
"SELECT \
 id_cont_pere,\
 id_src,\
 dt_valid,\
 sens,\
 id_cont,\
 id_acc,\
 id_ext1,\
 id_ext2,\
 id_ext3,\
 DT_SITU,\
 CLE_CONT,\
 NU_GRP,\
 ID_TYP_INS,\
 CD_ECO,\
 CD_SEG_CLT,\
 RIB_INV,\
 I_CRE_RIQ,\
 CD_PCS,\
 CD_ENT,\
 NU_SIEG_ATR,\
 MT_INI,\
 DEV_MT_INI,\
 NU_ASS,\
 to_char(dt_ech, 'yyyy-mm-dd') dt_ech FROM GUI_TMP_CONT \
WHERE id_src=3 ORDER BY id_ext1, id_ext2";



/****************************************************************************/
/*(3)****************** Structures fonctionnelles * *************************/
/****************************************************************************/
/*    MAPPAGE structures													*/
/*    Fxxx pour les MAP fichiers											*/
/*    Bxxx pour les MAP SGBD												*/
/* -------------------------------------------------------------------------*/

/* -------------------------------------------------------------------------*/
/* Structure de "MAPPAGE" typée CONTRAT:									*/
/* Lignes code typ_enr=01:													*/
/* -------------------------------------------------------------------------*/
typedef struct SContratGEST{
	long	*typ_enr;
	char	*id_ext1;	//	char	*nu_sieg;
	char	*id_ext2;	//	char	*nu_cont;
	char	*nu_eng;
	char	*typcont;
	char	*dt_deb_cont;
	char	*typmodif;
	char	*dt_deb_val;
	char	*cle_cont;
	long	*id_src;	//	char	*src;
	char	*nu_grp;
	char	*code_eco;
	char	*seg_clt;
	char	*dev;
	char	*rib_inv;
	char	*dt_dep;
	char	*ind_cre_riq;
	char	*code_pcs;
	char	*code_ent;
	char	*i_int_prepo;
	double	*mt_pret;
	long	*nu_ass;
	char	*dt_ech;
	char	*dt_ouv;
	char	*dure;
	long	*nat_eng;
	char	*typamo;
	char	*i_rev89;
	char	*i_conv;
	char	*i_conf;
	char	*dt_fin_vie;
	char	*dt_prm_ver;
	char	*role;
	char	*i_reno;
	char	*i_infine;
	double	*mt_prm_ver;
	char	*cd_mot_ouv;
	char	*num_phase;
	char	*siren;
	char	*cd_agt;
}FContratGEST;

//////////////////////////////////////////////////////////////////////////////
// Mappage de la zone comnune fichier:										//
//////////////////////////////////////////////////////////////////////////////
typedef struct SZCContrat{
	long	*typ_enr;
	char	*id_ext1;	//	char	*nu_sieg;
	char	*id_ext2;	//	char	*nu_cont;
	char	*nu_eng;
	char	*typcont;
	char	*dt_deb_cont;
	char	*typmodif;
}FZCContrat;
//////////////////////////////////////////////////////////////////////////////
// Mappage table contrat quelques colonnes:									//
//////////////////////////////////////////////////////////////////////////////
typedef struct SBGContrat{
  long		*ID_CONT_PERE;
  long		*ID_SRC;
  char		*DT_VALID;
  char		*SENS;
  double	*ID_CONT;
  double	*ID_ACC;
  char		*ID_EXT1;
  char		*ID_EXT2;
  char		*ID_EXT3;

}BGContrat;
//////////////////////////////////////////////////////////////////////////////
// Mappage table contrat:													//
//////////////////////////////////////////////////////////////////////////////
typedef struct SBContratGEST{
  double	*ID_CONT_PERE;
  long		*ID_SRC;
  char		*DT_VALID;
  char		*SENS;
  double	*ID_CONT;
  double	*ID_ACC;
  char		*ID_EXT1;
  char		*ID_EXT2;
  char		*ID_EXT3;
  char		*DT_SITU;
  long		*CLE_CONT;
  long		*NU_GRP;
  long		*ID_TYP_INS;
  long		*CD_ECO;
  long		*CD_SEG_CLT;
  char		*RIB_INV;
  long		*I_CRE_RIQ;
  long		*CD_PCS;
  long		*CD_ENT;
  long		*NU_SIEG_ATR;
  double	*MT_INI;
  long		*DEV_MT_INI;
  long		*NU_ASS;
  char		*DT_ECH;
  long		*DT_INI;
  long		*DURE;
  long		*ID_NAT_ENG;
  long		*CD_TYP_AMO;
  long		*I_CONF;
  char		*RL_CONT;
  long		*I_RENO;
  long		*I_ANO;
  long		*CD_MOT_OUV;
  long		*CD_TRT;
  long		*CD_AGT;
  long		*NUM_PHASE;
  char		*CD_DGE;
  long		*MOD_ARR;
  long		*PER_ARR;
}BContratGEST;

//////////////////////////////////////////////////////////////////////////////
// Mappage table contrat:													//
//////////////////////////////////////////////////////////////////////////////
typedef struct SContMOT{
  double	*ID_CONT_PERE;
  long		*ID_SRC;
  char		*DT_VALID;
  char		*SENS;
  double	*ID_CONT;
  double	*ID_ACC;
  char		*ID_EXT1;
  char		*ID_EXT2;
  char		*ID_EXT3;
  char		*DT_SITU;
  long		*CLE_CONT;
  long		*NU_GRP;
  long		*ID_TYP_INS;
  long		*CD_ECO;
  long		*CD_SEG_CLT;
  char		*RIB_INV;
  long		*I_CRE_RIQ;
  long		*CD_PCS;
  long		*CD_ENT;
  long		*NU_SIEG_ATR;
  double	*MT_INI;
  long		*DEV_MT_INI;
  long		*NU_ASS;
  char		*DT_ECH;
  long		*DT_INI;
  long		*DURE;
  long		*ID_NAT_ENG;
  long		*CD_TYP_AMO;
  long		*I_CONF;
  char		*RL_CONT;
  long		*I_RENO;
  long		*I_ANO;
  long		*CD_MOT_OUV;
  long		*CD_TRT;
  long		*CD_AGT;
  long		*NUM_PHASE;
  char		*CD_DGE;
  long		*MOD_ARR;
  long		*PER_ARR;
  // Pseudo-colonnes
  char		*CHAINE;
  char		*TYPCOMPTE;
  long		*TYPETAUX;
  char		*NATTAUX;
  char		*DT1ERAMO;
  char		*DATMAT;
  char		*NATENGOR;
  char		*SEGMTCLI;
  long		*PERIOREVIS;		// PER_ARR de tci_cont (null, 1, 2, 3, ..12)
  char		*INDEX_CLI;
  char		*IDX;				// TODO index = TLA ...
  char		*DTCONSO;			// date de consolidation
  long		*DUREE;				// duree(maturite, consolidation)
  char		*DATEREF;			// TODO
}ContMOT;
//////////////////////////////////////////////////////////////////////////////
// Structure fonctionnelle d'accès à l'index REF_ADMIN.REF_SRC				//
//////////////////////////////////////////////////////////////////////////////
typedef struct SRefSrc{
	long	*ID_SRC;
	char	*LB_ID_SRC;
	char	*CD_SRC;
}RefSrc;
//////////////////////////////////////////////////////////////////////////////
// Structure fonctionnelle d'accès à l'index REF_ADMIN.COR_INST				//
//////////////////////////////////////////////////////////////////////////////
typedef struct SCorInst{
	long	*ID_SRC;
	char	*CD_INS_FIN_ORIG;
	long	*ID_TYP_INS;
	char	*LB_INS_FIN_ORIG;
}CorInst;
//////////////////////////////////////////////////////////////////////////////
// Structure fonctionnelle Nature engagement.								//
typedef struct SNATENG{
	long	*ID_SRC;
	long	*CD_OBJ_ORIG;
	char	*NAT_ENG_ORIG;
	long	*ID_NAT_ENG;
	char	*LB_NAT_ENG_ORIG;
	long	*CD_PREM_REV_TX;
	char	*TYP_ENG;
}NatEng;
//////////////////////////////////////////////////////////////////////////////
// Structure fonctionnelle table REF_SEG_CLI_SGI.							//
//////////////////////////////////////////////////////////////////////////////
typedef struct SREFSEGCLI{
	long	*CD_SEG_CLT;		// PK
	char	*CD_SEG_CLT_ORIG;	// champ qui nous interesse
	char	*LB_CD_SEG_CLT;
}RefSegCli;
//////////////////////////////////////////////////////////////////////////////
// Structure fonctionnelle table COR_REF_TX.								//
//////////////////////////////////////////////////////////////////////////////
typedef struct SREFIDXCLI{
	long	*ID_SRC;			// clé index
	char	*CD_REF_TX_ORIG;	// valeur de remplacement
	long	*ID_REF_TX;			// clé index
	char	*LB_REF_TX_ORIG;
	long	*I_CIC;
	long	*I_TX_PREPO;
	long	*ID_TAUX_CAR;
}RefIdxCli;
//////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////
// Structure fonctionnelle table période.									//
//////////////////////////////////////////////////////////////////////////////
typedef struct STCI_PER{
	long	*ID_SRC;
	char	*DT_VALID;
	double	*ID_PER;
	double	*ID_CONT;
	double	*ID_ACC;
	char	*DT_DEB_PER;
	char	*DT_FIN_PER;
	char	*DT_SITU;
	long	*MOD_DET_TX;
	long	*JOU_BQE;
	long	*ID_REF_TX;
	char	*NAT_TX;
	long	*TYPE_TX;
	long	*PER_FIX_TX;
	long	*PER_REG_INT;
	long	*PER_AMT;
	double	*MT_VERS_PER;
	long	*DEV_VERS_PER;
	long	*I_INT_PREPO;
	char	*DT_PRM_VER;
	double	*VAL_TX_PRG;
	double	*TX_ASS;
	double	*VAL_TX_MRG;
	double	*VAL_TF;
	double	*VAL_TX_ESC;
	double	*VAL_TX_AN;
	double	*LIM_FOOR;
	double	*LIM_CAP;
}TciPer;
//////////////////////////////////////////////////////////////////////////////
// Structure fonctionnelle table EVT_DIV.									//
//////////////////////////////////////////////////////////////////////////////
typedef struct SEVTDIV{
	long	*ID_SRC;
	char	*DT_SITU;
	char	*DT_VALID;
	double	*ID_EVT_DIV;
	double	*ID_ACC;
	double	*ID_CONT;
	long	*TYP_EVT;
	char	*DT_EVT_DIV;
	double	*DUREE;
}EvtDiv;
//////////////////////////////////////////////////////////////////////////////
// Structure fonctionnelle pour récupérer les informations sur les variables//
// fonctionnelles élémentaires qui définissent les pseudo colonnes.			//
//////////////////////////////////////////////////////////////////////////////
typedef struct ST_FONCT{
	long	*ID_FONCT;
	char	*LB_FONCT;
	char	*CD_VFONCT;
	char	*CD_RGFONCT;
	char	*CD_TYP;
}Fonct;


// Sélection des composantes:
char	*SelCompos = "SELECT * FROM t_compo ORDER BY id_compo";
// Sélection des lien composantes/population
char	*SelRgCalT = "SELECT * FROM t_rg_cal_tci WHERE id_compo=%ld ORDER BY id_pop";
// Selection de la population
char	*SelPopula = "SELECT * FROM t_pop WHERE id_pop=%ld";
// Selection des conditions:
// On doit retrouver la condition mère population->id_cond=t_cond->id_cond (mère)
char	*SelCond1 = "SELECT * FROM t_cond WHERE id_cond=%ld";
// Selection des conditions dépendantes:
//char	*SelCond2 = "SELECT * FROM t_cond WHERE nvl(id_cond_mere, id_cond)=%ld";

// ATTENTION: le order by de la requête suivante ne sert que parceque les
// identifiants de séquences ont étés cassés dans ma base exemple/
// Normelement l'ordre naturel renvoie la condition mère en 1er
char	*SelCond2 ="\
SELECT \
  a.id_cond,\
  a.id_cond_mere,\
  a.id_cond_transco,\
  a.id_fonct,\
  a.ID_FONCT_OP2,\
  b.cd_vfonct,\
  a.op_compar,\
  a.val_opr,\
  c.cd_vfonct as CD_VFONCT2,\
  a.typ_op_2,\
  a.op_log \
FROM\
 t_cond a, t_fonct b, t_fonct c  WHERE \
nvl(a.id_cond_mere, a.id_cond)=%ld and \
a.id_fonct=b.id_fonct and \
a.ID_FONCT_OP2 = c.id_fonct(+)\
order by a.id_cond_mere desc";


char	*SelCond4 ="\
SELECT \
  a.id_cond,\
  a.id_cond_mere,\
  a.id_cond_transco,\
  a.id_fonct,\
  a.ID_FONCT_OP2,\
  b.cd_vfonct,\
  a.op_compar,\
  a.val_opr,\
  c.cd_vfonct as CD_VFONCT2,\
  a.typ_op_2,\
  a.op_log \
FROM t_cond a, t_fonct b, t_fonct c  WHERE \
a.id_cond=%ld and \
a.id_fonct=b.id_fonct and \
a.ID_FONCT_OP2 = c.id_fonct(+)\
order by a.id_cond_mere desc";


// Selection des conditions transcodée: si id_cond_transco non null
// sélectionner la condition id_cond_transco et ZAPPER la courante.
char	*SelCond3 = "SELECT * FROM t_cond WHERE id_cond=%ld";



//////////////////////////////////////////////////////////////////////////////
typedef struct ST_RG_CAL_TCI{
	long	*ID_RG_CAL_TCI;
	long	*ID_COMPO;
	long	*ID_POP;
	long	*POND_COMPO;
}RgCalTCI;
//////////////////////////////////////////////////////////////////////////////
typedef struct ST_TRIPLPET{
	char	loperande[8];
	char	roperande[8];
	char	value[200];
	char	Operator[4];
}Trip;
//////////////////////////////////////////////////////////////////////////////
typedef struct ST_PPOP{
	long	*ID_POP;
	long	*ID_COND;
	char	*LB_POP;
	long	*I_GEN_ECH;
	long	*POND_POP;
	char	*TYPO_POP;
	// Règle composite déduite au chargement
	char	nmpop[100];	// nom
	char	rgpop[300];	// RG sous forme de chaîne de caractères.
	Trip	trpl[8];	// tableau des triplets de la ligne
	short	ntri;
}Ppop;
//////////////////////////////////////////////////////////////////////////////
typedef struct TST_PPOP{
	long	*ID_POP;
	long	*ID_COND;
	char	*LB_POP;
	long	*I_GEN_ECH;
	long	*POND_POP;
	char	*TYPO_POP;
}TPpop;
//////////////////////////////////////////////////////////////////////////////
// Structure fonctionnelle pour récupérer les informations sur les			//
// composantes.																//
//////////////////////////////////////////////////////////////////////////////
typedef struct ST_COMPO{
	long	*ID_COMPO;
	char	*LB_COMPO;
	// Pour chaque composante on va avoir une liste de POPULATION
	char	nmcompo[100];
	Ppop	tbpop[30];
	short	nbpop;
}Composante;
//////////////////////////////////////////////////////////////////////////////
typedef struct TST_COMPO{
	long	*ID_COMPO;
	char	*LB_COMPO;
}TComposante;

//////////////////////////////////////////////////////////////////////////////
// Définition du TCI comme liste de composantes.
//////////////////////////////////////////////////////////////////////////////
typedef struct ST_TCI{
	// Pour chaque objet TCI on a une liste de composantes
	Composante	tbcompo[10];
	short		ncompo;
	long		pondcompo[10];
}TCI;
//////////////////////////////////////////////////////////////////////////////
// Conditions.
//////////////////////////////////////////////////////////////////////////////
typedef struct ST_COND{
	long	*ID_COND;
	long	*ID_COND_MERE;
	long	*ID_COND_TRANSCO;
	long	*ID_FONCT;
	long	*ID_FONCT_OP2;
	char	*CD_VFONCT;
	char	*OP_COMPAR;
	char	*VAL_OPR;
	char	*CD_VFONCT2;
	char	*TYP_OP_2;
	char	*OP_LOG;
}PCond;


//////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////
// LISTE DES REQUETES UTILISEE PAR LE MOTEUR:								//
//////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////
char *moteur =
"SELECT \
	ID_CONT_PERE,\
	ID_SRC,\
	DT_VALID,\
	SENS,\
	ID_CONT,\
	ID_ACC,\
	ID_EXT1,\
	ID_EXT2,\
	ID_EXT3,\
	DT_SITU,\
	CLE_CONT,\
	NU_GRP,\
	ID_TYP_INS,\
	CD_ECO,\
	CD_SEG_CLT,\
	RIB_INV,\
	I_CRE_RIQ,\
	CD_PCS,\
	CD_ENT,\
	NU_SIEG_ATR,\
	MT_INI,\
	DEV_MT_INI,\
	NU_ASS,\
	DT_ECH,\
	DT_INI,\
	DURE,\
	ID_NAT_ENG,\
	CD_TYP_AMO,\
	I_CONF,\
	RL_CONT,\
	I_RENO,\
	I_ANO,\
	CD_MOT_OUV,\
	CD_TRT,\
	CD_AGT,\
	NUM_PHASE,\
	CD_DGE,\
	MOD_ARR,\
	PER_ARR,\
	'TEXT_LONGUEUR_MAXIMUM_POUR_CE_CHAMP' as CHAINE,\
	'TEXT_LONGUEUR_MAXIMUM_POUR_CE_CHAMP' as TYPCOMPTE,\
	1 as TYPETAUX,\
	'TEXT_LONGUEUR_MAXIMUM_POUR_CE_CHAMP' as NATTAUX,\
	'TEXT_LONGUEUR_MAXIMUM_POUR_CE_CHAMP' as DT1ERAMO,\
	 to_char(DT_ECH, 'rrrrmmdd') as DTMATURI,\
	'TEXT_LONGUEUR_MAXIMUM_POUR_CE_CHAMP' as NATENGOR,\
	'TEXT_LONGUEUR_MAXIMUM_POUR_CE_CHAMP' as SEGMTCLI,\
	PER_ARR as PERIOREVIS,\
	'TEXT_LONGUEUR_MAXIMUM_POUR_CE_CHAMP' as INDEX_CLI,\
	'TEXT_LONGUEUR_MAXIMUM_POUR_CE_CHAMP' as IDX, \
	'TEXT_LONGUEUR_MAXIMUM_POUR_CE_CHAMP' as DTCONSO,\
	12345 as DUREE,\
	'TEXT_LONGUEUR_MAXIMUM_POUR_CE_CHAMP' as DATEREF \
 FROM tci_cont";


char	*RqRefSrc = "SELECT * from ref_admin.REF_SRC";
char	*RqRefTyp = "SELECT * from ref_admin.COR_INST";
//char	*RqSelPer = "SELECT * from TCI_PER WHERE id_cont=%ld and id_src=%ld ORDER BY DT_FIN_PER DESC";
char	*RqSelNat = "SELECT * from ref_admin.COR_NAT_ENG_SGI";
//char	*RqSelAmo = "SELECT * from tci_per WHERE id_src=%ld and id_cont=%ld and DT_PRM_VER is not NULL";
char	*RqSelSeg = "SELECT * from ref_admin.ref_seg_cli_sgi";

// pour formattage des dates:
// -------------------------
char	*RqSelPer =
"SELECT \
  ID_SRC,\
  to_char(DT_VALID, 'rrrrmmdd') as DT_VALID,\
  ID_PER,\
  ID_CONT,\
  ID_ACC,\
  to_char(DT_DEB_PER, 'rrrrmmdd') as DT_DEB_PER,\
  to_char(DT_FIN_PER, 'rrrrmmdd') as DT_FIN_PER,\
  to_char(DT_SITU, 'rrrrmmdd') as DT_SITU,\
  MOD_DET_TX,\
  JOU_BQE,\
  ID_REF_TX,\
  NAT_TX,\
  TYPE_TX,\
  PER_FIX_TX,\
  PER_REG_INT,\
  PER_AMT,\
  MT_VERS_PER,\
  DEV_VERS_PER,\
  I_INT_PREPO,\
  to_char(DT_PRM_VER, 'rrrrmmdd') as DT_PRM_VER,\
  VAL_TX_PRG,\
  TX_ASS,\
  VAL_TX_MRG,\
  VAL_TF,\
  VAL_TX_ESC,\
  VAL_TX_AN,\
  LIM_FOOR,\
  LIM_CAP \
FROM tci_per WHERE id_cont=%ld and id_src=%ld ORDER BY DT_FIN_PER DESC";
// pour formattage des dates:
// -------------------------
char	*RqSelAmo = 
"SELECT \
  ID_SRC,\
  to_char(DT_VALID, 'rrrrmmdd') as DT_VALID,\
  ID_PER,\
  ID_CONT,\
  ID_ACC,\
  to_char(DT_DEB_PER, 'rrrrmmdd') as DT_DEB_PER,\
  to_char(DT_FIN_PER, 'rrrrmmdd') as DT_FIN_PER,\
  to_char(DT_SITU, 'rrrrmmdd') as DT_SITU,\
  MOD_DET_TX,\
  JOU_BQE,\
  ID_REF_TX,\
  NAT_TX,\
  TYPE_TX,\
  PER_FIX_TX,\
  PER_REG_INT,\
  PER_AMT,\
  MT_VERS_PER,\
  DEV_VERS_PER,\
  I_INT_PREPO,\
  to_char(DT_PRM_VER, 'rrrrmmdd') as DT_PRM_VER,\
  VAL_TX_PRG,\
  TX_ASS,\
  VAL_TX_MRG,\
  VAL_TF,\
  VAL_TX_ESC,\
  VAL_TX_AN,\
  LIM_FOOR,\
  LIM_CAP \
FROM tci_per WHERE  id_src=%ld and id_cont=%ld and DT_PRM_VER is not NULL";


// TODO: compléter le DECODE, et/ou créer une table de trasco 3 = 8, ...
// pour toutes les sources:
char	*RqSelIdx =
"SELECT \
  decode(ID_SRC, 10, 3, 1) as ID_SRC, \
  CD_REF_TX_ORIG, \
  ID_REF_TX, \
  LB_REF_TX_ORIG, \
  I_CIC, \
  I_TX_PREPO, \
  ID_TAUX_CAR \
 FROM ref_admin.cor_ref_tx";

// Evènements divers de type 17, soit consolidation: pour avoir la date il faut
// récupérer DT_EVT_DIV
char	*RqSelEdiv =
"SELECT \
  ID_SRC,\
  to_char(DT_SITU, 'rrrrmmdd') as DT_SITU,\
  to_char(DT_VALID, 'rrrrmmdd') as DT_VALID,\
  ID_EVT_DIV,\
  ID_ACC,\
  ID_CONT,\
  TYP_EVT,\
  to_char(DT_EVT_DIV, 'rrrrmmdd') as DT_EVT_DIV,\
  MONTHS_BETWEEN(\
	to_date('%s', 'rrrrmmdd'),\
	to_date(to_char(DT_EVT_DIV, 'rrrrmmdd'), 'rrrrmmdd')\
  ) as DUREE \
 FROM tci_evt_div WHERE id_src=%ld AND id_cont=%ld AND typ_evt=%ld";

//////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////
// FIN DES REQUETES du MOTEUR:												//
//////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////




UTI_LECT *Fcont;
UTI_LECT *Bcont;


UTI_TRIPLET	PevnAppCont1[2] = {{"FCONTRAT", SYNCINF, "SCONTRAT"}, {"SCONTRAT", SYNCSUP, "FCONTRAT"}};
UTI_TRIPLET	PevnAppCont2[2] = {{"FCONTRAT", SYNCHRO, "SCONTRAT"}, {"SCONTRAT", SYNCHRO, "FCONTRAT"}};
UTI_TRIPLET	PevnAppCont3[3] = {{"FCONTRAT", SYNCSUP, "SCONTRAT"}, {"SCONTRAT", SYNCINF, "FCONTRAT"}};

short	ContratAdd(struct SYNC *S);		/* Appareillage: nouveau contrat:	*/
short	ContratUpd(struct SYNC *S);		/* Appareillage: MàJ contrat:		*/
short	ContratNOE(struct SYNC *S);		/* Appareillage: MàJ contrat:		*/
UTI_EVNT	CONT_EVT[3] ={						/* 2 CallBacks evnts synchro	*/
	{PevnAppCont1,	ContratAdd, ISACTIV},
	{PevnAppCont2,	ContratUpd, ISACTIV},
	{PevnAppCont3,	ContratNOE, ISACTIV}
};


/* -------------------------------------------------------------------------*/
/* Evenement:																*/
/* -------------------------------------------------------------------------*/
#define NFMTEVNT	21
#define NFMTCOMM	7
UTI_TYPI	FmtEvenement[NFMTEVNT+NFMTCOMM]=
{
	// Partie commune aux divers éléments (partie contrat)
	{0, 0, ORA_INT,	2,	NULL,			 NULL,		"typ_enr",		0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"nu_sieg",		0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"nu_cont",		0},
	{0, 0, ORA_STR,	13,	NULL,			 NULL,		"nu_eng",		0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typcont",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_cont",	0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif",		0},
	// Spécifique Evènements code 02:
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_evt",					0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"sens_evt",						0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_cons",						0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif_dt_cons",				0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_offre",						0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif_dt_offre",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fin_diff",					0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif_dt_fin_diff",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_disp",					0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif_dt_deb_disp",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fin_disp",					0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif_dt_fin_disp",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fin_util",					0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif_dt_fin_util",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_cloture",					0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif_dt_cloture",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_decision",					0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif_dt_decision",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_trt_ouv_contrat",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif_dt_trt_ouv_contrat",	0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"src_evt",						0}
};
/* -------------------------------------------------------------------------*/
/* CRD:																		*/
/* -------------------------------------------------------------------------*/
#define NFMTCRDS	9
#define NFMTCOMM	7
UTI_TYPI	FmtCapitalRD[NFMTCRDS+NFMTCOMM]=
{
	// Partie commune aux divers éléments (partie contrat)
	{0, 0, ORA_INT,	2,	NULL,			 NULL,		"typ_enr",			0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"nu_sieg",			0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"nu_cont",			0},
	{0, 0, ORA_STR,	13,	NULL,			 NULL,		"nu_eng",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typcont",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_cont",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif",			0},
	// Spécifique CRD code 07:
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_val_crd",	0},
	{0, 0, ORA_STR,	4,	NULL,			 NULL,		"dev_mt_pos",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_der_amort",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_remb_antic",	0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mnt_remb_antic",	0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mnt_crd",			0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"src_crd",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"cd_mot_ra",		0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"raison_ra",		0}
};
/* -------------------------------------------------------------------------*/
/* Flux:																	*/
/* -------------------------------------------------------------------------*/
#define NFMTFLUX	18
#define NFMTCOMM	7
UTI_TYPI	FmtFlux[NFMTFLUX+NFMTCOMM]=
{
	// Partie commune aux divers éléments (partie contrat)
	{0, 0, ORA_INT,	2,	NULL,			 NULL,		"typ_enr",				0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"nu_sieg",				0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"nu_cont",				0},
	{0, 0, ORA_STR,	13,	NULL,			 NULL,		"nu_eng",				0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typcont",				0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_cont",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif",				0},
	// Spécifique Flux:
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_flux",				0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"sens_flux",			0},
	{0, 0, ORA_STR,	4,	NULL,			 NULL,		"dev_flux",				0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mnt_ch_rep",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif_mnt_ch_rep",	0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mt_pen_calc",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif_mt_pen_calc",	0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mnt_int",				0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif_mnt_int",		0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"src_flux",				0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"claus_pena",			0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tx_indem",				0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mt_indem",				0},
	{0, 0, ORA_FLO,	8,	Div100ConvDouble,NULL,		"tx_reemploi",			0},
	{0, 0, ORA_STR,	4,	NULL,			 NULL,		"duree_res_moyen",		0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mt_indem_actu",		0},
	{0, 0, ORA_FLO,	8,	Div100ConvDouble,NULL,		"tx_subv_flux_cal",		0},
	{0, 0, ORA_FLO,	8,	Div100ConvDouble,NULL,		"tx_subv_flux_app",		0}
};
/* -------------------------------------------------------------------------*/
/* Période:																	*/
/* -------------------------------------------------------------------------*/
#define NFMTPERI	41
#define NFMTCOMM	7
UTI_TYPI	FmtPeriode[NFMTPERI + NFMTCOMM]=
{
	// Partie commune aux divers éléments (partie contrat)
	{0, 0, ORA_INT,	2,	NULL,			 NULL,		"typ_enr",				0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"nu_sieg",				0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"nu_cont",				0},
	{0, 0, ORA_STR,	13,	NULL,			 NULL,		"nu_eng",				0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typcont",				0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_cont",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif",				0},

	// Spécifique Période:
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_per",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fin_per",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_val_per",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"sens_per",				0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"src_per",				0},
	{0, 0, ORA_STR,	4,	NULL,			 NULL,		"dev_mt_per",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_cli",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"nat_tx",				0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typtx",				0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_cli1",			0},
	{0, 0, ORA_STR,	6,	NULL,			 NULL,		"prc_tx_cli1",			0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"nume1",				0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"deno1",				0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_cli2",			0},
	{0, 0, ORA_STR,	6,	NULL,			 NULL,		"prc_tx_cli2",			0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"nume2",				0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"deno2",				0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_cli3",			0},
	{0, 0, ORA_STR,	6,	NULL,			 NULL,		"prc_tx_cli3",			0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"nume3",				0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"deno3",				0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_cli4",			0},
	{0, 0, ORA_STR,	6,	NULL,			 NULL,		"prc_tx_cli4",			0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"nume4",				0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"deno4",				0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_cli5",			0},
	{0, 0, ORA_STR,	6,	NULL,			 NULL,		"prc_tx_cli5",			0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"nume5",				0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"deno5",				0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"mod_arr",				0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"i_ano",				0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"per_rev_tx",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"paie_int",				0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"per_amor",				0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mnt_remb",				0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"val_tx_prog",			0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"val_tx_ass",			0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"val_tx_marge",			0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"val_tx_fixe",			0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"lim_foor",				0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"lim_cap",				0}
};
/* -------------------------------------------------------------------------*/
/* Sous-Période:															*/
/* -------------------------------------------------------------------------*/
#define NFMTSPER	10
#define NFMTCOMM	7
UTI_TYPI	FmtSPeriode[NFMTSPER + NFMTCOMM]=
{
	// Partie commune aux divers éléments (partie contrat)
	{0, 0, ORA_INT,	2,	NULL,			 NULL,		"typ_enr",				0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"nu_sieg",				0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"nu_cont",				0},
	{0, 0, ORA_STR,	13,	NULL,			 NULL,		"nu_eng",				0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typcont",				0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_cont",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif",				0},

	// Spécifique Période:
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_sper",				0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_sper",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fin_sper",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"sens_sper",			0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"src_sper",				0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"val_tx",				0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"val_tx_an",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_pr_rev_tx",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fixing",			0},
	{0, 0, ORA_STR,	7,	NULL,			 NULL,		"val_ref_tx",			0}
};
/* -------------------------------------------------------------------------*/
/* TCI:																		*/
/* -------------------------------------------------------------------------*/
#define NFMTTCIS	34
#define NFMTCOMM	7
UTI_TYPI	FmtTCIS[NFMTTCIS + NFMTCOMM]=
{
	// Partie commune aux divers éléments (partie contrat)
	{0, 0, ORA_INT,	2,	NULL,			 NULL,		"typ_enr",				0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"nu_sieg",				0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"nu_cont",				0},
	{0, 0, ORA_STR,	13,	NULL,			 NULL,		"nu_eng",				0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typcont",				0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_cont",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typmodif",				0},

	// Spécifique Période:
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_tci",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"sens_tci",				0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"src_tci",				0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_cal",				0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_moy_cal",			0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_act_cal",			0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"tci_for",				0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_moy_for",			0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_act_for",			0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"tci_def",				0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"tci_moy_def",			0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"tci_act_def",			0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"tci_sic_app",			0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"tci_app",				0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"tci_moy_app",			0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"tci_act_app",			0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"tx_ados",				0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"spr_cal",				0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"spr_for",				0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"spr_def",				0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"spr_app",				0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"spr_sic_app",			0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"spr_hrs_per",			0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"nat_eng_swap",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"ind_cli_swap",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_eff_swap",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_eff_ind",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_prec_arr",			0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"val_tci_pfd",			0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"val_tci_pch",			0},
	{0, 0, ORA_STR,	9,	NULL,			 NULL,		"cacalc",				0},
	{0, 0, ORA_STR,	9,	NULL,			 NULL,		"caapp",				0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"duree",				0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"per_int",				0},
};

/* -------------------------------------------------------------------------*/
/* Accès Rapide aux structures de lecture/écriture des Comptes:				*/
/* -------------------------------------------------------------------------*/
static	UTI_LECT	*GestFic;		/* Lecture Fichier GEST					*/

/****************************************************************************/
/******************** Evènements CallBack Synchro ***************************/
/****************************************************************************/
#define	PREQ	0
#define	PARC	1
/****************************************************************************/
/********************** Actions CallBack Synchro ****************************/
/****************************************************************************/
/****************************************************************************/
/************** Association évènements CallBacks ****************************/
/****************************************************************************/
