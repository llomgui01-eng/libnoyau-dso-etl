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
