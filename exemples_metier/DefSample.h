/****************************************************************************/
/****************************************************************************/
/*                         -- SAMPLE --										*/
/****************************************************************************/
/****************************************************************************/

/****************************************************************************/
/*(1)************** Structures Formats Entêtes et Fin ***********************/
/****************************************************************************/

/* -------------------------------------------------------------------------*/
/* Infos Entête fichiers:													*/
/* -------------------------------------------------------------------------*/
#define	NFMTHEAD_SAMPLE	9
UTI_TYPI	FmtHeadSAMPLE[NFMTHEAD_SAMPLE]=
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
#define	NFMTTAIL_SAMPLE	4
UTI_TYPI	FmtTailSAMPLE[NFMTTAIL_SAMPLE]=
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
/* -------------------------------------------------------------------------*/
#define NFMTCONTRAT_SAMPLE 6+39
UTI_TYPI	FmtContratSAMPLE[NFMTCONTRAT_SAMPLE]=
{
	{0, 0, ORA_INT,	1,	NULL,			 NULL,		"typ_enr",		0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"id_ext1",		0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"id_ext2",		0},
	{0, 0, ORA_STR,	13,	NULL,			 NULL,		"nu_eng",		0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typcont",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_cont",	0},
	// fin partie commune amenant à la position 43
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_val",	0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"cle_cont",		0},
	{0, 0, ORA_INT,	2,	NULL,			 NULL,		"id_src",		0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"nu_grp",		0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"code_eco",		0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"seg_clt",		0},
	{0, 0, ORA_STR,	4,	NULL,			 NULL,		"dev",			0},
	{0, 0, ORA_STR,	23,	NULL,			 NULL,		"rib_inv",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_dep",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_dep_agio",	0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"ind_cre_riq",	0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"code_obj_evi",	0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"code_pcs",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"code_ent",		0},
	{0, 0, ORA_INT,	5,	NULL,			 NULL,		"nu_sieg_attr",	0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"i_int_prepo",	0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_clo",		0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mt_pret",		0},
	{0, 0, ORA_FLO,	8,	NULL,			 NULL,		"tx_assu",		0},
	{0, 0, ORA_INT,	2,	NULL,			 NULL,		"nu_ass",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fin_uti",	0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_ech",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_ouv",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_conso",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_dispo",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fin_dispo",	0},
	{0, 0, ORA_STR,	4,	NULL,			 NULL,		"dure",			0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"nat_eng",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"mode_rem_ant",	0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"typamo",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"i_rev89",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"i_conv",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"i_conf",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fin_vie",	0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_prm_ver",	0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"role",			0},
	{0, 0, ORA_INT,	2,	NULL,			 NULL,		"nb_phase",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"ind_renou",	0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_cred_clt",	0}
};

/* -------------------------------------------------------------------------*/
/* Evenements:																*/
/* -------------------------------------------------------------------------*/
#define NFMTEVT_SAMPLE 6+14
UTI_TYPI	FmtEvtSAMPLE[NFMTEVT_SAMPLE]=
{
	{0, 0, ORA_INT,	1,	NULL,			 NULL,		"typ_enr",		0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"id_ext1",		0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"id_ext2",		0},
	{0, 0, ORA_STR,	13,	NULL,			 NULL,		"nu_eng",		0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typcont",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_cont",	0},
	// fin partie commune amenant à la position 43
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_evt_deb",	0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"sens_evt",		0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"src_evt",		0},
	{0, 0, ORA_STR,	4,	NULL,			 NULL,		"dev_evt",		0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"sold_moy",		0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"crd",			0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"pce",			0},
	{0, 0, ORA_STR,	16,	NULL,			NULL,		"char_rep",		0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"agios",		0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mnt_pen",		0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mnt_rem_ant",	0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mnt_comm",		0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mnt_remb",		0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mnt_int",		0}
};

/* -------------------------------------------------------------------------*/
/* PERIODE:																	*/
/* -------------------------------------------------------------------------*/
#define NFMTPER_SAMPLE 6+38
UTI_TYPI	FmtPerSAMPLE[NFMTPER_SAMPLE]=
{
	{0, 0, ORA_INT,	1,	NULL,			 NULL,		"typ_enr",			0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"id_ext1",			0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"id_ext2",			0},
	{0, 0, ORA_STR,	13,	NULL,			 NULL,		"nu_eng",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typcont",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_cont",		0},
	// fin partie commune amenant à la position 43
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_per",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fin_per",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_val_per",	0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"sens_sper",		0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"src_sper",			0},
	{0, 0, ORA_STR,	4,	NULL,			 NULL,		"dev_per",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"mod_uti",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"cod_jou_bqe",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fin_diff",		0},
	{0, 0, ORA_STR,	4,	NULL,			 NULL,		"cod_tx_cli",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"nat_tx",			0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"typ_tx",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_cli1",		0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"prc_tx_comp1",		0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"nume1",			0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"deno1",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_cli2",		0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"prc_tx_comp2",		0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"nume2",			0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"deno2",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_cli3",		0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"prc_tx_comp3",		0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"nume3",			0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"deno3",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_cli4",		0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"prc_tx_comp4",		0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"nume4",			0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"deno4",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_cli5",		0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"prc_tx_comp5",		0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"nume5",			0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"deno5",			0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"mod_arr",			0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"iano1",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"per_rev_tx",		0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"paie_int",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"per_amor",			0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mnt_eng",			0}
};

/* -------------------------------------------------------------------------*/
/* SOUS-Période:															*/
/* -------------------------------------------------------------------------*/
#define NFMTSPER_SAMPLE 6+9
UTI_TYPI	FmtSPerSAMPLE[NFMTSPER_SAMPLE]=
{
	{0, 0, ORA_INT,	1,	NULL,			 NULL,		"typ_enr",		0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"id_ext1",		0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"id_ext2",		0},
	{0, 0, ORA_STR,	13,	NULL,			 NULL,		"nu_eng",		0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typcont",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_cont",	0},
	// fin partie commune amenant à la position 43
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_sper",	0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"sens_sper",	0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"src_sper",		0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"val_tx",		0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"val_tx_mrg",	0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"val_tx_an",	0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"val_tx_prg",	0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"val_tx_pen",	0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"val_tx_esc",	0}
};

/* -------------------------------------------------------------------------*/
/* TCI:																		*/
/* -------------------------------------------------------------------------*/
#define NFMTTCI_SAMPLE 6+30
UTI_TYPI	FmtTCISAMPLE[NFMTTCI_SAMPLE]=
{
	{0, 0, ORA_INT,	1,	NULL,			 NULL,		"typ_enr",		0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"id_ext1",		0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"id_ext2",		0},
	{0, 0, ORA_STR,	13,	NULL,			 NULL,		"nu_eng",		0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typcont",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_cont",	0},
	// fin partie commune amenant à la position 43
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_tci",	0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"sens_tci",		0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"src_tci",		0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_cal",		0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_moy_cal",	0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_act_cal",	0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_for",		0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_moy_for",	0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_act_for",	0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_def",		0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_moy_def",	0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_act_def",	0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_sic_app",	0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_app",		0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_moy_app",	0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_act_app",	0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"tci_ado",		0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"spr_cal",		0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"spr_for",		0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"spr_def",		0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"spr_app",		0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"spr_sic_app",	0},
	{0, 0, ORA_FLO,	11,	Div100ConvDouble,NULL,		"spr_hrs_per",	0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"nat_eng_swap",	0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"ind_cli_swap",	0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_eff_ind",	0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_eff_swap",	0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_prec_arr",	0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_ind",	0},
	{0, 0, ORA_FLO,	10,	Div100ConvDouble,NULL,		"tx_ind",		0}
};

/* -------------------------------------------------------------------------*/
/* Code taux:																*/
/* -------------------------------------------------------------------------*/
#define NFMTTAUX_SAMPLE 6+14
UTI_TYPI	FmtTauxSAMPLE[NFMTTAUX_SAMPLE]=
{
	{0, 0, ORA_INT,	1,	NULL,			 NULL,		"typ_enr",			0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"id_ext1",			0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"id_ext2",			0},
	{0, 0, ORA_STR,	13,	NULL,			 NULL,		"nu_eng",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typcont",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_cont",		0},
	// fin partie commune amenant à la position 43
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_tx",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fin_tx",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_ttci",		0},
	{0, 0, ORA_STR,	1,	NULL,			 NULL,		"sens_ttci",		0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typ_enr_ttci",		0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_cli_ttci",	0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"src_ttci",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_deb",		0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"cod_tx_fin",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_fix",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fin_fix",		0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"pb_corr",			0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"cdl_cor",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"tab_src_cod_tx",	0}
};

/* -------------------------------------------------------------------------*/
/* Plan de variation:														*/
/* -------------------------------------------------------------------------*/
#define NFMTPVAR_SAMPLE 6+6
UTI_TYPI	FmtPvarSAMPLE[NFMTPVAR_SAMPLE]=
{
	{0, 0, ORA_INT,	1,	NULL,			 NULL,		"typ_enr",			0},
	{0, 0, ORA_STR,	5,	NULL,			 NULL,		"id_ext1",			0},
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"id_ext2",			0},
	{0, 0, ORA_STR,	13,	NULL,			 NULL,		"nu_eng",			0},
	{0, 0, ORA_STR,	3,	NULL,			 NULL,		"typcont",			0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_cont",		0},
	// fin partie commune amenant à la position 43
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_var",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_fin_var",		0},
	{0, 0, ORA_STR,	10,	NULL,			 NULL,		"dt_deb_val_var",	0},
	{0, 0, ORA_STR,	2,	NULL,			 NULL,		"src_var",			0},
	{0, 0, ORA_FLO,	16,	Div100ConvDouble,NULL,		"mnt_var",			0},
	{0, 0, ORA_STR,	4,	NULL,			 NULL,		"dev_var",			0}
};


/* -------------------------------------------------------------------------*/
#define NFMHEAD_SAMPLE 3
UTI_TYPI	FmtHeadSAMPLE[NFMHEAD_SAMPLE]=
{
	{0, 0, ORA_STR,	11,	NULL,			 NULL,		"champ1",			0},
	{0, 0, ORA_STR,	20,	NULL,			 NULL,		"LbDtSitu",			0},
	/* DtSitu char sur 8 au format 31082002 et à convertir en 2002-31-08*/
	{0, 0, ORA_STR,	8,	NULL,			 NULL,		"DtSitu",			0}
};

typedef struct SFHeadSAMPLE{
	char	*champ1;
	char	*LbDtSitu;
	char	*DtSitu;
};
/* -------------------------------------------------------------------------*/


/* -------------------------------------------------------------------------*/
/* -------------------------------------------------------------------------*/
/*                  Requêtes Référentielles.								*/
/* -------------------------------------------------------------------------*/
/* -------------------------------------------------------------------------*/

/*--------------------------------------------------------------------------*/
/* Chargement de la table instrument.										*/
/*--------------------------------------------------------------------------*/
char * tree1 =
"SELECT cd_ins_fin_orig, id_typ_ins FROM cor_inst WHERE \
 id_src = 5 ORDER BY cd_ins_fin_orig";


/*--------------------------------------------------------------------------*/
/* chargement de la table reference de taux dans un arbre pour la source 7	*/
/*--------------------------------------------------------------------------*/
char *tree2 = 
"SELECT cd_ref_tx_orig, id_ref_tx \
 FROM cor_ref_tx WHERE id_src = 7 ORDER BY cd_ref_tx_orig";

/*--------------------------------------------------------------------------*/
/* chargement de la table reference de taux dans un arbre pour la source 8	*/
/*--------------------------------------------------------------------------*/
char *tree3 =
"SELECT cd_ref_tx_orig, id_ref_tx \
 FROM cor_ref_tx WHERE id_src = 8 ORDER BY cd_ref_tx_orig";

/* REMARQUE: on pourrait tregrouper les 2 trees tree2 et 3 en mettant 1 clé	*/
/* à la fois sur id_src et cd_ref_tx_orig (on aurait 1 seul BTREE).			*/

/*--------------------------------------------------------------------------*/
/* Chargement de la table nature engagement dans un arbre					*/
/*--------------------------------------------------------------------------*/
char *tree4 =
"SELECT nat_eng_orig, id_nat_eng, cd_obj_orig \
 FROM cor_nat_eng_sgi WHERE id_src=5 ORDER BY nat_eng_orig, cd_obj_orig";

/*-------------------------------------------------*/
/*- Chargement de la table segmentation clientele -*/
/*-------------------------------------------------*/
char *tree5 =
"SELECT cd_seg_clt_orig, cd_seg_clt \
 FROM ref_seg_cli_sgi ORDER BY cd_seg_clt_orig";
