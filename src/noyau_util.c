/*****************************************************************************/
/**********															**********/
/**********															**********/
/**********			MODULE générique d'ENCAPSULATION				**********/
/**********			des fonctionalités PRO*C ORACLE					**********/
/**********			PRO*C optimisé et dédié à la gestion			**********/
/**********			des sources de Lecture-Ecriture Multiples		**********/
/**********         par ARRAY.                                      **********/
/**********															**********/
/**********															**********/
/*****************************************************************************/
#ifndef COMMON
	#include "noyau_orac.h"
#endif
#define COMMON

/* ---------------------------------------------------------------------------- */
#define TOOLSEXP
/* ---------------------------------------------------------------------------- */
#ifndef NOYPROC
	#include "noyau_proc.h"
#endif
/* ---------------------------------------------------------------------------- */
#define NOYPROC
/* ---------------------------------------------------------------------------- */
#ifndef NULL
	#define NULL  0
#endif
/* ---------------------------------------------------------------------------- */
#ifndef NOYUTI
	#include "noyau_util.h"
#endif

/* ============================================================================ */
/* STATICS déclarations:														*/
/* ============================================================================ */
/* ---------------------------------------------------------------------------- */
/* Statiques et Defines servant au SQLLoader "maison":							*/
UTI_TYPI        *FmLi;
UTI_TYPI        tbt[MAXWHEN];
short			nbwhen	=	0;

/* ____________________________________________________________________________ */
/* ============================================================================ */
/*			Implémentation des fonctionnalités de la LIB.						*/
/* ____________________________________________________________________________ */
/* ============================================================================ */

/****************************************************************************/
/* 1) CmpFields()															*/
/* Comparaison de 2 variables issues de sources de lectures quelconques, ou	*/
/* d'une source quelconque et d'une constante, pour determiner si une		*/
/* condition d'une règle de gestion/filtre est vérifiée.					*/
/* Cette fonction sert à déterminer si un des filtres "posés" par le		*/
/* developpeur va OUI ou NON filtrer la ligne courante de la structure		*/
/* concernée. En entrée, on a:												*/
/*																			*/
/* - pGen : structure d'informations générales.								*/
/* - ni:    Noeud de TEST courant dans l'arbre binaire des conditions qui	*/
/*          amènent à l'évaluation de l'expression filtre. Par exemple,		*/
/*          IF ((a = b) or ((c = d) and ((c = a) or (c = b)))				*/
/*          détermine 4 noeuds, les noeud les + imbriqués étant évalués en	*/
/*          1er dans l'arbre binaire (donc des feuilles vers la racine):	*/
/*          (c = b) (a) est évalué en 1er, puis vient (c = a) (b), puis		*/
/*          ensuite les 2 résultats intermédiaires ((b) or (c)) sont évalués*/
/*          puis ensuite (c = d), ... jusqu'à ce que l'on ait une expression*/
/*          simple VRAI ou FAUX.											*/
/*          ICI, on ne traite que l'étape (NOEUD ni) courante.				*/
/* - evnS:  Dans le cas où la source concernée à filtrer ou non, possède	*/
/*          une rupture, son état sera transmis automatiquement en entrée	*/
/*          Non: en fait on annule evnS, car on se fout des 'SDat' qui		*/
/*          servent aux ruptures. C'esst les valeurs courantes qui nous		*/
/*          intéressent. D'ailleurs on ne pourait pas comparer la lecture 0 */
/*          d'une source, avec un SDat à NULL parceque on compare une source*/
/*          "avec rupture" à une source "sans rupture". On ne retient donc	*/
/*          pas ce paramètre impossible.									*/
/*																			*/
/* Description:																*/
/* Le noeud courant 'ni' possède notament les informations suivantes:		*/
/* - var: c'est la structure représentant les données de la source qui		*/
/*        permetront d'effectuer les comparaisons du noeud participant au	*/
/*        filtre. Cette structure a été renseignée au préalable lors de la	*/
/*        "compilation" du filtre.											*/
/*        var est normalement toujours RENSEIGNE ! En effet, on peut avoir:	*/
/*        => var operateur constante										*/
/*        => var operateur variable											*/
/*        Mais pas constante opérateur constante (aucun intérêt)			*/
/*																			*/
/* - val: c'est la structure définssant la valeur, qui peut être une ou bien*/
/*        constante ou encore une variable issue d'un source de lecture.	*/
/*        Pour savoir si val est une variable ou une constante, on se sert	*/
/*        simplement de val->Name, qui n'est renseigné que lorsque val		*/
/*        représente une variable (sinon val est une constante portée par	*/
/*        ni->ValTst.														*/
/*																			*/
/* En fait, on peut s'attendre à avoir des expressions du type:				*/
/* => (lect1#champsi = lect2#champsj)										*/
/* => (lect1#champi  = 'constante')											*/
/*																			*/
/* Normmalement, les TYPES ont été quand même contrôlés à la compilation,	*/
/* en tout cas pour les références à des pseudo-strctures.					*/
/* On ne devrait donc pas avoir de problèmes, sauf éventuelement pour les	*/
/* constantes à surveiller de près.											*/
/*																			*/
/* ATTENTION: la comparaison de chaînes n'est pas CASE SENSITIVE 'abc'='ABC'*/
/* ce qui semble mieux pour ORACLE.											*/
/*																			*/
/* REMARQUE: lorsque les membre GAUCHE et DROITE de l'expression de			*/
/* comparaison sont tous 2 des variables, la fonction SyntaxAnalyze() s'est	*/
/* dejà chargé de comparer si les types sont compatibles. DONC dans ce 1er	*/
/* cas, on ne passera JAMAIS par les CAST "risqués". Cependant, on traite	*/
/* quand même ces cas limites au cas ou la fonction présente CmpFields,		*/
/* serait appelée dans un autre cadre que les FILTRE compilés par			*/
/* SyntaxAnalyze (ce qui n'est pas le cas aujourd'hui).						*/
/*																			*/
/* REMARQUE: pour pouvoir faire des filtres sur des valeurs NULLES, on		*/
/* traitera cette valeur particulière de la façon suivante;					*/
/* => NULL = NULL															*/
/* => VAL  > NULL qq soit VAL.												*/
/* => NULL < VAL  qq soit VAL												*/
/* Ainsi on pourra écrire ... (S1#colonne <> 'NULL') ou encore				*/
/* (S1#colonne = 'NULL') ...												*/
/****************************************************************************/
DLLSO	double CmpFields(DSO_xGen *pGen, When *ni, int evnS)
{
	UTI_TYPO        *var, *val;
	UTI_LECT        *lv, *lt;
	long            *li, *lj;
	char            *ci, *cj;
	double          *di, *dj;
	void			*vi, *vj;
	char            v2[200];
	double          rescmp;
	
	val	=	&ni->TstVar;
	var	=	&ni->PosVar[0];

	/* -------------------------------------------------------------------- */
	/* Récupérer la structure de lecture contenant la pseudo-structure à	*/
	/* tester, et qui sera filtrée  ou non:									*/
	/* ATTENTION à bien prendre 'SDat' et non 'Data' dans le cas ou une		*/
	/* rupture est posée. En effet, comme toutes les lectures/écritures se	*/
	/* font avec un tour de retard pour la comparaison de la ligne courante	*/
	/* et précédente, il faut dans les filtres acompagnés de ruptures,		*/
	/* filtrer sur SDat et non Data. OR 'SDat' n'est renseigné que si la	*/
	/* source est lue en RUPTURE.											*/
	/* -------------------------------------------------------------------- */
	lv	=	pGen->TbLect[var->poslect];
	if ((evnS >= 0) && (lv->SDat) && (lv->SDat[evnS])){
		vi	=	(void *)(lv->SDat[evnS][var->posO]);
	}else{
		vi	=	(void *)(lv->Data[lv->Curline][var->posO]);
	}
	/* -------------------------------------------------------------------- */
	/* Si vi est NULL, cela signifie par exemple que l'on a une valeur NULLE*/
	/* dans la colonne ORACLE lue, ou bien une chaîne vide ou espaces dans	*/
	/* loe champs de fichier (car, il faut rappeler qu'un champ composé		*/
	/* uniquement d'espaces est transformé en un NULL ORACLE).				*/
	/* Si tel est le cas, la comparaison ne peut retourner que FAUX car NULL*/
	/* ne peut être que différent d'une constante. Par contre le problème de*/
	/* la comparaison de NULL avec une seconde source de lecture qui serait	*/
	/* également à NULL se pose. On pourrait se servir du paramètre null_on	*/
	/* pour déterminer comment on gère (NULL=NULL). En effet, on peut se	*/
	/* comporter comme ORACLE en disant null!=null, ou bien, dire que		*/
	/* null=null. Pour les filtres peut être est-ce la seconde solution qui	*/
	/* devrait être adoptée.												*/
	/* Auquel cas il faudrait modifier le code et non sortir direct.		*/
	/* Par contre dans le cas variable  opérateur  constante, il ne peut y	*/
	/* avoir égalité puisque NULL n'existe pas en constante dans les filtres*/
	/* (mais on pourrait l'ajouter pour traiter des cas particuliers).		*/
	/* -------------------------------------------------------------------- */

	/* Y a il 2 références ? ou 1 référence et 1 constante ?				*/
	if (val->Name){
		/* ---------------------------------------------------------------- */
		/* Comparaison de la source à filtrer (ou non) avec une autre source*/
		/* de lecture:														*/
		/* Il y a un nom dans la valeur de test: cela signifie				*/
		/* que l'on va comparer le contenu de 2 variables et non une		*/
		/* constante avec une variable/pseudo-structure:					*/
		/* ---------------------------------------------------------------- */

		/* ---------------------------------------------------------------- */
		/* Puisque la valeur de comparaison est une autre pseudo-structure	*/
		/* on en récupère la structure de lecture:							*/
		/* Là encore, on prend 'SDat' et non 'Data' si un rupture est		*/
		/* initialisée, car en cas de filtre la comparaison se fait en		*/
		/* retard.															*/
		/* ---------------------------------------------------------------- */
		lt	=	pGen->TbLect[val->poslect];
		if ((evnS >= 0) && (lt->SDat) && (lt->SDat[evnS])){
			vj	=	(void *)(lv->SDat[evnS][val->posO]);
		}else{
			vj	=	(void *)(lt->Data[lt->Curline][val->posO]);
		}

		/* ---------------------------------------------------------------- */
		/* Si les 2 pointeurs sont NULLS on considère les valeur comme		*/
		/* égales ce qui dans le cadre d'un filtre semble correct comme		*/
		/* démarche, même si ORACLE ne considère pas les choses de cette	*/
		/* façon.															*/
		/*																	*/
		/* Si vi est NULL mais pas vj on considère que vi < vj et on retoure*/
		/* -1, pour signifier null < valeur QQ.								*/
		/*																	*/
		/* Si vi est non null et vj est null, alors vi est toujours > vj et	*/
		/* on retourne 1 (vi>vj).											*/
		/* ---------------------------------------------------------------- */
		if ((!vi) && (!vj)) return 0;
		if ((!vi) && ( vj)) return -1;
		if (!vj) return 1;

		switch (var->Type){
			case ORA_STR:
				/* -------------------------------------------------------- */
				/* La variable de gauche de l'expression est un chaîne:		*/
				/* normalement, puisque le membre DROIT de l'opérateur est	*/
				/* Aussi une variable, on devrait avoir aussi 'val' est une	*/
				/* chaîne. Si ce n'est pas le cas, nous sommes obligés de	*/
				/* transformer 'val' en chaîne, ce qui permet alors de		*/
				/* comparer 2 champs de types différents.					*/
				/* MAIS attention dans ce dernier cas, le CAST en chaîne	*/
				/* peut provoquer des problèmes. Il vaut mieux DONC s'en	*/
				/* tenir lors de la construciton des filtres, à la			*/
				/* comparaison de 2 vairables de même type.					*/
				/* -------------------------------------------------------- */
				ci	=	(char *)(vi);

				switch (val->Type){
					case ORA_STR:
						/* ------------------------------------------------ */
						/* de chaine vers chaîne: pas de problème de		*/
						/* comparaison:										*/
						/* ------------------------------------------------ */
						cj	=	(char *)(vj);
						rescmp	=	stricmp(vi, vj);

						#ifdef UTI_DBG
							DSO_Message(
								pGen, 6,
								"Comparaison chaîne1:%s chaîne2:%s = %s\n",
								ci, cj,
								(rescmp == 0)? "VRAI":"FAUX"
							);
						#endif

					break;
					
					case ORA_INT:
						/* ------------------------------------------------ */
						/* ne devrait pas se produire, si l'on prend soin	*/
						/* d'écrire les filtres avec des variables de types	*/
						/* identiques. Mais on met quand même une convertion*/
						/* si l'utilisateur tente de comparer 2 types		*/
						/* différents.										*/
						/* chaine, long: de toute manière, on a que 2 choix:*/
						/* - faire un sprintf()								*/
						/* - transformer la chaîne en nombre par une		*/
						/*   instruction genre atol() ... ou autre.			*/
						/* là on se contente de convertir en chaîne le		*/
						/* long, puis de comparer les 2 chaînes.			*/
						/* Pour un type LONG, on ne risque pas trop d'erreur*/
						/* de conversion du fait de virgules ou				*/
						/* d'imprécisions.									*/
						/* ------------------------------------------------ */
						lj	=	(long *)(vj);
						sprintf(v2, "%ld", *lj);
						/* Et donc résultat pas garanti.				*/
						rescmp	=	stricmp(ci, v2);

						#ifdef UTI_DBG
							DSO_Message(
								pGen, 6,
								"Comparaison chaîne1:%s et (long to str):chaîne2:%s = %s\n",
								ci, v2,
								(rescmp == 0)? "VRAI":"FAUX"
							);
						#endif

					break;

					case ORA_FLO:
						dj	=	(double *)(vj);
						/* ------------------------------------------------ */
						/* idem, même technique et convertion, mais là		*/
						/* encore moins sûrs de la convertion.				*/
						/* que l'on fasse un "atof" ou bien un sprintf, il	*/
						/* est possible que 2 valeurs qui devraient être	*/
						/* identiques aient des comparaisons FAUSSES à cause*/
						/* du système de virgule flottante.					*/
						/* Il vaut donc mieux éviter d'effectuer des filtres*/
						/* avec ... (R1#col_char = R2#col_double) ...		*/
						/* Maintenant, on pourrait peut être convertir 'vi'	*/
						/* en double*, et faire un comparaison des 2 double	*/
						/* avec un EPSILON de référence pour gommer les PB	*/
						/* de virgules folttante en fin de nombre.			*/
						/* ------------------------------------------------ */
						sprintf(v2, "%lf", dj);
						rescmp	=	stricmp(ci, v2);

						#ifdef UTI_DBG
							DSO_Message(
								pGen, 6,
								"Comparaison chaîne1:%s str(float2):%s = %s\n",
								ci, v2,
								(rescmp == 0)? "VRAI":"FAUX"
							);
						#endif

					break;

					default:
						/* ------------------------------------------------ */
						/* Type inconnu: ne devrait jamais arriver.			*/
						/* Rien à faire, si ce n'est renvyer une valeur		*/
						/* constante arbitraire. Les types sont inconnus.	*/
						/* ------------------------------------------------ */
						return  1.23456789;
					break;
				}
				break;

			case ORA_INT:
				/* -------------------------------------------------------- */
				/* La variable de gauche de l'expression est un entier:		*/
				/* normalement, puisque le membre DROIT de l'opérateur est	*/
				/* Aussi une variable, on devrait avoir aussi 'val' est un	*/
				/* entier. Si ce n'est pas le cas, nous sommes obligés de	*/
				/* transformer 'val' en entier, ce qui permet alors de		*/
				/* comparer 2 champs de types différents.					*/
				/* MAIS attention dans ce dernier cas, le CAST en chaîne	*/
				/* peut provoquer des problèmes. Il vaut mieux DONC s'en	*/
				/* tenir lors de la construciton des filtres, à la			*/
				/* comparaison de 2 vairables de même type.					*/
				/* -------------------------------------------------------- */
				li	=	(long *)(vi);

				switch (val->Type){
					case ORA_INT:
						/* ------------------------------------------------ */
						/* Mêmes type=> pas de problème:					*/
						/* ------------------------------------------------ */
						lj	=	(long *)(vj);
						rescmp	=	*li - *lj;

						#ifdef UTI_DBG
							DSO_Message(
								pGen, 6,
								"Comparaison entier1:%ld entier2:%ld = %s\n",
								*li, *lj,
								(rescmp == 0)? "VRAI":"FAUX"
							);
						#endif

					break;
					case ORA_STR:
						/* ------------------------------------------------ */
						/* Conversion du membre de DROITE 'val' de chaîne en*/
						/* long. Normalement cela ne pose pas trop de		*/
						/* problème.										*/
						/* ------------------------------------------------ */
						cj	=	(char *)(vj);
						rescmp	=	*li - atol(cj);

						#ifdef UTI_DBG
							DSO_Message(
								pGen, 6,
								"Comparaison entier1:%ld entier2(str):%s = %s\n",
								*li, cj,
								(rescmp == 0)? "VRAI":"FAUX"
							);
						#endif

					break;
					case ORA_FLO:
						/* ------------------------------------------------ */
						/* Comparaison d'un entier long à un double contenu */
						/* dans 'val'.										*/
						/* convertion d'un double en long, ce qui supprime	*/
						/* la partie décimale du membre de DROITE.			*/
						/* Donc à EVITER dans l'écriture du filtre. MAIS on	*/
						/* le traite quand même ce qui signifie que si l'on	*/
						/* écrit: (F1#col_long = F2#col_double) et que:		*/
						/* F1#col_long vaut 123456, alors que F2#col_double	*/
						/* vaut 123456.33, la comparaison retournera EGAL.	*/
						/* ------------------------------------------------ */
						dj	=	(double *)(vj);
						rescmp	=	*li - *((long *)vj);

						#ifdef UTI_DBG
							DSO_Message(
								pGen, 6,
								"Comparaison entier1:%ld entier2(float):%lf = %s\n",
								*li, *dj,
								(rescmp == 0)? "VRAI":"FAUX"
							);
						#endif

					break;
					default:
						/* ------------------------------------------------ */
						/* Rien à faire, si ce n'est renvoyer une valeur	*/
						/* constante quelconque. Les types sont inconnus.	*/
						/* En théorie, il est impossible de passer par là.	*/
						/* ------------------------------------------------ */
						return  123456789;
					break;
				}
				break;

			case ORA_FLO:
				/* -------------------------------------------------------- */
				/* La variable de gauche de l'expression est un double:		*/
				/* normalement, puisque le membre DROIT de l'opérateur est	*/
				/* Aussi une variable, on devrait avoir aussi 'val' est un	*/
				/* double. Si ce n'est pas le cas, nous sommes obligés de	*/
				/* transformer 'val' en double, ce qui permet alors de		*/
				/* comparer 2 champs de types différents.					*/
				/* MAIS attention dans ce dernier cas, le CAST en double	*/
				/* peut provoquer des problèmes. Il vaut mieux DONC s'en	*/
				/* tenir lors de la construciton des filtres, à la			*/
				/* comparaison de 2 vairables de même type.					*/
				/* -------------------------------------------------------- */
				di	=	(double *)(vi);

				switch (val->Type){
					case ORA_FLO:
						/* ------------------------------------------------ */
						/* Mêmes type=> pas de problème:					*/
						/* ------------------------------------------------ */
						dj	=	(double *)(vj);
						rescmp	=	*di - *dj;

						#ifdef UTI_DBG
							DSO_Message(
								pGen, 6,
								"Comparaison float1:%lf float2:%lf = %s\n",
								*di, *dj,
								(rescmp == 0)? "VRAI":"FAUX"
							);
						#endif

					break;
					case ORA_INT:
						/* ------------------------------------------------ */
						/* Comparaison d'un double à un entier long contenu */
						/* dans 'val'.										*/
						/* convertion d'un entier long en double, ce qui	*/
						/* ne pose pas de problèmes, MAIS par contre la		*/
						/* décimale du membre de GAUCHE doit être à ZERO.	*/
						/* DONC à EVITER sauf si l'on est sûr de ne pas		*/
						/* autre chose que des ZERO dans la partie décimale	*/
						/* du membre GAUCHE 'var'.							*/
						/* ------------------------------------------------ */
						lj	=	(long *)(vj);
						rescmp	=	*di - ((double)(*lj));

						#ifdef UTI_DBG
							DSO_Message(
								pGen, 6,
								"Comparaison float1:%lf float2(entier):%ld = %s\n",
								*di, *lj,
								(rescmp == 0)? "VRAI":"FAUX"
							);
						#endif


					break;
					case ORA_STR:
						/* ------------------------------------------------ */
						/* Comparaison d'un double à une chaîne contenue	*/
						/* dans 'val'.										*/
						/* convertion de la chaîne en double, ce qui peut	*/
						/* poser des problèmes dans certains cas.			*/
						/* DONC à EVITER.									*/
						/* Dans ce cas, on pourrait mettre en oeuvre une	*/
						/* comparaison à ESPILON près.						*/
						/* ------------------------------------------------ */
						cj	=	(char *)(vj);
						rescmp	=	*di - atof((char *)cj);

						#ifdef UTI_DBG
							DSO_Message(
								pGen, 6,
								"Comparaison float1:%lf float2(str):%s = %s\n",
								*di, cj,
								(rescmp == 0)? "VRAI":"FAUX"
							);
						#endif

					break;
					default:
						/* ------------------------------------------------ */
						/* Rien à faire, si ce n'est renvoyer une valeur	*/
						/* constante quelconque. Les types sont inconnus.	*/
						/* En théorie, il est impossible de passer par là.	*/
						/* ------------------------------------------------ */
						return  1.23456789;
					break;
				}
			break;

			default:
				/* -------------------------------------------------------- */
				/* Rien à faire, si ce n'est renvoyer une valeur constante	*/
				/* quelconque. Les types sont inconnus.						*/
				/* En théorie, il est impossible de passer par là.			*/
				/* -------------------------------------------------------- */
				return  1.23456789;
			break;
		}
	}else{
		/* ---------------------------------------------------------------- */
		/* Si vi est null:													*/
		/* => Si la chaîne de la constante est égale à "NULL", on retourne	*/
		/*    0 (vi = constante = 'NULL')									*/
		/* => si la chaîne constante est différente de 'NULL', on retourne	*/
		/*    -1 (vi=NULL < constante != 'NULL')							*/
		/* ---------------------------------------------------------------- */
		if (!vi){
			if (!stricmp(ni->ValTst, "NULL")){
				rescmp =  0;
			}else{
				rescmp = -1;
			}

			#ifdef UTI_DBG
				DSO_Message(
					pGen, 6,
					"Comparaison NULL et :%s = %s\n",
					ni->ValTst,
					(rescmp == 0)? "VRAI":"FAUX"
				);
			#endif

			return rescmp;

		}else{
			if (!stricmp(ni->ValTst, "NULL")){
				/* Si la constante est 'NULL' vi est toujours >	NULL	*/
				return 1;
			}
		}

		/* ---------------------------------------------------------------- */
		/* Comparaison de la source à filtrer (ou non) avec une constante.	*/
		/* La c'est nettement + compliqué car il faut réélement convertir	*/
		/* un type en un autre, et que cela fonctionne.						*/
		/* On va comparer TstVar à une valeur constante ni->ValTst			*/
		/* Celle ci est pour l'instant dans une chaîne de caractères, et il */
		/* faut la traiter, en fonction du type de l'autre variable si c'en	*/
		/* est une. Mais normalement, le maximum de contrôles doivent être	*/
		/* faits à la compilation des la "condition ce qui sera fait.		*/
		/* ---------------------------------------------------------------- */
		switch (var->Type){
			case ORA_STR:
				/* -------------------------------------------------------- */
				/* ICI, aucun problème de comparaison.						*/
				/* -------------------------------------------------------- */
				ci		=	(char *)(vi);
				rescmp	=	stricmp(ci, ni->ValTst);

				#ifdef UTI_DBG
					DSO_Message(
						pGen, 6,
						"Comparaison chaîne1:%s chaîne2:%s =%s\n",
						ci, ni->ValTst,
						(rescmp == 0)? "VRAI":"FAUX"
					);
				#endif

				break;
			case ORA_INT:
				/* -------------------------------------------------------- */
				/* ICI, aucun problème de comparaison, la chaîne est		*/
				/* transformée en LONG, et on a pas de PB de décimales.		*/
				/* La seule chose que l'on doit surveiller c'est que la		*/
				/* constante ne dépasse pas la capacité de long C.			*/
				/* Mais comme on le sait, la LIB, lorsque la colonne ORACLE	*/
				/* est un NUMBER entier trop grand pour C, considère la		*/
				/* colonne comme un double (sans virgule, pour étendre la	*/
				/* capacité). L'utilsateur peut aussi traiter les NUMBER	*/
				/* ORACLE de grande taille par des TO_CHAR() as col dans les*/
				/* requêtes ce qui permet de traiter de très grand NUMBER.	*/
				/* -------------------------------------------------------- */
				li		=	(long *)(vi);
				rescmp	=	*li - atol(ni->ValTst);

				#ifdef UTI_DBG
					DSO_Message(
						pGen, 6,
						"Comparaison entier1:%ld entier2:%ld = %s\n",
						*li, atol(ni->ValTst),
						(rescmp == 0)? "VRAI":"FAUX"
					);
				#endif

				break;
			case ORA_FLO:
				/* -------------------------------------------------------- */
				/* ICI, on a des risque selon que la fonction ATOF risque de*/
				/* générer ou NON des virgules parasites.					*/
				/* Mais il faut quand même noter que dans des expressions	*/
				/* filtres, on a rarement l'occasion d'écrire des			*/
				/* comparaisons: (R1#col_double) = '123.123456' ...			*/
				/* CEPENDANT, ici aussi, on pourrait gérer un EPSILON de	*/
				/* comparaison.												*/
				/* -------------------------------------------------------- */
				di		=	(double *)(vi);
				rescmp	=	*di - atof(ni->ValTst);

				#ifdef UTI_DBG
					DSO_Message(
						pGen, 6,
						"Comparaison float1:%lf float2:%lf = %s\n",
						*di, atof(ni->ValTst),
						(rescmp == 0)? "VRAI":"FAUX"
					);
				#endif

				break;
			default:
				/* -------------------------------------------------------- */
				/* Rien à faire, si ce n'est renvoyer une valeur constante	*/
				/* quelconque. Les types sont inconnus.						*/
				/* En théorie, il est impossible de passer par là.			*/
				/* -------------------------------------------------------- */
				return  1.23456789;
			break;
		}
	}
	return rescmp;
}
/****************************************************************************/
/* 2) ConditionTree()														*/
/* Parcourre l'arbre SYNTAXIQUE TreeCond, et vérifie si la chaîne tampon	*/
/* présente les conditions de l'arbre. Renvoie VRAI (1) si l'abre est		*/
/* évalué à VRAI et FAUX (0) sinon.											*/
/* L'évaluation est optimisée: c'est à dire que si on a un AND et que le 1er*/
/* terme est faux, l'évaluation est égale à FAUX et on arrête. De même si on*/
/* OR et que le 1er terme est évalué à VRAI on arrête et le resultat (tout	*/
/* du moins intermédiaire) est renvoyé à VRAI.								*/
/****************************************************************************/
DLLSO	int ConditionTree(DSO_xGen *pGen, char *tampon, When *TreeCond,  int evnS)
{
	When	*ni	=	TreeCond;
	short	sHB	=	BAS,
			sGD	=	GAUCHE;
	char	*tst,	*pc;
	int		nochp;
	double  rescmp;
	
	if (!ni){
		/* on a pas de clause WHEN, on prend toutes les lignes=> on			*/
		/* retourne toujours VRAI											*/
		return 1;
	}
	while (ni){
		if (sGD == GAUCHE){
			if (sHB == BAS){
				if (ni->filg){
					ni	=	ni->filg;
				}else{
					/* Par défaut pour rescmp on doit mettre FALSE pour		*/
					/* satisfaire le compilo.								*/
					rescmp = 0;

					switch (ni->TypPos){
						case NOSEPARATOR:
							/* Retrouver valeur dans tampon par position	*/
							/* de caractère:								*/
							rescmp	=	strncmp(
								&tampon[ni->PosTst-1],
								ni->ValTst,
								strlen(ni->ValTst));

							#ifdef UTI_DBG
								DSO_Message(
									pGen, 6,
									"Comparaison sur les %d 1ers carcatères: %s et:%s = %s\n",
									strlen(ni->ValTst),
									&tampon[ni->PosTst-1],
									ni->ValTst,
									(rescmp == 0)? "VRAI":"FAUX"
								);
							#endif

							break;
						case CHSEPARATOR:
							/* Retrouver champ n°PosTst dans chaîne par		*/
							/* position avec le séparateur (en partant de 1)*/
							tst		=	tampon;
							nochp	=	1;
							while (((*tst) != '\0')&&((*tst)!='\n')){
								if (nochp == ni->PosTst){
									/* On atteint le champ à comparer avec	*/
									/* valeur TEST contenue dans feuille:	*/
									rescmp	=	strncmp(
										tst, ni->ValTst, strlen(ni->ValTst)
									);

									#ifdef UTI_DBG
										DSO_Message(
											pGen, 6,
											"Comparaison du champ n°%d sur les %d 1ers carcatères: %s et:%s = %s\n",
											nochp,
											strlen(ni->ValTst),
											tst,
											ni->ValTst,
											(rescmp == 0)? "VRAI":"FAUX"
										);
									#endif

									break;
								}
								if (pc = strstr(tst, TreeCond->Sep)){
									tst = pc + strlen(TreeCond->Sep);
									nochp++;
								}else{
									/* Séparateur inexistant:				*/
									/* Donc comparaison fausse.				*/
									rescmp = 0;
									break;
								}
							}
							break;
						case FIELDSNAMES:
							/* Retrouver la valeur à comparer par le nom du	*/
							/* champ que l'on doit comparer à la constante	*/
							/* ou bien à un second champ:					*/
							/* Ce mode ne peut fonctionner que si l'on a lu	*/
							/* et renseigné complètement la structure, et ne*/
							/* concerne pas les LOADER, ou la chaîne est	*/
							/* Analysée, AVANT d'avoir rempli la structure,	*/
							/* du fait de l'hétérogénité des différentes	*/
							/* lignes et de leur structure.					*/
							
							/* Dans le cas FIELDSNAMES, on a 2 sous-cas:	*/
							/* Soit on compare une variable à une constante	*/
							/* Soit on compare 2 membres de structures:		*/
							/* On comparera dans la RG, un champs:			*/
							/* - avec un champ, si TstVar->Name != NULL et	*/
							/* - avec la constante sinon:					*/
							rescmp = CmpFields(pGen, ni, evnS);
							break;
						case FIELDSLISTS:
							rescmp = CmpAVL(pGen, ni, evnS);
							break;
						default:
							/* Attention le mode de séparation des champs	*/
							/* doit être défini!							*/
							break;
					}
					/* --------------- Test Opérateur utilisé -------------	*/
					switch (ni->Operator){
						case  'T':
							/* Opérateur TRUE (toujours VRAI)				*/
							ni->verified = (1==1);
							break;
						case  '>':
							ni->verified = (rescmp > 0);
							break;
						case  '<':
							ni->verified = (rescmp < 0);
							break;
						case  '=':
							ni->verified = (rescmp == 0);
							break;
						case  ']':
							ni->verified = (rescmp <= 0);
							break;
						case  '[':
							ni->verified = (rescmp >= 0);
							break;
						case  '!':
							ni->verified = (rescmp != 0);
							break;
						default :
							/* Par défaut pour rescmp on doit mettre FALSE	*/
							/* pour satisfaire le compilo.					*/
							rescmp = 0;
							break;
					}

					/* Remonter l'évaluation de la feuille vers le père:	*/
					if (!ni->pere){
						/* L'arbre syntaxique n'est composé que de la racine*/
						/* et n'a donc qu'une expression et aucun opérateur	*/
						/* on retourne donc simplement l'expression.		*/
						break;
					}

					#ifdef UTI_DBG
						DSO_Message(
							pGen, 7,
							"opérateur %c =>%s\n",
							ni->Operator,
							(ni->verified)? "VRAI":"FAUX"
						);
					#endif

					#ifdef UTI_DBG
						DSO_Message(
							pGen, 7,
							"oplog %s(%s,%s)=>\n",
							ni->pere->op,
							(ni->verified)? "VRAI":"FAUX",
							"EvalDroiteToCome"
						);
					#endif

					ni->pere->verified = ni->verified;

					#ifdef UTI_DBG
						DSO_Message(
							pGen, 7,
							"%s\n",
							(ni->pere->verified)? "VRAI":"FAUX"
						);
					#endif

					/* Rem: il existe forcément un fils droit, si il existe	*/
					/* un père, car on a toujours soit un fils G et fils D	*/
					/* ou aucun fils.										*/
					if (
							((!strcmp(ni->pere->op, "OR")) && (ni->pere->verified)) ||
							((!strcmp(ni->pere->op, "AND")) && (!ni->pere->verified))
						){
						/* On a OR et verified OU AND et not verified:		*/
						/* on bypass l'évaluation du fils droit niveau pere	*/
						ni	=	ni->pere;
						if ((ni->pere) && (ni->pere->filg != ni)){
							/* On doit quand même changer le sens:			*/
							sGD	=	DROITE;
						}
						sHB	=	HAUT;
					}else{
						ni	=	ni->pere->fild;
						/* Le sens devient DROITE:							*/
						sGD	=	DROITE;
					}
				}
			}else if (sHB == HAUT){
				/* On est dans la phase ascendante:							*/
				if (ni->pere){
					/* On remonte l'expression:								*/
					ni->pere->verified	=	ni->verified;
					/* Puis on evalue le sous arbre doite. Remarque: si		*/
					/* ni->pere->op est "OR" et que ni->pere->verified=VRAI	*/
					/* il est inutile d'évaluer le sous arbre droit, car	*/
					/* VRAI or XX est toujours VRAI.						*/
					/* Dans ce cas, on se contente de laisser les sens H/G	*/
					/* tels quels, et la remontée se poursuivra.			*/
					/*														*/
					/* De même, si l'opérateur du pere est AND et que		*/
					/* verified est FAUX, on sait que qq soit le sou arbre	*/
					/* Droit, FAUX et XX sera toujours FAUX.				*/
					/* Ceci permet d'optimiser sérieusement l'évaluation.	*/
					if (
							((!strcmp(ni->pere->op, "OR")) && (ni->pere->verified)) ||
							((!strcmp(ni->pere->op, "AND")) && (!ni->pere->verified))
						){
						/* On a OR et verified: on bypass l'évaluation:		*/
						ni	=	ni->pere;
						if ((ni->pere) && (ni->pere->filg != ni)){
							/* On doit quand même changer le sens:			*/
							sGD	=	DROITE;
						}
					}else{
						/* différent de OR=> obligé d'évaluer:				*/
						ni	=	ni->pere->fild;
						sHB	=	BAS;
						sGD	=	DROITE;
					}
				}else break;
			}
		}else if (sGD == DROITE){
			if (sHB == BAS){
				if (ni->filg){
					sGD	=	GAUCHE;	/* Rebascule dans sens profondeur gauche*/
					ni	=	ni->filg;
				}else{
					/* Par défaut pour rescmp on doit mettre FALSE pour		*/
					/* satisfaire le compilo.								*/
					rescmp = 0;

					switch (ni->TypPos){
						case NOSEPARATOR:
							/* Retrouver valeur dans tampon par position	*/
							/* de caractère:								*/
							rescmp = strncmp(
								&tampon[ni->PosTst-1],
								ni->ValTst,
								strlen(ni->ValTst));

							#ifdef UTI_DBG
								DSO_Message(
									pGen, 6,
									"Comparaison sur les %d 1ers carcatères: %s et:%s = %s\n",
									strlen(ni->ValTst),
									&tampon[ni->PosTst-1],
									ni->ValTst,
									(rescmp == 0)? "VRAI":"FAUX"
								);
							#endif

							break;
						case CHSEPARATOR:
							/* Retrouver champ n°PosTst dans chaîne par		*/
							/* position avec le séparateur (en partant de 1)*/
							tst		=	tampon;
							nochp	=	1;
							while (((*tst) != '\0')&&((*tst)!='\n')){
								if (nochp == ni->PosTst){
									/* On a atteint le champ à comparer avec*/
									/* valeur TEST contenue dans la feuille:*/
									rescmp = strncmp(
										tst,
										ni->ValTst,
										strlen(ni->ValTst)
									);

									#ifdef UTI_DBG
										DSO_Message(
											pGen, 6,
											"Comparaison du champ n°%d sur les %d 1ers carcatères: %s et:%s = %s\n",
											nochp,
											strlen(ni->ValTst),
											tst,
											ni->ValTst,
											(rescmp == 0)? "VRAI":"FAUX"
										);
									#endif

									break;
								}
								if (pc = strstr(tst, TreeCond->Sep)){
									tst = pc + strlen(TreeCond->Sep);
									nochp++;
								}else{
									/* Séparateur inexistant:				*/
									/* Donc comparaison fausse:				*/
									rescmp = 0;
									break;
								}
							}
							break;
						case FIELDSNAMES:
							/* Retrouver la valeur à comparer par le nom du	*/
							/* champ que l'on doit comparer à la constante	*/
							/* ou bien à un second champ:					*/
							/* Ce mode ne peut fonctionner que si l'on a lu	*/
							/* et renseigné complètement la structure, et ne*/
							/* concerne pas les LOADER, ou la chaîne est	*/
							/* Analysée, AVANT d'avoir rempli la structure,	*/
							/* du fait de l'hétérogénité des différentes	*/
							/* lignes et de leur structure.					*/
							rescmp = CmpFields(pGen, ni, evnS);
							break;
						case FIELDSLISTS:
							/* Rechercher les liste ni->PosVar[0..nkey-1]	*/
							/* dans AVL ni->TstVar.poslect.					*/
							/* avec une variante d'AVLFindO().				*/
							rescmp = CmpAVL(pGen, ni, evnS);
							break;
						default:
							/* Par défaut pour rescmp on doit mettre FALSE	*/
							/* pour satisfaire le compilo.					*/
							rescmp = 0;
							break;
					}
					switch (ni->Operator){
						case  'T':
							/* Opérateur TRUE (toujours VRAI)				*/
							ni->verified = (1==1);
							break;
						case  '>':
							ni->verified = (rescmp > 0);
							break;
						case  '<':
							ni->verified = (rescmp < 0);
							break;
						case  '=':
							ni->verified = (rescmp == 0);
							break;
						case  ']':
							ni->verified = (rescmp <= 0);
							break;
						case  '[':
							ni->verified = (rescmp >= 0);
							break;
						case  '!':
							ni->verified = (rescmp != 0);
							break;
						default :
							break;
					}

					#ifdef UTI_DBG
						DSO_Message(
							pGen, 7,
							"opérateur %c =>%s\n",
							ni->Operator,
							(ni->verified)? "VRAI":"FAUX"
						);
					#endif

					/* Remonter l'expression combinée avec celle du père	*/
					/* (qui a déjà forcément déjà étée renseignée par le	*/
					/* parcour en profondeur gauche.						*/
					if (!strcmp(ni->pere->op, "OR")){
						ni->pere->verified = ni->pere->verified || ni->verified;
					}else if (!strcmp(ni->pere->op, "AND")){
						ni->pere->verified = ni->pere->verified && ni->verified;
					}

					#ifdef UTI_DBG
						DSO_Message(
							pGen, 7,
							"oplog %s(%s,%s)=>\n",
							ni->pere->op,
							(ni->pere->verified)? "VRAI":"FAUX",
							(ni->verified)? "VRAI":"FAUX"
						);
					#endif

					sHB	=	HAUT;	/* On reprend le parcour ascendant:		*/
					ni	=	ni->pere;
					/* Le père est-il un fils Gauche ou Droit du pèrepère?	*/
					if (ni->pere){
						if (ni->pere->filg == ni){
							/* Le parcours ascendant se fera dans les règle	*/
							/* du parcour gauche, càd que l'indicateur		*/
							/* verified sera remonté telquel de fils en père*/
							sGD	=	GAUCHE;
						}else{
							/* Le parcours ascendant se fera dans les règle	*/
							/* du parcour droite, càd que l'indicateur		*/
							/* verified sera remonté en combinaison avec la	*/
							/* valeur précédente du père et l'opérateur.	*/
							sGD	=	DROITE;
						}
					}else{
						break;
					}
				}
			}else if (sHB == HAUT){
				if (!strcmp(ni->pere->op, "OR")){
					ni->pere->verified = ni->pere->verified || ni->verified;
				}else if (!strcmp(ni->pere->op, "AND")){
					ni->pere->verified = ni->pere->verified && ni->verified;
				}
				ni	=	ni->pere;
				/* Le père est-il un fils Gauche ou Droit du pèrepère?		*/
				if (ni->pere){
					if (ni->pere->filg == ni){
						/* Le parcours ascendant se fera dans les règle du	*/
						/* parcour gauche, càd que l'indicateur verified	*/
						/* sera remonté tel quel de fils en père.			*/
						sGD	=	GAUCHE;
					}else{
						/* Le parcours ascendant se fera dans les règle du	*/
						/* parcour droite, càd que l'indicateur verified	*/
						/* sera remonté en combinaison avec la valeur		*/
						/* précédente du père et l'opérateur.				*/
						sGD	=	DROITE;
					}
				}else{
					break;
				}
			}
		}
	}
	return TreeCond->verified;
}
/****************************************************************************/
/* 3) SearchPPParent ()														*/
/* Cette fonction prend en entrée une chaîne avec des parenthèses imbriquées*/
/* et renvoie en sortie deux pointeurs:										*/
/* pc2: pointeur sur la parenthèse ")" la plus imbriquée et la plus à droite*/
/*      si plusieurs ")" sont au même niveau.								*/
/* pc1: pointeur sur la parenthèse "(" la plus imbriquée et la plus à droite*/
/*      si plusieurs "(" sont au même niveau.								*/
/****************************************************************************/
void SearchPPParent(char *st, char **pc1, char **pc2)
{
	char    *pc	=	&st[strlen(st)-1];/* Pointe sur dernier car significatif*/
	char    *pl = pc+1;				  /* Pointe initialement sur un \0      */
	short   niveau	=	0;
	short   nivmax	=	0;
	*pc1    =       NULL;
	*pc2    =       NULL;
	/* On part de la fin:	*/
	while (pc >= st){
		if (*pc == ')'){
			if ((*pl == ')') || (niveau == 0)){
				/* On a une ) alors qu'on avait déjà une ) précédement.		*/
				/* Donc on passe au niveau d'imbrication suppérieur.		*/
				niveau++;
				if (niveau > nivmax){
					/* Si le niveau atteint est le + grand atteint			*/
					/* jusque la, on stocke *pc2 qui est la marque			*/
					/* de droite du bloc à conserver.						*/
					nivmax = niveau;
					*pc2	=	pc;
					*pc1	=	NULL;
				}
			}else if (*pl == '('){
				/* La ) suit une (, on reste donc au même niveau mais		*/
				/* on entame une nouvelle imbriquation. Du coup si le		*/
				/* niveau courrant est le plus imbriqué jusqu'à présent,	*/
				/* on considère cette ( comme étant la marque de début		*/
				/* du bloc le + imbriqué.									*/
				/* Le niveau maxi ne bouge pas, mais la marque de gauche	*/
				/* est posée.												*/
				if ((niveau == nivmax) && (!(*pc1))) *pc1	=	pl;
			}
			pl = pc;
		}else if (*pc == '('){
			/* On rencontre une fermeture de bloc:							*/
			if (*pl == ')'){
				/* Si la fois précédente on avait eu une ouverture de		*/
				/* bloc, on reste au même niveau et on a delimité un bloc	*/
				if ((niveau == nivmax) && (!(*pc1))) *pc1	=	pc;
			}else if (*pl == '('){
				/* On a une fermeture de bloc qui suit une autre			*/
				/* fermeture de bloc=> le niveau descend donc:				*/
				niveau--;
			}
			pl = pc;
		}
		pc--;
	}
	if (!(*pc1)) *pc1 = &st[0];
	if (!(*pc2)) *pc2 = &st[strlen(st)-1];
	/* Normalement, en sortie, on a *pc1 = marque de début du bloc le +		*/
	/* imbriqué et *pc2 est la marque de fin de bloc le plus imbriqué:		*/
	/* Remarque: si le compteur de niveau est différent de 0 à la sortie,	*/
	/* c'est que les parenthèses ne sont pas appariées.						*/
}

/* ------------------------------------------------------------------------ */
/* IDSIZE est le nombre de caractères sur lesquels sont codés les Id des	*/
/* variables de l'arbre syntaxique. exemple: Id=01, 02..					*/
/* Si l'on veut pouvoir faire des tests plus profond, on pourrait coder		*/
/* les Id sur 3 (jusqu'à 999 variables intérmédiares de test. A priori,		*/
/* 2 suffisent pour de petit Loaders, ainsi que des filtres d'une			*/
/* complexité de niveau "normal".											*/
#define IDSIZE  2

/****************************************************************************/
/* 4) SyntaxAnalyze															*/
/* Fonction d'analyse d'une chaîne quelquonque de condition vérifiant la	*/
/* SYNTAXE des fichier CTL (SQLLOADER).										*/
/* La chaîne est au format ( ( (x)='vv' OR (y)='zz') AND (() or ()) ... )	*/
/* On peut avoir n'importe quel niveau d'imbriquation.						*/
/* En entrée on a la chaîne. En sortie on a une arborescence syntaxique qui	*/
/* sera utilisée pour tester si la condition est vérifiée au momment de		*/
/* l'exécution, c'est à dire lorsque l'on sera en posséssion de la chaîne	*/
/* particulière.															*/
/* Attention !!!															*/
/* Cette procédure est très rudimendaire et la syntaxe limitée même si elle	*/
/* permet de faire beaucoup de types de tests variés.						*/
/* - il faut des () autour des noms de gauche des tests.					*/
/*   ex: (2)='1' OR (3)='a'  ou bien (F1#col)='F2#col'						*/
/* - il faut des '' aoutour des parties droites même si c'est des variables	*/
/* - Par contre il est interdit d'entourer les expr OR ou AND de ()			*/
/*																			*/
/*  (1) <> 'b' OR (3)='r'  est ok mais ((1) <> 'b') OR ((3)='r') interdit	*/
/*																			*/
/* On améliorera cela plus tard. Pour l'instant cela suffit à des filtres	*/
/* simples.																	*/
/*																			*/
/* Nouvelles possibilités:													*/
/* Décembre  2005: possibilité de mettre des AND lect#col in(list). La liste*/
/*	est transformée directement en instruction AVLFIN(lect_id(col)=<<...>>	*/
/*	l'inconvénient est qu'il y a connexion ORACLE.							*/
/* Janvier 2006: possibilité de passer une instruction AVLFIND(lect_id(col)	*/
/*	=<<SELECT null>>,val_to_search,...). Auquel cas aucune connexion, mais	*/
/* lect_id est un AVL existant et déjà rempli.								*/
/****************************************************************************/
When*   SyntaxAnalyze(DSO_xGen  *pGen, char     *instruc, int line)
{
	char		*pc1=NULL, *pc2=NULL, *pc, *pb, *px, *pop;
	char		syntagme[500], tmp[100], op;
	When		*tbnode[50], *racine=NULL;
	int			indice, i1, i2, nbnode = 0;
	char		**tbcolidx, RqAVL[STBIG], *debavl, *finavl, lectname[100];
	UTI_LECT	*avl, *l;
	char		AVLId[100], *Elt[50];
	When		*ndc;
	int			ncolidx, fin, Retour, j, i, neg;
	int			nkey	=	0, ncst = 0;
	char		sousel[STBIG], format[100], tmp1[100];
	long		nop = 0;
	short		avlexists;
	
	/* Enlever tous les blancs et tablultation, et même les CARRIAGE return	*/
	/* MAIS laisser les chaînes comprises entre double-quottes.				*/
	/* Car, en effet, avec les nouvelles fonctionnalités de l'analyse de	*/
	/* syntaxe liées notamment à des requêtes ou des recherches de valeurs	*/
	/* dans des AVLs, on est amenné à passer des noms de fichiers, ou bien	*/
	/* des textes de requêtes, lesquels peuvent posséder des espaces ou des	*/
	/* tabulations de présentation et pour les espaces, il est impératif de	*/
	/* les conserver dans les requêtes. Les requêtes seront donc entourées	*/
	/* de double-quottes afin que l'on sache qu'il s'agit de chînes			*/
	/* littérales dans lesquelles ont doit laisser les blancs et même les	*/
	/* caractères de présentation tels que les espaces multiples, les \n,	*/
	/* les \t etc ...														*/

	/* Pour le nouvel opérateur	IN.											*/
	/* Remplacer l'opérateur ' in ' par ' ~ ':								*/
	XAll_TrimALL(instruc, "\t \n", "<<", ">>", 1, ' ');
	Upper(instruc);

	if (strstr(instruc, "TRUE")){
		tbnode[nbnode]			=	(When *)calloc(1, sizeof(When));
		tbnode[nbnode]->fild	=	NULL;
		tbnode[nbnode]->filg	=	NULL;
		tbnode[nbnode]->Operator=	'T';
		tbnode[nbnode]->TypPos	=	ALLTRUE;
		return (racine = tbnode[nbnode]);
	}

in:

	strcpy(RqAVL, instruc);

	i = 0;
	/* Test IN et NOT IN	*/
	pc = strstr(RqAVL, "IN(");
	/* Test si NOT IN	*/
	pop = strstr(RqAVL, "NOT IN(");

	if ((!pc) && (!pop)) goto suite;
	
	if (pc){
		pb	=	strchr(pc, '(');
		*pb	=	'\0';

		pb++;
		px = strchr(pb, ')');
		if (px){
			*px	=	'\0';
		}else{
			DSO_Erreur(pGen, "Erreur liste IN(.. sans )\n");
			return NULL;
		}
		/* Extraction de la liste:											*/
		while(pc1 = strchr(pb, ',')){
			*pc1	=	'\0';
			pc1++;
			pc2 = strchr(pc1, ',');
			if (!pc2){
			}
			/* Récupérer l'élément courrant pc1 - pc2-1						*/
			/*	*pc2 = '\0';												*/
			Elt[i]	=	pb;
			i++;
			pb = pc1;
		}
		Elt[i]	=	pb;
		i++;
	}
	ncst = i;

 	strcpy(format, "SELECT %s as cste FROM DUAL");

	if (pop){
		strcpy(sousel, "!AVLFIND(LST_Cste(CSTE)=<<");
	}else{
		strcpy(sousel, "AVLFIND(LST_Cste(CSTE)=<<");
	}
	/*																		*/
	/* Reparcourir la liste des constantes et générer						*/
	/* l'instruction de chargement de l'arbre:								*/
	for (i = 0; i < ncst; i++){
		sprintf(tmp1, format, Elt[i]);
		if (i < ncst-1){
			sprintf(tmp, "%s UNION ", tmp1);
		}else{
			sprintf(tmp, "%s>>,", tmp1);
		}
		strcat(sousel, tmp);
	}
	/* à la fin on dans RqAVL la chaîne:									*/
	/* "[ .... (source#col)IN(val1\0val2\0\valk\0 AND...]"					*/

	/* Retrouver la référence de gauche avant le IN: (source#col) in(...)	*/
	/* On doit reculer pour trouver la '(' et la ')'						*/

	/* Retrouver le pointeur de fin de référence ')'						*/
	pc2 = strstr(instruc, " IN");
	if (!pc2){
		pc2 = strstr(instruc, ")IN");
	}
	if (pc2) while (*pc2 != ')'){
		pc2--;
	}
	/* Retrouver le pointeur de debut de référence '('						*/
	pc1 = pc2;
	if (pc1){
		while (*pc1 != '('){
			pc1--;
		}
		*pc1 = '\0';
	
		/* On a le nom entre pc1 et pc2: reste à mettre en fin de			*/
		/* sousel, une virgule, puis le (%s,III#col) puis enfin				*/
		/* de remplacer le "(III#col) IN(...)" par la chaîne générée		*/
		strncpy(tmp, pc1+1, pc2-(pc1+1));
		tmp[pc2-(pc1+1)] = '\0';
		strcat(sousel, tmp);
		pc2 = strchr(pc2+1, ')');
		pc2++;
		strcpy(tmp, pc2);
		sprintf(instruc, "%s%s)%s", instruc, sousel, tmp);
	}

goto in;
	/* -------------------------------------------------------------------- */
	/* 1ère partie: recherche, analyse et chargement des indexs éventuels	*/
	/* servant au filtres/règles de gestion:								*/
	/* -------------------------------------------------------------------- */
	/* Identification des condition de type "Recherche dans AVL ou liste:	*/
	/* Un fois identifié un AVL, ou une liste:								*/
	/* 1: la charger et stocker le pointeur correspondant dans un des champs*/
	/*    du NODE ysntaxique de l'arbre. En plus de cela, une structure de	*/
	/*    lecture identifiée est crée dans pGen->TbLect, ce qui permettra la*/
	/*    destruction automatique en fin de programme.						*/
	/* 2: Identifier, les variables/valeurs de référecne à comparer, comme	*/
	/*    pour les autres tests. exemple: 'RENC1#banque' ... afin de les	*/
	/*    configurer comme pour les autres types de tests. Il y a cependant	*/
	/*    Une différence, c'est que l'on peut avoir des couples, triplets,	*/
	/*    puisque c'est une valeur de clé que l'on recherchera dans l'AVL.	*/
	/* 3: Lorsque viendar l'évaluation de la condition, au lieu de comparer	*/
	/*    2 valeurs simples, on effectuera un appel à AVLFindO() avec la clé*/
	/*    composite. Si la clé est trouvée, le filtre retiendra la ligne,	*/
	/*    sinon il l'excluera.												*/
	
	/* Recherche du mot réservé AVLFIND pour l'instant on ne permettra que	*/
	/* ce mot pour la simple raison que c'est la méthode la + rapide.		*/
	/* Il semble donc inutile d'utiliser des listes. Par contre,			*/
	/* ultérieurement dans le cas de grosses quantités de données, on pourra*/
	/* utiliser la foncitonalité AVL sous forme d'index fichier, car là il	*/
	/* y a une réélle utilité, puisque cela permet de faire des recherches	*/
	/* rapides dans des fichiers de plusieurs centaines de milliers voir	*/
	/* milions de lignes pour peu que l'on ait construit l'index fichier	*/
	/* ad-hoc.																*/
suite:

	avlexists = 0;
	/* En fait on boucle tant que l'on trouve des instruction AVLFIND.		*/
	/* en fin'analyse, tous les AVLFIN(Id(col..)=<<SELECT..>>, valeur..)	*/
	/* seront remplacés par un simple Identifiant à 3 digits représentant le*/
	/* Node procédant à l'évaluation AVL exemple '0001'.					*/
	neg = nkey = 0;

	debavl = pc	=	strstr(instruc, "AVLFIND");
	if (strstr(instruc, "!AVLFIND")){
		neg		=	1;
		debavl--;
	}

	if (pc){
		/* Il y a bien un demande de recherche AVL:							*/
		/* Il faut donc extraire la définition de cet AVL. Pour cela, après	*/
		/* le mot AVLFIND, on a une parenthèse ouvrante, puis l'Id de l'AVL	*/
		/* ou encore son nom ce qui est équivalent, lmequel est à son tour	*/
		/* suivi d'une parenthèse ouvrante sur la liste des colonnes d'index*/
		/* de l'AVL.														*/
		pc+=strlen("AVLFIND");
		if (*pc != '('){
			/* Erreur*/
			DSO_Erreur(
				pGen,
				"Erreur Syntaxe analyse AVLFIND<(> liste colonnes) manque la parenthèse ouvrante: file:%s,line:%d\n",
				__FILE__,
				__LINE__
			);
			return NULL;
		}else{
			pc++;
			/* On pointe alors sur le début de l'identifiant AVL:			*/
			/* Il suffit alors de rechercher la ( suivante, pour cerner l'Id*/
			/* de l'AVL:													*/
			pb = strchr(pc, '(');
			if (!pb){
				/* Erreur*/
				DSO_Erreur(
					pGen,
					"Erreur Syntaxe analyse AVLFIND(Id( manque la parenthèse ouvrante: file:%s,line:%d\n",
					__FILE__,
					__LINE__
				);
				return NULL;
			}else{
				/* Copie de l'Id de l'AVL entre pc et pb:					*/
				strncpy(AVLId, pc, pb-pc);
				AVLId[pb-pc] = '\0';

				if (avl = GetRWStruct(pGen, AVLId)){
					avlexists	=	1;
				}
				/* Maintenant que l'on a l'Id de l'AVL et que pb pointe sur	*/
				/* la ( de début de liste des colonnes/champs de l'index:	*/
				/* Il nous faut extraire une à une ces colonnes, afin de	*/
				/* pouvoir, aidés de la requête de SELECT, appeler fonction	*/
				/* de création d'un AVL à partir d'une requête.				*/
				ncolidx = 0;
				/* On pointe sur le caractère suivant la (, qui est le 1er	*/
				/* caractère de la 1ère colonne de l'index.					*/
				pb++;
				fin = 0;
				tbcolidx = (char **)calloc(MAX_SORT_COL, sizeof(char *));
				for (j = 0; j < MAX_SORT_COL; j++){
					tbcolidx[j] = (char *)calloc(MAX_VNAME_LEN+1, sizeof(char));
				}

				while (!fin){
					pc	=	strchr(pb, ',');
					px	=	strchr(pb, ')');
					/* Le nom de la 1ère colonne est situé entre pb et pc	*/
					if (!pc){
						/* l'index peut être mono-colonne, donc on recherche*/
						/* la parenthèse )									*/
						pc = strchr(pb, ')');
						if (!pc){
							DSO_Erreur(
								pGen,
								"Erreur Syntaxe analyse AVLFIND(Id(col manque<)>: file:%s,line:%d\n",
								__FILE__,
								__LINE__
							);
							/* Libération de la mémoire avant sortie:		*/
							for (j = 0; j < MAX_SORT_COL; j++){
								if (tbcolidx[j]) free(tbcolidx[j]);
							}
							if (tbcolidx) free(tbcolidx);
							return NULL;
						}else{
							/* Index mono-colonne: il faudra sortir de la	*/
							/* boucle des colonnes de l'index.				*/
							fin = 1;
						}
					}else{
						if (px && (px < pc)){
							/* La parenthèse fermante est avant la virgule:	*/
							/* cela signifie que la virgule n'est pas celle	*/
							/* de la liste des colonnes mais une , + loin de*/
							/* liste de valeurs: donc ne tenir compte que de*/
							/* px=) soit dernière colonne de l'index.		*/
							fin = 1;
							pc = px;
						}
					}
					/* Copier le nom de la colonne dans tableau temporaire	*/
					/* des colonnes de l'index:								*/
					strncpy(tbcolidx[ncolidx], pb, pc-pb);
					tbcolidx[ncolidx][pc-pb] = '\0';
					All_Trim(tbcolidx[ncolidx]);

					/* Incrémenter le nombre de colonnes de l'index AVL:	*/
					ncolidx++;
					/* On fait pointer pb sur la virgule suivante, ou à		*/
					/* défaut sur la parenthèse fermante de fin de liste.	*/
					pb = pc+1;
				}
				/* Arrivés ICI, on a la liste des colonnes de l'index ainsi	*/
				/* que le nom/Id de l'index.								*/
				/* Il reste donc à récupérer le texte littéral de la requête*/
				/* pour remplir l'AVL.										*/

				/* Comme pour l'instant on ne permet que des AVL par SELECT	*/
				/* on recerche directement le mot SELECT.					*/
				pc = strstr(pb, "SELECT");
				if (!pc){
					DSO_Erreur(
						pGen,
						"Erreur Syntaxe analyse AVLFIND(..) SELECT manque: file:%s,line:%d\n",
						__FILE__,
						__LINE__
					);
					/* Libération de la mémoire avant sortie:		*/
					for (j = 0; j < MAX_SORT_COL; j++){
						if (tbcolidx[j]) free(tbcolidx[j]);
					}
					if (tbcolidx) free(tbcolidx);
					return NULL;
				}
				/* Recherche de la fin de littéral ">>".					*/
				pb = strstr(pc, ">>");
				if (!pb){
					DSO_Erreur(
						pGen,
						"Erreur Syntaxe analyse AVLFIND(..fin de littéral (>>) manque: file:%s,line:%d\n",
						__FILE__,
						__LINE__
					);
					/* Libération de la mémoire avant sortie:		*/
					for (j = 0; j < MAX_SORT_COL; j++){
						if (tbcolidx[j]) free(tbcolidx[j]);
					}
					if (tbcolidx) free(tbcolidx);
					return NULL;
				}
				/* Le texte de la requête est compris entre pb et pc:		*/
				strncpy(RqAVL, pc, pb-pc);
				RqAVL[pb-pc] = '\0';
				/* Maintenant, nous avons presque tous les éléments, en tout*/
				/* cas, tous les éléments permettant de charger l'index.	*/
				/* Il ne nous manquera plus que l'analyse des valeurs de	*/
				/* recherche de clé.										*/

				/* Remarque: lorsque tout sera ok, il vaudra mieux contrôler*/
				/* d'abord que les valeurs de droite à tester exisent plutôt*/
				/* que de charger l'AVL d'abord ce qui peut prendre du temps*/
				/* (donc autant le faire après si jamais les valeurs		*/
				/* n'existaient pas).										*/
				if (!avlexists){
					/* Si l'AVL n'existe pas la requête et la connexion et	*/
					/* selection sont utiles, sion pas.						*/
					sprintf(tmp, "%0.2d", pGen->nlect);
					strcat(AVLId, tmp);

					Retour = UtiLectCreateAVLReq(
						pGen->MainUname, pGen->MainPassw, pGen->MainInsta,
						&avl, pGen, RqAVL, AVLId, ncolidx, tbcolidx
					);
				}else{
					Retour = OK;
				}
				if (Retour != KO){
					/* tout est bon:										*/
					/* créer le Node correspondant, puis réduire la chaîne	*/
					/* pour remplacer l'expression complexe par l'Id de var	*/
					tbnode[nbnode]			=	(When *)calloc(1, sizeof(When));
					/* Allouer un tableau de UTI_TYPO pour le champ PosVar qui peut	*/
					/* être multiple dans le cas des clés composites à comparer avec*/
					/* un index AVL.												*/
					/* Attention à la gestion de nkey qui doit être renseigné		*/
					/* correctement à savoir à 1 dans le cas général, et au nombre	*/
					/* de champs dans le cas d'une clé composite.					*/
					tbnode[nbnode]->PosVar	=	(UTI_TYPO *)calloc(ncolidx, sizeof(UTI_TYPO));
					ndc = tbnode[nbnode];
					nbnode++;
					ndc->nkey	=	ncolidx;
					/* Remplir la partie 'TstVar' qui pointe sur l'AVL à	*/
					/* comparer: c'est la valeur fixe (constante) du test	*/
					/* de type UTI_TPYO:									*/
					/* Déjà la position de la structure qui permettra		*/
					/* d'atteindre directement l'arbre lors des comparaisons*/
					ndc->TstVar.poslect	=	avl->poslect;

					/* Ensuite, il faut identifier les listes de variables	*/
					/* des sources de lecture à comparer, après l'expression*/
					/* <<SELECT>>, #1, #2 ...), pour configurer les UTI_TYPO*/
					/* de PosVar.											*/
					fin = 0;
					pb	=	strchr(pb,',');
					if (pb){
						pb++;
					}else{
						return NULL;
					}

					while (!fin){
						pc	=	strchr(pb, ',');
						px	=	strchr(pb, ')');
						/* Le nom du la 1èr champ source est situé entre pb		*/
						/* et pc:												*/
						if (!pc){
							/* la recherche peut être mono-champ donc on		*/
							/* recherche l'éventuelle parenthèse )				*/
							pc = strchr(pb, ')');
							if (!pc){
								DSO_Erreur(
									pGen,
									"Erreur Syntaxe analyse AVLFIND(...(champ# manque ): file:%s,line:%d\n",
									__FILE__,
									__LINE__
								);
								return NULL;
							}else{
								/* Recherche mono-champ: il faudra sortir de la	*/
								/* boucle des champs de recherche.				*/
								fin = 1;
							}
						}else{
							if (px && (px < pc)){
								/* La parenthèse fermante est avant la virgule:	*/
								/* cela signifie que la virgule n'est pas celle	*/
								/* de la liste des champs mais une , + loin d'1	*/
								/* autre instruction.							*/
								fin = 1;
								pc = px;
							}
						}
						/* Copier le nom du champ dans chaîne temporaire		*/
						strncpy(tmp, pb, pc-pb);
						tmp[pc-pb] = '\0';

						/* Analyser le champ en recherchant le # et en			*/
						/* décomposant en lecture # colonne.					*/
						px = strchr(tmp, '#');
						if (!px){
							DSO_Erreur(
								pGen,
								"Erreur Syntaxe analyse AVLFIND source # non mentionnée: file:%s,line:%d\n",
								__FILE__,
								__LINE__
							);
							return NULL;
						}
						strncpy(lectname, tmp, px - tmp);
						lectname[px - tmp] = '\0';
						All_Trim(lectname);
						px++;
						ndc->PosVar[nkey].Name	=	(char *)calloc(strlen(px) +1, sizeof(char));
						strcpy(ndc->PosVar[nkey].Name, px);
						All_Trim(ndc->PosVar[nkey].Name);
						/* On appel la fonction qui renseigne automatiquement	*/
						/* les infos pertinentes dans le bon UTI_TYPO:			*/
						if (ConfigBindVar(pGen, &ndc->PosVar[nkey], lectname) != OK){
							DSO_Erreur(
								pGen,
								"File:%s Line:%d Erreur de bind:%s,%s\n",
								__FILE__,
								__LINE__,
								lectname,
								ndc->PosVar[nkey].Name
							);
							return NULL;
						}

						l = pGen->TbLect[ndc->PosVar[nkey].poslect];
						/* ------------------------------------------------ */
						/* Ajout du 04/01/2006: contrôle de type:			*/
						if (avl->FmtI[avl->avl->tbpos[nkey]].Type != l->FmtI[ndc->PosVar[nkey].posO].Type){
							DSO_Erreur(l->pGen, "Erreur: champ index: %s de type %d et non de type %d\n",
								avl->FmtI[avl->avl->tbpos[nkey]].Name,
								avl->FmtI[avl->avl->tbpos[nkey]].Type,
								l->FmtI[ndc->PosVar[nkey].posO].Type);
							return NULL;
						}

						/* Incrémenter le nombre de champs à comparer dans AVL	*/
						nkey++;
						/* On fait pointer pb sur la virgule suivante, ou à		*/
						/* défaut sur la parenthèse fermante de fin de liste.	*/
						pb = pc+1;

					}
					/* Vérifier que nkey est bine égal à ncolidx:				*/
					if (nkey != ncolidx){
						DSO_Erreur(
							pGen,
							"Erreur: nkey=%d,ncolidx=%d.File:%s Line:%d :\n",
							nkey,
							ncolidx,
							__FILE__,
							__LINE__
						);
						return NULL;
					}
					/* Si on arrive ICI c'est tou bon, mais il faut encore	*/
					/* remplacer la chaîne par un Id "simple" qui puisse	*/
					/* être reconnu par la suite de l'algorythme.			*/
					finavl	=	pc;
					strcpy(debavl+IDSIZE, finavl+1);
					sprintf(tmp, "%0.2d", nbnode-1);
					strncpy(debavl, tmp, IDSIZE);
					ndc->TypPos		=	FIELDSLISTS;
					ndc->Operator	=	(char)((neg) ? '!' : '=');
				}else{
					DSO_Erreur(pGen, "Erreur initialisation index:%s\n", AVLId);
					return NULL;
				}
				/* Libération de la mémoire car chargement Ok				*/
				for (j = 0; j < MAX_SORT_COL; j++){
					if (tbcolidx[j]) free(tbcolidx[j]);
				}
				if (tbcolidx) free(tbcolidx);

				if (Retour == KO){
					DSO_Erreur(
						pGen,
						"Erreur Syntaxe analyse Chargement index:%s échoué ! file:%s, line:%d\n",
						AVLId,
						__FILE__,
						__LINE__
					);
					/* Libération de la mémoire avant sortie:		*/
					for (j = 0; j < MAX_SORT_COL; j++){
						if (tbcolidx[j]) free(tbcolidx[j]);
					}
					if (tbcolidx) free(tbcolidx);
					return NULL;
				}
			}
		}
		/* Dans le cas ou l'on a fini:	*/
		if (strlen(instruc) == 2){
			racine  =       tbnode[nbnode-1];
			return racine;
		}

		goto suite;
	}

	/* Supprimer tous les espaces pour la seconde phase d'analyse:			*/
	Sup_Trim(instruc);
	/* -------------------------------------------------------------------- */
	/* Suite de l'analyse des filtres: cas ordinaire des tests logiques		*/
	/* binaires de base:													*/
	/* -------------------------------------------------------------------- */
	while (1){
		/* recherche de parenthèse la plus imbriquée dans chaîne d'entrée:	*/
		SearchPPParent(instruc, &pc1, &pc2);
		strncpy(syntagme, pc1, pc2-pc1+1);
		syntagme[pc2-pc1+1] = '\0';
		
		/* Rechercher les opérateurs et opérandes de l'élément syntaxique	*/
		/* élémentaire: on ne recherche que "AND", "OR".					*/
		/* Si on ne trouve aucun de ces signes c'est qu'on est dans			*/
		/* parenthèse (2) dans l'expression WHEN ((3)='5' AND (2)='3').		*/
		/* dans ce cas on crée un node [(2) '3' avec pour fils gauche et	*/
		/* droite et père à NULL. Ensuite, on remplace le "(2)='3'" par un	*/
		/* caractère spécial dans la chaîne, qui permet d'identifier		*/
		/* l'indice du node.												*/
		if ( (pop = strstr(syntagme, "<="))  || (pop = strstr(syntagme, ">=")) ||
			 (pop = strstr(syntagme, "<>"))  || (pop = strstr(syntagme, ">"))  ||
			 (pop = strstr(syntagme, "<"))   || (pop = strstr(syntagme, "="))  ||
			 (pop = strstr(syntagme, "~"))   || (pop = strstr(syntagme, "^"))){
			/* Dans ce cas, on a "n°='X':									*/
			/* à gauche du = c'est l'indice du node dans le tableau			*/
			/* ) droite du = c'est le caractère de test.					*/
			/* Copier l'opérateur:											*/
			/* px est le début de l'opérateur dans la chaîne pc1:			*/
			if (pop =strstr(syntagme, "<=")){
				op = ']';
				px =strstr(pc1, "<=");
				*px     =       '\0';
				px++;
			}else if (pop = strstr(syntagme, ">=")){
				op = '[';
				px = strstr(pc1, ">=");
				*px     =       '\0'; px++;
			}else if (pop = strstr(syntagme, "<>")){
				op = '!';
				px = strstr(pc1, "<>");
				*px     =       '\0'; px++;
			}else if (pop = strstr(syntagme, "=")){
				op = '=';
				px = strstr(pc1, "=");
				*px     =       '\0';
			}else if (pop = strstr(syntagme, "<")){
				op = '<';
				px = strstr(pc1, "<");
				*px     =       '\0';
			}else if (pop = strstr(syntagme, ">")){
				op = '>';
				px = strstr(pc1, ">");
				*px     =       '\0';
			}else if (pop = strstr(syntagme, "~")){
				op = '~';
				px = strstr(pc1, "~");
				*px     =       '\0';
			}else if (pop = strstr(syntagme, "^")){
				op = '^';
				px = strstr(pc1, "^");
				*px     =       '\0';
			}else{
				px = NULL;;
				DSO_Erreur(pGen,"Erreur pas d'opérateur de comparaison\n");
				return NULL;
			}
			*pop	=	'\0';
			pc		=	pop - IDSIZE;
			indice	=	atoi(pc);
			tbnode[indice]->Operator = op;
			pc		=	strchr(pop+1, '\'');
			if (!pc){
				DSO_Erreur(
					pGen,
					"Erreur CTL line:%d \' manquante\n",
					line
				);
				return NULL;
			}
			pb	=	strchr(pc+1, '\'');
			if (!pb){
				DSO_Erreur(
					pGen,
					"Erreur CTL line:%d \' manquante\n",
					line
				);
				return NULL;
			}
			/* Entre pc et pb on a la constante ou la variable de droite	*/
			/* Pour la comparaison. Si il s'agit d'une variable, on peut	*/
			/* tout de suite comparer les types pour voir si l'expression	*/
			/* est correcte.												*/

			/* Remarque: lorsque l'on a une expression du type XXor'ccc',	*/
			/* celle-ci est transformé en 1 seul noeud si 'ccc' est un autre*/
			/* identifiant, ainsi, c'est le Noeaud qui porte l'opération	*/
			/* binaire, et c'est à l'intérieur de ce dernier, que l'on a les*/
			/* membres gauche et droite de l'évaluation. On ne crée dans ce	*/
			/* cas, aucun fils doit et gauche.								*/

			*pb = '\0';
			strcpy(tbnode[indice]->ValTst, pc+1);
			/* Maintenant, le Node élémentaire (feuille terminale) est		*/
			/* renseignée, ainsi que l'operateur qui servira à comparaison  */
			/* On supprimpe alors la partie n°='X' de la chaine, pour ne    */
			/* laisser que le n° de node.									*/
			pb	=	px+ strlen(tbnode[indice]->ValTst) + 3;
			sprintf(instruc, "%s%s", instruc, pb);
			/* Si valtst possède une référence :Lect#column, on renseigne la*/
			/* 2nde structure UTI_TYPO:										*/
			if (pb = strchr(tbnode[indice]->ValTst, '#')){
				/* Extraire le nom de la structure de lecture:				*/
				tbnode[indice]->TstVar.Name = pb+1;
				*pb = '\0';
				if (ConfigBindVar(
					pGen,
					&tbnode[indice]->TstVar,
					tbnode[indice]->ValTst) == KO){
					return NULL;
				}
				/* Comparer les types des 2 côtés et emmettre une message	*/
				/* d'erreur si ils sont incompatibles						*/
				if (tbnode[indice]->PosVar[0].Type != tbnode[indice]->TstVar.Type){
					DSO_Erreur(
						pGen,
						"Erreur: types incompatibles dans filtre.\n"
					);
					return NULL;
				}

			}
		}else if (strstr(syntagme, "#")){
			/* On crée un objet de type When:								*/
			/* Extraction du n° de caractère ou nom de champ, soit, ce qui	*/
			/* est entre les ().											*/
			px = strchr(syntagme, '#');
			if (strchr("0123456789", *(px+1))){
				while (*px!=')'){
					*px = *(px+1);
					px++;
				}
			}
			pb	=	strchr(syntagme, '(');
			pc	=	strchr(syntagme, ')');
			if ((!pc) || (!pb)){
				DSO_Erreur(
					pGen,
					"Erreur CTL line:%d (ou) manquante\n",
					line
				);
				return NULL;
			}
			strncpy(tmp, pb+1, pc-pb-1);
			tmp[pc-pb-1]	=	'\0';
			tbnode[nbnode]	=	(When *)calloc(1, sizeof(When));
			/* Pour les comparaisons "ordinaires", on a une seule source.	*/
			tbnode[nbnode]->PosVar	=	(UTI_TYPO *)calloc(1, sizeof(UTI_TYPO));

			if (px = strchr(pb+1, '#')){
				/* On a pas l'indice de caractère de test ou le nom d'un	*/
				/* champ entre les (), mais une expression de bind var du	*/
				/* type :Name#Column.										*/
				/* On est dans ce cas pas dans le cadre d'un Loader			*/
				/* Mais d'un arbre syntaxique de condition pour une règle	*/
				/* de gestion (filtre).										*/
				/* Extraire le nom de la structure de lecture:				*/
				*pc = '\0';
				strcpy(tbnode[nbnode]->NomChp, px+1);
				*px = '\0';

				tbnode[nbnode]->PosVar[0].Name = tbnode[nbnode]->NomChp;
				if (ConfigBindVar(pGen, &tbnode[nbnode]->PosVar[0], pb+1) == KO){
					return NULL;
				}
				/* On comparera dans la RG, un champ:						*/
				/* - avec un champ, si TstVar->Name != NULL et				*/
				/* - avec la constante sinon:								*/
				tbnode[nbnode]->TypPos	=	FIELDSNAMES;

			}else {
				/* La tmp est le nom ou l'indice caractère du TEST:			*/
				tbnode[nbnode]->PosTst	=	atoi(tmp);
			}
			/* Remplacer la chaîne "(i)" par le n° de node:                 */
			sprintf(tmp, "%0.2d", nbnode);
			*pc1	=	'\0';
			sprintf(instruc, "%s%s%s", instruc, tmp, pc2+1);
			/* incrémenter le nombre de nodes:								*/
			nbnode++;
		}else if ((pop	=	strstr(syntagme, "OR")) && ((*(pop+3)=='(') || (strchr("0123456789", *(pop+3))))){
			/* Le syntagme est du type (n°ORn°)								*/
			/* Extraire i1 et i2:											*/
			if (syntagme[0] == '(') pc = &syntagme[1]; else pc = syntagme;
			strncpy(tmp, pc, pop-pc);
			tmp[pop-pc] = '\0';
			i1	=	atoi(tmp);
			strncpy(tmp, pop+2, IDSIZE);
			tmp[IDSIZE] = '\0';
			i2	=	atoi(tmp);
			/* Créer un node PERE dont le fils gauche est i1 et fils droit	*/
			/* est i2:														*/
			tbnode[nbnode]			=	(When *)calloc(1, sizeof(When));
			/* Allouer un tableau de UTI_TYPO pour le champ PosVar qui peut	*/
			/* être multiple dans le cas des clés composites à comparer avec*/
			/* un index AVL.												*/
			/* Attention à la gestion de nkey qui doit être renseigné		*/
			/* correctement à savoir à 1 dans le cas général, et au nombre	*/
			/* de champs dans le cas d'une clé composite.					*/
			tbnode[nbnode]->PosVar	=	(UTI_TYPO *)calloc(nkey, sizeof(UTI_TYPO));
			tbnode[nbnode]->nkey	=	nkey;

			tbnode[nbnode]->filg	=	tbnode[i1];
			tbnode[nbnode]->fild	=	tbnode[i2];
			/* par defaut condition chaîne:	*/
			tbnode[nbnode]->TypPos	=	NOSEPARATOR;
			tbnode[i2]->pere		=	tbnode[nbnode];
			tbnode[i1]->pere		=	tbnode[nbnode];
			/* Supprimer entièrement le syntagme et remplacer par indice	*/
			/* nbnode														*/
			if ((*pc1 == '(') && (*(pop+IDSIZE+2) == ')')){
				/* On a (XXorYY) donc une expression entre parenthèses:		*/
				/* Les () devront disparaître après évaluation:				*/
				*pc1 = '\0';
				pop++;
			}else if (*pc1 == '('){
				/* On a (XXorYYorZZ) donc + d'une expression entre ():		*/
				/* Les () ne devront PAS disparaître après évaluation:		*/
				*(pc1+1) = '\0';
			}else{
				/* On a XXorYY... donc pas de parenthèses:					*/
				*pc1 = '\0';
			}
			sprintf(instruc, "%s%0.2d%s%s", instruc, nbnode, pop+IDSIZE+2, pc2+1);
			/* Renseigner le type d'opération liant les 2 operandes:		*/
			strcpy(tbnode[nbnode]->op, "OR");
			nbnode++;
		}else if ((pop = strstr(syntagme, "AND")) && ((*(pop+3)=='(') || (strchr("0123456789", *(pop+3))))){
			/* Le syntagme est du type (n°ORn°)								*/
			/* Extraire i1 et i2:											*/
			if (syntagme[0] == '(') pc = &syntagme[1]; else pc = syntagme;
			strncpy(tmp, pc, pop-pc);
			tmp[pop-pc] = '\0';
			i1	=	atoi(tmp);
			strncpy(tmp, pop+3,IDSIZE);
			tmp[IDSIZE] = '\0';
			i2	=	atoi(tmp);
			/* Créer un node PERE dont le fils gauche est i1 et fils droit	*/
			/* est i2:														*/
			tbnode[nbnode]			=	(When *)calloc(1, sizeof(When));
			tbnode[nbnode]->filg	=	tbnode[i1];
			tbnode[nbnode]->fild	=	tbnode[i2];
			tbnode[i2]->pere		=	tbnode[nbnode];
			tbnode[i1]->pere		=	tbnode[nbnode];
			/* Supprimer entièrement syntagme et remplacer par indice nbnode*/
			if ((*pc1 == '(') && (*(pop+3+IDSIZE) == ')')){
				*pc1 = '\0';
				pop++;
			}else if (*pc1 == '('){
				/* On a (XXandYYandZZ) donc +d'une expression entre ():		*/
				/* Les () ne devront PAS disparaître après évaluation:		*/
				*(pc1+1) = '\0';
			}else{
				/* On a XXandYY... donc pas de parenthèses:					*/
				*pc1 = '\0';
			}
			sprintf(instruc, "%s%0.2d%s%s", instruc, nbnode, pop+3+IDSIZE, pc2+1);
			/* Renseigner le type d'opération liant les 2 operandes:		*/
			strcpy(tbnode[nbnode]->op, "AND");
			nbnode++;
		}else{
			pc = pb = syntagme;
			i1 = 0;
			while (*pb == '('){
				*pb = '\0';
				pb++;
				i1++;			/* Nombre de '(' supprimées en début.		*/
			}
			j = 0;
			px = pb;
			/* Sauter l'identifiant:										*/
			while ((strchr("01234567890", *pb)) && (*pb!='\0')){
				pb++;
				j++;		/* On compte les digits:						*/
			}
			if (j == IDSIZE){
				/* On a affaire à un identifiant généré de IDSIZE de long	*/
			}else{
				/* générer une erreur:										*/
				DSO_Erreur(
					pGen,
					"Erreur filtre:ID automatique attendu entre les ().\n"
				);
			}
			j = 0;
			i2 = 0;
			/* Remarque: on fait attention à ne pas supprimer + de ')' que	*/
			/* l'on ne supprime de '(', ce qui est normal.					*/
			while ((*pb == ')')&&(i2 < i1)){
				if (j == 0) {
					(*pb)='\0';
					j = 1;
				}
				i2++;
				pb++;
			}
			/* Verifier que c'est un identifiant qui est entre parenthèses	*/
			j	=	atoi(syntagme+1);
			if ((j >= 0) && (j <= nbnode)){
				/* C'est ok:												*/
			}else{
				/* générer une erreur:										*/
				DSO_Erreur(
					pGen,
					"Erreur filtre:ID invalide entre ().\n"
				);
			}
			/* Supprimer physiquement les parenthèses qui sont "de confort"	*/
			/* et ne servent à rien. Par exemple (00), ou encore,			*/
			/* a and (b or c) and (((001) or ((002))): là on a 1 niveau dit	*/
			/* de "confort" qui encadre l'identifiant 001 et on a 2 niveaux	*/
			/* en "trop" qui encadrent l'identifiant 002.					*/
			*pc1 = '\0';
			sprintf(instruc, "%s%s%s", instruc, px, pc2+i1);
		}
		if (strlen(instruc) == 2){
			racine  =       tbnode[nbnode-1];
			break;
		}

		if (nop > 1000) return NULL;
	}
	return racine;
}
/****************************************************************************/
/* 5) UtiSQLLoader()														*/
/* Fonction effectuant un SQLLOader compatible avec celui d'ORACLE:			*/
/* L'avantage est que l'on pourra effectuer des chargements au sein du même	*/
/* exécutable, ce qui simplifiera grandement les programme car cela évitera	*/
/* de mettre les SQLLOAD dans les fichier de commandes .COM.				*/
/* Cela permetttra de n'avoir qu'un exécutable. De plus, si l'on veut faire	*/
/* en sorte de créer de nouvelles fonctionnalités au LOADER cela sera		*/
/* possible contrairement au LOADER ORACLE qui est figé.					*/
/****************************************************************************/
DLLSO	int UtiSQLLoader(DSO_xGen   *pGen, char     *ficctl, char *user, char *passwd,char *base)
{
	FILE	*fctl;
	char	tamp[300], 
			infile[200],
			badfile[200],
			discardfile[200],
			typeload[30];
	char	tablename[MAX_VNAME_LEN],
			reqtypload[200];
	char	nomcol[MAX_VNAME_LEN],
			Sep[10];
	int		pos1;
	char	stpos1[150],
			stpos2[150];
	int		pos2 = 0;
	char	*pc, *pb;
	int		line  = 0,
			step  = 0,
			nbchp = 0,
			j;
	UTI_LECT	*l1 = NULL;
	UTI_LECT	*wi;
	int			Retour = OK;
	int			CodRet[MAXWHEN];
	char		req[800];
	int			nfin;
	FILE		*Dis = NULL,
				*Bad = NULL;
	When		*TreeCond = NULL;
	int			TypPos = NOSEPARATOR, t;

	/* --------------------------------------------------------------------	*/
	DSO_Trace(pGen, 3, "LOADER: fichier CTL:%s\n", ficctl);
	strcpy(infile, "none");
	strcpy(discardfile, "none");
	strcpy(badfile, "none");
	strcpy(typeload, "INSERT");
	strcpy(Sep, "");
	/* Ouverture du fichier de contrôle CTL:								*/
	fctl    =       fopen(ficctl, "r");
	if (!fctl) return KO;
	/* --------------------------------------------------------------------	*/
	/* Boucle de lecture du fichier de contrôle et définition des actions:	*/
	while (fgets(tamp, 299, fctl)){
		if (tamp[strlen(tamp)-1] == '\n') tamp[strlen(tamp)-1] = '\0';
		line++;
		/* Mettre en majuscules:											*/
		Upper(tamp);
		/* Phase 1:     récupérer les infos INFILE BADFILE DISCARDFILE et	*/
		/* REPLACE|TRUNCATE													*/
		if (pc = strstr(tamp, "INFILE")){
			/* récupérer INFILE:											*/
			pc+=strlen("INFILE");
			pc = strchr(pc, '\'');
			pc++;
			if (!pc){
				DSO_Erreur(
					pGen,
					"Erreur CTL line:%d \' manquante\n",
					line
				);
				return KO;
			}
			strcpy(infile, pc);
			pc = strchr(infile, '\'');
			if (!pc){
				DSO_Erreur(
					pGen,
					"Erreur CTL line:%d \' manquante\n",
					line
				);
				return KO;
			}
			*pc	=	'\0';
			/* A ce point on a extrait le INFILE:							*/
			DSO_Trace(pGen, 4, "CTL:Infile%s\n", infile);
		}
		if (pc = strstr(tamp, "BADFILE")){
			/* récupérer BADFILE:											*/
			pc+=strlen("BADFILE");
			pc = strchr(pc, '\'');
			pc++;
			if (!pc){
				DSO_Erreur(
					pGen,
					"Erreur CTL line:%d \' manquante\n",
					line
				);
				return KO;
			}
			strcpy(badfile, pc);
			pc = strchr(badfile, '\'');
			if (!pc){
				DSO_Erreur(
					pGen,
					"Erreur CTL line:%d \' manquante\n",
					line
				);
				return KO;
			}
			*pc     =       '\0';
			/* A ce point on a extrait le BADFILE:							*/
			DSO_Trace(pGen, 4, "CTL:Badfile:%s\n", badfile);
		}
		if (pc = strstr(tamp, "DISCARDFILE")){
			/* récupérer DISCARDFILE:										*/
			pc+=strlen("DISCARDFILE");
			pc = strchr(pc, '\'');
			pc++;
			if (!pc){
				DSO_Erreur(
					pGen,
					"Erreur CTL line:%d \' manquante\n",
					line
				);
				return KO;
			}
			strcpy(discardfile, pc);
			pc = strchr(discardfile, '\'');
			if (!pc){
				DSO_Erreur(
					pGen,
					"Erreur CTL line:%d \' manquante\n",
					line
				);
				return KO;
			}
			*pc	=	'\0';
			/* A ce point on a extrait le DISCARDFILE:						*/
			DSO_Trace(pGen, 4, "CTL:Discardfile:%s\n", discardfile);
		}
		if (pc = strstr(tamp, "REPLACE")){
			/* On note que le type de chargement est REPLACE, ainsi lorsque	*/
			/* on fera le load, on commencera par faire un DELETE			*/
			strcpy(typeload, "REPLACE");
			DSO_Trace(pGen, 4, "CTL:OPTION REPLACE\n");
		}else if (pc = strstr(tamp, "TRUNCATE")){
			/* On note que le type de chargement est REPLACE, ainsi lorsque	*/
			/* on fera le load, on commencera par faire un TRUNCATE			*/
			strcpy(typeload, "TRUNCATE");
			DSO_Trace(pGen, 4, "CTL:OPTION TRUNCATE\n");
		}else if (pc = strstr(tamp, "INSERT")){
			/* On note que le type de chargement est REPLACE, ainsi lorsque	*/
			/* on fera le load, on commencera par faire un TRUNCATE			*/
			strcpy(typeload, "INSERT");
			DSO_Trace(pGen, 4, "CTL:OPTION INSERT\n");
		}else if (pc = strstr(tamp, "APPEND")){
			/* On note que le type de chargement est REPLACE, ainsi lorsque	*/
			/* on fera le load, on commencera par faire un TRUNCATE			*/
			strcpy(typeload, "APPEND");
			DSO_Trace(pGen, 4, "CTL:OPTION APPEND\n");
		}
		if (pc = strstr(tamp, "INTO TABLE")){
			/* récupérer Table Desti:										*/
			pc+=strlen("INTO TABLE");
			while (*pc == ' ') pc++;
			/* Si jamais on est pas en fin de ligne après le nom de la table*/
			/* c'est qu'il y a une clause TERMINATED BY et le nom de table	*/
			/* doit être arrêté avant pour ne pas déborder:					*/
			pb      =       strchr(pc+1, ' ');
			if (pb){
				strncpy(tablename, pc, pb-pc);
				tablename[pb-pc] = '\0';
			}else{
				strcpy(tablename, pc);
			}
			All_Trim(tablename);
			/* A ce point on a extrait le nom de la table de la clause n°i	*/
			/* Il faudra ultérieurement stocker ces i informations tables	*/
			DSO_Trace(pGen, 4, "CTL:Table:%s\n", tablename);
			/* Maintenant, on doit trouver une CLAUSE WHEN, donc on			*/
			/* positionne le step au niveau suivant=1.						*/
			step++;
		}
		/* Après le INTO TABLE, on peut avoir une ligne:					*/
		/* Fields Terminated By "Sep".										*/
		if (pc = strstr(tamp, "FIELDS TERMINATED BY \"")){
			pc	=	strchr(pc, '"');
			if (!pc){
				DSO_Erreur(
					pGen,
					"Erreur CTL line:%d \" attendu\n",
					line
				);
				return KO;
			}
			pb = strchr(pc+1, '"');
			if (!pb){
				DSO_Erreur(
					pGen,
					"Erreur CTL line:%d \" attendu\n",
					line
				);
				return KO;
			}
			*pb = '\0';
			strncpy(Sep, pc+1, pb-pc);
			/* Séparateur pour cette table dans le fichier					*/
			Sep[pb-pc]	=	'\0';
			TypPos		=	CHSEPARATOR;
		}
		if (pc = strstr(tamp, "WHEN")){
			if (step != 1){
				DSO_Erreur(
					pGen,
					"Erreur CTL line:%d WHEN inattendu\n",
					line
				);
				return KO;
			}
			/* Supprimer le WHEN:											*/
			strcpy(tamp, pc + strlen("WHEN"));
			/* Appel fonction d'analyse syntaxique de la chîne de test:		*/
			/* Elle retourne racine de l'arbre syntaxique des conditions.	*/
			DSO_Trace(pGen, 4, "CTL:Analyse de la syntaxe:%s\n", tamp);
			if (! (TreeCond = SyntaxAnalyze(pGen, tamp, line))) return KO;
			step++;
			continue;
		}else if (step == 1){
			/* Si on a pas de WHEN on continue normalement ce n'est pas une	*/
			/* Erreur:														*/
		}
		/* Debut du bloc de définition de la structure du fichier quand WHEN*/
		/* est vérifiée:													*/
		if ((pc = strstr(tamp, "(")) && (step!=3)){
			/* Les étapes colonne POSITION(pos1:pos2) TYPE vont arriver:	*/
			/* On initialise à zéro pos2 qui représente position de fin de	*/
			/* l'élément précédent (car on intercalera éléments fillers si	*/
			/* il y a discontinuité entre champs successifs des déclarations*/
			/* colonne POSITION (pos1:pos2) TYPE).							*/
			/* Remarque: pour l'instant il est OBLIGATOIRE qu'il y ait		*/
			/* continuité des diverses CLAUSES POSITION (il peut y avoir des*/
			/* trous, mais pos2 de la clause précédente doit être < à pos1	*/
			/* de la CLAUSE suivante.										*/
			pos2	=	0;
			step	=	3;
			continue;
		}
		if (step == 3){
			/* recaler pointeur au début d'identificateur de nom de colonne	*/
			pc	=	tamp;
			while (*pc == ' ') pc++;
			if (*pc == ')'){
				DSO_Trace(pGen, 4, "CTL:Fin du bloc de données: création de la requête\n");
				/* Créer la structure de lecture associée au CTL:			*/
				/* A FAIRE:													*/
				/* - PRIMO: le tableau tbt[] devrait suffire à créer la		*/
				/* structure de lecture puisque on copie tous les champs	*/
				/* de tbt[] dans FmLi ?? (donc à priori FmlI inutile!!)		*/
				/* - DEUXIO: à vérifier, mais comme la création d'une		*/
				/* structure de lecture copie le tableau dynamique FmtI		*/
				/* passé en paramêtre d'entrée, il faudrait penser à		*/
				/* faire un free(FmLi) si on continue à l'utiliser.			*/
				/* - 3: lorsque l'on analyse la chaîne du type de donnée	*/
				/* INTEGER, CHAR.., on devrait rechercher le caractère		*/
				/* '"' qui entoure les expression SQL et le stocker.		*/
				/* Ainsi, une fois ICI pour la construction de requête		*/
				/* si il existe une expression SQL on aura par exemple		*/
				/* TO_DATE(:colonne, 'DDMMYYYY'). On peut alors faire		*/
				/* une recherche strstr du nom TypI->Name dans cette		*/
				/* expression et on doit la trouver. On remplacera alors	*/
				/* par TO_DATE(:CLTXX#colonne, 'DDMMYYY') dans la partie	*/
				/* VALUES de la requête, permettant ainsi d'inclure			*/
				/* toutes les expressions SQL.								*/

				/* Penser à créer la structure d'écriture et la requête		*/
				/* configurer la structure de lecture.						*/
				FmLi    =       (UTI_TYPI *)calloc(nbchp, sizeof(UTI_TYPI));

				/* Générer la structure d'écriture n° nbwhen ainsi que la	*/
				/* requête d'INSERT associée:								*/
				sprintf(req, "INSERT INTO %s(", tablename);

				/* Copier les infos dans FmtI								*/
				for (j = 0; j < nbchp; j++){
					FmLi[j].Name	=	tbt[j].Name;
					FmLi[j].Sep		=	tbt[j].Sep;
					FmLi[j].Lng		=	tbt[j].Lng;
					FmLi[j].Type	=	tbt[j].Type;
					/* On ne tient pas compte des fillers ajoutés dans les	*/
					/* requêtes d'insertion.								*/
					if (!strstr(FmLi[j].Name, "filler")){
						strcat(req, FmLi[j].Name);
						if (j < nbchp - 1){
							strcat(req, ",");
						}else strcat(req, ") VALUES(");
					}
				}
				/* A la sortie de la boucle, on a composé une partie de la	*/
				/* requete: "INSERT INTO table(col1,col2..) VALUES("		*/
				/* il ne nous reste plus qu'à ajouter des :FicDatCTL#col1,..*/
				sprintf(stpos2, "CTL%0.2d", nbwhen);
				for (j = 0; j < nbchp; j++){
					if (!strstr(FmLi[j].Name, "filler")){
						/* Recherche d'une éventuelle expresion SQL:		*/
						pc	=	NULL;
						if (tbt[j].SQLExpr){
							pc	=	strstr(tbt[j].SQLExpr, tbt[j].Name);
						}
						if (pc){
							pb	=	pc + strlen(tbt[j].Name);
							strncpy(stpos1, tbt[j].SQLExpr, pc - tbt[j].SQLExpr);
							stpos1[pc - tbt[j].SQLExpr]	=	'\0';
							strcat(stpos1, stpos2);
							strcat(stpos1, "#");
							strcat(stpos1, tbt[j].Name);
							strcat(stpos1, pb);
							strcat(req, stpos1);
						}else{
							strcat(req, ":");
							strcat(req, stpos2);
							strcat(req, "#");
							strcat(req, FmLi[j].Name);
						}
						if (j < nbchp - 1) strcat(req, ","); else strcat(req, ")");
					}
				}
				/* Création de la structure de lecture fichier (format de	*/
				/* lecture dans HEADER).									*/
				/* On ne crée la structure de lecture qu'une fois.			*/
				/* Par contre le renseignement de LsWh doiit être fait		*/
				/* pour chaque structure d'écriture (clause INTO WHEN)		*/
				/* Creation de la structure de LECTURE:						*/
				if (TreeCond){
					TreeCond->Sep		=	FmLi[0].Sep;
					TreeCond->TypPos	=	TypPos;
				}
				/* Création de la structure de lecture fichier:				*/
				Retour = UtiLectCreateFic(
					&l1,
					"",		/* On laisse Repertoire à ""  car il est ds nom	*/
					infile,
					pGen,
					(short)nbchp,
					FmLi,
					1,
					stpos2, 0, 0
				);
				if (Retour!=OK) return(KO);
				if (!strcmp(typeload, "TRUNCATE")){
					sprintf(reqtypload, "TRUNCATE TABLE %s REUSE STORAGE", tablename);
				}else if (!strcmp(typeload, "INSERT")){
					sprintf(reqtypload, "SELECT COUNT(*) FROM %s", tablename);
				}else if (!strcmp(typeload, "REPLACE")){
					sprintf(reqtypload, "DELETE FROM %s", tablename);
				}
				Retour = UtiExeRequ(
					pGen,
					user, passwd, base,
					reqtypload
				);
				if (!strcmp(typeload, "INSERT")){
					/* Verifier que nombre de lignes est bien zéro sinon KO:*/
				}
				if (Retour != OK) return KO;
				/* Pour SQLLoader, on positionne à WARNON, ce qui fait que	*/
				/* si il n'y a pas assez de place dans le champ déclaré dans*/
				/* ma clause POSITION(x:y), pour y mettre champ du fichier	*/
				/* , on le tronque. Cela arrive si on a mis un séparateur	*/
				/* \n pour le dernier champ et qu'il y a une ligne + longue	*/
				/* en effet, si on met un séparateur NULL pour dernier champ*/
				/* on ne prendra que longueur exacte de clause POSITION et	*/
				/* le champ sera tronqué quelque soit option WARNERR/WARNON	*/
				/* Cependant, si on met NULL comme séparateur de fin et que	*/
				/* les lignes d'un même type sont de longueur variable,		*/
				/* dans le cas ou le champ du fichier ne rempli pas toute la*/
				/* longueur du champ POSITION(x:y), on rique d'avoir le \n	*/
				/* au bout du champ à moins de le suppimer explicitement	*/
				/* (ce qui est encore peut être le mieux.					*/
				/* dans ce cas, on laisse WARNERR, mais on supprime les \n	*/
				/* en bout des champs lus après lecture et on met NULL et	*/
				/* non \n comme séparateur terminal.						*/
				/* l1->LWarnErr          =       WARNON;					*/
				
				/* Creation de la structure d'ECRITURE:						*/
				sprintf(stpos2, "RqWri%0.2d", nbwhen);
				Retour = UtiWriteCreateFAuto(
					user, passwd, base,
					&wi, pGen,
					req,
					stpos2
				);
				if (Retour!=OK) return(KO);
				DSO_Trace(pGen, 4, "CTL:Le MODE est: CANCEL_LINE\n");
				wi->MODE	=	EXIT_ON_ERROR;
				wi->MODE	=	CANCEL_LINE;
				if (!Bad){
					Bad		=	fopen(badfile, "w");
					if (!Bad) return KO;
					l1->Bad	=	Bad;
				}
				if (!Dis){
					Dis		=	fopen(discardfile, "w");
					if (!Dis) return KO;
					l1->Dis	=	Dis;
				}
				wi->Bad	=	Bad;
				wi->Dis	=	Dis;
				/* On positionne le pointeur de WHEN sur l'& d'une fonction	*/
				/* afin qu'à la lecture on fasse la différence entre une	*/
				/* lecture multi-formats CTL et une lecture traditionnelle	*/
				/* de fichiers.												*/
				l1->WHEN	=	StdWhen;
				wi->WHEN	=	StdWhen;
				/* Etablir les liens entre sources Lecture/Ecriture:		*/
				wi->CTLLink		=	l1;
				l1->CTLLink		=	wi;
				l1->TreeCond	=	TreeCond;
				nbchp			=	0;	/* Nombre champs RàZ.				*/
				/* On vient de finir une ) de description de structure:		*/
				nbwhen++;				/* Structure INTO WHEN suivante:	*/
				/* ràz step													*/
				step	=	0;
				/* RàZ du séparateur pour table suivante:					*/
				strcpy(Sep, "");
				TypPos	=	NOSEPARATOR;
			}else{
				pb	=	strchr(pc, ' ');
				/* On est recalé après nom de la colonne sur début de ligne	*/
				if (!pb){
					DSO_Erreur(
						pGen,
						"Erreur CTL line:%d\n",
						line
					);
					return KO;
				}
				*pb = '\0';
				/* Nom du champ FmtI (idem nom de colonne pour les Loader)	*/
				strcpy(nomcol, pc);
				All_Trim(nomcol);
				/* Recherche de la position de début et de fin:				*/
				pc	=	strstr(pb+1, "POSITION");
				if (!pc){
					DSO_Erreur(
						pGen,
						"Erreur CTL line:%d identificateur POSITION attendu\n",
						line
					);
					return KO;
				}
				pc	=	strchr(pc, '(');
				if (!pc){
					DSO_Erreur(
						pGen,
						"Erreur CTL line:%d ( attendu\n",
						line
					);
					return KO;
				}
				if (!strlen(Sep)){
					pb	=	strchr(pc, ':');
					if (!pb){
						DSO_Erreur(
							pGen,
							"Erreur CTL line:%d : attendu\n",
							line
						);
						return KO;
					}
					/* Entre les '(' et les ':', on la 1ère position:		*/
					/* Si c'est le 1er élément de la structure, on crée un	*/
					/* genre de champ filler de début (un UTI_TYPI allant	*/
					/* jusqu'avant la 1ere position:						*/
				}else{
					/* On a un séparateur donc Une seule position:			*/
					pb	=	strchr(pc, ')');
					if (!pb){
						DSO_Erreur(
							pGen,
							"Erreur CTL line:%d ) attendu\n",
							line
						);
						return KO;
					}
				}
				*pb		=	'\0';
				strcpy(stpos1, pc+1);
				pos1	=	atoi(stpos1);
				if (!strlen(Sep)){
					if (pos1 > pos2+1){
						/* Si il y a un trou entre le pos2 précédent et le	*/
						/* pos1 courant, on génère un nom de filler (pour	*/
						/* l'instant, on se sert de stpos2 comme chaîne a	*/
						/* la place d'une chaîne dédiée).					*/
						sprintf(stpos2, "filler%0.2d", nbchp);
						/* On crée le champ de début (enfin intercallaire):	*/
						/* Remarque: pour l'instant les champs qui sont		*/
						/* dans la clause WHEN(...) doivent être ordonnés	*/
						/* càd que les position doivent être croissantes.	*/
						tbt[nbchp].Lng	=	pos1 - (pos2 + 1);
						tbt[nbchp].Name	=	(char *)malloc(strlen(stpos2)+1);
						strcpy(tbt[nbchp].Name, stpos2);
						tbt[nbchp].Sep	=	NULL;
						tbt[nbchp].Type	=	ORA_STR;
						nbchp++;
					}
					/* Recupérer la position 2 (la véritable cette fois-ci,	*/
					/* càd celle du champ courrant et non précédent:		*/
					pc	=	pb + 1;
					pb	=	strchr(pc, ')');
					if (!pb){
						DSO_Erreur(
							pGen,
							"Erreur CTL line:%d ) attendu\n",
							line
						);
						return KO;
					}
					*pb		=	'\0';
					strcpy(stpos2, pc);
					pos2	=	atoi(stpos2);
					DSO_Trace(pGen, 5, "CTL:Colonne:%s position:%d->%d\n", nomcol, pos1, pos2);
					tbt[nbchp].Lng	=	pos2 - pos1 + 1;
					tbt[nbchp].Name	=	(char *)malloc(strlen(nomcol)+1);
					strcpy(tbt[nbchp].Name, nomcol);
					tbt[nbchp].Sep	=	NULL;
				}else{
					/* Spérateur: créer autant de fillers que nécéssaire	*/
					/* entre pos1 et la position précédente:				*/
					if (pos1 > pos2 + 1){
						for (t = pos2 + 1; t < pos1; t++){
							/* Créer un filler n° t:						*/
							sprintf(stpos2, "filler%0.2d", nbchp);
							/* Comme ce sont des champs avec séparateurs,	*/
							/* on doit dimensionner ceux ci suffisament		*/
							/* grands, puisque l'on ne connait pas leur		*/
							/* taille réelle, pour être sûr de ne pas avoir	*/
							/* de WARNING ou ERREUR "la valeur est trop		*/
							/* grande pour le champ".						*/
							/* !!!!!! changer ensuite le 200 par #define !!!*/
							tbt[nbchp].Lng	=	200;
							tbt[nbchp].Name	=	(char *)malloc(strlen(stpos2)+1);
							strcpy(tbt[nbchp].Name, stpos2);
							tbt[nbchp].Sep	=	(char *)malloc(strlen(Sep)+1);
							strcpy(tbt[nbchp].Sep, Sep);
							tbt[nbchp].Type	=	ORA_STR;
							nbchp++;
						}
					}
					/* Sauvgarder position du champ précédent:				*/
					pos2 = pos1;
					/* VRAI champ:											*/
					/* remplacer le 200 par #define arbitrairement GRAND !!!*/
					tbt[nbchp].Lng	=	200;
					tbt[nbchp].Name	=	(char *)malloc(strlen(nomcol)+1);
					strcpy(tbt[nbchp].Name, nomcol);
					tbt[nbchp].Sep	=	(char *)malloc(strlen(Sep)+1);
					strcpy(tbt[nbchp].Sep, Sep);
				}
				pc = pb+1;
				/* Recherche du type de données:							*/
				if (strstr(pc, "INTEGER")){
					tbt[nbchp].Type	=	ORA_INT;
				}else if (strstr(pc, "CHAR")){
					tbt[nbchp].Type	=	ORA_STR;
				}else if (strstr(pc, "NUMBER")){
					tbt[nbchp].Type	=	ORA_FLO;
				}else{
					DSO_Erreur(
						pGen,
						"Erreur CTL line:%d type inconnu\n",
						line
					);
					return KO;
				}
				/* Recherche de l'expression SQL entre "":					*/
				tbt[nbchp].SQLExpr	=	NULL;
				pc					=	strchr(pc, '"');
				if (pc){
					/* Il doit y avoir une expression SQL:					*/
					pb	=	strchr(pc+1, '"');
					if (!pb){
						DSO_Erreur(
							pGen,
							"Erreur CTL line:%d \" manquante\n",
							line
						);
						return KO;
					}
					*pb	=	'\0';
					tbt[nbchp].SQLExpr	=	(char *)malloc(pb-pc);
					strncpy(tbt[nbchp].SQLExpr, pc+1, pb-pc);
					tbt[nbchp].SQLExpr[pb-pc] = '\0';
					DSO_Trace(pGen, 5, "CTL:SQL EXPR:%s\n", tbt[nbchp].SQLExpr);
				}
				nbchp++;
			}
		}
	}
	fclose(fctl);
	/* -------------------------------------------------------------------- */
	/* SEQUENCE de lecture ECRITURE (Loader):								*/
	/* Attention la séquence i = 0 à 2*nbwhen ne fonctionne que si on a		*/
	/* uniquement le LOADER en train de travailler. Améliorer cela!			*/
	/* -------------------------------------------------------------------- */
	memset(CodRet, 0, sizeof(CodRet));
	DSO_Trace(pGen, 4, "CTL:Chargement des données...\n");
	while (1){
		nfin = 0;
		for (j = 0; j < 2*nbwhen; j ++){
			if (pGen->TbLect[j]->TypeLecture == FICHI){
				if (CodRet[j] != FIN){
					nfin++;
					CodRet[j] = pGen->TbLect[j]->FetchOrRead(pGen->TbLect[j]);
				}
				if ((CodRet[j] == KO) ||
					(UtiWrite(pGen->TbLect[j]->CTLLink, -1, CodRet[j]) == KO)){
					/* le nfin, pour forcer la sortie de la boucle principale*/
					nfin = 0;
					Retour = KO;
					break;
				}
			}
		}
		if (nfin == 0){
			/* On est arrivé en fin de toutes les sources=>Fini				*/
			break;
		}
	}
	/* -------------------------------------------------------------------- */
	/* Libération de la mémoire temporaire:									*/
	/* Mais à vérifier car il me semble que l'on peut avoir plusieurs		*/
	/* structures de lecture et d'écriture. Donc à recontrôler.				*/
	/* -------------------------------------------------------------------- */
	free(FmLi);
	FmLi = NULL;
	for (j = 0; j < nbchp; j++){
		if (tbt[j].Name){
			free(tbt[j].Name);
			tbt[j].Name = NULL;
		}
		if (tbt[j].Sep){
			free(tbt[j].Sep);
			tbt[j].Sep = NULL;
		}
		if (tbt[j].SQLExpr){
			free(tbt[j].SQLExpr);
			tbt[j].SQLExpr = NULL;
		}
	}
	/* Ajout du 15/08/2003: on doit procéder à la destruction des	*/
	/* structures de lecture écriture utilisées pour effectuer un	*/
	/* commit.. RELEASE, car sinon, on ne sera plus à même de créer	*/
	/* de nouveaux curseurs après cela.								*/
	for (j = 0; j < 2*nbwhen; j ++){
		if (UtiLectDelete(pGen->TbLect[j]) == KO) Retour = KO;
	}
	/* Fermeture des fichiers:												*/
	fclose(Bad);
	fclose(Dis);
	DSO_Trace(pGen, 3, "CTL:Fin du LOADER\n");
	return Retour;
}

#ifndef WIN32
/****************************************************************************/
/* 6) stricmp()																*/
/* Fonction inconnue en environnement VAX !!								*/
/* d'où le #ifndef WIN2.														*/
/****************************************************************************/
int stricmp(char *st1, char *st2)
{
	char    *p1 = st1, *p2 = st2;
	while ((*p1) && (*p2)) {
		if (toupper(*p1) > toupper(*p2)) return 1;
		if (toupper(*p1) < toupper(*p2)) return -1;
		p1++;
		p2++;
	};
	/* Si on arrive ici, soit st1==st2, soit st1> st2 si p1!='\0'*/
	if (*p1) return 1;
	if (*p2) return -1;
	return 0;
}
#endif
/****************************************************************************/
/* 7) InList()																*/
/* Recherche d'une chaîne dans une liste de pseudo-structures.				*/
/* la chaîne de comparaison est le 1er élément de la pseudo structure (n°0)	*/
/* - Retourne 1 si trouvé, et 0 si absent.									*/
/****************************************************************************/
short InList(UTI_LST *lst, char *str)
{
	UTI_CEL *ci     =       lst->first;
	char    **data;
	
	while (ci){
		data    =       (char **)ci->data;
		if (!stricmp(data[0], str)) return 1;
		ci = ci->next;
	}
	return 0;
}
/****************************************************************************/
/* 8) StrFindO()															*/
/* Recherche paramètrable d'éléments dans une liste.						*/
/****************************************************************************/
DLLSO	UTI_CEL *StrFindO(UTI_TYPI *l, int unused, UTI_LST *lst, ...)
{
	UTI_CEL	*ci, *CelRet = NULL;
	char	*strname;
	char	**data;
	va_list	Marker;
	char	*stri;
	
	va_start (Marker, lst);
	va_end   (Marker);
	
	strname =       (char *)l;
	ci      =       lst->cur;
	while (ci){
		data	=	(char **)ci->data;
		stri	=	(char *)data[unused];
		if (!stricmp( strname, stri)){
			/* Ok on a trouvé:		*/
			CelRet	=	ci;
			break;
		}
		ci	=	ci->next;
	}
	return CelRet;
}
/****************************************************************************/
/* 9) UTI_UpdEndTask()														*/
/* Suivi des traitements:													*/
/* Cette fonction ne dépile pas la tâche "taskname", mais se contente de	*/
/* mettre à jour la ligne pour la table "nom_objet" dans la table OBJ_TRT.	*/
/* On se sert des informations numériques nupd, nins, ndel, pour mettre à	*/
/* jour la ligne insérée en début de tâche dans la table OBJ_TR pour cette	*/
/* table.																	*/
/* Au programmeur, une fois sont programme fini, d'aller chercher les		*/
/* compteurs dans les différentes structures de Lecture/Ecriture (curseurs)	*/
/* pour passer en entrée de la présente fonction les informations numériques*/
/* nbins, nbdel... Quant à l'heure de fin de traitement elle est renseignée	*/
/* automatiquement avec sysdate.											*/
/****************************************************************************/
DLLSO	int UTI_UpdEndTask(DSO_xGen *pGen, long nlignes, int typreq, char *nomtable)
{
	UTI_CEL		*celi;
	UTI_LST		*lstask = (UTI_LST *)pGen->LsTasks;
	char		req[STBIG];
	UTI_TASK	*tsk;
	int			strc = pGen->traceon;
	
	/* On fait expès de mettre trceon au niveau 1=non détaillé, afin de ne	*/
	/* pas avoir trop de détail sur les requêtes de suivi des traitements.	*/
	pGen->traceon		=	1;

	if (!lstask) return KO;

	pGen->LsTasks->cur	=	pGen->LsTasks->first;
	if (celi = (*lstask->find)((void *)pGen->NomModule, 0, lstask)){
		if (pGen->LstNmSuivTrt){
			pGen->LstNmSuivTrt->cur	=	pGen->LstNmSuivTrt->first;
		}
		if ( !pGen->LstNmSuivTrt ||
			 !StrFindO((void *)pGen->NomModule, 2, pGen->LstNmSuivTrt)){
			/* Pas de table de suivi de traitement mais pas une erreur		*/
			/* pour autant, le suivi n'étant pas obligatoire.				*/
			pGen->traceon	=	strc;
			return OK;
		}
		/* Rechercher si "taskname" fait bien partie des modules suivis et	*/
		/* donc présent dans la liste des modules chargés en début de		*/
		/* programme:														*/
		/* Update de la ligne de traitement, pour ce "module", cette date,	*/
		/* cette table...													*/
		tsk	=	(UTI_TASK *)celi->data;
		/* Calculer l'ellapsed time:										*/
		time(&tsk->EndTime);
		tsk->ellapsed	=	difftime(tsk->EndTime, tsk->BeginTime);
		strcpy(tsk->DateFin, SysGetDateTime());
		
		if (typreq != 0){
			/* Ce n'est pas un fichier mais bien une table sur laquelle on  */
			/* met à jour les informations:									*/
			switch (typreq){
				case INSERT:
					sprintf(req,
						"UPDATE OBJ_TRT SET \
							date_extraction=TO_DATE('%s', 'DD-MM-RRRR:HH24.MI'), \
							dat_fin=SYSDATE,nb_lignes_insert=nb_lignes_insert+%d,\
							codret=%d,ellapsed=%6.1lf WHERE UPPER(nom_objet)=UPPER('%s') \
							AND type_objet='TABLE' and TO_CHAR(date_extraction,'DD-MM-RRRR:HH24.MI')='%s' \
							AND UPPER(module)=UPPER('%s') AND typ_trt='PRO*C'",
						pGen->DatTrt, nlignes, pGen->codret, tsk->ellapsed,
						nomtable, pGen->DatTrt, pGen->NomModule
					);
					break;
				case DELETD:
					sprintf(req,
						"UPDATE OBJ_TRT SET \
							date_extraction=TO_DATE('%s', 'DD-MM-RRRR:HH24.MI'), \
							dat_fin=SYSDATE,nb_lignes_delete=nb_lignes_delete+%d,\
							codret=%d,ellapsed=%6.1lf WHERE UPPER(nom_objet)=UPPER('%s') \
							AND type_objet='TABLE' and TO_CHAR(date_extraction,'DD-MM-RRRR:HH24.MI')='%s' \
							AND UPPER(module)=UPPER('%s') AND typ_trt='PRO*C'",
						pGen->DatTrt, nlignes, pGen->codret, tsk->ellapsed,
						nomtable, pGen->DatTrt, pGen->NomModule
					);
					break;
				case UPDATE:
					sprintf(req,
						"UPDATE OBJ_TRT SET \
							date_extraction=TO_DATE('%s', 'DD-MM-RRRR:HH24.MI'), \
							dat_fin=SYSDATE,nb_lignes_update=nb_lignes_update+%d,\
							codret=%d,ellapsed=%6.1lf WHERE UPPER(nom_objet)=UPPER('%s') \
							AND type_objet='TABLE' and TO_CHAR(date_extraction,'DD-MM-RRRR:HH24.MI')='%s' \
							AND UPPER(module)=UPPER('%s') AND typ_trt='PRO*C'",
						pGen->DatTrt, nlignes, pGen->codret, tsk->ellapsed,
						nomtable, pGen->DatTrt, pGen->NomModule
					);
					break;
				case SELECT:
					sprintf(req,
						"UPDATE OBJ_TRT SET \
							date_extraction=TO_DATE('%s', 'DD-MM-RRRR:HH24.MI'), \
							dat_fin=SYSDATE,nb_lignes_lues=nb_lignes_lues+%d,\
							codret=%d,ellapsed=%6.1lf WHERE UPPER(nom_objet)=UPPER('%s') \
							AND type_objet='TABLE' and TO_CHAR(date_extraction,'DD-MM-RRRR:HH24.MI')='%s' \
							AND UPPER(module)=UPPER('%s') AND typ_trt='PRO*C'",
						pGen->DatTrt, nlignes, pGen->codret, tsk->ellapsed,
						nomtable, pGen->DatTrt, pGen->NomModule
					);
					break;
				default:
					/* Normalement UPDATE est le dernier appelé par FinApp  */
					sprintf(req,
						"UPDATE OBJ_TRT SET \
							date_extraction=TO_DATE('%s', 'DD-MM-RRRR:HH24.MI'), \
							dat_fin=SYSDATE,\
							codret=%d,ellapsed=%6.1lf WHERE \
							TO_CHAR(date_extraction,'DD-MM-RRRR:HH24.MI')='%s' \
							AND UPPER(module)=UPPER('%s') AND typ_trt='PRO*C'",
						pGen->DatTrt, pGen->codret, tsk->ellapsed, pGen->DatTrt,
						pGen->NomModule
					);
					break;
			}
		}else{
			/* C'est un fichier:											*/
			sprintf(req,
				"UPDATE OBJ_TRT SET \
					date_extraction=TO_DATE('%s', 'DD-MM-RRRR:HH24.MI'), \
					dat_fin=SYSDATE,nb_lignes_lues=nb_lignes_lues+%d,\
					codret=%d,ellapsed=%6.1lf WHERE UPPER(nom_objet)=UPPER('%s') \
					AND type_objet='FICHI'  AND TO_CHAR(date_extraction,'DD-MM-RRRR:HH24.MI')='%s' \
					AND UPPER(module)=UPPER('%s') AND typ_trt='PRO*C'",
				pGen->DatTrt, nlignes, pGen->codret, tsk->ellapsed,
				nomtable, pGen->DatTrt, pGen->NomModule
			);
		}
		if (!nomtable || stricmp(nomtable, "OBJ_TRT")){
			if (UtiExeRequ(
					pGen,
					pGen->MainUname,
					pGen->MainPassw,
					pGen->MainInsta, req) == KO){

				pGen->traceon	=	strc;
				return KO;
			}
		}else{
			/* Ne pas mettre à jour le suivi pour la table de suivi car		*/
			/* sinon on tourne en rond!!									*/
			pGen->traceon	=	strc;
			return OK;
		}
		pGen->traceon	=	strc;
		return OK;
	}else{
		/* On restitue le niveau de trace initial utilisateur en fin de		*/
		/* fonction partout où il y a des return.							*/
		pGen->traceon	=	strc;
		return OK;
	}
}
/****************************************************************************/
/* 10) UTI_EndTaskName()													*/
/*																			*/
/* DESEMPILAGE d'une sous-tâche pour le suivi applicatif et les temps de	*/
/* traitement.																*/
/* Cette fonctionalité n'est pas utilisée à fond pour l'instant. Il est en	*/
/* effet possible de découper un programme en arborescence de tâches et sous*/
/* tâches pour pouvoir suivre individuelement les temps d'exécution.		*/
/****************************************************************************/
DLLSO	int UTI_EndTaskName(DSO_xGen *pGen, char *taskname)
{
	UTI_CEL *celi;
	UTI_LST *lstask = (UTI_LST *)pGen->LsTasks;
	
	pGen->LsTasks->cur	=	pGen->LsTasks->first;
	if (celi = (*lstask->find)((void *)taskname, 0, lstask)){
		/* UTI_EndTaskAddr(pGen, (UTI_TASK *)celi->data);					*/
		/* pas la peine car le DelOne va appeller EndTaskAddr				*/
		/* Détruire le maillon, car si on ferme la tâche et que l'on écrit	*/
		/* les infos dans la LOG de façon volontaire et forcée, il ne faut	*/
		/* que cela soit fait une 2nde fois lorsque l'application sera		*/
		/* fermée par FinApp. En effet, FinApp va détruire la liste LsTasks	*/
		/* ce qui aura pour effet d'appeller UTI_EndTask pour tous les elts	*/
		/* encore présents dans la liste.									*/
		DelOne (lstask, celi, NULL);
		return OK;
	}else return KO;
}
/****************************************************************************/
/* 11) UTI_EndTaskAddr()													*/
/* DESEMPILAGE d'une sous-tâche pour le suivi applicatif et les temps de	*/
/* traitement. L'accès se fait en connaissant l'addresse de la tâche passée	*/
/* en paramêtre UTI_TASK *taski.											*/
/****************************************************************************/
DLLSO	int UTI_EndTaskAddr(DSO_xGen *pGen, UTI_TASK *taski)
{
	char	tabul[50];
	
	memset(tabul, '\t', taski->niveau);
	tabul[taski->niveau]	=	'\0';
	/* Calculer l'ellapsed time:											*/
	time(&taski->EndTime);
	taski->ellapsed	=	difftime(taski->EndTime, taski->BeginTime);
	strcpy(taski->DateFin, SysGetDateTime());
	if (taski->codret == OK) strcpy(taski->status, "OK"); else strcpy(taski->status, "KO");
	
	/* Ecriture des informations de fin de tâche dans le fichier de LOG:	*/
	fprintf(
		stdout,
		"%sFin de tache:%s\n%s\tLevel:%d\n%s\tHeure:%s\n%s\tEllapsed:%lf\n%s\t%s\n",
		tabul, taski->TaskName,
		tabul, taski->niveau,
		tabul, taski->DateFin,
		tabul, taski->ellapsed,
		tabul, taski->status
	);
	return OK;
}
/****************************************************************************/
/* 12) UTI_BeginTask().														*/
/* EMPILAGE d'une sous-tâche pour le suivi applicatif et les temps de		*/
/* traitement.																*/
/****************************************************************************/
DLLSO	int UTI_BeginTask(DSO_xGen *pGen, char *taskname, int level)
{
	UTI_TASK	*tsk;
	UTI_CEL		*newcel;
	char		tabul[50];
	char		req[600];
	
	memset(tabul, '\t', level);
	tabul[level]    =       '\0';
	
	/* Ajout de la tâche "Racine" de niveau "Applicatif":					*/
	if (!(tsk = (UTI_TASK *)calloc(1, sizeof(UTI_TASK)))) return KO;
	strcpy(tsk->TaskName, taskname);
	time(&tsk->BeginTime);
	/* Le calcul du temps de fin EndTime devra être fait dans la routine	*/
	/* standarde de sortie d'application par laquelle on doit toujours		*/
	/* sortir:																*/
	tsk->niveau		=	level;

	/* A supprimer car calloc donc déjà initiaalisé à NULL					*/
	tsk->ellapsed	=	0;
	strcpy(tsk->DateDebut, SysGetDateTime());
	strcpy(tsk->DateFin, "Undef...");
	strcpy(tsk->status, "Executing...");
	/* A supprimer car calloc donc déjà initiaalisé à NULL, ce qui signifie	*/
	/* que 'tsk->codret' vaut zéro, or zéro vaut OK							*/
	tsk->codret		=	OK;
	/* Ajout de la cellule:													*/
	newcel = AppendCelS( tsk, pGen->LsTasks);
	/* Ecriture des informations de début de tâche dans le fichier de LOG:	*/
	fprintf(
		stdout,
		"%sDebut de tache:%s\n%s\tLevel:%d\n%s\tHeure:%s\n%s\t%s\n",
		tabul,
		tsk->TaskName,
		tabul,
		tsk->niveau,
		tabul,
		tsk->DateDebut,
		tabul,
		tsk->status
	);
	
	if (pGen->LstNmSuivTrt){
		pGen->LstNmSuivTrt->cur = pGen->LstNmSuivTrt->first;
	}
	/* Insertion des Infos de début de tâche dans le référentiel de suivi	*/
	/* si les tables de suivi sont bien présentes:							*/
	if ( pGen->LstNmSuivTrt &&
		 (StrFindO((void *)taskname, 2, pGen->LstNmSuivTrt))){
		/* Tout d'abord: Effacer les lignes du module de traitement si il a	*/
		/* déjà été traité à la même date. Par exemple si l'on relance une	*/
		/* 2nde fois le trt car il y a eu une erreur:						*/
		/* REMARQUE: on ne permet le delete que SI le code retour était en	*/
		/* erreur en effet, si un module a une date donnée s'est bien fini	*/
		/* on a aucune raison de le relancer.								*/
		/* Si par ailleur, le code retour est NULL, c'est que le module est	*/
		/* en cours de traitement. Là aussi il ne faut rien effacer.		*/
		/* DONC:															*/
		/* - Si on lance une seconde fois un traitement alors qu'il est ok	*/
		/*   on ne fait pas le delete et du coup, l'INSERT suivant plante!	*/
		/*   Dans ce cas, on sort du programme sans traitment				*/
		/* - Si on lance un module alors qu'il est en cours de traitement,	*/
		/*   son code retour est à NULL et l'insert plante!					*/
		/*   Dans ce cas on sort aussi du programme sans traitement.		*/
		/* Ceci devrait convenir aux programmes lancé une seule fois à une	*/
		/* date donnée (par exemple COMPTR, CLIGUI, ENCOURS ...)			*/
		/* Pour les programmes qui peuvent être lancés plusieurs fois le	*/
		/* même jour comme les quotidiennes:								*/
		/* initialement la date de traitement est la date du jour (sans les	*/
		/* minutes et secondes), ce qui fait que tant que la quotidienne	*/
		/* n'est pas terminée, un nouvelle quotidienne de même type sera	*/
		/* bloquée. Par contre, il est indispensable dans ce cas, qu'à la	*/
		/* fin de la quotidienne, lorsque l'on fait l'UPDATE du code retour	*/
		/* on mette à jour également la date de traitement, mais avec		*/
		/* la date et l'heure exacte récupérée dans le fichier de la		*/
		/* quotidienne et non le jour courrant, afin que la ligne du trt	*/
		/* que l'on vient de finir ne soit pas détruite par le démarrage du	*/
		/* programme suivant (2nd passage des Achats par exemple).			*/
		sprintf(
			req,
			"DELETE OBJ_TRT WHERE UPPER(module)=UPPER('%s') AND type_objet in ('TABLE','FICHI') AND \
			date_extraction=TO_DATE('%s','DD-MM-RRRR:HH24.MI') AND NVL(codret, 1)!=0",
			taskname, pGen->DatTrt
		);
		/* Execution de la requête:											*/
		if (UtiExeRequ(
				pGen,
				pGen->MainUname, pGen->MainPassw, pGen->MainInsta,
				req) == KO){
			return KO;
		}
		/* Début de traitement=> insérer autant de lignes dans le suivi de	*/
		/* traitement, qu'il y a de tables affectées par le "module".		*/
		/* MAIS uniquement si l'on a réussi à lister la table des Modules	*/
		/* DSOTRT:															*/
		sprintf(
			req,
			"INSERT INTO OBJ_TRT(module, typ_trt, nom_objet, type_objet,\
				date_extraction, nb_lignes_update, nb_lignes_insert,\
				nb_lignes_delete, nb_lignes_lues,\
				dat_debut,dat_fin,codret,ellapsed, description) \
				SELECT module,typ_trt,nom_objet,type_objet,\
				TO_DATE('%s','DD-MM-RRRR:HH24.MI'),\
				0, 0, 0, 0, SYSDATE, NULL, NULL, NULL,\
				DECODE(type_objet, 'FICHI', '%s', NULL) FROM DSOTRT \
				WHERE UPPER(module)=UPPER('%s') AND type_objet in ('TABLE','FICHI')",
			pGen->DatTrt, pGen->libelle, taskname
		);
		/* Execution de la requête:											*/
		if (UtiExeRequ(
				pGen,
				pGen->MainUname,
				pGen->MainPassw,
				pGen->MainInsta,
				req) == KO){

                        DSO_Trace(
							pGen, 1,
							"Module:%s Periode:%s déjà traité et Ok, ou bien non terminé\n",
							taskname, pGen->DatTrt
						);
                        return KO;
		}
	}
	return OK;
}
/****************************************************************************/
/* 13) DSO_Usage()															*/
/* Affichage sur stdout du format d'utilisation de l'executable, lorsque le	*/
/* format d'appel à la librairie n'est pas conforme.						*/
/****************************************************************************/
DLLSO	void DSO_Usage(char **argv, char *stropt)
{
	fprintf(stdout, "USAGE de %s:\n", argv[0]);
	fprintf(stdout, "(%s)\n", stropt);
	return;
}
/****************************************************************************/
/* 14) UTI_LoadDSOTRT()														*/
/* Chargement de la LISTE des tables de USER_TABLES, donc appartenant à		*/
/* l'utilisateur "principal" (celui qui lance la connexion du programme).	*/
/* Tables dédiées au suivi de traitement.									*/
/****************************************************************************/
DLLSO	int UTI_LoadDSOTRT(DSO_xGen   *pGen)
{
	UTI_LECT	*l1, *l2;
	UTI_CEL		*findcel;
	/* Chargement des noms de tables de suivi pour contrôler qu'elles       */
	/* existent.                                                                                                            */
	l1 = LoadTable(
		pGen,
		&pGen->LstTBSuivTrt,
		pGen->MainUname, pGen->MainPassw, pGen->MainInsta,
		"SELECT table_name, USER from user_tables WHERE \
			table_name in('OBJET_ORACLE', 'OBJET_REF', 'OBJ_TRT', 'DSOTRT')",
		"USER_TABLES"
	);
	if (!l1) return KO;
	
	pGen->LstTBSuivTrt->cur = pGen->LstTBSuivTrt->first;
	if (findcel =
			StdFindO(
				l1->FmtI, l1->NfmtI, pGen->LstTBSuivTrt,
				"TABLE_NAME", "DSOTRT", NULL)
		){
		/* La table DSOTRT existe bien pour le USER principal: on peut		*/
		/* la renseigner sur les débuts et fin de traitements:				*/
		/* et surtout, on peut charger la liste des modules DSO:			*/
		/* Liste des données de la table DSOTRT si existe, et possédant		*/
		/* la liste des noms de modules DSO.								*/
		l2 = LoadTable(
			pGen,
			&pGen->LstNmSuivTrt,
			pGen->MainUname, pGen->MainPassw, pGen->MainInsta,
			"SELECT * from DSOTRT ORDER BY MODULE",
			"DSOTRT"
		);
		if (!l2) return KO;
		UtiLectDelete(l2);
	}
	UtiLectDelete(l1);
	/* Si DSOTRT n'existe pas on a LstNmSuivTrt=NULL						*/
	return OK;
}
/****************************************************************************/
/* 15) DSO_GetDateTrt()														*/
/* Récupération de la date des traitements c'est à dire le 01 du mois prec.	*/
/****************************************************************************/
DLLSO	int DSO_GetDateTrt(DSO_xGen *pGen)
{
	UTI_LECT	*l1;	/* Objets de lecture    */
	int			Retour;
	char		req[STBIG];
	UTI_CEL		*findcel;
	MODULE		*module;
	
	if (GetParm(pGen, "date")){
		/* La date existe déjà au niveau de la ligne de commande:			*/
		strcpy(pGen->DatTrt, GetParm(pGen, "date"));
		return OK;
	}
	/* On regarde la périodicité du traitement pour voir comment			*/
	/* gérer la date:														*/
	if (!pGen->LstNmSuivTrt){
		return OK;
	}else{
		pGen->LstNmSuivTrt->cur = pGen->LstNmSuivTrt->first;
	}
	if (findcel = StrFindO((void *)pGen->NomModule, 2, pGen->LstNmSuivTrt)){
		module	=	(MODULE *)findcel->data;
		if (!stricmp(module->periodicite, "QUO")){
			/* On prend par défaut la date sysdate complète du jour			*/
			/* comme DatTrt:												*/
			strcpy(
				req,
				"SELECT TO_CHAR(sysdate, 'DD-MM-RRRR:HH24.MI') dattrt FROM DUAL"
			);
		}else if (!stricmp(module->periodicite, "MEN")){
			/* On prend comme date de traitement le 1er jour du mois		*/
			/* précédent comme date de traitement							*/
			strcpy(
				req,
				"SELECT TO_CHAR(datvalor, 'DD-MM-RRRR:HH24.MI') dattrt FROM \
				corres WHERE nomcorre='ENCOUR'"
			);
		}
		Retour =
			UtiLectCreateFAuto(
				pGen->MainUname, pGen->MainPassw, pGen->MainInsta,
				&l1, pGen, req, "RDATE"
			);
		if (Retour != OK) return KO;
		while ((Retour = l1->FetchOrRead(l1)) == OK){
			strcpy(pGen->DatTrt, (char *)(l1->Data[l1->Curline][0]));
		};
		UtiLectDelete(l1);
	}else{
		/* On peut très bien avoir un module de traitement sans date		*/
		Retour = OK;
	}
	return Retour;
}
/****************************************************************************/
/* 16) GetParm().															*/
/* Recupération d'un paramètre défini dans la liste des paramètres de la	*/
/* ligne de commande. Renvoie NULL si non trouvé, et la valeur du param		*/
/* correspondante si passé sur la commande.									*/
/****************************************************************************/
DLLSO	char *GetParm(DSO_xGen *pGen, char *nmopt)
{
	UTI_CEL *celi;
	char    **dat;
	
	pGen->lsparm->cur = pGen->lsparm->first;
	if (celi = StrFindO((void *)nmopt, 0, pGen->lsparm)){
		dat = (char **)celi->data;
		return ((char *)dat[1]);
	}else{
		return NULL;
	}
}
/****************************************************************************/
/* 17) AddParm().															*/
/* Ajout d'un paramètre à la liste des paramètre accessibles au cours de	*/
/* l'exécution de la librairie. Le paramètre peut soit être ajouté de façon */
/* explicite par le programme (paramètre interne), soit récupéré puis ajouté*/
/* car figurant sur la ligne de commande.									*/
/****************************************************************************/
DLLSO	short AddParm(DSO_xGen *pGen, char *nmopt, char *valopt)
{
	char    **couple;
	
	couple = (char **)calloc(2, sizeof(char *));
	couple[0] = (char *)malloc(strlen(nmopt)+1);
	strcpy(couple[0], nmopt);
	couple[1] = (char *)malloc(strlen(valopt)+1);
	strcpy(couple[1], valopt);
	/* Ajout du maillon:													*/
	AppendCelS((void *)couple, pGen->lsparm);
	return OK;
}
/****************************************************************************/
/* 18) Waiting().															*/
/* Cette fonction boucle et attend pendant 'nbhours' heures.				*/
/****************************************************************************/
DLLSO	int Waiting(char *nbhours)
{
	time_t	BegTime;
	time_t	EndTime;
	double	ellapsed = 0;
	double	flhours;
	
	flhours =       60*60*atof(nbhours);
	time(&BegTime);
	while (1){
		time(&EndTime);
		ellapsed	=	difftime(EndTime, BegTime);
		if (ellapsed >= flhours){
			break;
		}
	}
	return OK;
}
/****************************************************************************/
/* 19) CompareDate().														*/
/* Compare les 2 chaînes de dates et renvoie:								*/
/* - LAUNCH si date1 < date2 (heure courrante < heure paramètre)			*/
/* - WAITIN si date1 > date2 (heure courrante < heure paramètre)			*/
/****************************************************************************/
DLLSO	int CompareDate(char * date1, char * date2)
{
	if (stricmp(date1, date2) < 0){
		return LAUNCH;
	}else{
		return WAITIN;
	}
}
/****************************************************************************/
/* Ecrire les couples nomparm/valparm dans la LOG:							*/
/****************************************************************************/
int		ListParms(DSO_xGen *pGen)
{
	char	**couple;
	UTI_CEL *celi;
	
	celi = pGen->lsparm->cur = pGen->lsparm->first;

	while (celi){
		couple = (char **)celi->data;
		fprintf(pGen->log, "\t\tNomparm:%s\tValparm:%s\n", couple[0], couple[1]);
		celi = celi->next;
	}
	return OK;
}
/****************************************************************************/
/* 21) RGFilterFILE().														*/
/* Fonction de création d'un FILTRE de niveau "FICHIER" (avant la mise en	*/
/* structure des champs lus, comme pour les LOADER par exemple).			*/
/*																			*/
/* En entrée, on passe:														*/
/* - la structure de lecture sur laquelle l'ARBRE de conditions va être créé*/
/* - une suite de n structures d'écritures pour lesquelles la fonction de	*/
/*   filtre sera active.													*/
/* - L'expression syntaxique du test à effectuer.							*/
/* - L'adresse de la fonction de Callback qui sera appellée. Celle-ci pourra*/
/*   rejetter la ligne et donc ne pas l'écrire si les conditions ne sont	*/
/*   pas vérifiées, MAIS aussi, par exemple écrire des messages dans la LOG.*/
/*																			*/
/* C'est typiquement les filtres utilisés pour ne pas tenir compte des codes*/
/* d'entête, de fin, ou pour filtrer certains codes enregistrements.		*/
/****************************************************************************/
DLLSO	short RGFilterFILE(char *expr, UTI_PFCTRG pfct, UTI_LECT *l, short nw, UTI_LECT *w1, ...)
{
	va_list		Marker;
	char		instruc[400];
	UTI_LECT	*wi;
	short		n = 1;
	DSO_xGen	*pGen = l->pGen;
	
	strcpy(instruc, expr);
	l->TreeCond = SyntaxAnalyze(pGen, instruc, 0);
	if (!l->TreeCond) return KO;
	
	/* Etablir les liens entre sources Lecture/Ecriture:					*/
	/* ecriture deuxième partie du message									*/
	va_start (Marker, w1);
	wi	=	w1;
	while (1){
		wi->WHEN	=	pfct;
		wi->CTLLink	=	l;
		wi			=	va_arg(Marker, UTI_LECT *);
		n++;
		if (n > nw) break;
		if (!wi) return KO;
	}
	va_end(Marker);
	return OK;
}
/****************************************************************************/
/* 22) RGFilterLINE().														*/
/* FILTRE de niveau LIGNE d'écriture (INSERT, UPDATE...).					*/
/* L'expression logique si elle est vrai n'exclue pas la ligne. Dans le cas	*/
/* contraire la ligne ne sera pas insérée (updatee). L'expression peut faire*/
/* internevir nominément plusieurs variables de diférentes srcs de lecture.	*/
/* La règle d'exclusion peut être affectée simultanéement à plusieurs srcs	*/
/* d'écriture.																*/
/* Rem: on ne cite pas de fonction de CALLBACK renvoyant YES ou NO selon que*/
/* la ligne doit ou non être retenu, car la fonction sera standarde (on ne	*/
/* permet pas pour l'instant de faire des traitements particuliers en		*/
/* rejettant la ligne). Mais ultérieurement on le permettra par exemple pour*/
/* Rajouter des compteurs utilisateur. On aura alors un callback par défaut */
/* qui se contenatera de rejetter ou d'accepter la ligne. Et si l'utilisateu*/
/* surcharge le callback, il pourra y rajouter des traitements perso.		*/
/*																			*/
/* De plus, contrairement aux "filtres sur lignes de fichiers" utilisés dans*/
/* les LOADER, ou pour exclure certaines lignes lors de chargements synchro	*/
/* ou non de fichiers: ici on aura pas de source de lecture "source" car	*/
/* dans l'expression logique on peut avoir des test concernant plusieurs src*/
/* de lecture. On ne pourra pas dire qu'il y a particulièrerment 1 source.	*/
/*																			*/
/* Rem: attention à la libération des arbres Syntaxiques des différentes	*/
/* structures d'écritures, car plusieurs structures peuvent partager le même*/
/* arbre syntaxique. Donc à la destruction de la structure de lecture, il	*/
/* faudra aller voir dans les autres pour voir si elles pointent sur l'arbre*/
/* que l'on vient de détruire et si c'est le cas le remettre à NULL pour ne	*/
/* pas tenter de détruire 2 fois de suite le même.							*/
/*																			*/
/* Evolution du 13/12/2003													*/
/* Nouvelle syntaxe autorisée dans la chaîne de filtre dans le cadre de		*/
/* la fonction RGFilterLINE():												*/
/* "AVLFIND(LST_Guicht(banque,guichet)=<<SELECT * FROM guichet>>,			*/
/*    RENC1#banque, RENC1#guichet )"										*/
/*																			*/
/* Cela correspond de façon plus générique à:								*/
/* Recherche_Dans_AVL(nom_avl(Défintion_Clé_AVL)=							*/
/*     <<Requête_Remplissage_AVL>>, Clé_Source_à_Chercher)					*/
/*																			*/
/* Ceci permet à l'analyseur syntaxique, qui ne "précompile" qu'une fois	*/
/* l'expression syntaxique comme un arbre syntaxique, de savoir qu'il		*/
/* doit charger un Index ou dictionnaire dit aussi AVL une seule fois à		*/
/* l'analyse.																*/
/* Ensuite, les colonnes entre parenthèses, après le nom ou identifiant		*/
/* de l'AVL, permettent de définir la clé de l'index (on peut même			*/
/* inclure une option DESC pour que le classement soit descendant pour 1	*/
/* ou pluisieurs colonnes). Enfin, l'index peut être initilaisé à l'aide	*/
/* de la requête de chargement comprise entre les symboles "<<" (début		*/
/* de texte de la requête) et ">>" (fin du texte de la requête.				*/
/*																			*/
/* Pour terminer, on spécifie une liste de champs, qui sont des champs		*/
/* formattés comme d'habitude à savoir: "source#nom_chp_col".				*/
/* Où source rerpésente l'ID de source en entréee (requête, fichier ou		*/
/* autre source de lecture participant à la synchro, ou à la rupture...		*/
/* Cette source de lecture possède toujours une définition de format		*/
/* interne qui permet d'identifier les noms de colonnes ou de champs		*/
/* pour les fichiers, par leur nom. Ainsi comptr#guichet viendra servir	*/
/* de valeur de recherche.													*/
/* Bien entendu le système assure l'intégrité des données bufferisées et	*/
/* la recherche de la clé est automatique pour chaque ligne.;				*/
/* Du coup, on peut très bien rejetter des lignes si elles n'on pas leur	*/
/* équivalent en foreign key, sans pour autant patir des problèmes de		*/
/* performances d'un foreign key activée.									*/
/*																			*/
/* Enfin, si l'on veut effectuer une actiuon quelqconque en cas de rejet	*/
/* de la ligne, il suffit de spécifier l'adresse d'une fonction, qui		*/
/* par exemple peut mettre ç jour une table ORACLE pour les lignes			*/
/* filtrées ou bien encore écrire dans un fichier es llignes rejettées		*/
/* et pourquoi pas le motif du rejet.										*/
/* Si l'on veut charge l'arbre AVL du filtre par un fichier et non une		*/
/* table, il suffira d'utiliser la syntaxe:									*/
/* AVLFIND(LST_Guicht, "c:\\msdev\\projects\\procdvpt2\\fic_guicht.dat",	*/
/* à savoir remplacer l'ID de l'AVL par le nom du fichier dans lequel		*/
/* aller puiser. Par contre cette fonctionalité reste à tester !!!!			*/
/****************************************************************************/
DLLSO	short RGFilterLINE(char *name, char *expr, int type, UTI_PFCTRG callback, short nw, UTI_LECT *w1, ...)
{
	va_list		Marker;
	char		instruc[STBIG];
	UTI_LECT	*wi;
	short		n = 1;
	DSO_xGen	*pGen;
	struct wh	*TreeCond;
	UTI_FILTER	*newfil;
	
	if (w1){
		pGen = w1->pGen;
	}else{
		pGen = NULL;
		return KO;
	}
	strcpy(instruc, expr);
	/* -------------------------------------------------------------------- */
	/* Compilation de la chaîne de l'objet:									*/
	/* -------------------------------------------------------------------- */
	TreeCond = SyntaxAnalyze(pGen, instruc, 0);
	if (!TreeCond) return KO;

	/* -------------------------------------------------------------------- */
	/* Message en fonction du type d'objet FILTRE ou REGLE.					*/
	/* -------------------------------------------------------------------- */
	switch (type){
		case FILT:
			DSO_Trace(pGen, 2,"La condition:%s filtrera les structures:\n", expr);
		break;
		case RGCB:
			DSO_Trace(pGen, 2,"La condition:%s déclenchera de la règle %s:\n", expr, name);
		break;
		default:
		break;
	}
	/* -------------------------------------------------------------------- */
	/* Création du RG/FILTRE correspondant:									*/
	/* -------------------------------------------------------------------- */
	newfil	=	(UTI_FILTER *)calloc(1, sizeof(UTI_FILTER));
	strcpy(newfil->instruc, expr);
	/* -------------------------------------------------------------------- */
	/* Génération d'un ID:													*/
	/* -------------------------------------------------------------------- */
	if (w1){
		sprintf(newfil->Id, "FLT_%s%0.3ld", w1->ReqName, w1->nfilters);
	}else{
		sprintf(newfil->Id, "FLT_%s", name);
	}
	sprintf(newfil->Name, "%s", name);
	newfil->Filtre		=	TreeCond;
	newfil->pFctFiltre	=	callback;
	newfil->type		=	type;
	/* -------------------------------------------------------------------- */
	/* Etablir les liens entre sources Lecture/Ecriture demandées en entrée	*/
	/* ecriture deuxième partie du message									*/
	/* -------------------------------------------------------------------- */
	va_start (Marker, w1);
	wi	=	w1;
	while (nw){
		DSO_Trace(pGen, 3," -->:%s\n", wi->ReqName);
		wi->Filtres[wi->nfilters++] = newfil;
		wi	=	va_arg(Marker, UTI_LECT *);
		n++;
		if (n > nw) break;
		if (!wi) return KO;
	}
	va_end(Marker);
	return OK;
}
/****************************************************************************/
DLLSO	UTI_FILTER *RGTreeLINE(char *name, char *expr, UTI_LECT *l1)
{
	char		instruc[STBIG];
	DSO_xGen	*pGen;
	struct wh	*TreeCond;
	UTI_FILTER	*newfil;
	
	if (l1){
		pGen = l1->pGen;
	}else{
		pGen = NULL;
		return NULL;
	}
	strcpy(instruc, expr);

	/* Compilation de l'arbre conditionnel:									*/
	TreeCond = SyntaxAnalyze(pGen, instruc, 0);
	if (!TreeCond) return NULL;

	newfil	=	(UTI_FILTER *)calloc(1, sizeof(UTI_FILTER));
	strcpy(newfil->instruc, expr);

	if (l1){
		sprintf(newfil->Id, "FLT_%s%0.3ld", l1->ReqName, l1->nfilters);
	}else{
		sprintf(newfil->Id, "FLT_%s", name);
	}
	sprintf(newfil->Name, "%s", name);

	/* ----------------------------------------------------------------------*/
	DSO_Trace(pGen, 2,"La condition: Name=%s Id=%s\n", name, newfil->Id);
	DSO_Trace(pGen, 2,"============\n");
	DSO_Trace(pGen, 2, "%s\n", expr);
	DSO_Trace(pGen, 2, "=>filtrera la structure:%s\n\n", l1->ReqName);
	/* ----------------------------------------------------------------------*/


	newfil->Filtre  =       TreeCond;
	newfil->pFctFiltre = NULL;

	return newfil;
}
/****************************************************************************/
/* 23) StdWhen().															*/
/* Exemple de CALLBACK de WHEN CLAUSE, filtre de niveau "caractère" par		*/
/* défaut.																	*/
/* Ultérieurement ce sera à l'utilisateur de faire pointer sur sa fonction	*/
/* si l'on doit filtrer des lignes au lieu de tout charger.					*/
/* La présente version de CallBack est celle par défaut qui ne fait rien en	*/
/* dehors de voir si un filtre est en position et si oui, si sa condition	*/
/* est vérifiée ou non.														*/
/****************************************************************************/
DLLSO	int StdWhen(UTI_LECT *to, int evnS, long j)
{
	/* Si on a pas de racine d'expression logique de test					*/
	/* on doit toujours retenir la ligne:									*/
	if (!to->CTLLink->TreeCond){
		return YES;
	}
	/* SQLLoader:                           */
	if (to->CTLLink->TreeCond->verified == 0){
		return NO;
	}
	return  YES;
}
/****************************************************************************/
/* 24) TailHead().															*/
/* CallBack de filtrage de lignes au niveau fichier (FilterFile) et			*/
/* Spécifique au filtrages des lignes de fin des fichier DSO, pour lesquels	*/
/* on a un code '99' au début et où il faut écrire les informations			*/
/* contenues sur la ligne de fin dans le fichier LOG.						*/
/*																			*/
/* Cette version appelle le Callback standard.								*/
/* MAIS en plus, lorsque la condition n'est pas vérifiée, c'est à dire que	*/
/* la ligne doit être filtrée (code '99'), la fonction écrit simplement de	*/
/* façon formattée dans la LOG, les infos de la ligne de fin de fichier.	*/
/* On a entre autre, la date et l'heure où le fichier a été généré par le	*/
/* traitement amont, ainsi que le nombre de lignes du fichier.				*/
/****************************************************************************/
DLLSO	int TailHead(UTI_LECT *to, int evnS)
{
	int		Retour;
	char	nber04[7+1];
	char	datrre[8+1];
	char	hetrre[4+1];
	char	*pc;
	char	tampon[STBIG];
	
	/* CallBack de base:													*/
	Retour = StdWhen(to, evnS, 0);
	if (Retour == NO){
		strcpy(tampon, to->CTLLink->tampon);
		/* Ecrire selon le Code de la ligne rejetté (ligne de fin)			*/
		if (strncmp(tampon, "99", 2) == 0){
			/* Dernière ligne:												*/
			pc = tampon + 2;
			strncpy(nber04, pc, 7);
			nber04[7] = '\0';
			pc+=7;
			strncpy(datrre, pc, 8);
			datrre[8] = '\0';
			pc+=8;
			strncpy(hetrre, pc, 4);
			hetrre[4] = '\0';
			DSO_Trace(
				to->pGen,
				1,
				"Fichier:%s records; Date:%s.Heure:%s\n",
				nber04, datrre, hetrre
			);
		}
		Retour = NO;
	}
	if (evnS >= 0) Retour = YES;
	return  Retour;
}
/****************************************************************************/
/* 25) EvalLINE().															*/
/* CALLBACK commun de niveau ligne. Pour l'instant on rejette si au - 1		*/
/* condition est fausses.													*/
/* Remarque: contrairement à la fonction suivante, on réévalue la condition.*/
/****************************************************************************/
int EvalLINE(UTI_LECT *to, int evnS)
{
	short		i;
	UTI_FILTER	*filteri;
	int			Retour;

	/* Parcour de la liste des filtres définis sur la structure d'echange	*/
	for (i = 0; i < to->nfilters; i++){
		filteri =       (UTI_FILTER *)(to->Filtres[i]);
		if ((filteri) && (filteri->type == FILT)){
			if (filteri->Filtre){
				/* Filtre de type 1: arbre "compilé" de conditions définies	*/
				/* par une chaîne "expression" passée à la fonction			*/
				/* RGFilterLINE.											*/
				/* Evaluation de la condition sur une ou plusieurs			*/
				/* pseudo-struct de diverses sources de lecture, la compil	*/
				/* étant déjà faite. Ensuite c'est à l'écriture que l'on	*/
				/* filtrera effectivement ou non en testant le résultat de	*/
				/* l'évaluation.											*/
				if (!ConditionTree(to->pGen, "chaine sans importance ici", filteri->Filtre, evnS)){
					Retour = NO;
					/* Si l'utilisateur a défini en + un callback personnel,*/
					/* on l'appelle ET  c'est ce dernier qui l'emporte en	*/
					/* terme de décision SI il faut filtrer ou NON.			*/
					if (filteri->pFctFiltre){
						Retour = (*filteri->pFctFiltre)(to, evnS, 0);
					}
					if (Retour == NO){
						/* Si après CallBack utilisateur on a toujours NO	*/
						/* on filtre tout de même.							*/
						filteri->filtered++;
					}
					/* Si le callback de filtre se contente de faire un		*/
					/* return NO, ce la ne change rien si il retourne YES et*/
					/* qu'il écrit par exemple une anomalie, c'est possible	*/
					return Retour;
				}
			}else if (filteri->pFctFiltre){
				/* Filtre de type 2: ce n'est pas un arbre de conditions sur*/
				/* les champs, mais un CallBack défini par le programmeur et*/
				/* passé à la fonction FilterLINE.							*/
				if ((*filteri->pFctFiltre)(to, evnS, 0) == NO){
					/* compteur de filtre: nombre de lignes filtrées.		*/
					filteri->filtered++;
					return NO;
				}
			}
		}
	}
	return YES;	/* toutes les conditions associées sont vérifiée			*/
}
/****************************************************************************/
/* Fonction appelée systématiquement parcourrant les Règles de gestions		*/
/* Il ne s'agit pas ICI de fonction de filtres mais simplement de couples	*/
/* CONDITION/TRAITEMENT (Trigger logiciel /Callback)						*/
/****************************************************************************/
int RgLINE(UTI_LECT *to, short evnS)
{
	short		i;
	UTI_FILTER	*filteri;
	int			Retour;
	/* -------------------------------------------------------------------- */
	/* Parcour de la liste des filtres définis sur la structure d'echange	*/
	/* -------------------------------------------------------------------- */
	for (i = 0; i < to->nfilters; i++){
		filteri =       (UTI_FILTER *)(to->Filtres[i]);
		if (filteri){
			if ((filteri->Filtre) && (filteri->type == RGCB)){
				/* -------------------------------------------------------- */
				/* Filtre de type 1: arbre "compilé" de conditions définies	*/
				/* par une chaîne "expression" passée à la fonction			*/
				/* RGFilterLINE.											*/
				/* Evaluation de la condition sur une ou plusieurs			*/
				/* pseudo-struct de diverses sources de lecture, la compil	*/
				/* étant déjà faite.										*/
				/* ON ne s'intéresse quj'au objets CONDITION/TRT de type	*/
				/* RGCB (action=callback et non filtre).					*/
				/* -------------------------------------------------------- */
				Retour = YES;
				if (Retour = ConditionTree(
					to->pGen,
					"chaine sans importance ici",
					filteri->Filtre, evnS)){

					if (filteri->pFctFiltre){
						Retour = (*filteri->pFctFiltre)(to, evnS, 0);
					}
				}
				/*if (Retour == YES) return Retour;*/
			}
		}
	}
	return YES;	/* toutes les conditions associées sont vérifiée			*/
}
/****************************************************************************/
/* 26) TestLINE().															*/
/* Idem, mais on a déjà passé EvalLINE, donc savoir si la condition est		*/
/* vraie ou fausse n'implique pas de re parcourir l'arbre Syntaxique.		*/
/* Dans ce cas son champ Verifed reste à sa dèrnière valeur d'évaluation par*/
/* ConditionTree(...) qui évalue l'arbre.									*/
/*																			*/
/* Mais du coup, on a pas besoin d'incrémenter le compteur de lignes		*/
/* filtres, puisque c'est fait dans EVAL.									*/
/* On pourrait donc se demander pourquoi cette fonction en + de EvalLINE.	*/
/* C'est simplement que TestLINE est appelé ailleurs mais dans le même cycle*/
/* de lecture (voir ruptures) et que donc cette version evite de recalculer	*/
/* les conditions d'une même ligne.											*/
/*																			*/
/* REMARQUE: pour être homogène avec EVALLine(), il faut aussi tenir compte */
/* des calbacks utilisateurs en tout cas il FAUT se poser la question ????	*/
/****************************************************************************/
short TestLINE(UTI_LECT *to, int evnS)
{
	int		i;
	UTI_FILTER	*filteri;
	for (i = 0; i < to->nfilters; i++){
		filteri	=	(UTI_FILTER *)(to->Filtres[i]);
		/* ---------------------------------------------------------------- */
		/* ICI on ne s'interesse qu'au objet couples CONDITIONS/TRT			*/
		/* de type FILTRE et non callback de trt.							*/
		/* Le résultat est alors une ligne retenue ou non retenue (filtrée)	*/
		/* ---------------------------------------------------------------- */
		if ((filteri) && (filteri->Filtre) && (filteri->type == FILT)){
			if (!filteri->Filtre->verified){
				/* filteri->filtered++; déjà fait ?? non ?! DONC */
				filteri->filtered++;
				return NO;
			}
		}
	}
	return YES;	/* toutes les conditions associées sont vérifiée			*/
}
/****************************************************************************/
/* 27) SetRGestion().														*/
/* Affecte une règle de gestion au champ/colonne dont le nom correspond		*/
/* L'affectation peut être directement effectuée à l'initialisation de le	*/
/* HEADER ou bien ultérieurement par la présente.							*/
/****************************************************************************/
DLLSO	int SetRGestion(UTI_LECT *l, char *col, UTI_PFCTRG fct)
{
	short		i;
	UTI_TYPI	*fmi;
	/* -------------------------------------------------------------------- */
	/* 1: Recherche:du champ qui a le nom voulu:							*/
	for (i = 0; i < l->Nchp; i++){
		fmi     =       &l->FmtI[i];
		if (!strcmp(fmi->Name, col)){
			/* ok=> affecter le ptr fonction et return:                     */
			if (!fct){
				/* -------------------------------------------------------- */
				/* Si on passe par la présente fonction c'est pour spécifier*/
				/* une adresse de règle, donc si elle est NULLE c'est une	*/
				/* Erreur.													*/
				/* -------------------------------------------------------- */
				DSO_Erreur(l->pGen, "Erreur règle de gestion NULLE !\n");
				return KO;
			}
			fmi->Convert    =       fct;
			return OK;
		}
	}
	return KO;
}
/****************************************************************************/
/* 28) FindStrRW().															*/
/* Retrouve une structure de Lecture/Ecriture (requête) par son nom.		*/
/****************************************************************************/
DLLSO	UTI_LECT * FindStrRW(DSO_xGen *pGen, char *Nom)
{
	int		i;
	for (i = 0; i < pGen->nlect; i++){
		if (!strcmp(pGen->TbLect[i]->ReqName, Nom)){
			/* Ok trouvé:           */
			return pGen->TbLect[i];
		}
	}
	return NULL;
}
/****************************************************************************/
/* 29) GenWHENClause().														*/
/* Effectue la Lecture et le décodage du fichier de WHEN CLAUSE:			*/
/* Cette fonctionalité n'est pour l'instant pas utilisée.					*/
/****************************************************************************/
DLLSO	int GenWHENClause(DSO_xGen *pGen, char *whenfic)
{
	FILE		*Wf;
	char		tampon[300], *pc, *pc2, NomW[20], SqlOrder[100];
	UTI_LECT	*l;
	
	Wf	=	(FILE *)fopen(whenfic, "r");
	if (Wf){
		while (fgets(tampon, 299, Wf)){
			/* Traiter la ligne du fichier:									*/
			/* Pour l'instant on a 2 mots réservés:							*/
			/* SQL=NomReqW=SQLstmt											*/
			/* WHEN:Condition:StructEcriture|NULL							*/
			All_Trim(tampon);
			if (!strncmp(tampon, "SQL", 5)){
				/* On a une clause SQL= =>extraire l'action					*/
				/* a effectuer:												*/
				pc	=	strchr(tampon, '=');
				if (!pc){
					/*Stt_Erreur*/
					fclose(Wf);
					return KO;
				}else{
					pc++;
					/* pc pointe alors sur le début du nom de la requête	*/
					/* d'écriture, ce qui suit doit être le nom d'une des	*/
					/* requêtes d'écriture, car il faut savoir sur quelle	*/
					/* connexion il faudra exécuter le SQLstmt.				*/
					pc2=strchr(pc, '=');
					if (!pc2){
						/*Stt_Erreur*/
						fclose(Wf);
						return KO;
					}else{
						(*pc2)='\0';
						/* Extraire le nom de la requête d'écriture:		*/
						strcpy(NomW, pc);
						/* Extraire l'ordre SQL:							*/
						pc2++;
						strcpy(SqlOrder, pc2);
						pc	=	strchr(SqlOrder, '\n');
						if (pc){
							*pc = '\0';
						}else{
							fclose(Wf);
							return KO;
						}
						l	=	FindStrRW(pGen, NomW);
						if (!l){
							/* La structure d'écriture n'existe pas:		*/
							fclose(Wf);
							return KO;
						}
					}
				}
			}
		}
	}else{
		return KO;
	}
	fclose(Wf);
	return OK;
}
/****************************************************************************/
/* 30) CopyDatToBind().														*/
/* Copie des données des "binds variables" de la ligne "source", dans le	*/
/* tampon d'écriture.														*/
/* Retourne YES si la donnée doit être loadée et NO sinon.					*/
/****************************************************************************/
DLLSO	int CopyDatToBind(UTI_LECT *to, int evnS)
{
	DSO_xGen	*pGen	=	to->pGen;
	SCur		*curto	=	pGen->Curs[to->cnx];
	SCur		*curfrom;
	UTI_LECT	*from;
	void		*dati;
	short		i;
	
	/* Si on veut pouvoir mettre un filtre comme pour les LOADER,			*/
	/* càd une clause WHEN qui détermine le chargement ou non de la			*/
	/* ligne correspondante, il suffit d'appeler un pointeur de             */
	/* fonction qui testera la clause WHEN. si on doit garder la			*/
	/* ligne, on renverra VRAI et  FAUX sinon.								*/
	/* ICI, il s'agit d'un filtre de niveau fichier. En effet, dans lecture	*/
	/* ReadLine, si la condition au niveau "caractère" n'était pas vérifiée	*/
	/* on a même pas rempli la pseudo-structure. Mais alors, il faut aussi	*/
	/* qu'on le sache ICI au niveau de l'écriture, afin de de ne pas prendre*/
	/* en compte une donnée précédement lue et déjà prise en compte.		*/
	/* Donc le filtre de niveau fichier agit en 2 temps:					*/
	/* - ReadLine filtre et saute la ligne sans la décomposer, après avoir	*/
	/*   évalué que la condition caractère était fausse.					*/
	/* - ICI même, on teste à nouveau si la condition évaluée est vrai ou	*/
	/*   fausse pour savoir si la donnée présente dans le tampon est à		*/
	/*   prendre ou non en compte.											*/
	if ( (*to->WHEN) && ((*to->WHEN)(to, evnS, 0) == NO)) return NO;
	
	/* FILTREs de niveau LIGNE:												*/
	/* Ici c'est différent: les pseudo-structures sont lues et retenues car	*/
	/* "bonnes" du point de vue "caractères" et source en entrée, Mais on	*/
	/* évalue des conditions sur "champs" qui ont été posées par			*/
	/* l'utilisateur, pour savoir si l'on doit ou non écrire les données	*/
	/* ==> 2 façons de poser des conditions sont possibles et amènent à un	*/
	/*     traitement dans EvalLINE:										*/
	/* - Soit l'untilisateur/programmeur a posé un filtre par la méthode	*/
	/*   "RGFilterLINE" et il a donc tapé le texte plus ou moins complexe		*/
	/*   d'une condition incluant des références aux données en cours		*/
	/*   de lecture, des constantes, ainsi que des opérateurs relationnels	*/
	/*   comme '>' '<', '=' ect ...											*/
	/*   La condition si elle est évaluée à VRAI retient la ligne, tandis	*/
	/*   que dans le cas contraire si elle résulte en un FAUX, est filtrée.	*/
	/*   L'objet Filtre, incrémente alors sont compteur de lignes filtrées	*/
	/*   ce qui permettra au rapport d'exécution puis éventuellement au		*/
	/*   suivi des traitements, d'en faire mention.							*/
	/* - Soit l'utilisateur a posé une règle de contrôle "utilisateur", en	*/
	/*   appelant la fonction "FilerLINE" au lieu de "RGFilterLINE" et alors*/
	/*   il donne l'adresse d'une fonction de CallBack qu'il écrit lui même	*/
	/*   et qui peut alors effectuer tous les contrôles désirés si complexes*/
	/*   soient-ils. Mais dans ce dernier ca, cela exige une meilleure		*/
	/*   connaissance de la LIBRAIRIE, ou bien de recopier des exemples		*/
	/*   fournis et de les modifier ce qui nécessite au moins une bonne		*/
	/*   connaissance du C, contrairement aux autres types d'action de la	*/
	/*   LIB.																*/
	/*																		*/
	/* Les données filtrées sont bien évidment celles en cours d'écriture	*/
	/* dans la présente fonction, ce qui singifie que si l'on a affaire à	*/
	/* une rupture et synchro, on se servira des SDat[evnS] plutôt que des	*/
	/* Data[curline], puisque ce sont eux qui sont en cours d'écriture.		*/
	/* Malgré tout cela soulève parfois des problèmes annexes, car, en effet*/
	/* lors de la première lecture d'une source à Rupture, il n'y a pas de	*/
	/* SDat qui est à NULL, puisque il faut attendre la seconde lecture,	*/
	/* pour que cette dernière soit renseignée. Du coup, si l'on vient à	*/
	/* écrire des filtres mettant en oeuvre à la fois des sources de lecture*/
	/* sans rupture et avec, on est susceptibles d'appeler le filtre avec	*/
	/* des données SDat à NULL. Dans ce cas, il ne faut pas que le filtre	*/
	/* soit posé en filtre d'une structure d'écriture simple, mais, sur une	*/
	/* structure d'écriture avec rupture.									*/
	if (EvalLINE(to, evnS) == NO){
		return NO;
	}
	
	/* Ajouter la ligne Curline de from dans to sans écrire:				*/
	/* On ajoute tous les champs											*/
	for (i = 0; i < to->NfmtO; i++){
		from	=	pGen->TbLect[to->FmtO[i].poslect];
		/* Adresse de la donnée BindVar source:								*/
		if (evnS >= 0){
			/* La donnée à copier est SDat et non la ligne courante			*/
			/* c'est la même bind, mais pas la même addresse.				*/
			if (from->SDat){
				/* La source est bine de celles avec ruptures car sinon pas	*/
				/* de SDat.													*/
				dati	=	from->SDat[evnS][to->FmtO[i].posO];
			}else{
				/* ATTENTION: il faudra réfléchir si ICI, il ne serait pas	*/
				/* plus approprié de générer une ERREUR. En effet, si on	*/
				/* a evnS MAIS pas de SDat, c'est un peu bizzare et cela	*/
				/* peut simplement signifier une erreur de programmation	*/
				/* du Library USER.											*/
				/* !!!!!!!!!!!!!!!!!!!!!!									*/

				/* Dans le cas contraire, pas de rupture, donc on prend		*/
				/* le champ simple qui devrait quand même être synchro.		*/
				dati	=	from->Data[from->Curline][to->FmtO[i].posO];
			}
		}else{
			/* On copiera bien depuis la ligne courrante:					*/
			dati	=	from->Data[from->Curline][to->FmtO[i].posO];
		}
		if (dati){
			/* Copier le contenu de from[posO] dans to						*/

			/* Mais le faire de façon distincte lorsque: to est de type		*/
			/* Requête SGBD plutôt que du type fichier						*/
			switch (to->TypeLecture){
				case FETCH:
					memcpy(
						curto->bind_dp->V[i] +  to->Nbuf * to->FmtO[i].Lng,
						dati,
						to->FmtO[i].Lng
					);
					break;
				case FICWR:
						/* Ecriture dans un fichier: bine que l'on puisse gérer	*/
						/* un tampon d'écriture et bien que ce soit prévu, on	*/
						/* écrira ligne à ligne dans les fichiers OUT, pas de	*/
						/* "bufferisation"										*/
						/* pas de BinBp donc écrire dans to->Data[0][i];		*/
	
						/* pour l'instant to->Curline toujours à 0:				*/
						memcpy(
							to->Data[to->Curline][i],
							dati,
							to->FmtO[i].Lng);
					break;

				default:
					/* pour l'instant on ne traite que els cas où la source OUT	*/
					/* est une FECTCH ou bin un FICRW (écriture fichier)		*/
					break;
			}
		}else{
			/* On annulle juste les octets correspondants et				*/
			/* normalement dans ce cas select_dp->I[I] sera à 1				*/
			/* NULL=VRAI, ce qui fait que la donnée insérée dans			*/
			/* ORACLE sera à NULL.											*/
			memset(
				curto->bind_dp->V[i] +  to->Nbuf * to->FmtO[i].Lng,
				0,
				to->FmtO[i].Lng
			);
		}
		if (from->TypeLecture == FETCH){
			curfrom	=	from->pGen->Curs[from->cnx];
			/* Idem avec les indicateurs:									*/
			if (to->TypeLecture == FETCH){
				if (evnS < 0){
					curto->bind_dp->I[i][to->Nbuf]	=
						curfrom->select_dp->I[to->FmtO[i].posO][from->Curline];
				}else{
					/* Si on c'est SDat, l'indicateur de nullité ne peut		*/
					/* être déduit que du pointeur.								*/
					curto->bind_dp->I[i][to->Nbuf]	=	(short)((dati)? 1:0);
				}
			}else if (to->TypeLecture == FICWR){
				/* La pseudo-strucure quit de Bind est déjà remlpie:			*/
			}else{
				/* cas non traité:												*/
			}
		}else{
			/* Pas de NULL pour les lectures de fichier:					*/
			curto->bind_dp->I[i][to->Nbuf]	=	0;
		}
	}
	return YES;
}
/****************************************************************************/
/* 31) UtiWrite().															*/
/* Fonction d'écriture bufferisée:											*/
/* En entrée, on a la structure d'écriture vers laquelle on écrit.			*/
/* le paramètre short evnS est négatif <0 si on écrit la ligne courante		*/
/* Si on doit écrire la ligne précédente et non courante (pour les ruptures)*/
/* on passe l'indice de l'évènement de rupture en paramêtre					*/
/*																			*/
/* REM: inutile de préciser d'où vient la donnée, car ce sont les éléments	*/
/* de la strructure d'écriture qui portent eux-même la référence de la		*/
/* structure de lecture à laquelle ils sont "Bindés".						*/
/*																			*/
/* De plus, il faut connaître le pointeur de la structure de lecture passé	*/
/* en paramêtre en entrée de la fonction ce qui implique que l'appelant		*/
/* sache l'indice de la structure de lecture dans le tableau général TBLect.*/
/*																			*/
/* Dans le cas où l'on ne connait pas l'indice mais que l'on veut accéder	*/
/* par le nom de la structure d'écriture, on aura qu'à renseigner le param	*/
/* NomWrite au lieu de le laisser à NULL.									*/
/****************************************************************************/
DLLSO	int UtiWrite(UTI_LECT *to, int evnS, int status)
{
	SCur	*curto;
	int		Retour;
	
	if (to){
		curto	=	to->pGen->Curs[to->cnx];
	}else{
		return KO;
	}
	if (to->status != OK){
		/* Ne pas tenter de vider 2 fois le même buffer de fin d'écriture	*/
		return to->status;
	}
	/* Transférer les données de l1 dans le buffer de l2 si le buffer n'est	*/
	/* plein, et, sinon, le vider en ecrivant la requete:					*/
	if (to->Curline < to->Maxbuf){
		if (status == FIN){
			if (evnS >= 0){
				/* Si il s'agit de l'écriture de ruptures, on a 1 coup de	*/
				/* retard, on écrit dernière ligne avant de vider le buffer	*/
				if (CopyDatToBind(to, evnS) == YES){
					to->Nbuf++;
					to->Curline++;
				}
			}
			#ifdef UTI_DBG
				if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
	                fprintf(stdout, "\r\t\t\t\t writing:%16s...", to->ReqName);
				}
			#endif

			#ifdef UTI_DBG
				if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
					fprintf(stdout, "\rNbLigne=%0.9ld", to->NbLigne);
				}
			#endif

			/* Pas de nouvelle ligne à ajouter au buffer=> vider en ecrivant*/
				if ((Retour = LectWriteLine(curto)) == KO) return (to->status = KO);

			#ifdef UTI_DBG
				if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
					fprintf(stdout, "\rNbLigne=%0.9ld", to->NbLigne);
				}
			#endif

			/* Vider le buffer:												*/
			to->Nbuf	=	0;
			to->Curline	=	0;
			return (to->status = FIN);
		}else{
			/* Ajouter la ligne Curline de from dans to sans écrire:		*/
			/* On ajoute tous les champs									*/
			if (CopyDatToBind(to, evnS) == YES){
				to->Nbuf++;
				to->Curline++;
			}
		}
	}else{
		/* Le buffer 'to' est plein et on a to->Curline == to->Maxbuf.		*/
		/* Il faut donc vider/écrire le buffer 'to'.						*/
        #ifdef UTI_DBG
			if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
				fprintf(stdout, "\r\t\t\t\t writing:%16s...", to->ReqName);
			}
        #endif

		#ifdef UTI_DBG
			if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
				fprintf(stdout, "\rNbLigne=%0.9ld", to->NbLigne);
			}
		#endif


		/* Vider le buffer en l'écrivant:									*/
		if (LectWriteLine(curto) == KO) return KO;

		#ifdef UTI_DBG
			if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
				fprintf(stdout, "\rNbLigne=%0.9ld", to->NbLigne);
			}
		#endif
		
		/* RàZ des compteurs:												*/
		to->Nbuf	=	0;
		to->Curline	=	0;
		/* Ajouter la ligne Curline de from dans to sans écrire:			*/
		/* On ajoute tous les champs										*/
		/* On ajoute cette ligne que si le status d'entrée n'est pas FIN	*/
		/* c'est à dire qu'il y a une ligne disponible. En effet, le		*/
		/* buffer plein et la fin de la source peuvent coïncider.			*/
		/* Par contre, pour, les ruptures, on doit copier le SDAt même		*/
		/* lorsque status=FIN, car c'est dans ce cas SDat qui est écrit et	*/
		/* lorsque status est à FIN, il y a un SDat inexploité à écrire, du	*/
		/* moins la 1ère fois où l'on passe par ICI: d'où l'importance que	*/
		/* l'on ne passe pas 2 fois de suite ICI avec 'evnS'>=0 (rupture)	*/
		/* alors que nous sommes en fin de source (status == FIN).			*/
		if ((status == OK) || (evnS >= 0)){
			if (CopyDatToBind(to, evnS) == YES){
				to->Nbuf++;
				to->Curline++;
			}
		}
		/* Dans le cas des ruptures, si le buffer est plein et que la		*/
		/* source indique FIN, on vide le buffer, MAIS il reste un SDat		*/
		/* à écrire. Comme on ne repassera plus ICI, on doit l'écrire		*/
		/* en vidant le buffer:												*/
		/* En effet, au contraire de la séquence habituelle d'écriture		*/
		/* ou on arrive dans cette présente fonction que si FetchOrRead		*/
		/* a retourné OK (et qu'il reste donc au - 1 ligne à copier),		*/
		/* Les ruptures peuvent appeller la présente fonction avec FIN		*/

		/* Remarque importante:												*/
		/* lorsque l'on a une rupture ('evnS'>=0), nous avons exécuté le	*/
		/* bloc ci-dessus, puisqu'il y a un OR=|| dans le test.				*/
		/* OR, si au bloc ci-dessus, le status était déjà = FIN, que va		*/
		/* il se passer ?													*/
		/* => status, qui est une "locale" (paramètre) va rester à FIN.		*/
		/* Donc, on va écrire physiquement le bloc, DONT le précédent		*/
		/* CopyDatToBind. C'est ce quuu''il faut mais alors il ne faut pas	*/
		/* oublier de mettre à FIN le status de l'objet d'écriture cette	*/
		/* fois-ci. Ceci nous garantira, que si l'on apelle à nouveau		*/
		/* l'écriture de 'to', rien ne sera fait, évitant ainsi d'éventu	*/
		/* doublons.														*/
		if ((evnS >= 0) && (status == FIN)){

			#ifdef UTI_DBG
				if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
					fprintf(stdout, "\rNbLigne=%0.9ld", to->NbLigne);
				}
			#endif

			/* vidage du buffer:            */
			if (LectWriteLine(curto) == KO) return KO;

			#ifdef UTI_DBG
				if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
					fprintf(stdout, "\rNbLigne=%0.9ld", to->NbLigne);
				}
			#endif

			to->Nbuf	=	0;
			to->Curline	=	0;
			return (to->status = FIN);
		}
	}
	return  OK;
}
/****************************************************************************/
/* 32) LoadTable().															*/
/* Charge une requete dans une liste chainee.								*/
/* Peut servir au chargement d'une table									*/
/*																			*/
/* L'utilisation en est fort simple, et on peut ensuite accéder à toutes les*/
/* fonctions de recherche d'éléments dans cette table mémoire.				*/
/****************************************************************************/
DLLSO	UTI_LECT *LoadTable(
			DSO_xGen *pGen, UTI_LST **lst,
			char *user, char *passwd, char * base, char *req,
			char *ID)
{
	UTI_LECT	*l1;
	UTI_CEL		*newcel;
	int			Retour;
	
	DSO_Trace(pGen, 2,"Chargement table mémoire...\n");
	/* On crée une structure de lecture FETCH:								*/
	Retour = UtiLectCreateFAuto(user, passwd, base, &l1, pGen, req, ID);
	if (Retour != OK) return NULL;
	*lst    =       NewListV();
	while ((Retour =l1->FetchOrRead(l1)) == OK){
		newcel = AppendCelS( l1, *lst);
	}
	DSO_Trace(pGen, 2,"Chargement ok...\n");
	return l1;
}
/****************************************************************************/
/* 33) StdStructCmp().														*/
/* Comparaison de deux pseudos-structures représentant des lignes ORACLE:	*/
/* msk: tableau de short: tous les champs dont l'indicateur msk[i] vaut 1	*/
/*      seront comparés a la structure de la liste: datj.					*/
/* datj:pseudo-structure issue d'une liste chaînée (ou d'ailleurs) dans		*/
/*      laquelle, on veut rechercher une clé composite de valeurs de champs	*/
/* dati:pseudo-structure duement remplie et contenant les éléments de clé	*/
/*      recherchés.															*/
/* l:   structure de lecture, contenant entre autre la description des		*/
/*      formats, type et longueur de données.								*/
/*																			*/
/* Renvoie YES si les 2 lignes sont égales et NO sinon.						*/
/****************************************************************************/
DLLSO	int StdStructCmp(UTI_TYPI *fmt, int nfmt, void** dati, void** datj, short *msk)
{
	short		i;
	UTI_TYPI	*fmti;
	/* Recherche à proprement parler des valeurs clés dans lma liste chaînée*/
	for (i = 0; i < nfmt; i++){
		/* Si l'on doit effectuer la comparaison:							*/
		if (msk[i]){
			fmti	=	&fmt[i];
			if ((!dati[i]) && (!datj[i])) continue; else {
				if ((!dati[i]) && (datj[i])) return NO; else
					if ((dati[i]) && (!datj[i])) return NO;
			}
			if (fmti->Type != ORA_STR){
				if (memcmp(dati[i], datj[i], fmti->Lng)){
					return NO;
				}
			}else{
				if (stricmp((char *)dati[i], (char *)datj[i])){
					return NO;
				}
			}
		}
	}
	return YES;
}
/****************************************************************************/
/* 34) StdFindO().															*/
/* Permet la recherche standarde d'un maillon dans une liste par la syntaxe	*/
/* Find(l, list, "champ1", valeur1, "champ2", valeur2,..., NULL);			*/
/* Cette fonction renvoie le 1er élément qui satisfait à la condition.		*/
/* La recherche se fait en partant de la cellule courrante, ce qui permet	*/
/* d'assurer des recherches repétée en modifiant l'lément courrant avant	*/
/* chaque appel à la fonction find (dans le cas ou plusieurs éléments		*/
/* correspondants à la description existeraient.							*/
/****************************************************************************/
DLLSO	UTI_CEL *StdFindO(UTI_TYPI *fmt, int nfmt, UTI_LST *lst, ...)
{
	short		i;
	UTI_TYPI	*fmti = NULL;
	UTI_CEL		*ci,	*CelRet = NULL;
	char		*chpi;
	void		*vali;
	void		**SToSearch;
	short		*ShouldCmp;
	short		err = 0;
	
	va_list Marker;
	va_start (Marker, lst);
	
	/* Allouer une pseudo-structure pour stocker les valeurs à rechercher:	*/
	SToSearch	=	(void **)calloc(nfmt, sizeof(void *));
	/* Allouer le tableau des indicateurs indiquant pour chaque champ si il */
	/* fait partie ou non du critère de comparaison. Un 0 signifie NON un 1 */
	/* signifie OUI (le champ doit être comparé).							*/
	ShouldCmp	=	(short *)calloc(nfmt, sizeof(short));
	/* Boucle de récupération de la liste variable des couples de paramètres*/
	while (1){
		/* Récupération du nom de champ:									*/
		chpi	=	va_arg(Marker, char *);
		/* Si non trouvé, fin de la liste des champs de comparaison, car la	*/
		/* commande se termine par un NULL => break de la boucle:			*/
		if (!chpi) break;
		/* Récupération du pointeur sur la valeur à comparer:				*/
		vali	=	va_arg(Marker, void *);
		/* Si vali est NULL, on ne considère pas cela comme une erreur:		*/
		/* En effet, on veut pouvoir comparer ou rechercher une lignes où	*/
		/* des données ORACLE NULLES sont traduites en valeurs C NULLES.	*/
		/* D'un autre côté, cela oblige à faire attention, et les paramètres*/
		/* "variables" doivent être impérativement passés par couples.		*/
		/* Retrouver le nom du champ dans la liste des champs FmtI:			*/
		for (i = 0; i < nfmt; i++){
			fmti	=	&fmt[i];
			if (!stricmp(fmti->Name, chpi)){
				/* Les noms correspondent: stockage de la valeur à comparer	*/
				/* et de l'indicateur de comparaison:						*/
				/* Attention: le type de la valeur du paramètre doit être le*/
				/* même que celui du champ des structures de lecture, car	*/
				/* on se sert de ce type et de la longueur pour copier le	*/
				/* bon nombre d'octets. On a en effet pas d'autre moyen.	*/
				/* puis break du for car on trouvé variable à comparer.		*/
				break;
			}
		}
		/* Variable non trouvée => break du while et erreur:				*/
		if (i >= nfmt){
			err	=	1;
			break;
		}else{
			/* Allocation du champ AdHoc de la pseudo-structure et copie du */
			/* paramètre "valeur à comparer" dedans:						*/
			if (vali){
				/* Si la valeur paramètre est NULLE, on ne fait ni alloc, ni*/
				/* copie, car le pointeur correspondant est déjà NULL.		*/
				SToSearch[i]	=	(char *)calloc(fmti->Lng, 1);
				if (fmti->Type != ORA_STR){
					memcpy(SToSearch[i], vali, fmti->Lng);
				}else{
					strcpy((char *)SToSearch[i], (char *)vali);
				}
			}
			ShouldCmp[i]    =       1;
		}
	}       /* while(1) */
	va_end   (Marker);

	if (!err){
		/* On a trouvé tous les noms des variables à comparer, et on a fait	*/
		/* l'allocation et la copie des valeurs paramètres, ainsi que des	*/
		/* indicateurs, on a plus qu'à parcourir la liste chaînée:			*/
		/* On ne part pas du 1er maillon, mais du maillon courrant afin de	*/
		/* pouvoir effectuer des recherches successives d'une même clé dans */
		/* la liste. Il suffira d'initialiser le maillon lst->Cur à			*/
		/* lst->First la première fois, puis de répéter la recherche pour	*/
		/* trouver toutes les entrées correspondant à un critère donné.		*/
		ci	=	lst->cur;
		while (ci){
			if (StdStructCmp(
					fmt, nfmt, SToSearch,
					(void **)ci->data,
					ShouldCmp) == YES){
				/* Ok on a trouvé:              */
				CelRet	=	ci;
				break;
			}
			ci	=	ci->next;
		}
	}
	/* Libérer les allocations temporaires:									*/
	free(ShouldCmp);
	free(SToSearch);
	return CelRet;
}
/********************************************************************************/
/* 35) DSO_Trace().																*/
/* Ecriture d'une info dans le fichier LOG:										*/
/* Le format est le même qu'un printf, c'est à dire que l'on peut y mettre un   */
/* nombre variable d'arguments.													*/
/********************************************************************************/
DLLSO	int DSO_Trace(DSO_xGen *pGen, short level, char* format,...)
{
	va_list	Marker;
	FILE	*ft;
	char	fmt[300];
	int		i;
	
	if (!pGen->traceon) return OK;
	/* Le niveau de trace doit être supérieur ou égal à 0						*/
	if ((level < 0) || (level > pGen->traceon)) return OK;
	/* On met autant de tabul qu'il y a de niveaux pour distinguer				*/
	/* le niveau d'imbriquation des traces:										*/
	memset(fmt, 0, sizeof(fmt));
	/* Imprimer: l'heure/date message:											*/
	#ifdef PRINT_HEURE
		sprintf(fmt, "%s", SysGetTime("%0.2dH %0.2dmn %0.2dsec"));
	#endif
	/* tabulations pour le niveau d'imbrication des traces:						*/
	for (i=0; i<level; i++){
		strcat(fmt, "\t");
	}
	strcat(fmt, format);
	ft = (pGen->log) ? pGen->log:stdout;
	va_start (Marker, format);
	vfprintf(ft, fmt, Marker);
	va_end   (Marker);
	fflush(ft);
    return OK; /* ok */
}
/********************************************************************************/
/* 37) DSO_Erreur().															*/
/********************************************************************************/
DLLSO	int DSO_Erreur(DSO_xGen *pGen, char* format,...)
{
	va_list	Marker;
	FILE	*ft;
	char	fmt[300];
	
	memset(fmt, 0, sizeof(fmt));
	strcat(fmt, format);
	ft = (pGen->err) ? pGen->err:stdout;
	va_start (Marker, format);
	vfprintf(ft, fmt, Marker);
	va_end   (Marker);
	fflush(ft);
	pGen->codret = KO;
    return OK; /* ok */
}
/********************************************************************************/
/* 37b)Comme DSO_Erreur() mais ne positionne pas le flag codret pour permettre	*/
/*     de continuer le traitement sans influence sur les appels suivants.		*/
/********************************************************************************/
DLLSO	int DSO_Anomalie(DSO_xGen *pGen, char* format,...)
{
	va_list	Marker;
	FILE	*ft;
	char	fmt[STBIG];
	
	memset(fmt, 0, sizeof(fmt));
	strcat(fmt, format);
	ft = (pGen->err) ? pGen->err:stdout;
	va_start (Marker, format);
	vfprintf(ft, fmt, Marker);
	va_end   (Marker);
	fflush(ft);
    return OK; /* ok */
}
/****************************************************************************/
/* 38) All_Trim().															*/
/*      Supprime tous les blanc et tabuls mais aussi les retour chariots,	*/
/*      avant et après la chaîne.											*/
/****************************************************************************/
char *All_Trim(char  *st)
{
	char    *p;
	int		lng;
	char    tampon[STBIG];

	lng	= strlen(st)-1;
	if (lng<0) return st;

	p	= &st[lng];
	while ((*p==' ')||(*p=='\t')||(*p=='\n')){
		p--;
	}
	*(p+1) = '\0';
	p = st;
	while ((*p==' ')||(*p=='\t')||(*p=='\n')){
		p++;
	}
	strcpy(tampon,  p);
	strcpy(st, tampon);
	return st;
}
/****************************************************************************/
/* 41) All_TrimALL().														*/
/*  Supprime tous les blanc et tabuls avant et après la chaîne.				*/
/*  MAIS supprime également les espace du milieu.							*/
/****************************************************************************/
char *All_TrimALL(char       *st)
{
	char	*p, *c;
	
	p = c = st;
	while (p){
		if (*p == '\0'){
			*c='\0';
			break;
		}
		if ((*p == ' ') || (*p == '\t')){
			p++;
		}else{
			*c = *p;
			c++;
			p++;
		}
	}
	return st;
}
/****************************************************************************/
/* 42) Sup_TBRC().															*/
/*      Supprime tous les RC/tabuls avant pendant et après la chaîne.		*/
/*      Et les remplace par des blancs										*/
/****************************************************************************/
char *Sup_TBRC(char  *st)
{
	char	*pc;
	char	*pb	=	All_Trim(st);
	
	pc      =       pb;
	while (*pc!='\0'){
		if ((*pc=='\n') || (*pc=='\t')){
			*pc     =       ' ';
		}
		pc++;
	}
	return pb;
}
/****************************************************************************/
/* 43) Sup_Trim().															*/
/*      Supprime tous les blanc et tabuls avant pendant et après la chaîne.	*/
/****************************************************************************/
char *Sup_Trim(char  *st)
{
	char	*pc;
	char	*pb	=	All_Trim(st);
	
	pc	=	pb;
	while (*pc!='\0'){
		if ((*pc!=' ') && (*pc!='\t')){
			*pb	=	*pc;
			pb++;
		}
		pc++;
	}
	*pb	=	*pc;
	return pb;
}
/****************************************************************************/
/* 44) Upper().																*/
/****************************************************************************/
DLLSO	char *Upper(char *st)
{
	char	*pc	=	st;
	while (*pc!='\0'){
		*pc	=	(char)(toupper(*pc));
		pc++;
	}
	return st;
}
/****************************************************************************/
/* 45) Lower().																*/
/****************************************************************************/
char *Lower(char *st)
{
	char	*pc	=	st;
	while (*pc!='\0'){
		*pc	=	(char)(tolower(*pc));
		pc++;
	}
	return st;
}

typedef struct Msqlca
         {
         /* ub1 */ char    sqlcaid[8];
         /* b4  */ long    sqlabc;
         /* b4  */ long    sqlcode;
         struct
           {
           /* ub2 */ unsigned short sqlerrml;
           /* ub1 */ char           sqlerrmc[70];
           } sqlerrm;
         /* ub1 */ char    sqlerrp[8];
         /* b4  */ long    sqlerrd[6];
         /* ub1 */ char    sqlwarn[8];
         /* ub1 */ char    sqlext[8];
}MSQLCA;

/****************************************************************************/
/* 46) sqlerror().															*/
/* handles unrecoverable ORACLE errors										*/
/****************************************************************************/
void sqlerror(DSO_xGen *pGen, char *msg, void *ctx)
{
	FILE	*f_report;
	char	errmsg[500];
	size_t	buffer_size = 500;
	size_t	message_length;
	MSQLCA	*mca = &sqlca;
	
	if (!pGen) return;
	sqlglmt(ctx, errmsg, &buffer_size, &message_length);
	f_report = (pGen->err) ? pGen->err:stdout;
	fprintf(f_report,
"-------------------------------------------------------------------------------\nORACLE error detected:\n");
	fprintf(f_report, "\tcode erreur:\t%d\n",       sqlca.sqlcode);
	fprintf(f_report, "\tmsg court:\t%.70s\n",      sqlca.sqlerrm.sqlerrmc);
	fprintf(f_report, "\tmsg long:\t%.*s\n",        message_length, errmsg);
	fprintf(f_report, "\toffset err:\t%d\n",        sqlca.sqlerrd[4]);
	fprintf(f_report,
"\tmotif err:\t%s\n-------------------------------------------------------------------------------\n", msg);

	sqlglst(ctx, errmsg, &buffer_size, &message_length);

	pGen->codret = KO;
}
/****************************************************************************/
/* 47) SysGetDateTime().													*/
/* Récupère la date et l'heure système et la renvoie sous forme de chaîne.	*/
/****************************************************************************/
char *SysGetDateTime()
{
	time_t	temps;
	struct	tm *tm1;
	
	/* Récupération de l'heure locale */
	time(&temps);
	tm1 = localtime(&temps);
	
	sprintf(sysdate, "%0.4d/%0.2d/%0.2d %0.2dH %0.2dmn %0.2dsec",
		tm1->tm_year+1900,
		tm1->tm_mon+1,
		tm1->tm_mday,
		tm1->tm_hour,
		tm1->tm_min,
		tm1->tm_sec
	);
	return sysdate;
}
/****************************************************************************/
/* 48) SysGetTime().														*/
/* Impression juste de l'Heure, pour suivi des traitements.					*/
/****************************************************************************/
char *SysGetTime(char *format)
{
	time_t	temps;
	struct	tm *tm1;
	/* Récupération de l'heure locale */
	time(&temps);
	tm1 = localtime(&temps);
	sprintf(sysdate, format, tm1->tm_hour, tm1->tm_min, tm1->tm_sec);
	return sysdate;
}
/****************************************************************************/
/* 49) FreeLect().															*/
/* Fonction qui se contente de faire des FREE des membres de la structure	*/
/* de lecture qui sont alloués sur le TAS. Comme ce petit bout de code est	*/
/* Appellé plusieurs fois, on le factorise.									*/
/****************************************************************************/
void FreeLect(UTI_LECT *t)
{
	if (t->tampon) free(t->tampon);
	t->tampon = NULL;
	if (t->buffer) free(t->buffer);
	t->buffer = NULL;
	if (t->ReqName) free(t->ReqName);
	t->ReqName = NULL;
	if (t) free(t);
}
/********************************************************************************/
/* 50) InfosRequ().																*/
/* Récupère des infos à propos de la requête associée au curseur.				*/
/********************************************************************************/
void InfosRequ(SCur *pCur)
{
	char	sqlstm[STBIG], *p = NULL, *b = NULL;
	
	/* En sortie:																*/
	/* sqlstm: texte requête													*/
	/* stmlen: longeur requête													*/
	/* sqlfc:  code type requête~:												*/
	/*  voir liste #defines														*/
	/* stmlen = STBIG-1;														*/
	/* memset(sqlstm, 0, stmlen);												*/
	/* sqlgls(sqlstm, &stmlen, &sqlfc);											*/
	/* sqlstm[stmlen] = '\0';													*/
	/* !! REMARQUE: je ne sais pas pourquoi, mais en tout cas sqlgls() ne marche*/
	/* pas avec SQLLIB sur mon PC ! (on va faire a  autrement)					*/
	strcpy(sqlstm, pCur->DynStmt);
	Upper(sqlstm);
	All_Trim(sqlstm);
	p =  sqlstm;
	if (!strncmp(sqlstm, "INSERT ", 6)){
		/* C'est un INSERT:														*/
		p = strstr(p, "INTO");
		p+=4; b = p;
		pCur->typreq    =       INSERT;
	}else if (!strncmp(sqlstm, "UPDATE", 6)){
		p+=6; b = p;
		pCur->typreq    =       UPDATE;
	}else if (!strncmp(sqlstm, "DELETE", 6)){
		b = strstr(p, "FROM");
		if (!b){
			/* Le FROM n'étant pas obligatoire après le delete,					*/
			/* on le saute si'il existe.										*/
			p = p+6;
		}else{
			p = b+=4;
		}
		b = p;
		pCur->typreq	=	DELETD;
	}else if (!strncmp(sqlstm, "SELECT", 6)){
		p = strstr(p, "FROM");
		p+=4; b = p;
		pCur->typreq    =       SELECT;
	}
	while (p && ((*p == ' ') || (*p == '\t'))) p++;
	while ( p && (*p) &&
		(   ((*p>='a') && (*p <='z')) || ((*p>='A') && (*p <='Z')) || (*p == '_') )) p++;
	if (p && b){
		strncpy(pCur->table, b, p-b);
		pCur->table[p-b] = '\0';
	}
	All_Trim(pCur->table);
	return;
}
/****************************************************************************/
/* 51) GetRWStruct().														*/
/* Fonction servant à retrouver l'adresse de la structure de lecture dont le*/
/* nom corespond à ReqName.													*/
/* Cette fonction sera utile dans bien des cas, car elle permet de			*/
/* s'affranchir des indice en "dur" dans le tableau TBLect et qui risque de	*/
/* provoquer des erreurs lorsque l'on modifie le code, car les indices		*/
/* peuvent être décalés.													*/
/* Cependant, si il y a beaucoup de structures de lecture ou d'écriture		*/
/* Actives/ouvertes en même temps, cela peut être un tout petit peu			*/
/* pénalisant:																*/
/* - pas trop dans le cas de l'écriture d'un bloc car si on écrit x blocs de*/
/*   2000 lignes chacuns, on ne fera la recherche que une fois par bloc.	*/
/* - Mais ce serait plus pénalisant et déconseillé si la fonction était		*/
/*   appelée dans une fonction qui "tourne" à chaque ligne fetchée ou lue	*/
/*   le fichier !!!															*/
/*																			*/
/* Dans le cas où une SYNCHRO existe, on peut encore limiter le nombre de	*/
/* structures scannées pour retrouver la strcutre de lecture, si on est sûrs*/
/* que c'est une structure de LECTURE (en entrée de la synchro) car dans ce	*/
/* Cas on peut se contenter de scanner le tableau Sy->ToSync[] qui est plus	*/
/* petit.																	*/
/* C'est le rôle de la fonction d'après la fonction ici présente.			*/
/****************************************************************************/
DLLSO	UTI_LECT *GetRWStruct(DSO_xGen *pGen, char *ReqName)
{
	UTI_LECT	*lfound;
	int			l;
	for (l = 0; l < pGen->nlect; l++){
		if ((pGen->TbLect[l]) && (!stricmp(ReqName, pGen->TbLect[l]->ReqName))){
			/* Trouvé:														*/
			lfound	=	pGen->TbLect[l];
			return lfound;
		}
	}
	return NULL;
}
/****************************************************************************/
/* 52) GetSYStruct().														*/
/****************************************************************************/
DLLSO	UTI_LECT *GetSYStruct(UTI_SYNC *Sy, char *ReqName)
{
	UTI_LECT	*lfound;
	int			s;
	
	for (s = 0; s < Sy->ns; s++){
		if (!stricmp(ReqName, Sy->ToSync[s]->ReqName)){
			/* Trouvé:                      */
			lfound  =       Sy->ToSync[s];
			return lfound;
		}
	}
	return NULL;
}
/****************************************************************************/
/* 53) UtiLectCreateFAuto().												*/
/* Idem UtiLectCreateFetch, Mais crée autopmatiquement les tableaux FmtI,	*/
/* data...																	*/
/****************************************************************************/
DLLSO	short   UtiLectCreateFAuto(
				char		*user,
				char		*pass,
				char		*base,
				UTI_LECT	**t,
				DSO_xGen	*pGen,
				char		*DynStmt,
				char		*ReqName)
{
	short		i;
	SCur		*pCur;
	
	DSO_Trace(pGen, 2,"================================================================================================\n");
	DSO_Trace(pGen, 2,"Init Struc de Lecture SGBD(%s):%s\n", ReqName, FormatteSQL(4,DynStmt));
	DSO_Trace(pGen, 2,"================================================================================================\n");
	*t	=	(UTI_LECT *)calloc(1, sizeof(UTI_LECT));
	if (!(*t)) return KO;
	(*t)->ReqName	=	(char *)calloc(RQNAM, sizeof(char));
	(*t)->pGen		=	pGen;
	(*t)->Maxbuf	=	MAXARRAY;
	/* Indice de la connexion/curseur correspondant:						*/
	(*t)->FetchOrRead	=	FetchLine;
	(*t)->PostFetch		=	NULL;

	(*t)->UpdatOrWrit	=	UtiWrite;
	(*t)->TypeLecture	=	FETCH;
	(*t)->NWarnErr		=	WARNERR;
	(*t)->LWarnErr		=	WARNERR;
	/* Le membre data sera rempli automatiquement par description select_dp	*/
	/* On initialise ni le tableau de bufferisation, ni les pointeurs des	*/
	/* pseudo-structures:													*/
	(*t)->SyncOrder		=	-1;
	/* On Initialise et ouvre le curseur:									*/
	pCur				=	NewCursor(*t, user, pass, base, DynStmt);
	if (!pCur){
		DSO_Erreur(
			pGen,
			"Erreur sur OpenCursor() file:%s line:%d\n",
			__FILE__,
			__LINE__
		);
		FreeLect(*t);
		*t	=	NULL;
		return KO;
	}
	/* On ouvre le curseur que dans les structures de lecture et pas		*/
	/* d'écriture, car pour des requêtes INSERT ou UPDATE, cela exécute la	*/
	/* requête OR, pour les écritures on a pas encore rempli les BINDP		*/
	if (OpenCursor(pCur) != OK){
		/* Ecrire une Erreur et retourner NULL								*/
		DSO_Erreur(
			pGen,
			"File:%s Line:%d OpenCursor\n",
			__FILE__,
			__LINE__
		);
		FreeLect(*t);
		*t	=	NULL;
		return KO;
	}
	/* Nom Symbolique de la requête:										*/
	if ( (ReqName) &&
		  stricmp(ReqName, "none") &&
		  stricmp(ReqName, "") &&
		  stricmp(ReqName, "requete")){
		strcpy((*t)->ReqName, ReqName);
	}else{
		/* Nom par défaut de structure de lecture: ReqnamXX ou XX est le n°	*/
		/* incrémental de connection du CURSEUR correspondant:				*/
		sprintf((*t)->ReqName, "SQLRead%0.2d", (*t)->cnx);
	}
	pGen->nbcnx++;
	/* Recherche emplacement libre dans le tableau de l'ensemble des sources*/
	for (i = 0; i < MAX_LECT; i++){
		if (!pGen->TbLect[i]) break;
	}
	if (i == MAX_LECT-1){
		DSO_Erreur(
			pGen, 
			"File:%s Line:%d Nombre Maxi de src Lect/Ecri (%d) dépassé!\n",
			__FILE__,
			__LINE__,
			MAX_LECT
		);
		FreeLect(*t);
		*t	=	NULL;
		return KO;	/* plus de place:	*/
	}
	/* On a le 1er indice "réutilisable" pour stocker le pointeur:			*/
	pGen->TbLect[i]	=	(*t);
	(*t)->poslect	=	i;
	pGen->nlect++;
	DSO_Trace(pGen, 2,"Init Struc de Lecture(%s)...ok\n", ReqName);
	return OK;
}
/****************************************************************************/
/* 54) UtiWriteCreateFAuto().												*/
/* Création d'une structure d'écriture INSERT ou UPDATE bufferisée.			*/
/****************************************************************************/
DLLSO	short   UtiWriteCreateFAuto(
		char		*user,
		char		*pass,
		char		*base,
		UTI_LECT	**t,
		DSO_xGen	*pGen,
		char		*DynStmt,
		char		*ReqName)
{
	SCur	*pCur;
	short	i, j;
	
	DSO_Trace(pGen, 2,"Init Struc de Ecriture SGBD (%s):%s...\n", ReqName, DynStmt);
	*t	=	(UTI_LECT *)calloc(1, sizeof(UTI_LECT));
	if (!(*t)) return KO;
	(*t)->ReqName		=	(char *)calloc(RQNAM, sizeof(char));
	(*t)->pGen			=	pGen;
	(*t)->Maxbuf		=	MAXARRAY;
	(*t)->MODE			=	EXIT_ON_ERROR;
	/* Indice de la connexion/curseur correspondant:						*/
	(*t)->FetchOrRead	=	FetchLine;
	(*t)->PostFetch		=	NULL;

	(*t)->UpdatOrWrit	=	UtiWrite;
	(*t)->TypeLecture	=	FETCH;
	(*t)->NWarnErr		=	WARNERR;
	(*t)->LWarnErr		=	WARNERR;

	/* !!!!!!!!!!!!				Nouveau 05/12/2003 !!!!!!!!!!!!				*/
	/* on allouera quand même le tableau de pointeurs de structures, MAIS	*/
	/* chaque Data[i][j] pointera sur l'adresse bind_dp du champ			*/
	/* correspondant: non pas que ce soit obligatoire, mais simplement pour	*/
	/* pouvoir consulter en mode pseudo-structure, les données à écrire en	*/
	/* cours de debuggage.													*/
	/* Au niveau performances cela ne coute que de faire pointer à l'init	*/
	/* et en mémoire le tableau de tableau de pointeurs (les données elles	*/
	/* même restant dans le bind_dp, il ne faudra pas les détruire lors de	*/
	/* la libération de la structure par UTI_LectDelete.					*/
	/* l'init du tableau se fait ici, mais le pointage se fait dans			*/
	/* newcursor/set bind variables.										*/

	/* On Initialise et ouvre le curseur:									*/
	pCur    =       NewCursor(*t, user, pass, base, DynStmt);
	if (!pCur){
		DSO_Erreur(
			pGen,
			"Erreur sur OpenCursor() file:%s line:%d\n",
			__FILE__,
			__LINE__
		);
		FreeLect(*t);
		*t	=	NULL;
		return KO;
	}

	/* par contre on ne peut initialiser les pointeurs que lorsque l'on		*/
	/* connaît le nombre de binds, donc après NewCursor						*/
	(*t)->Data		=	(void ***)calloc( (*t)->Maxbuf, sizeof(void **));
	for (i = 0; i < (*t)->Maxbuf; i++){
		(*t)->Data[i]	=	(void **)calloc((*t)->NfmtO, sizeof(void *));
		for (j = 0; j < (*t)->NfmtO; j++){
			(*t)->Data[i][j]	=	pGen->Curs[(*t)->cnx]->bind_dp->V[j] + i*(*t)->FmtO[j].Lng;
		}
	}
	
	/* Nom Symbolique de la requête:										*/
	if (
		(ReqName) &&
		stricmp(ReqName, "none") &&
		stricmp(ReqName, "") &&
		stricmp(ReqName, "requete")){
		strcpy((*t)->ReqName, ReqName);
	}else{
		/* Nom par défaut de la structure de lecture: ReqnamXX ou XX est n°	*/
		/* incrémental de connection du CURSEUR correspondant:				*/
		sprintf((*t)->ReqName, "SQLWrite%0.2d", (*t)->cnx);
	}
	pGen->nbcnx++;
	/* Recherche emplacement libre dans le tableau de l'ensemble des sources*/
	for (i = 0; i < MAX_LECT; i++){
		if (!pGen->TbLect[i]) break;
	}
	if (i == MAX_LECT-1){
		DSO_Erreur(
			pGen,
			"File:%s Line:%s Nombre Maxi de src Lect/Ecri (%d) dépassé!\n",
			__FILE__,
			__LINE__,
			MAX_LECT
		);
		FreeLect(*t);
		*t	=	NULL;
		return KO;	/* plus de place:	*/
	}
	/* On a le 1er indice "réutilisable" pour stocker le pointeur:			*/
	pGen->TbLect[i]	=	(*t);
	(*t)->poslect	=	i;
	pGen->nlect++;
	DSO_Trace(pGen, 2,"Init Struc de Ecriture:%s...ok\n", ReqName);
	return OK;
}
/****************************************************************************/
/* 55) UtiCreateRequ().														*/
/* Initialisation d'un strucutre de lecture/ecriture pour effectuer des		*/
/* requètes ordinaire, ou il n'y aura pas de liaison automatique entre les	*/
/* données en entrée et en sortie. Elle doit permettre de traiter tout type	*/
/* de requètes.																*/
/****************************************************************************/
DLLSO	int UtiCreateRequ(
			char		*user,
			char		*pass,
			char		*base,
			UTI_LECT	**t,
			DSO_xGen	*pGen,
			char		*DynStmt,
			char		*ReqName,
			int			Maxbuf)
{
	SCur		*pCur;
	int			i;
	
	DSO_Trace(pGen, 2,"Init Exécution Requète Simple:%s\n", ReqName);
	DSO_Trace(pGen, 2,"%s\n", DynStmt); 
	
	*t	=	(UTI_LECT *)calloc(1, sizeof(UTI_LECT));
	if (!(*t)) return KO;
	(*t)->ReqName	=	(char *)calloc(RQNAM, sizeof(char));
	(*t)->pGen		=	pGen;
	/* Comme ce ne sont pas des requètes qui font des FETCH pour déterminer */
	/* le nombre de lignes du buffer, on fixe arbitrairement la taille du   */
	/* buffer à Maxbuf qui en général sera 1. Cela signifie que la requète  */
	/* sera exécuté une seule fois.											*/
	(*t)->Maxbuf		=	Maxbuf;
	/* Indice de la connexion/curseur correspondant:						*/
	(*t)->FetchOrRead	=	FetchLine;
	(*t)->PostFetch		=	NULL;

	(*t)->UpdatOrWrit	=	UtiWrite;
	(*t)->TypeLecture	=	FETCH;
	(*t)->NWarnErr		=	WARNERR;
	(*t)->LWarnErr		=	WARNERR;
	/* On Initialise et ouvre le curseur car même s'il s'agit d'une requète */
	/* autre que select, il y a toujours un curseur implicite!				*/
	pCur	=	NewCursor(*t, user, pass, base, DynStmt);
	if (!pCur){
		DSO_Erreur(
			pGen,
			"Erreur sur OpenCursor() file:%s line:%d\n",
			__FILE__,
			__LINE__
		);
		FreeLect(*t);
		*t	=	NULL;
		return KO;
	}
	/* Nom Symbolique de la requête:										*/
	if (
		(ReqName) &&
		 stricmp(ReqName, "none") &&
		 stricmp(ReqName, "") &&
		 stricmp(ReqName, "requete")){
                strcpy((*t)->ReqName, ReqName);
	}else{
		/* Nom par défaut de la structure de lecture: ReqnamXX ou XX est n°	*/
		/* incrémental de connection du CURSEUR correspondant:				*/
		sprintf((*t)->ReqName, "SQLWr2%0.2d", (*t)->cnx);
	}
	pGen->nbcnx++;
	/* Recherche l'emplacement libre dans tableau de l'ensemble des sources	*/
	for (i = 0; i < MAX_LECT; i++){
		if (!pGen->TbLect[i]) break;
	}
	if (i == MAX_LECT-1){
		DSO_Erreur(
			pGen,
			"File:%s Line:%s Nombre Maxi de src Lect/Ecri (%d) dépassé!\n",
			__FILE__,
			__LINE__,
			MAX_LECT
		);
		FreeLect(*t);
		*t	=	NULL;
		return KO;      /* plus de place:               */
	}
	/* On a le 1er indice "réutilisable" pour stocker le pointeur:  */
	pGen->TbLect[i]	=	(*t);
	(*t)->poslect	=	i;
	pGen->nlect++;
	DSO_Trace(pGen, 2,"Init Exécution Requète Simple:%s...ok\n", DynStmt);
	return OK;
}
/****************************************************************************/
/* 56) FmtICopy().															*/
/* Allocation et copie des informations de format d'entree fournies en		*/
/* paramètre.																*/
/* En entrée:																*/
/* - to         : Adresse du tableau dans lequel on veut copier FmtI.		*/
/*            Si cette addresse est != NULL, on considère que l'on a déjà	*/
/*            fait l'allocation du tableau et il ne nous reste plus qu'à	*/
/*            copier les éléments depuis "FmtI" vers "to". Cela permet par	*/
/*            exemple de copier FmtI dans un tableau STATIQUE et non alloué	*/
/*            dynamiquement. PAR CONTRE, si to==NULL, on alloura la mémoire	*/
/*            avant de copier les éléments.									*/
/* - FmtI       : tableau de Format dont on veut obtenir une Copie.			*/
/* - n          : nombre d'éléments du tableau source:						*/
/* En sortie:																*/
/* - Puisque l'on ne passe pas un UTI_TYPI** mais un pointeur simple, une	*/
/*   fois alloué, il faut récupérer le pointeur alloué en sortie. C'est donc*/
/*   l'adresse du tableau alloué dynamiquement que l'on renvoie, ou bien	*/
/*   l'adresse du tableau STATIQUE si il était déjà alloué (dans ce cas on	*/
/*   aura pas besoin de la valeur de retour puisque on la connait avant		*/
/*   l'appel à la présente fonction.										*/
/*   De même que en ENTREE, to ne sert à rien lorsque l'on alloue dynamiqut	*/
/*   le tableau à l'interieur de la fonction.								*/
/****************************************************************************/
DLLSO	UTI_TYPI *FmtICopy(UTI_TYPI *to, UTI_TYPI *FmtI, int n)
{
	int   i;
	
	if (!to){
		/* On alloue, puisque on a pas decrit la structure:					*/
		to	=	(UTI_TYPI *)calloc(n, sizeof(UTI_TYPI));
	}
	for (i = 0; i < n; i++){
		if (FmtI[i].Name){
			if (to[i].Name) free(to[i].Name);
			to[i].Name	=	(char *)calloc(strlen(FmtI[i].Name) +1, (size_t)sizeof(char));
			strcpy(to[i].Name, FmtI[i].Name);
		}else{
			to[i].Name = NULL;
		}
		if (FmtI[i].Sep){
			if (to[i].Sep) free(to[i].Sep);
			to[i].Sep	=	(char *)calloc(strlen(FmtI[i].Sep) +1, (size_t)sizeof(char));
			strcpy(to[i].Sep, FmtI[i].Sep);
		}else{
			to[i].Sep = NULL;
		}
		if (FmtI[i].SQLExpr){
			if (to[i].SQLExpr) free(to[i].SQLExpr);
			to[i].SQLExpr	=	(char *)calloc(strlen(FmtI[i].SQLExpr) +1, (size_t)sizeof(char));
			strcpy(to[i].SQLExpr, FmtI[i].SQLExpr);
		}else{
			to[i].SQLExpr = NULL;
		}
		to[i].Type		=	FmtI[i].Type;
		to[i].Lng		=	FmtI[i].Lng;
		to[i].Suiv		=	FmtI[i].Suiv;
		to[i].Convert   =	FmtI[i].Convert;
	}
	return to;
}
/****************************************************************************/
/* Création d'un objet de lecture "vide" pour pouvoir faire référence à une	*/
/* source remplie à l'aide de flux mémoire de tableaux ou de listes de		*/
/* données non issues de fichiers ou de fetch.								*/
/****************************************************************************/
DLLSO	short UtiLectCreateMem(
			UTI_LECT	**t,
			DSO_xGen	*pGen,
			short		NfmtI,
			UTI_TYPI	*FmtI,
			short		Maxbuf,
			void		**tbdata,	/* Equivaut à un HANDLE fic ou CURSEUR */
			int			ndata,
			char		*ReqName)
{
	short	i,
			j,
			Nchp = NfmtI;
	
	DSO_Trace(pGen, 2,"Init Struc de Lecture a remplir:%s...\n", ReqName);
	*t	=	(UTI_LECT *)calloc(1, sizeof(UTI_LECT));
	if (!(*t)) return KO;
	(*t)->tampon	=	(char *)calloc(STBIG, sizeof(char));
	(*t)->buffer	=	(char *)calloc(STBIG, sizeof(char));
	(*t)->ReqName	=	(char *)calloc(RQNAM, sizeof(char));
	(*t)->SyncOrder	=	-1;
	(*t)->Maxbuf	=	Maxbuf;
	/* Allouer le tableau de pointeurs de structures:						*/
	/* Dans ce cas particulier, pour l'instant Nchp et NfmtI sont <=>		*/
	(*t)->Data		=	(void ***)calloc( Maxbuf, sizeof(void **));
	for (i = 0; i < Maxbuf; i++){
		(*t)->Data[i]	=	(void **)calloc(Nchp, sizeof(void *));
		/* Mise à NULL des pointeur qui seront initialisés + tard			*/
		for (j = 0; j < Nchp; j++){
			(*t)->Data[i][j]	=	NULL;
		}
	}
	(*t)->FetchOrRead	=	MemNextDat;
	(*t)->SrcMem		=	tbdata;
	(*t)->MemOffset		=	0;
	(*t)->Ndatas		=	ndata;

	(*t)->PostFetch		=	NULL;

	(*t)->UpdatOrWrit	=	NULL;
	(*t)->TypeLecture	=	MEMRW;
	(*t)->NfmtI			=	NfmtI;
	/* Copier le tableau d'entrée FmtI vers (*t)->FmtI sur NfmtI éléments   */
	/* Remarque: on ne copie plus l'adresse statique d'une variable externe,*/
	/* mais on alloue puis copie le contenu. Ainsi, à la destruction, il	*/
	/* faudra désallouer													*/
	(*t)->FmtI			=	FmtICopy((*t)->FmtI, FmtI, NfmtI);
	(*t)->Nchp			=	NfmtI;
	(*t)->NWarnErr		=	WARNON;
	(*t)->LWarnErr		=	WARNERR;
	(*t)->pGen			=	pGen;
	/* Recherche emplacement libre dans tableau de l'ensemble des sources:	*/
	for (i = 0; i < MAX_LECT; i++){
		if (!pGen->TbLect[i]) break;
	}
	if (i == MAX_LECT-1){
		DSO_Erreur(
			pGen,
			"File:%s Line:%d nb maxi de src Lect/Ecri (%d) dépassé !\n",
			__FILE__,
			__LINE__,
			MAX_LECT
		);
		FreeLect(*t);
		/* A garder car lorsque l'on apelle "comme souvent" FreeLect() sur	*/
		/* une addresse d'un pointeur déclaré en local dans la fonction		*/
		/* appelante de FreeLect(), on peut être tenté de récupéer/ou mettre*/
		/* à niveau le pointeur appelant.									*/
		/* et cela permet directement d'accéder à la structure de lecture	*/
		/* ainsi créee, ou bien encore, de recevoir un NULL en retour, ainsi*/
		/* qu'un KO si la construction de la structure de lecture demandée	*/
		/* échoue pour une raison X ou Y, décrite dans le fichier d'erreurs	*/
		/* module.err.														*/
		*t	=	NULL;
		return KO;	/* plus de place */
	}
	/* On a le 1er indice "réutilisable" pour stocker le pointeur:			*/
	pGen->TbLect[i]	=	(*t);
	(*t)->poslect	=	i;
	/* Nom Symbolique de la requête:										*/
	if (
		 (ReqName) &&
		 stricmp(ReqName, "none") &&
		 stricmp(ReqName, "") &&
		 stricmp(ReqName, "requete")){
		strcpy((*t)->ReqName, ReqName);
	}else{
		/* Nom par défaut de structure de lecture: ReqnamXX ou XX est le n°	*/
		/* incrémental de connection du CURSEUR correspondant:				*/
		sprintf((*t)->ReqName, "MEMRead2%0.2d", (*t)->poslect);
	}
	pGen->nlect++;
	DSO_Trace(
		pGen,
		2,
		"Init Struc source mémoire:%s...ok\n",
		ReqName
	);
	if ((*t)->status != OK) return KO; else return OK;
}
/****************************************************************************/
/* 57) UtiLectCreateFic2().													*/
/* Version simplifiée pour les fichiers avec:								*/
/* - Nchps = NfmtI															*/
/* - NfmtO = 0																*/
/* - FmtO = NULL															*/
/* - nHead et Ntail, pemettent d'ignorer respecitvement les n dernières		*/
/*   lignes de début de fichier, ou de fin de fichier.						*/
/****************************************************************************/
DLLSO	short UtiLectCreateFic(
			UTI_LECT	**t,
			char		*FicRep, char *FicDat,
			DSO_xGen	*pGen,
			short		NfmtI,
			UTI_TYPI	*FmtI,
			short		Maxbuf,
			char		*ReqName,
			short		nHead,
			short		nTail)
{
	short	i,
			j,
			Nchp = NfmtI;
	
	DSO_Trace(pGen, 2,"Init Struc de Lecture Fichier:%s...\n", ReqName);
	*t	=	(UTI_LECT *)calloc(1, sizeof(UTI_LECT));
	if (!(*t)) return KO;
	(*t)->tampon	=	(char *)calloc(STBIG, sizeof(char));
	(*t)->buffer	=	(char *)calloc(STBIG, sizeof(char));
	(*t)->ReqName	=	(char *)calloc(RQNAM, sizeof(char));
	(*t)->SyncOrder	=	-1;
	/* On ne bufferise pas pour la lecture des fichiers:					*/
	/* Nb maxi d'elts valides chargés par FETCH:							*/
	(*t)->Maxbuf	=	Maxbuf;
	/* Allouer le tableau de pointeurs de structures:						*/
	/* Dans ce cas particulier, pour l'instant Nchp et NfmtI sont <=>		*/
	(*t)->Data		=	(void ***)calloc( Maxbuf, sizeof(void **));
	for (i = 0; i < Maxbuf; i++){
		(*t)->Data[i]	=	(void **)calloc(Nchp, sizeof(void *));
		/* Mise à NULL des pointeur qui seront initialisés + tard			*/
		for (j = 0; j < Nchp; j++){
			(*t)->Data[i][j]	=	NULL;
		}
	}
	/* On copie Handle en allouant la mémoire pour rendre indépendant		*/
	/* la structure de lecture du caractère autmatic ou non de la classe	*/
	/* de stockage lors de la destruction.									*/
	(*t)->Handle	=	(s_Fichier *)calloc(1, sizeof(s_Fichier));
	strcpy((*t)->Handle->nomtot, FicRep);
	strcat((*t)->Handle->nomtot, FicDat);
	(*t)->Handle->hFichier	=	fopen((*t)->Handle->nomtot, "r");
	strcpy((*t)->Handle->nomfic, FicDat);
	strcpy((*t)->Handle->nomrep, FicRep);
	if (!(*t)->Handle->hFichier){
		DSO_Erreur(
			pGen,
			"File:%s Line:%d Erreur ouverture fichier:%s\n",
			__FILE__,
			__LINE__,
			(*t)->Handle->nomfic
		);
		(*t)->status = KO;
	}else{
		/* Si on a demandé d'ignorer les nHead premières lignes, on les		*/
		/* saute:															*/
		for (i = 0; i < nHead; i++){
			if (!fgets((*t)->tampon, STBIG-1, (*t)->Handle->hFichier)){
				DSO_Erreur(
					pGen,
					"File:%s Line:%d lecture fichier:%s\n",
					__FILE__,
					__LINE__,
					(*t)->Handle->nomfic
				);
				(*t)->status = KO;
				break;
			}
		}
	}
	(*t)->nHead			=	nHead;
	(*t)->nTail			=	nTail;
	(*t)->FetchOrRead	=	ReadLine;
	(*t)->PostFetch		=	NULL;

	(*t)->UpdatOrWrit	=	UtiWrite;
	(*t)->TypeLecture	=	FICHI;
	(*t)->NfmtI			=	NfmtI;
	/* Copier le tableau d'entrée FmtI vers (*t)->FmtI sur NfmtI éléments   */
	/* Remarque: on ne copie plus l'adresse statique d'une variable externe,*/
	/* mais on alloue puis copie le contenu. Ainsi, à la destruction, il	*/
	/* faudra désallouer													*/
	(*t)->FmtI			=	FmtICopy((*t)->FmtI, FmtI, NfmtI);
	(*t)->Nchp			=	NfmtI;
	(*t)->NWarnErr		=	WARNON;
	(*t)->LWarnErr		=	WARNERR;
	(*t)->pGen			=	pGen;
	/* Recherche emplacement libre dans tableau de l'ensemble des sources:	*/
	for (i = 0; i < MAX_LECT; i++){
		if (!pGen->TbLect[i]) break;
	}
	if (i == MAX_LECT-1){
		DSO_Erreur(
			pGen,
			"File:%s Line:%d nb maxi de src Lect/Ecri (%d) dépassé !\n",
			__FILE__,
			__LINE__,
			MAX_LECT
		);
		FreeLect(*t);
		/* A garder car lorsque l'on apelle "comme souvent" FreeLect() sur	*/
		/* une addresse d'un pointeur déclaré en local dans la fonction		*/
		/* appelante de FreeLect(), on peut être tenté de récupéer/ou mettre*/
		/* à niveau le pointeur appelant.									*/
		/* et cela permet directement d'accéder à la structure de lecture	*/
		/* ainsi créee, ou bien encore, de recevoir un NULL en retour, ainsi*/
		/* qu'un KO si la construction de la structure de lecture demandée	*/
		/* échoue pour une raison X ou Y, décrite dans le fichier d'erreurs	*/
		/* module.err.														*/
		*t	=	NULL;
		return KO;	/* plus de place */
	}
	/* On a le 1er indice "réutilisable" pour stocker le pointeur:			*/
	pGen->TbLect[i]	=	(*t);
	(*t)->poslect	=	i;
	/* Nom Symbolique de la requête:										*/
	if (
		 (ReqName) &&
		 stricmp(ReqName, "none") &&
		 stricmp(ReqName, "") &&
		 stricmp(ReqName, "requete")){
		strcpy((*t)->ReqName, ReqName);
	}else{
		/* Nom par défaut de structure de lecture: ReqnamXX ou XX est le n°	*/
		/* incrémental de connection du CURSEUR correspondant:				*/
		sprintf((*t)->ReqName, "FICRead2%0.2d", (*t)->poslect);
	}
	pGen->nlect++;
	DSO_Trace(
		pGen,
		2,
		"Init Struc de Lecture Fichier:%s...ok\n",
		ReqName
	);
	if ((*t)->status != OK) return KO; else return OK;
}
/****************************************************************************/
/* Fonction de factorisation du traitement des configurations des colonnes	*/
/* d'INDEX.																	*/
/* Cette fonction est appelée en boule pour chaque colonne d'INDEX, en		*/
/* tenant compte des attributs possibles à savoir pour l'instant:			*/
/* - ASC:  tri ascendant sur la colonne courante.							*/
/* - DESC: tri descendant sur la colonne courante.							*/
/* - [:    tri ascendant sur colonne courante mais indique un traitement	*/
/*         particulier à la recherche pour borne inférieure val>= [			*/
/* - ]:    tri ascendant sur colonne courante mais indique un traitement	*/
/*         particulier à la recherche pour borne supérieure val< ]			*/
/****************************************************************************/
int ConfigIdxCols(DSO_xGen *pGen, AVLT *avl, char *ci)
{
	int j = 0;

	/* -------------------------------------------------------------------- */
	if (!stricmp(ci, "DESC")){
		/* Le champ est descendant DESC: le spécifier:						*/
		avl->modif[avl->nelt -1]	=	DESC;
		j	=	1;
	}
	/* -------------------------------------------------------------------- */
	if (!stricmp(ci, "ASC")){
		/* Le champ est ascendant ASC: le spécifier:						*/
		avl->modif[avl->nelt -1]	=	ASC;
		j	=	1;
	}
	/* -------------------------------------------------------------------- */
	if (!stricmp(ci, "[")){
		/* Le champ est ascendant en B INF: le spécifier:					*/
		avl->modif[avl->nelt -1]	=	BINF;
		j	=	1;
	}
	/* -------------------------------------------------------------------- */
	if (!stricmp(ci, "]")){
		/* Le champ est ascendant en B SUP: le spécifier:					*/
		avl->modif[avl->nelt -1]	=	BSUP;
		j	=	1;
	}
	/* -------------------------------------------------------------------- */
	/* Si j> 0, c'est un "modifier" que l'on vient de trouver.				*/
	/* Tracer l'éventuel "modifier" de la colonne précédente (qui existe	*/
	/* forcément puisque les modifiers arrivent toujours après les colonnes.*/
	/* -------------------------------------------------------------------- */
	if (j>0){
		DSO_Message(pGen, 0,"\t%s", ci);
		return FIN;
	}
	/* -------------------------------------------------------------------- */
	/* Par défaut pas de "modifier" donc ordre ASC:							*/
	/* -------------------------------------------------------------------- */
	avl->modif[avl->nelt]	=	ASC;			
	/* -------------------------------------------------------------------- */
	/* Recherche du nom de champ/colonne dans la structure de lecture		*/
	/* -------------------------------------------------------------------- */
	for (j = 0; j < avl->lec->NfmtI; j++){
		if (!stricmp(ci, avl->lec->FmtI[j].Name)) break;
	}
	/* si non trouvé j=l->NfmtI =>Erreur:						*/
	if (j == avl->lec->NfmtI){
		DSO_Erreur(
			pGen,
			"File:%s Line:%d: champ d'index:%s inexistant\n",
			__FILE__,
			__LINE__,
			ci
		);
		return KO;
	}else{
		avl->tbpos[avl->nelt]	=	j;
	}
	/* -------------------------------------------------------------------- */
	/* Ecriture du nom de colonne avant le "modifier"						*/
	/* -------------------------------------------------------------------- */
	if (avl->nelt){
		DSO_Message(pGen, 0,",\n");
	}
	DSO_Trace(pGen, 3,"\t%s", ci);
	/* -------------------------------------------------------------------- */
	/* Passer au champ d'index suivant:										*/
	/* -------------------------------------------------------------------- */
	avl->nelt++;
	return OK;
}
/****************************************************************************/
/* 58) UtiLectCreateListReq().												*/
/* Création d'un source liste mémoire: cela peut être très utile pour des	*/
/* chargements faisant appel à des tables réféentielles de taille petites	*/
/* ou moyenne.																*/
/*																			*/
/* Le chargement de la liste mémoire pourra être fait à l'aide:				*/
/* - Soit d'une LISTE dans laquelle est stockée automatiquement le SELECT	*/
/* - Soit d'un Arbre binaire dictionnaire de recherche AVL.					*/
/*																			*/
/* On pourra utiliser les fonctions de recherche rapide d'une clé dans un	*/
/* arbre: AVLFindO, ce qui permettra dans le cadre de filtres ou de règles	*/
/* de gestion, d'accéder instantanéement à toute information de l'arbre.	*/
/* Pour le reste, le fonctionnement est exactement le même que pour les		*/
/* autres types de source et on pourra les utiliser dans les synchro et		*/
/* ruptures, on aura simplement FetchOrRead=ReadList.						*/
/*																			*/
/* La liste créee par la présente fonction, l'est par la méthode NewListV,	*/
/* dans le carde du chargement automatique d'une requète dans une liste		*/
/* par la fonction "LoadTable". Du coup, la méthode StdFindO est celle		*/
/* définie pour la recherche de clés dans la liste. Cette méthode est assez	*/
/* souple car sa syntaxe est du style:										*/
/* StdFindO(FmtCols, nfmt, lst, "COLUMN_NAME", nomcol, NULL);				*/
/* Les règles de gestion qui par exemple pourraient reposer sur la			*/
/* vérification d'un code dans une petite table chargée en mémoire, seront	*/
/* simplement une recherche standarde dans la liste et retourne Ok ou KO	*/
/* selon que l'on a trouvé ou non le code (ou une clé composite).			*/
/*																			*/
/* Remarque: pour l'instant, si l'on crée une telle structure de Lecture,	*/
/* en LISTE avec SELECT, on devra ne pas oublier l'ORDER BY dans la requète	*/
/* ce qui permettra d'être sûrs que cela fonctionnera pour les SYNCHRO.		*/
/* Par contre si l'on utilise un ARBRE, on a plusq besoin d'ORDER BY, il	*/
/* suffit d'expliciter la clé composite de la façon suivante:				*/
/* (nom_champ1 [,DESC], nom_champ2 [,DESC, ...]) afin que le programme		*/
/* sache comment ordronner les données.										*/
/*																			*/
/* Exemple:																	*/
/*																			*/
/* - Requête 'DynStmt': SELECT * from guichet;								*/
/* - isavl=1 (TRUE c'est un arbre)											*/
/* - .. "LIBGUICH", "DESC", "guicht"). Signifie ordonné par libguich en		*/
/*   descendant, puis "guicht" en ascendant.								*/
/*																			*/
/* Il n'est pas obligé lorsque c'est ASC de le préciser, par contre lorsque	*/
/* l'on précise DESC, le DESC doit figurer après le nom du champ concerné	*/
/****************************************************************************/
DLLSO	int	UtiLectCreateListReq
					(
						char		*user,
						char		*pass,
						char		*base,
						UTI_LECT	**t,
						DSO_xGen	*pGen,
						char		*DynStmt,
						char		*ReqName,
						short		isavl,		/* liste si 0 et Avl si 1	*/
						...						/* liste des nom champs idx	*/
						)

{
	UTI_LECT	*f1;
	int			Retour;
	UTI_LST		*lst, *line;	/* liste chargée				*/
	AVLT		*avl;			/* ou arbre AVL si l'on préfère */
	int			i;
	char		*ci;
	NODE		*newnd;
	va_list		Marker;


	/* -------------------------------------------------------------------- */
	/* Entête de TRACE:														*/
	/* -------------------------------------------------------------------- */
	DSO_Trace(pGen, 2,"------------------------------------------------------------------------------------------------\n");
	DSO_Trace(pGen, 2,"Chargement mémoire (SGBD) ID=%s\n", ReqName);
	DSO_Trace(pGen, 2,"  ==> à partir du SELECT:%s\n", FormatteSQL(4,DynStmt));
	/* -------------------------------------------------------------------- */
	/* Bien entendu, la liste ou l'arbre binaire de recherche, doit tenir	*/
	/* en mémoire vive et donc ne pas dépasse la limite du tas (m|ca|llocs)	*/
	/* -------------------------------------------------------------------- */
	if (!isavl){
		/* ---------------------------------------------------------------- */
		DSO_Trace(pGen, 3,"  Liste linéaire UTI_LST(NO ORDER)\n");
		/* ---------------------------------------------------------------- */
		/* Chargement par LISTE:											*/
		/* ---------------------------------------------------------------- */
		*t	=	NULL;
		*t = LoadTable(pGen, &lst, user, pass, base, DynStmt, ReqName);
		/* ---------------------------------------------------------------- */
		DSO_Trace(pGen, 3,"Chargement liste ok\n");
		if (!(*t)) return KO;
		/* ---------------------------------------------------------------- */
		/* repositionner liste en début:									*/
		lst->cur=	lst->first;
		/* ---------------------------------------------------------------- */
		/* Détruire le curseur qui ne servira plus:							*/
		if (pGen->Curs[(*t)->cnx]){
			DeleteCursor(pGen, (*t)->cnx);
		}
		/* ---------------------------------------------------------------- */
		/* La structure de liste memlist, membre de UTI_LECT est Maintenant	*/
		/* renseignée.														*/
		(*t)->memlist		=	lst;
		/* ---------------------------------------------------------------- */
	}else{
		*t	=	(UTI_LECT *)calloc(1, sizeof(UTI_LECT));
		if (!*t) return KO;
		(*t)->ReqName	=	(char *)calloc(RQNAM, sizeof(char));
		(*t)->pGen		=	pGen;
		/* ---------------------------------------------------------------- */
		/* Allouer le tableau de pointeurs de structures:					*/
		(*t)->Maxbuf	=	1;	/* pour une liste, pas de tableau MAXARRAY	*/
		(*t)->Data		=	(void ***)calloc( (*t)->Maxbuf, sizeof(void **));
		for (i = 0; i < (*t)->Maxbuf; i++){
			(*t)->Data[i]	=	NULL;
		}
		/* ---------------------------------------------------------------- */
	}	
	(*t)->Maxbuf		=	1;	/* pour une liste, pas de tableau MAXARRAY	*/
	(*t)->TypeLecture	=	LISTE;
	(*t)->NWarnErr		=	WARNERR;
	(*t)->LWarnErr		=	WARNERR;
	(*t)->SyncOrder		=	-1;
	/* -------------------------------------------------------------------- */
	/* Inutile d'allouer le tableau de pointeurs de structures pour un		*/
	/* chargement par LISTE: en effet, c'est la fonction 'LoadTable'		*/
	/* qui s'en est chargé.													*/
	/* -------------------------------------------------------------------- */
	/* -------------------------------------------------------------------- */
	/* Le membre data sera rempli automatiquement par description select_dp	*/
	/* On initialise ni le tableau de bufferisation, ni les pointeurs des	*/
	/* pseudo-structures:													*/
	/* -------------------------------------------------------------------- */
	/* -------------------------------------------------------------------- */
	/* Rem: il ne faut pas gérer ICI les références n° de connexion ...		*/
	/* car l'ensemble de ces données est déjà initialisé par LoadTable		*/
	/* -------------------------------------------------------------------- */
	/* Pas de curseur à ouvrir ou à exécuter, c'est déjà chargé!!!			*/
	/* Nom Symbolique de la requête:			*/
	if ((ReqName) && stricmp(ReqName, "none") && stricmp(ReqName, "") && stricmp(ReqName, "requete")){
		strcpy((*t)->ReqName, ReqName);
	}else{
		/* ---------------------------------------------------------------- */
		/* Nom par défaut de la structure de lecture: ReqnamXX ou XX est n°	*/
		/* incrémental de connection du CURSEUR correspondant:				*/
		sprintf((*t)->ReqName, "LISTRead%0.2d", (*t)->cnx);
	}
	/* -------------------------------------------------------------------- */
	if (isavl){
		/* Recherche emplacement libre dans tableau d'ensemble des sources:	*/
		/* uniquement si AVL, car dans cas des lites on a fait un loadtable	*/
		/* et *t pointe dessus.												*/
		/* ---------------------------------------------------------------- */
		for (i = 0; i < MAX_LECT; i++){
			if (!pGen->TbLect[i]) break;
		}
		/* ---------------------------------------------------------------- */
		/* Test si on a la place dans le tableau:							*/
		if (i == MAX_LECT - 1){
			DSO_Erreur(
				pGen,
				"File:%s Line:%s Nombre Maxi de src Lect/Ecri (%d) dépassé!\n",
				__FILE__,
				__LINE__,
				MAX_LECT
			);
			FreeLect(*t);
			*t	=	NULL;
			return KO; /* plus de place */
		}
		/* ---------------------------------------------------------------- */
		/* On a le 1er indice "réutilisable" pour stocker le pointeur:		*/
		pGen->TbLect[i]	=	(*t);
		(*t)->poslect	=	i;
		pGen->nlect++;
		/* Méthode de FETCH pour les données mémoire d'un AVL:*/
		(*t)->FetchOrRead	=	BTreeLine;
		(*t)->PostFetch		=	NULL;
		/* ---------------------------------------------------------------- */
		/* Création de la structure de lecture.								*/
		/* ---------------------------------------------------------------- */
		Retour = UtiLectCreateFAuto(user, pass, base, &f1, pGen, DynStmt, ReqName);
		/* ---------------------------------------------------------------- */
		/* Tester quand même le retour de la structure de support de l'AVL	*/
		if (Retour == KO){
			DSO_Erreur(pGen, "Erreur dans la constitution de la requête\n");
			return Retour;
		}
		avl			=	(AVLT *)calloc(1, sizeof(AVLT));
		avl->fmt	=	f1->FmtI;	/* on pointe mais ne copie pas			*/
		avl->lec	=	f1;
		(*t)->avl	=	avl;
		avl->Cmp2	=	StdYCmp;
		/* ---------------------------------------------------------------- */
		/* Maintenant il faut définir l'index et donc la clé:				*/
		/* - tbpos et nelt													*/
		/* allocation: MAX_SORT_COL colonnes d'Index maxi:					*/
		avl->tbpos	=	(int *)calloc(MAX_SORT_COL, sizeof(int));
		avl->modif	=	(int *)calloc(MAX_SORT_COL, sizeof(int));
		/* ---------------------------------------------------------------- */
		DSO_Trace(pGen, 2,"------------------------------------------------------------------------------------------------\n");
		DSO_Trace(pGen, 3,"Chargement INDEX %s(\n", ReqName);
		/* ---------------------------------------------------------------- */
		va_start (Marker, isavl);
		while (1){
			ci	=	va_arg(Marker, char *);
			if (ci){
				/* -------------------------------------------------------- */
				/* Appeler la configuration des "modifiers" d'ordre de TRI:	*/
				/* -------------------------------------------------------- */
				ConfigIdxCols(pGen, avl, ci);
			}else{
				break;  /* NULL marque la fin   */
			}
		}
		va_end   (Marker);
		DSO_Message(pGen, 0,"\n\t\t\t\t)\n");

		/* ---------------------------------------------------------------- */
		/* Initialisation de la liste linéaire accompagnant l'arbre			*/
		/* binaire équilibré non balisé.									*/
		/* ---------------------------------------------------------------- */
		(*t)->memlist	=	avl->lsnodes	=
			NewListF( StdFillO, LstDellO, StdFindO );

		DSO_Trace(pGen, 2, "Chargement de données...\n");
		/* ---------------------------------------------------------------- */
		/* Parcours des données et ajout dans l'index.						*/
		/* ---------------------------------------------------------------- */
		while ((Retour =f1->FetchOrRead(f1)) == OK){
			newnd	=	(NODE *)calloc(1, sizeof(NODE));
			newnd->key	=	f1->Data[f1->Curline];
			newnd->lsdata	=	NewListV();
			if (AVLInsert(avl, newnd)!=OK){
				break;
			}
		}
		DSO_Trace(
			pGen, 2,
			"Chargement des données...ok Nombre de clés=%ld\n",
			avl->lsnodes->nb
		);
		DSO_Trace(pGen, 2,"------------------------------------------------------------------------------------------------\n");
		/* ---------------------------------------------------------------- */
		/* Initialisation des listes pour préparer un parcours éventuel des	*/
		/* données:															*/
		/* ---------------------------------------------------------------- */
		(*t)->memlist->cur	=	(*t)->memlist->first;
		if ((*t)->memlist->cur){
			line		=	(UTI_LST *)((*t)->memlist->cur->data);
			line->cur	=	line->first;
		}
		/* ---------------------------------------------------------------- */
		/* Copie des formats pour conserver les capacités de comparaison et		*/
		/* autres, puisque l'on supprime la structure initiale f1.				*/
		(*t)->NfmtI		=	f1->NfmtI;
		(*t)->Nchp		=	f1->NfmtI;
		(*t)->FmtI		=	FmtICopy((*t)->FmtI, f1->FmtI, f1->NfmtI);
		(*t)->avl->lec	=	(*t);
		(*t)->avl->fmt	=	(*t)->FmtI;
		/* 4: destruction de la structure de lecture temporaire 'f1'			*/
		/*    utilisée pour le chargement:										*/
		UtiLectDelete(f1);
		return OK;
	}else{
		(*t)->FetchOrRead	=	ListeLine;
		(*t)->PostFetch		=	NULL;
	}
	DSO_Trace(pGen, 3,"Init Struc de Lecture(1)...ok\n");
	return OK;
}
/****************************************************************************/
/* 59) UtiLectCreateListFic().												*/
/* Même fonction que "UtiLectCreateListReq" sauf que la liste mémoire		*/
/* (ou arbre selon le cas) est chargée à l'aide d'un fichier, en lisant les	*/
/* pseudos structures comme d'habitude, sauf qu'elles seront stockées dans	*/
/* une liste plutôt que dans les champs temporaires Data[] et SDat[][].		*/
/* Sinon pour le reste, cette fonction initialise une structure de lecture	*/
/* ayant les mêmes caractéristiques que "UtiLectCreateListReq".				*/
/*																			*/
/* Remarque: pour l'instant, si l'on crée une telle structure de Lecture,	*/
/* en LISTE avec FICHIER, le fichier devra être déjà trié, ce qui permettra	*/
/* d'être sûrs que cela fonctionnera pour les SYNCHRO.						*/
/* Par contre, si l'on utilise un ARBRE, le fichier est trié selon la clé	*/
/* composite passée en paramètres, ce qui permet alors d'effectuer des		*/
/* FetchOrRead(), synchro, ruptures ... sur des arbres mémoires de façon	*/
/* transparente comme avec les fichiers et selects.							*/
/* Par ailleurs, l'AVL permettra un accès instantanné à une lignes de clé	*/
/* donnée par la fonction AVLFindO() lorsque l'on voudra par exemple dans	*/
/* le cadre d'un filtre ou d'une règle de gestion.							*/
/*																			*/
/* Lorsque l'on voudra utiliser une clé composite ou non pour trier les		*/
/* données d'un fichier en entrée, qui ne serait pas déjà, il faudra passer	*/
/* en paramètres variables, après 'isavl=1', une liste de couples:			*/
/* ("nom de champ", "ASC/DESC"), ..., NULL (pour clore).					*/
/****************************************************************************/
DLLSO	int   UtiLectCreateListFic(
			UTI_LECT	**t,
			char		*FicRep, char *FicDat,
			DSO_xGen	*pGen,
			short		NfmtI,
			UTI_TYPI	*FmtI,
			short		Maxbuf,
			char		*ReqName,
			short		nHead,
			short		nTail,
			short		isavl, ...)
{
	UTI_LECT	*f1;
	int			Retour;
	UTI_LST		*lst, *line;	/* liste chargée				*/
	AVLT		*avl;			/* ou arbre AVL si l'on préfère */
	short		i;
	UTI_CEL		*newcel;
	char		*ci;
	NODE		*newnd;
	va_list		Marker;
	int			savtrc;
	
	*t	=	NULL;
	/* Sauver le niveau de traces pour le restituer + tard:					*/
	savtrc	=	pGen->traceon;
	if (!isavl){
		DSO_Trace(
			pGen,
			2,
			"Chargement Liste:%s par fichier:%s...\n",
			ReqName, FicDat
		);
	}else{
		DSO_Trace(
			pGen,
			2,
			"Chargement BTREE mémoire:%s par fichier:%s...\n",
			ReqName, FicDat
		);
	}
	/* Ne pas afficher les opérations intermédiaires:						*/
	pGen->traceon	=	0;
	*t	=	(UTI_LECT *)calloc(1, sizeof(UTI_LECT));
	if (!*t) return KO;
	/* 1: créer une structure de lecture par fichier simple comme			*/
	/*    d'habitude afin de charger la liste:								*/
	Retour	=	UtiLectCreateFic(
					&f1, FicRep, FicDat,
					pGen,
					NfmtI, FmtI, Maxbuf,
					ReqName, nHead, nTail
				);
	/* Restituer niveau trace:												*/
	pGen->traceon	=	savtrc;
	/* Si non OK, on sort:													*/
	if (Retour != OK){
		UtiLectDelete(f1);
		return Retour;
	}
	/* Initialisation à proprement parler de la structure de lecture		*/
	/* en MODE Liste de FICHIER:											*/
	(*t)->ReqName	=	(char *)calloc(RQNAM, sizeof(char));
	(*t)->pGen		=	pGen;
	(*t)->Curline	=	0;
	(*t)->Nbuf		=	0;
	/* pour une liste, 1 par un pas de tableau MAXARRAY (=1)				*/
	(*t)->Maxbuf	=	1;
	/* Allouer le tableau de pointeurs de structures:						*/
	/* Dans ce cas particulier, pour l'instant Nchp et NfmtI sont <=>		*/
	(*t)->Data		=	(void ***)calloc( (*t)->Maxbuf, sizeof(void **));
	for (i = 0; i < (*t)->Maxbuf; i++){
		(*t)->Data[i]	=	NULL;
	}
	/* Indice de la connexion/curseur correspondant:						*/
	(*t)->Handle		=	NULL;
	(*t)->WHEN			=	NULL;
	(*t)->TypeLecture	=	LISTE;
	(*t)->NfmtO			=	0;
	(*t)->FmtO			=	NULL;
	(*t)->NWarnErr		=	WARNERR;
	(*t)->LWarnErr		=	WARNERR;
	(*t)->NbLigne		=	0;
	(*t)->SyncOrder		=	-1;
	(*t)->NfmtI			=	NfmtI;
	(*t)->Nchp			=	NfmtI;
	/* Nom Symbolique de la requête/fichier:								*/
	if (
		 (ReqName) &&
		 stricmp(ReqName, "none") &&
		 stricmp(ReqName, "") &&
		 stricmp(ReqName, "requete")){
		strcpy((*t)->ReqName, ReqName);
	}else{
		/* Nom par défaut de structure de lecture: ReqnamXX ou XX est le n°	*/
		/* incrémental de connection du CURSEUR correspondant:				*/
		sprintf((*t)->ReqName, "LISTRead%0.2d", (*t)->cnx);
	}
	/* Recherche emplacement libre dans tableau d'ensemble des sources:		*/
	for (i = 0; i < MAX_LECT; i++){
		if (!pGen->TbLect[i]) break;
	}
	if (i == MAX_LECT-1){
		DSO_Erreur(
			pGen,
			"File:%s Line:%s Nombre Maxi de src Lect/Ecri (%d) dépassé!\n",
			__FILE__,
			__LINE__,
			MAX_LECT
		);
		FreeLect(*t);
		*t	=	NULL;
		return KO; /* plus de place */
	}
	/* On a le 1er indice "réutilisable" pour stocker le pointeur:			*/
	pGen->TbLect[i]	=	(*t);
	(*t)->poslect	=	i;
	pGen->nlect++;
	if (!isavl){
		(*t)->FetchOrRead	=	ListeLine;
		(*t)->PostFetch		=	NULL;

		/* Ce n'est pas un arbre AVL qu'on demande mais liste simple		*/
		/* 2: Créer/Initialiser la liste nécessaire aux chargements:		*/
		lst	=	NewListV();
		/* 3: Effectuer une boucle de lecture pour renseigner la liste:		*/
		while ((Retour =f1->FetchOrRead(f1)) == OK){
			newcel = AppendCelS( f1, lst);
		}
		/* repositionner en début:											*/
		lst->cur	=	lst->first;
		/* La structure de liste memlist, membre de UTI_LECT est			*/
		/* Maintenant renseignée.											*/
		(*t)->memlist	=	lst;
	}else{
		(*t)->FetchOrRead	=	BTreeLine;
		(*t)->PostFetch		=	NULL;

		/* Ce n'est pas une liste que l'on demande mais un arbre AVL		*/
		/* qui a l'avantage de permettre de créer un index ordonné même si	*/
		/* le fichier en entrée ne l'est pas.								*/
		avl			=	(AVLT *)calloc(1, sizeof(AVLT));
		avl->fmt	=	f1->FmtI;	/* on pointe mais ne copie pas			*/
		avl->lec	=	f1;
		(*t)->avl	=	avl;
		avl->Cmp2	=	StdYCmp;
		/* Maintenant il faut définir l'index et donc la clé:				*/
		/* - tbpos et nelt													*/
		/* allocation: MAX_SORT_COL colonnes d'Index maxi:							*/
		avl->tbpos	=	(int *)calloc(MAX_SORT_COL, sizeof(int));
		avl->modif	=	(int *)calloc(MAX_SORT_COL, sizeof(int));

		/* ---------------------------------------------------------------- */
		DSO_Trace(pGen, 3,"Chargement INDEX %s(\n", ReqName);
		/* ---------------------------------------------------------------- */
		va_start (Marker, isavl);
		while (1){
			ci	=	va_arg(Marker, char *);
			if (ci){
				/* -------------------------------------------------------- */
				/* Appeler la configuration des "modifiers" d'ordre de TRI:	*/
				/* -------------------------------------------------------- */
				ConfigIdxCols(pGen, avl, ci);
			}else{
				break;  /* NULL marque la fin   */
			}
		}
		va_end   (Marker);
		DSO_Message(pGen, -4,")\n");
		/* ---------------------------------------------------------------- */
		/* On initialise la liste linéaire ordonnée à une liste vide		*/
		/* celle-ci sera ensuite remplie au fur et à mesure du remplissage	*/
		/* de l'AVL.														*/
		/* Ainsi la méthode 'ListeLine' sera valable à la fois pour les		*/
		/* listes "normales" et pour les arbres AVL.						*/
		/* avl->lsnode aura alors la même adresse que t->memlist.			*/
		/* Par contre, à la destrcution des objets, il faudra faire			*/
		/* attention à ne pas libérer 2 fois la même liste.					*/
		(*t)->memlist	=	avl->lsnodes	=
			NewListF( StdFillO, LstDellO, StdFindO );
		
		/* ---------------------------------------------------------------- */
		/* 3: Effectuer une boucle de lecture pour renseigner AVL:			*/
		/* ---------------------------------------------------------------- */
		while ((Retour =f1->FetchOrRead(f1)) == OK){
			/* création d'un Node à insérer:								*/
			newnd	=	(NODE *)calloc(1, sizeof(NODE));
			/* On fait juste pointer 'key' sur pseudo structure "volatile"	*/
			/* à charge pour AVLInsert de copier physiquement les contenus	*/
			/* des pseudo-structures dans les listes de lignes associées à	*/
			/* chaque clé:													*/
			newnd->key	=	f1->Data[f1->Curline];
			/* On initialise la liste des lignes sous clé (vide):			*/
			newnd->lsdata	=	NewListV();
			/* remarque: c'est seulement ->key qui sert aux comparaisons	*/
			/* d'insertion. ->data est en fait identique à key tant que on	*/
			/* stocke des mono-lignes sur une clé.							*/
			/* Insertion de la feuille dans l'arbre AVL dans l'ordre de la	*/
			/* clé composite:												*/
			if (AVLInsert(avl, newnd)!=OK){
				break;
			}
		}
		/* Initialisation des listes pour préparer un parcours éventuel des	*/
		/* données:															*/
		(*t)->memlist->cur	=	(*t)->memlist->first;
		if ((*t)->memlist->cur){
			line		=	(UTI_LST *)((*t)->memlist->cur->data);
			line->cur	=	line->first;
		}
		
		DSO_Trace(
			pGen,
			2,
			"Chargement BTREE depuis fichier ok...\n"
		);
	}
	/* Copie des formats pour conserver les capacités de comparaison et		*/
	/* autres, puisque l'on supprime la structure initiale f1.				*/
	(*t)->FmtI		=	FmtICopy((*t)->FmtI, f1->FmtI, f1->NfmtI);
	(*t)->avl->lec	=	(*t);
	(*t)->avl->fmt	=	(*t)->FmtI;
	/* 4: destruction de la structure de lecture temporaire 'f1'			*/
	/*    utilisée pour le chargement:										*/
	UtiLectDelete(f1);
	/* Sortir OK															*/
	return OK;
}
/****************************************************************************/
/* Ajout de newclé dans l'arbre AVL secondaire. En effet, on est sûr que	*/
/* newcle->fpos n'est pas représenté dans l'AVL secondaire qui sert de		*/
/* buffer, puisque l'on vient de le créer.									*/
/* il est donc inutile de le recherche avant de l'insérer.					*/
/****************************************************************************/
int AddSecondaryKey(AVLT *avl, FNODE *newcle)
{
	NODE	*minic;
	int		rt;
	long	**pp, *pl;
	UTI_CEL	*celi;

	pp		=	(long **)calloc(1, sizeof(long *));
	pl		=	(long *) calloc(1, sizeof(long));
	pp[0]	=	pl;
	*pl		=	newcle->fpos;

	/* L'offset n'est pas présent=>l'ajouter dans le mini AVL après	*/
	/* avoir lu le FNODE:											*/
	minic			=	(NODE *) calloc(1, sizeof(NODE));
	minic->key		=	pp;
	minic->lsdata	=	NewListV();
	minic->lsdata->fill = SmplFillO;
	minic->lsdata->dell	= SmplDellO;

	/* Insertion dans l'arbre AVL secondaire.								*/
	/* Cette insertion provoque l'(ajout dans la liste d'attributs du NODE	*/
	/* minic, le FNODE correspondant et ordonné par offset dans le fichier	*/
	/* temporaire, ce qui permettra à chaque fois que l'on aura besoin d'un	*/
	/* FNODE de recherche par offset si il est répertorié dans l'AVL		*/
	/* seoncdaire.															*/
	rt = AVLSmplInsert(newcle, avl, minic);

	/* MAIS il est en + intelligent d'ajouter à la liste des attributs de	*/
	/* l'offest, outre le FNODE, en fin de liste, la copie de la pseudo-	*/
	/* structure, qui permettra ainsi, lorsque l'on retrouvera un FNODE dans*/
	/* l'arbre par son offset, d'éviter un FetchOrRead supplémentaire.		*/
	/* On ajoute donc en +, en seconde et dernière position de la liste		*/
	/* d'attributs du NODE*, et après le FNODE*, la pseudo structure de		*/
	/* l'AVL primaire, soit avl->lec->Data, dont on fait une copie physique	*/
	/*psd	=	CopyPseudoStru(avl->lec);*/
	/* Ajout en 2nde position de la pseudo-structure						*/
	/*celi	=	AppendCelS(psd, minic->lsdata);*/
	celi	=	AppendCelO(SmplFillO, avl->lec->Data[0], minic->lsdata);
	avl->lec->Data[0] = NULL;

	return rt;
}
/****************************************************************************/
/****************************************************************************/
long	AppendFcle(FILE *ftmp, FNODE *newcle)
{
	size_t	nwrite;
	long	retour;

	/* Tous les pointeurs sont déjà à NULLF Sauf le champ LsA qui doit être	*/
	/* initialisé à 0 car il ne symbolise pas un emplacement de fichier		*/
	/* ou pseudo-pointeur NULLF.											*/
	
	/* newcle->lsdata est déjà renseigné avec l'Offset de la nouvelle liste	*/
	/* vide et créée juste avant l'appel de la courante fonction.			*/
	/* Donc on le laisse inchangé.											*/
	/* Idem pour newcle->p qui est renseigné soit avec NULLF soit avec		*/
	/* offset (père).														*/

	/* Seek END avant l'écriture du nouvel objet newcle:					*/
	if (fseek( ftmp, 0, SEEK_END ) == OK){
		/* Ecrire le Node en fin de fichier:								*/
		retour	=	ftell(ftmp);
		/* On stocke le ftell de this dans l'objet qui stocke ainsi sa		*/
		/* propre position dans le fichier.									*/
		newcle->fpos	=	retour;
		/* Ecriture du FNODE:												*/
		nwrite = fwrite(newcle, sizeof(FNODE), (size_t)1, ftmp);
		/* Retourner la position de départ du FNODE écrit:					*/
		return(retour);
	}else{
		return NULLF;
	}
}
/****************************************************************************/
/* Cette fonction effectuer la création d'une nouvelle liste dans le fichier*/
/* temporaire du tri.														*/
/* La liste est initialisée une seule fois dans l'appelant et est passée à	*/
/* la présente fonction. En retour, on a l'offset de fichier correspondant	*/
/* à la liste.																*/
/****************************************************************************/
long FNewListV( FILE *ftmp, UTI_FLST *newlst)
{
	size_t		nwrite;
	long		retour;

	memset(newlst, NULLF, sizeof(UTI_FLST));
	newlst->nb	=	0;

	/* Seeker en END file:								*/
	if (fseek( ftmp, 0, SEEK_END ) == OK){
		/* Ecrire la Liste vide en fin de fichier:		*/
		retour	=	ftell(ftmp);
		nwrite = fwrite( newlst, sizeof(UTI_FLST), (size_t)1, ftmp);
		/* Retourner offset position début de liste,	*/
		/* à savoir position de fin de fichier avant	*/
		/* l'écriture de la liste.						*/
		return retour;
	}else{
		/* Seek Error retourner l'équivalent de NULL	*/
		/* pointer: C'est l'offset par rapport au début	*/
		/* de fichier (SEEK_SET) qui vaut -1, donc		*/
		/* une erreur car on ne peut faire début-1		*/
		return NULLF;
	}	
}
/****************************************************************************/
/* Effetue la création d'une UTI_CEL en fin de fichier, ainsi que la mise	*/
/* à jour de la liste 'newcle->lsdata en fichier aussi.						*/
/* Les champs first, last, cur, nb sont touchés par la fonction et doivent	*/
/* être mise à jour avant la récriture de la liste.							*/
/* Pour les performances, il est mieux mettre àjour la liste AVANT de créer	*/
/* la cellule, car dans ce dernier cas le pointeur de fichier continue à	*/
/* pointer sur la fin de fichier, évitant de faire une 'fseek' la fois		*/
/* prochaine pour se repositionner en fin de fichier.						*/
/****************************************************************************/
long	FAppendCelS( UTI_LECT *lect, FNODE *newcle, FILE *ftmp, UTI_FLST *newlst, long key)
{
	size_t		nwrite;
	UTI_FLST	lst;
	UTI_FCEL	newc, last;
	long		pnewc = NULLF,
				plast = NULLF;
	long		plst	=	newcle->lsdata;

	/* RàZ liste temporaire en vue de fread:								*/
	memset(&newc,   NULLF, sizeof(UTI_FCEL));

	/* -------------------------------------------------------------------- */
	/* Seeker en END file, emplacement de l'ajout:							*/
	if (fseek( ftmp, 0, SEEK_END ) == OK){
		/* Position de début de la nouvelle cellule dans le fichier:		*/
		/* égal à la fin courante du fichier.								*/
		pnewc = ftell(ftmp);

		/* ---------------------------------------------------------------- */
		/* Lecture de la liste:												*/
		/* Se positionner sur début de liste correspondante à la cellule à	*/
		/* attacher. Cette liste est déjà écrite dans le fichier.			*/
		/* Il suffit de récupérer sa position dans 'newcle'					*/
		/* Remarque: on ne lit la liste que si le pointeur newlst est NULL.	*/
		/* si il n'est pas NULL, cela signifie que l'on utilise la liste	*/
		/* nouvelle qui est déjà renseignée en entrée.						*/
		/* Ainsi, dans le cas le + fréquent (une seule ligne sous la clé et	*/
		/* une nouvelle liste, on n'aura pas à effectuer un fseek+ un fread	*/
		/* mais seulement un fseek et un fwrite en fin pour la mise à jour.	*/
		/* ---------------------------------------------------------------- */
		if (!newlst){
			fseek( ftmp, plst, SEEK_SET);
			/* Récupérer les infos sur la liste fichier à l'adresse 'lst':		*/
			fread(&lst, sizeof(UTI_FLST), 1, ftmp);
			newlst	=	&lst;
		}

		/* ---------------------------------------------------------------- */
		/* Mise à jour des infos liste fichier et relation first last cur:	*/
		if (newlst->nb){
			/* ------------------------------------------------------------ */
			/* Il y a des éléments donc à la fois un first et un last:		*/
			/* Lire les cellules 'lst->last' et 'lst->first' puis les mettre*/
			/* à jour avant de les ré écrire.								*/
			/* ------------------------------------------------------------ */

			/* ------------------------------------------------------------ */
			/* Last: positionnement dans le fichier:						*/
			fseek(ftmp,  newlst->last, SEEK_SET);
			plast = ftell(ftmp);
			/* Lecture de la dernière cellule de la liste:					*/
			fread(&last, sizeof(UTI_FCEL),  1, ftmp);
			/* ------------------------------------------------------------ */


			/* Faire pointer key sur la première ligne sous la clé			*/
			/* l'ensemble des lignes pseudo-struc de même valeur d'index	*/
			/* partagent en commun l'offset du début de ligne de la 1ère	*/
			/* ligne rencontrée ayant pour valeur de clé la valeur de la	*/
			/* liste. Par contre, chaque cellule de la liste des valeurs	*/
			/* d'index sous une valeur de clé précise, pointe sur le début	*/
			/* de chaque ligne successivement rencontrées avec la même		*/
			/* valeur de clé.												*/
			/* DONC toutes les clés portée par la liste ont la même valeur	*/
			/* 'key'. Cela permet pour renseinger 'newcle->key', d'utiliser	*/
			/* aussi bien la cellule 'first' que la cellule 'last' de la	*/
			/* liste. Du coup cela économise la lecture de 'first' qui		*/
			/* devient inutile.												*/
			newcle->key		=	last.data;			

			/* Remarque: si la liste est vide, newcle->key est déjà sencé	*/
			/* être renseigné avec l'offset de la 1ère ligne rencontrée		*/
			/* dans le fichier source pour cette valeur de clé.				*/
			/* ce travail est déjà fait par:								*/

			/* ------------------------------------------------------------ */
			/* Mise à jour de last->next dans la cellule avec position de	*/
			/* la nouvelle cellule, non déjà écrite mais identifié par sa	*/
			/* position en fin de fichier 'pnewc'.							*/
			/* ------------------------------------------------------------ */
			last.next	=	pnewc;
		}else{
			/* Il n'existe pas encore d'éléments:							*/
			/* On ne peut pas lire lst.first car vide:						*/
			/* C'est la nouvelle cellule qui tient lieu de first:			*/
			newlst->first	=	pnewc;
		
			/* Faire pointer key sur la première ligne sous la clé, en lui	*/
			/* donnant la position dans le fichier "Source" cette fois-ci	*/
			/* c'est à dire le fichier d'origine à trier et non le fichier	*/
			/* temporaire où on stocke l'index.								*/
			/* MAIS newcle->key est déjà positionné sur l'addresse de la	*/
			/* ligne puisque cela a été fait juste après le FetchOrRead dans*/
			/* la boucle principale de lecture.								*/
			/* newcle->key		=	newc.data;								*/

			/* pas encore d'éléments, donc newc->data est mis à jour avec	*/
			/* newcle->key qui est le premier offset (donc la 1ère ligne)	*/
			/* correspondant à la valeur de clé.							*/
		}
		/* newc->data, contrairement à newcle->key, n'est pas la 1ère		*/
		/* occurence de la sous-liste des champs composites d'index			*/
		/* débouchants sur une liste de "datas" (pseudos-strucs) de même clé*/
		/* mais réellement l'offset de début de ligne, dans le fichier		*/
		/* source de la pseudo structure au complet dont la ligne est à		*/
		/* placer dans l'index.												*/
		newc.data	=	key;
		/* ------------------------------------------------------------ */
		/* Mise à jour de newc->prec avec l'ancien dernier de la liste	*/
		/* ------------------------------------------------------------ */
		newc.prec	=	plast;
		/* Mise à jour des Offsets courants, de fin etc ...					*/
		newlst->last	=	newlst->cur	=	pnewc;
		/* Un élément de plus:												*/
		newlst->nb++;

		/* ---------------------------------------------------------------- */
		/* Ecrire la Nouvelle cellule:										*/
		/* Ecrire la cellule màj en fin de fichier:							*/
		fseek(ftmp,  pnewc, SEEK_SET);
		nwrite	=	fwrite(&newc, sizeof(UTI_FCEL), 1, ftmp);
		/* ---------------------------------------------------------------- */

		/* ---------------------------------------------------------------- */
		/* Ecrire (MàJ) la dernière cellule:								*/
		if (plast != NULLF){
			/* Ecrire la mise à jour de last:								*/
			fseek(ftmp,  plast, SEEK_SET);
			nwrite	=	fwrite(&last, sizeof(UTI_FCEL), 1, ftmp);
		}
		/* ---------------------------------------------------------------- */

		/* ---------------------------------------------------------------- */
		/* Ecrire la mise à jour de lst:									*/
		fseek(ftmp,  plst, SEEK_SET);
		nwrite	=	fwrite(newlst, sizeof(UTI_FLST), 1, ftmp);
		/* ---------------------------------------------------------------- */
	}
	return pnewc;
}
/****************************************************************************/
/* 161) AVLInsert().														*/
/* Insertion d'une clé dans l'arbre AVL.									*/
/* Remarque: pour l'instant on ne crée pas de fonction pour détruire une clé*/
/* car on a seulement besoin d'une fonction d'insertion et une de recherche	*/
/* Comme on détruit tout l'arbre d'un coup, on a pas eu besoin de créer une	*/
/* fonction de destruction d'une simple clé. On le fera que si le besoin se	*/
/* présente.																*/
/* Par contre, dans la version plus complète, développée aupparavant chez	*/
/* moi, comme il y a aussi des fonctionalités de tris externes rapides pour	*/
/* les tris de fichiers de gros volume par monotonies/tas qui nécessitent	*/
/* l'accès à des fonctions de destruction de clés dans des AVL, on			*/
/* récupérera ultérieurement une fonction DelKey() pour les AVL en même		*/
/* temps qu'une fonction FAST-FILE-External SORT.							*/
/****************************************************************************/
DLLSO	int   AVLInsert(AVLT *avl, NODE *newcle)
{
	int		cmp;
	NODE	*X = NULL,
			*Y = NULL,
			*Z = NULL,
			*V = NULL,
			*W = NULL,
			*u, *x, *v, *clecur = avl->root;
	
	/* Initialement, le nouvelle clé est un arbre AVL vide et donc de		*/
	/* hauteur zéro.														*/
	newcle->LsA	=	0;

	/* Préciser le MODE pour les "modifiers" spéciaux différent en recherche*/
	avl->MODE	=	AVLEDIT;
	/* La première partie consiste soit:									*/
	/* - à insérer la seule est unique clé, car l'arbre est vide.			*/
	/* - à rechercher en effectuant la descente la feuille en dessous de	*/
	/*   laquelle on devrait logiquement placer la nouvelle.				*/
	
	/* Insertion de le seule et unique clé car l'AVL est vide:				*/
	if (!clecur){
		/* Pas de racine:													*/
		/* - la racine s'initialise avec la nouvelle clé:					*/
		avl->root = newcle;
		/* La valeur de newcle (newcle->LsA==0) est déjà bonne car déjà		*/
		/* initialisé à 0 par défaut (pas d'instruction).					*/
		
		/* Ajout de la ligne à la liste des lignes de la clé				*/
		AppendCelS( avl->lec, newcle->lsdata);
		/* On remplace le contenu de newcle->key qui est volatile par sa	*/
		/* copie, crée et ajoutée dans lsdata:								*/
		newcle->key = newcle->lsdata->first->data;
		
		/* Ajout de la liste de pseudo_structures à la liste générale triée:*/
		/* on met le pointeur de cellule ainsi crée dans refcel, ce qui		*/
		/* permettra de lier le node à la cellule de la liste générale triée*/
		newcle->refcel  =
			AppendCelO(
				SmplFillO,
				newcle->lsdata,
				avl->lsnodes		/* liste générale triée */
			);
		/* La racine est "renseignée":										*/
		avl->NbCles++;
		return OK;
	}
	/* Rechercher ne effectuant "descente" la feuille en dessous de laquelle*/
	/* on devrait logiquement placer la nouvelle:							*/
	while (1){
		/* Si la méthode de comparaison n'a pas été défini=> KO				*/
		if (!avl->Cmp2) return KO;
		/* exécution de la comparaison entre les 2 clés:					*/
		/* l'instruction suivante correspond à if newcle>clecur				*/
		/* et cmp est alors rempli avec SYNCHRO (les 2 ont même valeur pour	*/
		/* tous les champs comparés).										*/
		/* SYNCSUP: newcle < clecur											*/
		/* SYNCINF: newcle > clecur											*/
		cmp =
			(*avl->Cmp2)(
				avl,		/* Format des champs	*/
				newcle->key,/* clé d'insertion		*/
				clecur->key	/* clé de comparaison	*/
			);
		if (cmp == SYNCINF){
			/* La clé à insérer est supérieure à la clé courante:			*/
			if (clecur->fd){
				/* Ou bien on progesse vers la Droite:						*/
				clecur = clecur->fd;
			}else{
				/* Ou bien on a trouvé la feuille terminale:				*/
				/* Insérer la feuille au bon endroit:						*/
				clecur->fd = newcle;
				newcle->p = clecur;
				break;
			}
		}else if(cmp == SYNCSUP){
			/* La clé à placer est plus petite que la clé courante:			*/
			if (clecur->fg){
				/* Ou bien on progesse vers la Gauche:						*/
				clecur = clecur->fg;
			}else{
				/* Ou bien on a trouvé la feuille terminale:				*/
				/* Insérer la feuille au bon endroit:						*/
				clecur->fg = newcle;
				newcle->p = clecur;
				break;
			}
		}else{
			/* La clé passé en entrée existe déjà: c'est pour l'instant une	*/
			/* erreur. Par la suite, on gérera une liste  d'objets dont la	*/
			/* clé est égale au lieu de ne permettre qu'un seul objet sous	*/
			/* une clé donnée. Pour l'instant, on se contente de retourner	*/
			/* KO sans insérer la clé. Elle est donc ignorée.				*/
			
			/* Ajout de la ligne à la liste des lignes de la clé. ICI, on	*/
			/* utilise 'clecur' et nonn 'newcle', car la valeur de clé		*/
			/* existe déjà et est "sous" 'clecur': on aura ainsi une ligne	*/
			/* de + pour cette valeur de clé (cela correspond en fait à un	*/
			/* index non unique).											*/
			AppendCelS( avl->lec, clecur->lsdata);
			
			/* clecur->key qui est déjà renseigné représente la clé.		*/
			/* Remarque: inutile de mettre à jour clecur->refcel, puisque	*/
			/* c'est déjà fait:												*/

			/* Mais du coup, il est nécessaire de détruire newclé:			*/
			DeleteListe(newcle->lsdata, NULL);
			free(newcle);

			NbDbls++;
			return OK;
		}
	}
	avl->NbCles++;
	/* L'insertion s'est bien passée, mettre à jour niveau de 2 derniers	*/
	/* nodes du chemin d'insertion, c'est à dire 's' (clecur) et newcle:    */
	/* La nouvelle feuille crée possède initialement clecur->LsA			*/
	/* comme niveau, puisque fils gauche de clecur:							*/
	newcle->LsA = 0;
	/* clecur va voir clecur->LsA augmenter de 1:							*/
	/* +1 comme niveau, puisque fils gauche de clecur:						*/
	clecur->LsA = 1;
	
	/* La Seconde étape consiste à remonter au node 'x' tel que soit:		*/
	/* - U : Sous-Arbre Gauche de x (AVL si l'insertion a eu lieu à droite)	*/
	/* - Z : Sous-Arbre Droite de x (AVL si l'insertion a eu lieu à gauche)	*/
	/* Alors ABS(U->LsA - Z->LsA) > 1, soit -2 ou 2:						*/

	/* Si un tel node existe, on va effectuer 1 ou 2 rotations pour			*/
	/* rééquillibrer l'arbre AVL, selon que l'insertion a eu lieu à Gauche  */
	/* ou bien à droite de 'x'												*/

	/* On peut partir bien entendu de la dernière valeur de clecur.			*/
	/* Remontée du chemin d'insertion:										*/
	/* Remarque: l'arbre à l'endroit de l'insertion, formé par 'clecur', et */
	/* 'newcle' est formcément AVL car il ne peut y avoir +2-2 de différence*/
	/* tout au bout du sous arbre (on a soit 1 ou -1):						*/
	x = clecur->p;
	u = clecur;
	v = newcle;

	/* Ajout de la ligne à la liste des lignes de la clé. On utilise donc   */
	/* dans le cas présent 'newcle' et non 'clecur', car on ne tombe pas sur*/
	/* une valeur de clé existant déjà.										*/
	AppendCelS( avl->lec, newcle->lsdata);

	/* Eviter que l'onait une copie physique à la fois de Key et des		*/
	/* pseudo-strucures de contenu dans lsdata car en effet, la 1ère pseudo */
	/* est identique à key.													*/
	/* Ainsi le 'AppendCelS copie physiquement les pseudo-structures dans   */
	/* la liste, et key pointe sur le 1er élement, ce qui évite de doubler  */
	/* toutes les pseudo-structures en mémoire dans l'arbre.				*/
	/* On fait juste pointer key sur le 1er elt de la liste:				*/
	newcle->key = newcle->lsdata->first->data;
	
	/* Mise à jour de la référence à la cellule de la liste générale triée  */
	/* et linéaire stockée dans AVLT:										*/
	if (clecur->fg == newcle){
		/* Insertion a eu lieu à gauche=> InsBef (before):					*/
		newcle->refcel  =
			InsBef(
				avl->lsnodes,	/* liste générale Nodes triés	*/
				clecur->refcel,
				newcle->lsdata
			);
	}else{
		/* Insertion a eu lieu à droite=> InsAft (after):					*/
		newcle->refcel  =
			InsAft(
				avl->lsnodes,
				clecur->refcel,
				newcle->lsdata
			);
	}
	/* Boucle de rééquillibrage de l'arbre AVL:								*/
	while (x){
		if ((!x->fg) ||
			(!x->fd) ||
			(abs(x->fg->LsA - x->fd->LsA) > 1)){
			/* On a un décalage de 2 en hauteur des 2 sous arbres de x:		*/
			if (x->fg == u){
				/* le sommet 'u' est à gauche de 'x':						*/
				if (u->fg == v){
					/* L'insertion s'est faite à gauche de 'u': effectuer   */
					/* une rotation simple Droite:							*/
					/* On rétablit équillibre en effectuant simple Rotation */
					/* Droite: Soit:										*/
					/* - 'x' le Node 'clecur' présent.						*/
					/* - 'u' le Fils Gauche de 'x'							*/
					/* - 'X' le sous-arbre Gauche de 'u'					*/
					/* - 'Y' le sous-arbre Droite de 'u'					*/
					/* - 'Z' le sous-arbre Droite de 'x'					*/
					X = u->fg;	/* Sous Arbre Gauche de 'u'					*/
					Y = u->fd;	/* Sous Arbre Droite de 'u'					*/
					Z = x->fd;	/* Sous Arbre Droite de 'x'					*/
					
					/* Il faut mettre à jour relations entre u et son père  */
					/* qui ne sont plus valables: pour cela, à priori		*/
					/* il suffit de faire pointer u->p sur x->p et			*/
					/* symétriquement pour la relation père-fils.			*/
					u->p = x->p;
					if (x->p){
						if (x->p->fg == x){
							x->p->fg = u;
						}else{
							x->p->fd = u;
						}
					}else{
						avl->root = u;
					}
					/* Effectuer la rotation droite revient à faire:		*/
					/* u->fd devient 'x', donc x->p devient 'u'.			*/
					/* x->fg devient 'Y', donc Y->p devient 'X'				*/
					u->fd = x;	x->p = u;
					x->fg = Y;	if (Y) Y->p = x;
					/* Mise à jour des informations de niveau:				*/
					/* -Les niveaux du sous-arbre X, ont étés incrémentés en*/
					/*  remontant et sont bons.								*/
					/* -La rotation simple droite a fait remonter sommet 'u'*/
					/*  qui passe du niveau h-1 au niveau h.				*/
					/*  Mais ce niveau a déjà été incrémenté en remontant   */
					/*  puisque 'u' est fils gauche de 'x'.					*/
					/*  il n'y a donc pas besoin de le modifier.			*/

					/* -La rotation a également fait descendre le sommet 'x'*/
					/*  qui passe du niveau h au niveau 'h-1'.				*/
					/*  Mais comme 'x' a été incrémenté en remontant il est */
					/*  actuellement à 'h+1', il faut donc le décrémenter de*/
					/*  2.													*/
					/* -Le sous-arbre 'Y' anciennement fils droit de 'u' et */
					/*  maintenant fils gauche de 'x' a une profondeur		*/
					/*  inchangée.											*/
					/* -Le sous-arbre 'Z', anciennement fils droit de 'x' et*/
					/*  toujours fils droit de 'x', a une profondeur qui    */
					/*  reste bonne du fait de la rotation.					*/
					/* En conclusion, on ne modifie que la profondeur du    */
					/* sommet 'x'.											*/
					x->LsA --;
					break;
				}else{
					/* Insertion à droite de 'u': double rotation droite    */
					X = u->fg;		/* Sous Arbre Gauche de 'u'             */
					V = v->fg;		/* Sous Arbre Droite de 'u'             */
					W = v->fd;
					Z = x->fd;		/* Sous Arbre Droite de 'x'             */
					v->p = x->p;
					if (x->p){
						if (x->p->fg == x){
							x->p->fg = v;
						}else{
							x->p->fd = v;
						}
					}else{
						avl->root = v;
					}
					/* Rotation double Droite:								*/
					v->fg = u;	u->p = v;
					v->fd = x;	x->p = v;
					u->fd = V;	if (V) V->p = u;
					x->fg = W;	if (W) W->p = x;
					
					/* Mise à jour des niveaux:								*/
					/* 'x' doit être décrémenté de 2:						*/
					x->LsA--;
					/* 'u' doit être décrémenté de 1:						*/
					u->LsA--;
					/* 'v' doit être incrémenté de 1:						*/
					v->LsA++;
				}
			}else{
				/* le sommet 'u' est à droite de 'x':						*/
				if (u->fd == v){
					/* L'insertion s'est faite à Droite de 'u': effectuer   */
					/* une rotation simple Gauche:							*/
					/* On rétablit équillibre en effectuant simple Rotation */
					/* Gauche: Soit:										*/
					X = x->fg;
					Y = u->fg;
					Z = u->fd;
					u->p = x->p;
					if (x->p){
						if (x->p->fg == x){
							x->p->fg = u;
						}else{
							x->p->fd = u;
						}
					}else{
						avl->root = u;
					}
					u->fg = x;	x->p = u;
					x->fd = Y;	if (Y) Y->p = x;
					/* Mise à jour des niveaux:								*/
					x->LsA--;
				}else{
					/* Insertion à droite de 'u': double rotation gauche    */
					X = x->fg;	V = v->fg;
					W = v->fd;	Z = u->fd;
					v->p = x->p;
					if (x->p){
						if (x->p->fg == x){
							x->p->fg = v;
						}else{
							x->p->fd = v;
						}
					}else{
						avl->root = v;
					}
					/* Rotation double à Gauche:							*/
					v->fg = x;	x->p = v;
					v->fd = u;	u->p = v;
					u->fg = W;	if (W) W->p = u;
					x->fd = V;	if (V) V->p = x;
					/* Mise à jour des niveaux:								*/
					x->LsA--;
					u->LsA--;
					v->LsA++;
				}
			}
			return OK;
		}else{
			/* Incrémentation du niveau sous Arbre: chaque sommet parcouru	*/
			/* Fait augmenter niveau de l'arbre père, ainsi que arbre fils	*/
			if (x->LsA < u->LsA+1) x->LsA = (short)(u->LsA+1);
		}
		/* L'arbre est toujours AVL, remonter:								*/
		x = x->p;
		u = u->p;
		v = v->p;
	}
	return OK;
}
/****************************************************************************/
/* Autre méthode d'insertion de clé dans un arbre AVL.						*/
/* Contrairement à la méthode AVLInsert, qui est dédiée à l'insertion dans	*/
/* un AVL, MAIS en partant de pseudo structures et qui exige que la nouvelle*/
/* donnée à insérer se trouve dans la structure de lecture 'avl->lec', la	*/
/* présente méthode, prend comme valeur de clé un LONG.						*/
/* Celui-ci est stocké dans le membre 'key' de la structure NODE, mais sous	*/
/* forme d'un void** qui est en fait un long**. La clé est alors dans:		*/
/* key[0]  à CASTER en long.												*/
/*																			*/
/* Par ailleurs, on a comme dans l'autre méthode, une liste de valeurs ou	*/
/* "lignes" stockées sous chaque valeur de clé, MAIS, le type des objets	*/
/* stockés dans ces listes, n'est pas forcément une pseudo-structure.		*/
/* Cela peut être n'importe quel type de données, sous forme d'un pointeur	*/
/* void. Dans le cas de l'arbre AVL "mini", servant aux tris de fichiers,	*/
/* cette liste stocke des FNODE*, qui sont les références aux NODES fichiers*/
/* correspondant au "long" stocké dans la clé, ce long étant en fait		*/
/* l'offset de ce FNODE dans le fichier temporaire de tri.					*/
/*																			*/
/* Remarque: la clé, même si dans le cas des FNODES et des tris de fichiers	*/
/* est une clé simple avec juste un double, pourrait tous à fait être		*/
/* composite puisqu'elle est stockée sous forme de void**.					*/
/* Il suffit que les membre avl->tbpos, avl->nelt et avl->fmt soient duement*/
/* initialisés, avec une méthode de comparaison stockée dans le pointeur	*/
/* avl->Cmp2 du type StdYCmp().												*/
/****************************************************************************/
int	AVLSmplInsert(FNODE *fadd, AVLT *avl, NODE *newcle)
{
	int		cmp;
	NODE	*X	=	NULL,
			*Y	=	NULL,
			*Z	=	NULL,
			*V	=	NULL,
			*W	=	NULL,
			*u,	*x,	*v,
			*clecur	=	avl->root;

	/* Initialement, le nouvelle clé est un arbre AVL vide et donc de		*/
	/* hauteur zéro (constructeur).											*/
	newcle->LsA	=	0;
	/* Préciser le MODE pour les "modifiers" spéciaux différent en recherche*/
	avl->MODE	=	AVLEDIT;

	/* La première partie consiste soit:									*/
	/* - à insérer la seule est unique clé, car l'arbre est vide.			*/
	/* - à rechercher en effectuant la descente la feuille en dessous de	*/
	/*   laquelle on devrait logiquement placer la nouvelle.				*/

	/* Insertion de le seule et unique clé car l'AVL est vide:				*/
	if (!clecur){
		/* Pas de racine:													*/
		/* - la racine s'initialise avec la nouvelle clé:					*/
		avl->root	=	newcle;
		/* La valeur de newcle (newcle->LsA==0) est déjà bonne car déjà		*/
		/* initialisé à 0 par défaut (pas d'instruction).					*/
		
		/* Ajout de la ligne à la liste des lignes de la clé				*/
		AppendCelS( fadd, newcle->lsdata);

		/* Ajout du NODE à la liste générale des NODES triés par offset des*/
		/* FNODES:															*/
		/* on met le pointeur de cellule ainsi crée dans refcel, ce qui		*/
		/* permettra de lier le node à la cellule de la liste générale triée*/
		newcle->refcel	=
			AppendCelO(
				SmplFillO,
				newcle,
				avl->lsnodes		/* liste générale triée	*/
		);
		
		/* La racine est "renseignée":										*/
		avl->NbCles++;
		return OK;
	}
	/* Rechercher ne effectuant "descente" la feuille en dessous de laquelle*/
	/* on devrait logiquement placer la nouvelle:							*/
	while (1){
		/* exécution de la comparaison entre les 2 clés:					*/
		/* l'instruction suivante correspond à if newcle>clecur				*/
		/* et cmp est alors rempli avec SYNCHRO (les 2 ont même valeur pour	*/
		/* tous les champs comparés).										*/
		/* SYNCSUP: newcle < clecur											*/
		/* SYNCINF: newcle > clecur											*/
		if (!avl->Cmp2) return KO;
		cmp = (*avl->Cmp2)(avl, newcle->key, clecur->key);

		if (cmp == SYNCINF){
			/* La clé à insérer est supérieure à la clé courante:			*/
			if (clecur->fd){
				/* Ou bien on progesse vers la Droite:						*/
				clecur	=	clecur->fd;
			}else{
				/* Ou bien on a trouvé la feuille terminale:				*/
				/* Insérer la feuille au bon endroit:						*/
				clecur->fd	=	newcle;
				newcle->p	=	clecur;
				break;
			}
		}else if(cmp == SYNCSUP){
			/* La clé à placer est plus petite que la clé courante:			*/
			if (clecur->fg){
				/* Ou bien on progesse vers la Gauche:						*/
				clecur	=	clecur->fg;
			}else{
				/* Ou bien on a trouvé la feuille terminale:				*/
				/* Insérer la feuille au bon endroit:						*/
				clecur->fg	=	newcle;
				newcle->p	=	clecur;
				break;
			}
		}else{
			/* La clé passé en entrée existe déjà: c'est pour l'instant une	*/
			/* erreur. Par la suite, on gérera une liste  d'objets dont la	*/
			/* clé est égale au lieu de ne permettre qu'un seul objet sous	*/
			/* une clé donnée. Pour l'instant, on se contente de retourner	*/
			/* KO sans insérer la clé. Elle est donc ignorée.				*/

			/* Ajout de la ligne à la liste des lignes de la clé. ICI, on	*/
			/* utilise 'clecur' et nonn 'newcle', car la valeur de clé		*/
			/* existe déjà et est "sous" 'clecur': on aura ainsi une ligne	*/
			/* de + pour cette valeur de clé (cela correspond en fait à un	*/
			/* index non unique).											*/
			AppendCelS( fadd, clecur->lsdata);

			/* clecur->key qui est déjà renseigné représente la clé.		*/
			/* Mais du coup, il est nécessaire de détruire newclé:			*/
			DeleteListe(newcle->lsdata, NULL);
			free(newcle);

			/* Remarque: inutile de mettre à jour clecur->refcel, puisque	*/
			/* c'est déjà fait:												*/
			return OK;
		}
	}
	avl->NbCles++;
	/* L'insertion s'est bien passée, mettre à jour niveau de 2 derniers	*/
	/* nodes du chemin d'insertion, c'est à dire 's' (clecur) et newcle:	*/
	/* La nouvelle feuille crée possède initialement clecur->LsA			*/
	/* comme niveau, puisque fils gauche de clecur:							*/
	newcle->LsA	=	0;
	/* clecur va voir clecur->LsA augmenter de 1:							*/
	/* +1 comme niveau, puisque fils gauche de clecur:						*/
	clecur->LsA	=	1;

	/* La Seconde étape consiste à remonter au node 'x' tel que soit:		*/
	/* - U : Sous-Arbre Gauche de x (AVL si l'insertion a eu lieu à droite)	*/
	/* - Z : Sous-Arbre Droite de x (AVL si l'insertion a eu lieu à gauche)	*/
	/* Alors ABS(U->LsA - Z->LsA) > 1, soit -2 ou 2:						*/

	/* Si un tel node existe, on va effectuer 1 ou 2 rotations pour			*/
	/* rééquillibrer l'arbre AVL, selon que l'insertion a eu lieu à Gauche	*/
	/* ou bien à droite de 'x'												*/

	/* On peut partir bien entendu de la dernière valeur de clecur.			*/
	/* Remontée du chemin d'insertion:										*/
	/* Remarque: l'arbre à l'endroit de l'insertion, formé par 'clecur', et	*/
	/* 'newcle' est formcément AVL car il ne peut y avoir +2-2 de différence*/
	/* tout au bout du sous arbre (on a soit 1 ou -1):						*/
	x	=	clecur->p;
	u	=	clecur;
	v	=	newcle;

	/* Ajout de la ligne à la liste des lignes de la clé. On utilise donc	*/
	/* dans le cas présent 'newcle' et non 'clecur', car on ne tombe pas sur*/
	/* une valeur de clé existant déjà.										*/
	AppendCelS( fadd, newcle->lsdata);

	/* Mise à jour de la référence à la cellule de la liste générale triée	*/
	/* et linéaire stockée dans AVLT:										*/
	if (clecur->fg == newcle){
		/* Insertion a eu lieu à gauche=> InsBef (before):					*/
		newcle->refcel	=
			InsBef(
				avl->lsnodes,		/* liste générale triée	*/
				clecur->refcel,
				newcle
			);
	}else{
		/* Insertion a eu lieu à droite=> InsAft (after):					*/
		newcle->refcel	=
			InsAft(
				avl->lsnodes,
				clecur->refcel,
				newcle
			);
	}
	/* -------------------------------------------------------------------- */
	/* Boucle de rétablissement de l'équilibre:								*/
	/* -------------------------------------------------------------------- */
	while (x){
		if ((!x->fg) || (!x->fd) || (abs(x->fg->LsA - x->fd->LsA) > 1)){
			/* On a un décalage de 2 en hauteur des 2 sous arbres de x:		*/
			if (x->fg	==	u){
				/* le sommet 'u' est à gauche de 'x':						*/
				if (u->fg == v){
					/* L'insertion s'est faite à gauche de 'u': effectuer	*/
					/* une rotation simple Droite:							*/
					/* On rétablit équillibre en effectuant simple Rotation	*/
					/* Droite: Soit:										*/
					/* - 'x' le Node 'clecur' présent.						*/
					/* - 'u' le Fils Gauche de 'x'							*/
					/* - 'X' le sous-arbre Gauche de 'u'					*/
					/* - 'Y' le sous-arbre Droite de 'u'					*/
					/* - 'Z' le sous-arbre Droite de 'x'					*/
					X	=	u->fg;		/* Sous Arbre Gauche de 'u'			*/
					Y	=	u->fd;		/* Sous Arbre Droite de 'u'			*/
					Z	=	x->fd;		/* Sous Arbre Droite de 'x'			*/

					/* Il faut mettre à jour relations entre u et son père	*/
					/* qui ne sont plus valables: pour cela, à priori		*/
					/* il suffit de faire pointer u->p sur x->p et			*/
					/* symétriquement pour la relation père-fils.			*/
					u->p	=	x->p;
					if (x->p){
						if (x->p->fg == x){
							x->p->fg	=	u;
						}else{
							x->p->fd	=	u;
						}
					}else{
						avl->root	=	u;
					}
					/* Effectuer la rotation droite revient à faire:		*/
					/* u->fd devient 'x', donc x->p devient 'u'.			*/
					/* x->fg devient 'Y', donc Y->p devient 'X'				*/
					u->fd	=	x;		x->p	=	u;
					x->fg	=	Y;		if (Y) Y->p	=	x;

					/* Mise à jour des informations de niveau:				*/
					/* -Les niveaux du sous-arbre X, ont étés incrémentés en*/
					/*  remontant et sont bons.								*/
					/* -La rotation simple droite a fait remonter sommet 'u'*/
					/*  qui passe du niveau h-1 au niveau h.				*/
					/*  Mais ce niveau a déjà été incrémenté en remontant	*/
					/*  puisque 'u' est fils gauche de 'x'.					*/
					/*  il n'y a donc pas besoin de le modifier.			*/

					/* -La rotation a également fait descendre le sommet 'x'*/
					/*  qui passe du niveau h au niveau 'h-1'.				*/
					/*  Mais comme 'x' a été incrémenté en remontant il est	*/
					/*  actuellement à 'h+1', il faut donc le décrémenter de*/
					/*  2.													*/
					/* -Le sous-arbre 'Y' anciennement fils droit de 'u' et	*/
					/*  maintenant fils gauche de 'x' a une profondeur		*/
					/*  inchangée.											*/
					/* -Le sous-arbre 'Z', anciennement fils droit de 'x' et*/
					/*  toujours fils droit de 'x', a une profondeur qui	*/
					/*  reste bonne du fait de la rotation.					*/
					/* En conclusion, on ne modifie que la profondeur du	*/
					/* sommet 'x'.											*/
					x->LsA --;
					break;
				}else{
					/* Insertion à droite de 'u': double rotation droite	*/
					X	=	u->fg;			/* Sous Arbre Gauche de 'u'		*/
					V	=	v->fg;			/* Sous Arbre Droite de 'u'		*/
					W	=	v->fd;
					Z	=	x->fd;			/* Sous Arbre Droite de 'x'		*/

					v->p	=	x->p;
					if (x->p){
						if (x->p->fg == x){
							x->p->fg	=	v;
						}else{
							x->p->fd	=	v;
						}
					}else{
						avl->root	=	v;
					}
					/* Rotation double Droite:								*/
					v->fg	=	u;		u->p	=	v;
					v->fd	=	x;		x->p	=	v;
					u->fd	=	V;		if (V) V->p	=	u;
					x->fg	=	W;		if (W) W->p	=	x;

					/* Mise à jour des niveaux:								*/
					/* 'x' doit être décrémenté de 2:						*/
					x->LsA--;
					/* 'u' doit être décrémenté de 1:						*/
					u->LsA--;
					/* 'v' doit être incrémenté de 1:						*/
					v->LsA++;
				}
			}else{
				/* le sommet 'u' est à droite de 'x':						*/
				if (u->fd == v){
					/* L'insertion s'est faite à Droite de 'u': effectuer	*/
					/* une rotation simple Gauche:							*/
					/* On rétablit équillibre en effectuant simple Rotation	*/
					/* Gauche: Soit:										*/
					X	=	x->fg;
					Y	=	u->fg;
					Z	=	u->fd;

					u->p	=	x->p;
					if (x->p){
						if (x->p->fg == x){
							x->p->fg	=	u;
						}else{
							x->p->fd	=	u;
						}
					}else{
						avl->root	=	u;
					}
					u->fg	=	x;		x->p	=	u;
					x->fd	=	Y;		if (Y) Y->p	=	x;
					/* Mise à jour des niveaux:								*/
					x->LsA--;
				}else{
					/* Insertion à droite de 'u': double rotation gauche	*/
					X	=	x->fg;	V	=	v->fg;
					W	=	v->fd;	Z	=	u->fd;

					v->p	=	x->p;
					if (x->p){
						if (x->p->fg == x){
							x->p->fg	=	v;
						}else{
							x->p->fd	=	v;
						}
					}else{
						avl->root	=	v;
					}
					/* Rotation double à Gauche:							*/
					v->fg	=	x;		x->p	=	v;
					v->fd	=	u;		u->p	=	v;
					u->fg	=	W;		if (W) W->p	=	u;
					x->fd	=	V;		if (V) V->p	=	x;
					/* Mise à jour des niveaux:								*/
					x->LsA--;
					u->LsA--;
					v->LsA++;
				}
			}
			return OK;
		}else{
			/* Incrémentation du niveau du sous Arbre: chaque sommet parcouru	*/
			/* Fait augmenter le niveau de l'arbre père, ainsi que arbre fils.	*/
			if (x->LsA < u->LsA+1) x->LsA	=	(short)(u->LsA+1);
		}
		/* L'arbre est toujours AVL, remonter:								*/
		x	=	x->p;
		u	=	u->p;
		v	=	v->p;
	}
	return OK;
}
/****************************************************************************/
/* Cette fonction remplace la fonction GetFNODE qui effectuait une lecture	*/
/* systématique du FNODE dans le fichier.									*/
/* Dans la présente fonction on a intégré la gestion d'un buffer sous forme	*/
/* d'un arbre AVL secondaire. Ainsi, on ne lit physiquement que le FNODES	*/
/* qui ne sont pas bufferisés dans l'arbre.									*/
/*																			*/
/* Dans le cas présent AVL->lec n'est pasune structure de lecture mais le	*/
/* FNODE àrépertorier dans l'AVL secondaire (CAST) si on ne l'y trouve pas	*/
/* déjà !!!																	*/
/*																			*/
/* Modification: on renvoie dans le paramètre pointeur psd, la pseudo-		*/
/* associée au FNODE, si toutefois le FNODE en question est répertorié dans	*/
/* l'arbre AVL secondaire.													*/
/* Si l'offset du FNODE requis n'est pas présent dans l'arbre AVL secondaire*/
/* Alors, on renvoie NULL.													*/
/* Ainsi, cela permettra, lors de l'appel à ola fonction de comparaison dans*/
/* l'arbre AVL principal, de savoir si on doit oui ou non effectuer une		*/
/* lecture. Ains on économise la lecture de toutes les pseudo structures	*/
/* déjà lues dans les compraisons précédentes (celles présentes dans le		*/
/* buffer AVL).																*/
/****************************************************************************/
FNODE *ReadNODE(long offset, FILE *ftmp, NODE *porteur, AVLT *avl, void*** psd)
{
	FNODE	*retour = NULL; /*, *newfn;*/
	NODE	*minic;
	int		rt;
	long	**pp, *pl;
	UTI_CEL	*l, *celi;
	long tellFc, NbLigne, Curline;
	void		**sd;

	/* En lecture on peut sauter les 2 derniers champs (key, lsdata)		*/
	size_t	lng = sizeof(FNODE);

	if (offset != NULLF){
		/* Rechercher d'abord si le FNODE est répertorié dans le mini AVL	*/
		/* par la clé (long key).											*/
		pp		=	(long **)calloc(1, sizeof(long *));
		pl		=	(long *) calloc(1, sizeof(long));
		pp[0]	=	pl;
		*pl		=	offset;
		/* Recerche du FNODE (par son offset) dans l'arbre AVL secondaire	*/
		minic	=	AVLFind(avl, pp);
		if (minic){
			/* l'offset est déjà présent dans le mini AVL=> pas de lecture:	*/
			retour	=	(FNODE *)minic->lsdata->first->data;
			/* Libérer la structure de compraison temporaire:				*/
			free(pl);
			free(pp);
			/* Récupérer un pointeur sur la pseudo structure correspondante	*/
			/* La pseudo structure est stockée en seconde position de la	*/
			/* liste 'minic->lsdata'.										*/
			/* C'est aussi la dernière cellule de la liste:					*/
			l	=	minic->lsdata->last;
			*psd	=	l->data;

		}else{
			/* L'offset n'est pas présent=>l'ajouter dans le mini AVL après	*/
			/* avoir lu le FNODE:											*/
			retour	=	(FNODE *)calloc(1, sizeof(FNODE));
			/* Lecture du FNODE en position 'offset'						*/
			fseek(ftmp, offset, SEEK_SET);
			fread(retour, lng, 1, ftmp);
			/* Allocation du NODE destiné à porter le FNODE dans sa liste	*/
			/* d'attributs indexé par un long** d'un long, stocké dans le	*/
			/* champ 'key' du NODE 'minic'									*/
			minic			=	(NODE *) calloc(1, sizeof(NODE));
			/* ne pas oublier la clé:										*/
			minic->key		=	pp;
			/* Initialisation des méthodes génrant les opérations sur liste	*/
			minic->lsdata	=	NewListV();
			minic->lsdata->fill = SmplFillO;
			minic->lsdata->dell	= SmplDellO;

			/* Insertion du NODE minic dans l'arbre AVL secondaire 'avl'	*/
			/* avec pour attribut 'retour', soit le FNODE créé juste au		*/
			/* dessus:														*/
			rt = AVLSmplInsert(retour, avl, minic);
			/* Dernière étape: faire pointer sur NULL, le pointeur 'psd'	*/
			/* afin d'alerter, la suite de l'algorithme que l'on doit faire	*/
			/* une lecture, si l'on veut renseigner la valeur de clé des	*/
			/* éléments successifs à comparer à la clé d'insertion.			*/

			/* On est obkigés de faire un FetchOrRead(avl->lec), afin de	*/
			/* remplir le pointeur de pseudo-struc, puisque tous les nodes	*/
			/* de l'AVL secondaires doivent avoir une pseudo structure		*/
			/* renseignée.													*/
			/* La pseudo structure à lire correspond à FNODE->key			*/
			sd	=	SaveContext(avl->lec, &tellFc, &NbLigne, &Curline);
			fseek(avl->lec->Handle->hFichier, retour->key, SEEK_SET);
			avl->lec->FetchOrRead(avl->lec);
			celi	=	AppendCelO(SmplFillO, avl->lec->Data[0], minic->lsdata); 
			avl->lec->Data[0]	=	NULL;
			RestContext(avl->lec, sd, tellFc, NbLigne, Curline);
			*psd	=	NULL;	/* Il FAUT lire le fichier source !!		*/
		}
		return retour;
	}else{
		return retour;
	}
}
/****************************************************************************/
/* Effectue la mise à jour dans le fichier temporaire d'index, d'une liste	*/
/* de FNODE, afin de valider les modifications que l'on a pu leur apporter.	*/
/* NOUVEAUTE:																*/
/* Afin d'amélioer les performances, tous les FNODES lus sont "bufferisés"	*/
/* dans un AVL indexé par l'offset (long). Ainsi, lorsque l'on a besoin d'un*/
/* FNODE qui a déjà été lu, on le trouve très rapidement dans la mémoire	*/
/* vive.																	*/
/* Du coup, lorsque l'on modifie les champs du FNODE au cours de l'algo		*/
/* d'insertion dans l'arbre AVL principal (dont al destination est un		*/
/* fichier, on modifie en fait des informations en mémoire vive de l'arbre	*/
/* "buffer".																*/
/* Lorsque l'on a besoin d'écrire des FNODEs, au lieu d'écrire ceux ci en	*/
/* fichier, on va modifier leur caractéristiques dans l'arbre "mémoire".	*/
/* La modification en prendra "forme" dans le fichier, que lorsque, l'on	*/
/* videra le buffer dans le fichier.										*/
/*																			*/
/* L'avantage est évident: en effet, au cours de l'insertion de clés dans	*/
/* l'arbre AVL "fichier", l'algorithme, fait que l'on est susceptibles de	*/
/* retraiter plusieurs fois, du fait des "rotations" et autres opérations	*/
/* sur l'arbre AVL les mêmes Nodes. En bufferisant, cela permet de ne		*/
/* modifier que la mémoire vive, sauf à la fin où l'on videra le petit arbre*/
/* AVL secondaire (buffer=miniavl), dans le fichier.						*/
/* Le tout étant de savoir comment gérer le temps où il est nécessaire de	*/
/* vider le buffer.															*/
/* En effet, on pourrauit vider le buffer après chaque cycle d'insertion	*/
/* d'un clé dans l'arbre. Cependant, on le voit bien avec la racine,		*/
/* il existe des Nodes qui sont lus à chaque opération d'insertion et ceci	*/
/* de façon d'autant plus probable que l'on se rapproche du niveau "racine".*/
/*																			*/
/* Pour la racine par exemple, la probabilité de sxe resservir à chaque fois*/
/* du NODE mémoire est de 100%. Pour les autres nodes cela dépend du niveau	*/
/* Comment va-t-on procéder pour gérer cela ?								*/
/* - Il y a l'approche "statistiques": dans ce cas on "sonde" pour savoir la*/
/*   fréquence d'utilisation de chaque Node et si celui-ci participe au		*/
/*   delà d'un certain pourcentage d'opérations dans les insertions déjà	*/
/*   effectuées dépasse un certain seuil.									*/
/*   l'inconvénient de l'approche statistique est qu'il faut stocker des	*/
/*   informations supplémentaires sur les NODES, afin de màj ces stats.		*/
/*																			*/
/* - Il y a l'approche "mécanique", qui peut être en fonction du niveau.	*/
/*   par exemple, si en fonction du nombre TOTAL d'éléments, on a un arbre	*/
/*   de profoncdeur 'n', on peut considérer que l'on garde tout ce qui est	*/
/*   du niveau de la racine (0) au niveau 'k', avec 'k' fixé arbitrairement	*/
/*   et calculé pour que le nombre d'éléments stockés dans l'arbre AVL		*/
/*   secondaire ne dépasse pas un nombre fixé à l'avance: 'x', qui pourrait	*/
/*   être paramètrable en initialisation de la procédure de tri.			*/
/*   l'inconvénient de l'approche "mécanique" est que l'on ne distingue pas	*/
/*   les nodes en fonction de leur véritable fréquence d'apparition.		*/
/*   Cepednant cette méthode est beaucoup + simple, et la fréquence			*/
/*   d'apparition est fortement liée au niveau du NODE.						*/
/*   De plus, il ne faut pas oublier, que dans la procédure de "remontée"	*/
/*   dans la fonction d'insertion d'une clé, à chaque remontée d'un niveau	*/
/*   On évite la lecture des Nodes u->p, v->p (mais pas celle de x->p, alors*/
/*   qu'avec la "bufferisation", on aura u->p, v->p, x->p en mémoire vive	*/
/*   d'une façon sûre, puisque ces Nodes on été lus lors de la procédure	*/
/*   descendante).															*/
/*																			*/
/* En tout cas, qq soit la méthode retenue, la présente fonction effectue	*/
/* une recherche dans l'arbre AVL secondaire avl->miniavl, afin de voir si	*/
/* l'on effectue une écriture physique ou bien "mémoire vive".				*/
/****************************************************************************/
short MajFNODES(int nb, AVLT *avl, FILE *ftmp, ...)
{
	va_list		Marker;
	FNODE		*majni;
	int			i;
	long		**pp;
	long		*pl;
	NODE		*minic = NULL;
	FNODE		*fnd;
	/* En écriture, on peut sauter les 3 dernier champs (key, lsdata, fpos)	*/
	size_t		lng = sizeof(FNODE) - sizeof(long)*3;

	/* Initialisation de la clé de recherche: on le fait une seule fois		*/
	/* car elle peut servir à toutes les recherches de la présente fonction	*/
	pp		=	(long **)calloc(1, sizeof(long *));
	pl		=	(long *) calloc(1, sizeof(long));
	pp[0]	=	pl;
	
	va_start (Marker, ftmp);
	for (i = 0; i < nb; i++){
		majni	=	va_arg(Marker, FNODE *);
		if (majni){
			if (avl){
				*pl		=	majni->fpos;
				minic	=	AVLFind(avl, pp);
				if (minic){

					/* Le FNODE est répertorié dans l'AVL secondaire:			*/
					/* dans ce cas on n'écrit pas dans le fichier. On n'y écrira*/
					/* que lorsque l'on "flushera" le buffer ou tout du moins le*/
					/* Node correspondant.										*/
					fnd	=	(FNODE *)minic->lsdata->first->data;
					/* On saute au suivant pour continuer car les NODES suivants*/
					/* sont peut différents, non répertoriés et à écrire		*/
					/* physiquement:											*/
					continue;
				}else{
					/* MàJ dans le fichier grâce à l'offset du FNODE:				*/
					fseek(ftmp, majni->fpos, SEEK_SET);
					fwrite(majni, lng, 1, ftmp);
				}
			}else{
				fseek(ftmp, majni->fpos, SEEK_SET);
				fwrite(majni, lng, 1, ftmp);
			}
		}
	}
	va_end   (Marker);
	/* libération des pointeurs de clés:									*/
	free(pl);
	free(pp);
	return OK;
}
/****************************************************************************/
/****************************************************************************/
void **SaveContext(UTI_LECT *li, long *s1, long *s3, long *s4)
{
	void **sd;
	sd	=	li->Data[0];
	/* on fait juste pointer sur la pseudo mais dans e cas remettre à NULL	*/
	/* le pointeur de la structure de lecture								*/
	li->Data[0]	=	NULL;
	*s1	=	ftell(li->Handle->hFichier);
	*s3	=	li->NbLigne;
	*s4	=	li->Curline;
	return sd;
}
/****************************************************************************/
/****************************************************************************/
int RestContext(UTI_LECT *li, void **sd, long s1, long s3, long s4)
{
	fseek(li->Handle->hFichier, s1, SEEK_SET);
	li->NbLigne	=	s3;
	li->Curline	=	s4;
	li->Data[li->Curline]	=	sd;
	return OK;
}
/****************************************************************************/
/* Pareil que 'DelSecondaryTreeNB' sauf que là on détruit toutes les		*/
/* feuilles dont le FNODE possède un niveau dans l'arbre "primaire" qui est */
/* inférieur au niveau fixé en parmamètre: minlevel.						*/
/* Par ailleurs, pour "affiner" le comportement de cette fonction, on passe */
/* également en paramètre un "long" 'nelt', car si il y a peu d'éléments	*/
/* dans la liste, ce n'est pas la peine de la vider.						*/
/*																			*/
/* Il peut y avoir 2 approches différentes:									*/
/* 1: on a jusqu'à 'nelt' éléments dans l'arbre AVL secondaire constituant	*/
/* le buffer de tri qui permet de lire le minimum de fois un Node donné		*/
/* Ensuite, on considère que lorsque cet AVL secondaire est plein, on en	*/
/* libère une partie pour pouvoir y mettre de nouvelles lectures.			*/
/* On libère avant tout les LsA les plus petits, car ce sont des Nodes près	*/
/* des feuilles. Donc par définition, elles sont lues moins souvent que les	*/
/* Nodes proches de la racine, puisque toute recherche commence par la		*/
/* racine.																	*/
/*																			*/
/* Une approche + complexe consisterait à effecuer des statistiques du		*/
/* nombre de fois où chaque Node de l'arbre principal est requis et de ne	*/
/* supprimer lorsque l'AVL secondaire est plein, que les Node les moins		*/
/* fréquentés. L'avantage est par exemple, que si le fichier d'origine est	*/
/* déjà trié (en sens normal ou inverse), le parcours va toujours se faire	*/
/* vers la droite, ou vers la gauche de l'arbre et dans ce cas, il vaut peut*/
/* être mieux conserver des Node près des feuilles mais à droite de l'arbre	*/
/* plutôt que de conserver des Node proches de la racine mais à gauche.		*/
/* Le problème est alors de trouver l'algorithme statistique permettant ce	*/
/* comportement. En effet, on peut ajouter un compteur dans les Nodes de	*/
/* l'arbre secondaire qui rescence le nombre de fois où la clé de l'arbre	*/
/* primaire correspondant a été lu.											*/
/* La diffculté est alors de savoir à partir de quel chiffre on doit		*/
/* considérer que ce Node est "fréquent".									*/
/* Ce qui est sûr c'est que c'est le Node racine de l'arbre primaire qui	*/
/* aura le + grand score, mais cependant, cette racine primaire n'est pas	*/
/* la racine de l'arbre secondaire et à par en recherchant dans la liste	*/
/* des nodes secondaires et en regardant le niveau du node primaire porté	*/
/* par le node secondaire, on ne peut pas connaître le niveau "réel" donc	*/
/* primaire et savoir si l'on a à faire à un node primaire beaucoup ou peu	*/
/* utilisé. La seule solution serait d'avoir un 3ième arbre AVL, ordonnant	*/
/* les nodes primaires par fréquence d'utilisation, et non par offset		*/
/* fichier afin de pouvoir récupérer son offset et le détruire si sa		*
/* fréquence est trop petite.												*/
/* Resterait également à déterminer ce qu'est une fréquence trop petite:	*/
/* - inférieure à la moyenne ?												*/
/* - inférieure à la médiane ?												*/
/* - inférieure à une constante ?											*/
/* ce n'est donc pas facile !!!												*/
/* Enfin, gérer un 3ième AVL, prendrait un peu de temps machine quand même	*/
/* puisqu'il faudrait en + insérer et détruire des Nodes dans l'arbre		*/
/* tertiaire. Cependant, c'est une piste intelligente et elle devrait être	*/
/* d'autant plus efficace que le fichier d'origine n'est pas distribué de	*/
/* façon aléatoire.															*/
/*																			*/
/* Autre remarque: si le fichier d'origine est déjà trié, on va avoir		*/
/* tendance à toujours vouloir relire les Nodes de droite (resp de gauche)	*/
/* ce qui fait qu'une fois rempli, l'arbre secondaire ne possédera			*/
/* quasiement pas de Nodes de gauche, puisque le chemin ne les demande pas	*/
/* Donc, supprimmer simplement les Node de l'arbre secondaire dont le niveau*/
/* primaire est petit est une bonne méthode qui devrait résoudre le problème*/
/* statistique sans avoir à faire appel à un comptage compliqué et à un		*/
/* 3ième arbre.																*/
/*																			*/
/****************************************************************************/
int DelSecondaryTreeLV(short minlevel, AVLT *avl, FILE *ftmp, long nelt)
{
	NODE		*clecur;
	FNODE		*fnd;
	UTI_LST		*lst = avl->lsnodes;
	UTI_CEL		*ci = lst->first, *cn;
	int			ret = KO;
	long		ndel	=	(long)nelt/8, nd = 0;	/* proportion de réutilisation	*/

	/* 1: première étape filtrer les feuilles en fonction du niveau			*/
	/* détruire les clé de l'arbre secondaire dont le niveau de clé primaire*/
	/* associée est le + détaillé, à savoir dont le 'LsA' est inférieur à	*/
	/* 'minlevel'.															*/
	/* Attention !! il s'agit du 'LsA' des FNODES (niveau arbre primaire)	*/
	if (avl->NbCles < nelt) return OK;
	while (ci){
		clecur	=	(NODE *)ci->data;
		/* Récupérer le FNODE:												*/
		/* Remarque: normalement, on a forcément un et un seul élément		*/
		/* dans la liste 'lsdata' de la clé 'clécur', et on a toujour		*/
		/* un pointeur renseigné dans first->data, qui est une FNODE*		*/
		fnd	=	(FNODE *)clecur->lsdata->first->data;
		cn	=	ci->next;
		if (fnd->LsA < minlevel){
			if (nd >= ndel){
				return OK;
			}
			fseek(ftmp, fnd->fpos, SEEK_SET);
			fwrite(fnd, sizeof(FNODE), 1, ftmp);
			/* Destruction de la feuille dans l'arbre:						*/
			ret		=	DelKey(clecur->key, avl);
			nd++;
		}
		ci	=	cn;
	}
	/* 2: seconde étape: si cela ne suffit pas à rétablir le nombre de		*/
	/* clés/feuilles souhaité, on filtre par le nombre:						*/
	ci = lst->first;
	while ((ci) && (avl->NbCles > nelt)){
		clecur	=	(NODE *)ci->data;
		fnd		=	(FNODE *)clecur->lsdata->first->data;
		cn	=	ci->next;
		fseek(ftmp, fnd->fpos, SEEK_SET);
		fwrite(fnd, sizeof(FNODE), 1, ftmp);
		/* Destruction de la feuille dans l'arbre:						*/
		ret		=	DelKey(clecur->key, avl);
		ci	=	cn;
	}
	return ret;
}
/****************************************************************************/
/* Effacer tout l'arbe:														*/
/****************************************************************************/
int FlushhSecondaryTreeLV(AVLT *avl, FILE *ftmp)
{
	NODE		*clecur;
	FNODE		*fnd;
	UTI_LST		*lst = avl->lsnodes;
	UTI_CEL		*ci = lst->first, *cn;
	int			ret = KO;

	while (ci){
		clecur	=	(NODE *)ci->data;
		/* Récupérer le FNODE:												*/
		fnd	=	(FNODE *)clecur->lsdata->first->data;
		cn	=	ci->next;
		fseek(ftmp, fnd->fpos, SEEK_SET);
		fwrite(fnd, sizeof(FNODE), 1, ftmp);
		/* Destruction de la feuille dans l'arbre:						*/
		ret		=	DelKey(clecur->key, avl);
		ci	=	cn;
	}
	return OK;
}
/****************************************************************************/
/* Fonction d'insertion d'un FNODE dans un arbre AVL "fichier".				*/
/* En fait, il s'agit d'écrire un index dont les clés sont des pseudo-		*/
/* structures du fichier à trier, avec comme critères de clés ceux donnés	*/
/* en entrée de la commande de tri. Les valeurs à indexer, sont par contre	*/
/* des offsets de lignes du fichier d'entrée (celui à trier).				*/
/* Donc dans un second temps, pour trier le fichier, il suffit de relire	*/
/* l'index fichier créé (AVL), afin de réécrire les lignes du fichier source*/
/* dans l'ordre de l'index. On obtient ainsi un fichier trié (CQFD).		*/
/*																			*/
/* Une amélioration a été introduite pour améliorer les performances:		*/
/* Il s'agit de la bufferisation des NODES lus sous forme d'un arbre AVL	*/
/* "secondaire" nommé avl->miniavl.											*/
/****************************************************************************/
DLLSO	int	AVLFInsert(AVLT *avl, FNODE *newcle, FILE *ftmp)
{
	int			Retour	=	OK, cmp;
	FNODE		*X	=	NULL,
				*Y	=	NULL,
				*Z	=	NULL,
				*V	=	NULL,
				*W	=	NULL,
				*u	=	NULL,
				*x	=	NULL,
				*v	=	NULL,
				*xfg=	NULL,
				*xfd=	NULL,
				*ufg=	NULL,
				*ufd=	NULL,
				*vfg=	NULL,
				*vfd=	NULL,
				*xp	=	NULL,
				*clecur = NULL;
	long		tellFc;
	long		NbLigne, Curline;
	void		**sd = NULL, **treesd = NULL;
	UTI_FLST	newlst;
	NODE		*porteur = NULL;

	newcle->LsA	=	0;
	if (avl->NbCles){
		clecur = ReadNODE((long)avl->root, ftmp, porteur, avl->miniavl, &treesd);
	}else{
		clecur = (FNODE *)avl->root;
	}
	if (!clecur){
		/* ICI on crée une liste vide "fichier" (offset), permettant	*/
		/* de renseigner newcle quant à sa liste de "lignes":			*/
		/* Le problème est qu'on sera obligés de la lire à nouveau pour	*/
		/* la ré écrire ensuite, avec ses informations dépendantes		*/
		/* (first, last, cur, nb)										*/
		/* Si on peut ne créer la liste en fichier en une seule fois ce	*/
		/* serait une économie. Il faut dans ce cas, pouvoir écrire la	*/
		/* liste qu'une fois le 1ère cellule écrite.					*/
		newcle->lsdata	=	FNewListV(ftmp, &newlst);
		newcle->p		=	NULLF;

		/* Ecrit une celule en fin de la liste lsdata.					*/
		/* Les champs 'lsdata', et 'key' de 'newcle' DOIVENT être		*/
		/* rensiegnés au préalable.										*/
		/* - la fonction extrait et met à jour la liste 'lsdata'		*/
		/* - et insère une cellule bien renseignée en fin de fichier	*/
		FAppendCelS( avl->lec, newcle, ftmp, &newlst, newcle->key);
		
		/* La fonction AppendFcle ne fait qu'écrire un FNODE.			*/
		/* en fin de fichier: il faudrait qu'elle soit appellée qu'une	*/
		/* seule fois une fois que les champs, fg, fd, p, key, lsdata,	*/
		/* fpos soient déjà renseingés (donc à la fin de l'algorithme)..*/
		avl->root	=	(NODE *)AppendFcle(ftmp, newcle);
		avl->NbCles++;

		/* Lire un ligne car comme c'est les comparaisons qui permettent	*/
		/* de passer à la ligne suivante, il faut au - lire la 1ère ligne	*/
		avl->lec->FetchOrRead(avl->lec);
		/* Renseigner l'arbre AVL secondaire avec la nouvellme clé et		*/
		/* pseudo-structure associée										*/
		AddSecondaryKey(avl->miniavl, newcle);
		return OK;
	}
	if ( Retour = avl->lec->FetchOrRead(avl->lec) == FIN){
		return FIN;
	}
	/* Sauvegarder le constexte, car c'est inutile de la faire à chaque		*/
	/* appel de comparaison:												*/
	sd	=	SaveContext(avl->lec, &tellFc, &NbLigne, &Curline);

	/* Boucle des comparaisons:												*/
	while (1){
		if (!avl->Cmp4) return KO;
		cmp	=	(*avl->Cmp4)(
					avl->lec,
					sd,
					treesd,
					clecur->key,
					avl->tbpos,
					avl->modif,
					avl->nelt);

		if (cmp == SYNCINF){
			/* La clé à insérer est supérieure à la clé courante:			*/
			if (clecur->fd!=NULLF){
				clecur = ReadNODE(clecur->fd, ftmp, porteur, avl->miniavl, &treesd);
			}else{
				newcle->lsdata	=	FNewListV(ftmp, &newlst);
				newcle->p		=	clecur->fpos;
				/* - new->cle->key des déjà renseigné (à l'appel de la		*/
				/*   présente.												*/
				/* - newcle->p vient d'être renseigné.						*/
				/* - newcle->fg et fd sont NULLF							*/
				/* DONC on peut insérer le FNODE dans le fichier:			*/
				/* MAIS une seul fois maintenant puisque l'on break.		*/
				clecur->fd		=	AppendFcle(ftmp, newcle);
				break;
			}
		}else if(cmp == SYNCSUP){
			/* La clé à placer est plus petite que la clé courante:			*/
			if (clecur->fg!=NULLF){
				clecur = ReadNODE(clecur->fg, ftmp, porteur, avl->miniavl, &treesd);
			}else{
				newcle->lsdata	=	FNewListV(ftmp, &newlst);
				newcle->p		=	clecur->fpos;
				clecur->fg		=	AppendFcle(ftmp, newcle);
				break;
			}
		}else{
			/* Ici on passe NULL comme adresse de liste, pour forcer la	*/
			/* fonction à lire clecure->lsdata. En effet, dans ce cas,	*/
			/* nous sommes obligés de faire un fread de clecur->lsdata	*/
			/* contrairement au cas où on utilise la nouvelle liste		*/
			/* créée. ICI, la liste existe déjà et on y ajoute un		*/
			/* élément.													*/
			FAppendCelS( avl->lec, clecur, ftmp, NULL, newcle->key);
			/* Mais Restituer le constexte, avant de sortir:						*/
			RestContext(avl->lec, sd, tellFc, NbLigne, Curline);
			return OK;
		}
	}
	/* Restituer le constexte, car c'est inutile de la faire à chaque		*/
	/* appel de comparaison:												*/
	RestContext(avl->lec, sd, tellFc, NbLigne, Curline);

	avl->NbCles++;
	newcle->LsA	=	0;
	clecur->LsA	=	1;

	/* Maintenant que l'on a créé newcle et que son champ fpos est		*/
	/* initialisé, on peut l'ajouter à l'arbre AVL secondaire.			*/
	AddSecondaryKey(avl->miniavl, newcle);

	x	=	ReadNODE(clecur->p, ftmp, porteur, avl->miniavl, &treesd);
	u	=	clecur;
	v	=	newcle;
	FAppendCelS( avl->lec, newcle, ftmp, &newlst, newcle->key);
	MajFNODES(1, avl->miniavl, ftmp,  clecur);


	/* Autre amélioration: tout au cours du parcours de l'arbre, nous		*/
	/* n'avons plus besoin maintenant, que des informations:				*/
	/* fg, fd, p, et LsA.													*/
	/* En effet, les infos, key, lsdata, et fpos ne bougent plus à ce niveau*/
	/* Donc, il suffit de mettre ces champs en fin de strucutre FNODE et de	*/
	/* ne lire que les 4 1ers champs et de n'écrire que les 4 1ers pour les	*/
	/* mises à jour, évitant ainsi:											*/
	/* fpos:   4 octets														*/
	/* lsdata: 4 octets														*/
	/* key:    4 octets soit 12 octets de moins à chaque lecture ou écriture*/
	while (x){
		xfg	=	ReadNODE(x->fg, ftmp, porteur, avl->miniavl, &treesd);
		xfd	=	ReadNODE(x->fd, ftmp, porteur, avl->miniavl, &treesd);

		if ((!xfg) || (!xfd) || (abs(xfg->LsA - xfd->LsA) > 1)){
			/* On a un décalage de 2 en hauteur des 2 sous arbres de x:		*/
			xp	=	ReadNODE(x->p, ftmp, porteur, avl->miniavl, &treesd);
			if (x->fg	==	u->fpos){
				ufg	=	ReadNODE(u->fg, ftmp, porteur, avl->miniavl, &treesd);

				/* le sommet 'u' est à gauche de 'x':						*/
				if (u->fg == v->fpos){
					ufd	=	ReadNODE(u->fd, ftmp, porteur, avl->miniavl, &treesd);

					X	=	ufg;		/* Sous Arbre Gauche de 'u'			*/
					Y	=	ufd;		/* Sous Arbre Droite de 'u'			*/
					Z	=	xfd;		/* Sous Arbre Droite de 'x'			*/
					u->p	=	x->p;
					if (xp){
						if (xp->fg == x->fpos){
							xp->fg	=	u->fpos;
						}else{
							xp->fd	=	u->fpos;
						}
					}else{
						avl->root	=	(NODE *)(u->fpos);
					}
					u->fd	=	x->fpos;		x->p	=	u->fpos;
					
					if (Y){
						x->fg	=	Y->fpos;
						Y->p	=	x->fpos;
					}else{
						x->fg	=	NULLF;
					}
					x->LsA --;
					/* Réécrire les Nodes touchés:							*/
					MajFNODES(4, avl->miniavl, ftmp,  xp, u, x, Y);
					break;
				}else{
					vfg	=	ReadNODE(v->fg, ftmp, porteur, avl->miniavl, &treesd);
					vfd	=	ReadNODE(v->fd, ftmp, porteur, avl->miniavl, &treesd);

					X	=	ufg;			/* Sous Arbre Gauche de 'u'		*/
					V	=	vfg;			/* Sous Arbre Droite de 'u'		*/
					W	=	vfd;
					Z	=	xfd;			/* Sous Arbre Droite de 'x'		*/
					v->p	=	x->p;
					if (xp){
						if (xp->fg == x->fpos){
							xp->fg	=	v->fpos;
						}else{
							xp->fd	=	v->fpos;
						}
					}else{
						avl->root	=	(NODE *)(v->fpos);
					}
					v->fg	=	u->fpos;		u->p	=	v->fpos;
					v->fd	=	x->fpos;		x->p	=	v->fpos;
					
					if (V){
						u->fd	=	V->fpos;	V->p	=	u->fpos;
					}else{
						u->fd	=	NULLF;
					}
					if (W){
						x->fg	=	W->fpos;	W->p	=	x->fpos;
					}else{
						x->fg	=	NULLF;
					}
					x->LsA--;
					u->LsA--;
					v->LsA++;
					/* Réécrire les Nodes touchés:							*/
					MajFNODES(6, avl->miniavl, ftmp,  xp, v, u, x, V, W);
				}
			}else{
				ufd	=	ReadNODE(u->fd, ftmp, porteur, avl->miniavl, &treesd);
				if (u->fd == v->fpos){
					ufg	=	ReadNODE(u->fg, ftmp, porteur, avl->miniavl, &treesd);

					X	=	xfg;
					Y	=	ufg;
					Z	=	ufd;
					u->p	=	x->p;
					if (xp){
						if (xp->fg == x->fpos){
							xp->fg	=	u->fpos;
						}else{
							xp->fd	=	u->fpos;
						}
					}else{
						avl->root	=	(NODE *)(u->fpos);
					}
					u->fg	=	x->fpos;		x->p	=	u->fpos;

					if (Y){
						x->fd	=	Y->fpos;	Y->p	=	x->fpos;
					}else{
						x->fd	=	NULLF;
					}
					x->LsA--;
					/* Réécrire les Nodes touchés:							*/
					MajFNODES(4, avl->miniavl, ftmp, xp, u, x, Y);
				}else{
					vfg	=	ReadNODE(v->fg, ftmp, porteur, avl->miniavl, &treesd);
					vfd	=	ReadNODE(v->fd, ftmp, porteur, avl->miniavl, &treesd);
					X	=	xfg;	V	=	vfg;
					W	=	vfd;	Z	=	ufd;
					v->p	=	x->p;
					if (xp){
						if (xp->fg == x->fpos){
							xp->fg	=	v->fpos;
						}else{
							xp->fd	=	v->fpos;
						}
					}else{
						avl->root	=	(NODE *)(v->fpos);
					}
					v->fg	=	x->fpos;		x->p	=	v->fpos;
					v->fd	=	u->fpos;		u->p	=	v->fpos;
					
					if (W){
						u->fg	=	W->fpos;	W->p	=	u->fpos;
					}else{
						u->fg	=	NULLF;
					}
					if (V){
						x->fd	=	V->fpos;	V->p	=	x->fpos;
					}else{
						x->fd	=	NULLF;
					}
					x->LsA--;
					u->LsA--;
					v->LsA++;
					/* Réécrire les Nodes touchés:							*/
					MajFNODES(6, avl->miniavl, ftmp, xp, v, x, u, W, V);
				}
			}
			return OK;
		}else{
			if (x->LsA < u->LsA+1) x->LsA	=	(short)(u->LsA+1);
			MajFNODES(1, avl->miniavl, ftmp, x);
		}
		/* L'arbre est toujours AVL, remonter:								*/

		/* Les tests suivants permettent en théorie de ne lire qu'1 fois	*/
		/* chaque feuille de l'arbre en remontant.							*/
		/* Par contre cela suppose que les feuilles dont on effectue la		*/
		/* copie soient bine mises à jour après les rotations et autres.	*/

		/* v = v->p: si on peut, on copie de la mémoire vive plutôt que du	*/
		/* fichier. on evite si possible la lecture:						*/
		v	=	ReadNODE(v->p, ftmp, porteur, avl->miniavl, &treesd);
		u	=	ReadNODE(u->p, ftmp, porteur, avl->miniavl, &treesd);
		x	=	ReadNODE(x->p, ftmp, porteur, avl->miniavl, &treesd);
	}
	return OK;
}
/****************************************************************************/
/* TRI externe d'un fichier de taille quelquonque:							*/
/*																			*/
/* La méthode est la suivante:												*/
/* - On crée un Arbre AVL, mais la différence d'avec ceux habituels, est	*/
/*   que les éléments sont créés sur le disque. Au lieu d'avoir des			*/
/*   pointeurs fils gauche, fils droit, père, ... on a des adresses de		*/
/*   fichier sous forme d'offset par rapport au debut du fichier.			*/
/*																			*/
/* Lors des opérations d'insertion, il est possible que l'on doive faire des*/
/* ROTATION, ce qui signifie que les adresses , fg, fd, pere et la valeur	*/
/* de niveau de l'arbre 'lsa' sont susceptibles de changer. Dans ce cas, il	*/
/* suffit de SEEKER sur le bon Node, et de modifier la valeur de l'offset	*/
/* pour symboliser la modification des pointeurs.							*/
/*																			*/
/* En entrée:																*/
/* - FicRep: répertoire du fichier en entrée.								*/
/* - OutRep: répertoire du fichier trié en sortie, ainsi que le répertoire	*/
/*           du fichier temporaire pour stocker l'arbre.					*/
/* - FicDat: Nom du fichier à trier.										*/
/*																			*/
/* Remarque: le nom du fichier temporaire de tri qui contiendra l'arbre		*/
/*           sous forme fichier disque, possédera un nom "généré"			*/
/*           automatiquement avec une méthode que l'on verra + tard.		*/
/* - pGen:   Pointeur habituel pour les informations générales.				*/
/* - NfmtI:  Nombre de champs descriptifs de la strucutre du fichier en		*/
/*           entrée.														*/
/* - FmtI:   Tableau définissant la structure du fichier en entrée.			*/
/* - MaxBuf: Taille du buffer de lecture: toujours 1 pour les sources de	*/
/*           lecture fichiers.												*/
/* - ReqName:Nom de la structure de lecture AVL triée: facultatif puisque	*/
/*           nous n'avons pas besoin de retourner une structure une fois le	*/
/*           fichier trié.													*/
/* - NHead:  Nombre d'éléments à "sauter" en début de fichier.				*/
/* - NTail:  Nombre d'éléments à "sauter" en fin de fichier.				*/
/*																			*/
/* Remarque: ici on a pas besoin de paramêtre 'isavl', car pour trier un	*/
/*           fichier, on se sert forcément d'un arbre binaire de recherche	*/
/*           qu'il soit de type AVL ou non.									*/
/****************************************************************************/
DLLSO	int	UtiLectSortFic
					(
						char		*FicRep, char *FicDat,
						char		*OutRep, char *FicOut,
						DSO_xGen	*pGen,
						short		NfmtI,
						UTI_TYPI	*FmtI,
						short		Maxbuf,
						long		MaxNode,
						char		*ReqName,
						short		nHead,
						short		nTail, ...
						)
{
	UTI_LECT	*f1;
	int			Retour;
	AVLT		*avl, *miniavl;	/* ou arbre AVL si l'on préfère			*/
	short		j = 0;
	char		*ci;
	FNODE		*newnd;
	char		tmpfic[300],		/* nom du fichier temporaire			*/
				OutFic[300];		/* nom du fichier de sortie				*/
	FILE		*ftmp, *outfic;
	va_list		Marker;

	/* 1: créer une structure de lecture par fichier simple comme			*/
	/*    d'habitude afin de lister les éléments à trier dans le			*/
	/*    fichier .TRI, et de pouvoir générer le fichier Index TMP.tri		*/
	Retour = UtiLectCreateFic(
		&f1, FicRep, FicDat,
		pGen,
		NfmtI, FmtI, Maxbuf,
		ReqName, nHead, nTail);
	/* Si création structure lecture non OK, on sort:						*/
	if (Retour != OK){
		UtiLectDelete(f1);
		return Retour;
	}
	/* Ce n'est pas une liste que l'on demande mais un arbre AVL			*/
	/* qui a l'avantage de permettre de créer un index ordonné même si le	*/
	/* fichier en entrée ne l'est pas.										*/
	avl			=	(AVLT *)calloc(1, sizeof(AVLT));
	avl->fmt	=	f1->FmtI;	/* on pointe mais ne copie pas !			*/
	avl->lec	=	f1;
	/* Méthode de comparaison pour ordonner l'AVL secondaire fichier Index	*/
	avl->Cmp4	=	StdZCmp;
	/* -------------------------------------------------------------------- */
	/* Maintenant il faut définir l'index et donc la clé:					*/
	/* Cette clé est définie par le tablmeau tbpos[], ainsi que l'entier	*/
	/* nelt (nombre de champs dans le clé composite allant de 1 à			*/
	/* MAX_SORT_COL). Lorsque tbpos[2] vaut -1, cela singifie que le		*/
	/* champ n°3 de la clé composite est en position 0 de la structure		*/
	/* source et en valeurs DESCendantantes. On dit bien en position n°0	*/
	/* car dans tbpos, les indices vont de 1 à n+1, afin que le signe		*/
	/* soit la caractéristique ASC/DESC du champ.							*/
	/* -------------------------------------------------------------------- */
	avl->tbpos	=	(int *)calloc(MAX_SORT_COL, sizeof(int));
	avl->modif	=	(int *)calloc(MAX_SORT_COL, sizeof(int));

	/* -------------------------------------------------------------------- */
		DSO_Trace(pGen, 3,"Chargement INDEX %s(\n", ReqName);
	/* -------------------------------------------------------------------- */
	va_start (Marker, nTail);
	while (1){
		ci	=	va_arg(Marker, char *);
		if (ci){
			/* -------------------------------------------------------- */
			/* Appeler la configuration des "modifiers" d'ordre de TRI:	*/
			/* -------------------------------------------------------- */
			ConfigIdxCols(pGen, avl, ci);
		}else{
			break;  /* NULL marque la fin   */
		}
	}
	va_end   (Marker);
	DSO_Message(pGen, -4,")\n");
	/* -------------------------------------------------------------------- */
	/* Génération et ouverure du fichier de sortie:							*/
	/* -------------------------------------------------------------------- */
	sprintf(OutFic, "%s%s", OutRep, FicOut);
	outfic	=	(FILE *)fopen(OutFic, "wc");
	if (!outfic){
		DSO_Erreur(
			pGen,
			"Erreur ouverture fichier de sortie:%s\n",
			OutFic
		);
		return KO;
	}
	DSO_Trace(pGen, 3,"Début du tri du fichier:%s%s vers %s%s...\n", FicRep, FicDat, OutRep, OutFic);
	DSO_Trace(pGen, 3,"Taille du Buffer AVL:%ld\n", MaxNode);

	/*setvbuf( outfic, NULL, _IOFBF, 30000 );*/

	/* Génération et ouverture du fichier temporaire:						*/
	sprintf(tmpfic, "%sTMP%s", OutRep, FicOut);
	ftmp	=	(FILE *)fopen(tmpfic, "wb+");
	if (!ftmp){
		DSO_Erreur(
			pGen,
			"Erreur ouverture fichier temporaire:%s\n",
			tmpfic
		);
		return KO;
	}
	avl->lsnodes	=	NewListF( StdFillO, LstDellO, StdFindO );

	/* 3: Effectuer une boucle de lecture pour renseigner AVL:				*/
	/* Création du mini AVL pour bufferiser les lectures de Nodes:			*/
	miniavl				=	(AVLT *)calloc(1, sizeof(AVLT));
	/* On aura un seul élément fixe dnas la clé de l'AVL secondaire miniavl	*/
	/* qui sera le 1er champs (offset):										*/
	miniavl->nelt		=	1;
	miniavl->tbpos		=	(int *)calloc(1, sizeof(int));
	miniavl->modif		=	(int *)calloc(1, sizeof(int));

	/* -------------------------------------------------------------------- */
	/* Le seul élément de clé (n° 0):										*/
	/* Remarque: il n'y a plus dedécalage (1 pour champ 0 en ASC et -1 pour	*/
	/* 0 en DESC depuis que l'on gère un tableau de "modifiers":			*/
	miniavl->tbpos[0]	=	0;
	/* L'indexation se fera sur un long uniquement (offset), dont on init	*/
	/* la structure descriptive 'fmt':										*/
	miniavl->fmt		=	(UTI_TYPI *) calloc(1, sizeof(UTI_TYPI ));
	miniavl->fmt[0].Type= ORA_INT;
	miniavl->fmt[0].Lng = sizeof(long);
	miniavl->fmt[0].Convert = NULL;
	miniavl->fmt[0].Name = "offset";
	/* Initialisation de la méthode de comparaison des offsets:				*/
	miniavl->Cmp2	=	StdYCmp;
	miniavl->lsnodes	=	NewListF( SmplFillO, /*StdFillO LstDellO*/ NodeDellO, StdFindO );
	avl->miniavl=   miniavl;
	avl->lec	=	avl->miniavl->lec	=	f1;

	fprintf(stdout, "debut");

	/* ------------------------------------------------------------------	*/
	/* Nouveau bloc: 13, puis 8 secondes en mode debug pour 3200 lignes		*/
	/* à trier																*/
	/* Grâce à l'arbre AVL secondaire, puis au stockage des pseudo-			*/
	/* structures dans l'arbre AVL secondaire, on arrive à effectuer un		*/
	/* tri de 10190 en 4.33 secondes en mode RELEASE et 9 secondes en		*/
	/* mode DEBUG, avec un buffer de 10200. Cela correspond à entre 8 et	*/
	/* 9 milions de linges triées par Heure!!!!!							*/
	/* Bien sûr on va perdre un peu en réécrivant le fichier final, mais	*/
	/* c'est vraiement très bien !!!!!!!!!									*/
	/* -------------------------------------------------------------------- */
	DSO_Trace(pGen, 3,"Début boucle...\n");

	while (f1->status == OK){
		/* Memset: très important d'initialiser tout à -1					*/
		newnd	=	(FNODE *)calloc(1, sizeof(FNODE));
		memset(newnd, NULLF, sizeof(FNODE));
		newnd->key		=	ftell(f1->Handle->hFichier);
		/* REMARQUE: la nouvelle méthode avec MiniAVL et Fush fonctionne	*/
		/* très bien et amène un gain apprrament même pour des gros			*/
		/* fichiers. Elle n'est pas 'multissport' et réparti mais semble	*/
		/* correcte.														*/
		if (AVLFInsert(avl, newnd, ftmp)!=OK){
			break;
		}
		/* "flush" de l'arbre AVL secondaire, en fixant						*/
		/* comme paramètre MaxNode nombre maxi de noeauds dans l'avl		*/
		/* 'tampon'. Destruction si nécéssaires de certain Nodes, pour		*/
		/* faire de la place dans le tampon.								*/
		DelSecondaryTreeLV(5, avl->miniavl, ftmp, MaxNode);
	}
	/* Vider complètement l'arbre secondaire (sdauf si on lui trouvait		*/
	/* un usage à l'écriture:												*/
	DSO_Trace(pGen, 3,"Flush Tampon AVL...\n");
	FlushhSecondaryTreeLV(avl->miniavl, ftmp);
	/* L'arbre AVL est ici maintenat complètement écrit dnas le fichier		*/
	/* nommé 'ftp' (temporaire 'index').									*/
	/* Mains on est pas obligé de faire un flcose avant de finir			*/
	/* l'écriture du fichier définitif, A moins que l'on ne veuille			*/
	/* pouvoir récupérer l'index, si le file système est plein et que		*/
	/* l'on garde trace des tris effectués pour faire une reprsie sur		*/
	/* erreur.																*/
	/* donc on ne met pas pour l'instant de flose(ftmp);					*/
	/* Ceconde partie: il faut lire l'ARBRE AVL écrit sur diuque, dans		*/
	/* l'ordre croissant trié, puis écrire les offsets du fichier source	*/
	/* dans le bon ordre en fonction de l'arbre secondaire, et finir		*/
	/* dans l'ordre définitif: trié!										*/
	/* Normalement la structure du fichier index est la suivante:			*/
	/* - Le Premier objet est un UTI_FLST dont l'offset va de 0 à 15		*/
	/* - Le second est un objet de type UTI_FCEL dont l'offset va de 16		*/
	/*   à 27.																*/
	/* - Le 3ième est un objet de type UTI_FNODE dont l'offset va de 28		*/
	/*   28+sizeof(FNODE).													*/
	/* Tout ce qui nous intéresse au début est de lire le FNODE en			*/
	/* offset '28', qui est aussi la racine d'arbre AVL de tri.				*/
	/* A partir de cette seule racine, on peut trier tout le fichier		*/
	/* source selon les critères demandés (on peut très bien envisager		*/
	/* multi-critères et Ascendant ou descendant.							*/
	newnd	=	(FNODE *)calloc(1, sizeof(FNODE));
	memset(newnd, NULLF, sizeof(FNODE));
	/* Se positionner en offset sizeof(UTI_FLST)+sizeof(UTI_FCEL)			*/
	/*fseek(ftmp, sizeof(UTI_FLST)+sizeof(UTI_FCEL), SEEK_SET);				*/
	fseek(ftmp, (long )avl->root, SEEK_SET);
	fread(newnd, sizeof(FNODE), (size_t)1, ftmp);
	/* Parcourrir en profondeure en partant de la base gauche de			*/
	/* l'arbre pour aller var la base droite.								*/
	DSO_Trace(pGen, 3,"Parcours de l'index et écriture...\n");
	Retour	=	WriteWalkUp(newnd, ftmp, avl, outfic);		
	DSO_Trace(pGen, 3,"Tri du fichier ok...\n");
	fclose(ftmp);
	fclose(f1->Handle->hFichier);
	fclose(outfic);
	free(newnd);
	free(avl->tbpos);
	free(avl->modif);

	avl->tbpos = NULL;
	avl->modif = NULL;
	/* 4: destruction de la structure de lecture temporaire 'f1'			*/
	/*    utilisée pour le chargement:										*/
	UtiLectDelete(f1);
	return OK;
}
/********************************************************************************/
/* Passage d'un node à un aute:													*/
/* On effectue une lecture en position 'offset' dans le fichier, afin de remplir*/
/* le contenu de NODE.															*/
/* Pas besoin de faire de 'free' ou de 'czlloc', on réutilise le même espace	*/
/* mémoire.																		*/
/********************************************************************************/
FNODE	*NewFNODE(long offset, FNODE*old, FILE *ftmp)
{
	fseek(ftmp, offset, SEEK_SET);
	fread(old, sizeof(FNODE), 1, ftmp);
	return old;
}
/********************************************************************************/
/* Parcoure, puis écrit dans le bon ordre les lignes du fichier que l'on voulait*/
/* trier.																		*/
/********************************************************************************/
int WriteWalkUp(FNODE *racine, FILE *ftmp, AVLT *avl, FILE *outfic)
{
	char	*tampon;
	tampon	=	(char *)calloc(STBIG, sizeof(char));
	RecurWriteWalkUp(racine, ftmp, avl->lec->Handle->hFichier, outfic, tampon);
	free(tampon);
	return OK;
}
/********************************************************************************/
/* Ecriture de la liste d'offsets sources contenus dans l'attribut de l'AVL		*/
/* secondaire (fichier d'index tmp).											*/
/********************************************************************************/
int ListToDesti(long lsdata, FILE *ftmp, FILE *from, FILE *dest, char *tampon)
{
	UTI_FLST	flst;
	UTI_FCEL	fci;
	long		offsrc;

	/* Ecrire liste des lignes de lsdata du Node 'n', puis remettre		*/
	/* n->p->fg ou n->p->fd à NULLF:									*/
	fseek(ftmp, lsdata, SEEK_SET);
	fread(&flst, sizeof(UTI_FLST), 1, ftmp);
	/* Extraction des cellules:											*/
	flst.cur	=	flst.first;
	while (flst.nb){
		/* cellulle n° i:												*/
		fseek(ftmp, flst.cur, SEEK_SET);
		fread(&fci, sizeof(UTI_FCEL), 1, ftmp);
		/* Récupération de data:										*/
		offsrc	=	fci.data;
		/* Lecture de la ligne du fichier source dans ordre croissant	*/
		fseek(from, offsrc, SEEK_SET);
		fgets(tampon, STBIG, from);
		fputs(tampon, dest);
		flst.nb--;
		flst.cur	=	fci.next;
	}
	return OK;
}
/********************************************************************************/
/* Fonction d'écriture récursive des éléments de l'index fichier dans l'ordre	*/
/* croissant.																	*/
/* Cette fonction pourrait être améliorée si NewFNODE() stockait ses lectures	*/
/* en mémoire vide, ce qui permettrait de ne pas avoir à lire plusieurs fois les*/
/* même FNODES.																	*/
/********************************************************************************/
int RecurWriteWalkUp(FNODE *racine, FILE *ftmp, FILE *infic, FILE *outfic, char *tampon)
{
	FNODE		*n	=	racine, *f, c;

	if (!n){
		/* Arbre vide:				*/
		return OK;
	}else{
		if (n->fg!=NULLF){
			/* Appeller la récursivité GAUCHE								*/
			f	=	NewFNODE(n->fg, &c, ftmp);
			/* Appel récursif de n->fg:										*/
			RecurWriteWalkUp(f, ftmp, infic, outfic, tampon);
		}
		/* Lecture de la liste 'f->lsdata' est revoi dans une UTI_LST:		*/
		ListToDesti(n->lsdata, ftmp, infic, outfic, tampon);

		if (n->fd !=NULLF){
			f	=	NewFNODE(n->fd, &c, ftmp);
			/* Appel récursif de n->fg:										*/
			RecurWriteWalkUp(f, ftmp, infic, outfic, tampon);
		}

	}
	return OK;
}
/********************************************************************************/
/* 60) Encrypt().																*/
/* Codage des valeeurs stockées dansq les variables pour MdP, après connexion.  */
/********************************************************************************/
void Encrypt(char *pass)
{
	while (*(pass)!='\0'){
		(*pass++)='*';
	}
}
/****************************************************************************/
/* 68) get_dyn_statement().													*/
/* Fonction servant simplement à saisir une requête depuis l'entrée			*/
/* standarde 'stdin'.														*/
/****************************************************************************/
int get_dyn_statement(SCur *Cur)
{
	fgets(Cur->DynStmt, sizeof(Cur->DynStmt), stdin);
	Cur->DynStmt[strlen(Cur->DynStmt)-1]='\0';
	if (Cur->DynStmt[strlen(Cur->DynStmt)-1]==';'){
		Cur->DynStmt[strlen(Cur->DynStmt)-1]='\0';
	}
    return 0;
}
/****************************************************************************/
/* 70) ConfigBindVar().														*/
/* Si le nom de la structure "Source" est défini:							*/
/* - recherche de la source corespondante, et mettre à jour poslect de la	*/
/*   BindVariable, ainsi que la position dans la structure source de cette	*/
/*   Bind.																	*/
/* Si aucun nom n'est défini, on recherche la 1ère Source possédant ce nom	*/
/* de champ, et c'est celle-ci qui devient la source.						*/
/* REMARQUE: cette fonction peut s'appliquer aussi bien à une variable de	*/
/* type UTI_TYPO, si on veut configurer une BindVariable d'écriture, que de	*/
/* type UTI_TYPI, si il s'agit de configurer une variable "caculée" qui se	*/
/* rapporte à une autre variable d'une autre source.						*/
/****************************************************************************/
int ConfigBindVar(DSO_xGen *pGen, UTI_TYPO *typo, char *LectName)
{
	short		src, i;
	UTI_LECT	*pl;
	
	for (src = 0; src < pGen->nlect; src++){
		pl	=	pGen->TbLect[src];
		if  ( (pl) &&
			  ((!stricmp(pl->ReqName, LectName)) || (!strlen(LectName)))
			){
			/* On recherche le champ de nom correspondant dans la source    */
			/* de préfixe du "placeholder":									*/
			/* Rem: si le nom de la source est vide, on s'arrête au 1er		*/
			/* champ de la 1ere source dont le nom correspond:				*/
			/* d'où le OR strlen(LectName)==0.								*/
			for (i = 0; i < pl->Nchp; i++){
				if (!stricmp(typo->Name, pl->FmtI[i].Name)){
					/* Le champ est trouvé dans la souce indiquée=> OK		*/
					typo->posO		=	i;
					typo->poslect	=	pl->poslect;
					/* Remarque: pour un fichier en entrée, pl->FmtI[i].Lng */
					/* est la longueur en caractères et même si la donnée   */
					/* est de type entier, double.. OR, lorsque l'on va		*/
					/* écrire en sortie dans ORACLE, la donnée est convertie*/
					/* en un vrai entier ou double. La longueur de sortie   */
					/* n'est donc pas nécessairement la longueur de lecture.*/
					/* Pour un source de lecture ORACLE, c'est le cas, mais */
					/* pas lorsque l'on lit un fichier. Lorsque l'on va		*/
					/* faire la copie des données CopyDatToBind pour le		*/
					/* buffer d'écriture, il faudra copier 4 octets pour un */
					/* int, même si le champ dans le fichier est défini sur */
					/* 5 positions caractères.								*/
					typo->Type	=	pl->FmtI[i].Type;
					switch (typo->Type){
						case ORA_STR:
							/* lorsque l'on déclare la structure du fichier	*/
							/* en entrée, la taille de chq champ.Lng NE DOIT*/
							/* PAS TENIR COMPTE du \0. Dans ce cas on doit	*/
							/* l'ajouter au champ de sortie UNIQUEMENT pour	*/
							/* les fichiers!								*/
							/* En effet, pour les fichiers, si on a lecture	*/
							/* sans separateurs, il ne faut pas que taille	*/
							/* lue soit +1									*/
							/* Par contre pour les FETCH, le select_dp a	*/
							/* alloué 1 caractere de plus en prévision du \0*/
							if (pl->TypeLecture == FICHI){
								typo->Lng = pl->FmtI[i].Lng + 1;
							}else{
								typo->Lng = pl->FmtI[i].Lng;
							}
							break;
						case ORA_INT:
							typo->Lng = sizeof(long);
							break;
						case ORA_FLO:
							typo->Lng = sizeof(double);
							break;
						default:
							DSO_Erreur(
								pGen,
								"File:%s line:%d Type inconnu\n",
								__FILE__,
								__LINE__
							);
							return KO;
							break;
					}
					/* Trouvé=> sortir et OK */
					return OK;
				}
			}
			/* Non trouvé alors que la source indiquée existe=>Erreur:		*/
			/* Sauf si il n'y a pas de préfixe, auquel cas on ne sort pas	*/
			/* en erreur, mais on continue à la recherche dans les sources	*/
			/* suivantes:													*/
			/* MAIS ATTENTION: on pourrait tomber sur la mauvaise source si	*/
			/* on part du fait que l'on a le droit d'effectuer une recherche*/
			/* sans préfixe.												*/
			if (strlen(LectName)) break;	/* Sortie, message et KO		*/
		}
		/* On continue à la recherche du nonm de la source:					*/
	}
	DSO_Erreur(
		pGen,
		"Erreur file:%s line:%d Bind(%s#%s) non indentifiable\n",
		__FILE__,
		__LINE__,
		LectName,
		typo->Name
	);
	return KO;
}
/****************************************************************************/
/* 72) ListeLine().															*/
/* Lecture d'une ligne par Liste déjà chargée d'une table ou d'un fichier.	*/
/* La lecture consiste simplement à renvoyer l'élément courant et à passer	*/
/* au suivant:																*/
/* Remarque: comme la fonction 'ListeLine()' revient à faire pointer		*/
/* UTI_LECT->Data[l->Curline] sur l'élément cellule->data, lorsque l'on va	*/
/* détruire la structure de lecture, il ne faudra pas à la fois faire un	*/
/* free des pl->Data[pl->curline] et en plus des cellule->data, car sinon,	*/
/* on tenterait de faire un free 2 fopis sur les mêmes adresses.			*/
/* Donc, il faut faire attention à ne libérer qu'uine fois les poiinteurs	*/
/* à la destruction de la structure de lecture LISTE (que ce soit FETCH ou	*/
/* FICHIER.																	*/
/****************************************************************************/
int ListeLine(UTI_LECT *pl)
{
	/* ensuite passer au suivant:                                           */
	if (pl->memlist->cur){
		/* Avant tout retourner les infos ligne courrante:					*/
		pl->Data[pl->Curline] = (void **)pl->memlist->cur->data;
		pl->NbLigne++;
		pl->memlist->cur	=	pl->memlist->cur->next;
	}else{
		/* Préparer un eventuel parcour suivant en repassant au				*/
		/* début de liste:													*/
		pl->memlist->cur	=	pl->memlist->first;
		return FIN;
	}
	return OK;
}
/****************************************************************************/
/* 73) BTreeLine().															*/
/* La seule différence d'avec ListeLine, c'est que BTreeLine va parcourir	*/
/* une liste linéaire et ordonnée, dans laquelle chaque cellule a pour		*/
/* donnée, une autre liste possédant de 1 à n pseudo-structures (liste de	*/
/* listes). Si l'arbre binaire est un Index unique, on a une liste d'un seul*/
/* élément pas cellule, sinon on peut avoir plusieurs cellules (lignes de	*/
/* données comme pour une table ORACLE) par clé.							*/
/****************************************************************************/
int BTreeLine(UTI_LECT *pl)
{
	UTI_LST	*listline,
			*memlist;
	
	memlist = pl->memlist;
	/* ensuite passer au suivant:                                           */
	if (memlist->cur){
		/* récupérer la liste de la cellule courrante:						*/
		listline = (UTI_LST *)memlist->cur->data;
		if (listline->cur){
			pl->Data[pl->Curline]	=	(void **)listline->cur->data;
			listline->cur			=	listline->cur->next;
			return OK;
		}else{
			memlist->cur	=	memlist->cur->next;
			if (!memlist->cur){
				/* Préparer un eventuel parcour suivant en repassant au		*/
				/* début de liste:											*/
				memlist->cur	=	memlist->first;
				listline		=	(UTI_LST *)memlist->cur->data;
				listline->cur	=	listline->first;
				return FIN;
			}else{
				listline				=	(UTI_LST *)memlist->cur->data;
				listline->cur			=	listline->first;
				pl->Data[pl->Curline]	=	(void **)listline->cur->data;
				listline->cur			=	listline->cur->next;
				return OK;
			}
		}
	}else{
		return FIN;
	}
	return OK;
}
/****************************************************************************/
/* 73 bis) BindFetchLine( ).												*/
/* Fetch des requêtes où il y a des BINDS à renseigner, donc, typiquement	*/
/* des SELECT c1, c2, L1#c3, c4 ... FROM ... WHERE c1=L2#c1 and c2=L1#c2 AND*/
/* ... où l'on peut avoir plusieurs origine des sources de lectures pour	*/
/* alimenter les BINDS.														*/
/*																			*/
/* A la différence des SELECT sans BINDS, il faut que tout le bloc de la/des*/
/* lecture(s) source(s) soit (aient) été chargé, car il faut alors copier	*/
/* toutes les donées référencées Li#cj[1..MaxBuf] dans les lignes de:		*/
/* pl->bind_dp->V[].														*/
/* La logique n'est donc pas la même car il faut attendre la fin du bloc	*/
/* source pour pouvoir copier dans pl->bind_dp->V[] les données source.		*/
/*																			*/
/* Alors que dans les SELECT "simples", au contraire, on incrémente			*/
/* simplement le compteur Curline, et le SQL for :n FETCH est fait la 1ère	*/
/* fois lorsque le bloc est vide, puis ensuite à chaque fois que le le bloc	*/
/* a été vidé et que l'on relance le Fetch.									*/
/****************************************************************************/
short BindFetchLine(UTI_LECT *pl, short evnS, short status)
{
	DSO_xGen	*pGen	=	pl->pGen;
	SCur		*pCur	=	pGen->Curs[pl->cnx];
	int			nlignes;

	if (!pl){
		return KO;
	}else if (pl->status != OK){
		/* Ne pas re-vider le buffer si on l'a déjà fait:					*/
		return pl->status;
	}
	/************************************************************************/
	/* Transférer les données de l1 dans le buffer de l2 si le buffer n'est	*/
	/* plein, et, sinon, le vider en ecrivant la requete:					*/
	if (pl->Curline < pl->Maxbuf){
		if (status == FIN){
			if (evnS >= 0){
				/* Si il s'agit de l'écriture de ruptures, on a 1 coup de	*/
				/* retard, on écrit dernière ligne avant de vider le buffer	*/
				if (CopyDatToBind(pl, evnS) == YES){
					pl->Nbuf++;
					pl->Curline++;
				}
			}

			#ifdef UTI_DBG
				if ((pl->NbLigne % MAXARRAY == 0) || (pl->status == FIN)){
					fprintf(stdout, "\r\t\t\t\t reading:%26s...", pl->ReqName);
				}
			#endif

			#ifdef UTI_DBG
				if ((pl->NbLigne % MAXARRAY == 0) || (pl->status == FIN)){
					fprintf(stdout, "\rNbLigne=%0.9ld", pl->NbLigne);
				}
			#endif

			/* Le champ 'pl->Nbuf' est mis à jour dans LectFetchLine().		*/
			nlignes = LectFetchLine(pCur);

			#ifdef UTI_DBG
				if ((pl->NbLigne % MAXARRAY == 0) || (pl->status == FIN)){
					fprintf(stdout, "\rNbLigne=%0.9ld", pl->NbLigne);
				}
			#endif

			/* Vider le buffer:												*/
			pl->Nbuf	=	0;
			pl->Curline	=	0;
			return (pl->status = FIN);
		}else{
			/* Ajouter la ligne Curline de from dans pl sans écrire:		*/
			/* On ajoute tous les champs									*/
			if (CopyDatToBind(pl, evnS) == YES){
				pl->Nbuf++;
				pl->Curline++;
			}
		}
	}else{
		#ifdef UTI_DBG
			if ((pl->NbLigne % MAXARRAY == 0) || (pl->status == FIN)){
				fprintf(stdout, "\r\t\t\t\t reading:%26s...", pl->ReqName);
			}
		#endif

		#ifdef UTI_DBG
			if ((pl->NbLigne % MAXARRAY == 0) || (pl->status == FIN)){
				fprintf(stdout, "\rNbLigne=%0.9ld", pl->NbLigne);
			}
		#endif

		/* Le champ 'pl->Nbuf' est mis à jour dans LectFetchLine().		*/
		nlignes = LectFetchLine(pCur);

		#ifdef UTI_DBG
			if ((pl->NbLigne % MAXARRAY == 0) || (pl->status == FIN)){
				fprintf(stdout, "\rNbLigne=%0.9ld", pl->NbLigne);
			}
		#endif

		/* Vider le buffer:													*/
		pl->Nbuf	=	0;
		pl->Curline	=	0;
		/* Ajouter la ligne Curline de from dans pl sans écrire:			*/
		/* On ajoute tous les champs										*/
		/* On ajoute cette ligne que si le status d'entrée n'est pas FIN	*/
		/* c'est à dire qu'il y a une ligne disponible. En effet, le		*/
		/* buffer plein et la fin de la source peuvent coïncider.			*/
		/* Par contre, pour, les ruptures, on doit copier le SDAt même		*/
		/* lorsque status=FIN.												*/
		if ((status == OK) || (evnS >= 0)){
			if (CopyDatToBind(pl, evnS) == YES){
				pl->Nbuf++;
				pl->Curline++;
			}
		}
		/* Dans le cas des ruptures, si le buffer est plein et que la		*/
		/* source indique FIN, on vide le buffer, MAIS il reste un SDat		*/
		/* à écrire. Comme on ne repassera plus ICI, on doit l'écrire		*/
		/* en vidant le buffer:												*/
		/* En effet, au contraire de la séquence habituelle d'écriture		*/
		/* ou on arrive dans cette présente fonction que si FetchOrRead		*/
		/* a retourné OK (et qu'il reste donc au - 1 ligne à copier),		*/
		/* Les ruptures peuvent appeller la présente fonction avec FIN		*/
		if ((evnS >= 0) && (status == FIN)){

			#ifdef UTI_DBG
				if ((pl->NbLigne % MAXARRAY == 0) || (pl->status == FIN)){
					fprintf(stdout, "\rNbLigne=%0.9ld", pl->NbLigne);
				}
			#endif


			/* Le champ 'pl->Nbuf' est mis à jour dans LectFetchLine().		*/
			nlignes = LectFetchLine(pCur);

			#ifdef UTI_DBG
				if ((pl->NbLigne % MAXARRAY == 0) || (pl->status == FIN)){
					fprintf(stdout, "\rNbLigne=%0.9ld", pl->NbLigne);
				}
			#endif

			pl->Nbuf	=	0;
			pl->Curline	=	0;
			return(pl->status = FIN);
		}
	}
	return  OK;
}
/****************************************************************************/
/* FetchLine pour les SELECT sans Binds:									*/
/* 73 ter) SmplFetchLine( ).												*/
/*																			*/
/* A la différence des SELECT avec BINDS, le bloc est lu la 1ère fois, du	*/
/* coup on effectue dès la 1ère fois un for :n FETCH car il n'y a pas de	*/
/* BINDS, on a donc pas besoin d'arriver en fin pour référencer des binds.	*/
/****************************************************************************/
short SmplFetchLine(UTI_LECT *pl)
{
	DSO_xGen	*pGen	=	pl->pGen;
	SCur		*pCur	=	pGen->Curs[pl->cnx];
	int			nlignes, e;
	/* Décider si il faut extraire une ligne du buffer dejà prète			*/
	/* ou bien, recharger le buffer:										*/
	/* Liberation des champs avant allocation et copie dans champs précédent*/
	/* (avant FETCH).														*/
	/* Le problème, si une SYNCHRO est utilisée, c'est que on va ne vouloir */
	/* Copier les infos dans SDat, que si la synchro est vraie. Il en va de */
	/* même pour les évènements de ruptures qui ne devront être lancés que  */
	/* si la synchro etait vraie au tour précédent							*/
	/* En plus cela se complique car on peut avoir plusieurs évènements à   */
	/* surveiller (SYNCHRO et SYNCINF par exemple)							*/
	/* et dans ce cas, il faut générer un SDat différent par evènement de   */
	/* Synchro à surveiller:												*/
	/* Le mieux est peut être que ce soit le programme qui gère dans ce cas */
	/* les ruptures dans els évènements de synchro.							*/
	if (!pl->refsync){
		if (InitStruc(pCur->reflec, 0) != OK) return KO;
	}else{
		for (e = 0; e < pl->refsync->NEvts; e++){
			if (pl->refsync->EvState[pl->poslect][e]){
				/* l'evènement de synchro e est vérifié=> transférer dans	*/
				/* SDat lié à l'évènement:									*/
				if (InitStruc(pCur->reflec, e) != OK) return KO;
			}
		}
	}
	/* Y-a-t-il déjà une ligne prète à l'emploi ?							*/
	if (pl->Curline < pl->Nbuf-1){
		/* La ligne est prète à être utilisée=> pas besoin de FETCHER:		*/
		pl->Curline++;

		/* ---------------------------------------------------------------- */
		/* Nouveau: 26/04/2006:												*/
		/* Filtre en sortie de lecture: si la ligne doit être filtrée on	*/
		/* retourne FILTERED, ainsi la présente fonction est apellée pour la*/
		/* ligne suivante jusqu'à ce que les critères correspondent et ne	*/
		/* filtrent pas.													*/
		/* ---------------------------------------------------------------- */
		if (EvalLINE(pl, -1) == NO){
			return FILTERED;
		}
		/* ---------------------------------------------------------------- */
		/* FIN Nouveau: 26/04/2006:											*/
		/* ---------------------------------------------------------------- */

	}else{
		if ((pl->Nbuf == pl->Maxbuf) || (pl->NbLigne == 0)){
			/* La première fois on affiche trace de début de lecture:		*/
			if (pl->NbLigne == 0){
				DSO_Trace(
					pGen,
					3,
					"Déroulement du Curseur:%s...",
					pl->ReqName
				);
			}
			/* On fetche le curseur associé à la structure de lecture:		*/
			/* On FETCHE le paquet suivant:									*/
			#ifdef UTI_DBG
				if ((pl->NbLigne % MAXARRAY == 0) || (pl->status == FIN)){
					fprintf(stdout, "\r\t\t\t\t reading:%26s...", pl->ReqName);
				}
			#endif

			#ifdef UTI_DBG
				if ((pl->NbLigne % MAXARRAY == 0) || (pl->status == FIN)){
					fprintf(stdout, "\rNbLigne=%0.9ld", pl->NbLigne);
				}
			#endif

			/* Le champ 'pl->Nbuf' est mis à jour dans LectFetchLine().		*/
			nlignes = LectFetchLine(pCur);

			#ifdef UTI_DBG
				if ((pl->NbLigne % MAXARRAY == 0) || (pl->status == FIN)){
					fprintf(stdout, "\rNbLigne=%0.9ld", pl->NbLigne);
				}
			#endif


			if (nlignes > 0){
				/* On repasse à la première ligne:							*/
				pl->Curline = 0;
			}

			/* ------------------------------------------------------------ */
			/* Nouveau: 26/04/2006:											*/
			/* Filtre en sortie de lecture: si la ligne doit être filtrée on*/
			/* retourne FILTERED, ainsi la présente fonction est apellée	*/
			/* pour la ligne suivante jusqu'à ce que les critères			*/
			/* correspondent et ne filtrent pas.							*/
			/* ------------------------------------------------------------ */
			if (EvalLINE(pl, -1) == NO){
				return FILTERED;
			}
			/* ------------------------------------------------------------ */
			/* FIN Nouveau: 26/04/2006:										*/
			/* ------------------------------------------------------------ */

		}else{
			/* On a dejà tout fetché la derniere fois donc on viens de		*/
			/* finir de vider le dernier buffer:							*/
			pl->status = FIN;
		}
	}
	/* La ligne est lue: evaluer si elle doit être filtrée ou non:			*/
	/* De plus !!! si la ligne est sensée être filtrée, ne doit on pas		*/
	/* pas laisser pl->NbLigne inchangé ???									*/
	/* A terme, il ne faudra plus incrémenter NbLigne si EvalLine est faux  */
	/* Par contre, il faudra un compteur par filtre, permettant de dire		*/
	/* pour chaque filtre de niveau "post-ligne", combien de lignes on été  */
	/* filtrées																*/
	/*EvalLINE(pl, 0);*/
	
	/* Calculer les ruptures liées à la structure courrante:				*/
	/* ou bien à chacun des évènements de synchro:							*/
	if (!pl->refsync){
		if (ComputeRupt(pl, 0) == KO) return KO;
	}
	if (pl->status == KO){
		DSO_Erreur(
			pGen,
			"File:%s Line:%d Erreur sur LectFecthLine()\n",
			__FILE__,
			__LINE__
		);
		return KO;
	}else if (pl->status == FIN){
		DSO_Message(pGen, -1, "Fin de Curseur Atteint\n");
		return FIN;
	}
	/* On incrémente le compteur de lignes lues:							*/
	if (pl->status == OK) pl->NbLigne++;

	#ifdef UTI_DBG
	if ((pl->NbLigne % MAXARRAY == 0) || (pl->status == FIN)){
		fprintf(stdout, "\rNbLigne=%0.9ld", pl->NbLigne);
	}
	#endif
	
	return (pl->status);
}
/****************************************************************************/
/* 74) FetchLine().															*/
/* Lecture d'une ligne par FETCH au sein d'une structure de LECTURE.		*/
/****************************************************************************/
int FetchLine(UTI_LECT *pl)
{
	short	Retour;

	if (pl->NfmtO> 0){
		/* FETCH avec Binds qu'elles soient côté SELECT CLAUSE ou bien		*/
		/* WHERE CLAUSE. Dans cas on se comporte un peu comme pour les		*/
		/* écritures car on a un FOR :n avec n = Nbuf						*/
		if (BindFetchLine(pl, -1, pl->status) == KO){
		/*if (UtiWrite(pl, -1, pl->status) == KO){*/
			return KO;
		}
	}else{
		/* ---------------------------------------------------------------- */
		/* FETCH simple sans Binds											*/
		/* Dans ce cas on a un FOR :n avec n = Maxbuf.						*/
		/* ---------------------------------------------------------------- */

		/* ---------------------------------------------------------------- */
		/* NOUVEAU: 26/04/2006:												*/
		/* FILTRE de sortie de lecture: avant nous n'avions eu besoin que de*/
		/* filtres en entrée des écritures. Il semble pratique de pouvoir	*/
		/* mettre aussi des filtres en sortie des lectures (fichiers/base).	*/
		/* On doit tester si la ligne est filtrée ou non.					*/
		/* En effet si c'est le cas, on doit passer à la suivante:			*/
		/* On a juste rajouté le WHILE.										*/
		/* ---------------------------------------------------------------- */
		while ((Retour = SmplFetchLine(pl))== FILTERED){
			/* ------------------------------------------------------------ */
			/* On a pas pu garder la ligne en SORTIE de SELECT/READ:		*/
			/* Nous devons alors:											*/
			/* - Soit incrémenter le n° de ligne (si l'en reste encore)		*/
			/* - Soit si la ligne suivante n' est pas disponible effectuer	*/
			/*   la lecture d'un nouveau bloc.								*/
			/* ------------------------------------------------------------ */
		}
	}
	if (pl->status == OK){
		RgLINE(pl, 0);
	}

	return (pl->status);
}
/****************************************************************************/
/* 75) CopyDatToPrev().														*/
/* Dans le cadre des ruptures, on gère à la fois la lecture courante et		*/
/* précédente.																*/
/* Donc dans le cas des lectures par FETCH, on recopie la lecture du champ	*/
/* n°i dans la structure précédente.										*/
/****************************************************************************/
short CopyDatToPrev(SCur *pCur, int i, int evn)
{
	short		type;
	long		lng;
	void		**dat;
	UTI_LECT	*pl	=	pCur->reflec;
	
	type	=	pCur->select_dp->T[i];
	lng		=	pCur->select_dp->L[i];
	
	/* pseudo-structure de la ligne courante du buffer:						*/
	dat	=	&pl->SDat[evn][i];
	/* Mais on vérifie que la source n'est pas NULLE						*/
	/* car elle peut l'être si la donnée ORACLE l'est:						*/
	if (!pl->Data[pl->Curline][i]){
		*dat	=	NULL;
		return OK;
	}
	/* Mise à jour de la taille réservée pour la copie des données.         */
	/* Et reservation de l'espace nécessaire:								*/
	if ( ((*dat) = calloc(lng, (size_t)1)) == NULL){
		return KO;
	}
	/* Copie de la donnée:													*/
	memcpy(*dat, pl->Data[pl->Curline][i], lng);
	/* Maintenant SDat est à jour:											*/
	return OK;
}
/****************************************************************************/
/* 76) ControleTriSynchro().												*/
/* Normalement, dans le cadre des synchros, les sources doivent être triées	*/
/* Il en va de même dans le cas des ruptures.								*/
/* Cette fonction contrôle l'ascendance de la progression des lignes au sens*/
/* de la clé et signale toute erreur de croissance.							*/
/****************************************************************************/
int ControleTriSynchro(UTI_LECT *l, int evn)
{
	UTI_SYNC	*S;
	
	if (!l->refsync) return OK; /* ne fait pas partie  d'une synchro        */
	/* Pour l'instant on met && RuptTrue parceque les						*/
	/* Synchros sans Ruptures n'on pas de SDat !!!							*/
	/* Mais à enlever plus tard !!!											*/
	/* Pour chaque source on vérifie que l'ordre est croissant:				*/
	S	=	l->refsync;
	
	if (StdUCmp(l, S->IChps[l->SyncOrder], S->nchps, evn) == SYNCINF){
		/* Générer un message d'erreur: */
		if (l->TypeLecture == FICHI){
			DSO_Erreur(
				l->pGen,
				"Synchro:Erreur de tri objet fichier:%s, ligne:%ld clé décroissante\n",
				l->ReqName,
				l->Handle->NbEnreg
			);
		}else{
			DSO_Erreur(
				l->pGen,
				"Synchro:Erreur de tri objet fetch:%s, ligne:%ld clé décroissante\n",
				l->ReqName,
				l->NbLigne
			);
		}
		return KO;
	}
	return OK;
}
/****************************************************************************/
/* 77) InitStruc().															*/
/* Le but de cette fonction qui est appellée dans les FetchLine ou ReadLine	*/
/* (avec evn si un synchro existe et zéro sinon) est simplement de:			*/
/* - Transférer les données courrantes dans les données SDat[evn]			*/
/* - Mais aussi de tester les filtres par la fonction KeepLine, pour savoir	*/
/*   si la donnée doit être comptabilisée dans SDat ou non.					*/
/* - Une 3ième fonctionalité a été ajoutée. Il s'agit de comparer pour la	*/
/*   même structure de lecture (qu'on ait ruptures ou synchro), les SDat	*/
/*   Datas, afin de savoir si la source est triée croissante ou non. Car en	*/
/*   effet, si l'ordre n'est pas croissant, il faut le signaler par une		*/
/*   erreur.																*/
/****************************************************************************/
int InitStruc(UTI_LECT *l, int evn)
{
	int		i, LineKeep, RuptTrue;
	SCur	*pCur;
	
	pCur = l->pGen->Curs[l->cnx];
	/* On initialise et libere la memoire que dans le cas ou ce n'est		*/
	/* pas la 1ere fois.													*/
	/* Lorsque l'on passe ici depuis fetch on a necessairement le nb		*/
	/* ligne different de 0, et pour la lecture en fichier, uniquement		*/
	/* a partir de la seconde fois.											*/
	RuptTrue = (l->SDat) && (l->SDat[evn]);
	/* La ligne déjà chargée au tour précédent devait elle être filtrée?	*/
	LineKeep = TestLINE(l, evn);
	
	if (l->NbLigne){
		if (RuptTrue){
			/* Contrôle d'ascendance de tri lorsqu'une Synchro existe       */
			/* lorsque l'on aura simplement unniquement une rupture         */
			/* il faudra voir comment procéder.								*/
			if ((l->status != FIN) && (ControleTriSynchro(l, evn)==KO)) return KO;
		}
		/* Initialisation des pointeurs membres:							*/
		for (i = 0; i < l->NfmtI; i++){
			/* Liberer memoire allouee lors de derniere lecture:			*/
			/* mais uniquement lorsque l'on est en mode FICHIER				*/
			/* car en effet lorsque l'on est en mode FETCH, les ptr			*/
			/* ->Data[i] pointent juste sur select_dp->V[i] qui eux			*/
			/* sont désalloué en fin de programme.							*/
			
			/* Remarque: en ce qui concerne SDat, et contrairement à Data   */
			/* qui est Bufferisé sous forme d'un tableau de pointeurs, SDat */
			/* n'est pas sous forme de tableau. Cependant, lorsque l'on va  */
			/* gérer les Synchronisations en association avec les ruptures  */
			/* Il sera nécessaire utltérieurement peut-être de gérer un		*/
			/* tableau de SDat, mais non pas en relation avec bufferisation */
			/* Mais du fait que ll'on ne comparera pas forcément l'élément  */
			/* précédent (juste avant) et l'élément courrant pour savoir si */
			/* il y a rupture ou non, MAIS l'élément courrant quand un evnt */
			/* se produit, avec le précdent tel qu'il était la dernière fois*/
			/* que l'évènement de synchro s'étati produit. Si tableau de    */
			/* de SDat il devait y avoir, il serait lié au nombre d'evnts   */
			/* de synchro à surveiller (voire ultérieurement).				*/
			if (RuptTrue && (LineKeep == YES)){
				/* On gère des ruptures donc 2 structures:					*/
				if (l->SDat[evn][i]) free(l->SDat[evn][i]);
				if (l->TypeLecture == FICHI){
					/* Pour fichiers, Sdat hérite de Data, puis Data sera	*/
					/* réalloué par la lecture suivante:					*/
					l->SDat[evn][i]			=	l->Data[l->Curline][i];
					l->Data[l->Curline][i]	=	NULL;
				}else{
					/* Pour les Fetch, il faut simplement copier structure:	*/
					/* Data dans la structure SDat, la structure Data pointe*/
					/* toujours sur SelectDP qui lui sera libéré qu'en fin	*/
					/* de programme.										*/
					if (CopyDatToPrev(pCur, i, evn)){
						DSO_Erreur(
							l->pGen,
							"File:%s line:%d Erreur d'allocation mémoire\n",
							__FILE__,
							__LINE__
						);
						return KO;
					}
				}
			}else{
				if (l->Data[l->Curline]){
					/* Cas habituel sans ruptures:		*/
					if (l->TypeLecture == FICHI){
						if (l->Data[l->Curline][i]) free(l->Data[l->Curline][i]);
					}
					l->Data[l->Curline][i]	=	NULL;
				}else{
					break;
				}
			}
		}
		/* L'indicateur qui dit si la structure de sauvegarde a déjà été	*/
		/* renseignée auparavant pour cet evnt de synchro passe à VRAI:		*/
		l->LastSD[evn]	=	1;
	}
	return OK;
}
/****************************************************************************/
/* 78) UtiLectInitRupt().													*/
/* Initialisation des Ruptures:												*/
/* UTI_LECT *l: adresse du pointeur de structure de lecture:				*/
/* SDat:        tableau de pointeurs sur des pseudo-structures				*/
/*              représentant les lignes précédentes, sauvées pour chacun	*/
/*              des évènements de Synchronisation. Dans le cas des			*/
/*              ruptures sur une structure de lecture "simple", le tableau	*/
/*              ne possède qu'un seul élément. Dans le cas des SYNCHRO, le	*/
/*              tableau possède autant d'éléments qu'il y a d'évènements	*/
/*              de Synchro gérés.											*/
/* NRupt:       nombre d'éléments de clé de rupture dans le tableau des		*/
/*              masques.													*/
/* OrderRupt:   tableau des positions des champs de clé de rupture dans la	*/
/*              structure (en partant de 0).								*/
/* MaskRupt:    tableau des masques de déclenchement des action de rupture.	*/
/*              exemple: pour 2 champs de ruptures, si l'on veut déclencher	*/
/*              lorsque au - un des 2 champs est en rupture, on aura:		*/
/*              {RUPTOR, RUPTOR}.											*/
/*              si on veut avoir un déclenchement uniquement si les 2 champs*/
/*              sont en rupture, on codera {RUPTON, RUPTON}					*/
/* EvnRupt:     tableau de pointeurs sur les fonctions appellées lorsque les*/
/*              masques de ruptures se produisent.							*/
/* Nevnt:       Nombre d'évènements de rupture surveillés.C'est la taille du*/
/*              tableau EvnRupt.											*/
/* Remarques:																*/
/* Le fait que l'on gère un tableau d'états précédents (de lignes préc),	*/
/* est lié à la nécessité de sauvegarder la dernière ligne, MAIS pas		*/
/* n'importe laquelle. En effet, si l'on veut faire une requète:			*/
/* SELECT..COUNT(*),SUM(col),...GROUP BY col1,col2..						*/
/* la ligne précédente, ou pseudo-structure correspondante, ne doit être	*/
/* sauvegardée, que lorsqu'il y a bien synchronisation. En effet, dans le	*/
/* cas contraire, ce seraient des lignes intermédiaires et ne faisant pas	*/
/* parti du résultat qui seraient stockées inconditionellement comme ligne	*/
/* précédente, servant au comptage/sommage des données. Ainsi le total		*/
/* serait FAUX (il prendrait en compte toutes les lignes comme dans le cas	*/
/* d'un SUM() .. GROUP .. BY sans jointure.									*/
/* De même, pour un évènement de SYNCHRO du type SELECT..WHERE NOT EXISTS...*/
/* GROUP BY, il faut que la donnée précédente ne soit stockée, que lorsque	*/
/* la ligne n'existe pas dans l'autre source de donnée, et, donc lorsque	*/
/* l'évènement source1 < source2 se produit. Du coup, puisque l'on peut		*/
/* être amené à gérer les 2 types d'évènements de Synchro dans la même		*/
/* "pseudo-requête", il est nécessaire que l'on gère autant de SDat qu'il y	*/
/* a d'évènements de Synchro.												*/
/* De plus, la structure de lecture, doit "se souvenir" de l'état précédent	*/
/* de l'évènement de SYNCHRO, pour transférer/sauver la ligne que lorsque	*/
/* l'evènement est vérifié (se produit).									*/
/*																			*/
/* Autre remarques: à terme, il serait peut être bien de prévoir les		*/
/* posibilités suivantes:													*/
/* 1- Pouvoir gérer les champs de comptage COUNT(*), ainsi que de sommage	*/
/*    SUM(col), ou autres, par des symboles et noms de colonnes spéciaux	*/
/* 2- Lié à cette dernière remarque, ces champs spéciaux seraient du coup,	*/
/*    gérés de façon dynamique, c'est à dire que l'on ne créerait pas de	*/
/*    structure de classe de stockage "AUTO" ou "STATIC" dont on mettrait	*/
/*    les adresses dans le tableau de pseudo-structures, MAIS, que l'on		*/
/*    allouerait dynamiquement ces champs par des calloc.					*/
/* 3- Lié au 2 précédents points, on aurait plus besoin de passer ***SDat	*/
/*    en paramètre, et il suffirait de regarder si la structure de lecture	*/
/*    est liée ou non à une SYNCHRO, et si oui, on allouerait autant de		*/
/*    pseudo-structures dans le tableau, qu'il y a d'éléments de synchro à	*/
/*    gérer. Par oppposé, si il n'y a pas de synchro, on créerait juste un	*/
/*    tableau à un seul pointeur de pseudo-structure.						*/
/*																			*/
/* 4- Enfin, on pourrait coder le constructeur de ruptures de la façon		*/
/*    suivante: UtiLectCreate(l, (3, "banque","guichet","contrat",		*/
/*    3,"COUNT(*)=nbcptes","SUM(nbrtival)=tottival","SUM(valbours)=totbours"*/
/*    , 2, "banque", "guichet",											*/
/*    3,"COUNT(*)=nbguich","SUM(nbrtival)=totivalg","SUM(valbours)=totbourg"*/
/*																			*/
/*    Ce constructeur, par exemple, signifierait:							*/
/*    - Créer une RUPTURE sur la structure de lecture l en gérant les 2		*/
/*      Ruptures suivantes:													*/
/*      1-les ruptures sur un des 3 champs nommés banque,guichet,contrat*/
/*      lorsque l'un de ces champs est en rupture, gérer les 3 calculs:		*/
/*      a: COUNT(*) et mettre le résultat dans le champ de nom "nbcptes"	*/
/*      b: SUM(nbrtival) et mettre le résultat dans le champ "tottival"		*/
/*      c: SUM(valbours) et mettre le résultat dans le champ "totbours"		*/
/*      2-les ruptures sur un des 2 champs nommés banque,guichet			*/
/*      lorsque l'in de ces 2 champs est en rupture, gérer les calculs:		*/
/*      d: COUNT(*) et mettre le résultat dans le champ de nom "nbguich",	*/
/*      e: SUM(nbrtival) et mettre le résultat dans "totivalg",				*/
/*      f: SUM(valbours) et mettre le résultat dans le champ nommé totbourg	*/
/*																			*/
/* Il faut noter que toutes les suite de champs de ruptures gérées doivent	*/
/* être un sous-ensemble de la liste des champs ayant servi à l'ORDER BY	*/
/* de la requête, ou au tri SORT du fichier en entrée. De plus, il est		*/
/* nécessaire de déclarer les champs de comptage: "nbcptes", "totival",		*/
/* "totbours", "nbguich", "totivalg", "totbourg", comme des champs de la	*/
/* structure FmtI, mais au delà de NbFmtI et en deçà de NbChps (c'est à dire*/
/* les champs de la fin des pseudo structures, qui sont gérés par malloc()	*/
/* mais qui ne font pas partie des champs extraits des données d'entrée		*/
/*																			*/
/* Il faudrait ensuite créer des fonctions de cumul/comptage standardes		*/
/* prennant en charge automatiquement les SUM, et COUNT en fonction du		*/
/* champ concerné. Enfin, les structures MaskRupt, EvnRupt serainet générés	*/
/* automatiquement en fonction des informations ci-dessus.					*/
/* Et pour conclure, il ne faudrait pas oublier de libérer les champs de	*/
/* calculs alloués dynamiquement.											*/
/****************************************************************************/
DLLSO	short UtiLectInitRupt(
			UTI_LECT	*l,
			void		***SDat,
			short		NRupt,
			int			*OrdeRupt,
			MASK		*MaskRupt,
			UTI_FCTRUPT	*EvnRupt,
			short		Nevnt)
{
	int		i,	neS,	e;
	
	/* Partie Ruptures:     */
	l->SDat		=	SDat;
	l->NRupt	=	NRupt;
	l->OrdeRupt	=	OrdeRupt;
	l->MaskRupt	=	MaskRupt;
	l->EvnRupt	=	EvnRupt;
	l->Nevnt	=	Nevnt;
	/* Initialiser pointeurs des champs individuels des pseudo-strucutres   */
	/* de sauvegarde:														*/
	if (l->refsync){
		/* Si il y a une référence de synchro, le nombre de lignes			*/
		/* précédentes à sauver est le nombre d'évènements de synchro:		*/
		neS	=	l->refsync->NEvts;
	}else{
		/* Sinon le nombre de lignes précédentes à sauvegader est de 1:		*/
		neS = 1;
	}
	for (e = 0; e < neS; e ++){
		/* On initialise à NULL les champs de la structure temporaire:		*/
		for (i = 0; i < l->Nchp; i++){
			l->SDat[e][i] = NULL;
		}
	}
	/* Initialisation des champs de rupture:								*/
	for (i = 0; i < NRupt; i++){
		/* Par defaut tous les champs de rupture sont en rupture:			*/
		l->TbRupt[i] = RUPTON;
	}
	return OK;	/* OK */
}
/****************************************************************************/
/* 79) UtiLectInitRupt2().													*/
/* Même version que la précédente, MAIS 2 différences:						*/
/* - On ne pointe plus sur des tableaux de classe "STATIC", mais on alloue	*/
/*   la mémoire.															*/
/* - Les SDat ne seront plus classe "AUTO" ou "STATIC", mais allouées sur le*/
/*   tas.																	*/
/* Si on alloue une rupture par cette fonction, on devra libérer la mémoire	*/
/* allouée.																	*/
/* Le nombre de SDat allouées, dépendra de si il y a ou non une SYNCRO. si	*/
/* il y en a une ce sera le nombre d'évènement de synchro surveillés.		*/
/* Dans le cas contraire, il n'y aura qu'un élément au tableau SDat.		*/
/* En entrée:																*/
/* - l			: structure de lecture sur laquelle on veut poser la		*/
/*                rupture.													*/
/* - Nevnt		: Nombre d'éléments "évènement de rupture. Nombre de		*/
/*                fonctions présentes dans le tableau de pointeurs de		*/
/*                fonction de déclechement.									*/
/* - MaskRupt:    Tableau des indicateurs de ruputure.						*/
/* - EvnRupt:     Tableau des évènement (pointeurs de fonctiond) déclenchés	*/
/*                pour les positions du MASQUE.								*/
/* - Nrupt:		  Nombre de champs constituant la rupture.					*/
/* - Ncalc:		  Nombre de variables calculées à intégrer à l'automatisme	*/
/* - SUIVENT:     une suite de chaînes de caractères dévrivant les variables*/
/*                de rupture, qui sont du style:							*/
/*                ":RENC1#NBRTIVAL", ou bin "CPTR2#guichet", où bien sûr	*/
/*                'guichet', et 'nbrtival' sont des champs ou colonnes		*/
/*                valides des structures de lecture 'cptr2' et 'renc1'.		*/
/*																			*/
/* Remarque1: la syntaxe de définition du nom des champs paticipant à la	*/
/*            rupture est un peu barbare, mais elle est indispensable.		*/
/*            En effet, pplusieurs sources différentes peuvent partager un	*/
/*            nom de champ et cela semble même logique que dans des			*/
/*            requêtes fonctionelles courante, on retrouve le même nom de	*/
/*            colonnes à divers endroits. Donc, préciser le nom de la source*/
/*            est impératif. Comme nous avons déjà à disposition, une		*/
/*            fonction qui décompose cette syntaxe en 2 parties distinctes:	*/
/*            -> nom de source de lecture qq en soit le type.				*/
/*			  -> nom du champ ou colonne selon le cas.						*/
/* Remarque2: Convention: le présent algorithme prend en  charge 'NCalc'	*/
/*            variables calculées et supplémentaires en fin de pseudo-		*/
/*            structure. C'est pourquoi, on distingue le nombre de champs	*/
/*            'nchps', ou nombre de champs "étendu" aux champs additionnels */
/*            servant aux calculs d'AGREGATS (sum, mean, max, min, ...) qui */
/*            est suppérieur de 'NCalc' au nombre de champs "structurels" au*/
/*            sens strict, à savoir qui proviennent tous d'un champs pysique*/
/*            de la base, d'un fichier et de tout autre type de source.     */
/*            MAIS ! il faut savoir qu'ensuite, pour "adresser" cette "bind"*/
/*            cumulée ou bien sommé, dans une requête d'écriture quelle		*/
/*            qu'elle soit (et même une source de lecture), il faut utiliser*/
/*            la syntaxe suivante:											*/
/*            - 'lectname#T00colonne':	référence la variable calculée qui	*/
/*              était nommée suimplement 'lectname#colonne'.				*/
/*            La raison en est simple: comme on a tout à fait le droit de	*/
/*            vouloir calculer en même temps le nombre de valeurs distinctes*/
/*            de 'colonne', ainsi que son total ..., on est susceptibles de */
/*            créer 2 viariables additionlle qui partent du même nom de		*/
/*            colonne, d'où 'lectname#SUMcolonne et 'lectname#Countcolonne' */
/*            comme pour l'instat, on a pas d'automatisme pour clacules les */
/*            les expressions, ono gère un compteur incrémental qui permet  */
/*            d'être sûrs de l'unicité les nom des TOTAUX.					*/
/*            Le chiffre 'XX' entre le nom de la source et le # qui sépare	*/
/*            ensuite, dépend simplement de l'ordre d'entreé des paramêtres */
/*            et par de '00' pour aller en croissant.						*/
/*																			*/
/* L'étape suivante serait de Coder la fonction de la façon suivante:		*/
/* - l, Nevnt, MaskRupt, EvnRupt, NRupt, NCalc ne changent pas. Ce qui va	*/
/*   changer, c'est l'expression d'entrée de la définition de la rupture	*/
/*   à savoir la liste des chaaînes, expressions localisant la vriable: il	*/
/*   faut aussi que l'expression désigne "son calcul".						*/
/*   Pour ques les parties "basiques" des calculs que peut faire une rupture*/
/*   soient automatisés, il suffit de gérer des CallBacks standards selon le*/
/*   type de clacul. Dans un 1er temps, on se limitera à SUM() ou bien		*/
/*   encore COUNT(). La syntaxe serait alors 'SUM(lectname#colonne)', ou	*/
/*   encore, 'COUNT(lectname#colonne)' etc ...								*/
/*																			*/
/* Par ailleurs, un autre avantage de cette méthode est qu'elle n'oblige pas*/
/* à maintenir un n° pour un même nom de colonne sous prétexte qu'il peut	*/
/* être cité dans une autre opération de TOTAL. Il restera néamoins un cas	*/
/* où l'ajout d'un n° s'avérera indispensable: c'est si on a absoluement	*/
/* besoin de sélectionner la même opération sur la même clonne: SUM(colonne)*/
/* et SUM(colonne), et ceci dans la même structure d'écriture: soit il daut	*/
/* être un peu "bizarre" sur les bords, soit après tout, on a cas dans ce	*/
/* cas extraire 2 fois le même  champ lors de la lecture. Enfin pour		*/
/* l'instant cela génèrera plutôt une erreur (après màj de la présente).	*/
/*																			*/
/* Mis à niveau de tout cela: voire fonction suivante: "UtiLectInitRupt3"	*/
/*																			*/
/*   Attention: si l'on mélange des champs en provenance de plusieurs		*/
/*   sources de lecture différentes, cela ne pose pas de problème à partir	*/
/*   du momment où, ces structures gèrent des champs SDat|], car dans le	*/
/*   contraire, un prolème d'adressage se pose alors.						*/
/****************************************************************************/
DLLSO	int UtiLectInitRupt2(
			UTI_LECT	*l,			/* Lecture		*/
			short		Nevnt,		/* Nb EvntRupt	*/
			MASK		*MaskRupt,	/* Déclencheur	*/
			UTI_FCTRUPT	*EvnRupt,	/* Déclenchées	*/
			short		NRupt,		/* Nb Chps Rupt	*/
			short		NCalc, ...)	/* NbCalc		*/
{
	int			i, j, neS, e;
	char		*rptni, *rcalni;
	UTI_TYPI	*tbin;
	va_list		Marker;
	char		*pc, LectName[30];
	int			LngLname;
	DSO_xGen	*pGen = l->pGen;
	UTI_LECT	*lsrc;
	int			Nchp;
	
	if (l->refsync){
		/* Si il y a une référence de synchro, le nombre de lignes			*/
		/* précédentes à sauver est le nombre d'évènements de synchro:		*/
		neS = l->refsync->NEvts;
	}else{
		/* Sinon le nombre de lignes précédentes à sauvegarder est de 1:	*/
		neS = 1;
	}
	/* Allocation du tableau de "pseudo-structures lignes précédentes:		*/
	if (l->SDat){
		/* Si on a déjà l->SDat, c'est probablement que l'on a une synchro	*/
		/* déjà définie qui a alloué ce SDat pour contrôle de tri.			*/
		/* Si SDat a déjà été alloué par l'initialisation d'une synchro		*/
		/* On libère tout, car la rupture va allouer non seulement SDat pour*/
		/* les champs "normaux", mais en plus pour les champs calculés.		*/
		for (e = 0; e < neS; e++){
			if (l->SDat[e]){
				for (i = 0; i < l->NfmtI; i++){
					if (l->SDat[e][i]) free(l->SDat[e][i]);
				}
				free(l->SDat[e]);
			}
		}
		free (l->SDat);
	}
	l->SDat		=	(void ***)calloc(neS, sizeof(void **));
	l->NRupt	=	NRupt;
	/* Allocation du tableau des positions des champs de rupture:			*/
	l->OrdeRupt	=	(int *)malloc(NRupt*sizeof(int));
	/* Marquage du début de la liste variable des arguments:				*/
	va_start (Marker, NCalc);
	i	=	0;
	while (i < NRupt){
		/* Il faut alors tenter de lire un nom de champ de rupture			*/
		rptni	=	va_arg(Marker, char *);
		if (rptni){
			/* Rechercher la position de rptni dans la structure			*/
			for (j = 0; j < l->NfmtI; j++){
				if (!stricmp(rptni, l->FmtI[j].Name)) break;
			}
			/* si non trouvé j=l->NfmtI =>Erreur:							*/
			if (j == l->NfmtI){
				DSO_Erreur(
					pGen,
					"File:%s Line:%d: champ de rupture:%s inexistant\n",
					__FILE__,
					__LINE__,
					rptni
				);
				return KO;
			}else{
				/* Stockage de l'indice du champ de rupture dans le tableau	*/
				/* dédié à cet effet.										*/
				l->OrdeRupt[i]	=	j;
			}
			/* Passer au champ de rupture suivant:							*/
			i++;
		}else{
			DSO_Erreur(
				pGen,
				"File:%s Line:%d: champ de rupture=NULL\n",
				__FILE__,
				__LINE__
			);
			return KO;
		}
	}
	/* Une fois identifiées tous les champs de rupture, on essaie de créer	*/
	/* les champs pour porter les résultats des calculs:					*/
	/* Les noms passés en paramètres seront non pas les nom des variables   */
	/* contenant le résultat du calcul elles-mêmes (somme ou comptage), mais*/
	/* un "codage" représentant la variable "source" à partir de laquelle on*/
	/* doit effectuer le calcul. Cela présente l'avantage de permettre de   */
	/* récupérer le bon type de donnée pour la variable "calculée".			*/
	/* On opte pour le même "codage" que pour le référencement des BindsVars*/
	/* d'écriture: "ReqName1#nbrtival".										*/
	/* Cependant, il nous faut générer un nom pour cette variable calculée. */
	/* Deux options se proposent alors:										*/
	/* - Soit on rajoute un autre paramètre à chaque fois après le nom de la*/
	/*   variable source.													*/
	/* - Soit on génère un nom automatiquement à partir de la variable		*/
	/*   source, ce qui évite de passer une liste de couples de nom et		*/
	/*   permet de ne passer que le nom de chacune des sources.				*/
	/* C'est pour l'instant cette 2nde solution qui est adoptée.			*/
	/* Par exemple, si la variable source du calcul est nbrtival, le nom    */
	/* passé en paramètre sera ReqName1#nbrtival, et le nom généré sera:    */
	/* TOTnbrtival. On avisera par la suite si c'est la meilleure solution  */
	/* ou non.																*/
	i	=	0;
	/* Tout d'abord, il nous faut réallouer un tableau de la taille			*/
	/* suffisante pour ajouter les NCalc variables supplémentaires calculées*/
	/* associées à la structure:											*/
	tbin	=	(UTI_TYPI *)calloc(l->NfmtI + NCalc, sizeof(UTI_TYPI));
	/* Copier le tableau existant dans le nouveau tableau aggrandi:			*/
	memcpy(tbin, l->FmtI, l->NfmtI*sizeof(UTI_TYPI));
	/* Libérer l'ancien tableau qui ne sert plus:							*/
	free(l->FmtI);
	/* Faire pointer le tableau de la structure sur notre nouveau tableau:  */
	l->FmtI	=	tbin;
	/* Adapter le nombre total de champs pour tenir compte à la fois des    */
	/* variables qui proviennent de la source de lecture (requète ou fichier*/
	/* ) ainsi que des variables supplémentaires allant des indices NfmtI à */
	/* Nchp, qui sont des variables calculées par le programme que ce soit  */
	/* dans le cadre des ruptures, des synchronisations, ou même au cour des*/
	/* lectures "simples" (dans ce cas ce sont de simples règles de gestion */
	/* qui génère un champ en fonction d'un ou de plusieurs autres champs.  */
	Nchp = l->NfmtI + NCalc;
	/* On tente de récupérer les NCalc arguments variables passés en		*/
	/* paramètres à la fonction:											*/
	while (i < NCalc){
		/* Il faut alors tenter de lire un nom de champ de rupture			*/
		/* Après décomposition du nom de la variable source qui doit		*/
		/* sommée (SUM()) ou comptée (COUNT(*)), on pourra créer le			*/
		/* champ de stockage du résultat du calcul.							*/
		/* Comme pour les "PlaceHolders" de BindsVariables d'écriture,		*/
		/* et comme plusieurs sources peuvent avoir des champs de même		*/
		/* nom: afin de trouver le bon champ, on doit passer comme nom		*/
		/* variable "source", une chaîne dont la syntaxe est la suivante	*/
		/* NomSourceLecture#NomChamp.										*/
		/* Par exemple, pour SUMmer la variable "nbrtival" de la			*/
		/* structure de lecture nommée "ReqName1" (que ce soit une			*/
		/* requête SGBD ou un fichier d'entrée), on codera le nom:			*/
		/* "ReqName1#nbrtival".												*/
		/* Récupération du nom composé sous frome de char* qui doit être	*/
		/* non NULL.														*/
		rcalni = va_arg(Marker, char *);
		if (rcalni){
			/* Recherche du séparateur #: si celui-ci n'est pas présent     */
			/* le champ "source" est supposé provenir de la structure       */
			/* courante de rupture elle-même (pointeur l).					*/
			pc = strchr(rcalni, '#');
			if (pc){
				/* Il existe un préfixe de Lecture:							*/
				LngLname = pc - rcalni;
				/* Extraction du nom de préfixe:							*/
				strncpy(LectName, rcalni, LngLname);
				LectName[LngLname] = '\0';
				/* Extraction du reste de la reférence variable:			*/
				pc++;
				/* On pointe après le # sur le véritable nom de champ		*/
			}else{
				/* Pas de # séparateur, donc le nom est simple:				*/
				pc = rcalni;
				strcpy(LectName, "");
			}
			/* Ensuite on génère le nom de la variable recevant le          */
			/* résultat du calcul, par convention TOTnomvar:				*/
			/* Allouer place pour nom du champ de Référence Variable:       */
			l->FmtI[l->NfmtI+i].Name = (char *)calloc(strlen(pc) + strlen("TOTxx") + 1, 1);
			/* Et copier le nom de la variable réceptrice:					*/
			/* Remarque: comme on peut avoir des totaux portant sur la      */
			/* même variable mais à des niveaux d'agregation différents,	*/
			/* on rajoute un n° de variable, pour qu'elles aient toutes		*/
			/* des noms différents.											*/
			strcpy(l->FmtI[l->NfmtI+i].Name, pc);
			/* Appel à la fonction de configuration de la UTI_TYPI:         */
			/* On la CAST en UTI_TYPO, car c'est ce type de donnée qui      */
			/* est requis. Cependant, comme les 2 structures on les         */
			/* mêmes champ, la fonction se comporte de la même façon que	*/
			/* l'on passe une variable d'un type ou de l'autre.				*/
			if (ConfigBindVar(
					pGen,
					(UTI_TYPO *)(&l->FmtI[l->NfmtI+i]),
					LectName) == KO) return KO;

			sprintf(l->FmtI[l->NfmtI+i].Name, "TOT%0.2d%s", i, pc);
			i++;
		}else{
			DSO_Erreur(
				pGen,
				"File:%s Line:%d: champ de calcul=NULL\n",
				__FILE__,
				__LINE__
			);
			return KO;
		}
	}
	va_end(Marker);
	
	/* Allocation du tableau de Masques déclencheurs d'évènements:			*/
	l->MaskRupt = (MASK *)calloc(Nevnt, sizeof(MASK));
	for(i = 0; i < Nevnt; i++){
		/* Copie des masques:												*/
		memcpy(l->MaskRupt[i], MaskRupt[i], sizeof(MASK));
	}
	/* Allocation tableau de pointeurs sur les fonctions de "réaction":		*/
	l->EvnRupt = (UTI_FCTRUPT *)calloc(Nevnt, sizeof(UTI_FCTRUPT));
	/* Copie des adresses des fonctions:									*/
	memcpy(l->EvnRupt, EvnRupt, Nevnt*sizeof(UTI_FCTRUPT));
	l->Nevnt = Nevnt;
	/* Initialiser pointeurs des pseudo-strucutres dans tableau des linges  */
	/* de sauvegarde du précédent évènèment vérifié correspondant:			*/
	for (e = 0; e < neS; e ++){
		/* On alloue la pseudo-structure elle-même:							*/
		l->SDat[e] = (void **)calloc(Nchp, sizeof(void *));
		/* On initialise à NULL les champs de la structure temporaire:		*/
		for (i = 0; i < Nchp; i++){
			if (i < l->NfmtI){
				/* Ce champ sera renseigné par la lecture:					*/
				l->SDat[e][i] = NULL;
			}else{
				/* Le champ doit être alloué et iniitialisé à zéro:			*/
				/* Pour cela, on alloue de la mémoire:						*/
				l->SDat[e][i] = calloc(1, l->FmtI[i].Lng);
				/* Par défaut on copie les octets de la donnée source, si	*/
				/* celle-ci n'est pas à NULL:								*/
				lsrc = pGen->TbLect[l->FmtI[i].poslect];
				if (lsrc->Data[lsrc->Curline][l->FmtI[i].posI]){
					/* Une donnée est présente dans la source.				*/
					/* Rem: en général, ce pointeur sera très souvent à NULL*/
					/* car la source lsrc n'a pas déjà été lue. Cependant   */
					/* dans des cas particuliers, si la source lsrc a déjà  */
					/* été lue lorsque l'on crée la Rupture, on peut alors  */
					/* avoir des données. A tout hasard, on récupère tout de*/
					/* même les infos du champ source si toutefois il y en a*/
					memcpy(
						l->SDat[e][i],
						lsrc->Data[lsrc->Curline][l->FmtI[i].posI],
						l->FmtI[i].Lng
					);
				}
				/* S'il s'agit de numériques, contrairement aux autres types*/
				/* ,que la source soit NULLE ou pas, on doit initialiser la	*/
				/* variable à zéro, afin de préparer les opérations de cumul*/
				/* De même, si le pointeur source est NULL, même si la		*/
				/* variable calculée est une chaîne, on effectue une RàZ.	*/
				if (
					(l->FmtI[i].Type == ORA_FLO) ||
					(l->FmtI[i].Type == ORA_INT) ||
					(!lsrc->Data[lsrc->Curline][l->FmtI[i].posI])){
					/* RàZ la variable: le memset, remet à 0.0 les doubles, */
					/* à 0 les long et à "" les chaînes.					*/
					/* Rem: à priori, les chaînes de caractères n'ont que   */
					/* peut de chance d'intervenir en temps que var calculée*/
					/* si ce n'est dans certain cas pour effectuer un		*/
					/* opérateur DISTINCT(champ).							*/
					memset(l->SDat[e][i], 0, l->FmtI[i].Lng);
				}
			}
		}
	}
	l->Nchp =       Nchp;
	/* Initialisation des masques indicateurs de rupture et déclencheurs des*/
	/* réactions:															*/
	for (i = 0; i < NRupt; i++){
		/* Par defaut tous les champs de rupture sont en rupture:			*/
		l->TbRupt[i] = RUPTON;
	}
	/* Normalement, à ce stade, tout est prèt pour le déclenchement des		*/
	/* lectures, qui appeleront automatiquement les CallBacks de réaction.  */
	/* Les champs "récepteurs" des calculs sont alloués et initialisés,		*/
	/* le tableau des masques et des fonction est initialisé, ainsi que le  */
	/* tableau des indices de position permettant d'accéder aux champs de   */
	/* ruptures et au module de déterminer automatiquement lorsqu'il y a ou */
	/* non rupture et enfin d'appeler le CallBack "ad-hoc" de façon			*/
	/* automatique. La seule tâche qui n'est pas encore automatisée et qui  */
	/* ne pourra peut être pas l'être (cela reste à étudier), est le code   */
	/* des fonctions de réactions ou CallBacks dans lesquelles il faut		*/
	/* écrire le code de cumul, de comptage, ou de distinct.				*/
	/* En tout état de cause, l'automatisation des CallBacks, nécessiterait */
	/* de passer en paramètre à la présente fonction, outre les paramètres  */
	/* actuels, la description du type de calcul à effectuer pour chaque    */
	/* champ calculé: "SUM", "COUNT", "DISTINCT", ... et pourquoi pas,		*/
	/* MOY (moyenne), VAR (variance) ...									*/
	/* Cependant, cette automatisation serait certainement très complexe et */
	/* nécessiterait de générer automatiquement les tableaux des masques    */
	/* déclencheurs, celui des pointeurs de CallBacks...					*/
	/* De plus, il faudrait gérer la hierarchisation des cumuls dans les cas*/
	/* où l'on gère plusieurs niveaux de SUM en même temps. Or, on sait que */
	/* dans de tels cas, la rupture du niveau le + agrégé, est également une*/
	/* rupture du niveau du dessus (un peu - agrégé). Il faudrait donc		*/
	/* gérer les hierarchies d'agrégation (nous verrons + tard), mais par	*/
	/* exemple, nous pourrions avoir la syntaxe 'SUM(0, mntbours)' qui		*/
	/* singifierait somme des 'mntbours' au niveau de rupture le + fin, puis*/
	/* 'SUM(1,mntbours)', qui serait la somme prenant en compte les ruptures*/
	/* des colonnes de niveau 2 et > etc...									*/
	/* Par contre, cela "recomplexifie" en retours, à nouveau le nom des	*/
	/* binds à utiliser dans les requêtes qui devraient intégrer le degré	*/
	/* dans le nom de la bind, afin d'en assurer l'unicité.					*/
	/* exemple: 'SUM0valbours', 'SUM1valbours' etc..						*/
	/* pour simplifier, on pourrait même, ce qui est souhaitable, coder les */
	/* ruptures de niveau zéro en omettant l'indice: 'SUMvalbours', à la	*/
	/* place de 'SUM0valbours'.												*/
	return OK;
}
/****************************************************************************/
/* 80) ComputeRupt().														*/
/* Mise à jour des ruptures:												*/
/****************************************************************************/
int ComputeRupt(UTI_LECT    *l, short evnS)
{
	long	r, e, nok;
	char	*p, *c;
	long	*vlngc, *vlngp;
	double	*vdblc, *vdblp;
	short	ruptor;
	
	/* Si on a pas initialisé de rupture on sort: ce n'est pas une erreur   */
	/* mais on ne continue pas:												*/
	if ((!l->SDat) || (!l->SDat[evnS])) return OK;
	/* Mise à jour de l'état des flags en comparant l'ancienne et la		*/
	/* nouvelle structure, pour chaque champ composant la rupture:			*/
	for (r = 0; r < l->NRupt; r++){
		/* Pour chaque champ, sauvegardé de rupture, comparer ancien/nouveau*/
		p	=	l->SDat[evnS][l->OrdeRupt[r]];
		c	=	l->Data[l->Curline][l->OrdeRupt[r]];
		if (l->status == FIN){
			/* Si on est en fin de source, on force à ON pour déclencher    */
			/* la dernière rupture:											*/
			if (p || c){
				l->TbRupt[r]	=	RUPTON;
			}else{
				l->TbRupt[r]	=	RUPTOF;
			}
		}else if (p && c){
			/* Si la ligne courrante doit être filtrée, on ne calcule aucune*/
			/* rupture, pour ne pas additionner des valeurs ou RàZ montants */
			if (TestLINE(l, evnS) == NO) return OK;
			/* On ne peut comparer les 2 que s'il sont non NULL:			*/
			/* Et on fait une comparaison typée pour gérer tous les cas:    */
			switch(l->FmtI[l->OrdeRupt[r]].Type){
				case ORA_INT:
					vlngc	=	(long*)c;
					vlngp	=	(long*)p;
					if ((*vlngc) != (*vlngp)){
						l->TbRupt[r]	=	RUPTON;
					}else{
						l->TbRupt[r]    =       RUPTOF;
					}
					break;
				case ORA_FLO:
					vdblc	=	(double*)c;
					vdblp	=	(double*)p;
					if ((*vdblc) != (*vdblp)){
						l->TbRupt[r]	=	RUPTON;
					}else{
						l->TbRupt[r]	=	RUPTOF;
					}
					break;
				case ORA_STR:
					if (strcmp(p, c)){
						l->TbRupt[r]	=	RUPTON;
					}else{
						l->TbRupt[r]	=	RUPTOF;
					}
					break;
				default:
					break;
			}
		}else if (p || c){
			/* Pas de précédent ou pas de courant:							*/
			/* Dans les 2 cas que ce soit précédant ou le courant, cela peut*/
			/* être du au fait que la colonne ORACLE est NULLE.				*/
			/* Pour ligne courrante c'est même forcément le cas, càd que si	*/
			/* l'élément courant est NULL <=> colonne ORACLE a renvoyé NULL	*/
			/* Dans le cas ou le précédent est NULL, on a deux possibilités:*/
			/* Soit elle est NULLE car la structure SDat n'a jamais été		*/
			/* initialisée, auquel cas il n'y a pas de rupture, car on ne	*/
			/* commence jamais par une rupture.								*/
			/* Soit structure SDat a déjà été initialisée, et alors c'est la*/
			/* colonne ORACLE précédente qui était NULLE: auquel cas, si	*/
			/* élément courant est NON NULL, on considère qu'il y a rupture.*/
			/* C'est le tableau d'indicateurs LastSD[] qui nous indique si	*/
			/* structure SDat est sensée avoir déjà été remplie ou non:		*/
			if (l->LastSD[evnS]) {
				/* Soit on a élément courant et structure précédente,mais	*/
				/* pointeur précédent est NULL => rupture.					*/
				/* Soit on a un élément prec et pas de structure cour, mais	*/
				/* pointeur courrant est NULL => rupture.					*/
				l->TbRupt[r]    =       RUPTON;
			}else{
				/* On a pas de structure précédente=> pas de rupture.		*/
				/* Ou bien, on a structure précédente, mais pas de pointeur */
				/* courant, auquel cas, si les 2 pointeurs sont différents	*/
				/* (donc p!=NULL), on aurait rupture. MAIS en fait, comme	*/
				/* NULL va arriver avant toutes les autres valeurs dans		*/
				/* l'ordre et que les champs de ruptures sont ordonnés, il	*/
				/* ne se peut pas que l'on ait p=NULL et c!=NULL:			*/
				/* donc rupture=OFF											*/
				l->TbRupt[r]    =       RUPTOF;
			}
		}else{
			/* ni p ni c: cela veut dire qu'on est à la fois à la FIN et en	*/
			/* même temps que certainement la ligne précédente a été filtrée*/
			/* Aucun appel de rupture ne doit être fait:					*/
			l->TbRupt[r]    =       RUPTOF;
		}
	}
	/* A la fin on a un tableau avec que des RUPTOF si rien n'a bougé, et	*/
	/* au - un RUPTON si qq chose a bougé.									*/
	/* pour chaque évènement de rupture, on verifie si le masque est vérifié*/
	/* le code spécifique RUPTOR, codé dans le masque déclencheur, fait que	*/
	/* si l'un au - des champs a le bon masque, l'action est déclenchée.	*/
	for (e = 0; e < l->Nevnt; e++){
		nok		=	0;
		ruptor	=	0;
		for (r = 0; r < l->NRupt; r++){
			if ((l->MaskRupt[e][r] == l->TbRupt[r]) || (l->MaskRupt[e][r] == RUPTQQ)){
				nok++;
			}else if ((l->MaskRupt[e][r] == RUPTOR) && (l->TbRupt[r] == RUPTON)){
				nok		=	l->NRupt;
				ruptor	=	1;
				break;
			}
		}
		if (nok == l->NRupt){
			/* Déclencher l'évènement de rupture, codé à l'initialisation:  */
			/* On permet de ne pas avoir de CallBack de rupture:			*/
			/* Dans ce cas la fonction l->EvnRupt[e] est à NULL ce n'est pas*/
			/* une erreur.													*/
			if ((l->EvnRupt[e]) && ((*(l->EvnRupt[e]))(l, evnS) == KO)) return KO;
			/* On ne sort pas de la boucle sauf si on a codé un ruptor:     */
			/* Ainsi on continue à tester les évènements suivants qui       */
			/* dans ce cas doivent être complémentaires les uns des         */
			/* autres.														*/
			/*if (ruptor) break;       signifie qu'on est passé par ruptor  */
		}
	}
	return  OK;
}
/****************************************************************************/
/* 81) GenLectName().														*/
/* Cette fonction simple, génère un nom unique de requête à l'aide du		*/
/* préfixe passé en paramêtre, ainsi que du nombre de structures de lecture	*/
/* écriture ouvertes à ce moment. Cela permet de s'assurer que toutes les	*/
/* requêtes ont bien un nom unique et que les fonctions d'accès à l'adresse	*/
/* de la structure de lecture pas le nom fonctionnera dans tous les cas.	*/
/****************************************************************************/
char *GenLectName(DSO_xGen *pGen, char *prefix)
{
	sprintf(prefix, "%s%0.2ld", prefix, pGen->nlect);
	return prefix;
}
/****************************************************************************/
/* 82) UtiExeRequ().														*/
/* Exécution directe d'une requète autre que SELECT.						*/
/* Cette fonction permet aussi bien d'exécuter des DDL statements que des	*/
/* DML statements.															*/
/****************************************************************************/
DLLSO	int UtiExeRequ(DSO_xGen *pGen, char *user, char *password, char *base, char *dynstmt)
{
	UTI_LECT	*l1;
	int			Retour;
	char		Id[RQNAM];
	
	strcpy(Id, "UtiCreateRequ");
	Retour = UtiCreateRequ(
				user, password, base,
				&l1, pGen,
				dynstmt,
				GenLectName(pGen, Id), 1
			);
	if (Retour != OK) return KO;
	/* Copie des bind vars sil il y en a:   */
	CopyDatToBind(l1, -1);
	/* Il y a 1 seule ligne dans le buffer du curseur d'exécution des		*/
	/* requètes simples. Par contre, on l'initialise ici car lors de		*/
	/* CopyDatToBind, on va écrire en position Nbuf qui doit être 0 pour la */
	/* 1ère ligne:															*/
	l1->Nbuf	=	1;
	/* Exécution qui provoque l'écriture, ou bien l'update...				*/
	Retour = LectWriteLine(l1->pGen->Curs[l1->cnx]);
	if (Retour == OK){
		DSO_Trace(pGen, 2,"Exécution ok\n");
	}
	if (Retour == KO){
		DSO_Erreur(pGen, "Erreur exécution requête:%s\n", dynstmt); 
	}
	UtiLectDelete(l1);
	return Retour;
}
/****************************************************************************/
/* 84) UtiGenStruct().														*/
/* Génération d'un fichier HEADER à l'aide d'une requète.					*/
/* - On génère un fichier HEADER de nom filename ouvert en mode Append (a+)	*/
/* - Dans ce fichier, on gnénère un typedef struct avec la structure		*/
/*   correspondante au SELECT (dynstmt et StrName)							*/
/* - Si FmtI est vrai, on génère en plus les structures formats nécessaires	*/
/*   pour la lecture des fichiers.											*/
/* Retour: OK si ok et KO sinon.											*/
/****************************************************************************/
DLLSO	int UtiGenStruct(
			DSO_xGen	*pGen,
			char		*user, char *password, char *base, char *dynstmt,
			char		*StrName,
			char		*filename,
			short		fmti)
{
	UTI_LECT	*l;
	FILE		*f;
	int			Retour, i, nfmt;
	char		ChpName[50];
	
	f	=	(FILE *)fopen(filename, "a+");
	if (!f) return KO;
	/* On crée une structure d'exécution de requète, qui permettra en outre */
	/* d'analyser la select list:											*/
	Retour =
		UtiLectCreateFAuto(
				user, password, base,
                &l, pGen,
                dynstmt,
                "Requete"
		);
	/* On effectue aucune lecture, écriture ou bien exécution, mais on se   */
	/* contente de récupérer la définition des select_list pour la mettre   */
	/* dans le fichier de sortie:											*/
	nfmt	=	l->NfmtI;
	if (nfmt >= 1){
		fprintf(f, "\n/****************************************************************************/\n");
		fprintf(f, "/*************** Fichier Header Structures de lecture ***********************/\n");
		fprintf(f, "/****************************************************************************/\n");
		fprintf(f, "\n\n");
		fprintf(f, "typedef struct T%s{\n", StrName);
		
		for (i = 0; i < nfmt; i++){
			strcpy(ChpName, l->FmtI[i].Name);
			Lower(ChpName);

			switch (l->FmtI[i].Type){
				case    ORA_STR:
					fprintf(f, "\t\tchar\t*%s;\t/*\tC(%d)\t*/\n",   ChpName, l->FmtI[i].Lng);
					break;
				case    ORA_INT:
					fprintf(f, "\t\tlong\t*%s;\t/*\tN(%d)\t*/\n",   ChpName, l->FmtI[i].Lng);
					break;
				case    ORA_FLO:
					fprintf(f, "\t\tdouble\t*%s;\t/*\tF(%d)\t*/\n", ChpName, l->FmtI[i].Lng);
					break;
				default:
					/* Voir si on doit envisager d'autres type (a priori pas)	*/
					fprintf(f, "\t\tunknown\t*%s;\n", l->FmtI[i].Name);
					break;
			}
		}
		fprintf(f, "\n} %s;\n\n\n", StrName);
		fprintf(f, "\nUTI_TYPI\tFmtI1[NBFMTI1]=\n{\n");
		/* Seconde partie: description des formats FmtI si fichier:                                     */
		for (i = 0; i < nfmt; i++){
			strcpy(ChpName, l->FmtI[i].Name);
			Lower(ChpName);
			switch (l->FmtI[i].Type){
				case    ORA_STR:
					fprintf(f, "\t{0,\t0,\tORA_STR,\t%d,\tNULL,\t\"|\",\t\"%s\",\t0}", l->FmtI[i].Lng, ChpName);
					break;
				case    ORA_INT:
					fprintf(f, "\t{0,\t0,\tORA_INT,\t%d,\tNULL,\t\"|\",\t\"%s\",\t0}", l->FmtI[i].Lng, ChpName);
					break;
				case    ORA_FLO:
					fprintf(f, "\t{0,\t0,\tORA_FLO,\t%d,\tNULL,\t\"|\",\t\"%s\",\t0}", l->FmtI[i].Lng, ChpName);
					break;
				default:
					/* Voir si on doit envisager d'autres type, mais a priori pas.  */
					break;
			}
			if (i < nfmt - 1) fprintf(f, ",\n");else{
				fprintf(f, "\n};\n\n");
			}
		}
	}
	UtiLectDelete(l);
	fclose(f);
	return Retour;
}
/****************************************************************************/
/* 85) SpoolBAD().															*/
/* Ecrit les ERREURS dans le fichier BAD.									*/
/* Commence à l'indice first et écrit nb lignes. Si nb=0 on vide tout le	*/
/* buffer.																	*/
/* Remarque: on ne peut écrire que les champs qui sont destinés à être		*/
/* chargés par le LOADER dans la base et non tous les champs du fichier		*/
/* d'entrée (et d'ailleurs ce ne serait pas utile). Cela provient en effet	*/
/* du fait de la désynchronisation qui existe entre le buffer de lecture et	*/
/* d'écriture. Il peut y avoir en effet un buffer d'écriture de 1000 lignes	*/
/* alors que le buffer de lecture est de 1 ligne pour les fichiers.			*/
/* On écrit donc que les champs déstinés à la BASE et rejettés. Par contre	*/
/* On écrit ces champs avec le format initial, c'est à dire sur la longueur	*/
/* et avec les éventuels séparateurs de la source de lecture.				*/
/* Les champs cnrrespondront donc aux clauses WHEN(...) du fichier CTL dans	*/
/* l'ordre des colonnes destination.										*/
/****************************************************************************/
short SpoolBAD(SCur *pCur, int first, int nb)
{
	UTI_LECT	*l;
	UTI_TYPI	*fi;
	UTI_TYPO	*fo;
	UTI_LECT	*w	=	pCur->reflec;
	int i, j;
	SQLDA   *bind_dp	=	pCur->bind_dp;
	char    *datij;
	FILE    *bad;
	
	DSO_Erreur(
		w->pGen,
		"Erreur(%s) Curseur=%s;\n",
		w->ReqName,
		pCur->DynStmt
	);
	if (w->CTLLink){
		l	=	w->CTLLink;
		bad	=	(l->Bad) ? l->Bad : w->pGen->bad;
		if (nb == 0) nb = w->Nbuf - first;
		/* On est en train de SQLLoader:									*/
		for (i = first; i < first+nb; i++){
			for (j = 0; j < w->NfmtO; j++){
				fo		=	&w->FmtO[j];			/* fmt d'écriture		*/
				fi		=	&l->FmtI[fo->posO];		/* fmt de lecture		*/
				datij	=	bind_dp->V[j];
				
				switch (fi->Type){
					case ORA_INT:
						datij += i*(sizeof(long));
						fprintf(bad, "%0.*ld", fi->Lng,*((long *)datij));
						break;
					case ORA_STR:
						datij += i*(fo->Lng);
						fprintf(bad, "%*.*s", fi->Lng, fi->Lng, (char *)datij);
						break;
					case ORA_FLO:
						datij += i*(sizeof(double));
						fprintf(bad, "%0.*lf", fi->Lng, *((double *)datij));
						break;
					default:
						break;
				}
				if (fi->Sep){
					fprintf(bad, "%s", fi->Sep);
				}
			}
			fprintf(bad, "\n");
		}
	}
	return OK;
}
/****************************************************************************/
/* 89) StdConvChar().														*/
/* Conversion Standard d'une donnee lue sous forme de chaine par un FETCH ou*/
/* par lecture dans un FILE* dans un champ "chaine de caractere" de la		*/
/* structure receptrice.													*/
/****************************************************************************/
DLLSO	int StdConvChar(UTI_LECT *l, int chp, long j)
{
	char	**Dat	= (char **)l->Data[j];	/* Adresse du champ		*/
	char	*c, *pc	= Dat[chp];
	int		ln;

	/* Remarque: si la chaîne est vide, pour générer un NULL ORACLE			*/
	/* on initialise le champ à NULL.										*/
	/* De plus, le comportement par défaut est d'enlever les caractères ' '	*/
	/* en fin des chaînes, ce qui est le comportement le + logique. On peut	*/
	/* cependant en adopter une autre, en écrivant une autre règle.			*/
	Right_Trim(pc);
	ln = strlen(pc);
	if (ln){
		/* Allocation mémoire pour la chaine lue:							*/
		c = (char *)calloc(ln + 1, sizeof(char));
		/* Copie de la chaine:												*/
		strcpy(c, Dat[chp]);
		Dat[chp] = c;
	}else{
		Dat[chp] = NULL;
	}
	return OK;
}
/****************************************************************************/
/* 90) StdConvInt().														*/
/* Conversion Standard d'une donnee lue sous forme de chaine par un FETCH ou*/
/* par lecture dans un FILE* dans un champ "Entier" de la structure			*/
/* receptrice.																*/
/****************************************************************************/
DLLSO	int StdConvInt(UTI_LECT *l, int elt, long j)
{
	int		**Dat	= (int **)l->Data[j];    /* Adresse du champ	*/
	char	*pc		= (char *)Dat[elt];
	int		ln;
	/* Remarque: si la chaîne est vide, pour générer un NULL ORACLE			*/
	/* on initialise le champ à NULL.										*/
	All_Trim(pc);
	ln = strlen(pc);
	if (ln){
		/* Allocation mémoire pour l'entier:								*/
		int *i	= (int *)calloc(1, sizeof(int));
		*i		= atoi((char *)Dat[elt]);
		Dat[elt]= i;
	}else{
		Dat[elt] = NULL;
	}
	return OK;
}
/****************************************************************************/
/* 91) StdConvLong().														*/
/* Conversion Standard d'une donnee lue sous forme de chaine par un FETCH ou*/
/* par lecture dans un FILE* dans un champ "long" de la structure			*/
/* receptrice.																*/
/****************************************************************************/
DLLSO	int StdConvLong(UTI_LECT *l, int elt, long j)
{
	long	**Dat	= (long **)l->Data[j];   /* Adresse du champ	*/
	char	*pc		= (char *)Dat[elt];
	int		ln;
	/* Remarque: si la chaîne est vide, pour générer un NULL ORACLE			*/
	/* on initialise le champ à NULL.										*/
	All_Trim(pc);
	ln	=	strlen(pc);
	if (ln){
		/* Allocation mémoire pour l'entier:								*/
		long *lo	= (long *)calloc(1, sizeof(long));
		*lo			= atol((char *)Dat[elt]);
		/* Copie de l'entier:												*/
		Dat[elt]	= lo;
	}else{
		Dat[elt] = NULL;
	}
	return OK;
}
/****************************************************************************/
/* 92) StdConvDouble().														*/
/* Conversion Standard d'une donnee lue sous forme de chaine par un FETCH ou*/
/* par lecture dans un FILE* dans un champ "double" de la structure			*/
/* receptrice.																*/
/****************************************************************************/
DLLSO	int StdConvDouble(UTI_LECT *l, int elt, long j)
{
	double	**Dat	= (double **)l->Data[j]; /* Adresse du champ	*/
	char	*pc		= (char *)Dat[elt];
	int		ln;
	/* Remarque: si la chaîne est vide, pour générer un NULL ORACLE			*/
	/* on initialise le champ à NULL.										*/
	All_Trim(pc);
	ln	=	strlen(pc);
	if (ln){
		/* Allocation mémoire pour l'entier:								*/
		double	*d	=	(double *)calloc(1, sizeof(double));
		*d			=	atof((char *)Dat[elt]);
		/* Copie du double:													*/
		Dat[elt]	=	d;
	}else{
		Dat[elt] = NULL;
	}
	return OK;
}
/****************************************************************************/
/* 93) Div100ConvDouble().													*/
/* Conversion Standarde en Double avec en plus division par 100.0.			*/
/* Cette conversion est mise dans la librairie car elle est utilisée par	*/
/* beaucoup de programmes.													*/
/****************************************************************************/
DLLSO	int Div100ConvDouble(UTI_LECT *l, int elt, long j)
{
	double	**Dat	=	(double **)l->Data[j]; /* Adresse du champ	*/
	double	*pd;
	/* Appel de la fonction standarde de conversion en float double			*/
	StdConvDouble(l, elt, j);
	/* Il est important que cette affectation soit faite après StdConv..	*/
	pd      =       Dat[elt];
	if (pd){
		/* Division par 100: */
		(*pd) /= 100.0;
	}
	return OK;
}
/****************************************************************************/
/* 94) ConvDateRRRRMMDD().													*/
/* Contrôle d'une date qui parfois nous est passé avec mauvais format.		*/
/* afin de la transformer en une date correcte si cela est possible.		*/
/* Mais si on ne peut pas la rendre correcte, on la ressort alors en NULL.	*/
/* Cette conversion est mise dans la librairie car elle est utilisée par	*/
/* beaucoup de programmes.													*/
/* Quoi qu'il en soit, en sortie, on a une Date "légale" au sens ORACLE.	*/
/* Remarque: il existe tout de même une contrainte. Cette règle de gestion	*/
/* est conçue pour les dates dont le format est RRRRMMDD, d'oû son nom.		*/
/****************************************************************************/
DLLSO	short ConvDateRRRRMMDD(UTI_LECT *l, short elt, long j){
	char	**Dat	= (char **)l->Data[j];		/* Adresse du champ	*/
	char	*pc		= Dat[elt];
	char	an[5];		/* Année */
	char	mo[3];		/* Mois  */
	char	jo[3];		/* Jour  */
	/* Les dates sont récupérées sous forme de chaîne: appel de la fonction	*/
	/* standarde de conversion en chaîne, avant d'appliquer la règle gestion*/
	StdConvChar(l, elt, j);
	All_Trim(pc);
	if (strlen(pc)){
		/* Récupération des composantes élémentaires de la date:			*/
		strncpy(an, pc, 4);
		an[4] = '\0';
		strncpy(mo, pc+4, 2);
		mo[2] = '\0';
		strncpy(jo, pc+6, 2);
		jo[2] = '\0';
		/* Correction des incohérences:										*/
		if (atoi(jo) < 1){
			strcpy(jo, "01");
		}
		if ((atoi(mo) < 1) || (atoi(mo) > 12) || (atoi(mo) < 0)){
			strcpy(mo, "01");
		}
		/* Correction des incohérences (suite) selon les mois de l'année:	*/
		switch (atoi(mo)){
			case 1:
			case 3:
			case 5:
			case 7:
			case 8:
			case 10:
			case 12:
				if (atoi(jo) > 31){
					strcpy(jo, "31");
				}
				break;
			case 4:
			case 6:
			case 9:
			case 11:
				if (atoi(jo) > 30){
					strcpy(jo, "30");
				}
				break;
			case 2:
				if (atoi(jo) > 29){
					strcpy(jo, "28");
				}
				break;
			default:
				break;
		}
		if (atoi(an) == 0){
			free(Dat[elt]);
			Dat[elt] = NULL;
		}else{
			sprintf(Dat[elt], "%s%s%s", an, mo ,jo);
		}
	}else{
		/* On tentera alors si c'est possible d'insérer un NULL				*/
		/* dans la champ DATNAISS de la table CLIGUI.						*/
		free(Dat[elt]);
		Dat[elt] = NULL;
	}
	return OK;
}
/****************************************************************************/
/* 95) StdPrinChar().														*/
/* Règles de formattage en sortie, donc d'écriture.							*/
/* Ces méthodes ne sont pour l'instant pas utilisées, mais ce n'est pas		*/
/* pour autant qu'elles sont inutiles. Elles donnent en outre la méthode à	*/
/* employer pour standardiser les sorties.									*/
/****************************************************************************/
DLLSO	short StdPrinChar(UTI_LECT *l, FILE *ficout, short chp)
{
	short		Retour = OK;
	UTI_TYPO	*FmtO = l->FmtO;
	char		format[50];
	char		*Dat;
	char		*pc="";
	
	/* Chaine a ecrire:     */
	Dat = (char *)l->Data[l->Curline][chp];
	if (Dat == NULL) Dat=pc;

	if (!FmtO[chp].Leng){
		/* formatage par défaut:		*/
		sprintf(format, "%cs%s", '%', FmtO[chp].Sep);
	}else{
		/* Fabrication de la chaîne de formatage: %.2s |					*/
		sprintf(format, "%c.%ds%s", '%', FmtO[chp].Leng, FmtO[chp].Sep);
	}
	/* Ecriture dans le fichier de sortie:									*/

	fprintf(ficout, format, Dat);
	return Retour;
}
/****************************************************************************/
/* 96) StdPrinInt().														*/
/* Ecriture Standarde d'une donnee lue sous forme de chaine par un FETCH ou	*/
/* par lecture dans un FILE* dans un champ "Entier" de la structure			*/
/* receptrice vers un fichier.												*/
/****************************************************************************/
DLLSO	short StdPrinInt(UTI_LECT *l, FILE *ficout, short chp)
{
	short		Retour = OK;
	UTI_TYPO	*FmtO = l->FmtO;
	char		format[50];
	int			*Dat;
	
	/* Entier a ecrire:														*/
	Dat = (int *)l->Data[l->Curline][chp];

	if (!FmtO[chp].Leng){
		/* formatage par défaut:		*/
		sprintf(format, "%cd%s", '%', FmtO[chp].Sep);
	}else{
		/* Fabrication de la chaîne de formatage: %0.2d |						*/
		sprintf(format, "%c%d.%dd%s", '%', FmtO[chp].Leng, FmtO[chp].Prec, FmtO[chp].Sep);
	}
	/* Ecriture dans le fichier de sortie:									*/
	fprintf(ficout, format, *Dat);
	return Retour;
}
/****************************************************************************/
/* 97) StdPrinLong().														*/
/* Ecriture Standarde d'une donnée de type "Entier long" vers un fichier.	*/
/****************************************************************************/
DLLSO	short StdPrinLong(UTI_LECT *l, FILE *ficout, short chp)
{
	short		Retour = OK;
	UTI_TYPO	*FmtO = l->FmtO;
	char		format[50];
	long		*Dat;
	
	/* Entier a ecrire:														*/
	Dat = (long *)l->Data[l->Curline][chp];

	if (!FmtO[chp].Leng){
		/* formatage par défaut:		*/
		sprintf(format, "%cld%s", '%', FmtO[chp].Sep);
	}else{
		/* Fabrication de la chaîne de formatage: %0.2d |						*/
		sprintf(format, "%c%d.%dld%s", '%', FmtO[chp].Leng, FmtO[chp].Prec, FmtO[chp].Sep);
	}
	/* Ecriture dans le fichier de sortie:                          */
	fprintf(ficout, format, *Dat);
	return Retour;
}
/****************************************************************************/
/* 98) StdPrinDouble().														*/
/* Ecriture Standarde d'une donnée de type "Double" (NUMBER(n,p) ORACLE,	*/
/* vers un fichier.															*/
/****************************************************************************/
DLLSO	short StdPrinDouble(UTI_LECT *l, FILE *ficout, short chp)
{
	short		Retour = OK;
	UTI_TYPO	*FmtO = l->FmtO;
	char		format[50];
	double		*Dat;
	
	/* Double a ecrire:														*/
	Dat = (double *)l->Data[l->Curline][chp];

	if (!FmtO[chp].Leng){
		/* formatage par défaut:		*/
		sprintf(format, "%clf%s", '%', FmtO[chp].Sep);
	}else{
		/* Fabrication de la chaîne de formatage: %0.lf |						*/
		sprintf(format, "%c%d.%dlf%s", '%', FmtO[chp].Leng, FmtO[chp].Prec, FmtO[chp].Sep);
	}
	/* Ecriture dans le fichier de sortie:									*/
	fprintf(ficout, format, *Dat);
	return Retour;
}
/****************************************************************************/
/* 99) PadPrinChar().														*/
/* Ecriture d'une chaîne de caractère sous forme de taille fixe justifiée si*/
/* nécessaire.																*/
/****************************************************************************/
DLLSO	short PadPrinChar(UTI_LECT *l, FILE *ficout, short chp)
{
	short		Retour = OK;
	UTI_TYPO	*FmtO = l->FmtO;
	char		format[50];
	char		*Dat, *st="";
	
	/* Chaine a ecrire:														*/
	Dat = (char *)l->Data[l->Curline][chp];
	if (Dat == NULL) Dat=st;
	/* Fabrication de la chaîne de formatage: %.2s |						*/
	sprintf(format, "%c%d.%ds%s", '%', FmtO[chp].Prec, FmtO[chp].Leng, FmtO[chp].Sep);
	/* Ecriture dans le fichier de sortie:									*/
	fprintf(ficout, format, Dat);
	return Retour;
}
/****************************************************************************/
/* 100) PadPrinDouble().													*/
/* Ecriture d'un double sous forme de taille fixe justifiée si nécessaire.	*/
/****************************************************************************/
DLLSO	short PadPrinDouble(UTI_LECT *l, FILE *ficout, short elt)
{
	double  *pDonnees  = (double *)l->Data[l->Curline][elt];
	fprintf(ficout, "%015.2f%s", *pDonnees, l->FmtO[elt].Sep);
	return OK;
}
/****************************************************************************/
/* 101) FmtIDel().															*/
/* Libération de la structure FmtI.											*/
/* Attention: uniquement valable pour un FmtI sur le TAS.					*/
/****************************************************************************/
DLLSO	void FmtIDel(UTI_TYPI *fmt, int n)
{
	int	   i;	
	if (!fmt) return;
	/* Delete des structure, des champs en entrée							*/
	for (i = 0; i < n; i++){
		if (fmt[i].Name){
			free(fmt[i].Name);
			fmt[i].Name     =       NULL;
		}
		if (fmt[i].Sep){
			free(fmt[i].Sep);
			fmt[i].Sep      =       NULL;
		}
		if (fmt[i].SQLExpr){
			free(fmt[i].SQLExpr);
			fmt[i].SQLExpr  =       NULL;
		}
	}
	free (fmt);
}
/****************************************************************************/
/* 102) FmtIODel().															*/
/* Fonction de destruction des structures allouées sur le tas qu'elles		*/
/* soient des structures d'entrée (FmtI) ou de sortie (FmtO).				*/
/****************************************************************************/
void FmtIODel(UTI_LECT *t)
{
	int		i,	no= t->NfmtO;
	
	/* Delete des structure, des champs en entrée							*/
	FmtIDel(t->FmtI, t->NfmtI);
	t->FmtI = NULL;
	/* Libération des structure d'OUTPUT:                                   */
	/* Rem FmtO n'est jamais sur le TAS pour l'instant=>on ne libère pas	*/
	/* t->FmtO:																*/
	for (i = 0; i < no; i++){
		if (t->FmtO[i].Name){
			free(t->FmtO[i].Name);
			t->FmtO[i].Name =       NULL;
		}
		if (t->FmtO[i].Sep){
			free(t->FmtO[i].Sep);
			t->FmtO[i].Sep  =       NULL;
		}
	}
}
/****************************************************************************/
/* 103) DelTreeCond().														*/
/* Destruction d'un arbre d'évaluation syntaxique, utilisé dans l'évaluation*/
/* des filtres, et aussi dans les LOADERs.									*/
/****************************************************************************/
DLLSO	void DelTreeCond(struct wh *TreeCond)
{
	struct wh	*cur;
	/* Libération de l'ARBRE de Test pour les lignes de Loader:				*/
	cur = TreeCond;
	while (cur){
		if (cur->filg){
			cur = cur->filg;
		}else if (cur->fild){
			cur = cur->fild;
		}else{
			if (cur->pere){
				cur = cur->pere;
				/* Effacer le(s) fils:  */
				if (cur->filg){
					/* PosVar est le seul membre de struct wh à être callocé	*/
					/* donc à libérer en dehors de la structure elle-même. Car	*/
					/* en effet, cela peut être un tableau, pour les clés		*/
					/* composites dans le cadre de la recherche dans un AVL.	*/
					free(cur->filg->PosVar);
					free(cur->filg);
					cur->filg = NULL;
				}else
					if (cur->fild){
						/* PosVar est le seul membre de struct wh à être callocé*/
						/* donc à libérer en dehors de la structure elle-même.	*/
						/* en effet, cela peut être un tableau, pour les clés	*/
						/* composites dans le cadre de la recherche dans un AVL.*/
						free(cur->fild->PosVar);
						free(cur->fild);
						cur->fild = NULL;
						/* Le camp "Sep" des Structures When ne se libère pas	*/
						/* car ne possède pas de mémoire propre allouée:		*/
					}
			}else{
				free(cur->PosVar);
				free(cur);
				cur = NULL;
			}
		}
	}
}
/****************************************************************************/
/****************************************************************************/
DLLSO	int DeleteDSO(DSO_xGen * app)
{
	return OK;
}
/****************************************************************************/
/* 104) UtiLectDelete().													*/
/* Fonction de liberation de la structure de lecture:						*/
/* Celle desalouera chacun des pointeurs de champs de la					*/
/*   structure receptrice.													*/
/****************************************************************************/
DLLSO	int UtiLectDelete(UTI_LECT *t)
{
	int			k, nsdat, i, j, nfmt;
	DSO_xGen	*pGen;
	UTI_SYNC	*Sy;
	UTI_FILTER	*fi, *fj;
	
	DSO_Trace(t->pGen, 2,"Destruction objet de Communication:%s...\n", t->ReqName);
	pGen	=	t->pGen;
	Sy		=	t->refsync;
	/* En 1er, on regarde si on affaire à une liste mémoire qu'elle soit    */
	/* FETCH ou FICHIER, car la destruction des maillons ou cellules->data  */
	/* équivaut à UTI_LECT->Data[l->Curline], puisque après chaque ReadList */
	/* l->Data[l->Curline] est simplement positionné sur cellule->data.		*/
	/* Il ne s'agit donc pas de libérer 2 fois la même mémoire !			*/
	if (t->TypeLecture == LISTE){
		if (t->memlist){
			/* Détruire la liste:           */
			DeleteListe (t->memlist, &(t->Nchp));
			t->memlist = NULL;
			/* Si le pointeur avl est renseigné, effectuer la libération    */
			/* de l'index:													*/
			if (t->avl){
				/* Appel de la libération d'un arbre binaire de recherche	*/
				/* par parcours en profondeur.								*/
				FreeWalk(t->avl->root);
				free(t->avl);
				t->avl = NULL;
			}
			/* Dans le cas des listes, en dehors du void***, on a rien à    */
			/* libérer en dehors de la liste elle même.						*/
			free(t->Data);
			t->Data =       NULL;
		}
	}else if (t->TypeLecture == FETCH){
		if ((pGen->Curs[t->cnx]) && (t->NfmtO)){
			/* Si une structure est SGBD et d'écriture: vider buffer		*/
			UtiWrite(t, -1, FIN);
		}
	}
	/* Libération de tous les pointeurs ou sont stockées les données		*/
	/* individuelles des membres de la structure:							*/
	/* Puis on libère le tableau de bufferisation:							*/
	if ( t->TypeLecture == FICWR){
		nfmt	=	t->NfmtO;
	}else{
		nfmt	=	t->NfmtI;
	}
	if (t->Data){
		for (j = 0; j < t->Maxbuf; j++){
			/* On remplace t->Nchp par nFmtI car dans le cas des ruptures   */
			/* cela planterait en essayant de libérer les valeurs calculées */
			/* qui ne sont allouées que dans les SDat et pas dans les Data  */
			if (t->Data[j]){
				for (i = 0; i < nfmt; i++){
					if ((t->TypeLecture == FICHI) || ( t->TypeLecture == FICWR)){
						/* Dans le cas FETCH ORACLE, on libère pas ce pointeur	*/
						/* car c'est fait dans la désallocation du selectDP		*/
						if (t->Data[j][i]) free(t->Data[j][i]);
						t->Data[j][i] = NULL;
					}
					/* Pour Fetch, on ne libère pas Data, qui est fait lorsque	*/
					/* curseur et select_dp sont désalloué, mais libèrer SDat	*/
				}
				/* Dans tous les cas, on desalloue la pseudo-structure n° j		*/
				free(t->Data[j]);
				t->Data[j]      =       NULL;
			}
		}
		free(t->Data);
		t->Data =       NULL;
	}
	/* Calcul du nombre de "pseudo-structures de sauvegarde:				*/
	if (Sy) nsdat = Sy->NEvts; else nsdat = 1;
	/* Désallocation des "pseudo-structures" de sauvegarde:					*/
	if (t->SDat){
		for (k = 0; k < nsdat; k++){
			if (t->SDat[k]){
				for (i = 0; i < t->Nchp; i++){
					/* Libération des SDat[k][i] non NULLS.					*/
					if (t->SDat[k][i]){
						free(t->SDat[k][i]);
						t->SDat[k][i]   =       NULL;
					}
				}
				/* free (t->SDat[k]);										*/
				/* on mettra ce code plus tard si au lieu de faire pointer	*/
				/* les t->SDat[k] sur des structures de classe de stockage	*/
				/* "AUTO", on les alloue dynamiquement dans l'initialisation*/
				/* de la structure de rupture								*/

				/* Par contre, RàZ NULL obligé:								*/
				t->SDat[k] = NULL;
			}
		}
		free(t->SDat);
		t->SDat = NULL;
	}
	/* Ecrire le rapport sur le nombre de données lues:						*/
	RapportLecture(t);
	/* On ferme, libère et détruit le Curseur associé si ce n'a pas déjà été*/
	/* fait. rem: cela peut avoir déjà été fait si par exemple on a appelé  */
	/* FinApp. Mais il n'y a pas de problème, dans ce cas pointeur est NULL.*/
	if (t->TypeLecture == FETCH){
		if (t->pGen->Curs[t->cnx]){
			DeleteCursor(t->pGen, t->cnx);
		}
	}else {
		if ((t->Handle) && (t->Handle->hFichier)){
			fclose(t->Handle->hFichier);
			t->Handle->hFichier = NULL;
		}
	}
	/* Suppression de la strucutre de fichier:								*/
	if (t->Handle)  free(t->Handle);
	/* Libération des formats en entrée et sortie:							*/
	FmtIODel(t);
	/* Recherche de tous les filtres de niveaux ligne pour les détruire*/
	/* ainsi que dans les autres source utilisant même arbre syntaxique*/
	for (i = 0; i < t->nfilters; i++){
		fi = t->Filtres[i];
		if (fi){
			/* Destruction arbre syntaxique:								*/
			DelTreeCond(fi->Filtre);
			free(fi);
			/* Recherche des autres sources utilisant cet arbre:			*/
			for (j = 0; j < MAX_LECT; j++){
				if ((pGen->TbLect[j]) && (pGen->TbLect[j] != t)){
					/* recherche si l'arbre est dans ce tableau:			*/
					for (k = 0; k < pGen->TbLect[j]->nfilters; k++){
						fj = pGen->TbLect[j]->Filtres[k];
						if ((fj) && (fj == fi)){
							/* Le mettre a null evitera d'essayer de deleter*/
							/* une 2nde fois:								*/
							pGen->TbLect[j]->Filtres[k] = NULL;
						}
					}
				}
			}
			t->Filtres[i] = NULL;
		}
	}
	/* On marque l'emplacement comme "réutilisable"							*/
	pGen->TbLect[t->poslect] = NULL;
	pGen->nlect--;
	/* Libérer l'arbre des conditions de Loader si existe:					*/
	if (t->TreeCond){
		DelTreeCond(t->TreeCond);
		t->TreeCond = NULL;
	}
	DSO_Trace(pGen, 2,"Destruction Struc de Communication:%s ok...\n", t->ReqName);
	DSO_Trace(pGen, 2,"================================================================================================\n");
	/* Libérer les pointeurs alloués maintenant sur le TAS:					*/
	/* Ce qui libère au passage le pointeur global de la structure de       */
	/* lecture.																*/
	FreeLect(t);
	return OK;
}
/****************************************************************************/
/* Mise en forme d'une requête SQL pour plus de LISIBILITE dans les LOG/ERR	*/
/* A finaliser:																*/
/****************************************************************************/
DLLSO	char*	FormatteSQL(int tb, char *text)
{
	char	*p, *c;
	char	tampon[STBIG];
	int		i;

	return text;

	/* On rajoute tb tabluls pour les requêtes en début de chaque ligne.	*/
	/* La requête doit déjà être à peu près présetnable avec des \n et \t	*/
	p = tampon;
	c = text;

	while (c){
		if (c == text){
			/* ajouter tb tabulations:										*/
			for (i = 0; i < tb; i++){
				*p	=	'\t';
				p++;
			}
		}
		*p	=	*c;
		if (*c == '\n'){
			p++;
			for (i = 0; i < tb; i++){
				*p	=	'\t';
				p++;
			}
		}
		if (*c == '\0') break;
		c++;
		p++;

	}
	return tampon;
}
/****************************************************************************/
/* 106) RapportLecture().													*/
/* Rapport de fin de lecture d'une source de données.						*/
/* La fonction effectue les tâches suivantes:								*/
/* - Ecriture dans LOG du nombre de lignes traitées, ainsi que nom d'objet	*/
/* - Appel de la fonction de mise à jour du suivi des traitements.			*/
/****************************************************************************/
DLLSO	int RapportLecture(UTI_LECT *l)
{
	SCur *pCur;
	/* On écrit une trace pour spécifier la fin de la lecture				*/
	switch (l->TypeLecture){
		case FICHI:
			DSO_Trace(
				l->pGen,
				2,
				"Nombre de lignes lues dans le fichier:%s=%ld\n",
				l->Handle->nomfic,
				l->NbLigne
			);
			/* Mise à jour des tables de suivi:								*/
			if (UTI_UpdEndTask(
				l->pGen,
				l->NbLigne,
				0,
				l->ReqName) != OK){
				return KO;
			}
			break;
		case FETCH:
			pCur = l->pGen->Curs[l->cnx];
			DSO_Trace(
				l->pGen,
				2,
				"%ld lignes retournées par:%s\n",
				l->NbLigne,
				FormatteSQL(4, pCur->DynStmt)
			);
			DSO_Trace(l->pGen, 2,"------------------------------------------------------------------------------------------------\n");
			/* Mise à jour des tables de suivi:								*/
			if (UTI_UpdEndTask(
				l->pGen,
				l->NbLigne,
				pCur->typreq,
				pCur->table) != OK){
				return KO;
			}
			break;
		default :
			return OK;
			break;
	}
	return OK;
}
/****************************************************************************/
/* 107) DSO_SyncDelete().													*/
/* Libération de la synchro courrante.										*/
/* Remarque: UNE eule synchro peut être utilisé à un instant donné aussi	*/
/* complexe soit-elle.														*/
/* Toutes les sources des lecture/ecriture associées sont libérées par la	*/
/* même occasion.															*/
/****************************************************************************/
DLLSO	int DSO_SyncDelete(UTI_SYNC *sy)
{
	UTI_LECT	*li;
	short		l;
	
	/* Liberer les structures de lecture est curseurs de synchro associés	*/
	if (sy){
		/* Une synchro est courament utilisée:								*/
		for (l = 0; l < sy->ns; l++){
			/* Pour chaque source de lecture:								*/
			if (li = sy->ToSync[l]){
				/* Si on a affaire à une source de lecture connectée,		*/
				/* detruire le curseur et la connexion correspondante.		*/
				/* Destruction de la structure de lecture associée:			*/
				/* elle detruit egalement le curseur:						*/
				UtiLectDelete(li);
				sy->ToSync[l] = NULL;
			}
		}
		sy->ns = 0;
		free(sy);
	}
	return OK;
}
/****************************************************************************/
/* Lecture d'un BLOC mémoire tableau.										*/
/* L'equivalent HANDLE/CURSEUR est alors l'adresse du tableau et le compteur*/
/* associé stocké dans l'objet de lecture. Pour les MEM mais non tableaux	*/
/* (les listes btrees ...) il faudra trouver une variante:					*/
/****************************************************************************/
long	MemGetBloc(UTI_LECT	*pl)
{
	long	i;

	for (i = pl->MemOffset; ((pl->Nbuf < pl->Maxbuf) && (pl->MemOffset+ i < pl->Ndatas)); i++){
		pl->Data[pl->Nbuf++] = pl->SrcMem[i];
	}
	return pl->Nbuf;
}
/****************************************************************************/
/* FetchORRead pour les données mémoire. Comment peut-t-on effectuer le même*/
/* travail qu'avec un ReadLine ou un FetchLine, avec des données en mémoire	*/
/* vive, issues de structures ou autres données utilisateur ?				*/
/* On a posé la description du FORMAT des pseudo-structures à utiliser comme*/
/* Pour les fichiers ou les curseurs.										*/
/* La fonction devrait donc consister à tenter de lire la ligne suivante si	*/
/* on est pas en fin de bloc, puis sinon remettre les compteur à zéro puis	*/
/* tenter la lecture d'un nouveau bloc de Maxbuf. La différence c'est que	*/
/* Ce sera un tableau de données contenant des pseudo-structures qui sert de*/
/* "fichier". Il faut donc que l'on passe au constructeur de flux mémoire	*/
/* un objet de type tableau/compteur, en lieu et place d'un HANDLE/CURSEUR	*/
/****************************************************************************/
int	MemNextDat(UTI_LECT *pl)
{
	DSO_xGen	*pGen	=	pl->pGen;
	int			nlignes, e;

	if (!pl->refsync){
		if (InitStruc(pl, 0) != OK) return KO;
	}else{
		for (e = 0; e < pl->refsync->NEvts; e++){
			if (pl->refsync->EvState[pl->poslect][e]){
				/* l'evènement de synchro e est vérifié=> transférer dans	*/
				/* SDat lié à l'évènement:									*/
				if (InitStruc(pl, e) != OK) return KO;
			}
		}
	}
	/* -------------------------------------------------------------------- */
	/* Y-a-t-il déjà une ligne prète à l'emploi ?							*/
	if (pl->Curline < pl->Nbuf-1){
		/* La ligne est prète à être utilisée=> lecture directe tableau		*/
		pl->Curline++;
	}else{
		if ((pl->Nbuf == pl->Maxbuf) || (pl->NbLigne == 0)){
			/* La première fois on affiche trace de début de lecture:		*/
			if (pl->NbLigne == 0){
				DSO_Trace(pGen, 3, "Chargement du tableau:%s...", pl->ReqName);
			}
			/* ------------------------------------------------------------ */
			/* Le champ 'pl->Nbuf' est mis à jour dans LectFetchLine().		*/
			nlignes = MemGetBloc(pl);
			if (nlignes > 0){
				/* -------------------------------------------------------- */
				/* On repasse à la première ligne:							*/
				pl->Curline = 0;
			}
		}else{
			/* On a dejà tout fetché la derniere fois donc on viens de		*/
			/* finir de vider le dernier buffer:							*/
			pl->status = FIN;
		}
	}
	/* Calculer les ruptures liées à la structure courrante:				*/
	/* ou bien à chacun des évènements de synchro:							*/
	if (!pl->refsync){
		if (ComputeRupt(pl, 0) == KO) return KO;
	}
	if (pl->status == KO){
		DSO_Erreur(
			pGen,
			"File:%s Line:%d Erreur sur LectFecthLine()\n",
			__FILE__,
			__LINE__
		);
		return KO;
	}else if (pl->status == FIN){
		DSO_Message(pGen, -1, "Fin de Curseur Atteint\n");
		return FIN;
	}
	/* On incrémente le compteur de lignes lues:							*/
	if (pl->status == OK) pl->NbLigne++;	
	return (pl->status);
}
/****************************************************************************/
/* 109) ReadLine().															*/
/* Lectures des strucutres dans un flux de fichier.							*/
/* Les lectures peuvent avoir un format "fixe", "variable", avec ou sans	*/
/* séparateur.																*/
/* Des règles de gestion ou de transformation des valeurs lues peuvent être	*/
/* Appliquées automatiquement.												*/
/****************************************************************************/
int   ReadLine(UTI_LECT *pl)
{
	UTI_TYPI	*fti;
	char		*sep, *nam, *sn;
	int			lni, typ, nfmt;
	char		*p, *c, *u;
	int			reste, fin;
	size_t		nbcp;
	int			flagn, e, out = 0;
	int			ichp, ifmt, isgroup, igrfmt, igrchp;
	DSO_xGen	*pGen = pl->pGen;
	
	out = 0;        /* Flag de sortie       */
	do{
		/* On commence par lire la ligne avant de faire InitStruc CAR, si la*/
		/* ligne doit être filtrée, elle ne doit pas du tout compter		*/
		/* (transparente) et ne doit pas remettre la structure de pointeurs	*/
		/* à NULL. Donc dans l'ordre on fait:								*/
		/* 1: lecture:														*/
		/* 2: Verifier la condition de filtrage de la ligne:				*/
		/* 3: Si la ligne est retenue, on fait le reste (initstruc...)		*/
		/* Après l'InitStruc, on teste si le status de lecture est à		*/
		/* FIN ou KO pour sortir et ne pas faire le reste.					*/

		/* Lecture de la ligne:												*/
		if (!fgets(pl->tampon, STBIG-1, pl->Handle->hFichier)){
			/* On force tampon à une chaîne vide car il garde la valeur		*/
			/* d'avant quand !fgets(...)									*/
			pl->tampon[0] = '\0';
			if (!ferror(pl->Handle->hFichier)){
				pl->status = FIN;
			}else{
				DSO_Erreur(
					pGen,
					"File:%s Line:%d Erreur lecture ligne fichier:%s\n",
					__FILE__,
					__LINE__,
					pl->Handle->nomfic
				);
				pl->status = KO;
			}
		}
		/* SQLLoader et autres FILTRES de niveau "caractères de ligne":		*/
		/* On evalue la condition directement sur la chaîne de caractères,	*/
		/* car on ne sait pas encore si la ligne possède une structure qui	*/
		/* va correspondre à celle attendue par la definition FMT. C'est le	*/
		/* cas par exemple des LOAD, ou l'on peut avoir des lignes de		*/
		/* plusieurs formats. Dans de tels cas, on ne peut pas évaluer la	*/
		/* condition après remplissage de la structure.						*/
		/*																	*/
		/* Dans ce cas, si la condition n'est pas vérifiée, non seulement,	*/
		/* on ne lit pas la structure, MAIS, on ne copie pas non plus dans	*/
		/* SDat, et on ne calcule pas les Ruptures (ce qui est normal).		*/
		/* Dans ce cas de figure c'est très simple car toutes les lignes à	*/
		/* filtrer n'apparaissent, à aucun momment, ni dans aucun calcul.	*/
		/* Elle sont simplement filtrées.									*/
		if (pl->TreeCond){
			/* La fonction suivante renvoie FAUX si arbre des conditions est*/
			/* =FAUX:champ TreeCond->Verified est automatiquement renseigné.*/
			if (!ConditionTree(pGen, pl->tampon, pl->TreeCond, -1)){
				pl->Handle->NbEnreg++;
				/* On ne lit pas la ligne mais on Compute les ruptures SI	*/
				/* on est en FIN de fichier (cas particulier car FIN=>		*/
				/* condition n'est ni FAUSSE ni VRAIE, mais il faut computer*/
				/* les Rupt quand même.										*/
				if ((pl->status == FIN) && (!pl->refsync)){
					if (ComputeRupt(pl, 0) == KO) return KO;
				}
				out = 2; /* sortir*/
			}
		}
		/* Liberation des champs avant allocation, mais aussi copie			*/
		/* des donnée de la structure courante dans la précédente:			*/
		if (!pl->refsync){
			if (InitStruc(pl, 0) != OK) return KO;
		}else{
			for (e = 0; e < pl->refsync->NEvts; e++){
				if (pl->refsync->EvState[pl->poslect][e]){
					/* l'evènement de synchro e est vérifié=> transférer	*/
					/* dans SDat lié à l'évènement:							*/
					if (InitStruc(pl, e) != OK) return KO;
				}
			}
		}
		/* Cas particulier: lorsque l'on a la dernière ligne qui doit être	*/
		/* filtrée, comme on le teste ci dessus, si on sort sans avoir fait	*/
		/* InitStruc, on aura pas échangé Dat et SDat, du coup la ligne		*/
		/* précédente de la ligne de fin ne sera jamais mise dans SDat et	*/
		/* du coup il manque la dernière rupture.							*/
		/* c'est pourquoi, même si la ligne doit être filtrée de par sa		*/
		/* chaîne de caractères, on ne sort qu'après avoir transféré Dat	*/
		/* dans SDat Si la lecture ci-dessus est fin ou ko, on sort:		*/
		if (!out) out = 1;
	} while (!out);
	/* Sortie si nécessaire */
	if ((pl->status != OK) ||(out == 2)){
		return pl->status;
	}
	/* -------------------------------------------------------------------- */
	/* Corps principal de l'analyse de la ligne du fichier.					*/
	/* -------------------------------------------------------------------- */
	nfmt	=	pl->NfmtI;
	ichp	=	0;					/* indice du champs en cours de lecture */
	ifmt	=	0;
	isgroup	=	0;
	igrfmt	=	0;
	igrchp	=	0;
	fin		=	0;
	p		=	pl->tampon;			/* tampon = Chaine de lecture   */
	c		=	pl->buffer;			/* buffer = Chaine de stockage  */
	flagn	=	0;
	
	while (!fin){
		reste = strlen(p);
		if ((reste) && (p[reste-1] == '\n')){
			/* Indicateur pour savoir si la ligne se termine par un \n      */
			flagn		=	1;
			p[reste-1]	=	'\0';
		}
		fti	=	&pl->FmtI[ifmt];
		sep	=	fti->Sep;
		/* On retire 1 en longueur car on a mis 1 de + dans le tableau		*/
		/* des formats. Ainsi, on est en phase avec les traitements ORACLE	*/
		/* qui necessite de déclarer 13 pour des chaînes de 12, pour le \0	*/
		/* Au momment de l'ecriture par bind_dp, il est nécessaire que les	*/
		/* données lues par les fichiers aient des FmtI.Lng au même format	*/
		/* que celle lues par FETCH.										*/
		lni	=	fti->Lng;
		nam	=	fti->Name;
		typ	=	fti->Type;
		if (typ == GROUP){
			igrfmt	= ifmt;
			igrchp	= ichp;
			isgroup	= 1;
			pl->nglu= 0;
		}
		if (sep && strlen(sep)){
			u	=	strstr(p, sep);
		}else{
			u	=	NULL;
		}
		/* On peut à priori récupérer un champ:								*/
		if (u){
			/* On a la place ou le délimiteur => ok quoi qu'il en soit      */
			if (u - p <= lni){
				nbcp    =       u - p;
			}else{
				nbcp    =       lni;
				switch (pl->LWarnErr){
					case WARNERR:
						pl->status      =       KO;
					case WARNON:
						DSO_Erreur(
							pGen,
							"Attention:Champ:%s lng declarée:%d, lng effective:%d\nLe champ sera tronqué.\n",
							nam,
							lni,
							u - p
						);
						break;
					default:
						break;
				}
				/* Si champ tronqué et WARNERR, on sort en erreur:			*/
				if (pl->status == KO) break;
			}
		}else{
			/* Soit il y a la place de lire champ, soit on a affaire au     */
			/* dernier champ.												*/
			nbcp = (reste < lni) ? reste: lni;
		}
		/* Cas particulier oû l'appel à ReadLine provien de SORT FILE:		*/
		/* dans ce cas, il arrive que la pseudo-structure ne soit pas déjà	*/
		/* Allocée en entrée d'oû le test et l'allocation suivante:			*/
		if (!pl->Data[pl->Curline]){
			pl->Data[pl->Curline]		=	(void **)calloc(pl->Nchp, sizeof(void*));
		}

		pl->Data[pl->Curline][ichp] = c;
		strncpy((char *)pl->Data[pl->Curline][ichp], p, nbcp);
		c	+=	(nbcp + 1);
		p	+=	(nbcp + ((sep)? strlen(sep):0));
		sn	=	&((char *)pl->Data[pl->Curline][ichp])[nbcp];
		if (*(sn-1) == '\n') sn--;
		*sn = '\0';
		
		if (pl->FmtI[ifmt].Convert){
			(*pl->FmtI[ifmt].Convert)(pl, ichp, 0);
		}else{
			/* Convertion standarde:										*/
			switch(typ){
				case ORA_INT:
					StdConvLong(pl, ichp, 0);
					break;
				case ORA_STR:
					StdConvChar(pl, ichp, 0);
					break;
				case ORA_FLO:
					StdConvDouble(pl, ichp, 0);
					break;
				default:
					DSO_Erreur(
						pGen,
						"File:%s Line:%d Erreur ReadLine fichier:%s\nType de champ inconnu:%s\n",
						__FILE__,
						__LINE__,
						pl->Handle->nomfic,
						nam
					);
					pl->status =  KO;
					break;
			}
		}
		if (pl->status == KO) break;
		if ((isgroup) && (pl->FmtI[ifmt+1].Type == ENDGR)){
			/* Un groupe est ouvert et on rencontre la fin de groupe */
			pl->nglu++;
			if (*((int *)pl->Data[pl->Curline][igrchp]) > pl->nglu){
				/* On repasse au premier champ du groupe */
				ifmt = igrfmt+1;
				ichp++;
			}else{
				/* On a lu le nombre de GROUP indique=> on passe au champ	*/
				/* suivant:													*/
				if (ifmt+1 < pl->NfmtI-1){
					/* Pour passer au pointeur de champ suivant dans la		*/
					/* structure on ne peut pas se contenter de faire		*/
					/* un ichp++, sauf si le groupe de repetition est		*/
					/* le dernier champ de fmt. En effet La structure		*/
					/* elle defini le nombre maximum de pointeurs,			*/
					/* alors que le fichier lui defini le nombre de			*/
					/* repetitions effectivement lues. C'est le champ		*/
					/* Suiv qui dans le cas des GROUP positionne			*/
					/* l'indice de reprise.									*/
					ichp = pl->FmtI[ifmt+1].Suiv ;
					ifmt+=2;	/* Car on saute le marqueur de fin de groupe*/
					isgroup = 0;
				}else{
					/* Sortie */
					if (flagn) while (*p == ' ') p++;
					strcpy(pl->tampon, p);
					break;  /* Sortie boucle et return OK */
				}
			}
		}else{
			/* Cas normal: on est au milieu d'un groupe ou pas dans un      */
			/* groupe du tout:												*/
			if ((isgroup) &&  (*((int *)pl->Data[pl->Curline][igrchp]) <= pl->nglu)){
				/* On un groupe vide: sauter en fin de groupe				*/
				while (pl->FmtI[ifmt].Type!=ENDGR) ifmt++;
			}
			if (ifmt < nfmt - 1){
				/* Il reste des champs à lire:								*/
				ichp++;
				ifmt++;
			}else{
				if (flagn) while (*p == ' ') p++;
				strcpy(pl->tampon, p);
				break;  /* Sortie boucle et return OK */
			}
		}
	}
	if (pl->status == OK){
		pl->Handle->NbEnreg++;
		#ifdef UTI_DBG
			fprintf(stdout, "\rNbLigne=%0.9ld", pl->NbLigne);
		#endif
		pl->NbLigne++;
	}
	/* La ligne est lue: evaluer si elle doit être filtrée ou non:			*/
	/* Attention !!!!!														*/
	/* A terme, il ne faudra plus incrémenter NbLigne si EvalLine est faux  */
	/* Par contre, il faudra un compteur par filtre, permettant de dire		*/
	/* pour chaque filtre de niveau "post-ligne", combien de lignes on été  */
	/* filtrées																*/
	EvalLINE(pl, 0);
	/* On ne lancera la fonction suivante que si on ne gère pas de synchro: */
	/* Dans le cas des synchro c'est géré par la fonction Synchronize:		*/
	/* Calculer les ruptures liées à la structure courrante:				*/
	/* ou bien à chacun des évènements de synchro:							*/
	if (!pl->refsync){
		if (ComputeRupt(pl, 0) == KO) return KO;
	}
	return pl->status;
}
/****************************************************************************/
/* 110) SyncCreateAll().													*/
/* Creation d'une structure de synchronisation.								*/
/* en parmametres fixes on a:												*/
/* 1: Pointeur sur une structure de controle de synchro (allouee)			*/
/* 2: Une suite de nuplets de pointeurs de longeur variable décomosés comme	*/
/*    suit:																	*/
/*    a: UTI_LECT *l1 pointeur sur la structure de lecture Maitresse.		*/
/*        b: Liste de N X UTI_FCTSYNC, pointeurs de méthodes de comparaison	*/
/*       correspondante. N correspond au nombre de sources en entrée.		*/
/*       Ces pointeurs définissent une matrice de méthodes de coimparaison.	*/
/*       où Mij est la méthode pour comparer la structure receptrice de la	*/
/*       source i avec la source j.											*/
/*       Il y a bien entendu une certaine correspondance entre la fonction	*/
/*       Mij et Mji, car la symétrie fait que si i synchronisée à j, alors	*/
/*       j est aussi synchronisée à i. Si i est inférieure à j, alors j est	*/
/*       supérieure à i.													*/
/****************************************************************************/
DLLSO	int SyncCreateAll (UTI_SYNC *Sy, int nsrc, UTI_LECT *l1, UTI_FCTSYNC f1,...)
{
	va_list		Marker;
	int			s, f, fin;
	UTI_LECT	*li	= NULL;
	UTI_FCTSYNC	fi	= NULL;
	
	/* Specifier à la structure générale qu'un synchro est utilisée:        */
	l1->refsync = Sy;
	/* ecriture deuxième partie du message									*/
	va_start (Marker, f1);
	li	=	Sy->ToSync[0]	=	l1;	/* 1ere source							*/
	fi	=	Sy->TbCmpS[0][0]=	f1;	/* fonction (1,1) identité ou NULL      */
	/* On en est à la seconde fonction de la source n° 1:					*/
	f		=	1;
	s		=	0;
	Sy->ns  =	nsrc;
	/* Lecture des nsrc sources et fonctions associées:						*/
	fin		=	0;
	while (!fin){
		if (f < nsrc){
			/* Il faut alors tenter de lire une fonction					*/
			fi					=	va_arg(Marker, UTI_FCTSYNC);
			Sy->TbCmpS[s][f]	=	fi;
			f++;
		}else{
			/* On a lu toutes les fonction de la source donc on tente de	*/
			/* lire une source:												*/
			if (s < nsrc-1){
				f	=	0;
				s++;
				li	=	va_arg(Marker, UTI_LECT*);
				if (li){
					Sy->ToSync[s]	=	li;
				}else{
					return KO;
				}
			}else{
				fin	=	1;
			}
		}
	}
	va_end   (Marker);
	/* Initialisation des indicateur à 0 <=> pas dans un état synchronisé:  */
	for (s = 0; s < Sy->ns; s++){
		for (f = 0; f < Sy->ns; f++){
			if (s != f){
				/* L'état de synchro initial est indéterminé:				*/
				Sy->IsSync[s][f]	=	SYNCNUL;
			}else{
				/* La source est toujours synchronise avec elle même		*/
				Sy->IsSync[s][f]	=	SYNCHRO;
			}
		}
	}
	/* Pas d'évènements par défaut:											*/
	Sy->Events	=	NULL;
	return OK;
}
/****************************************************************************/
/* 111) SyncCreateByName().													*/
/* Création d'un structure de synchronisation ou l'on cite juste la liste	*/
/* des noms de champs à synchroniser dans les multiples sources:			*/
/* Cette méthode a pour avantage d'être plus simple à gérer pour le			*/
/* programmeur que la précédente qui nécessite de comprendre un peu le		*/
/* le fonctionnement:														*/
/* Par contre, les noms de champs doivent exister dans toutes les sources de*/
/* données à synchroniser, et ce sont méthodes de comparaisons standardes	*/
/* qui seront utilisées: SE MEFIER donc des types de données qui doivent	*/
/* être les mêmes dans toutes les sources de lecture et avoir le même format*/
/* Si on doit par exemple comparer deux champs nommés numclient dans 2		*/
/* sources différentes ou c'est un chiffre dans l'une et un char.. dans		*/
/* l'autre, c'est PAR LA REQUETE qu'il faudra s'assurer que l'on peut		*/
/* comparer les 2 côtés.													*/
/*																			*/
/* Format d'appel: après le parametre nchp, on lit d'abord nsrc structures	*/
/* de lecture, puis ensuite nchp chaînes de caractères représentant le nom	*/
/* des champs de synchro:													*/
/*																			*/
/* 'nevt': nombre d'évèments de synchro:									*/
/* 'tbev': tableau d'évènements dont l'ID est à transfromer à internaliser.	*/
/****************************************************************************/
DLLSO	UTI_SYNC *SyncCreateByName (int nsrc, int nchp, int nevt, UTI_EVNT* tbev,...)
{
	va_list		Marker;
	int			s, c, l, n, fin, TypPre, Idxlc;
	UTI_LECT	*li = NULL, *lref = NULL;
	char		*ci = NULL;
	UTI_SYNC	*Sy;
	UTI_LECT	*si;
	
	Sy = (UTI_SYNC *)calloc(1, sizeof(UTI_SYNC));
	/* ecriture deuxième partie du message */
	va_start (Marker, tbev);
	s = c = 0;
	Sy->ns = nsrc;
	/* -------------------------------------------------------------------- */
	/* Lecture des nsrc sources et fonctions associées:						*/
	/* Ensuite on lira les nchp champs de synchro.							*/
	/* On associe à chaque source, un n° dans le tableau SynOrder, qui est	*/
	/* l'order d'apparition de la source dans la creation de la synchro.	*/
	/* Cela permet de génrer des tableaux plus petits, sans cases "mortes".	*/
	/* Mais je ne sais pas si pour le ùomment cet avantage est utilisé.		*/
	fin = 0;
	while (!fin){
		if (s < nsrc){
			li = va_arg(Marker, UTI_LECT*);
			if (li){
				Sy->ToSync[s] = li;
				/* On fait pointer SyncOrder sur n° d'ordre qui lui			*/
				/* correspond dans le tableau de synchro.					*/
				li->SyncOrder = s;
				/* Specifier à structure générale que synchro utilisée:		*/
				li->refsync = Sy;
				lref = li;
			}else{
				free(Sy);
				return NULL;
			}
			s++;    /* Structure de lecture suivante */
		}else{
			break;
		}
	}
	/* -------------------------------------------------------------------- */
	/* Récupération des champs de synchro: il y en a 'nchp'.				*/
	fin = 0;
	while (!fin){
		if (c < nchp){
			ci = va_arg(Marker, char*);
			if (ci){
				for (l = 0; l < nsrc; l++){
					li = Sy->ToSync[l];
					/* Recherche dans structure de lecture si champs existe	*/
					for (n = 0; n < li->NfmtI; n++){
						if (!stricmp(li->FmtI[n].Name, ci)){
							/* Ok le champ existe dans structure:			*/
							/* On ajoute son indice dans le tableau IChps:	*/
							Sy->IChps[l][c] = n;
							break;
						}
					}
					if (n == li->NfmtI){
						/* On a pas trouvé => sortie et Erreur:				*/
						DSO_Erreur(
							li->pGen,
							"File:%s Line:%d. Init Synchro Champ:%s non trouvé dans struct n°:%d\n",
							__FILE__,
							__LINE__,
							l
						);
						return NULL;
					}
				} /* For */
			}else{
				return NULL;		/* Nom de champ non trouvé:             */
			}
			c++;					/* champ de synchro suivant:			*/
		}else{
			/* tous les champs ont été trouvés:								*/
			break;
		}
	}
	va_end   (Marker);
	Sy->nchps = nchp;

	/* -------------------------------------------------------------------- */
	/* Transfromer l'"ID" chaîne ne ID = n° interne de structure:			*/
	/* Inutile de désallouer la chaîne qui est constante statique. Par		*/
	/* contre on doit allouer des 'shorts'.									*/
	/* Comme au début on a un 'Calloc', on a 0000X=NULL comme pointeur.		*/
	Sy->Events	=	tbev;
	Sy->NEvts	=	nevt;

	for (l = 0; l < nevt; l++){
		for (s = 0; s < Sy->ns; s++){
			/* Recherche d'une source par son nom:								*/
			si	=	GetRWStruct(lref->pGen, (char *)tbev[l].lsflag[s].est);
			if (!si){
				DSO_Erreur(
					lref->pGen,
					"Erreur: objet:%s inexistant.\n",
					(char *)tbev[l].lsflag[s].est
				);
				return NULL;
			}
			tbev[l].lsflag[s].est		= (int *)calloc(1, sizeof(int));
			*((int *)(tbev[l].lsflag[s].est)) = si->poslect;

			/* Recherche d'une source par son nom:								*/
			si	=	GetRWStruct(lref->pGen, (char *)tbev[l].lsflag[s].avec);
			if (!si){
				DSO_Erreur(
					lref->pGen,
					"Erreur: objet:%s inexistant.\n",
					(char *)tbev[l].lsflag[s].avec
				);
				return NULL;
			}
			tbev[l].lsflag[s].avec		= (int *)calloc(1, sizeof(int));
			*((int *)(tbev[l].lsflag[s].avec)) = si->poslect;
		}
	}
	
	
	/* -------------------------------------------------------------------- */
	/* Initialisation des indicateur à:										*/
	/* Relation (source1 =  source2) => synchronisé = toujours VRAI: SYNCHRO*/
	/* Relation (source1 != source2) => synchronisé = toujours FAUX: SYCNULL*/
	for (s = 0; s < Sy->ns; s++){
		for (l = 0; l < Sy->ns; l++){
			if (s != l){
				/* L'état de synchro initial est indéterminé:				*/
				Sy->IsSync[s][l] = SYNCNUL;
			}else{
				/* La source est toujours synchronise avec elle même		*/
				Sy->IsSync[s][l] = SYNCHRO;
			}
		}
	}
	/* -------------------------------------------------------------------- */
	/* Les évènements par viennent d'être "marqués".						*/
	Sy->Events = tbev;

	/* -------------------------------------------------------------------- */
	/* Initialisation des fonctions de comparaison toutes à la même			*/
	/* valeur, à savoir la fonction de comparaison standarde et générique   */
	/* Remarque: Certaines des fonctions de comparaisons peuvent être:		*/
	/* -> Reflexives: si "Source A synchro Source B" alors:					*/
	/*    "Source B synchro Source A".										*/
	/* -> Certaines Antisymétriques:										*/
	/*    "Source A > Source B" alors "Source A NON> Source B" (<=)			*/
	/*    et antiréfléxive Source A NON> Source A.							*/
	/* Par contre, les fonctions de comparaison de pseudos structures issues*/
	/* d'une source de lecture quelconque, renvoie toujours:				*/
	/* si param1 < param2  => SYNCINF.										*/
	/* si param1 > param2  => SYNCSUP.										*/
	/* si param1 = param2  => SYNCHRO.										*/
	/*																		*/
	/* La prise en charge des NULL comme +petit ou + grand des éléments		*/
	/* est une question de convention, gérée par le champ 'nul_on' de la	*/
	/* structure de lecture elle-même.										*/

	for (l = 0; l < Sy->ns; l++){
		for (s = 0; s < l; s++){
			Sy->TbCmpS[l][s]  = StdCmp;
			Sy->TbCmpS[s][l]  = StdCmp;
		}
		Sy->TbCmpS[l][l]  = NULL;
	}

	/* -------------------------------------------------------------------- */
	/* Comparaison des types de données dans les différentes structures     */
	/* de lecture pour un même champ:										*/
	/* Ainsi, on contrôle non seulement l'appariement des noms de champs	*/
	/* cités comme champs de synchro, au travers des différentes sources de	*/
	/* lecture y participant, mais en plus, on vérifie même si le Type de	*/
	/* données est bien comptabible entre les différentes sources pour un	*/
	/* même nom de champ.													*/
	for (c = 0; c < nchp; c++){
		TypPre = Sy->ToSync[0]->FmtI[Sy->IChps[0][c]].Type;
		for (l = 0; l < Sy->ns; l++){
			Idxlc = Sy->IChps[l][c];
			if (Sy->ToSync[l]->FmtI[Idxlc].Type != TypPre){
				/* Les types d'un meme colonne diffèrent entre 2 sources:	*/
				DSO_Erreur(
					li->pGen,
					"File:%s Line:%d. types différents champ:%s.\n",
					__FILE__,
					__LINE__,
					Sy->ToSync[l]->FmtI[Idxlc].Name
				);
				return NULL;
			}
			TypPre = Sy->ToSync[l]->FmtI[Idxlc].Type;
		}
	}
	/* -------------------------------------------------------------------- */
	/* Initialisation à zéro du tableau à 'nevt' colonnes et à 'nsrc' lignes*/
	/* qui dit pour chaque source, si l'évènement n° col est vérifié.		*/
	memset(Sy->EvState, 0, sizeof(Sy->EvState));


	/* REMARQUE: pour l'instant, que ce soit EvState ou bien SyState ou		*/
	/* encore IChps, ces tableaux possèdent: MAX_SYNC lignes, soit MAX_LECT	*/
	/* +8 (marge). En d'autres termes, si on grossit le nombre de structures*/
	/* d'entrées/Sorties, on a tout intérêt à ce que oon ait bien 'nsrc'	*/
	/* lignes "occupées" et donc que ce soinet des n° relatis de lecture et	*/
	/* non "absolus" (ce qui voudrait dire en + qu'il y a des cases "mortes"*/

	/* -------------------------------------------------------------------- */
	/* Par défaut on affecte NULL_ON (=1) à Sy->null_on:					*/
	/* Si null_on vaut 1, la comparaison d'un NULL avec qq soit d'autre		*/
	/* renvoie que le NULL est le plus grand (rem: oracle renvoie NULL      */
	/* en fin avec ORDER BY!)												*/
	/* Si null_on vaut 0, NULL est toujours considéré comme + petit que     */
	/* n'importe quel autre élément.										*/
	/* C'est donc le comportement ORACLE qui est adopté.					*/
	Sy->null_on = NULL_ON;
	return Sy;
}
/****************************************************************************/
/* 112) StdCmp().															*/
/* Fonction générique et standarde de comparaison des sources de lecture.	*/
/* i est l'indice de la 1ère source de lecture (del la synchro) à comparer	*/
/* i est l'indice de la 2nde source de lecture (del la synchro) à comparer	*/
/****************************************************************************/
DLLSO	int StdCmp(struct SYNC *S, int i, int j)
{
	UTI_LECT	*li,    *lj;
	int			c, Idxi, Idxj;
	long		*vlongi, *vlongj;
	double		*vdoubi, *vdoubj;
	char		*vchari, *vcharj;
	void		*vvoidi, *vvoidj;
	
	li = S->ToSync[i];
	lj = S->ToSync[j];
	
	for (c = 0; c < S->nchps; c++){
		Idxi	= S->IChps[i][c];			/* index du champ dans lecture i*/
		Idxj	= S->IChps[j][c];			/* index du champ dans lecture j*/
		vvoidi	= li->Data[li->Curline][Idxi];
		vvoidj	= lj->Data[lj->Curline][Idxj];
		
		/* Remarque: selon que l'on veut ou non que les synchros renvoient	*/
		/* l'état synchronisé lorsque l'on a que des NULLS.					*/
		/* - Si on le veut, NULL doit être considéré comme > à valeur		*/
		/* - Si on le veut pas, NULL doit être considéré comme < à valeur	*/
		/* Cela vient du fait qu'ORACLE renvoie en dernier les NULL dans	*/
		/* l'ORDER BY. De plus il faut noter que pour ORACLE, NULL!=NULL	*/
		/* On va mettre un define pour savoir comment les NULLS seront		*/
		/* gérés.															*/
		if ((vvoidi)  && (!vvoidj)) return (S->null_on)? SYNCINF: SYNCSUP;
		if ((vvoidj)  && (!vvoidi)) return (S->null_on)? SYNCSUP: SYNCINF;
		if ((!vvoidj) && (!vvoidi)) continue;
		
		/* Comparaison du champ n° c:										*/
		/* Les types sont normalement les mêmes:							*/
		switch(li->FmtI[Idxi].Type){
			case ORA_INT:
				vlongi = (long*)(li->Data[li->Curline][Idxi]);
				vlongj = (long*)(lj->Data[lj->Curline][Idxj]);
				if ((*vlongi) > (*vlongj)){
					return SYNCSUP;
				}else if ((*vlongi) < (*vlongj)){
					return SYNCINF;
				}
				break;
			case ORA_FLO:
				vdoubi = (double*)(li->Data[li->Curline][Idxi]);
				vdoubj = (double*)(lj->Data[lj->Curline][Idxj]);
				if ((*vdoubi) > (*vdoubj)){
					return SYNCSUP;
				}else if ((*vdoubi) < (*vdoubj)){
					return SYNCINF;
				}
				break;
			case ORA_STR:
				vchari = (char*)(li->Data[li->Curline][Idxi]);
				vcharj = (char*)(lj->Data[lj->Curline][Idxj]);
				if (stricmp(vchari, vcharj) > 0){
					return SYNCSUP;
				}else if (stricmp(vchari, vcharj) < 0){
					return SYNCINF;
				}
				break;
			default:
				break;
		}
	}
	/* Si on est pas sorti avant, c'est que c'est sychro:					*/
	return SYNCHRO;
}
/****************************************************************************/
/* 113) StdUCmp().															*/
/* La présente fonction compare les colonnes d'une même source de lecture	*/
/* la comparaison d'effectue simplement entre les Dat et les SDat.			*/
/* Un tableau d'entier représentant la position de chaque champ dans l'ordre*/
/* est passé en paramêtre.													*/
/* nelt est le nombre de colonnes de la synchro ou bien de rupture faisant	*/
/* partie du tableau d'ordre tbpos[].										*/
/* Cette fonction servira à la detection de lignes non triées dans l'ordre	*/
/* croissant de la clé de rupture ou de synchro afin de générer une erreur	*/
/* fort utile.																*/
/* Le paramêtre evnx peut soit représenter un élément de synchro, soit si	*/
/* on a une rupture simple être simplement=zéro.							*/
/****************************************************************************/
int   StdUCmp(UTI_LECT *li, int *tbpos, int nelt, int evnx)
{
	int			c, Idxi;
	long		*vlongc, *vlongp;
	double		*vdoubc, *vdoubp;
	char		*vcharc, *vcharp;
	void		*vvoidc, *vvoidp;
	
	for (c = 0; c < nelt; c++){
		Idxi	= tbpos[c];			/* index du champ dans lecture i		*/
		vvoidc	= li->Data[li->Curline][Idxi];
		vvoidp	= li->SDat[evnx][Idxi];
		
		/* Gestion des NULLS (et voir StdCmp):								*/
		if (( vvoidc)  && (!vvoidp)) return SYNCSUP;
		if (( vvoidp)  && (!vvoidc)) return SYNCINF;
		if ((!vvoidp)  && (!vvoidc)) continue;
		
		/* Comparaison du champ n° c:										*/
		/* Les types sont normalement les mêmes:							*/
		switch(li->FmtI[Idxi].Type){
			case ORA_INT:
				vlongc = (long*)(vvoidc);
				vlongp = (long*)(vvoidp);
				if ((*vlongc) > (*vlongp)){
					return SYNCSUP;
				}else if ((*vlongc) < (*vlongp)){
					return SYNCINF;
				}
				break;
			case ORA_FLO:
				vdoubc = (double*)(vvoidc);
				vdoubp = (double*)(vvoidp);
				if ((*vdoubc) > (*vdoubp)){
					return SYNCSUP;
				}else if ((*vdoubc) < (*vdoubp)){
					return SYNCINF;
				}
				break;
			case ORA_STR:
				vcharp = (char*)(vvoidp);
				vcharc = (char*)(vvoidc);
				if (stricmp(vcharc, vcharp) > 0){
					return SYNCSUP;
				}else if (stricmp(vcharc, vcharp) < 0){
					return SYNCINF;
				}
				break;
			default:
				break;
		}
	}
	/* Si on est pas sorti avant, c'est que c'est sychro:					*/
	return SYNCHRO;
}
/****************************************************************************/
/* 114) StdXCmp().															*/
/* La présente fonction compare les colonnes d'une même source de lecture	*/
/* Mais pour deux pseudo structures différentes, stockées dans une LIST ou	*/
/* bien dans un AVL tree.													*/
/* Un tableau d'entier représentant la position de chaque champ dans l'ordre*/
/* est passé en paramêtre.													*/
/* nelt est le nombre de colonnes des champs de comparaison (clé)			*/
/*																			*/
/* Ainsi, cette fonction permet par exemple la recherche d'une clé composite*/
/* ou non dans une liste, ou bien dans un arbre, ou encore permet de		*/
/* positionner une pseudo structure par rapport à d'autres situées dans la	*/
/* liste ou arbre.															*/
/* Remarque: il existe déjà des fonctionalités de recherches à l'aide des	*/
/* callback de recherche, telles que le pointeur de fonction UTI_LST->Find()*/
/* qui peut pointer sur StrFindO, StdFindO ... selon la façon dont la liste	*/
/* a été initilaisée et remplie.											*/
/*																			*/
/* Autre remqrque: la présente fontion ressemble beaucoup à la fonction		*/
/* "StdStructCmp" qui a été dédiée aux recherches dans les listes. La seule	*/
/* différence "apparente" est que au lieu de passer le tableau de format de	*/
/* la structure de lecture, ICI, on passe la structure de lecture elle même	*/
/* De plus, dans "StdStructCmp", on passait un tableau d'indicateur 0 ou 1	*/
/* pour tous les champs avec 1 qui signifie que l'on doit comparer les 2	*/
/* champs et zéro que ce n'est pas la peine, alors qu'ICI on passe un		*/
/* tableau de positions des champs à comparer ainsi qu'un nombre d'éléments	*/
/* de clé à comparer. Sinon pour le reste les 2 fonctions sont quasiement	*/
/* identiques.																*/
/* C'est principalement la fonction "StdFindO" qui se sert de "StdStructCmp"*/
/****************************************************************************/
int	StdXCmp(UTI_LECT *li, void **st1, void **st2, int *tbpos, int *modif, int nelt)
{
	int			c, Idxi;
	long		*vlongc, *vlongp;
	double		*vdoubc, *vdoubp;
	char		*vcharc, *vcharp;
	void		*vvoidc, *vvoidp;
	
	for (c = 0; c < nelt; c++){
		Idxi	= tbpos[c];			/* index du champ dans lecture i		*/
		vvoidc	= st2[Idxi];
		vvoidp	= st1[Idxi];
		
		/* Gestion des NULLS (et voir StdCmp):								*/
		if (( vvoidc)  && (!vvoidp)) return SYNCSUP;
		if (( vvoidp)  && (!vvoidc)) return SYNCINF;
		if ((!vvoidp)  && (!vvoidc)) continue;
		
		/* Comparaison du champ n° c:										*/
		/* Les types sont normalement les mêmes:							*/
		switch(li->FmtI[Idxi].Type){
			case ORA_INT:
				vlongc = (long*)(vvoidc);
				vlongp = (long*)(vvoidp);
				if ((*vlongc) > (*vlongp)){
					return SYNCSUP;
				}else if ((*vlongc) < (*vlongp)){
					return SYNCINF;
				}
				break;
			case ORA_FLO:
				vdoubc = (double*)(vvoidc);
				vdoubp = (double*)(vvoidp);
				if ((*vdoubc) > (*vdoubp)){
					return SYNCSUP;
				}else if ((*vdoubc) < (*vdoubp)){
					return SYNCINF;
				}
				break;
			case ORA_STR:
				vcharc = (char*)(vvoidc);
				vcharp = (char*)(vvoidp);
				if (stricmp(vcharc, vcharp) > 0){
					return SYNCSUP;
				}else if (stricmp(vcharc, vcharp) < 0){
					return SYNCINF;
				}
				break;
			default:
				break;
		}
	}
	/* Si on est pas sorti avant, c'est que c'est sychro:					*/
	return SYNCHRO;
}
/****************************************************************************/
/* Fonction de comparaison pour TRI (AVL) dans le cadre de la fonction		*/
/* de tri de fichier SORT:													*/
/****************************************************************************/
int	StdZCmp(UTI_LECT *li, void **st1, void **treesd, long offset2, int *tbpos, int *modif, int nelt)
{
	int			c, Idxi;
	long		*vlongc, *vlongp;
	double		*vdoubc, *vdoubp;
	char		*vcharc, *vcharp;
	void		*vvoidc, *vvoidp;
	UTI_TYPI	*fmt = li->FmtI;
	void		**st2;
	int			compare, sens;

	if (!treesd){
		/* ---------------------------------------------------------------- */
		/* 2: Lecture de la pseudo structure en offset offset2:				*/
		fseek(li->Handle->hFichier, offset2, SEEK_SET);
		li->FetchOrRead(li);
		/* ---------------------------------------------------------------- */
		/* Copier la pseudo-structure pour la comparaison:					*/
		st2	=	li->Data[li->Curline];
	}else{
		/* ---------------------------------------------------------------- */
		/* La pseudo structure à comparer est déjà renseignée car elle		*/
		/* appartient à l'arbre AVL secondaire:								*/
		st2	=	treesd;
	}
	/* ======================= COMPARAISON ================================*/
	for (c = 0; c < nelt; c++){
		/* ---------------------------------------------------------------- */
		/* Indices et "modifiers":											*/
		/* ---------------------------------------------------------------- */
		Idxi	=	tbpos[c];
		sens	=	modif[c];
		/* ---------------------------------------------------------------- */
		/* Valeurs de comparaison:											*/
		/* ---------------------------------------------------------------- */
		vvoidc	=	st2[Idxi];
		vvoidp	=	st1[Idxi];
		/* ---------------------------------------------------------------- */
		/* Gestion des NULLS (à verifier + tard) et voir StdCmp:			*/
		/* ---------------------------------------------------------------- */
		if (( vvoidc)  && (!vvoidp)){
			switch (sens){
				case	ASC:
					return	SYNCSUP;
				break;
				case	DESC:
					return SYNCINF;
				break;
				case	BINF:
					/*return SYNCHRO;*/
					continue;
				break;
				case	BSUP:
					return SYNCINF;
				break;
				default:
				break;
			}
		}
		if (( vvoidp)  && (!vvoidc)){
			switch (sens){
				case	ASC:
					return	SYNCINF;
				break;
				case	DESC:
					return SYNCSUP;
				break;
				case	BINF:
					return SYNCINF;
				break;
				case	BSUP:
					/*return SYNCHRO;*/
					continue;
				break;
				default:
				break;
			}
		}
		if ((!vvoidp)  && (!vvoidc)) continue;
		/* Comparaison du champ n° c:					*/
		/* Les types sont normalement les mêmes:		*/
		switch(fmt[Idxi].Type){
			case ORA_INT:
				vlongc	=	(long*)(vvoidc);
				vlongp	=	(long*)(vvoidp);

				if ((*vlongc) > (*vlongp)){
					switch (sens){
						case	ASC:
							return	SYNCSUP;
						break;
						case	DESC:
							return SYNCINF;
						break;
						case	BINF:
							/*return SYNCHRO;*/
							continue;
						break;
						case	BSUP:
							return SYNCSUP;
						break;
						default:
						break;
					}
				}else if ((*vlongc) < (*vlongp)){
					switch (sens){
						case	ASC:
							return	SYNCINF;
						break;
						case	DESC:
							return SYNCSUP;
						break;
						case	BINF:
							return SYNCINF;
						break;
						case	BSUP:
							/*return SYNCHRO;*/
							continue;
						break;
						default:
						break;
					}
				}else if ((*vlongc) == (*vlongp)){
					/* -------------------------------------------------------- */
					/* Cas particulier: comme borne sup [, si on a égalité		*/
					/* sur valeur recherchée et BSUP, il ne faut pas contninuer	*/
					/* ce qui renverrait SYNCHRO, mais considérer que BSUP n'est*/
					/* pas asez grande. Il faut donc retourner SYNCINF pour		*/
					/* trouver le prochain intervalle avec [ valeur [.			*/
					/* -------------------------------------------------------- */
					if (sens == BSUP){
						return SYNCINF;
					}
				}
			break;
			case ORA_FLO:
				vdoubc	=	(double*)(vvoidc);
				vdoubp	=	(double*)(vvoidp);

				if ((*vdoubc) > (*vdoubp)){
					switch (sens){
						case	ASC:
							return	SYNCSUP;
						break;
						case	DESC:
							return SYNCINF;
						break;
						case	BINF:
							/*return SYNCHRO;*/
							continue;
						break;
						case	BSUP:
							return SYNCSUP;
						break;
						default:
						break;
					}
				}else if ((*vdoubc) < (*vdoubp)){
					switch (sens){
						case	ASC:
							return	SYNCINF;
						break;
						case	DESC:
							return SYNCSUP;
						break;
						case	BINF:
							return SYNCINF;
						break;
						case	BSUP:
							/*return SYNCHRO;*/
							continue;
						break;
						default:
						break;
					}
				}else if ((*vdoubc) == (*vdoubp)){
					/* -------------------------------------------------------- */
					/* Cas particulier: comme borne sup [, si on a égalité		*/
					/* sur valeur recherchée et BSUP, il ne faut pas contninuer	*/
					/* ce qui renverrait SYNCHRO, mais considérer que BSUP n'est*/
					/* pas asez grande. Il faut donc retourner SYNCINF pour		*/
					/* trouver le prochain intervalle avec [ valeur [.			*/
					/* -------------------------------------------------------- */
					if (sens == BSUP){
						return SYNCINF;
					}
				}
			break;
			case ORA_STR:
				vcharc	=	(char*)(vvoidc);
				vcharp	=	(char*)(vvoidp);

				if ((compare = stricmp(vcharc, vcharp)) > 0){
					switch (sens){
						case	ASC:
							return	SYNCSUP;
						break;
						case	DESC:
							return SYNCINF;
						break;
						case	BINF:
							/*return SYNCHRO;*/
							continue;
						break;
						case	BSUP:
							return SYNCSUP;
						break;
						default:
						break;
					}
				}else if ((compare = stricmp(vcharc, vcharp)) < 0){
					switch (sens){
						case	ASC:
							return	SYNCINF;
						break;
						case	DESC:
							return SYNCSUP;
						break;
						case	BINF:
							return SYNCINF;
						break;
						case	BSUP:
							/*return SYNCHRO;*/
							continue;
						break;
						default:
						break;
					}
				}else if ((compare = stricmp(vcharc, vcharp)) == 0){
					/* -------------------------------------------------------- */
					/* Cas particulier: comme borne sup [, si on a égalité		*/
					/* sur valeur recherchée et BSUP, il ne faut pas contninuer	*/
					/* ce qui renverrait SYNCHRO, mais considérer que BSUP n'est*/
					/* pas asez grande. Il faut donc retourner SYNCINF pour		*/
					/* trouver le prochain intervalle avec [ valeur [.			*/
					/* -------------------------------------------------------- */
					if (sens == BSUP){
						return SYNCINF;
					}
				}
			break;
			default:
			break;
		}
	}
	/* Si on est pas sorti avant, c'est que c'est sychro:	*/
	return SYNCHRO;
}
/****************************************************************************/
/* 115) StdYCmp().															*/
/*																			*/
/* Fonction Interne de comparaison entre 2 pseudo-structures.				*/
/* fmt    : tableau des description des champs formant la clé ou "pseudo-s"	*/
/* st1    : tableau de pointeurs (pseudo-s ou encore valeur de la clé 1)	*/
/*			dans les insertions de clé c'est la nouvelle valeur de clé.		*/
/* st2    : tableau de pointeurs (pseudo-s ou encore valeur de la clé 2)	*/
/*			Dans les insertions c'est la clé existante à laquelle on doit	*/
/*			comparer la nouvelle valeur.									*/
/* tbpos  : tableau de k positions indicées en partant de 0 à k-1 (k étant	*/
/*          nombre de champs de la clé composite). tbpos[2] = -1 signifie	*/
/*          alors que le 3ième champs d'indexation est basé sur la 1ère		*/
/*          colonne, mais en comparaison descendante (DESC), alors qu'un	*/
/*          chiffre positif correspond à un sens ASCendant.					*/
/*																			*/
/* La fonction renvoie les même valeurs à savoir:							*/
/* - SYNCHRO: les pseudos structures sont <=> pour les champs de la clé		*/
/* - SYNCSUP: st1 est > à st2 pour les champs de la clé 'tbpos'.			*/
/* - SYNCINF: st1 est < à st2 pour les champs de la clé 'tbpos'.			*/
/*																			*/
/* Les fonctions "appelantes" sont:											*/
/* - La fonction de tri de fichier.											*/
/* - La fonction de chargement "mémoire" trié d'un fichier ou d'une autre	*/
/*   source dans une AVL.													*/
/*																			*/
/* Gestion des NULLS:														*/
/* -----------------														*/
/* Contrairement à ORACLE dans les comparaisons lorsque l'on a des NULLS,	*/
/* ils doivent nécessairement être considérés comme inférieurs à toute autre*/
/* valeur. Sinon les recherches risquent de ne pas aboutir.					*/
/* On a donc:																*/
/* NULL <  VALEUR qq soit valeur											*/
/* NULL <> VALEUR qq soit valeur											*/
/* NULL  = NULL.															*/
/*																			*/
/****************************************************************************/
int	StdYCmp(AVLT *avl, void **st1, void **st2)
{
	int			c, Idxi;
	long		*vlongc, *vlongp;
	double		*vdoubc, *vdoubp;
	char		*vcharc, *vcharp;
	void		*vvoidc, *vvoidp;
	int			compare, sens;
	UTI_TYPI	*fmt;
	int			*tbpos;
	int			*modif;
	int			nelt;
	
	fmt		=	avl->fmt;
	tbpos	=	avl->tbpos;
	modif	=	avl->modif;
	nelt	=	avl->nelt;

	for (c = 0; c < nelt; c++){
		/* ------------------------------------------------------------ */
		/* L'index du champ dans la structure de lecture à comparer est	*/
		/* maintenant tbpos[c], car nous avons unclu un tableau de		*/
		/* modifiers qui peremet de CODER des ASC, DESC, [, ]  .		*/
		/* ------------------------------------------------------------ */
		Idxi	=	tbpos[c];
		sens	=	modif[c];

		vvoidc	=	st2[Idxi];
		vvoidp	=	st1[Idxi];
		/* ---------------------------------------------------------------- */
		/* Lorsque l'ojn a un des 2 pointeur non renseignés on fait une		*/
		/* simple comparaison de pointeurs et no de valeur pointée: ainsi	*/
		/* on respecte la règle ennoncée dans la decription de la fonction.	*/
		/* ---------------------------------------------------------------- */
		if ((( vvoidc)  && (!vvoidp)) || (( vvoidp)  && (!vvoidc))){
			if (vvoidc > vvoidp){
				switch (sens){
					case	ASC:
						return	SYNCSUP;
					break;
					case	DESC:
						return SYNCINF;
					break;
					case	BINF:
						if (avl->MODE	==	AVLFIND){
							continue;
						}else{
							return	SYNCSUP;
						}
					break;
					case	BSUP:
						return SYNCSUP;
					break;

					default:
					break;
				}
			}else if (vvoidc < vvoidp){
				switch (sens){
					case	ASC:
						return	SYNCINF;
					break;
					case	DESC:
						return SYNCSUP;
					break;
					case	BINF:
						return SYNCINF;
					break;
					case	BSUP:
						if (avl->MODE	==	AVLFIND){
							continue;
						}else{
							return	SYNCINF;
						}
					break;

					default:
					break;
				}
			}
		}
		/* ---------------------------------------------------------------- */
		/* 2 NULLs <=> NULL égal NULL:										*/
		/* ---------------------------------------------------------------- */
		if ((!vvoidp)  && (!vvoidc)) continue;

		/* ---------------------------------------------------------------- */
		/* Comparaison du champ n° c:										*/
		/* Les types sont normalement les mêmes:							*/
		/* ---------------------------------------------------------------- */
		switch(fmt[Idxi].Type){
			case ORA_INT:
				vlongc	=	(long*)(vvoidc);
				vlongp	=	(long*)(vvoidp);
				/* -------------------------------------------------------- */
				/* Comparaison:												*/
				if ((*vlongc) > (*vlongp)){
					/* ---------------------------------------------------- */
					/* Retour en fonction des modifiers:					*/
					/* ---------------------------------------------------- */
					switch (sens){
						case	ASC:
							return	SYNCSUP;
						break;
						case	DESC:
							return SYNCINF;
						break;
						case	BINF:
							if (avl->MODE	==	AVLFIND){
								continue;
							}else{
								return	SYNCSUP;
							}
						break;
						case	BSUP:
							return SYNCSUP;
						break;
						default:
						break;
					}
				}else if ((*vlongc) < (*vlongp)){
					/* ---------------------------------------------------- */
					switch (sens){
						case	ASC:
							return	SYNCINF;
						break;
						case	DESC:
							return	SYNCSUP;
						break;
						case	BINF:
							return	SYNCINF;
						break;
						case	BSUP:
							if (avl->MODE	==	AVLFIND){
								continue;
							}else{
								return	SYNCINF;
							}
						break;
						default:
						break;
					}
				}else if ((*vlongc) == (*vlongp)){
					/* -------------------------------------------------------- */
					/* Cas particulier: comme borne sup [, si on a égalité		*/
					/* sur valeur recherchée et BSUP, il ne faut pas contninuer	*/
					/* ce qui renverrait SYNCHRO, mais considérer que BSUP n'est*/
					/* pas asez grande. Il faut donc retourner SYNCINF pour		*/
					/* trouver le prochain intervalle avec [ valeur [.			*/
					/* -------------------------------------------------------- */
					if ((sens == BSUP) && (avl->MODE == AVLFIND)){
						return SYNCINF;
					}
				}
			break;
			case ORA_FLO:
				vdoubc	=	(double*)(vvoidc);
				vdoubp	=	(double*)(vvoidp);

				if ((*vdoubc) > (*vdoubp)){
					/* ---------------------------------------------------- */
					switch (sens){
						case	ASC:
							return	SYNCSUP;
						break;
						case	DESC:
							return	SYNCINF;
						break;
						case	BINF:
							if (avl->MODE	==	AVLFIND){
								continue;
							}else{
								return	SYNCSUP;
							}
						break;
						case	BSUP:
							return	SYNCSUP;
						break;
						default:
						break;
					}
				}else if ((*vdoubc) < (*vdoubp)){
					/* ---------------------------------------------------- */
					switch (sens){
						case	ASC:
							return	SYNCINF;
						break;
						case	DESC:
							return	SYNCSUP;
						break;
						case	BINF:
							return	SYNCINF;
						break;
						case	BSUP:
							if (avl->MODE	==	AVLFIND){
								continue;
							}else{
								return	SYNCINF;
							}
						break;
						default:
						break;
					}
				}else if ((*vdoubc) == (*vdoubp)){
					/* -------------------------------------------------------- */
					/* Cas particulier: comme borne sup [, si on a égalité		*/
					/* sur valeur recherchée et BSUP, il ne faut pas contninuer	*/
					/* ce qui renverrait SYNCHRO, mais considérer que BSUP n'est*/
					/* pas asez grande. Il faut donc retourner SYNCINF pour		*/
					/* trouver le prochain intervalle avec [ valeur [.			*/
					/* -------------------------------------------------------- */
					if ((sens == BSUP) && (avl->MODE == AVLFIND)){
						return SYNCINF;
					}
				}
			break;
			case ORA_STR:
				vcharc	=	(char*)(vvoidc);
				vcharp	=	(char*)(vvoidp);
				if ((compare = stricmp(vcharc, vcharp)) > 0){
					/* ---------------------------------------------------- */
					switch (sens){
						case	ASC:
							return	SYNCSUP;
						break;
						case	DESC:
							return	SYNCINF;
						break;
						case	BINF:
							if (avl->MODE	==	AVLFIND){
								continue;
							}else{
								return	SYNCSUP;
							}
						break;
						case	BSUP:
							return	SYNCSUP;
						break;
						default:
						break;
					}
				}else if ((compare = stricmp(vcharc, vcharp)) < 0){
					/* ---------------------------------------------------- */
					switch (sens){
						case	ASC:
							return	SYNCINF;
						break;
						case	DESC:
							return	SYNCSUP;
						break;
						case	BINF:
							return	SYNCINF;
						break;
						case	BSUP:
							if (avl->MODE	==	AVLFIND){
								continue;
							}else{
								return	SYNCINF;
							}
							continue;
						break;
						default:
						break;
					}
				}else if ((compare = stricmp(vcharc, vcharp)) == 0){
					/* -------------------------------------------------------- */
					/* Cas particulier: comme borne sup [, si on a égalité		*/
					/* sur valeur recherchée et BSUP, il ne faut pas contninuer	*/
					/* ce qui renverrait SYNCHRO, mais considérer que BSUP n'est*/
					/* pas asez grande. Il faut donc retourner SYNCINF pour		*/
					/* trouver le prochain intervalle avec [ valeur [.			*/
					/* -------------------------------------------------------- */
					if ((sens == BSUP) && (avl->MODE == AVLFIND)){
						return SYNCINF;
					}
				}
			break;
			default:
			break;
		}
	}
	/* Si on est pas sorti avant, c'est que c'est sychro:	*/
	return SYNCHRO;
}
/****************************************************************************/
/* 116) MajRel().															*/
/* On procède à la 1ere lecture/initialisation des flags de synchro.		*/
/****************************************************************************/
int MajRel (UTI_SYNC *Sy)
{
	int		s, j;
	
	/* Une fois lue chaque source (les structures associées sont chargées)  */
	/* on appelle chacune des fonctions de comparaison pour renseigner les  */
	/* flags.																*/
	for (s = 0; s < Sy->ns; s++){
		for (j = s+1; j < Sy->ns; j++){
			if (Sy->SyState[s] == FIN){
				/* s est fini=> on considère s>j pour continuer à fetcher j:*/
				Sy->IsSync[s][j] = SYNCSUP;
				Sy->IsSync[j][s] = SYNCINF;
				/* On ne peut comparer les 2 sources du fait quer s finie	*/
				/* on force j<s et on passe au couple suivant:				*/
				continue;
			}
			if (Sy->SyState[j] == FIN){
				/* j est fini=> on considère j>s pour continuer à fetcher s:*/
				Sy->IsSync[s][j] = SYNCINF;
				Sy->IsSync[j][s] = SYNCSUP;
				/* On ne peut comparer les 2 sources du fait quer j finie	*/
				/* on force j>s et on passe au couple suivant:				*/
				continue;
			}
			/* On a le droit de comparer que si 2 sources ne sont pas finies*/
			Sy->IsSync[s][j] = (*Sy->TbCmpS[s][j])(Sy, s, j);

			/* Les autres champs sont déduits par symétrie:					*/
			/* si la source a est inférieure à la source b,					*/
			/* la source b est nécessairement suppérieure à la				*/
			/* source a.													*/
			switch (Sy->IsSync[s][j]){
				case    SYNCHRO:
					Sy->IsSync[j][s] = SYNCHRO;
					break;
				case    SYNCSUP:
					Sy->IsSync[j][s] = SYNCINF;
					break;
				case    SYNCINF:
					Sy->IsSync[j][s] = SYNCSUP;
					break;
				default:
					break;
			}
		}
	}
	return OK;
}
/****************************************************************************/
/* 117) SyncInit().															*/
/* On procède à la 1ere lecture/initialisation des flags de synchro.		*/
/****************************************************************************/
DLLSO	int SyncInit(UTI_SYNC *Sy)
{
	int		s, e;
	
	/* On écrit un trace dans le fichier LOG pour mesurer le temps			*/
	/* d'exécution initiale de la lecture. En effet, avant de rapatrier		*/
	/* les lignes, parfois, la première exécution est très longue.			*/
	/* On lit une fois chaque source:										*/
	DSO_Trace(Sy->ToSync[0]->pGen, 2,"Init Synchro 1ère exécution\n");
	
	for (s = 0; s < Sy->ns; s++){
		if ( (Sy->SyState[s] =
			 (*Sy->ToSync[s]->FetchOrRead)(Sy->ToSync[s])) == KO){
			/* Lecture echouée => Ecrire une anomalie et sortir:			*/
			DSO_Erreur(
				Sy->ToSync[0]->pGen,
				"File:%s Line:%d: Erreur init Synchro\n",
				__FILE__,
				__LINE__
			);
			return KO;
		}
	}
	DSO_Trace(
		Sy->ToSync[0]->pGen,
		2,
		"Init Synchro 1ère exécution terminée\n"
	);
	/* On active tous les évènements:										*/
	for (s = 0; s < Sy->ns; s++){
		for (e = 0; e < Sy->NEvts; e++){
			Sy->Events[e].IsActiv = ISACTIV;
			Sy->EvState[Sy->ToSync[s]->poslect][e] = 0;
		}
	}
	/* Mise à jour des relations entre les sources:							*/
	return MajRel(Sy);
}
/****************************************************************************/
/* 118) SyncFindSmall().													*/
/* On recherche l'élément delecture le + petit.								*/
/* il y a au - un elt qui ne possède que des flags <= SYNCHRO.				*/
/****************************************************************************/
int SyncFindSmall(UTI_SYNC *Sy)
{
	short	s, j, cpt;
	short	small = -1;
	
	/* Pour chaque source:													*/
	for (s = 0; s < Sy->ns; s++){
		cpt = 0;
		/* Regarder si la source est inférieure à toutes les autres sources	*/
		for (j = 0; j < Sy->ns; j++){
			if ((Sy->IsSync[s][j] > SYNCHRO) && (s!=j)){
				/* Ce n'est pas le + petit => continuer						*/
				break;
			}else{
				cpt++;
			}
		}
		if (cpt == Sy->ns){
			/* Si tous les éléments sont inférieurs retourner la structure  */
			/* de lecture correspondante au minumum:						*/
			small = s;
			return small;
		}
	}
	return small;
}
/****************************************************************************/
/* 119) SyncReactiv().														*/
/* Reactiver tous les évènements auxquels participe la source small.		*/
/****************************************************************************/
int SyncReactiv(int small, UTI_SYNC *Sy)
{
	short		e, t;
	UTI_EVNT	*evt = NULL;
	
	for (e = 0; e < Sy->NEvts; e++){
		evt = &Sy->Events[e];
		/* Il doit y avoir autant de triplet par évènement que de sources:	*/
		for (t = 0; t < Sy->ns; t++){
			/* Examen du triplet d'evènement:								*/
			if (((  (*(int *)(evt->lsflag[t].est)) == small) ||
				(*((int *)evt->lsflag[t].avec) == small)) &&
				   (evt->lsflag[t].flg!=SYNCNUL))	/* flg: Relation lien	*/
			{
				/* La source participe à l'évènement:						*/
				evt->IsActiv = ISACTIV;
			}
		}
	}
	return OK;
}
/****************************************************************************/
/* 120) Synchronize().														*/
/* La fonction appelle sucessivement les fonctions de comparaison de la		*/
/* structure de lecture maitresse avec les autres structures de lecture et	*/
/* renseigne les indicateurs.												*/
/* Cependant, si on veut faire des synchro ou il n'y a pas vraiment de		*/
/* source maîtresse, on doit dans ce cas déclencher certaines actions		*/
/* lorsque une combinaison donnée de sources sont en synchro. Dans ce cas,	*/
/* il faut que pour chacune des sources on ait une méthode de comparaison	*/
/* avec chacune des autres sources. Dès que l'un des indicateurs de synchro	*/
/* change, on interroge compare l'état courrant à l'un des flags déclenchant*/
/* une action avec:															*/
/* #define SYNCHRO              1											*/
/* #define SYNCINF              0											*/
/* #define SYNCSUP              2											*/
/* dès que l'un des indicateurs passe de SYNCINF à SYNCHRO ou SYNCSUP, on	*/
/* arrête de lire/fetcher la source que l'on était en train de lire, et on	*/
/* recherche à déclencher une des actions.									*/
/* Ensuite, que l'on ait ou non déclenché une action, on passe à la source	*/
/* dont la ligne d'indicateurs est partout < SYNCHRO et on poursuit le		*/
/* processus.																*/
/****************************************************************************/
DLLSO	int Synchronize(UTI_SYNC *Sy)
{
	short		e, t, nok;
	UTI_EVNT	*evt = NULL;
	int			small, s;
	int			ntry;
	int			est, avec, Rel;
	
	/* 1: Regarder si une action est prête à être déclenchée.				*/
	/*    Cela peut être notament le cas initialement si dès la				*/
	/*    première lecture on est bien positionné par rapport à une			*/
	/*    action.															*/
	/* Pour cela, on compare la valeur courrante des flags aux				*/
	/* valeurs déclenchant les évènements.									*/
		/* Par défaut l'evènement de synchro e n'est pas vérifié:			*/
	memset(Sy->EvState, 0, sizeof(Sy->EvState));	/* TOUT FAUX */
	for (e = 0; e < Sy->NEvts; e++){
		/* Comparaison de l'évènement n°e aux flags courrants				*/
		/* Un évènement est un tableau de Sy->ns triplet au maximum			*/
		/* où chaque triplet contient:										*/
		/* - l'indice de la source n°i										*/
		/* - l'indice de la source n°j										*/
		/* - la valeur du flag pour ce couple (SYNCHRO, SYNCINF,			*/
		/*   SYNCSUP).														*/
		evt = &Sy->Events[e];
		nok = 0;

		for (t = 0; t < Sy->ns; t++){
			/* ------------------------------------------------------------ */
			/* Examen du triplet d'evènement:								*/

			/* ------------------------------------------------------------ */
			/* Décomposition des sources pour ne pas alourdir le code:		*/
			/* Ainsi, on lira: n°est Relation n°avec = TRUE|FALSE			*/
			/* Source gauche de la Relation 'flg', vérifiée ou non.			*/
			est		=	*((short *)(evt->lsflag[t].est));
			/* Source droite de la Relation 'flg', vérifiée ou non.			*/
			avec	=	*((short *)(evt->lsflag[t].avec));

			/* Relation évènement colonne n°e et source en ligne n°t.		*/
			/* Les valeurs possibles pour la relation sont les mêmes que	*/
			/* celles définissant la matrice carrée de synchro:				*/
			/* -> SYNCINF=0													*/
			/* -> SYNCHRO=1													*/
			/* -> SYNCSUP=2													*/
			/* -> SYNCNUL=3													*/
			Rel		=	evt->lsflag[t].flg;


			if ((Rel ==	 Sy->IsSync[est][avec]) && (evt->IsActiv)){
				/* Même valeur constatée dans la Synchro en lisant les infos*/
				/* liant les 2 sources, que celle sensée déclencher			*/
				/* l'évènement. On ajoute donc 1 au Total, car il faut que	*/
				/* OUTES les 'nsrc' sources soient dans le même cas pour cet*/
				/* évènement particulier, pour que cela doive le déclencher.*/
				nok++;
				if (nok==Sy->ns){
					/* ---------------------------------------------------- */
					/* Les flags sont identiques (flag courrant pour sources*/
					/* (est,avec) et flag déclencheur d'évènement)			*/
					/* De plus, chacune des conditions (triplets) verifiée	*/
					/* En effet, c'est, du mois pour l'instant un "ET" qui	*/
					/* déclenche l'action, il faut que chacune des relations*/
					/* entre les sources de lecture soit vérifiée.			*/
					/* Par la suite, on pourra envisager des conditions de	*/
					/* déclenchement plus complexs du style:				*/
					/* "(1 SYNC 2)ET((2 SYNC 3)OU((3 SYNC 4) ET (3 INF 2)))"*/
					/* ce qui est très puissant et devient très facile à	*/
					/* programmer alors que ça aurait été très long			*/
					/* et compliqué sans cet outil générique.				*/
					
					/* donc on déclenche l'action correspondante:			*/
					if  ((evt->DoEvnt) &&
						 ((*evt->DoEvnt)(Sy) == KO)){
						/* Ecrire anomalie et arreter:						*/
						/* Il est important de ne pas oublier de programmer */
						/* un retour KO en cas d'erreur, afin que cela soit	*/
						/* détecté et pris en charge pour sortir et arrêter	*/
						/* si nécessaire le traitement.						*/
						DSO_Erreur(
							Sy->ToSync[0]->pGen,
							"Erreur CallbackSynchro  line:%d\n",
							__LINE__
						);
						return KO;
					}
					/* Indiquer que l'évènement n° e est vérifié:			*/
					for (s = 0; s < Sy->ns; s++){
						Sy->EvState[Sy->ToSync[s]->poslect][e] = 1;
					}
					/* Desactiver évènement dont on vient d'exécuter action	*/
					evt->IsActiv = INACTIV;
				}
				/* On continue à la recherche d'autres évènements:			*/
			}
		}
	}
	/* Recherche du plus petit élément qui sera le premier lu en vue de la	*/
	/* prochaine réévaluation. On part toujours de la gauche (+ petit indice*/
	/* si il y a égalité des sources (le maître est à gauche).				*/
	small = SyncFindSmall(Sy);
	if (small < 0){
		/* Ecrire une anomalie et sortir: il doit y avoir un + petit.		*/
		return KO;
	}
	/* On va lire small: mais avant, on compute les Rupt: en effet, à la	*/
	/* lecture d'avant on a sauvé pour la dernière fois dans SDat, si on	*/
	/* était synchro. Ici on vient de réévaluer les évènements et on		*/
	/* s'apprète à lire la source suivante: c'est donc le momment de faire	*/
	/* la rupture.															*/
	for (e = 0; e < Sy->NEvts; e++){
		/* Lancer  les éventuelles action des évènements de ruptures associé*/
		for (s = 0; s < Sy->ns; s++){
			if (Sy->EvState[Sy->ToSync[s]->poslect][e]){
				if (ComputeRupt(Sy->ToSync[s], e) == KO) return KO;
			}
		}
	}
	/* Si la synchro (ou autres evènements étaient déjà prèts) il ont étés	*/
	/* exécutés, on peut maintenant continuer à lire en commencant par la	*/
	/* source inférieure (càd celle qui est < à toutes les autres).			*/
	/* On fetche ou lit le fichier source:									*/
	if ( (Sy->SyState[small] =
		 (*Sy->ToSync[small]->FetchOrRead)(Sy->ToSync[small])) == KO){
		/* Lecture echouée => Ecrire une anomalie et sortir:				*/
		return KO;
	}else{
		Sy->lastsource = small;
	}
	/* Reste à voir où l'on va mettre et comment on va gérer le contrôle	*/
	/* de tri des données dans le cas où l'on a une synchro mais sans		*/
	/* le cas ou on a les 2 étant parfaitement géré maintenant.				*/
	if (Sy->SyState[small] == FIN){
		/* Là on a vraiment plus rien à lire:								*/
		/* En effet si on arrive là c'est qu'on a lu la derniere			*/
		/* ligne MAITRE et que l'esclave est > au MAITRE: on a donc			*/
		/* plus de synchro a trouver ni d'evnt MAITRE<ESCLAVE.				*/
		
		/* C'est la fin: on compute les ruptures qu'il y ait ou non			*/
		/* les évènements de synchro, car de toute manière les données de	*/
		/* ruptures  dépendent de la donnée précédente qui elle est en		*/
		/* PHASE! (en fait cela revient à vider la dernière rupture:		*/
		for (e = 0; e < Sy->NEvts; e++){
			/* Lancer  les éventuels évènements de ruptures associé			*/
			if (ComputeRupt(Sy->ToSync[small], e) == KO) return KO;
		}
		for (ntry = 0; ntry < Sy->ns; ntry++){
			if (Sy->SyState[ntry] != FIN) break;
		}
		if (ntry == Sy->ns){
			/* Fin de la synchro: toutes les sources sont en FIN			*/
			return FIN;
		}
	}
	/* Mise à jour des relations entre les sources après la lecture:		*/
	MajRel(Sy);
	/* Recherche des évènements à réactiver:								*/
	/* tous les évènements pour lesquels cette source possède				*/
	/* un flag différent de SYNCNUL seront réactivés.						*/
	SyncReactiv(small, Sy);
	return OK;
}
/****************************************************************************/
/* 121) DeleteListe().														*/
/****************************************************************************/
DLLSO	void DeleteListe(UTI_LST *lst, void *data)
{
	while (lst->nb){
		DelFirst(lst, data);
	}
}
/****************************************************************************/
/* 122) DelFirst().															*/
/****************************************************************************/
DLLSO	void DelFirst(UTI_LST *lst, void *data)
{
	UTI_CEL *fst    =       lst->first;
	if (fst){
		if (fst->next){
			fst->next->prec = NULL;
		}
		lst->first = fst->next;
		(*lst->dell)(fst, data);
		free(fst);
		lst->nb--;
	}
	return;
}
/****************************************************************************/
/* 123) DelOne().															*/
/****************************************************************************/
DLLSO	void DelOne(UTI_LST *lst, UTI_CEL *elt, void *data)
{
	if (elt){
		if (elt->next){
			elt->next->prec = elt->prec;
		}else{
			lst->last = elt->prec;
		}
		if (elt->prec){
			elt->prec->next = elt->next;
		}else{
			lst->first = elt->next;
		}
		(*lst->dell)(elt, data);
		free(elt);
		lst->nb--;
	}
	return;
}
/****************************************************************************/
/* 124) Detach().															*/
/****************************************************************************/
DLLSO	void Detach(UTI_LST *lst, UTI_CEL *elt)
{
	if (elt->prec) elt->prec->next = elt->next; else lst->first = elt->next;
	if (elt->next) elt->next->prec = elt->prec; else lst->last  = elt->prec;
	elt->prec = elt->next = NULL;
	lst->nb--;
	return;
}
/****************************************************************************/
/* 125) NewListV().															*/
/****************************************************************************/
DLLSO	UTI_LST *NewListV( )
{
	UTI_LST *lst = (UTI_LST *)calloc(1, sizeof(UTI_LST));
	lst->fill = StdFillO;
	lst->dell = StdDellO;
	lst->find = StdFindO;
	return lst;
}
/****************************************************************************/
DLLSO	UTI_LST *NewListA( )
{
	UTI_LST *lst = (UTI_LST *)calloc(1, sizeof(UTI_LST));
	lst->fill = StdFillO;
	lst->dell = AVLDellO;
	lst->find = StdFindO;
	return lst;
}
/****************************************************************************/
/* 126) NewListF().															*/
/****************************************************************************/
DLLSO	UTI_LST *NewListF( PTR_FILL_OBJ fillO, PTR_DELL_OBJ dellO, PTR_FIND_OBJ findO )
{
	UTI_LST *lst = (UTI_LST *)calloc(1, sizeof(UTI_LST));
	if (lst){
		lst->fill = fillO;
		lst->dell = dellO;
		lst->find = findO;
	}
	return lst;
}
/****************************************************************************/
/* 127) AppendCelO().														*/
/****************************************************************************/
DLLSO	UTI_CEL *AppendCelO( PTR_FILL_OBJ fillO, void *data, UTI_LST *lst)
{
	UTI_CEL *newc = (UTI_CEL *)calloc(1, sizeof(UTI_CEL));
	if (newc){
		(*fillO)(newc, data);
		/* Ajout de la cellule: */
		if (lst->last) lst->last->next = newc;
		if (!lst->nb){
			lst->first = newc;
		}else{
			newc->prec = lst->last;
		}
		lst->last = lst->cur = newc;
		lst->nb++;
	}
	return newc;
}
/****************************************************************************/
/* Destruction de la dernière cellule										*/
/* Si c'est la seule cellule on renvoie NULL, sinon on renvoie le nouveau	*/
/* 'last' ou l'ancien 'prec'.												*/
/****************************************************************************/
DLLSO	UTI_CEL*	DelLastCelO(PTR_DELL_OBJ dellO, void *data, UTI_LST *lst)
{
	UTI_CEL	*last	=	(UTI_CEL *)lst->last, *prec;
	if (last){
		/* destruction de l'objet porté avec la méthode souhaitée			*/
		prec	=	last->prec;
		(*dellO)(last, data);
		/* Retrait de la cellule:	*/
		if (prec){
			prec->next	=	NULL;
			lst->last=	prec;
		}else{
			lst->first	=	NULL;
		}
		lst->nb--;
	}else{
		return NULL;
	}
	return prec;
}
/****************************************************************************/
/* 128) InsBef().															*/
/* Création d'une cellule avec pour contenant void*data						*/
/* une fois crée, cette cellule est insérée AVANT la cellule 'bef' dans la	*/
/* liste 'list'.															*/
/* Une fois terminé, on renvoie la cellule crée.							*/
/****************************************************************************/
DLLSO	UTI_CEL	*InsBef(UTI_LST *list, UTI_CEL *bef, void *dat)
{
	UTI_CEL *newcel = (UTI_CEL *)calloc(1, sizeof(UTI_CEL));
	newcel->data = dat;
	
	if (bef->prec){
		bef->prec->next = newcel;
		newcel->prec    = bef->prec;
		newcel->next    = bef;
		bef->prec       = newcel;
	}else{
		bef->prec       =       newcel;
		newcel->next    =       bef;
		newcel->prec    =       NULL;
		list->first     =       newcel;
	}
	list->nb++;
	return newcel;
}
/****************************************************************************/
/* 129) InsAft().															*/
/* Création d'une cellule avec pour contenant void*data						*/
/* une fois crée, cette cellule est insérée APRES la cellule 'bef' dans la	*/
/* liste 'list'.															*/
/* Une fois terminé, on renvoie la cellule crée.							*/
/* Création d'une cellule avec pour contenant void*data						*/
/* une fois crée, cette cellule est insérée AVANT la cellule 'bef' dans la	*/
/* liste 'list'.															*/
/* Une fois terminé, on renvoie la cellule crée.							*/
/****************************************************************************/
DLLSO	UTI_CEL	*InsAft(UTI_LST *list, UTI_CEL *aft, void *dat)
{
	UTI_CEL *newcel =       (UTI_CEL *)calloc(1, sizeof(UTI_CEL));
	newcel->data    =       dat;
	
	if (aft->next){
		aft->next->prec =       newcel;
		newcel->next    =       aft->next;
		newcel->prec    =       aft;
		aft->next               =       newcel;
	}else{
		aft->next       =       newcel;
		newcel->prec    =       aft;
		newcel->next    =       NULL;
		list->last              =       newcel;
	}
	list->nb++;
	return newcel;
}
/****************************************************************************/
/* 130) StdDellO().															*/
/* Effacement d'une structure standarde, à partir d'un void *dat qui est	*/
/* une structure de lecture.												*/
/****************************************************************************/
DLLSO	int StdDellO(UTI_CEL* newcel, void *data)
{
	int		i, *nchp = (int *)data;
	void    **dat;
	
	/* On alloue la place:                  */
	dat = (void **)newcel->data;
	/* On teste avant tout si dat est non NULL:								*/
	/* En effet, dans le cas des structures de lectures liées à des			*/
	/* listes mémoire, lors de l'appel a UtiLectDelete(), on a fait			*/
	/* un free du tampon et de ses champs. OR, ce tampon correspond			*/
	/* à la dernière pseudoi structure lue, ce qui fait qu'on a en			*/
	/* fait déjà libéré la dernière pseudo structure de la liste qui		*/
	/* est donc susceptible d'être à NULL.									*/
	/* Pour se prémunir de tout problème, il suffit alors avant de			*/
	/* libérer le champ dat de la Cellule, de vérifier si il n'est			*/
	/* pas déjà à NULL.														*/
	if (!dat){
		return OK;
	}
	for (i = 0; i < *nchp; i++){
		if (dat[i]){
			free(dat[i]);
			dat[i]  =       NULL;
		}
	}
	if (dat){
		free(dat);
		dat     =       NULL;
	}
	return  OK;
}
/****************************************************************************/
/* 131) LstDellO().															*/
/* CallBack de destruction pour Liste de listes.							*/
/****************************************************************************/
DLLSO	int LstDellO(UTI_CEL* newcel, void *data)
{
	UTI_LST *dat;
	
	dat = (UTI_LST *)newcel->data;
	if (!dat){
		return OK;
	}
	DeleteListe (dat, data);
	if (dat){
		free(dat);
		dat = NULL;
	}
	return  OK;
}
/****************************************************************************/
DLLSO	int NodeDellO(UTI_CEL* newcel, void *data)
{
	NODE	*node = (NODE *)newcel->data;
	UTI_LST	*dat;

	dat	=	(UTI_LST *)node->lsdata;
	if (!dat){
		return OK;
	}

	/* Effacer le dernier élément avec la méthode StdDellO car le 2nd et	*/
	/* dernier élément de la liste 'dat' est la pseudo structure associée à	*/
	/* l'offfset du fichier temporaire donc le FNODE est en 1ère position	*/
	/* dabs la liste 'dat'													*/
	/* le data devrait être un 'int' constenant le nombre de pointeurs de la*/
	/* pseudo-structure.													*/
	DelLastCelO(StdDellO, data, dat);

	DeleteListe (dat, NULL);
	if (dat){
		free(dat);
		node->lsdata	=	NULL;
	}
	return	OK;
}
/****************************************************************************/
/* 132) CopyPseudoStru().													*/
/* Effectue la copie de la pseudo-structure courante de 'l' et renvoie le	*/
/* resultat dans un pointeur.												*/
/****************************************************************************/
DLLSO	void **CopyPseudoStru(UTI_LECT *l)
{
	int		i, nchp = l->NfmtI;
	UTI_TYPI	*fmti;
	void		**dat, *dati;
	
	dat = (void **)calloc(nchp, sizeof(void *));
	for (i = 0; i < nchp; i++){
		fmti = &l->FmtI[i];
		dati = l->Data[l->Curline][i];
		/* On doit tester la nullité de la donnée fétchéee car NULL			*/
		/* Dans ORACLE donne un pointeur NULL en C:							*/
		if (dati){
			dat[i] = calloc(fmti->Lng, 1);
			if (fmti->Type != ORA_STR){
				memcpy(dat[i], dati, fmti->Lng);
			}else{
				strcpy((char *)dat[i], (char *)dati);
			}
		}
	}
	return dat;
}
/****************************************************************************/
/* 133) StdFillO().															*/
/* Copie d'une structure standarde, à partir d'un void *dat qui est une		*/
/* structure de lecture.													*/
/****************************************************************************/
DLLSO	int StdFillO(UTI_CEL* newcel, void *data)
{
	UTI_LECT	*l = (UTI_LECT *)data;
	
	/* On alloue la place: */
	newcel->data = CopyPseudoStru(l);
	return OK;
}
/****************************************************************************/
/* 134) SmplFillO().														*/
/* Méthode simple d'ajout d'une donnée dans une cellule de liste chaînée.	*/
/* ICI, contrairement aux listes dédiées à supporter les structures de		*/
/* stockage des données SGBD/Fichiers, on se contente de renseigner le champ*/
/* data de la cellule comme pointeur sur l'objet à stocker.					*/
/* à la libération de la cellule, on se contentera de faire un:				*/
/* free(cel->data).															*/
/****************************************************************************/
DLLSO	int SmplFillO(UTI_CEL* newcel, void *data)
{
	newcel->data = data;
	return OK;
}
/****************************************************************************/
/* 135) SmplDellO().														*/
/* Effacement de la donnée associée à une cellule. ICI, contrairement aux	*/
/* listes stockant des données formattées comme les structures d'accès aux	*/
/* SGBD/FICHIERS, on se contente de libérer la mémoire du pointeur data de	*/
/* la cellule.																*/
/****************************************************************************/
DLLSO	int SmplDellO(UTI_CEL* newcel, void *data)
{
	/* Remarque: le paramêtre data n'est pour l'instant pas utilisé dans ce */
	/* genre de liste. Il est cependant nécessaire dans d'autres types de   */
	/* listes.																*/
	if (newcel->data){
		free(newcel->data);
		newcel->data    =       NULL;
	}
	return  OK;
}
/****************************************************************************/
/* 136) TaskDellO().														*/
/* Destruction de cellule adaptée au type UTI_TASK.							*/
/* Le pointeur paramêtre void *data, sert à passer l'adresse de la structure*/
/* pGen, qui permettra ainsi avant de détruire l'objet, d'écrire si besoin	*/
/* un rapport d'activité dans le fichier de sortie de LOG.					*/
/* De plus, avant destruction, la fonction UTI_EndTask(..) sera appellée,	*/
/* permettant ainsi de calculer l'ellapsed...								*/
/****************************************************************************/
DLLSO	int TaskDellO(UTI_CEL* newcel, void *data)
{
        UTI_TASK        *taski;
        DSO_xGen        *pGen   =       (DSO_xGen *)data;

        /* Remarque: le paramêtre data n'est pour l'instant pas utilisé dans ce */
        /* genre de liste. Il est cependant nécessaire dans d'autres types de   */
        /* listes.                                                                                                                              */
        if (newcel->data){
                taski   =       (UTI_TASK *)newcel->data;
                UTI_EndTaskAddr(pGen, taski);
                free(newcel->data);
                newcel->data    =       NULL;
        }
        return  OK;
}
/****************************************************************************/
/* 137) SmplFindO().														*/
/* Fonction de recherche d'un objet dans une liste simple et générique:		*/
/* ICI, contrairement aux listes stockant des données formattées comme les	*/
/* structures d'accès aux SGBD/FICHIERS, on se contente de libérer la		*/
/* mémoire du pointeur data de la cellule.									*/
/* Pour se faire, on se contentera d'effectuer une comparaison octets par	*/
/* octets gràce à la fonction memcmp().										*/
/* Dans le cas présent, on CASTera UTI_LECT* en void* qui correspondera au	*/
/* bloc mémoire à rechercher. Les paramètres optionnels ne seront pour		*/
/* l'instant pas utilisés. Cependant, on pourra peut être ultérieurement,	*/
/* leur trouver une utilité quelquonque.									*/
/****************************************************************************/
DLLSO	UTI_CEL *SmplFindO(UTI_TYPI *l, short unused, UTI_LST *lst, ...)
{
	UTI_CEL		*ci, *CelRet = NULL;
	void		*ToSearch;
	long		*nb;
	va_list		Marker;
	
	va_start (Marker, lst);
	nb = va_arg(Marker, long *);
	if (!nb) return NULL;                           /* Erreur:				*/
	va_end   (Marker);
	
	ToSearch	= (void *)l;
	ci			= lst->cur;
	while (ci){
		if (!memcmp( ToSearch, ci->data, *nb)){
			/* Ok on a trouvé: */
			CelRet = ci;
			break;
		}
		ci = ci->next;
	}
	return CelRet;
}
/****************************************************************************/
/* 138) TaskFindO().														*/
/* Listes dédiés au type UTI_TASK											*/
/****************************************************************************/
DLLSO	UTI_CEL *TaskFindO(UTI_TYPI *l, int unused, UTI_LST *lst, ...)
{
	UTI_CEL		*ci,	*CelRet = NULL;
	char		*taskname;
	va_list		Marker;
	UTI_TASK	*taski;
	
	va_start (Marker, lst);
	va_end   (Marker);
	taskname	= (char *)l;
	ci			= lst->cur;
	while (ci){
		taski = (UTI_TASK *)ci->data;
		if (!stricmp( taskname, taski->TaskName)){
			/* Ok on a trouvé:              */
			CelRet = ci;
			break;
		}
		ci = ci->next;
	}
	return CelRet;
}
/****************************************************************************/
/* 139) AppendCelS().														*/
/* Ajout d'une cellule en fin de liste avec la méthode "callback" standarde	*/
/****************************************************************************/
DLLSO	UTI_CEL *AppendCelS( void *data, UTI_LST *lst)
{
	UTI_CEL *newc = (UTI_CEL *)calloc(1, sizeof(UTI_CEL));
	if (newc){
		(*lst->fill)(newc, data);
		/* Ajout de la cellule: */
		if (lst->last) lst->last->next = newc;
		if (!lst->nb){
			lst->first = newc;
		}else{
			newc->prec = lst->last;
		}
		lst->last = lst->cur = newc;
		lst->nb++;
	}
	return newc;
}
/****************************************************************************/
/* 139 bis) FromClause().													*/
/* Génération d'un début de requête standard SELECT col1, ..coln FROM table	*/
/****************************************************************************/
DLLSO	char *GenFromClause(
			DSO_xGen	*pGen,
			char		*owner,
			char		*tabfr,
			char		*userfr,
			char		*pwdfr,
			char		*bdfr,
			char		*date_format,
			char		*Where)
{
	UTI_TABLE	*TableFrom;
	char		*RqFrom;
	UTI_COL		*ci;
	UTI_CEL		*curcel;
	char		Rname[50];
	
	/* Récupération de la decription des colonnes afin de pé-traiter les	*/
	/* différences de formats inter serveurs:								*/
	if (!(TableFrom = DescTable(pGen, tabfr, owner, userfr, pwdfr, bdfr))){
		return NULL;
	}
	/* Recherche des colonnes de type DATE et génération de requête SELECT  */
	/* et de la requête INSERT:												*/
	sprintf(Rname, "SEL%s", tabfr);
	RqFrom	=	(char *)calloc(STBIG, sizeof(char));
	strcpy(RqFrom, "SELECT ");
	curcel = TableFrom->LstCols->first;
	/* Parcour des colonnes:	*/
	while (curcel){
		ci = (UTI_COL *)curcel->data;
		if (!strcmp(ci->data_type, "DATE")){
			strcat(RqFrom, "TO_CHAR(");
			strcat(RqFrom, ci->column_name);
			strcat(RqFrom, ", ");
			strcat(RqFrom, date_format);
			strcat(RqFrom, ") ");
			strcat(RqFrom, ci->column_name);
		}else{
			strcat(RqFrom, ci->column_name);
		}
		if (curcel->next){
			strcat(RqFrom, ",");
		}else{
			/* ici il ne s'agit pas de placer le FROM tout de suite, puisque*/
			/* l'on a des pseudo colonnes qui suivent.						*/
			/*strcat(RqFrom, " FROM ");										*/
			/*strcat(RqFrom, tabfr);										*/
		}
		curcel = curcel->next;
	}
	strcat(RqFrom, Where);
	/* Destruction de l'objet de type UTI_TABLE qui détruit sa liste ainsi  */
	/* que sa structure de lecture:											*/
	DelInfosTable(TableFrom);
	return RqFrom;;
}

/****************************************************************************/
/* 140) CopyTableInterServer().												*/
/* Transfert d'une table d'une base vers une autre automatiquement.			*/
/* La requête est générée automatiquement en tenant compte du fait que les	*/
/* formats de date peuvent différer selon les serveurs.						*/
/* C'est la table FROM qui dicte la liste des colonnes, les colonnes de TO	*/
/* doivent avoir le même nombre, ordre et type (si ce n'est les mêmes noms)	*/
/*																			*/
/* Format: format de date lorsque l'on a plus qu'une simple date mais aussi	*/
/* les heures minsutes, secondes ... par defaut: DD-MM-RRRR					*/
/****************************************************************************/
int CopyTableInterServer(
			DSO_xGen	*pGen,
			char		*owner,
			char		*tabfr,
			char		*userfr,
			char		*pwdfr,
			char		*bdfr,
			char		*tabto,
			char		*userto,
			char		*pwdto,
			char		*bdto,
			char		*Where,
			char		*Format)
{
	UTI_TABLE	*TableFrom;
	char		RqFrom[STBIG], RqInto[STBIG];
	UTI_LECT	*l1, *l2;	/* Objets de lecture */
	int			Retour;
	UTI_COL		*ci;
	UTI_CEL		*curcel;
	char		Wname[50], Rname[50], Dfmt[50];
	
	if (Format){
		strcpy(Dfmt, Format);
	}else{
		strcpy(Dfmt, "'DD-MM-RRRR'");
	}
	/* Récupération de la decription des colonnes afin de pé-traiter les	*/
	/* différences de formats inter serveurs:								*/
	if (!(TableFrom = DescTable(pGen, tabfr, owner, userfr, pwdfr, bdfr))){
		DSO_Erreur(pGen,
			"Erreur: %d: %s. Impossible de décrire la table %s.\n",
			__LINE__, __FILE__, tabfr);
		return KO;
	}
	/* Recherche des colonnes de type DATE et génération de requête SELECT  */
	/* et de la requête INSERT:												*/
	sprintf(Wname, "INS%s", tabto);
	sprintf(Rname, "SEL%s", tabfr);
	strcpy(RqFrom, "SELECT ");
	sprintf(RqInto, "INSERT INTO %s VALUES(", tabto);
	curcel = TableFrom->LstCols->first;
	
	while (curcel){
		ci = (UTI_COL *)curcel->data;
		if (!strcmp(ci->data_type, "DATE")){
			strcat(RqFrom, "TO_CHAR(");
			strcat(RqFrom, ci->column_name);

			strcat(RqFrom, ", "); strcat(RqFrom, Dfmt); strcat(RqFrom, ") ");
			/*strcat(RqFrom, ", 'DD-MM-RRRR') ");*/
			strcat(RqFrom, ci->column_name);
			strcat(RqInto, "TO_DATE(");
			strcat(RqInto, ":");
			strcat(RqInto, Rname);
			strcat(RqInto, "#");
			strcat(RqInto, ci->column_name);

			strcat(RqInto, ", "); strcat(RqInto, Dfmt); strcat(RqInto, ") ");
			/*strcat(RqInto, ",'DD-MM-RRRR')");*/
		}else{
			strcat(RqFrom, ci->column_name);
			strcat(RqInto, ":");
			strcat(RqInto, Rname);
			strcat(RqInto, "#");
			strcat(RqInto, ci->column_name);
		}
		if (curcel->next){
			strcat(RqFrom, ",");
			strcat(RqInto, ",");
		}else{
			strcat(RqFrom, " FROM ");
			strcat(RqFrom, tabfr);
			strcat(RqInto, ")");
		}
		/* Ajouter la colonne ou le TO_CHAR(date, 'DD-MM-RRRR') dans la		*/
		/* partie SELECT:													*/
		/* Ajouter la colonne ou le TO_DATE(date, 'DD-MM-RRRR') dans la		*/
		/* partie VALUES:													*/
		curcel = curcel->next;
	}
	strcat(RqFrom, Where);
	/* Destruction de l'objet de type UTI_TABLE qui détruit sa liste ainsi  */
	/* que sa structure de lecture:											*/
	DelInfosTable(TableFrom);
	
	/* Création de la structure de lecture FROM:                                                    */
	Retour = UtiLectCreateFAuto(
		userfr, pwdfr, bdfr,
		&l1, pGen,
		RqFrom,
		Rname
	);
	if (Retour != OK){
		DSO_Erreur(pGen, "Erreur:%s: %d: impossible de récupérer les infos FROM:%s", __FILE__, __LINE__, RqFrom);
		return KO;
	}
	/* Structure d'écriture sur table ENCOUR associée au données lues sur l1*/
	Retour = UtiWriteCreateFAuto(
                userto, pwdto, bdto,
                &l2, pGen,
                RqInto,
                Wname);
	if (Retour != OK) return KO;
	/* Lecture de la source puis écriture avec Bind et Buffer:				*/
	do{
		Retour = l1->FetchOrRead(l1);
		if (UtiWrite(l2, -1, Retour) == KO) return KO;
	}while (Retour == OK);
	/* Si on veut pouvoir faire de multiples copies de tables c'est aussi	*/
	/* bien de libérer les curseurs:										*/
	UtiLectDelete(l1);
	UtiLectDelete(l2);
	return Retour;
}
/****************************************************************************/
/* 141) GetTableCol().														*/
/* Récupération de la structure d'une colonne. On passe en entrée un		*/
/* pointeur sur un UTI_TABLE alloué et chargé par DescTable, ainsi que le	*/
/* Nom de la colonne. La fonction renvoie alors un pointeur sur un UTI_COL	*/
/* Renseigné ou NULL si la colonne n'existe pas.							*/
/****************************************************************************/
DLLSO	UTI_COL *GetTableCol(DSO_xGen   *pGen, UTI_TABLE *table, char *nomcol)
{
	UTI_CEL         *findcel;
	UTI_COL         *ci = NULL;
	UTI_LST *lst    =       table->LstCols;
	
	lst->cur        =       lst->first;
	while (lst->cur){
		/* Reherche de la ligne suivante vérifiant le critère:				*/
		/* colonne COLUMN_NAME="nomcol".									*/
		if (findcel =
			StdFindO(
				table->FmtCols,
				table->nfmt,
				lst,
				"COLUMN_NAME",
				nomcol,
				NULL)){
			ci = (UTI_COL *)findcel->data;
			break;
		}else{
			lst->cur = lst->cur->next;
		}
	}
	return ci;
}
/****************************************************************************/
/* 142) LoadInfTable().														*/
/* Cette fonction effectue le chargement de toutes les caractéristiques		*/
/* d'une table ORACLE en mémoire vive, dans un pointeur de structure de		*/
/* type UTI_TABLE.															*/
/* Le pointeur 'table' doit être alloué avant l'appel, ou bien être			*/
/* l'adresse d'un strcuture déjà existante.									*/
/* En ce qui concerne les colonnes de la table, la fonction suivante permet	*/
/* leur chargement.															*/
/****************************************************************************/
short LoadInfTable(
			DSO_xGen	*pGen,
			UTI_TABLE	*table,
			char *user, char *passwd, char * base)
{
	UTI_LST		*lst;
	UTI_LECT	*l1;
	char		req[STBIG];
	
	/* Génération de la requête:											*/
	/* Rem: on cite tous les champs alors qu'on aurait pu faire				*/
	/* SELECT *, mais ainsi on connait la liste des noms de col				*/
	sprintf(req,
		"SELECT \
			OWNER, TABLE_NAME, TABLESPACE_NAME, CLUSTER_NAME, IOT_NAME, PCT_FREE, \
			PCT_USED, INI_TRANS, MAX_TRANS, INITIAL_EXTENT, NEXT_EXTENT, \
			MIN_EXTENTS, MAX_EXTENTS, PCT_INCREASE, FREELISTS, FREELIST_GROUPS, \
			LOGGING, BACKED_UP, NUM_ROWS, BLOCKS, EMPTY_BLOCKS, AVG_SPACE, \
			CHAIN_CNT, AVG_ROW_LEN, AVG_SPACE_FREELIST_BLOCKS, NUM_FREELIST_BLOCKS, \
			DEGREE, INSTANCES, CACHE, TABLE_LOCK, SAMPLE_SIZE, LAST_ANALYZED, \
			PARTITIONED, IOT_TYPE, TEMPORARY, NESTED, BUFFER_POOL \
		 FROM ALL_TABLES WHERE \
			TABLE_NAME='%s' AND OWNER='%s'", Upper(table->table_name), Upper(table->owner)
	);
	/* Rem: dans le select precedant, la colonne fictif_lscol est juste un	*/
	/* leur afin que l'on ait un pointeur en fin de structure qui sera prévu*/
	/* pour stocker l'UTI_LST des colonnes de chaque index.					*/
	l1 = LoadTable(pGen, &lst, user, passwd, base,req, "ALL_TABLES");
	if (!l1) return KO;
	table->Infos    =       lst;
	UtiLectDelete(l1);
	return OK;
}
/****************************************************************************/
/* 143) DescTable().														*/
/* Chargement automatique de la liste des infos des colonnes d'une table:	*/
/* En fait cela correspond à un 'DESC' ORACLE en mémoire vive.				*/
/****************************************************************************/
DLLSO	UTI_TABLE *DescTable(
		DSO_xGen	*pGen,
		char		*table,
		char		*owner,
		char		*user,
		char		*passwd,
		char		*base)
{
	UTI_LECT	*l1;
	char		tmp[STBIG], tbl[50], own[50];
	UTI_TABLE	*tb;
	UTI_CEL		*curcel;
	UTI_COL		*ci;
	DBA_TBL		*inf;
	
	tb = (UTI_TABLE *)calloc(1, sizeof(UTI_TABLE));
	if (!tb) return NULL;
	tb->Create = (char *)calloc(STBIG, sizeof(char));
	if (!tb->Create) return NULL;
	
	strcpy(tbl, table);
	strcpy(tb->table_name, Upper(tbl));
	strcpy(own, owner);
	strcpy(tb->owner, Upper(own));
	/* Chargement des caractéristiques détaillées de la table				*/
	/* dans la liste à 1 élément de tb->Infos (de type DBA_TBL)				*/
	if (LoadInfTable(pGen, tb, user, passwd, base)!=OK){
		free(tb);
		return NULL;
	}
	/* Chargement des descriptions des colonnes								*/
	sprintf(
		tb->Create,
		"SELECT COLUMN_NAME,DATA_TYPE,DATA_LENGTH,DATA_PRECISION,DATA_SCALE,\
		 NULLABLE,COLUMN_ID,DATA_DEFAULT FROM all_tab_columns WHERE \
		 table_name='%s' and owner='%s' ORDER BY COLUMN_ID",
		 tb->table_name, tb->owner
	);
	/* Chargement de la requete dans la liste chaînee: retourne FIN			*/
	/* si tout est OK.														*/
	l1 = LoadTable(pGen, &tb->LstCols, user, passwd, base, tb->Create, "ALL_TAB_COLUMNS");
	if (!l1){
		free(tb);
		return NULL;
	}
	/* On copie les informations de format, ce qui permettra d'avoir		*/
	/* accès aux fonctionnalités de recherche "étendue" dans la liste		*/
	/* des colonnes.														*/
	tb->FmtCols = FmtICopy(tb->FmtCols, l1->FmtI, l1->NfmtI);
	/* Lorsque l'on détruira l'objet de type UTI_TABLE, il faudra penser	*/
	/* à détruire OUTRE les listes, les formats UTI_TYPI.					*/
	UtiLectDelete(l1);
	/* Génération du script de création/duplication de la table et          */
	/* stockage dans tb->Create:											*/
	
	/* Pas d'éléments dans la liste car la table ou owner n'existe pas      */
	if (!tb->Infos->first) return tb;
	inf = (DBA_TBL *)tb->Infos->first->data;
	sprintf(tb->Create, "CREATE TABLE %s (\n", tb->table_name);
	curcel = tb->LstCols->first;
	while (curcel){
		ci = (UTI_COL *)curcel->data;
		strcat(tb->Create, "\t");
		strcat(tb->Create, ci->column_name);
		strcat(tb->Create, " ");
		strcat(tb->Create, ci->data_type);
		if (!strcmp(ci->data_type, "NUMBER")){
			if (
					(ci->data_precision) &&
					(ci->data_scale) &&
					(*ci->data_precision!=0) &&
					(*ci->data_scale!=0)
				){
				sprintf(
					tmp,
					"(%.0lf,%.0lf)",
					*ci->data_precision,
					*ci->data_scale
				);
				strcat(tb->Create, tmp);
			}else if ((ci->data_precision) && (*ci->data_precision!=0)){
				sprintf(
					tmp,
					"(%.0lf)",
					*ci->data_precision
				);
				strcat(tb->Create, tmp);
			}
		}
		if (!strncmp(ci->data_type, "VARCHAR", 7)){
			sprintf(tmp, "(%.0lf)",*ci->data_length);
			strcat(tb->Create, tmp);
		}
		if (!strcmp(ci->nullable, "Y")){
			strcat(tb->Create, " NULL");
		}else{
			strcat(tb->Create, " NOT NULL");
		}
		curcel = curcel->next;
		if (!curcel){
			strcat(tb->Create, ")\n");
		}else{
			strcat(tb->Create, ",\n\t");
		}
	}
	/* Génération de lapartie STORAGE de la table ORACLE:					*/
	/* Seulement pour les non partitionnées car comportement est différent	*/
	if (stricmp(inf->partitioned, "YES")){
	  sprintf(
		tmp,
		"TABLESPACE %s\nPCTFREE\t\t%.0lf\tPCTUSED\t\t%.0lf\nINITRANS\t%.0lf\tMAXTRANS\t%.0lf\n\
		 STORAGE (\n\tINITIAL\t\t%.0lf\tNEXT\t\t%.0lf\n\
		 \tMINEXTENTS\t%.0lf\t\t\tMAXEXTENTS\t%.0lf\n\
		 \tPCTINCREASE\t%.0lf\t\t\tFREELISTS\t%.0lf);\n\n",
		 inf->tablespace_name,
		 *inf->pct_free,
		 *inf->pct_used,
		 *inf->ini_trans,
		 *inf->max_trans,
		 *inf->initial_extent,
		 *inf->next_extent,
		 *inf->min_extent,
		 *inf->max_extent,
		 *inf->pct_increase,
		 *inf->freelists
	  );
	}else{
		/* Ultérieurement charger les informations des partitions:*/
		strcpy(tmp, "");
	}
	strcat(tb->Create, tmp);
	return tb;
}
/****************************************************************************/
/* 144) LoadCtrCtr().														*/
/* Chargement des informations d'une contrainte pour générer un script de	*/
/* duplication de table.													*/
/* La duplication de table permettra de dupliquer tout d'un coup:			*/
/* - La structure de la table,												*/
/* - Les paramètres de STORAGE.												*/
/* - La liste des Indexs (puis la liste de leur colonnes).					*/
/* - La liste des contraintes (puis la liste de leu colonnes).				*/
/****************************************************************************/
short LoadCtrCtr(
		DSO_xGen		*pGen,
		UTI_CONSTRAINT	*cti,
		char *user, char *passwd, char *base,
		char *contrainte,
		char *table)
{
	UTI_LST		*lst;
	UTI_CEL		*ci;
	UTI_LECT	*l1;
	char		req[STBIG];
	
	/* Génération de la requête:											*/
	/* Rem: on cite tous les champs alors qu'on aurait pu faire				*/
	/* SELECT *, mais ainsi on connait la liste des noms de col				*/
	sprintf(
		req,
		"SELECT \
			OWNER, CONSTRAINT_NAME, CONSTRAINT_TYPE, \
			TABLE_NAME, SEARCH_CONDITION, R_OWNER, R_CONSTRAINT_NAME, \
			DELETE_RULE,STATUS, DEFERRABLE, \
			DEFERRED, VALIDATED, GENERATED, \
			BAD, LAST_CHANGE, NULL as LstCol, NULL as LstFK, NULL as ReqCreate \
		 FROM DBA_CONSTRAINTS WHERE \
			TABLE_NAME LIKE '%s' AND CONSTRAINT_NAME LIKE '%s' AND OWNER='%s' \
		 ORDER BY \
			CONSTRAINT_NAME, CONSTRAINT_TYPE",
		table, contrainte, cti->owner
	);
	/* Dans le select précedant, la colonne fictif_lscol est juste un leur	*/
	/* afin que l'on ait un pointeur en fin de structure qui sera prévu pour*/
	/* stocker l'UTI_LST des colonnes de chaque index						*/
	l1 = LoadTable(pGen, &lst, user, passwd, base,req, "DBA_CONSTRAINTS");
	if (!l1) return KO;
	cti->r_Constraint = lst;
	UtiLectDelete(l1);
	/* Recherche dans la liste Table.Indexes, si l'on trouve notre index:   */
	ci = lst->first;
	if (!ci) return KO;
	if (ci->data){
		cti = (UTI_CONSTRAINT *)ci->data;
		/* Charger la liste des colonnes définissant la contrainte:			*/
		cti->Columns = LoadCtrCols(
			pGen,
			cti->table_name,
			cti->constraint_name,
			cti->owner,
			user, passwd, base
		);
		/* Générer la requête de création de la contrainte et la			*/
		/* stocker dans un champs créé à cet effet dans la					*/
		/* structure CONTRAINTE.											*/
		GenConstraint(pGen, cti, user, passwd, base);
	}
	return OK;
}
/****************************************************************************/
/* 145) GenConstraint().													*/
/* Création de requete de création de contrainte à l'aide de sa définition.	*/
/****************************************************************************/
DLLSO	int GenConstraint(
	DSO_xGen		*pGen,
	UTI_CONSTRAINT	*cti,
	char			*user,
	char			*passwd,
	char			*base)
{
	UTI_LST			*lscol;
	char			opt1[100];
	UTI_CEL			*ci  = NULL;
	UTI_COL_CTR		*cix = NULL;
	UTI_CONSTRAINT	*ctj = NULL;
	int			Retour = OK;
	
	cti->Create	=	(char *)calloc(STBIG, sizeof(char));
	sprintf(
		cti->Create,
		"ALTER TABLE %s ADD CONSTRAINT %s ",
		cti->table_name,
		cti->constraint_name);
	
	lscol = cti->Columns;
	switch (cti->constraint_type[0]){
		case 'C':
			/* Pour une contrainte de type CHECK, c'est le texte			*/
			/* search_condition qui définit complètement contrainte			*/
			sprintf(opt1, "CHECK(%s)", cti->search_condition);
			strcat(cti->Create, opt1);
			strcat(cti->Create, ";\n\n");
			break;
		case 'O':
			break;
		case 'R':
		case 'P':
			/* Pour une contrainte de clé primaire on a une liste de		*/
			/* colonnes:													*/
			if (cti->constraint_type[0] == 'P'){
				strcat(cti->Create, "PRIMARY KEY(\n");
			}else{
				strcat(cti->Create, "FOREIGN KEY(\n");
			}
			ci = cti->Columns->first;
			while (ci){
				if (ci->data){
					cix = (UTI_COL_CTR    *)ci->data;
				}
				strcat(cti->Create, "\t");
				strcat(cti->Create, cix->column_name);
				if (ci->next) strcat(cti->Create, ",\n"); else strcat(cti->Create, ")");
				ci = ci->next;
			}
			if (cti->constraint_type[0] == 'R'){
				strcat(cti->Create, " REFERENCES ");
				/* Rechercher la contrainte de nom cti->r_constraint_name	*/
				/* qui sera la PK associée à la FK, pour lister les colonnes*/
				/* REFERENCES(col1, col2...).								*/
				/* Charger la contrainte PK correspondant à la FK:			*/
				LoadCtrCtr(
					pGen,
					cti,
					user, passwd, base,
					cti->r_constraint_name,
					"%"
				);
				ci	=	cti->r_Constraint->first;
				ctj	=	(UTI_CONSTRAINT *)ci->data;;
				strcat(cti->Create, ctj->table_name);
				strcat(cti->Create, "(\n");
				ci = ctj->Columns->first;
				while (ci){
					if (ci->data){
						cix = (UTI_COL_CTR    *)ci->data;
					}
					strcat(cti->Create, "\t");
					strcat(cti->Create, cix->column_name);
					if (ci->next) strcat(cti->Create, ",\n"); else strcat(cti->Create, ")");
					ci = ci->next;
				}
			}
			strcat(cti->Create, ";\n\n");
			break;
		case 'U':
			break;
		case 'V':
			break;
		default:
			break;
	}
	return Retour;
}
/****************************************************************************/
/* 146) LoadCtrTable().														*/
/* Chargement automatique de la liste des informations des Contraintes d'1	*/
/* table.																	*/
/* On passe en entrée un pointeur sur une structure UTI_TABLE, allouée et	*/
/* dans laquelle table_name et owner doivent être renseignés.				*/
/* La fonction rempli la liste chaînee contenant TOUTES les contraintes de	*/
/* cette table.																*/
/* Remarque: en passant % dans le paramêtre contrainte, on récupère toutes	*/
/* les contraintes de la table, alors que si l'on précise, on aura que celle*/
/* que l'on veut															*/
/****************************************************************************/
DLLSO	short LoadCtrTable(
		DSO_xGen	*pGen,
		UTI_TABLE	*Table,
		char *user, char *passwd, char * base,
		char *contrainte)
{
	UTI_LST			*lst, *lsctr;
	UTI_CEL			*ci;
	UTI_CONSTRAINT	*cti;
	UTI_LECT		*l1;
	char			req[STBIG];
	
	/* Génération de la requête:											*/
	/* Rem: on cite tous les champs alors qu'on aurait pu faire				*/
	/* SELECT *, mais ainsi on connait la liste des noms de col				*/
	sprintf(
		req,
		"SELECT \
			OWNER, CONSTRAINT_NAME, CONSTRAINT_TYPE, \
			TABLE_NAME, SEARCH_CONDITION, R_OWNER, R_CONSTRAINT_NAME, \
			DELETE_RULE, STATUS, DEFERRABLE, \
			DEFERRED, VALIDATED, GENERATED, \
			BAD, LAST_CHANGE, NULL as LstCol, NULL as LstFK, NULL as ReqCreate \
		 FROM DBA_CONSTRAINTS WHERE \
			TABLE_NAME='%s' AND OWNER='%s' AND \
			CONSTRAINT_NAME LIKE '%s' ORDER BY \
			CONSTRAINT_NAME, CONSTRAINT_TYPE",
		Table->table_name,
		Table->owner,
		contrainte
	);
	/* Dans le select précédant, la colonne fictif_lscol est juste un leur	*/
	/* afin que l'on ait un pointeur en fin de structure qui sera prévu pour*/
	/* stocker l'UTI_LST des colonnes de chaque contrainte.					*/
	l1 = LoadTable(pGen, &lst, user, passwd, base,req, "DBA_CONSTRAINTS");
	if (!l1) return KO;
	Table->Constraints = lst;
	UtiLectDelete(l1);
	
	/* Recherche dans la liste Table.Constraints, si l'on trouve notre		*/
	/* contrainte:															*/
	lsctr = Table->Constraints;
	lsctr->cur = lsctr->first;
	ci = lsctr->first;
	while (ci){
		if (ci->data){
			cti = (UTI_CONSTRAINT *)ci->data;
			if (
				(!stricmp(cti->constraint_name, contrainte)) ||
				(!stricmp(contrainte, "%" ))){
				/* Charger la liste des colonnes définissant la contrainte:	*/
				cti->Columns = LoadCtrCols(
					pGen,
					cti->table_name, cti->constraint_name,
					cti->owner, user, passwd, base);
				/* Générer la requête de création de la contrainte et la	*/
				/* stocker dans un champs créé à cet effet dans la			*/
				/* structure CONTRAINTE.									*/
				GenConstraint(pGen, cti, user, passwd, base);
			}
		}
		ci = ci->next;
	}
	return OK;
}
/****************************************************************************/
/* 147) LoadIdxTable().														*/
/* Chargement automatique de la liste des informations des INDEXS d'1 table	*/
/* On passe en entrée un pointeur sur une structure UTI_TABLE, allouée et	*/
/* dans laquelle table_name et owner doivent être renseignés.				*/
/* La fonction rempli la liste chaînee contenant TOUS les indexs de cette	*/
/* Table.																	*/
/* Remarque: en passant % dans le paramêtre INDEX, on récupère tous les		*/
/* indexs de la table, alors que si l'on précise, on aura que celui que l'on*/
/* veut																		*/
/****************************************************************************/
DLLSO	short LoadIdxTable(
			DSO_xGen	*pGen,
			UTI_TABLE	*table,
			char *user, char *passwd, char * base,
			char *index)
{
	UTI_LST		*lst;
	UTI_LECT	*l1;
	char		req[STBIG];
	
	/* Génération de la requête:											*/
	/* Rem: on cite tous les champs alors qu'on aurait pu faire				*/
	/* SELECT *, mais ainsi on connait la liste des noms de col				*/
	sprintf(
		req,
		"SELECT \
			OWNER, INDEX_NAME, INDEX_TYPE, TABLE_OWNER, \
			TABLE_NAME, TABLE_TYPE, UNIQUENESS, TABLESPACE_NAME, \
			INI_TRANS, MAX_TRANS, INITIAL_EXTENT, NEXT_EXTENT, \
			MIN_EXTENTS, MAX_EXTENTS, PCT_INCREASE, PCT_THRESHOLD, INCLUDE_COLUMN, \
			FREELISTS, FREELIST_GROUPS,PCT_FREE, LOGGING, \
			BLEVEL, LEAF_BLOCKS, DISTINCT_KEYS, AVG_LEAF_BLOCKS_PER_KEY, \
			AVG_DATA_BLOCKS_PER_KEY, CLUSTERING_FACTOR, \
			STATUS, NUM_ROWS, SAMPLE_SIZE, LAST_ANALYZED, \
			DEGREE, INSTANCES, PARTITIONED, TEMPORARY, \
			GENERATED, BUFFER_POOL, NULL as LstColumns, NULL as ReqCreate \
		 FROM DBA_INDEXES WHERE \
			TABLE_NAME='%s' AND TABLE_OWNER='%s' AND OWNER='%s' AND \
			INDEX_NAME LIKE '%s'\n\
		 ORDER BY \
			INDEX_NAME, INDEX_TYPE",
		table->table_name,
		table->owner,
		table->owner,
		index
	);
	/* Dans le select précédant, la colonne fictif_lscol est juste un leur	*/
	/* afin que l'on ait un pointeur en fin de structure qui sera prévu pour*/
	/* stocker l'UTI_LST des colonnes de chaque index.						*/
	l1 = LoadTable(pGen, &lst, user, passwd, base,req, "DBA_INDEXES");
	if (!l1) return KO;
	table->Indexes = lst;
	UtiLectDelete(l1);
	return OK;
}
/****************************************************************************/
/* 148) LoadCtrCols().														*/
/* Chargement de la liste des colonnes d'une Contrainte.					*/
/* C'est une liste de UTI_COL_CTR.											*/
/****************************************************************************/
DLLSO	UTI_LST *LoadCtrCols(
		DSO_xGen	*pGen,
		char		*table,
		char		*contrainte,
		char		*owner,
		char		*user,
		char		*passwd,
		char		*base)
{
	UTI_LST		*lst;
	UTI_LECT	*l1;
	char		req[STBIG];
	short		nchp = 5;
	
	/* Génération de la requête:											*/
	sprintf(
		req,
		"SELECT \n\
			OWNER, CONSTRAINT_NAME, \
			TABLE_NAME, COLUMN_NAME, \
			POSITION \
		 FROM dba_cons_columns\n\
		 WHERE\n\
			CONSTRAINT_NAME='%s' AND TABLE_NAME LIKE '%s' AND \
			OWNER='%s' \
		 ORDER BY POSITION",
		contrainte,
		table,
		owner
	);
	l1 = LoadTable(pGen, &lst, user, passwd, base, req, "DBA_CONS_COLUMNS");
	if (!l1){
		DeleteListe (lst, &nchp);
		return NULL;
	}
	UtiLectDelete(l1);
	return lst;
}
/****************************************************************************/
/* 149) LoadIndCols().														*/
/* Chargement de la liste des colonnes d'un Index.							*/
/****************************************************************************/
DLLSO	UTI_LST *LoadIndCols(
			DSO_xGen	*pGen,
			char		*table,
			char		*index,
			char		*owner,
			char		*user,
			char		*passwd,
			char		*base)
{
	UTI_LST		*lst;
	UTI_LECT	*l1;
	char		req[STBIG];
	short		nchp = 7;	/* nombre d'elts dans le SELECT.				*/
	
	/* Génération de la requête:											*/
	sprintf(
		req,
		"SELECT \
			INDEX_OWNER, INDEX_NAME, TABLE_OWNER, \
			TABLE_NAME, COLUMN_NAME, COLUMN_POSITION, \
			COLUMN_LENGTH \
		 FROM dba_ind_columns WHERE\n\
			INDEX_NAME='%s' AND TABLE_NAME='%s' AND \
			TABLE_OWNER='%s' \
		 ORDER BY COLUMN_POSITION",
		 index,
		 table,
		 owner
	);
	l1 = LoadTable(pGen, &lst, user, passwd, base, req, "DBA_IND_COLUMNS");
	if (!l1){
		DeleteListe (lst, &nchp);
		return NULL;
	}
	UtiLectDelete(l1);
	return lst;
}
/****************************************************************************/
/* 150) GenIndex().															*/
/* Création d'un index à l'aide de sa définition.							*/
/* En fait, l'index n'est pas réélement créé: c'est la requête de création	*/
/* qui est composée. Il ne restera plus qu'à l'exécuter le momment voulu, en*/
/* effectuant un appel à 'UtiExeRequ(.. ,ixi->Create).						*/
/****************************************************************************/
DLLSO	int GenIndex(DSO_xGen *pGen, UTI_INDEX        *ixi)
{
	UTI_LST         *lscol;
	char            opt1[100], Requ[STBIG], initial[200], next[200];
	UTI_CEL         *ci  = NULL;
	UTI_COL_IDX     *cix = NULL;
	int				Retour = OK;


	ixi->Create     =       (char *)calloc(STBIG, sizeof(char));
	lscol = ixi->Columns;
	/* Composer l'option de création en fonction du type d'index:			*/
	if (!stricmp(ixi->uniqueness, "UNIQUE")){
		strcpy(opt1, ixi->uniqueness);
	}else
	if (!stricmp(ixi->index_type, "BITMAP")){
		strcpy(opt1, ixi->index_type);
	}else
	if (!stricmp(ixi->index_type, "LOB")){
		strcpy(opt1, ixi->index_type);
	}else{
		strcpy(opt1, "");
	}
	/* Générer la 1ère partie du texte de la requête de création d'index:	*/
	sprintf(
		Requ,
		"CREATE %s INDEX %s ON %s(\n",
		opt1,
		ixi->index_name,
		ixi->table_name
	);
	/* Générer la 2nde partie du texte de création d'index avec les colonnes*/
	ci = ixi->Columns->first;
	while (ci){
		if (ci->data){
			cix     =       (UTI_COL_IDX    *)ci->data;
		}
		strcat(Requ, "\t");
		strcat(Requ, cix->column_name);
		if (ci->next) strcat(Requ, ",\n"); else strcat(Requ, ")\n");
		ci      =       ci->next;
	}
	/* Transformation pour le script de création des "size" en KO si		*/
	/* divisible 1024. Ainsi c'est + lisible pour les grands nbs chiffres.	*/
	if (((long)(*ixi->initial_extent) % 1024) ==0){
		/* On va écrire ne KO plutôt qu'en octets:	*/
		/* c'est juste un problème de présentation	*/
		sprintf(initial, "%0.lfK", (*ixi->initial_extent)/1024);
	}else{
		/* En octets puisque non divisible par 1024	*/
		sprintf(initial, "%0.lf", *ixi->initial_extent);
	}
	if (((long)(*ixi->next_extent) % 1024) ==0){
		/* On va écrire ne KO plutôt qu'en octets:	*/
		/* c'est juste un problème de présentation	*/
		sprintf(next, "%0.lfK", (*ixi->next_extent)/1024);
	}else{
		/* En octets puisque non divisible par 1024	*/
		sprintf(next, "%0.lf", *ixi->next_extent);
	}
	
	sprintf(
		ixi->Create,
		"%sTABLESPACE %s\nPCTFREE\t\t%.0lf\n\
INITRANS\t%.0lf\tMAXTRANS\t%.0lf\n\
STORAGE(\n\tINITIAL\t\t\t%s\t\tNEXT\t\t%s\n\t\
MINEXTENTS\t\t%.0lf\t\t\tMAXEXTENTS\t%.0lf\n\tPCTINCREASE\t\t%.0lf\t\t\tFREELISTS\t%.0lf\n);\n\n",
                Requ,
                ixi->tablespace_name,
                *ixi->pct_free,
                *ixi->ini_trans,
                *ixi->max_trans,
                initial,
                next,
                *ixi->min_extent,
                *ixi->max_extent,
                *ixi->pct_increase,
                *ixi->freelists);

	/* La Création de l' index se fera au momment où l'on voudra.			*/
	/* Ne pas oublier le momment voulu, d'effacer la liste des colonnes		*/
	/* d'indexs par les instruction:										*/
	/* nchp = 11; DeleteListe(ixi->Columns, &nchp);							*/
	return Retour;
}
/****************************************************************************/
/* 151) CopyAllTable().														*/
/* Copie de toutes les infos d'une TABLE:									*/
/* - script de création de la table											*/
/* - script de création des contraintes (y compris les FK)					*/
/* - script de création des indexs											*/
/* La fonction retourne OK ou KO selon que l'opération réussi ou non.		*/
/* Les scripts de création sont écrits dans le fichier "ficsql", que l'on	*/
/* peut alors utiliser soit en SQL+, soit exécuter de façon interne...		*/
/*																			*/
/* Remarque: le fichier est utilisé en mode "w+". Cela signifie que l'on	*/
/* peut très bien utilser la fonction plusieurs fois de suite sans pour		*/
/* autant perdre les scripts de génération précédents (mode File Append).	*/
/****************************************************************************/
DLLSO	short CopyAllTable(
		DSO_xGen	*pGen,
		char		*owner,
		char		*user,
		char		*passwd,
		char		*base,
		char		*table,
		char		*ficsql)
{
	short			Retour = OK;
	UTI_TABLE		*Tbl;
	UTI_CEL			*ci;
	UTI_LST			*lsidx;
	UTI_INDEX		*ixi;
	UTI_LST			*lsctr;
	UTI_CONSTRAINT	*ici;
	FILE			*f;
	char			*iname="%";
		
	f = fopen(ficsql, "w+");
	if (!f) return KO;
	
	/* Charger toutes les informations sur la table:						*/
	Retour =
		LoadAllTable(
			pGen,
			table,owner,
			iname,
			user, passwd, base,
			&Tbl
		);
	/* Ecrire script création table:										*/
	fprintf(f, "%s\n", Tbl->Create);
	/* Parcourir la liste des indexs et écrire								*/
	lsidx = Tbl->Indexes;
	lsidx->cur = lsidx->first;
	ci = lsidx->first;
	while (ci){
		if (ci->data){
			ixi = (UTI_INDEX *)ci->data;
			/* Ecrire la commande de création dans le fichier				*/
			fprintf(f, "%s\n", ixi->Create);
		}
		ci = ci->next;
	}
	/* Parcourir la liste des contraintes et écrire							*/
	lsctr = Tbl->Constraints;
	lsctr->cur = lsctr->first;
	ci = lsctr->first;
	while (ci){
		if (ci->data){
			ici = (UTI_CONSTRAINT *)ci->data;
			/* Ecrire la commande de création dans le fichier				*/
			fprintf(f, "%s\n", ici->Create);
		}
		ci = ci->next;
	}
	/* Fermeture du fichier:												*/
	fclose(f);
	/* Puis destruction des informations/structures ayant servi à génération*/
	DelInfosTable(Tbl);
	return OK;
}
/****************************************************************************/
/* 152) LoadWriteIndexes().													*/
/* La présente fonction charge les indexs dont le nom est listé dans les	*/
/* paramètres variables (les ... représentent un nombre variable de			*/
/* paramètres en langage C).												*/
/* Ensuite le script de création des indexs (.SQL) est généré				*/
/* automatiquement avec les bonnes caractéristiques.						*/
/*																			*/
/* Remarque:																*/
/* Si on ne passe que "%" comme premier nom d'index (et dans ce cas le seul)*/
/* on a "%" après ficsql. Dans ce cas TOUS les indexs seront chargés.		*/
/*																			*/
/* Le fichier est ouvert en mode "w+". Cela signifie que les scripts générés*/
/* sont ajoutés en fin de fichier (Append), sans pour autant détruire ceux	*/
/* qui y sont déjà.															*/
/****************************************************************************/
DLLSO	int LoadWriteIndexes(
		DSO_xGen	*pGen,
		char		*user,
		char		*passwd,
		char		*base,
		char		*owner,
		char		*table,
		char		*ficsql, ...)
{
	int		Retour = OK;
	UTI_TABLE	*Tbl;
	va_list		Marker;
	short		nind = 0, i;
	char		*ii;
	char		*lsind[50];
	UTI_CEL		*ci;
	UTI_LST		*lsidx;
	UTI_INDEX	*ixi;
	FILE		*f;
	
	/* Ouverture du fichier Script SQL dans lequel tous les indexs			*/
	/* sélectionnés seront reproduits sous forme de CREATE INDEX ...		*/
	f = fopen(ficsql, "w+");
	if (!f) return KO;
	
	/* Récupérer la liste des indexs dans la liste variable:				*/
	va_start (Marker, ficsql);
	while (1){
		ii = va_arg(Marker, char *);
		if (ii){
			lsind[nind++] = ii;
		}else{
			break;
		}
	}
	va_end(Marker);
	/* Si aucun index dans la liste, on sort sans rien faire:				*/
	if (!nind){
		fclose(f);
		return OK;
	}
	/* Charger toutes les informations sur la table:						*/
	Retour =
		LoadAllTable(
			pGen,
			table,
			owner,
			"%",
			user, passwd, base,
			&Tbl
		);
	/* Parcourrir la liste des indexs et écrire ceux qui sont sélectionnés	*/
	lsidx = Tbl->Indexes;
	lsidx->cur = lsidx->first;
	ci = lsidx->first;
	while (ci){
		if (ci->data){
			ixi = (UTI_INDEX *)ci->data;
			for (i = 0; i < nind; i++){
				/* Si le nom de l'index est "%" on écrit le script			*/
				/* pour tous les indexs de la liste.						*/
				/* Dans le cas contraire, on écrit le script que lorsque	*/
				/* l'index fait partie des indexs demandés dans la liste	*/
				/* variable.												*/
				if ((!stricmp(ixi->index_name, lsind[i])) ||
					(!stricmp("%", lsind[i]))){
					/* Ecrire la commande de création dans le fichier		*/
					fprintf(f, "%s\n", ixi->Create);
				}
			}
		}
		ci = ci->next;
	}
	/* Fermeture du fichier:												*/
	fclose(f);
	/* Destruction des informations/structures ayant servi à la génération	*/
	/* des scripts.															*/
	DelInfosTable(Tbl);
	return OK;
}
/****************************************************************************/
/* 153) DelInfosTable().													*/
/* La fonction détruit les infos suivantes:									*/
/* - Liste des colonnes de la table:										*/
/* - Liste des indexs (ceux chargés) de la table.							*/
/*   - Pour chaque index, destruction des infos générales de l'index		*/
/*   - Puis destruction des la liste des colonnes d'index.					*/
/* - Liste des contraintes et objets associés, chargés dans la struct table	*/
/****************************************************************************/
DLLSO	short DelInfosTable(UTI_TABLE *Table)
{
	UTI_CEL			*ci;
	UTI_INDEX		*ixi;
	UTI_CONSTRAINT	*cti;
	short			nchp;
	/* Détruire les infos tables/indexs/contraintes...						*/
	/* 1 ------------------------------------------------------------------ */
	/* Destruction de la liste des infos colonnes table:					*/
	nchp = 8;
	DeleteListe(Table->LstCols, &nchp);
	/* Destruction du format d'info colonnes:								*/
	FmtIDel(Table->FmtCols, Table->nfmt);
	/* 2 ------------------------------------------------------------------ */
	/* Destruction des infos liées aux indexs:								*/
	if (Table->Indexes){
		Table->Indexes->cur = Table->Indexes->first;
		ci = Table->Indexes->first;
		while (ci){
			if (ci->data){
				ixi = (UTI_INDEX *)ci->data;
				/* Détruire les colonnes de l'index:						*/
				nchp = 7;
				DeleteListe(ixi->Columns, &nchp);
				ixi->Columns = NULL;
			}
			ci = ci->next;
		}
		/* Destruction de la liste des indexs:								*/
		nchp = 39;
		/* Attention: inutile de faire un free ixi->Create, car il			*/
		/* fait partie des 39 pointeurs libérés automatiquement:			*/
		DeleteListe(Table->Indexes, &nchp);
	}
	/* 3 ------------------------------------------------------------------ */
	/* Destruction des infos liées aux contraintes:							*/
	if (Table->Constraints){
		Table->Constraints->cur = Table->Constraints->first;
		ci = Table->Constraints->first;
		while (ci){
			if (ci->data){
				cti = (UTI_CONSTRAINT *)ci->data;
				/* Détruire les colonnes de la contrainte:					*/
				nchp = 5;
				DeleteListe(cti->Columns, &nchp);
				cti->Columns = NULL;
			}
			ci = ci->next;
		}
		/* Destruction de la liste des contraintes:							*/
		nchp = 18;
		/* Attention: inutile de faire un free cti->Create, car il			*/
		/* fait partie des 18 pointeurs libérés automatiquement:			*/
		DeleteListe(Table->Constraints, &nchp);
	}
	/* 4 ------------------------------------------------------------------ */
	/* Destruction du pointeur de script de création de table:				*/
	if (Table->Create) free(Table->Create);
	free(Table);
	return OK;
}
/****************************************************************************/
/* 154) GenIndexS().														*/
/* Une fois chargée les informations de la table y compris la définition	*/
/* des indexs. En appelant la présente fonction, on crée à l'identique tous	*/
/* les indexs.																*/
/* Les diverses fonctions de duplication de TABLES, d'INDEXS, de CONTRAINTES*/
/* peuvent s'avérer fort utiles applicativement. En effet, à moins de se	*/
/* servir de OEM (ORACLE ENTERPRISE MANAGER), et auquel cas, on doit quand	*/
/* même effectuer des sasies conséquentes, il n'existe pas d'équivalent SQL	*/
/* à ces fonctions. En effet, par exemple, la fonction COPY, permet de		*/
/* copier une table, mais ne permet pas de répliquer tous ses indexs et		*/
/* contraintes en même temps.												*/
/****************************************************************************/
DLLSO	int GenIndexS(DSO_xGen *pGen, UTI_TABLE       *Table)
{
        UTI_CEL         *ci;
        UTI_LST         *lsidx;
        UTI_INDEX       *ixi;
        int	           Retour = OK;

        lsidx   =       Table->Indexes;
        lsidx->cur = lsidx->first;
        ci      =       lsidx->first;
        while (ci){
                if (ci->data){
                        ixi = (UTI_INDEX *)ci->data;
                        /* Générer la requête à partir de ixi:                                          */
                        if (Retour = GenIndex(pGen, ixi) != OK) break;
                }
                ci      =       ci->next;
        }
        return Retour;
}
/****************************************************************************/
/* 155) LoadAllTable().														*/
/* Cette Fonction effectue les tâches suivantes:							*/
/* - Chargmement des colonnes de définition de la table:					*/
/* - Chargement des colonnes de définition de chaque colonnes (stockée dans	*/
/*   la liste des colonnes de la table).									*/
/* - Chargement de la liste des infos de chaque index dans une liste.		*/
/* - Chargement des infos de chaque colonnes de chaque index dans les indexs*/
/* - Chargement de la liste des infos de chaque contraintes dans une liste.	*/
/*																			*/
/* A la sortie on a une structure imbriquée avec toutes les informations de	*/
/* la table ainsi que toutes les informations sur tous ses indexs.			*/
/*																			*/
/* Il est de la responsabilité de l'utilisateur de libérer les infos de		*/
/* niveau table/indexs/colonnes...											*/
/*																			*/
/* C'est un double pointeur sur UTI_TABLE qui est passé en entrée, car		*/
/* c'est la présente fonction qui alloue la structure nécessaire à charge	*/
/* pour l'utilisateur de la libérer après usage.							*/
/****************************************************************************/
DLLSO	short LoadAllTable(
		DSO_xGen	*pGen,
		char		*table,
		char		*owner,
		char		*index,
		char		*user,
		char		*passwd,
		char		*base,
		UTI_TABLE	**Table)
{
	UTI_LST		*lsidx;
	UTI_INDEX	*ixi;
	UTI_CEL		*ci;
	
	/* Chargement de la description de la table dans une structure de type	*/
	/* UTI_TABLE:															*/
	if (!(*Table = DescTable(pGen, table, owner, user, passwd, base))){
		return KO;
	}
	/* Chargement de l'index voulu dans la liste d'INDEXS de la structure   */
	/* de type UTI_TABLE, liste "Indexes":									*/
	/* Remarque: si la chaîne paramètre index est "%", on chargera la liste */
	/* de tous les indexs de la table:										*/
	if (LoadIdxTable(pGen, *Table, user, passwd, base, index)!=OK){
		return KO;
	}
	/* Recherche dans la liste Table.Indexes, si l'on trouve notre index:   */
	lsidx = (*Table)->Indexes;
	lsidx->cur = lsidx->first;
	ci = lsidx->first;
	while (ci){
		if (ci->data){
			ixi = (UTI_INDEX *)ci->data;
			if ((!stricmp(ixi->index_name, index)) ||
				(!stricmp(index, "%" ))){
				/* Charger la liste des colonnes définissant l'index:		*/
				ixi->Columns =
					LoadIndCols(
						pGen,
						table,
						ixi->index_name,
						owner, user, passwd, base
					);
				/* Générer la requête de création de l'index et la stocker	*/
				/* dans un champs créé à cet effet dans la structure INDEX	*/
				GenIndex(pGen, ixi);
			}
		}
		ci = ci->next;
	}
	/* Chargement de toutes les contraintes (si index=%) ou bien de la		*/
	/* contrainte portant le nom de l'index (ex: COMPTR_FK)					*/
	if (LoadCtrTable(
			pGen,
			*Table,
			user, passwd, base, index) != OK){
		return KO;
	}
	return OK;
}
/****************************************************************************/
/****************************************************************************/
/* FONCTIONS de GESTION des TAS (INDEXS, TRIS), peuvent être utiles pour	*/
/* l'accès rapide dans de grandes listes ou tableaux (tri interne), ou bien	*/
/* avec quelques adaptations pour le tri externe de fichiers, sans avoir à	*/
/* les faire en dehors de l'exécutable.										*/
/*																			*/
/* Par ailleurs, la  possibilité de gérer des arbres binaires de recherche	*/
/* ou (dictionnaires), notamment sous forme d'arbre AVL qui est une des		*/
/* représentations informatique des + performantes des dictionnaires, permet*/
/* de:																		*/
/* - Charger des tables ORACLE en mémoire jusqu'à des tables de moyenne		*/
/*   taille en fonction de la mémoire vive disponible.						*/
/* - Charger des indexs simple ou multi-colonnes en provenance d'ORACLE dans*/
/*   la mémoire vive.														*/
/* Du coup, dans de nombreux programmes, les TRIGGERS assez inefficaces du	*/
/* point de vue performances peuvent être remplacés par des genre de		*/
/* triggers "mémoire" qui lorsqu'ils ont besoin d'accéder à une donnée		*/
/* ORACLE le font par la table mémoire et son index mémoire.				*/
/* L'accès à la ligne est alors instantanné!								*/
/* Ensuite, la règle à appliquer est appelée: il peut s'agir de filtrer une	*/
/* ligne parceque sa clé FK est inexistante (et éventuellement dans ce cas	*/
/* d'emmettre une anomalie pour le signaler). Cela peut être aussi un		*/
/* contrôle d'intégrité référentielle sans qu'il y ait de FK, et on peut	*/
/* conserver la ligne mais emmettre une anomalie. Mais cela peut être tout	*/
/* autre type de règle de gestion ayant besoin d'accéder à une ligne ORACLE	*/
/* de façon instantanée, alors qu'il y a des millions de lignes à traiter.	*/
/* Au final effectuer des millions de recherches dans un index mémoire est	*/
/* incomparablement + rapide que d'appeller des millions de fois un TRIGGER	*/
/* ou une requête qui va réellement cherche l'info dans une table ORACLE	*/
/* même indexée.															*/
/*																			*/
/* AVERTISSEMENT: les fonctions de gestion des arbres bionaires de recherche*/
/* encore parfois appelé dictionnaires, et plus techniquement arbres binaire*/
/* AVL, sont très efficaces mais assez ardues. Il est donc fortement		*/
/* déconseillé d'y toucher sans avoir une parfaite connaissance de ce type	*/
/* d'objets informatiques (le code est d'ailleurs déjà optimisé).			*/
/****************************************************************************/
/****************************************************************************/

/****************************************************************************/
/* 156) RecurDeepWalk().													*/
/* Parcour récursif du TAS AVL, pour récupérer les données triées.			*/
/****************************************************************************/
long RecurDeepWalk(NODE *n)
{
	static long nb = 0;
	if (n->LsA < 0){
		/* OK mais arbre "vide" à 0 éléments.								*/
		return nb;
	}else{
		/* Appeller la récursivité GAUCHE:									*/
		if (n->fg){
			nb = RecurDeepWalk(n->fg);
		}
		/* Retourner racine du sous-arbre:									*/
		/* Ici c'est juste à titre d'exemple pour montrer un parcours		*/
		/* récursif ordonné: c'est pour cela que printf est en commentaire	*/
		/* C'est juste pour symboliser que c'est ici que l'on doit insérer	*/
		/* l'action concernant la valeur de clé courrante:					*/
		/* fprintf(stdout, "\nClé n°:%ld=%d\n", ++nb, n->cle);				*/

		/* Appeller la récursivité DROITE:									*/
		if (n->fd){
			nb = RecurDeepWalk(n->fd);
		}
	}
	return nb;		/* OK: static nb est nombre total d'elts d'arbre AVL	*/
}
/****************************************************************************/
/* 157) FreeWalk().															*/
/* Cette procédure effectue un parcour en profondeur de l'arbre afin		*/
/* d'extraire les clé dans l'ordre croissant (trié). Il n'est pas récursif,	*/
/* ce qui est mieux lorsque l'on peut l'éviter.								*/
/* En même temps que l'arbre est parcourru en profondeur, les Nodes sont	*/
/* détruits pour libérer la mémoire.										*/
/****************************************************************************/
DLLSO	short FreeWalk(NODE *racine)
{
	NODE	*n = racine, *oldn;
	short	flfirst = 1;
	void	**valprec = NULL;
	
	while (racine){
		if (n->fg){
			n = n->fg;
		}else{
			/* Traitement du Node:cela peut être d'écrire dans le fichier la*/
			/* ligne de clé correspondante, ou bien encore simplement		*/
			/* l'afficher à l'écran etc...									*/
			if (flfirst){
				flfirst = 0;
			}
			valprec = n->key;
			/* Marquer le Node comme "traité": pour cela, on coupe le lien  */
			/* allant du père vers n (ce qui n'empèchera pas la remontée).  */
			if ((n->p) && (n->p->fg == n)){
				/* n est un fils gauche: couper la liaison p->fg:			*/
				n->p->fg = NULL;
			}else if ((n->p) && (n->p->fd == n)){
				/* n est un fils droite: couper la liaison p->fd:			*/
				n->p->fd = NULL;
			}
			/* Choix du Node suivant:										*/
			if (n->fd){
				n = n->fd;  /* On descend */
			}else{
				/* Ni fils gauche, ni fils droit=> remontée:				*/
				/* On doit remonter jusqu'au 1er "ancètre" non marqué.		*/
				if (n != racine){
					while (
						((n->p->fg != n) && (!n->p->fd)) ||
						((n->p->fd != n) && (!n->p->fg)) ){
						/* Le test a la signification suivante:				*/
						/* Si n n'est pas fils gauche du père et que père	*/
						/* n'a pas de fils droit (n est fils droit mais		*/
						/* déconnecté.										*/
						/* OU, si n n'est pas fils droit du père et que père*/
						/* n'a pas de fils gauche (n est fils gauche mais	*/
						/* déconnecté.										*/
						oldn = n;
						/* Remonter au père:								*/
						n = n->p;
						/* Libérer la mémoire:								*/
						free(oldn);
						if (!n->p){
							if ((n == racine) && (!n->fg) && (!n->fd)){
								/* Si on a fini la remontée de l'AXE droit	*/
								/* et qu'on arrive à la racine déjà marquée	*/
								/* on la libère et on sort:					*/
								free(n);
								return OK;
							}
							break;
						}
					}
				}else{
					/* L'arbre se résume à la racine: la libérer et sortir  */
					free(n);
					return OK;      /* FIN */
				}
				/* Arrivé à ce point, n est alors le nouveau point de départ*/
				/* Node non marqué/traité:									*/
			}
		}
	}
	return OK;
}
/****************************************************************************/
/* 158) CountLevels().														*/
/*																			*/
/* FONCTION de TEST, n'est plus utilisée. N'est pas non plus supprimée car	*/
/* la partie algorithmique pourrait resservir.								*/
/* Lorsque une nouvelle feuille est insérée, on comptabilise et met à jour	*/
/* les infos sur l'équillibre des parties gauche et droite de l'arbre.		*/
/* En sortie, les infos suivantes sont mises à jour:						*/
/* - pd: profondeur "complète" du sous-arbre droite.						*/
/* - npd:nombre de feuilles présentes à ce niveau du côté droit.			*/
/* - pg: profondeur "complète" du sous-arbre gauche.						*/
/* - npg:nombre de feuilles présentes à ce niveau du côté gauche.			*/
/****************************************************************************/
short CountLevels(
		short	AxD,
		short	AxG,
		int		*pd,
		int		*npd,
		int		*pg,
		int		*npg,
		int		nivGD)
{
	if (AxD){
		/* On a un noeud de plus à droite pour ce niveau:					*/
		if (nivGD ==(*pd)+1){
			(*npd)++;
		}else{
			fprintf(stdout, "\n!!!!!");
		}
		/* Incrémenter le nombre d'éléments à ce niveau						*/
		/* d'insertion.														*/
		if ( (*npd) >= pow( 2, (*pd)+1) / 2){
			/* Le sous arbre droit est complet au niveau pd					*/
			/* On augmente la profondeur du côté droit.						*/
			/* En effet, pour un arbre complet de niveau n					*/
			/* (n partant de 0), il y a 2 puissance (n+1)-1					*/
			/* nodes.														*/
			/* Pour un arbre de niveau 0, on a 2 puiss(1)-1					*/
			/* = 1 node.													*/
			/* Pour un arbre de niveau 1 on a:								*/
			/* - 2 puiss(2) -1 = 3 nodes.									*/
			/* Donc, pour le demi-arbre droit complet, il y					*/
			/* a 2 puiss (n+1)/2 nodes:										*/
			/* Soit au niveau 1: 2puis2/2  = 2								*/
			/* Au niveau 2, 2puis(3)/2 = 4 nodes ...						*/
			(*pd)++;
			(*npd) = 0;
			/* On a la partie droite complète, donc on passe				*/
			/* Au niveau supérieur et on constate qu'il y a					*/
			/* zéro feuilles de niveau n+1 de ce côté.						*/
		}
	}else{
		/* On est sur l'axe Gauche:											*/
		/* On a un noeud de plus à droite pour ce niveau:					*/
		if (nivGD == (*pg)+1){
			(*npg)++;
		}else{
			fprintf(stdout, "\n!!!!!");
		}
		/* Incrémenter le nombre d'éléments à ce niveau						*/
		/* d'insertion.														*/
		if ( (*npg) >= pow( 2, (*pg)+1) / 2){
			/* Le sous arbre gauche est complet au niveau pg				*/
			(*pg)++;
			(*npg) = 0;
			/* On a la partie gauche complète, donc on passe				*/
			/* Au niveau supérieur et on constate qu'il y a					*/
			/* zéro feuilles de niveau n+1 de ce côté.						*/
		}
	}
	return OK;
}
/****************************************************************************/
/* 159) AVLFindO().															*/
/* Recherche dans un AVL selon la syntaxe:									*/
/* AvlFindO(avl, "nomchp1_char", "val1", "nomchp2_int", 2, NULL)			*/
/* - le nombre d'arguments est variable.									*/
/* - on peut mélanger des chaînes de caractères, des entiers ...			*/
/*																			*/
/* Remarque:																*/
/* l'AVL possède en lui-même la définition du nombre d'ordre et du sens de	*/
/* prise en compte (par tbpos et ASC/DESC) des champs composant la clé du	*/
/* tri d'arbre (ou dictionnaire).											*/
/* - Ainsi, cela signifie que l'on peut passer dans n'importe quel ordre la	*/
/* requête (couple nom de champ, valeur de champ) à la fonction.			*/
/* - Par contre, il est préférable que la liste des champs recherchée		*/
/* corresponde à la	liste des champs composant l'index.						*/
/* - En effet, la présente fonction ne renverra pas de liste de NODEs si la	*/
/* requête est partielle, c'est à dire que la clé n'est pas complète et		*/
/* renvoie plusieurs lignes. Pour cela il faudrait écrire une autre fonction*/
/* Même plus, si un des champs de la clé n'est pas cité, il sera considéré	*/
/* comme NULL, et à la recherche dans l'arbre NULL sera considéré comme < ou*/
/* > selon l'orientation ASC/DESC à toutes les lignes rencontrées dans		*/
/* l'AVL, et il n'y aura donc pas de ligne trouvée (pas de plantage non		*/
/* plus).																	*/
/*																			*/
/* En conclusion, la présente fonction n'est pas faite pour effectuer des	*/
/* requêtes complexes multilignes. Par contre, du momment que l'on prend	*/
/* bien les champs de l'index, l'ordre des couples dans les paramètres		*/
/* importe peu.																*/
/* En revanche, si plusieurs lignes sont stockées sous la valeur d'une clé	*/
/* de l'index "mémoire" AVL, elles sont toutes accessibles depuis le NODE	*/
/* en retour.																*/
/****************************************************************************/
DLLSO	NODE *AVLFindO(AVLT *avl, ...)
{
	UTI_TYPI	*fmt;
	int			i;
	UTI_TYPI	*fmti = NULL;
	char		*chpi;
	void		*vali;
	void		**SToSearch;
	short		err = 0;
	int			nfmt;
	NODE		*NodeRet = NULL;
	va_list		Marker;
	
	if (!avl){
		/* Erreur:				*/
		return NULL;
	}
	/* Préciser le MODE pour les "modifiers" spéciaux différent en recherche*/
	avl->MODE	=	AVLFIND;

	fmt		= avl->lec->FmtI;
	nfmt	= avl->lec->NfmtI;

	va_start (Marker, avl);
	/* Allouer une pseudo-structure pour stocker les valeurs à rechercher:	*/
	/* seules les positions des champs composant la clé composite à chercher*/
	/* seront renseignées à une valeure non NULLE.							*/
	/* Comme l'AVL possède en lui l'information 'tbpos' qui permet			*/
	/* d'identifier l'ordre et le sens de prise en compte (ASC/DESC) des	*/
	/* champs dans les pseudo-structures associées, nous n'avons pas besoin	*/
	/* d'autre chose que la pseudo structure à chercher et renseignée.		*/
	SToSearch = (void **)calloc(nfmt, sizeof(void *));

	/* Boucle de récupération de la liste variable des couples de paramètres*/
	while (1){
		/* Récupération du nom de champ:									*/
		chpi = va_arg(Marker, char *);
		/* Si non trouvé, fin de la liste des champs de comparaison, car la	*/
		/* commande se termine par un NULL => break de la boucle:			*/
		if (!chpi) break;
		/* Récupération du pointeur sur la valeur à comparer:				*/
		vali = va_arg(Marker, void *);
		/* Si vali est NULL, on ne considère pas cela comme une erreur:		*/
		/* En effet, on veut pouvoir comparer ou rechercher une lignes où	*/
		/* des données ORACLE NULLES sont traduites en valeurs C NULLES.	*/
		/* D'un autre côté, cela oblige à faire attention, et les paramètres*/
		/* "variables" doivent être impérativement passés par couples.		*/
		/* Retrouver le nom du champ dans la liste des champs FmtI:			*/
		for (i = 0; i < nfmt; i++){
			fmti = &fmt[i];
			if (!stricmp(fmti->Name, chpi)){
				/* Les noms correspondent: stockage de la valeur à comparer	*/
				/* et de l'indicateur de comparaison:						*/
				/* Attention: le type de la valeur du paramètre doit être le*/
				/* même que celui du champ des structures de lecture, car	*/
				/* on se sert de ce type et de la longueur pour copier le	*/
				/* bon nombre d'octets. On a en effet pas d'autre moyen.	*/
				/* puis break du for car on trouvé variable à comparer.		*/
				break;
			}
		}
		/* Variable non trouvée => break du while et erreur:				*/
		if (i >= nfmt){
			err = 1;
			break;
		}else{
			/* Allocation du champ AdHoc de la pseudo-structure et copie du	*/
			/* paramètre "valeur à comparer" dedans:						*/
			if (vali){
				/* Si la valeur paramètre est NULLE, on ne fait ni alloc, ni*/
				/* copie, car le pointeur correspondant est déjà NULL.		*/
				SToSearch[i] = (char *)calloc(fmti->Lng, 1);
				if (fmti->Type != ORA_STR){
					memcpy(SToSearch[i], vali, fmti->Lng);
				}else{
					strcpy((char *)SToSearch[i], (char *)vali);
				}
			}
		}
	} /* while(1) */
	va_end   (Marker);
	
	if (!err){
		/* On a trouvé tous les noms des variables à comparer, et on a fait	*/
		/* l'allocation et la copie des valeurs paramètres, ainsi que des	*/
		/* indicateurs, on a plus qu'à appeler la fonction rapide de		*/
		/* recherche dans un arbre binaire.									*/
		/* remarque: les shouldcmp=NO sont à NULL, ce qui explique pourquoi	*/
		/* nous n'avons pas besoin de passer le tableau ShouldCmp dans la	*/
		/* fonction AVLFind.												*/
		NodeRet = AVLFind(avl, SToSearch);
	}
	/* Libérer les allocations temporaires:									*/
	/* Libérer les allocations temporaires:									*/
	for (i = 0; i < nfmt; i++){
		if (SToSearch[i]) free(SToSearch[i]);
	}
	if (SToSearch) free(SToSearch);
	return NodeRet;
}
/****************************************************************************/
/* 160) AVLFind().															*/
/* Fonction de recherche d'une clé dans un AVL:								*/
/* Dans cette version on a déjà une pseudo-structure remplie. Une autre		*/
/* version permettra d'effectuer la recherche comme pour les listes avec	*/
/* une liste variable de parmamèrtre (cf fonction n°159 )					*/
/****************************************************************************/
DLLSO	NODE *AVLFind(AVLT *avl, void** tofind)
{
	NODE	*cur = avl->root;	/* Racine AVL */
	int		cmp;
	
	if (!cur) return NULL;
	while (1){
		/* Si la méthode de comparaison n'a pas été défini=> KO				*/
		if (!avl->Cmp2) return NULL;
		/* exécution de la comparaison entre les 2 clés:					*/
		/* SYNCHRO si les 2 clés sont identiques et NULL==NULL				*/
		cmp =
			(*avl->Cmp2)(
				avl,		/* format des données.							*/
				cur->key,	/* clé courante.								*/
				tofind		/* pseudo-structure à rechercher.				*/
			);
		switch (cmp){
			case SYNCHRO:
				return cur;	/* Ok: trouvé */
				break;
			case SYNCSUP:
				/* tofind > cur->key: descendre vers fd:					*/
				cur = cur->fd;
				if (!cur) return NULL;
				break;
			case SYNCINF:
				/* cur->key > tofind => descendre vers fg:					*/
				cur = cur->fg;
				if (!cur) return NULL;
				break;
			default:
				break;
		}
	}
	return NULL;
}
/****************************************************************************/
/* ROTATION SIMPLE GAUCHE dans le cadre des arbres AVL.						*/
/****************************************************************************/
int SimpleRotateLeft(NODE *x, NODE *u, NODE **racine)
{
	NODE
		*X	=	NULL,
		*Y	=	NULL,
		*Z	=	NULL;
	/* On rétablit équillibre en effectuant simple Rotation Gauche: Soit:	*/
	X	=	x->fg;
	Y	=	u->fg;
	Z	=	u->fd;
	u->p	=	x->p;
	if (x->p){
		if (x->p->fg == x){
			x->p->fg	=	u;
		}else{
			x->p->fd	=	u;
		}
	}else{
		(*racine)	=	u;
	}
	u->fg	=	x;		x->p	=	u;
	x->fd	=	Y;		if (Y) Y->p	=	x;
	/* Mise à jour des niveaux:												*/
	x->LsA--;
	return OK;
}
/****************************************************************************/
/* ROTATION SIMPLE DROITE dans le cadre des arbres AVL						*/
/****************************************************************************/
int SimpleRotateRight(NODE *x, NODE *u, NODE **racine)
{
	NODE
		*X	=	NULL,
		*Y	=	NULL,
		*Z	=	NULL;
	/* On rétablit équillibre en effectuant simple Rotation					*/
	/* Droite: Soit:														*/
	/* - 'x' le Node 'clecur' présent.										*/
	/* - 'u' le Fils Gauche de 'x'											*/
	/* - 'X' le sous-arbre Gauche de 'u'									*/
	/* - 'Y' le sous-arbre Droite de 'u'									*/
	/* - 'Z' le sous-arbre Droite de 'x'									*/
	X	=	u->fg;		/* Sous Arbre Gauche de 'u'							*/
	Y	=	u->fd;		/* Sous Arbre Droite de 'u'							*/
	Z	=	x->fd;		/* Sous Arbre Droite de 'x'							*/
	/* Il faut mettre à jour relations entre u et son père					*/
	/* qui ne sont plus valables: pour cela, à priori						*/
	/* il suffit de faire pointer u->p sur x->p et							*/
	/* symétriquement pour la relation père-fils.							*/
	u->p	=	x->p;
	if (x->p){
		if (x->p->fg == x){
			x->p->fg	=	u;
		}else{
			x->p->fd	=	u;
		}
	}else{
		(*racine)	=	u;
	}
	/* Effectuer la rotation droite revient à faire:						*/
	/* u->NdD devient 'x', donc x->p devient 'u'.							*/
	/* x->NdG devient 'Y', donc Y->p devient 'X'							*/
	u->fd	=	x;		x->p	=	u;
	x->fg	=	Y;		if (Y) Y->p	=	x;
	/* Mise à jour des informations de niveau:
	/* -Les niveaux du sous-arbre X, ont étés incrémentés en				*/
	/*  remontant et sont bons.												*/
	/* -La rotation simple droite a fait remonter sommet 'u'				*/
	/*  qui passe du niveau h-1 au niveau h.								*/
	/*  Mais ce niveau a déjà été incrémenté en remontant					*/
	/*  puisque 'u' est fils gauche de 'x'.									*/
	/*  il n'y a donc pas besoin de le modifier.							*/
	/* -La rotation a également fait descendre le sommet 'x'				*/
	/*  qui doit passer du niveau h au niveau 'h-1'.						*/
	/*  il faut donc le décrémenter de 1.									*/
	/* -Le sous-arbre 'Y' anciennement fils droit de 'u' et					*/
	/*  maintenant fils gauche de 'x' a une profondeur						*/
	/*  inchangée.															*/
	/* -Le sous-arbre 'Z', anciennement fils droit de 'x' et				*/
	/*  toujours fils droit de 'x', a une profondeur qui					*/
	/*  reste bonne du fait de la rotation.									*/
	/* En conclusion, on ne modifie que la profondeur du					*/
	/* sommet 'x'.															*/
	x->LsA --;
	return OK;
}
/****************************************************************************/
/* Rotation GAUCHE, puis DROITE. En fait équivaut à DoubleRotateRight.		*/
/* On effectue:																*/
/* - SimpleRotateLeft (u, v, racine);		PUIS:							*/
/* - SimpleRotateRight(x, v, racine);										*/
/*																			*/
/****************************************************************************/
int RotateLeftAndRight(NODE *x, NODE *u, NODE *v, NODE **racine)
{
	SimpleRotateLeft (u, v, racine);
	SimpleRotateRight(x, v, racine);
	return OK;
}
/****************************************************************************/
/* Rotation DROITE, puis GAUCHE. En fait équivaut à DoubleRotateLeft.		*/
/* On effectue:																*/
/* - SimpleRotateRight(u, v, racine);		PUIS:							*/
/* - SimpleRotateLeft (x, v, racine);										*/
/*																			*/
/****************************************************************************/
int RotateRightAndLeft(NODE *x, NODE *u, NODE *v, NODE **racine)
{
	SimpleRotateRight(u, v, racine);
	SimpleRotateLeft (x, v, racine);
	return OK;
}
/****************************************************************************/
/* Cette fonction effectue les tâches suivantes:							*/
/* A partir du Node à effacer: 'clecur':									*/
/* Remplace clecur (Node à détruire) par DelLeaf, puis supprime clecur.		*/
/*																			*/
/* Deux cas de figure se posent:											*/
/* 1: la clé à détruire 'clecur' est une feuille. Dans ce cas aucun			*/
/*    traitement supplémentaire n'est requis en dehors de la destruction	*/
/*    de la feuille elle même.												*/
/*    SI 'clecur' est égal à 'DelLeaf', on a forcément affaire à une		*/
/*    feuille.																*/
/*																			*/
/* 2: la clé à détruire 'clecur' n'est pas une feuille, ce qui est			*/
/*    possible dans les arbres AVL qui contrairement aux arbres AB ont		*/
/*    des clé en dehors du dernier niveau.									*/
/*    Dans ce second cas, un certain nombre de tâches supplémentaires		*/
/*    sont nécessaires.														*/
/*																			*/
/* - Rechercher le + grand élément du sous-arbre Gauche de 'clecur'			*/
/*   (ordre dit "infixe"), donc le plus en bas et à droite du sous-arbre	*/
/*   Gauche. OU, à défaut, c'est à dire si 'clecur' ne possède pas de		*/
/*   sous-arbre Gauche, rechercher le + petit élément du sous-arbre Droit	*/
/*   c'est à dire le + petit élément strictement suppérieur à 'clecur'.		*/
/*   COMME 'clecur' est amenné à disparaître, c'est cette feuille qui va	*/
/*   venir remplacer 'clecur', puis une fois remplacé, clecur sera détruit	*/
/*   Le Node ainsi trouvé sera nommé 'DelLeaf' passé en paramètre.			*/
/*   SI 'DelLeaf' est égal à 'clecur', c'est que clecur est une feuille.	*/
/*																			*/
/* - Modification des liens concernant 'DelLeaf' et 'clecur'.				*/
/*   'DelLeaf' doit remplacer 'clecur', puis les liens de 'clecur' doivent	*/
/*   être supprimés avant de détruire physiquement 'clecur'..				*/
/*   Dans le cas où 'DelLeaf' est égal à 'clecur', on a rien à modifier		*/
/*   car la sppression "standarde" du TNode se débrouille avec les			*/
/*   pointeurs de référence.												*/
/*																			*/
/* Lorsque 'clecur' est différent de 'DelLeaf' on peut avoir plusieurs		*/
/* cas de figure:															*/
/* 1: 'DelLeaf' est un fils "direct" de 'clecur'. Cela signifie qu'il n'y	*/
/*    a pas de sous-arbre droit (resp sous-arbre Gauche), à 'clecur->Fg'	*/
/*    (resp 'clecur->Fd'), ou, encore que la recherche "infixe" se finit	*/
/*    dès le fils de 'clecur'.												*/
/*    Dans ce cas, 'clecur' ne peut pas être une feuille !					*/
/*    Par contre, 'DelLeaf' peut être une feuille ou pas selon le cas.		*/
/*    Plus précisemment, DelLeaf est une feuille si elle n'a pas de fils	*/
/*    Gauche (resp Droit), puisque l'on sait qu'elle n'a pas de fils Droit	*/
/*    (resp Gauche).														*/
/*																			*/
/*																			*/
/* 2: 'DelLeaf' est différent de 'clecur->Fg' (resp 'clecur->Fd'). Cela		*/
/*    signifie, qu'il y a bien eu une recherche "infixe", plus ou moins		*/
/*    "profonde".															*/
/*    Dans ce cas, on est sûrs que 'celcur' n'est pas une feuille !!		*/
/*    Quant à 'DelLeaf' cela peut ou non être une feuille, selon qu'elle	*/
/*    possède un sous-arbre Gauche ou non (cet éventuel sous-arbre ayant	*/
/*    une profondeur maximum de 1 soit Lsa==0). C'est une feuille si il		*/
/*    n'y a pas de fils gauche, soit 'DelLeaf->Fg == NULL').				*/
/*																			*/
/* A: dans le cas 1, les modifications de références des pointeurs doivent	*/
/*    être les suivantes:													*/
/*    1- Le père de 'DelLeaf' devient le père de 'clecur'.					*/
/*    2- Symétriquement, le fils de 'clecur->pere' (Gauche ou droit selon)	*/
/*       doit devenir 'DelLeaf'.											*/
/*    3- Dans le cas où 'clecur' possède un fils Gauche, cela signifie		*/
/*       que 'DelLeaf' est forcément à gauche de 'clecur' car la recherche	*/
/*       "Infixe" commence toujours par la Gauche de 'clecur' si elle		*/
/*       existe. Comme 'DelLeaf' est alors "fils direct Gauche" de			*/
/*       'clecur', on laisse alors inchangé le sous-arbre Gauche de			*/
/*       'DelLeaf' qui a juste remonté d'un niveau à la place de 'clecur'.	*/
/*    4- Par contre, le fils Droit de 'DelLeaf' (resp Gauche), lui doit		*/
/*       être mis à jour pour pointer sur 'clecur->Fd' (resp clecur->Fg)	*/
/*    5- Symétriquement, le père du fils droit de 'clecur',					*/
/*       'clecur->Fd->p' doit alors pointer sur 'DelLeaf'.					*/
/*    Rem: question niveau, comme on a pas été capable de trouver un sous	*/
/*         arbre droit (resp Gauche) à 'DelLeaf', cela implique que son		*/
/*         sous-arbre, si il existe, ne peut pas exéder 1 de profondeur		*/
/*         'DelLeaf->Fg->Lsa <= 0', car si il en était autrement, commme	*/
/*         'DelLeaf->Fd == NULL <=> DelLeaf->Fd->Lsa = -1, on aurait une	*/
/*         différence de niveau entre 'DelLeaf->Fg->Lsa' et					*/
/*         'DelLeaf->Fg->Lsa' de + de 2 et l'arbre ne serait pas AVL.		*/
/*         OR, on part d'un arbre AVL!!. En conclusion, à Gauche de			*/
/*         'DelLeaf', on a soit une feuille, soit rien ! mais pas + d'un	*/
/*         étage. Le niveau de 'DelLeaf' peut être soit 0, soit 1.			*/
/*																			*/
/*    3b-Dans le cas où 'clecur' ne possède pas de fils Gauche, cela veut	*/
/*       dire que l'on a recherché le + petit dans le sous-arbre droit de	*/
/*       'clecur', et qu'on a pas trouvé de sous-arbre Gauche dans			*/
/*       'clecur->Fd', càd que 'clecur->Fd->Fg == NULL' (on est dans le		*/
/*       cas 1, où 'DelLeaf' est "fils direct" de 'clecur.').				*/
/*       Dans ce cas, c'est le sous-arbre droit de 'DelLeaf' qui reste		*/
/*       inchangé, alors que son sous-arbre Gauche devient celui de clecur	*/
/*       Pour le reste on a le même traitement que 1,2,3,4,5 ci dessus.		*/
/*																			*/
/* B: 'DelLeaf' n'est pas "fils direct" de 'clecur':						*/
/*    Il peut néanmoins être ou non une feuille. Quoi qu'il en soit, les	*/
/*    tâches suivantes sont nécessaires:									*/
/*																			*/
/*    1: Le fils Droit de 'DelLeaf->p', ou 'DelLeaf->p->Fd' devient			*/
/*       'DelLeaf->Fg'. Dans le cas où la recherche s'est effectuée dans	*/
/*       le sous-arbre Gauche de 'clecur' (+ grand élément du sous-arbre	*/
/*       Gauche), DelLeaf ne possède plus de fils Droit (puisque la			*/
/*       recherche s'est arrêtée), mais il peut posséder un fils Gauche		*/
/*       (pas + d'un pour que l'arbre soit AVL). Or une fois que l'on va	*/
/*       avoir remonté 'DelLeaf' à la place de 'clecur', il faut que cet	*/
/*       ancien fils Gauche de 'DelLeaf' ne disparaisse pas. Il doit donc	*/
/*       être mis sous 'DelLeaf->p->Fd' (resp, DelLeaf->p->Fg doit devenir	*/
/*       'DelLeaf->Fd' si l'on a exploré le + petit elt du sous arbre		*/
/*       Droit).															*/
/*    2: Symétriquement, 'DelLeaf->Fg->p = DelLeaf->p' (resp				*/
/*       'DelLeaf->Fd->p = DelLeaf->p').									*/
/*	ATTENTION, ce code doit être fait avant de "dénaturer" le pointeur		*/
/*    'DelLeaf->p'.															*/
/*    3: Le père de 'DelLeaf' doit pointer sur le père de 'clecur', soit	*/
/*       'DelLeaf->p = clecur->p'.											*/
/*    4: Symétriquement, le fils Droit (resp Gauche) de 'clecur->p', soit	*/
/*       'clecur->p->Fd = DelLeaf' (resp 'clecur->p->Fg = DelLeaf').		*/
/*    5: 'DelLeaf->Fg' (resp 'DelLeaf->Fd), doit pointer sur clecur->Fg,	*/
/*         soit 'DelLeaf->fg=clecur->Fg' (resp 'DelLeaf->fd = clecur->Fd')	*/
/*       selon qu'on est partis à Gauche (resp à Droite) dans la			*/
/*       recherche inffixe.													*/
/*    6: Symétriquement, 'clecur->Fg->p = DelLeaf' (resp					*/
/*       'clecur->Fd->p = DelLeaf').										*/
/*    7: Enfin, 'DelLeaf->Fd' doit devenir 'celcur->Fd', soit:				*/
/*       'DelLeaf->Fd = clecur->Fd' (resp DelLeaf->Fg = celcur->Fg')		*/
/*    8: Symétriquement, 'clecur->Fd->p = DelLeaf' (resp					*/
/*       'clecur->Fg->p = DelLeaf').										*/
/*																			*/
/*																			*/
/* Remarque importante:														*/
/* Comme 'DelLeaf' a forcément un niveau LsA à 0, ou bien à 1, si il y a	*/
/* un Node "opposé" (puisque l'on part du principe que l'arbre est AVL).	*/
/* La "remontée" de 'DelLeaf'												*/
/* Alors, puisque l'on commence la remontée par 'x = DelLeaf->p', celui-ci	*/
/* peut avoir un niveau de LsA == 1, ou bien 2 ou encore 3 si x->Fd			*/
/* possède un LsA à 2, ce qui est possible, car dans ce cas entre x->Fg		*/
/* et x->Fd, on a une diffrérence de x->Fg->LsA == 1 x->Fd->LsA == 2 et		*/
/* x->LsA == 3.																*/
/* Le déplacement de 'DelLeaf' peut ou non "baisser" le niveau de x->LsA.	*/
/* Par contre, il laisse intacts les niveau des éventuels sous-arbres en	*/
/* dessous. Comme on commence la mise à jour des LsA à partir de x,			*/
/* x = DelLeaf->p, cela ne doit pas poser de problèmes.						*/
/*																			*/
/****************************************************************************/
int DelMovLeaf(NODE *clecur, NODE *DelLeaf, NODE **racine)
{
	/* La feuille à "déplacer" est DelLeaf									*/
	if (DelLeaf != clecur){
		if ((DelLeaf->p) && (DelLeaf->p != clecur)){
			/* Le sous-arbre Gauche/Droit était non-vide (cas B)			*/
			if (clecur->fg){
				/* Recherche "Infixe" Gauche.								*/
				/* mise à jour B1											*/
				DelLeaf->p->fd	=	DelLeaf->fg;
				/* mise à jour B2											*/
				if (DelLeaf->fg) DelLeaf->fg->p = DelLeaf->p;
			}else if (clecur->fd){
				/* Recherche "Infixe" Droite.								*/
				/* mise à jour B1.											*/
				DelLeaf->p->fg	=	DelLeaf->fd;
				/* mise à jour B2.											*/
				if (DelLeaf->fg) DelLeaf->fg->p = DelLeaf->p;
			}
		}
		/* mise à jour B3/A1												*/
		DelLeaf->p	=	clecur->p;
		if (clecur->p){
			if (clecur->p->fg == clecur){
				/* mise à jour B4/A2.										*/
				clecur->p->fg = DelLeaf;
			}else{
				/* mise à jour B4/A2.										*/
				clecur->p->fd = DelLeaf;
			}
		}
		/* Rem: dans le cas A où 'DelLeaf' est "fils direct" de 'clecur'	*/
		/*      pn passera par un des 2 tests suivants mais pas par les 2	*/
		if (clecur->fg != DelLeaf){
			/* mise à jour B5/A4.											*/
			DelLeaf->fg	=	clecur->fg;
			/* mise à jour B6/A5.											*/
			if (DelLeaf->fg) DelLeaf->fg->p = DelLeaf;
		}
		if (clecur->fd != DelLeaf){
			/* mise à jour B7/A4.											*/
			DelLeaf->fd	=	clecur->fd;
			/* mise à jour B8/A5.											*/
			if (DelLeaf->fd) DelLeaf->fd->p = DelLeaf;
		}
		DelLeaf->LsA		=	clecur->LsA;
		/* Rem: ICI, il est inutile de détacher clecur de la liste des clés,*/
		/* car 'DelLeaf' est soit le précédent, ou le suivant dans la liste,*/
		/* par rapport à 'clecur' Il suffit donc de supprimer clecur.		*/
		/* Par contre, on met les pointeurs G, D et pere à NULL, afin que le*/
		/* destructeur n'essaye pas de modifier les références qu'on vient	*/
		/* de préparer.														*/
		clecur->fg	=	clecur->fd		= clecur->p	=	NULL;
		/* Dans le cas où la racine était 'clecur', elle devient 'DelLeaf'	*/
		if (clecur == (*racine)) *racine = DelLeaf;
	}else{
		/* Dans le cas où la racine était 'clecur', elle devient NULL car il*/
		/* n'y a pas de Node qui vient remplacer 'clecur' qui était le		*/
		/* dernier Node de l'arbre.											*/
		if (clecur == (*racine)) *racine = NULL;
	}
	/* Attention déstruction de la liste clecur->lsdata:					*/
	if (clecur->lsdata){
		DeleteListe(clecur->lsdata, NULL);
		/* Maintenant, on peut détruire clecur:									*/
	}
	if (clecur){
	  if (clecur->p){
		  if (clecur->p->fg == clecur){
			clecur->p->fg = NULL;
		  }else if (clecur->p->fd == clecur){
			clecur->p->fd = NULL;
		  }
	  }
	  if (clecur->fd){
		  ((NODE *)(clecur->fd))->p = NULL;
	  }
	  if (clecur->fg){
		  ((NODE *)(clecur->fg))->p = NULL;
	  }
	  free(clecur);
	}
	return OK;
}
/****************************************************************************/
/* Renvoie le Niveau de l'objet TBTree Node.								*/
/* Si celui-ci est NULL, renvoie -1											*/
/****************************************************************************/
int GetLevel(NODE *Node)
{
	return ((Node)? Node->LsA : -1);
}
/****************************************************************************/
/* Mise à jour du Niveau d'un Node en fonction de ses fils					*/
/* Retourne VRAI si le niveau est inchangé et FAUX sinon					*/
/****************************************************************************/
int SetLevel( NODE *Node)
{
	short	bidon;
	short	OldLevel	=	Node->LsA;

	if ((Node->fg) && (Node->fd)){
		Node->LsA	=	(short)(__max(Node->fg->LsA, Node->fd->LsA) + 1);
	}else if (Node->fg){
		Node->LsA	=	(short)(Node->fg->LsA+1);
	}else if (Node->fd){
		Node->LsA	=	(short)(Node->fd->LsA+1);
	}else{
		bidon = 0;	/* bizarre: normalement on ne doit jamais passer là	*/
	}
	return (OldLevel == Node->LsA);
}

/****************************************************************************/
/* Destruction d'une clé dans un Arbre AVL.									*/
/* On passe un TContenu qui contient l'objet de Valeur de clé à rechercher	*/
/* pour destruction.														*/
/****************************************************************************/
DLLSO	int DelKey(void **key, AVLT *avl)
{
	NODE	*u = NULL,	*x = NULL,	*v = NULL,
			*clecur	=	avl->root,
			*DelLeaf = NULL,
			**racine= &avl->root;
	short	i;

	/* 1ère étape: On recherche la clé:										*/
	if (!(clecur = AVLFind(avl, key))){
		/* Arbre Vide														*/
		return KO;
	}
	/* Maintenant, on recherhe la feuille le + à droite du					*/
	/* Sous-Arbre Gauche qui va venir en lieu et place du Node.				*/
	/* Si on a pas de Sous-Arbre Gauche, on recherche la feuille			*/
	/* la plus à Gauche du Sous-Arbre Droite								*/
	/* trouvé. Si le Node trouvé est déjà une feuille, elle sera			*/
	/* simplement supprimée.												*/
	DelLeaf	=	clecur;

	/* Une fois le Node à effacer trouvé, on peut détruire la clé, qui est	*/
	/* une pseudo-structure, soit un tableau de pointeurs.					*/
	/* La destruction de la liste portée par la clé ainsi que le Node à		*/
	/* proprement parler sera détruit dans la fonction DelMovLeaf en fin de	*/
	/* la présente fonction. On sépare les 2 parties de la destruction car	*/
	/* on a besoin du paramètre avl->lec pour savoir comment détruire la clé*/
	/* (à savoir le nombre de pointeurs alloués à libérer), mais on pourrait*/
	/* aussi effectuer la destruction de la clé dans DelMovLeaf, à condition*/
	/* de passer un paramètre supplmentaire avl, ou avl->lec à la fonction	*/
	/* DelMovLeaf.															*/

	/* Ne pas détruire la clé si cette dernière n'est pas une copie mais la	*/
	/* clé du NODE elle même. Ainsi lorsque l'on fait une copie, on détruit	*/
	/* la clé copiée, mais lorsque l'on détruit une clé par cle->key, on ne	*/
	/* le fait pas car la destruction du NODE le fait en fin.				*/
	if (key != clecur->key){
		for (i = 0; i < avl->nelt; i++){
			if (key[i]) free(key[i]);
			key[i] = NULL;
		}
		if (key){
			free(key);
			key = NULL;
		}
	}




	if (DelLeaf->fg){
		DelLeaf = clecur->fg;
		while (DelLeaf->fd) DelLeaf = DelLeaf->fd;
	}else if (DelLeaf->fd){
		DelLeaf = clecur->fd;
		while (DelLeaf->fg) DelLeaf = DelLeaf->fg;
	}


	x			=	DelLeaf->p;
	/* Initialement, si DelLeaf est Fils Gauche de x, la feuille supprimée	*/
	/* est dans le sous-arbre Gauche de x, u est alors positionné comme		*/
	/* fils Droit de x.														*/
	/* Par ailleurs:														*/
	/* Initialement, v est fils de u, soit à Droite, si u est à gauche de	*/
	/* x, soit à Gauche, si u est à droite de x								*/
	/*																		*/
	/* Cela permet d'assurer que les Rotations Simples (x, u) auront		*/
	/* une signification, ou bien (lorsque v est non null), que les			*/
	/* rotations doubles (x, u, v) en auront une:							*/
	if (x){
		/* Factoriser le choix de u,v en fonction de x et de DelLeaf		*/
		if (x->fg == DelLeaf){
			u = x->fd;
			/* u est à Droite de x, donc v est à Gauche de u				*/
			if (u) v = u->fg; else v = NULL;
		}else {
			u = x->fg;
			/* u est à Gauche de x, donc v est à Droite de u				*/
			if (u) v = u->fd; else v = NULL;
		}
	}
	DelLeaf->LsA--;
	/* Ensuite on remonte à la recherche du déséquillibre ne partant		*/
	/* de x																	*/
	/* Comme u est le père de la feuille déplacée/détruite, si il n'a plus	*/
	/* de fils on met sa profondeur à 0, poour intialiser la remontée.		*/
	/* Si la profondeur du père ne change pas l'arbre reste AVL				*/
	while (x){
		if (
			((x->fg) && (x->fd) && (abs(x->fg->LsA - x->fd->LsA) > 1))
			){
			/* On a un déséquillibre:										*/
			if (x->fg == u){
				/* La suppression a été effectuée dans le sous-arbre Droit	*/
				/* de 'x'.													*/
				if (GetLevel(u->fg) == GetLevel(x) - 3){
					RotateLeftAndRight(x, u, v, racine);
					/* Mise à jour du niveau de x en fonction des niveaux	*/
					/* de ses sous-arbres gauches et droite					*/
					SetLevel(x);
					SetLevel(u);
					SetLevel(v);
					/* on continue											*/
					/* ++ On sait que (u,v) restent sur l'opposé du chemin	*/
					/* de suppression de la feuille, simplement, la double	*/
					/* rotation inverse u et v, ET, comme on remonte d'un	*/
					/* niveau il faut réévaluer les pointeurs x,u,v			*/
					x	=	v->p;
					if (x){
						/* Factoriser le choix de u,v en fonction de x et	*/
						/* de v car ce bout de code revient souvent			*/
						if (x->fg == v){
							u	=	x->fd;
							if (u) v = u->fg; else v = NULL;
						}else{
							u =	x->fg;
							if (u) v = u->fd; else v = NULL;
						}
					}
					continue;
				}else{
					/* une rotation simple Droite rétablit l'équillibre:	*/
					SimpleRotateRight(x, u, racine);
					u->LsA++;
					/* Mise à jour du niveau de x en fonction des niveaux	*/
					/* de ses sous-arbres gauches et droite					*/
					if (SetLevel(x)) break;
				  }
			  }else{
				/* La suppression a été effectuée dans le sous-arbre Gauche	*/
				/* de 'x'													*/
				if (GetLevel(u->fd) == GetLevel(x) - 3){
					RotateRightAndLeft(x, u, v, racine);
					SetLevel(x);
					SetLevel(u);
					SetLevel(v);
					/* on continue											*/
					/* ++ On sait que (u,v) restent sur l'opposé du chemin	*/
					/* de suppression de la feuille, simplement, la double	*/
					/* rotation inverse u et v, ET, comme on remonte d'un	*/
					/* niveau il faut réévaluer les pointeurs x,u,v			*/
					x	=	v->p;
					if (x){
						if (x->fg == v){
							u	=	x->fd;
							if (u) v = u->fg; else v = NULL;
						}else{
							u =	x->fg;
							if (u) v = u->fd; else v = NULL;
						}
					}
					continue;
				}else{
					/* une rotation simple Droite rétablit l'équillibre:	*/
					SimpleRotateLeft(x, u, racine);
					u->LsA++;
					/* Mise à jour du niveau de x en fonction des niveaux	*/
					/* de ses sous-arbres gauches et droite					*/
					if (SetLevel(x)) break;
				}
			  }
		}else{
			/* MàJ du niveau du sous Arbre:									*/
			/* Si la fonction retourne VRAI c'est qu'il n'y a pas eu		*/
			/* besoin d'ajustement de hauteur, alors on arrête, ce qui		*/
			/* fait qu'il n'y a qu'en cas de ROTATION double que l'on itère:*/
			if (SetLevel(x)) break;
		}
		/* On a pas de u. OR, u est sencé être le Node fils de x opposé au	*/
		/* côté de la suppression.											*/
		/* Si u est NULL c'est que le côté opposé est vide.					*/
		/* on prend alors le fils de x différent de valeur précédente de x	*/
		if (x->p){
			if (x->p->fg == x){
				u = x->p->fd;
				if (u) v = u->fg;
			}else{
				u = x->p->fg;
				if (u) v = u->fd;
			}
		}else{
			u = v = NULL;
		}
		x	=	x->p;
	}
	/* Détruire la cellule de la liste globale des Nodes 'avl->lsnodes'		*/
	/* puis décrémenter avl->NbCles:										*/
	/* Remarque: avl->nelt servira si l'on décide pour des raisons de		*/
	/* performances de stocker les pseudo-structures associées aux FNODES	*/
	/* pour eviter de les relire à chaque comparaison. Dans ce cas, on aura	*/
	/* besoin de conaitre le nombre d'éléments des pesudos-structures de	*/
	/* l'AVL primaire. Mais dans ce cas, il faudra renseigner avl->lec, qui	*/
	/* ne l'est pas pour l'instant.											*/
	DelOne (avl->lsnodes, clecur->refcel, &avl->lec->NfmtI);
	/* On force la mise à NULL de la liste de clecur puisqu'elle est vidée	*/
	/* par le précédent apppel. OR, la fonction suivante essaye aussi, il	*/
	/* faut donc faire un RàZ (NULL) pour éviter que la fonction ne tente de*/
	/* détruire une seconde fois la liste.									*/
	clecur->lsdata	=	NULL;
	avl->NbCles--;

	/* La feuille à effacer est DelLeaf:									*/
	/* Déplacer 'DelLeaf' et détruire 'clecur'								*/
	DelMovLeaf(clecur, DelLeaf, racine);
	return OK;
}
/****************************************************************************/
/* Fonction qui permet de libérer les pointeurs d'une pseudo structure.		*/
/* Remarque:																*/
/* Il serait astucieux de réutiliser ce code partout où l'on effectue ce	*/
/* travail, notamment lorsque l'on efface les structures de lecture par		*/
/* UTILectDelete.															*/
/****************************************************************************/
DLLSO	short DelPseudoStruc(UTI_LECT *t, void **Data)
{
	short	i;

	if (Data){
		for (i = 0; i < t->NfmtI; i++){
			if (Data[i]) free(Data[i]);
			Data[i] = NULL;
		}
		/* Dans tous les cas, on desalloue la pseudo-structure n° j			*/
		free(Data);
		Data = NULL;
	}
	return OK;
}
/********************************************************************************/
/* 36) DSO_Message().															*/
/* Idem DSO_Trace mais toujours affiché.										*/
/* Le Level a en plus un rôle différent des autres fonctions. Si il est<0, cela	*/
/* signifie que l'on ne veut pas d'entête Date Time et on utilise sa VABS pour	*/
/* le nombre de TABLULS.														*/
/********************************************************************************/
DLLSO	int DSO_Message(DSO_xGen *pGen, short level, char* format,...)
{
	va_list	Marker;
	FILE	*ft;
	char	fmt[300];
	int		i;

	/* ------------------------------------------------------------------------ */
	/* On met autant de tabul qu'il y a de niveaux pour distinguer				*/
	/* le niveau d'imbriquation des traces:										*/
	memset(fmt, 0, sizeof(fmt));
	/* Imprimer: l'heure/date message:											*/
	#ifdef PRINT_HEURE
		/* Le niveau de trace doit être supérieur ou égal à 0					*/
	if (level > 0){
		sprintf(fmt, "%s", SysGetTime("%0.2dH %0.2dmn %0.2dsec"));
	}
	#endif
	/* tabulations pour le niveau d'imbrication des traces:						*/
	for (i=0; i<abs(level); i++){
		strcat(fmt, "\t");
	}
	strcat(fmt, format);
	ft = (pGen->log) ? pGen->log:stdout;
	va_start (Marker, format);
	vfprintf(ft, fmt, Marker);
	va_end   (Marker);
	fflush(ft);
    return OK; /* ok */
}
/****************************************************************************/
/* 22 bis) FilterLINE().													*/
/* Nouveau: le filtre sera traité par le CallBack utilisateur pfct.			*/
/* Cette fonction sert à créer un FILTRE, mais sans expression logique.		*/
/* C'est uniquement 'pfct', le CALLBACK utilisateur qui décidera de retenir	*/
/* ou non la ligne en retournant YES ou NO. Les traitements du callback sont*/
/* entièrement à la charge du programeur.									*/
/* - MAIS c'est moins intéréssant que RGFilterLINE, qui associe un arbre de	*/
/*   conditions, car dans ce cas, c'est SI la condition est FAUSSE (filtrer?*/
/*   ) que le callback UTILISATEUR est déclenché et c'est LUI qui décide en	*/
/*  ce qu'il faut faire lorsque la condition est fausse. Du coup cela permet*/
/*  de faire autre chose que de fitltrer la ligne.							*/
/****************************************************************************/
DLLSO	short FilterLINE(char *name, UTI_PFCTRG pfct, UTI_LECT *w1)
{
	DSO_xGen	*pGen = w1->pGen;
	UTI_FILTER	*newfil;

	if (!pfct) return KO;
	DSO_Trace(pGen, 2,"Fonction utilisateur filtrera la structures:%s\n", w1->ReqName);
	newfil	=	(UTI_FILTER *)calloc(1, sizeof(UTI_FILTER));
	strcpy(newfil->instruc, "");
	sprintf(newfil->Id, "FLT_%s%0.3ld", w1->ReqName, w1->nfilters);
	sprintf(newfil->Name, "%s", name);
	newfil->pFctFiltre  =       pfct;

	w1->Filtres[w1->nfilters++] = newfil;
	return OK;
}
/****************************************************************************/
/* 30 bis) FicWriteLine( ).													*/
/****************************************************************************/
DLLSO	int FicWriteLine(UTI_LECT *to)
{
	short l, c;

	if (!to){
		return KO;
	}else{
		for (l = 0; l < to->Nbuf; l++){
			for (c = 0; c < to->NfmtO; c ++){	
				switch (to->FmtO[c].Type){
					
					case ORACHAR:
						if (! to->FmtO[c].Affich){
							StdPrinChar(to, to->Handle->hFichier, c);
						}else{
							(*to->FmtO[c].Affich)(to, to->Handle->hFichier, c);
						}
					break;
					case ORALONG:
						if (! to->FmtO[c].Affich){
							StdPrinLong(to, to->Handle->hFichier, c);
						}else{
							(*to->FmtO[c].Affich)(to, to->Handle->hFichier, c);
						}
					break;
					case ORA_STR:
						if (! to->FmtO[c].Affich){
							StdPrinChar(to, to->Handle->hFichier, c);
						}else{
							(*to->FmtO[c].Affich)(to, to->Handle->hFichier, c);
						}
					break;
					case ORA_INT:
						if (! to->FmtO[c].Affich){
							StdPrinInt(to, to->Handle->hFichier, c);
						}else{
							(*to->FmtO[c].Affich)(to, to->Handle->hFichier, c);
						}
					break;
					case ORA_FLO:
						if (! to->FmtO[c].Affich){
							StdPrinDouble(to, to->Handle->hFichier, c);
						}else{
							(*to->FmtO[c].Affich)(to, to->Handle->hFichier, c);
						}
					break;
					default:
					break;
				}
			}
		}
		to->NbLigne+=to->Nbuf;
		return OK;
	}
}
/****************************************************************************/
/* 30 ter) WriteLine( ).													*/
/* Version Fichier de la fonction UtiWrite() qui elle concerne les UPDATES	*/
/* ou les INSERTS.															*/
/****************************************************************************/
int WriteLine(UTI_LECT *to, int evnS, int status)
{
	if (!to){
		return KO;
	}else if (to->status != OK){
		/* Ne pas re-vider le buffer si on l'a déjà fait:					*/
		return to->status;
	}

	/* Transférer les données de l1 dans le buffer de l2 si le buffer n'est	*/
	/* plein, et, sinon, le vider en ecrivant la requete:					*/
	if (to->Curline < to->Maxbuf){
		if (status == FIN){
			if (evnS >= 0){
				/* Si il s'agit de l'écriture de ruptures, on a 1 coup de	*/
				/* retard, on écrit dernière ligne avant de vider le buffer	*/
				if (CopyDatToBind(to, evnS) == YES){
					to->Nbuf++;
					to->Curline++;
				}
			}
			#ifdef UTI_DBG
				if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
	                fprintf(stdout, "\r\t\t\t\t writing:%16s...", to->ReqName);
				}
			#endif

			#ifdef UTI_DBG
				if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
					fprintf(stdout, "\rNbLigne=%0.9ld", to->NbLigne);
				}
			#endif

			/* Pas de nouvelle ligne à ajouter au buffer=> vider en ecrivant*/
			if (FicWriteLine(to) == KO) return KO;

			#ifdef UTI_DBG
				if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
					fprintf(stdout, "\rNbLigne=%0.9ld", to->NbLigne);
				}
			#endif

			/* Vider le buffer:												*/
			to->Nbuf	=	0;
			to->Curline	=	0;
			return (to->status = FIN);
		}else{
			/* Ajouter la ligne Curline de from dans to sans écrire:		*/
			/* On ajoute tous les champs									*/
			if (CopyDatToBind(to, evnS) == YES){
				to->Nbuf++;
				to->Curline++;
			}
		}
	}else{
        #ifdef UTI_DBG
			if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
				fprintf(stdout, "\r\t\t\t\t writing:%16s...", to->ReqName);
			}
        #endif

		#ifdef UTI_DBG
			if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
				fprintf(stdout, "\rNbLigne=%0.9ld", to->NbLigne);
			}
		#endif

		if (FicWriteLine(to) == KO) return KO;

		#ifdef UTI_DBG
			if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
				fprintf(stdout, "\rNbLigne=%0.9ld", to->NbLigne);
			}
		#endif

		/* Vider le buffer:													*/
		to->Nbuf	=	0;
		to->Curline	=	0;
		/* Ajouter la ligne Curline de from dans to sans écrire:			*/
		/* On ajoute tous les champs										*/
		/* On ajoute cette ligne que si le status d'entrée n'est pas FIN	*/
		/* c'est à dire qu'il y a une ligne disponible. En effet, le		*/
		/* buffer plein et la fin de la source peuvent coïncider.			*/
		/* Par contre, pour, les ruptures, on doit copier le SDAt même		*/
		/* lorsque status=FIN.												*/
		if ((status == OK) || (evnS >= 0)){
			if (CopyDatToBind(to, evnS) == YES){
				to->Nbuf++;
				to->Curline++;
			}
		}
		/* Dans le cas des ruptures, si le buffer est plein et que la		*/
		/* source indique FIN, on vide le buffer, MAIS il reste un SDat		*/
		/* à écrire. Comme on ne repassera plus ICI, on doit l'écrire		*/
		/* en vidant le buffer:												*/
		/* En effet, au contraire de la séquence habituelle d'écriture		*/
		/* ou on arrive dans cette présente fonction que si FetchOrRead		*/
		/* a retourné OK (et qu'il reste donc au - 1 ligne à copier),		*/
		/* Les ruptures peuvent appeller la présente fonction avec FIN		*/
		if ((evnS >= 0) && (status == FIN)){

			#ifdef UTI_DBG
				if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
					fprintf(stdout, "\rNbLigne=%0.9ld", to->NbLigne);
				}
			#endif


			/* vidage du buffer:            */			
			if (FicWriteLine(to) == KO) return KO;

			#ifdef UTI_DBG
				if ((to->NbLigne % MAXARRAY == 0) || (to->status == FIN)){
					fprintf(stdout, "\rNbLigne=%0.9ld", to->NbLigne);
				}
			#endif

			to->Nbuf	=	0;
			to->Curline	=	0;
			return(to->status = FIN);
		}
	}
	return  OK;
}
/****************************************************************************/
/* 39) Right_Trim().														*/
/*      Supprime tous les blanc après la chaîne.							*/
/****************************************************************************/
char *Right_Trim(char        *st)
{
	char	*p = &st[strlen(st)-1];
	while ((*p==' ')||(*p=='\t')) p--;
	*(p+1) = '\0';
	return st;
}
/****************************************************************************/
/* 39bis) XRight_Trim().													*/
/*      Supprime tous les caractères de la chaîne tosup figurant en fin de	*/
/* chaîne 'st'.																*/
/* Ainsi, XRigth_Trim("abcdef\t\n \t_", "\t\n _") renverra "abcdef".		*/
/****************************************************************************/
char *XRight_Trim(char *st, char *tosup)
{
	char	*p = &st[strlen(st)-1];

	while (strchr(tosup, *p)) p--;
	*(p+1) = '\0';
	return st;
}
/****************************************************************************/
/* 40) Left_Trim().															*/
/*      Supprime tous les blanc après la chaîne.							*/
/****************************************************************************/
char *Left_Trim(char *st)
{
	char	tampon[STBIG];
	char	*p = st;
	while ((*p==' ')||(*p=='\t')){
		p++;
	}
	strcpy(tampon,  p);
	strcpy(st, tampon);
	return st;
}
/****************************************************************************/
/* 40 bis) XLeft_Trim().													*/
/*      Supprime tous les caractères de la chaîne tosup figurant en début de*/
/* la chaîne 'st'.															*/
/* Ainsi, XLeft_Trim("\t\n \t_abcdef", "\t\n _") renverra "abcdef".			*/
/****************************************************************************/
char *XLeft_Trim(char *st, char *tosup)
{
	char	tampon[STBIG];
	char	*p = st;
	while (strchr(tosup, *p)){
		p++;
	};
	strcpy(tampon,  p);
	strcpy(st, tampon);
	return st;
}
/****************************************************************************/
/* 41bis) XAll_TrimALL().													*/
/*  Supprime tous les caractères appartenant à la chaîne 'tosup', avant,	*/
/*  pendant et après le début/fin de la chaîne 'st' et renvoie 'st' ainsi	*/
/*  modifiée.																*/
/*																			*/
/* Ainsi:																	*/
/* XAll_TrimAll("\t\n_ab\t\n<<chaîne litéralle>>cdef", "\t\n _", "<<",">>")	*/
/* renverra "ab<<chaîne littérale>>cdef".									*/
/*																			*/
/* Cette fonction remplace avantageuseument les fonction Sup_Trim() et		*/
/* sup_TBRC().																*/
/*																			*/
/* Le paramêtre supplmémentaire char *litteral qui peut être NULL, sert à	*/
/* distinguer au sein de la chaîne 'st', un "sous-chaîne" qui est considérée*/
/* comme chaîne littérale et qui ne doit être modifiée en aucun cas.		*/
/* Pour distinguer cette sous-chaîne, il faut connaître le caractère de		*/
/* début et de fin marquant les chaînes littérales.							*/
/* Cela peut être un ' ou bine un " dans certains cas, mais aussi autre		*/
/* chose comme un < et un >, ou bien un << et un >>, un { et un } etc ...	*/
/* ATTENTION: il ne doit pas y avoir de recouvrement entre 'tosup' et les	*/
/* chaînes de début et de fin de littéral.									*/
/*																			*/
/* La fonction prend un nombre variable de paramètres car elle permet de	*/
/* spécifier des caractères qui bien que dans la liste des caractères à		*/
/* supprimer 'tosup', ne seront pas tous supprimés, mais on en garde un seul*/
/* cela peut être pratique lorsque l'on veut garder un espace comme			*/
/* séparateur. Cette option permet également de remplacer 'n' retour		*/
/* chariots ou tabulation, pour ne garder en fin de compte, qu'un espace	*/
/* séparateur.																*/
/****************************************************************************/
char *XAll_TrimALL(char *st, char *tosup, char *open_litteral, char *clos_litteral, ...)
{
	char	*p, *c, keep[10];
	int		islitteral = FALSE, j=0, k = 0, lastspace = FALSE;
	int		ln_open	=	strlen(open_litteral);
	int		ln_clos	=	strlen(clos_litteral);
	va_list	Marker;
	char	ci;


	/* Récupérer la liste des caractères optionnels, dont on doit garder	*/
	/* une occurence au plus:												*/
	va_start (Marker, clos_litteral);
	k	=	va_arg(Marker, int);

	ci	=	va_arg(Marker, char);
	while (j < k){
		keep[j++] = ci;
		ci	=	va_arg(Marker, char );
	}
	va_end   (Marker);
	keep[k] = '\0';

	p = c = st;
	while (p){
		if (*p == '\0'){
			*c='\0';
			break;
		}
		if (!islitteral){
			if (strchr(tosup, *p)){
				/* Là on a 2 cas:											*/
				/* - On a affaire à un caractère séparateur, et on a déjà	*/
				/* écrit un spérateur au tour suivant, donc on est sûrs		*/
				/* qu'au final, on aura au - un séparateur résiduel. Donc on*/
				/* doit supprimer.											*/
				/* - Soit on a pas écrit de caractère de séparation au tour	*/
				/* précédent et dans ce cas on remplace le caractère à		*/
				/* supprimer par un espace, afin de garder tout de même un	*/
				/* séparateur (une tablul peut être remplacée par un espace.*/
				if (k){
					/* On a bien au - un paramètre optionnel:				*/
					if (lastspace){
						p++;
						lastspace = FALSE;
					}else{
						/* Remplacer le caractère par le nouveau spérateur	*/
						/* puis positionner le flag 'lastspace' à VRAI.		*/
						if (strchr(keep, *p)){
							/* Si le caractère à supprimer figure dans ceux	*/
							/* rendre unique, on le laisse mais n'en gardera*/
							/* q'un.										*/
							/* sinon, on supprime.							*/
							*c	=	*p;
							c++; p++;
							lastspace = TRUE;
						}else{
							p++;
						}
					}
				}else{
					/* On saute le caractère appartenant à la chaîne "filtre"	*/
					p++;
				}
			}else{
				/* On copie tel quel, mais on commence par tester si on		*/
				/* passe en mode littéral:									*/
				if (!strncmp(p, open_litteral, ln_open)){
					/* Ouverture du mode littéral:							*/
					islitteral = TRUE;
				}
				/* Dans tous les cas, copie du caractère:					*/
				*c = *p;
				c++;
				p++;
				lastspace = FALSE;
			}
		}else{
			/* islitteral VRAI => on ne change rien mais on commence par	*/
			/* tester si on repasse en non-littéral:						*/
			if (!strncmp(p, clos_litteral, ln_clos)){
				/* Fermeture du mode littéral:								*/
				islitteral = FALSE;
			}
			/* Dans tous les cas, copie du caractère:						*/
			*c = *p;
			c++;
			p++;
		}
	}
	return st;
}
/****************************************************************************/
/* 57 bis) BindFichier( ).													*/
/* But: récupérer à partir d'une chaîne de caractères descriptive de		*/
/* l'action à effectuer, des informations de nature "Bind", mais pour une	*/
/* source fichier et non une source SGBD. Il s'agit en fait d'un WRITE dans	*/
/* un fichier au lieu d'un INSERT ou d'un UPDATE dans une table ORACLE.		*/
/* Sinon le principe reste inchangé.										*/
/*																			*/
/* - pGen:	pointeur sur la structure générale de communication.			*/
/* - Stmt:	chaîne de caractères avec la syntaxe "WRITE INTO nom_fic(:bnd1,	*/
/*			:bnd2, ..., :bndn)".											*/
/*			nom_fic représente un nom de fichier complet avec répertoire et	*/
/*			nom de fichier.													*/
/*			Ensuite, comme pour les requêtes, on a une parenthèse ouvrante,	*/
/*			puis une liste séparée par des virgules, de noms de binds au	*/
/*			format standard, :nom_lect#nom_champ, dans lequel, nom_lect est	*/
/*			le nom/ID attribué par l'utilisateur à la source où puiser les	*/
/*			informations (fichier, SGBD, ...), et où nom_champ est soit un	*/
/*			nom de colonne, dans le cas où la source est un SELECT, ou bien	*/
/*			un nom de champ de fichier.										*/
/* - FmtO:	tableau de formats de sortie (d'écriture dans le fichier) défini*/
/*			par l'utilisateur. Ce tableau sera simplement complété par des	*/
/*			informations "internes", portant sur la façon dont le programme	*/
/*			va effectuer le "Bind" ou lien entre source eet destination.	*/
/* - nfmtO:	nombre d'éléments dans le tableau.								*/
/* - nomfic:nom du fichier extrait en retour depuis la requête:				*/
/*			WRITE INTO nomfic ...											*/
/*																			*/
/****************************************************************************/
short BindFichier(DSO_xGen *pGen, char *Stmt, UTI_TYPO *FmtO, short NfmtO, char *nomfic)
{
	char bndname[200], *pc, *pb;
	short	nbnds;
	char	LectName[100];

	/* extraire le nom du fichier, les noms des binds et renplir FmtO	*/
	/* sachant que la syntaxe est:										*/
	/* WRITE INTO nom_fichier(:lect1#col1,:lect2#col2,:lectn#coln)		*/

	/* Rechercher le nom du fichier qui doit figurer après le WRINT INTO*/
	pb	=	strstr(Stmt, "INTO");
	pb+=strlen("INTO");
	if (!pb) return KO;

	while ((*pb ==' ') || (*pb == '\t') || (*pb == '\n')) pb++;
	pc	=	strchr(pb, '(');
	if (!pc) return KO;
	strncpy(nomfic, pb, pc-pb);
	nomfic[pc-pb] = '\0';
	pb = pc+1;

	/* recherche des binds après les ':'								*/
	nbnds = 0;
	while (1){
		pc = strchr(pb, ':');
		if ((!pc) && (!nbnds)){
			/* Aucune binds dans un fichier out=> KO					*/
			return KO;
		}
		if (!pc){
			break;	/* fini	*/
		}else{
			pb = ++pc;
			/* Recherche de la fin du nom de  la bind en partant de pc	*/
			/* pb reste inchangé pour le tour suivant:					*/

			pc = strchr(pb, ',');		/* , si il y en a 1 suivante:		*/
			if (!pc){
				pc = strchr(pb, ')');	/* ou la dernière					*/
				if (!pc){
					/* ni de  bind suivante, marqué par la virgule, ni de	*/
					/* ) marquant la dernière bind=>KO						*/
					return KO;
				}else{
					/* Dernière: récupérer le nom de bind:					*/
					strncpy(bndname,  pb, pc-pb);
					bndname[pc-pb] = '\0';
				}
			}else{
				/* bind suivante:											*/
				strncpy(bndname,  pb, pc-pb);
				bndname[pc-pb] = '\0';
			}
			/* recherche si il y a un #								*/
			pb = strchr(bndname, '#');
			if (pb){
				*pb = '\0';
				strcpy(LectName, bndname);
				if (FmtO[nbnds].Name) free(FmtO[nbnds].Name);
				FmtO[nbnds].Name = (char *)calloc(strlen(pb+1)+1, sizeof(char));
				strcpy(FmtO[nbnds].Name, ++pb);
			}else{
				strcpy(LectName, "");
				strcpy(FmtO[nbnds].Name, bndname);
			}
			if (ConfigBindVar(pGen, &FmtO[nbnds], LectName) != OK){
				DSO_Erreur(
					pGen,
					"File:%s Line:%d Erreur de bind:%s,%s\n",
					__FILE__,
					__LINE__,
					LectName,
					bndname
				);
				return KO;
			}
			nbnds++;
			pb = pc + 1;
		}
	}

	return OK;
}
/****************************************************************************/
/* 57 ter) FmtOCopy( ).														*/
/* Fonction de copie d'un tableau de formats de sortie UTI_TYPO.			*/
/* Comme pour FtmICopy. Cette fonction n'existait pas jusqu'à ce que l'on	*/
/* gère aussi les écritures vers des fichiers plutôt que vers des tables.	*/
/****************************************************************************/
UTI_TYPO *FmtOCopy(UTI_TYPO *to, UTI_TYPO *FmtO, short n)
{
	short   i;
	
	if (!to){
		/* On alloue, puisque on a pas decrit la structure:					*/
		to	=	(UTI_TYPO *)calloc(n, sizeof(UTI_TYPO));
	}
	for (i = 0; i < n; i++){
		if (FmtO[i].Name){
			if (to[i].Name) free(to[i].Name);
			to[i].Name	=	(char *)calloc(strlen(FmtO[i].Name) +1, (size_t)sizeof(char));
			strcpy(to[i].Name, FmtO[i].Name);
		}else{
			to[i].Name = NULL;
		}
		if (FmtO[i].Sep){
			if (to[i].Sep) free(to[i].Sep);
			to[i].Sep	=	(char *)calloc(strlen(FmtO[i].Sep) +1, (size_t)sizeof(char));
			strcpy(to[i].Sep, FmtO[i].Sep);
		}else{
			to[i].Sep = NULL;
		}
		to[i].posO		=	FmtO[i].posO;
		to[i].poslect	=	FmtO[i].poslect;
		to[i].Type		=	FmtO[i].Type;
		to[i].Lng		=	FmtO[i].Lng;
		to[i].Affich   =	FmtO[i].Affich;
		to[i].Leng		=	FmtO[i].Leng;
		to[i].Prec		=	FmtO[i].Prec;
	}
	return to;
}
/****************************************************************************/
/* 57 qua) UtiWriteCreateFic( ).											*/
/* Ecriture dans un fichier, comme on le fait dans une table, à l'aide des	*/
/* parmamètres suivants:													*/
/* - UTI_LECT   **t:  adresse à renseigner d'UTI_LECT pour l'écriture.		*/
/* - DSO_xGen	*pGen: structure de communication générale.					*/
/* - short		NfmtO: nombre de champs à écrire définis dans la structure	*/
/*              de format out.												*/
/* - UTI_TYPI	*FmtO: structure de format (static) mais que l'on recopiera	*/
/*              en dynamyque pour pouvoir utiliser free() de manière		*/
/*              homogène à la destruction de l'UTI_LECT.					*/
/* - Stmt:   méthode utilisé pour écrire dans la fichier, comme une			*/
/*              requète avec la syntaxe: WRINTE INTO nom_fichier(:lect#col1,*/
/*              ..., :lect#coln).											*/
/* Ainsi, avec Stmt, on connait à la fois le nom du fichier ainsi que		*/
/* toutes les adresses des  buffers que l'on pourra "binder" au sens fichier*/
/* du terme.																*/
/* - Whead:  VRAI si on doit écrire le nom des champs en entête, FAUX sinon.*/
/****************************************************************************/
DLLSO	short UtiWriteCreateFic(
			UTI_LECT	**t,
			DSO_xGen	*pGen,
			short		NfmtO,
			UTI_TYPO	*FmtO,
			char		*Stmt,
			char		*ReqName,
			short		Whead)
{
	short	codret=0, i, j;
	char nomfic[300];
	
	DSO_Trace(pGen, 2,"Init Struc de Ecriture Fichier:%s...\n", ReqName);
	*t	=	NULL;
	*t	=	(UTI_LECT *)calloc(1, sizeof(UTI_LECT));
	if (!(*t)) return KO;
	
	/* Zone sur laquelle pointera le sprintf:							*/
	(*t)->tampon	=	(char *)calloc(STBIG, sizeof(char));
	/* Tampon de structure:												*/
	(*t)->buffer	=	(char *)calloc(STBIG, sizeof(char));

	(*t)->ReqName	=	(char *)calloc(RQNAM, sizeof(char));
	(*t)->SyncOrder	=	-1;
	/* On ne bufferise pas pour la lecture des fichiers:					*/
/* A supprimer car calloc donc déjà initiaalisé t à NULL/0 ...*/
	(*t)->Curline	=	0;	/* Ligne courrante dans le buffer de FETCH.		*/
/* A supprimer car calloc donc déjà initiaalisé t à NULL/0 ...*/
	(*t)->Nbuf		=	0;	/* Nombre d'elt significatifs dans la buffer	*/
	/* Nb maxi d'elts valides chargés par FETCH:							*/
	(*t)->Maxbuf	=	MAXARRAY;
	/* On copie Handle en allouant la mémoire pour rendre indépendant		*/
	/* la structure de lecture du caractère autmatic ou non de la classe	*/
	/* de stockage lors de la destruction.									*/
	(*t)->Handle	=	(s_Fichier *)calloc(1, sizeof(s_Fichier));


	/* Récupérer le nom du fichier, puis les adresses des Binds de fichier:	*/
	/* En procédant à l'analyse de la pseudo-requète:						*/
	/* Cela consiste à récupérer pour chaque champ à écrire, le n° de la	*/
	/* source de lecture poslect correspondante, ainsi que la position de la*/
	/* source posO.															*/
	/* Remarque: dans ce cas on ne peut plus écrire les champs dans un autre*/
	/* ordre que celui défini dans le tableau static du HEADER, mais ce		*/
	/* n'est pas vraiment grave (à l'utilisateur d'écrire les champs dans	*/
	/* l'ordre qu'il veut!!).												*/
	/* En théorie, la fonction CopyDatToBind devrait alors fonctionner		*/
	/* pareil pour les fichiers et les requètes SGBD.						*/
	(*t)->FmtO			=	FmtOCopy((*t)->FmtO, FmtO, NfmtO);
	codret = BindFichier(pGen, Stmt, (*t)->FmtO, NfmtO, nomfic);
	if (codret != OK){
		(*t)->status = KO;
		return KO;
	}

	/* Allouer le tableau de pointeurs de structures:						*/
	/* Dans ce cas particulier, pour l'instant Nchp et NfmtI sont <=>		*/
	(*t)->Data		=	(void ***)calloc( (*t)->Maxbuf, sizeof(void **));
	for (i = 0; i < (*t)->Maxbuf; i++){
		(*t)->Data[i]	=	(void **)calloc(NfmtO, sizeof(void *));
		/* Reserve de mémoire pour les  pointeur qui seront initialisés +	*/
		/* tard lors du transfert de mémoire depuis la(lre) source(s) de	*/
		/* lecture associée(s) afin d'écrire dans le fichier.				*/
		/* Il est imporatnt de réserver assez de mémoire ICI pour			*/
		/* réceptionner tous les champs sans déborder.						*/
		for (j = 0; j < NfmtO; j++){
			(*t)->Data[i][j]	=	(char *)calloc((*t)->FmtO[j].Lng, sizeof(char));
		}
	}
	/* Renseignements concernant la construction du s_Fichiier				*/
	strcpy((*t)->Handle->nomtot, nomfic);
	(*t)->Handle->hFichier	=	fopen((*t)->Handle->nomtot, "w");
	strcpy((*t)->Handle->nomfic, "");
	strcpy((*t)->Handle->nomrep, "");
/* A supprimer car calloc donc déjà initiaalisé Hande à NULL/0 ...*/
	(*t)->Handle->NbEnreg	=	0;
	if (!(*t)->Handle->hFichier){
		DSO_Erreur(
			pGen,
			"File:%s Line:%d Erreur ouverture fichier:%s\n",
			__FILE__,
			__LINE__,
			(*t)->Handle->nomfic
		);
		(*t)->status = KO;
	}
	(*t)->nHead			=	Whead;
	(*t)->FetchOrRead	=	ReadLine;
	(*t)->PostFetch		=	NULL;

	(*t)->UpdatOrWrit	=	WriteLine;
	(*t)->TypeLecture	=	FICWR;
	(*t)->NfmtO			=	NfmtO;

	/* Copier le tableau d'entrée FmtO vers (*t)->FmtO sur NfmtO éléments   */
	/* Remarque: on ne copie plus l'adresse statique d'une variable externe,*/
	/* mais on alloue puis copie le contenu. Ainsi, à la destruction, il	*/
	/* faudra désallouer													*/
	(*t)->Nchp			=	NfmtO;
	(*t)->NWarnErr		=	WARNON;
	(*t)->LWarnErr		=	WARNERR;
	(*t)->pGen			=	pGen;
/* A supprimer car calloc donc déjà initiaalisé t à NULL/0 ...*/
	(*t)->NbLigne		=	0;
/* A supprimer car calloc donc déjà initiaalisé t à NULL/0 ...*/
	(*t)->WHEN			=	NULL;

	/* Recherche emplacement libre dans tableau de l'ensemble des sources:	*/
	for (i = 0; i < MAX_LECT; i++){
		if (!pGen->TbLect[i]) break;
	}
	if ((i == MAX_LECT-1) || ((*t)->status == KO)){
		DSO_Erreur(
			pGen,
			"File:%s Line:%d nb maxi de src Lect/Ecri (%d) dépassé !\n",
			__FILE__,
			__LINE__,
			MAX_LECT
		);
		FreeLect(*t);
		*t	=	NULL;
		return KO;	/* plus de place */
	}
	/* On a le 1er indice "réutilisable" pour stocker le pointeur:			*/
	pGen->TbLect[i]	=	(*t);
	(*t)->poslect	=	i;

	/* Nom Symbolique de la requête:										*/
	if (
		 (ReqName) &&
		 stricmp(ReqName, "none") &&
		 stricmp(ReqName, "") &&
		 stricmp(ReqName, "requete")){
		strcpy((*t)->ReqName, ReqName);
	}else{
		/* Nom par défaut de structure de lecture: ReqnamXX ou XX est le n°	*/
		/* incrémental de connection du CURSEUR correspondant:				*/
		sprintf((*t)->ReqName, "FICWrite%0.2d", (*t)->poslect);
	}
	pGen->nlect++;
	DSO_Trace(
		pGen,
		2,
		"Init Struc de Ecriture Fichier:%s...ok\n",
		ReqName
	);
	if ((*t)->status != OK) return KO; else return OK;
}
/****************************************************************************/
/* 58 bis) UtiLectCreateAVLReq( ).											*/
/* Même fonction que UtiLectCreateListReq, sauf que l'on passe les éléments	*/
/* d'index sous forme de tableau de chaînes de caractères avec un compteur	*/
/* plutôt qu'un nombre d'arguments variables. Cela est nécessaire car, lors	*/
/* d'appels automatisés/générés, on ne sait  pas à l'avance quels seront ni	*/
/* combien seront les arguments de la clé d'index.							*/
/* Dans cette version de la fonction c'est toujours un AVL que l'on charge,	*/
/* donc le paramètre isavl n'est pas nécessaire.							*/
/****************************************************************************/
DLLSO	int	UtiLectCreateAVLReq
					(
						char		*user,
						char		*pass,
						char		*base,
						UTI_LECT	**t,
						DSO_xGen	*pGen,
						char		*DynStmt,
						char		*ReqName,
						int			nkey,		/* nombre de champs d'indexs*/
						char		**tbkey
						)

{
	UTI_LECT	*f1;
	UTI_LST		*line;	/* liste chargée				*/
	AVLT		*avl;			/* ou arbre AVL si l'on préfère */
	int			i, Retour;
	char		*ci;
	NODE		*newnd;

	*t	=	(UTI_LECT *)calloc(1, sizeof(UTI_LECT));
	if (!*t) return KO;
	(*t)->ReqName	=	(char *)calloc(RQNAM, sizeof(char));
	(*t)->pGen		=	pGen;
	/* Allouer le tableau de pointeurs de structures:						*/
	(*t)->Maxbuf	=	1;	/* pour une liste, pas de tableau MAXARRAY	*/
	(*t)->Data		=	(void ***)calloc( (*t)->Maxbuf, sizeof(void **));
	for (i = 0; i < (*t)->Maxbuf; i++){
		(*t)->Data[i]	=	NULL;
	}
	(*t)->Curline		=	0;
	(*t)->Nbuf			=	0;
	(*t)->Maxbuf		=	1;	/* pour une liste, pas de tableau MAXARRAY	*/
	(*t)->WHEN			=	NULL;
	(*t)->TypeLecture	=	LISTE;
	(*t)->NfmtO			=	0;
	(*t)->FmtO			=	NULL;
	(*t)->NWarnErr		=	WARNERR;
	(*t)->LWarnErr		=	WARNERR;
	/* Le membre data sera rempli automatiquement par la description select_dp	*/
	/* On initialise ni le tableau de bufferisation, ni les pointeurs des		*/
	/* pseudo-structures:														*/
	(*t)->NbLigne		=	0;
	(*t)->SyncOrder		=	-1;
	/* Nom Symbolique de la requête:			*/
	if ((ReqName) && stricmp(ReqName, "none") && stricmp(ReqName, "") && stricmp(ReqName, "requete")){
		strcpy((*t)->ReqName, ReqName);
	}else{
		/* Nom par défaut de la structure de lecture: ReqnamXX ou XX est le n°	*/
		/* incrémental de connection du CURSEUR correspondant:					*/
		sprintf((*t)->ReqName, "LISTRead%0.2d", (*t)->cnx);
	}
	/* Recherche emplacement libre dans tableau d'ensemble des sources:		*/
	for (i = 0; i < MAX_LECT; i++){
		if (!pGen->TbLect[i]) break;
	}
	if (i == MAX_LECT-1){
		DSO_Erreur(
			pGen,
			"File:%s Line:%s Nombre Maxi de src Lect/Ecri (%d) dépassé!\n",
			__FILE__,
			__LINE__,
			MAX_LECT
		);
		FreeLect(*t);
		*t	=	NULL;
		return KO; /* plus de place */
	}
	/* On a le 1er indice "réutilisable" pour stocker le pointeur:			*/
	pGen->TbLect[i]	=	(*t);
	(*t)->poslect	=	i;
	pGen->nlect++;

	(*t)->FetchOrRead	=	BTreeLine;
	(*t)->PostFetch		=	NULL;

	/* -------------------------------------------------------------------- */
	/* Initialisation de la source de lecture.								*/
	/* -------------------------------------------------------------------- */
	Retour =
		UtiLectCreateFAuto(
			user, pass, base,
			&f1, pGen, DynStmt, ReqName
		);
	/* -------------------------------------------------------------------- */
	/* Création/réservation de l'AVL:										*/
	/* -------------------------------------------------------------------- */
	avl			=	(AVLT *)calloc(1, sizeof(AVLT));
	avl->fmt	=	f1->FmtI;	/* on pointe mais ne copie pas			*/
	avl->lec	=	f1;
	(*t)->avl	=	avl;
	avl->Cmp2	=	StdYCmp;
	/* -------------------------------------------------------------------- */
	/* Maintenant il faut définir l'index et donc la clé:					*/
	/* - tbpos et nelt														*/
	/* - tableau des modif[] des "modifiers"								*/
	/*   allocation: MAX_SORT_COL colonnes d'Index maxi:					*/
	/* -------------------------------------------------------------------- */
	avl->tbpos	=	(int *)calloc(MAX_SORT_COL, sizeof(int));
	avl->modif	=	(int *)calloc(MAX_SORT_COL, sizeof(int));

	/* -------------------------------------------------------------------- */
		DSO_Trace(pGen, 3,"Chargement INDEX %s(\n", ReqName);
	/* -------------------------------------------------------------------- */
	for (i = 0; i < nkey; i++){
		ci	=	tbkey[i];
		if (ci){
			/* -------------------------------------------------------- */
			/* Appeler la configuration des "modifiers" d'ordre de TRI:	*/
			/* -------------------------------------------------------- */
			ConfigIdxCols(pGen, avl, ci);
		}else{
			break;  /* NULL marque la fin   */
		}
	}
	if (nkey == 1){
		DSO_Message(pGen, -1,"\n");
	}
	DSO_Message(pGen, -4,")\n");
	/* -------------------------------------------------------------------- */
	/* Association d'une lliste linéaire.									*/
	/* -------------------------------------------------------------------- */
	(*t)->memlist	=	avl->lsnodes	=
		NewListF( StdFillO, LstDellO, StdFindO );
	/* -------------------------------------------------------------------- */
	/* Boucle d'insertion des clés dans l'INDEX:							*/
	/* Remplir la liste et l'ARBRE.		.									*/
	/* -------------------------------------------------------------------- */
	while ((Retour =f1->FetchOrRead(f1)) == OK){
		newnd			=	(NODE *)calloc(1, sizeof(NODE));
		newnd->key		=	f1->Data[f1->Curline];
		newnd->lsdata	=	NewListV();
		if (AVLInsert(avl, newnd)!=OK){
			break;
		}
	}
	/* -------------------------------------------------------------------- */
	/* Initialisation des listes pour préparer un parcours éventuel des		*/
	/* données:																*/
	(*t)->memlist->cur	=	(*t)->memlist->first;
	line				=	(UTI_LST *)((*t)->memlist->cur->data);
	line->cur			=	line->first;
	/* Copie des formats pour conserver les capacités de comparaison et		*/
	/* autres, puisque l'on supprime la structure initiale f1.				*/
	(*t)->NfmtI			=	f1->NfmtI;
	(*t)->Nchp			=	f1->NfmtI;
	(*t)->FmtI		=	FmtICopy((*t)->FmtI, f1->FmtI, f1->NfmtI);
	(*t)->avl->lec	=	(*t);
	(*t)->avl->fmt	=	(*t)->FmtI;
	/* 4: destruction de la structure de lecture temporaire 'f1'			*/
	/*    utilisée pour le chargement:										*/
	UtiLectDelete(f1);
	DSO_Trace(pGen, 3,"Init Struc de Lecture(1)...ok\n");
	return OK;
}
/****************************************************************************/
/* 59 bis) UtiLectCreatAVLOnly( ).											*/
/* Même fonction que les autres, sauf qu'on ne fait que préparer un AVL.	*/
/* Il suffira d'ajouter des pseudo-structures à la demande, grâce à une		*/
/* fonction Add() par exemple.												*/
/* La présente structure, sera donc juste  initialisée, il ne restera plus	*/
/* qu'à effectuer les appels 'AVLInsert(avl, newnd);' lorsque l'on voudra.	*/
/* On ne passe pas non plus une chaîne de requête.							*/
/* On a pas besoin de se connecter à l'inéruer on peut le faire depuis		*/
/* l'exterieur, puisque ICI on n'exécute aucune requête						*/
/****************************************************************************/
DLLSO	int	UtiLectCreatAVLOnly
					(
						UTI_LECT	**t,
						DSO_xGen	*pGen,
						char		*ReqName,
						int			nkey,		/* nombre de champs d'indexs*/
						char		**tbkey,
						UTI_TYPI	*fmti,
						int			nfmti
						)

{
	AVLT		*avl;			/* ou arbre AVL si l'on préfère */
	int			i;
	char		*ci;

	/* ------------------------------------------------------------------------ */
	/* Initialisation des variables et champs servant à la création/gestion de	*/
	/* l'AVL:																	*/
	DSO_Trace(pGen, 2,"Initialisation d'un AVL pour ajouts successifs...\n");

	*t	=	(UTI_LECT *)calloc(1, sizeof(UTI_LECT));
	if (!*t) return KO;
	(*t)->ReqName	=	(char *)calloc(RQNAM, sizeof(char));
	(*t)->pGen		=	pGen;
	/* Allouer le tableau de pointeurs de structures:						*/
	(*t)->Maxbuf	=	1;	/* pour une liste, pas de tableau MAXARRAY	*/
	(*t)->Data		=	(void ***)calloc( (*t)->Maxbuf, sizeof(void **));
	for (i = 0; i < (*t)->Maxbuf; i++){
		(*t)->Data[i]	=	NULL;
	}
	(*t)->Curline		=	0;
	(*t)->Nbuf			=	0;
	(*t)->Maxbuf		=	1;	/* pour une liste, pas de tableau MAXARRAY	*/
	(*t)->WHEN			=	NULL;
	(*t)->TypeLecture	=	LISTE;
	(*t)->NfmtO			=	0;
	(*t)->FmtO			=	NULL;
	(*t)->NWarnErr		=	WARNERR;
	(*t)->LWarnErr		=	WARNERR;
	/* Le membre data sera rempli automatiquement par la description select_dp	*/
	/* On initialise ni le tableau de bufferisation, ni les pointeurs des		*/
	/* pseudo-structures:														*/
	(*t)->NbLigne		=	0;
	(*t)->SyncOrder		=	-1;
	/* Nom Symbolique de la requête:			*/
	if ((ReqName) && stricmp(ReqName, "none") && stricmp(ReqName, "") && stricmp(ReqName, "requete")){
		strcpy((*t)->ReqName, ReqName);
	}else{
		/* ---------------------------------------------------------------- */
		/* Nom par défaut de la structure de lecture: ReqnamXX ou XX est n°	*/
		/* incrémental de connection du CURSEUR correspondant:				*/
		sprintf((*t)->ReqName, "DummyRead%0.2d", (*t)->cnx);
	}
	/* -------------------------------------------------------------------- */
	/* Chargement par une requête ou une table (ce qui revient au même) d'un*/
	/* arbre binaire de recherche ou dictionnaire, indexé sur				*/
	/* 'tbkey[0...nkey]'.													*/
	DSO_Trace(pGen, 3,"Chargement dictionnaire AVL(nombre clés=%d), Identifiant=>:%s...\n", nkey, ReqName);

	/* -------------------------------------------------------------------- */
	/* Recherche emplacement libre dans tableau d'ensemble des sources:		*/
	for (i = 0; i < MAX_LECT; i++){
		if (!pGen->TbLect[i]) break;
	}
	if (i == MAX_LECT-1){
		DSO_Erreur(
			pGen,
			"File:%s Line:%s Nombre Maxi de source E/S(=%d) dépassé!\n",
			__FILE__,
			__LINE__,
			MAX_LECT
		);
		FreeLect(*t);
		*t	=	NULL;
		return KO; /* plus de place */
	}
	/* On a le 1er indice "réutilisable" pour stocker le pointeur:			*/
	pGen->TbLect[i]	=	(*t);
	(*t)->poslect	=	i;
	pGen->nlect++;

	avl			=	(AVLT *)calloc(1, sizeof(AVLT));
	(*t)->avl	=	avl;
	avl->Cmp2	=	StdYCmp;
	/* Maintenant il faut définir l'index et donc la clé:				*/
	/* - tbpos et nelt													*/
	/* allocation: MAX_SORT_COL colonnes d'Index maxi:							*/
	avl->tbpos	=	(int *)calloc(MAX_SORT_COL, sizeof(int));
	avl->modif	=	(int *)calloc(MAX_SORT_COL, sizeof(int));

	/* -------------------------------------------------------------------- */
	DSO_Trace(pGen, 3,"Chargement INDEX %s(\n", ReqName);
	/* -------------------------------------------------------------------- */
	/* La détermination de l'ordre réél et de l'ascendance, descendance des	*/
	/* champs participant au tri est déterminée ci-dessous.					*/
	/* -------------------------------------------------------------------- */
	for (i = 0; i < nkey; i++){
		ci	=	tbkey[i];
		if (ci){
			/* ------------------------------------------------------------ */
			/* Appeler la configuration des "modifiers" d'ordre de TRI:		*/
			/* ------------------------------------------------------------ */
			ConfigIdxCols(pGen, avl, ci);
		}else{
			break;  /* NULL marque la fin   */
		}
	}
	if (nkey == 1){
		DSO_Message(pGen, -1,"\n");
	}
	DSO_Message(pGen, -4,")\n");
	/* -------------------------------------------------------------------- */
	/* Initialisation de la liste globale des Nodes de l'arbre.				*/
	DSO_Trace(pGen, 5,"Création liste linéaire générale des Nodes ordonnés\n");
	(*t)->memlist = avl->lsnodes = NewListF( StdFillO, LstDellO, StdFindO );

	/* Copie des formats pour conserver les capacités de comparaison et		*/
	/* autres,																*/
	(*t)->NfmtI			=	nfmti;
	(*t)->Nchp			=	nfmti;
	(*t)->FmtI		=	FmtICopy((*t)->FmtI, fmti, nfmti);
	(*t)->avl->lec	=	(*t);
	(*t)->avl->fmt	=	(*t)->FmtI;


	/* -------------------------------------------------------------------- */
	/* Trace de sortie "correcte" de la fonction:							*/
	DSO_Trace(pGen, 2,"Fin retour==ok\n");
	return OK;
}
#define	SUM	1
#define	CNT	2
#define	CUM	3
#define	INI	4
#define	AXI	5
/****************************************************************************/
/* 79 bis) voir explication en entête de 79)								*/
/* Ajout des expression SUM(), COUNT() ...									*/
/****************************************************************************/
DLLSO	int UtiLectInitRupt3(
			UTI_LECT	*l,			/* Lecture		*/
			short		Nevnt,		/* Nb EvntRupt	*/
			MASK		*MaskRupt,	/* Déclencheur	*/
			UTI_FCTRUPT	*EvnRupt,	/* Déclenchées	*/
			short		NRupt,		/* Nb Chps Rupt	*/
			short		NCalc, ...)	/* NbCalc		*/
{
	int			i, j, neS, e, niveau[MAXRUPT];
	char		*rptni, *rcalni;
	UTI_TYPI	*tbin;
	va_list		Marker;
	char		*pc, expr[STBIG], LectName[30], *px, *strop, *pb, strniv[10], str[250];
	int			LngLname;
	DSO_xGen	*pGen = l->pGen;
	UTI_LECT	*lsrc;
	int			Nchp, nadd = 0;
	
	if (l->refsync){
		/* Si il y a une référence de synchro, le nombre de lignes			*/
		/* précédentes à sauver est le nombre d'évènements de synchro:		*/
		neS = l->refsync->NEvts;
	}else{
		/* Sinon le nombre de lignes précédentes à sauvegarder est de 1:	*/
		neS = 1;
	}
	/* Allocation du tableau de "pseudo-structures lignes précédentes:		*/

	/* D'abord, on regarde si il y a qq chose à libérer du point de vue		*/
	/* "ruptures", dès fois que l'on réutilise une structure ayant déjà		*/
	/* servi à une autre rupture, et, qui n' a jamais été supprimée. Après	*/
	/* tout c'est autorisé.													*/
	/* Dans ce cas on commence par désallouer avant d'allouer.				*/
	if (l->SDat){
		/* Si on a déjà l->SDat, c'est probablement que l'on a une rupture	*/
		/* déjà définie qui a alloué ce SDat pour contrôle de tri ou		*/
		/* utilisation précédente.											*/
		/* Si SDat a déjà été alloué par l'initialisation d'une Rupture		*/
		/* On libère tout, car la nouvelle rupture va allouer non seulement	*/
		/* SDat pour les champs "normaux", mais en plus pour les champs		*/
		/*calculés. En plus attention Nchps est 'incrémenté' à chaque fois	*/
		/* que l'on entre ICI  !!											*/
		for (e = 0; e < neS; e++){
			if (l->SDat[e]){
				for (i = 0; i < l->NfmtI; i++){
					if (l->SDat[e][i]) free(l->SDat[e][i]);
				}
				free(l->SDat[e]);
			}
		}
		free (l->SDat);
	}
	/* En théorie: libérer aussi entre Nfmti et Nchps, et réinitialise les	*/
	/* champs eux-même (ci-dessus).											*/


	/* Allocation à proprement parler:										*/
	l->SDat		=	(void ***)calloc(neS, sizeof(void **));
	l->NRupt	=	NRupt;
	/* Allocation du tableau des positions des champs de rupture:			*/
	/* Ce sont les postion (en partant de 0) dans la(les) structure(s)		*/
	/* source(s), de la variable passée en paramètre sous la forme d'une	*/
	/* 'source#colonne'.													*/
	l->OrdeRupt	=	(int *)malloc(NRupt*sizeof(int));

	/* Marquage du début de la liste variable des arguments:				*/
	va_start (Marker, NCalc);

	/* Remarque: pour les 'NRupt' 1ères chaînes, il s'agit de noms "simples"*/
	/* puisqu'il s'agit des noms de rupture, et que la rupture n'est basée	*/
	/* que sur une source unique. Donc ces NRupt 1er champs, on a des noms	*/
	/* comme 'guichet', 'contrat','codbaqnu' pour une rupture sur comptes.*/
	i	=	0;
	while (i < NRupt){
		/* Il faut alors tenter de lire un nom de champ de rupture			*/
		rptni	=	va_arg(Marker, char *);
		if (rptni){
			/* Rechercher la position de rptni dans la structure			*/
			for (j = 0; j < l->NfmtI; j++){
				if (!stricmp(rptni, l->FmtI[j].Name)) break;
			}
			/* si non trouvé j=l->NfmtI =>Erreur:							*/
			if (j == l->NfmtI){
				DSO_Erreur(
					pGen,
					"File:%s Line:%d: champ de rupture:%s inexistant\n",
					__FILE__,
					__LINE__,
					rptni
				);
				return KO;
			}else{
				/* Stockage de l'indice du champ de rupture dans le tableau	*/
				/* dédié à cet effet.										*/
				l->OrdeRupt[i]	=	j;
			}
			/* Passer au champ de rupture suivant:							*/
			i++;
		}else{
			DSO_Erreur(
				pGen,
				"File:%s Line:%d: champ de rupture=NULL\n",
				__FILE__,
				__LINE__
			);
			return KO;
		}
	}
	/* Une fois identifiées tous les champs de rupture, on essaie de créer	*/
	/* les champs pour porter les résultats des calculs:					*/
	/* Les noms passés en paramètres seront non pas les nom des variables   */
	/* contenant le résultat du calcul elles-mêmes (somme ou comptage), mais*/
	/* un "codage" représentant la variable "source" à partir de laquelle on*/
	/* doit effectuer le calcul. Cela présente l'avantage de permettre de   */
	/* récupérer le bon type de donnée pour la variable "calculée".			*/
	/* On opte pour le même "codage" que pour le référencement des BindsVars*/
	/* d'écriture: "ReqName1#nbrtival".										*/
	/* Cependant, il nous faut générer un nom pour cette variable calculée. */
	/* Deux options se proposent alors:										*/
	/* - Soit on rajoute un autre paramètre à chaque fois après le nom de la*/
	/*   variable source.													*/
	/* - Soit on génère un nom automatiquement à partir de la variable		*/
	/*   source, ce qui évite de passer une liste de couples de nom et		*/
	/*   permet de ne passer que le nom de chacune des sources.				*/
	/* C'est pour l'instant cette 2nde solution qui est adoptée.			*/
	/* Par exemple, si la variable source du calcul est nbrtival, le nom    */
	/* passé en paramètre sera ReqName1#nbrtival, et le nom généré sera:    */
	/* TOTnbrtival. On avisera par la suite si c'est la meilleure solution  */
	/* ou non.																*/
	i	=	0;
	/* Tout d'abord, il nous faut réallouer un tableau de la taille			*/
	/* suffisante pour ajouter les NCalc variables supplémentaires calculées*/
	/* associées à la structure:											*/
	tbin	=	(UTI_TYPI *)calloc(l->NfmtI + NCalc, sizeof(UTI_TYPI));
	/* Copier le tableau existant dans le nouveau tableau aggrandi:			*/
	memcpy(tbin, l->FmtI, l->NfmtI*sizeof(UTI_TYPI));
	/* Libérer l'ancien tableau qui ne sert plus:							*/
	free(l->FmtI);
	/* Faire pointer le tableau de la structure sur notre nouveau tableau:  */
	l->FmtI	=	tbin;
	/* Adapter le nombre total de champs pour tenir compte à la fois des    */
	/* variables qui proviennent de la source de lecture (requète ou fichier*/
	/* ) ainsi que des variables supplémentaires allant des indices NfmtI à */
	/* Nchp, qui sont des variables calculées par le programme que ce soit  */
	/* dans le cadre des ruptures, des synchronisations, ou même au cour des*/
	/* lectures "simples" (dans ce cas ce sont de simples règles de gestion */
	/* qui génère un champ en fonction d'un ou de plusieurs autres champs.  */
	Nchp = l->NfmtI + NCalc;
	/* On tente de récupérer les NCalc arguments variables passés en		*/
	/* paramètres à la fonction:											*/
	l->NevtAuto = 0;
	while (i < NCalc){
		/* Il faut alors tenter de lire un nom de champ de rupture			*/
		/* Après décomposition du nom de la variable source qui doit		*/
		/* sommée (SUM()) ou comptée (COUNT(*)), on pourra créer le			*/
		/* champ de stockage du résultat du calcul.							*/
		/* Comme pour les "PlaceHolders" de BindsVariables d'écriture,		*/
		/* et comme plusieurs sources peuvent avoir des champs de même		*/
		/* nom: afin de trouver le bon champ, on doit passer comme nom		*/
		/* variable "source", une chaîne dont la syntaxe est la suivante	*/
		/* NomSourceLecture#NomChamp.										*/
		/* Par exemple, pour SUMmer la variable "nbrtival" de la			*/
		/* structure de lecture nommée "ReqName1" (que ce soit une			*/
		/* requête SGBD ou un fichier d'entrée), on codera le nom:			*/
		/* "ReqName1#nbrtival".												*/
		/* Récupération du nom composé sous forme de char* qui doit être	*/
		/* non NULL.														*/
		rcalni = va_arg(Marker, char *);
		if (rcalni){
			/* Recherche du séparateur #: si celui-ci n'est pas présent     */
			/* le champ "source" est supposé provenir de la structure       */
			/* courante de rupture elle-même (pointeur l).					*/

			strcpy(expr, rcalni);
			Sup_Trim(expr);
			Upper(expr);

			/* Recherche, identification de l'opérateur, puis suppression de*/
			/* la chaîne pour ne laisser que source#colonne à partir de:	*/
			/* 'SUM(source#colonne)'. Dans une 1er temps on se limiter à des*/
			/* expressions simples. Les expressions emboîtées pourraient	*/
			/* peut être bien être traitées par la fonction SyntaxAnalyze.	*/
			strop	=	NULL;
			if (px = strstr(expr, "SUM")){
				/* Somme du groupe de rupure (niveau le plus fin)			*/
				l->op[l->NevtAuto]		=	SUM;
				strop	=	"SUM";
			}else
			if ((!px) && (px = strstr(expr, "CNT"))){
				/* Nombre d'elts du groupe de rupure (niveau le plus fin)	*/
				l->op[l->NevtAuto]		=	CNT;
				strop	=	"CNT";
			}else
			if ((!px) && (px = strstr(expr, "CUM"))){
				/* Nombre cumulé du groupe de rupure (niveau le plus fin)	*/
				l->op[l->NevtAuto]		=	CUM;
				strop	=	"CUM";
			}else
			if ((!px) && (px = strstr(expr, "INI"))){
				/* Minimum dans le groupe de rupure (niveau le plus fin)	*/
				l->op[l->NevtAuto]		=	INI;
				strop	=	"INI";
			}else
			if ((!px) && (px = strstr(expr, "AXI"))){
				/* Maximum dans le groupe de rupure (niveau le plus fin)	*/
				l->op[l->NevtAuto]		=	AXI;
				strop	=	"AXI";
			}else
			if (!px){
				strop = "TOT";
			}

			/* Pointer la parenthèse ouvrante:								*/
			if (px){
				pc	=	strchr(px, '(');
				if (!px){
					DSO_Erreur(
						pGen,
						"File:%s Line:%d: '(' attendue pour l'opérateur:%s()\n",
						__FILE__,
						__LINE__,
						px
					);
					return KO;
				}
				/* Recherche de la parenthèse fermante suivante:				*/
				pb	=	strchr(px+1, ')');
				if (!pb){
					DSO_Erreur(
						pGen,
						"File:%s Line:%d: ')' attendue pour l'opérateur:%s()\n",
						__FILE__,
						__LINE__,
						px
					);
					return KO;
				}
				*pb = '\0';
				/* Extraire la virgule optionnelle comprise dans SUM(niv, nom)	*/
				px = strchr(pc, ',');
				if (px){
					/* Extraire le niveau compris entre la '(' et la ','		*/
					strncpy(strniv, pc+1, px-pc-1);
					strniv[px-pc-1] = '\0';
					niveau[l->NevtAuto]		= atoi(strniv);
					pc = px;
				}else{
					/* Ce n'est pas une erreur, mais simplement le niveau est 0	*/
					niveau[l->NevtAuto] = 0;
				}
				/* Extraire la chaîne comprise entre les 2 parenthèses:			*/
				/* On verra comme gérer élégamment les niveau de ruptures qui	*/
				/* toutes peuvent avoir des CallBacks Standards.				*/
				strncpy(str, pc+1, pb-pc-1);
				str[pb-pc-1] = '\0';

				if (niveau[l->NevtAuto]){
					nadd = 1;
				}else{
					nadd = 0;
				}
				/* Positionner l'indice de la vairiable automatique courante:	*/
				l->CalcAuto[l->NevtAuto] = l->NfmtI + i;
				l->NevtAuto++;
			}else{
				strcpy(str, expr);
				nadd = 0;
			}


			/* Analyse cette chaîne qui doit être au format "référence" de	*/
			/* variable de source de lecture. 'source#colonne'.				*/
			pc = strchr(str, '#');
			if (pc){
				/* Il existe un préfixe de Lecture:							*/
				LngLname = pc - str;
				/* Extraction du nom de préfixe:							*/
				strncpy(LectName, str, LngLname);
				LectName[LngLname] = '\0';
				/* Extraction du reste de la reférence variable:			*/
				pc++;
				/* On pointe après le # sur le véritable nom de champ		*/
			}else{
				/* Pas de # séparateur, donc le nom est simple:				*/
				pc = str;
				strcpy(LectName, "");
			}
			/* Ensuite on génère le nom de la variable recevant le          */
			/* résultat du calcul, par convention 'OPEcolonne', où 'OPE'	*/
			/* est une des opérateurs parmis 'SUM' , 'CNT', ... et 'colonne'*/
			/* le nom d'un des champs de pseudo structrue de source de		*/
			/* lecture qu'elle soit colonne ORACLE ou bien champ de fichier	*/
			/* Allouer place pour nom du champ de Référence Variable:       */
			l->FmtI[l->NfmtI+i].Name = (char *)calloc(strlen(pc) + strlen("OPE") + nadd + 1, 1);
			/* Et copier le nom de la variable réceptrice:					*/
			/* Remarque: comme on peut avoir des totaux portant sur la      */
			/* même variable mais à des niveaux d'agregation différents,	*/
			/* on rajoute un n° de variable, pour qu'elles aient toutes		*/
			/* des noms différents.											*/
			strcpy(l->FmtI[l->NfmtI+i].Name, pc);
			/* Appel à la fonction de configuration de la UTI_TYPI:         */
			/* On la CAST en UTI_TYPO, car c'est ce type de donnée qui      */
			/* est requis. Cependant, comme les 2 structures on les         */
			/* mêmes champ, la fonction se comporte de la même façon que	*/
			/* l'on passe une variable d'un type ou de l'autre.				*/
			if (ConfigBindVar(
					pGen,
					(UTI_TYPO *)(&l->FmtI[l->NfmtI+i]),
					LectName) == KO){

				DSO_Erreur(
					pGen,
					"File:%s Line:%d: configuration de variable:%s#%s échouée\n",
					__FILE__,
					__LINE__,
					pc,
					LectName
				);
				return KO;
			}
			/* Composition du nom de la bind utilisable dans les requêtes:	*/
			if (nadd){
				sprintf(l->FmtI[l->NfmtI+i].Name, "%s%0.2d%s", strop, niveau[l->NevtAuto], pc);
			}else{
				if (!stricmp(strop, "TOT")){
					/* TOTAL géré en "manuel":								*/
					sprintf(l->FmtI[l->NfmtI+i].Name, "%s%0.2d%s", strop, i, pc);
				}else{
					/* TOTAL géré en "auto":								*/
					sprintf(l->FmtI[l->NfmtI+i].Name, "%s%s", strop, pc);
				}
			}
		}else{
			DSO_Erreur(
				pGen,
				"File:%s Line:%d: champ de calcul=NULL\n",
				__FILE__,
				__LINE__
			);
			return KO;
		}
		i++;
	}
	va_end(Marker);

	/* Définition des évènements de rptures automatiques "supplémentaies"	*/
	/* déclenchant les TOTAUX et OPERATEURS automatiques:					*/
	/* Il nous faut définir une action par variable de total possédant un	*/
	/* opérateur, ou si c'est possible, encore mieux, regrouper ces			*/
	/* opérations par niveaux de rupture distincts rencontrés.				*/
	/* Ainsi, si l'on a un SUM(nbrtival) et un CNT(valbours), on a 2 calculs*/
	/* sur rupture de type RUPTOR,RUPTOR,RUPTOR, et on peut alors définir un*/
	/* seul CallBack qui calculera les 2 en même temps.						*/
	/* Pour un total SUM(1, mntours), on devra avoir un callback, déclenché	*/
	/* par {RUPTON, RUPTON, RUPTOFF}, {RUPTON, RUPTOFF, RUPTOFF} ou encore	*/
	/* {RUPTOFF, RUPTON, RUPTOFF}.											*/

	/* Cela n'empêche que on pourra passer d'autres déclencheurs/CallBacks	*/
	/* spécifiques ne entrée (si toutefois il est possible de mélanger les	*/
	/* totaux automatiques et manuels.										*/

	/* A FINIR A PARTIR DE LA + définir certaines variables non définies.	*/

	/* La fin va se passer en 2 étapes principales:							*/
	/* 1: allocation/copie des variables statiques paramètres entrée pour	*/
	/*    les ruptures "manuelles définies par l'utilisateur:				*/
	/* 2: Ajout et génération de ruptures automatiques, puis ajout en fin	*/
	/*    de liste des ruptures et incrémentation du nombre d'évènements.	*/
	/* remarque: un masque de rupture peut figurer 2 fois dans la liste des */
	/* déclencheurs et appeler 2 fonctioondistinctes, ce qui permet de		*/
	/* traiter d'une part le callback "automatiique", mais aussi un callback*/
	/* utilisateur.															*/

	/* Combien de masques va-t-il falloir ajouter: autant qu'il y a de		*/
	/* TOTAUX calculés en "auto", que multiplie le nombre de masque amenant	*/
	/* à une rupture de ce niveau. Par exemple:								*/
	/* => Pour 'SUM(source#nbrtival)', c'est la rupture la + fine, donc un	*/
	/*    masque composé de nrupt {RUPTOR, RUPTOR ...} suffit.				*/
	/* => Pour 'SUM(2,source#nbrtival)' la rupture remonte jusqu'à			*/
	/*    'banque', pour une liste de champs de rupture à 3 éléments:		*/
	/*    'banque', 'contrat', 'guichet'									*/
	/*																		*/
	/* => Dans ce cas, tous les masques {RUPTON, RUPTQQ, RUPTQQ} sont ok.	*/
	/*    le problème étant que on à RUPTOR qui est très pratique pour		*/
	/*    déclencher l'action du momment qu'un seul des champs est en		*/
	/*    rupture. Par contre il faudrait aussi inventer comme pour RUPTOR	*/
	/*    une valeur spéciale qui spécifie que la valeur d'un champ ne		*/
	/*    compte pas, par exemple {PUPTON, RUPTQQ, RUPTQQ} sera vrai du		*/
	/*    momment qur 'banque' change.										*/
	/* remarque: attention sur la notion de rupture par rapport aux GROUP BY*/
	/* 'guichet', 'contrat', 'banque'. Dans un tel cas, il faut et il		*/
	/* suffit q'un champs qq bouge. Mais si on entend guichet au sens		*/
	/* logique c'est le couple 'guichet', 'banque' qui bouge				*/

	/* 1: allocation/copie des variables statiques paramètres:				*/
	/* Allocation du tableau de Masques déclencheurs d'évènements:			*/
	l->MaskRupt = (MASK *)calloc(Nevnt + l->NevtAuto + 1, sizeof(MASK));
	for(i = 0; i < Nevnt; i++){
		/* Copie des masques:												*/
		memcpy(l->MaskRupt[i], MaskRupt[i], sizeof(MASK));
	}

	/* Création des Masques Auto: le NevtAuto+1 est là car il faut ajouter	*/
	/* Un évènement RUPTOFF, RUPTOFF, RUPTOFF ... pour pouvoir cumuler en	*/
	/* Automatique: ce sera le rôle du CallBack Cumul.						*/
	for (i= 0; i < l->NevtAuto; i++){
		for (j = 0; j < NRupt; j++){
			if (j >= niveau[i]){
				l->MaskRupt[i+Nevnt][j]	= RUPTOR;
			}else{
				l->MaskRupt[i+Nevnt][j]	= RUPTQQ;
			}
		}
	}
	/* Codage du dernier évènement RUPTOFF pour les cumuls:					*/
	for (j = 0; j < NRupt; j++){
		l->MaskRupt[l->NevtAuto + Nevnt][j]	= RUPTOF;
	}



	/* Allocation tableau de pointeurs sur les fonctions de "réaction":		*/
	l->EvnRupt = (UTI_FCTRUPT *)calloc(Nevnt + l->NevtAuto, sizeof(UTI_FCTRUPT));
	/* Copie des adresses des fonctions:									*/
	memcpy(l->EvnRupt, EvnRupt, Nevnt*sizeof(UTI_FCTRUPT));


	/* Création des CallBacs Auto à pointer:								*/
	for (i= 0; i < l->NevtAuto; i++){
		/* créer le UTI_FCTRUPT												*/
		switch (l->op[i]){
			case SUM:
				l->EvnRupt[Nevnt+i]	=	CallSUM;
			break;

			case CNT:
				l->EvnRupt[Nevnt+i]	=	CallCNT;
			break;

			case CUM:
				l->EvnRupt[Nevnt+i]	=	CallCUM;
			break;

			case INI:
				l->EvnRupt[Nevnt+i]	=	CallINI;
			break;

			case AXI:
				l->EvnRupt[Nevnt+i]	=	CallAXI;
			break;

			default:
			break;
		}
	}
	l->EvnRupt[Nevnt + l->NevtAuto]	=	CallCumul;
	l->Nevnt = (short)(Nevnt + l->NevtAuto + 1);

	/* Initialiser pointeurs des pseudo-strucutres dans tableau des lignes  */
	/* de sauvegarde du précédent évènèment vérifié correspondant:			*/
	for (e = 0; e < neS; e ++){
		/* On alloue la pseudo-structure elle-même:							*/
		l->SDat[e] = (void **)calloc(Nchp, sizeof(void *));
		/* On initialise à NULL les champs de la structure temporaire:		*/
		for (i = 0; i < Nchp; i++){
			if (i < l->NfmtI){
				/* Ce champ sera renseigné par la lecture:					*/
				l->SDat[e][i] = NULL;
			}else{
				/* Le champ doit être alloué et initialisé à zéro:			*/
				/* Pour cela, on alloue de la mémoire:						*/
				l->SDat[e][i] = calloc(1, l->FmtI[i].Lng);
				/* Par défaut on copie les octets de la donnée source, si	*/
				/* celle-ci n'est pas à NULL:								*/
				lsrc = pGen->TbLect[l->FmtI[i].poslect];
				if (lsrc->Data[lsrc->Curline][l->FmtI[i].posI]){
					/* Une donnée est présente dans la source.				*/
					/* Rem: en général, ce pointeur sera très souvent à NULL*/
					/* car la source lsrc n'a pas déjà été lue. Cependant   */
					/* dans des cas particuliers, si la source lsrc a déjà  */
					/* été lue lorsque l'on crée la Rupture, on peut alors  */
					/* avoir des données. A tout hasard, on récupère tout de*/
					/* même les infos du champ source si toutefois il y en a*/
					memcpy(
						l->SDat[e][i],
						lsrc->Data[lsrc->Curline][l->FmtI[i].posI],
						l->FmtI[i].Lng
					);
				}
				/* S'il s'agit de numériques, contrairement aux autres types*/
				/* ,que la source soit NULLE ou pas, on doit initialiser la	*/
				/* variable à zéro, afin de préparer les opérations de cumul*/
				/* De même, si le pointeur source est NULL, même si la		*/
				/* variable calculée est une chaîne, on effectue une RàZ.	*/
				if (
					(l->FmtI[i].Type == ORA_FLO) ||
					(l->FmtI[i].Type == ORA_INT) ||
					(!lsrc->Data[lsrc->Curline][l->FmtI[i].posI])){
					/* RàZ la variable: le memset, remet à 0.0 les doubles, */
					/* à 0 les long et à "" les chaînes.					*/
					/* Rem: à priori, les chaînes de caractères n'ont que   */
					/* peut de chance d'intervenir en temps que var calculée*/
					/* si ce n'est dans certain cas pour effectuer un		*/
					/* opérateur DISTINCT(champ).							*/
					memset(l->SDat[e][i], 0, l->FmtI[i].Lng);
				}
			}
		}
	}
	/* Le nombre de vriables 'Nchp', càd 'NFmtI+NCalc' lui ne changer pas	*/
	/* sous pretexte que certaines des variables aient une expression en +	*/
	/* du nom. Par contre le nombre de msques déclencheurs, et le tableau	*/
	/* de callback, oui.													*/
	l->Nchp =       Nchp;

	/* Initialisation des masques indicateurs de rupture et déclencheurs des*/
	/* réactions:															*/
	for (i = 0; i < NRupt; i++){
		/* Par defaut tous les champs de rupture sont en rupture:			*/
		l->TbRupt[i] = RUPTON;
	}
	/* Normalement, à ce stade, tout est prèt pour le déclenchement des		*/
	/* lectures, qui appeleront automatiquement les CallBacks de réaction.  */
	/* Les champs "récepteurs" des calculs sont alloués et initialisés,		*/
	/* le tableau des masques et des fonction est initialisé, ainsi que le  */
	/* tableau des indices de position permettant d'accéder aux champs de   */
	/* ruptures et au module de déterminer automatiquement lorsqu'il y a ou */
	/* non rupture et enfin d'appeler le CallBack "ad-hoc" de façon			*/
	/* automatique. La seule tâche qui n'est pas encore automatisée et qui  */
	/* ne pourra peut être pas l'être (cela reste à étudier), est le code   */
	/* des fonctions de réactions ou CallBacks dans lesquelles il faut		*/
	/* écrire le code de cumul, de comptage, ou de distinct.				*/
	/* En tout état de cause, l'automatisation des CallBacks, nécessiterait */
	/* de passer en paramètre à la présente fonction, outre les paramètres  */
	/* actuels, la description du type de calcul à effectuer pour chaque    */
	/* champ calculé: "SUM", "COUNT", "DISTINCT", ... et pourquoi pas,		*/
	/* MOY (moyenne), VAR (variance) ...									*/
	/* Cependant, cette automatisation serait certainement très complexe et */
	/* nécessiterait de générer automatiquement les tableaux des masques    */
	/* déclencheurs, celui des pointeurs de CallBacks...					*/
	/* De plus, il faudrait gérer la hierarchisation des cumuls dans les cas*/
	/* où l'on gère plusieurs niveaux de SUM en même temps. Or, on sait que */
	/* dans de tels cas, la rupture du niveau le + agrégé, est également une*/
	/* rupture du niveau du dessus (un peu - agrégé). Il faudrait donc		*/
	/* gérer les hierarchies d'agrégation (nous verrons + tard).			*/
	return OK;
}
/****************************************************************************/
/* Calcul automatique d'une SUM() qq soit le nnnnnniveau de rupture			*/
/* prédéfini.																*/
/****************************************************************************/
int CallSUM(UTI_LECT *l, int evS)
{
	return OK;
}
/****************************************************************************/
/****************************************************************************/
int CallCNT(UTI_LECT *l, int evS)
{
	return OK;
}
/****************************************************************************/
/****************************************************************************/
int CallCUM(UTI_LECT *l, int evS)
{
	return OK;
}
/****************************************************************************/
/****************************************************************************/
int CallINI(UTI_LECT *l, int evS)
{
	return OK;
}
/****************************************************************************/
/****************************************************************************/
int CallAXI(UTI_LECT *l, int evS)
{
	return OK;
}
/****************************************************************************/
/* Fonction appellé automatiquement même lorsqu'il n'y a aucune rupture.	*/
/* Donc ICI, on doit trouver le moyen de cumuler les TOTAUX "automatiques".	*/
/****************************************************************************/
int CallCumul(UTI_LECT *l, int evS)
{

	short	op;
	int		posC, posS, n, i;
	void	**varC	=	l->Data[l->Curline];
	void	**varP	=	l->SDat[evS];
	long	*liC, *liP;
	double	*diC, *diP;
	char	*ciC, *ciP;
	UTI_LECT *source;


	n	=	l->NevtAuto;

	/* Pour chaque variable à caclul automatique, on doit effectuer un cumul*/
	/* selon le type de variable.											*/
	for (i = 0; i < n; i ++){
		/* Indice de la variable à calculer:				*/
		posC	=	l->CalcAuto[i];
		op	=	l->op[i];

		/* Source du cumul: en général la même que la source de rupture MAIS*/
		/* après tout en cas de synchro le cumul peut venir d'une autre		*/
		/* source															*/
		source = l->pGen->TbLect[l->FmtI[posC].poslect];
		/* champs source du cumul:											*/
		posS = source->FmtI[l->FmtI[posC].posI].posI;

		if (l->status == OK){
			switch (op){
				case SUM:
					switch (l->FmtI[posC].Type){
						case ORA_INT:
							liP	=	varP[posC];
							liC	=	varC[posS];

							if (liC){
								(*liP) += *(liC);
							}
						break;

						case ORA_FLO:
							diP	=	varP[posC];
							diC	=	varC[posS];

							if (diC){
								(*diP) += *(diC);
							}
						break;

						case ORA_STR:
							ciP	=	varP[posC];
							ciC	=	varC[posS];
							/* Sommer des chaînes ne veut rien dire:	*/
						break;
			
						default:
						break;
					}					
				break;

				case CNT:
				break;

				case CUM:
				break;

				case INI:
				break;

				case AXI:
				break;

				default:
				break;
			}
		}
	}
	return OK;
}
/********************************************************************************/
/* Sert à supprimer commentaires et espaces multiples pour pouvoir comparer		*/
/* réélement 2 source ce qui est à la fois impossible sur VAX et sur NT du fait	*/ 
/* de la pauvreté des outils.													*/
/********************************************************************************/
char    *Sup_BLRC(char  *st)
{
        char    *pc;
        char    *pb     =       All_Trim(st);

        pc      =       pb;
        while (*pc!='\0'){
			*pb = *pc;
			if ((*pc==' ') || (*pc=='\t') || (*pc=='\n')){
				while ((*(pc+1) == ' ') || (*(pc+1) == '\t') || (*(pc+1) == '\n')){
					pc++;
				}
				if ((*pc) == ' '){
					pc++;
					pb++;
					continue;
				}
            }
			pc++;
			pb++;
        }
		*pb = '\0';
        return st;
}
/********************************************************************************/
/********************************************************************************/
/* Fonction utilitaire non terminée.											*/
/* 1) Supprime les commentaire standards C slash étoile et étole slash où qu'ils*/
/* soient et ce qu'il y a entre													*/
/* 2) reduit les muitliple \n à un seul.										*/
/* 3) transforme les multiples \t ou ' ' en un seul \t ou espace.				*/
/********************************************************************************/
DLLSO	void sup_comments(char *from, char *to)
{	
	FILE *fin, *fout;
	char tampon[400], *pc, *pb, str[400]; 
	long i=0;
	short		isopen;

	fin  = (FILE*)fopen(from, "r");
	fout = (FILE*)fopen(to,   "w");

	while (fgets(tampon, 399, fin)){
		i++;
		/* Supprimer tout ce qu'il peut y avoir entre les slash * et fernmant	*/
		pc = tampon;
		Sup_BLRC(tampon);
		while ((*pc == '\t') || (*pc == ' ') || (*pc == '\n')) pc++;
		pb = strstr(pc, "/*");

		if (pb){
			isopen = 1;
			pc = strstr(pb+1, "*/");
			if (pc){
				isopen = 0;
				/* fin de commentaire sur même ligne	*/
				strcpy(pb, pc+2);
				strcpy(str, tampon);
				Sup_BLRC(str);
				/* Ecrire la ligne dans fout:			*/
				if (strlen(str) > 0){
					fprintf(fout, "%s\n", str);
				}
			}else{
			   while (1){
				if (fgets(tampon, 399, fin)){
					i++;
					pc = tampon;
					pb = strstr(tampon, "*/");
					if (pb){
						isopen = 0;
						/* fin de commentaire sur même ligne	*/
						strcpy(str, pb+2);
						Sup_BLRC(str);
						/* Ecrire la ligne dans fout:			*/
						if (strlen(str) > 0){
							fprintf(fout, "%s\n", str);
						}
						break;	/* Break commentaire multi-lignes	*/
					}
				}else{
					break;
				}
			   }
			}
		}else{
			strcpy(str, pc);
			Sup_BLRC(str);
			if (strlen(str)){
				fprintf(fout, "%s\n", str);
			}
		}
	}
}
/****************************************************************************/
/* Cette fonction ne fait que lire une à une les lignes d'un script SQL		*/
/* généré ou non, puis les exécute.											*/
/* L'exécution s'arrête sur la 1ère erreur.									*/
/* Seules les instruction SQL simples sont traitées, pas les PL-SQL.		*/
/* Chose que l'on pourra améliorer par la suite.							*/
/* Pour l'instant l'objetctif étant d'internaliser des innstructions de		*/
/* création d'index et autres ce qui allège les .COM (ou futurs ksh csh) 	*/
/****************************************************************************/
short UtiExeScript(
	DSO_xGen *pGen,
	char *user, char *password, char *base,
	char *ficSQL
)
{
	FILE	*SQL;
	char	tampon[STBIG], instruction[STBIG];
	int		n, flagexe=0;

	strcpy(instruction, "");
	SQL = (FILE *)fopen(ficSQL, "r");
	if (!SQL){
		DSO_Erreur(
			pGen,
			"Erreur d'ouverture du script SQL:%s\n",
			ficSQL
		);
		return KO;
	}
	while (fgets(tampon, STBIG, SQL)){
		/* On contrôle que la chaine possède bien un ; en fin				*/
		All_Trim(tampon);
		n	=	strlen(tampon);

		strcpy(instruction, tampon);

		if (tampon[n-1] = ';'){
			/* l'instruction est complète: l'éxécuter:						*/
		}else{
			/* on va continuer à lire des lignes jusqu'à tomber	sur un ;	*/
			/* en fin:														*/
			strcat(instruction, tampon);
		}
	}
	if (flagexe = 0){
		DSO_Erreur(
			pGen,
			"aucune requête dans le script SQL:%s\n",
			ficSQL
		);
		return KO;
	}
	return OK;
}
/****************************************************************************/
/* Retourner une chaîne des description au format:							*/
/* - nom de champ.															*/
/* - Valeur de champ:														*/
/****************************************************************************/
char	*GetDescField(UTI_TYPI *fmti, void *vali, char *str)
{
	if (!vali){
		sprintf(str, "champ %s:\t\tvaleur:NULL\n", fmti->Name);
		return str;
	}else{
		switch(fmti->Type){
			case ORA_STR:
				sprintf(str, "champ %s:\t\tvaleur:%s\n", fmti->Name, (char *)vali);
			break;

			case ORA_INT:
				sprintf(str, "champ %s:\t\tvaleur:%ld\n", fmti->Name, *((long *)vali));
			break;

			case ORA_FLO:
				sprintf(str, "champ %s:\t\tvaleur:%lf\n", fmti->Name, *((double *)vali));
			break;

			default:
				sprintf(str, "champ %s:\t\tvaleur:%s\n", fmti->Name, "NOVALUE(UnKnownType)");
			break;
		}
		return str;
	}
}
/****************************************************************************/
/* 159 bis) AVLFindX( ).													*/
/* Variante d'AVLFindO() mais avec un nombre fixe de paramètres.			*/
/****************************************************************************/
DLLSO	NODE *AVLFindX(AVLT *avl, int nkey, char **tbname, void **tbkeys)
{
	UTI_TYPI	*fmt = avl->lec->FmtI;
	int			i;
	UTI_TYPI	*fmti = NULL;
	char		*chpi;
	void		*vali;
	void		**SToSearch;
	int			err = 0;
	int			nfmt = avl->lec->NfmtI, k=0;
	NODE		*NodeRet = NULL;
	#ifdef UTI_DBG
		char	tmp[200];
	#endif
	
	/* Allouer une pseudo-structure pour stocker les valeurs à rechercher:	*/
	/* seules les positions des champs composant la clé composite à chercher*/
	/* seront renseignées à une valeure non NULLE.							*/
	/* Comme l'AVL possède en lui l'information 'tbpos' qui permet			*/
	/* d'identifier l'ordre et le sens de prise en compte (ASC/DESC) des	*/
	/* champs dans les pseudo-structures associées, nous n'avons pas besoin	*/
	/* d'autre chose que la pseudo structure à chercher et renseignée.		*/
	SToSearch = (void **)calloc(nfmt, sizeof(void *));


	#ifdef UTI_DBG
		DSO_Message(
			avl->lec->pGen, 6,
			"Recherche indexée sur %d champs:\n",
			nkey
		);
	#endif

	/* Boucle de récupération de la liste variable des couples de paramètres*/
	while (k < nkey){
		/* Récupération du nom de champ:									*/
		chpi = tbname[k];
		/* Si non trouvé, fin de la liste des champs de comparaison, car la	*/
		/* commande se termine par un NULL => break de la boucle:			*/
		if (!chpi) break;
		/* Récupération du pointeur sur la valeur à comparer:				*/
		vali = tbkeys[k];

		/* Si vali est NULL, on ne considère pas cela comme une erreur:		*/
		/* En effet, on veut pouvoir comparer ou rechercher une lignes où	*/
		/* des données ORACLE NULLES sont traduites en valeurs C NULLES.	*/
		/* D'un autre côté, cela oblige à faire attention, et les paramètres*/
		/* "variables" doivent être impérativement passés par couples.		*/
		/* Retrouver le nom du champ dans la liste des champs FmtI:			*/
		for (i = 0; i < nfmt; i++){
			fmti = &fmt[i];
			if (!stricmp(fmti->Name, chpi)){
				/* Les noms correspondent: stockage de la valeur à comparer	*/
				/* et de l'indicateur de comparaison:						*/
				/* Attention: le type de la valeur du paramètre doit être le*/
				/* même que celui du champ des structures de lecture, car	*/
				/* on se sert de ce type et de la longueur pour copier le	*/
				/* bon nombre d'octets. On a en effet pas d'autre moyen.	*/
				/* puis break du for car on trouvé variable à comparer.		*/
				break;
			}
		}
		/* Variable non trouvée => break du while et erreur:				*/
		if (i >= nfmt){
			err = 1;
			break;
		}else{

			#ifdef UTI_DBG
				GetDescField(fmti, vali, tmp);
				DSO_Message(
					avl->lec->pGen, 6, " ->%s\n", tmp
				);
			#endif

			/* Allocation du champ AdHoc de la pseudo-structure et copie du	*/
			/* paramètre "valeur à comparer" dedans:						*/
			if (vali){
				/* Si la valeur paramètre est NULLE, on ne fait ni alloc, ni*/
				/* copie, car le pointeur correspondant est déjà NULL.		*/
				SToSearch[i] = (char *)calloc(fmti->Lng+1, 1);
				if (fmti->Type != ORA_STR){
					memcpy(SToSearch[i], vali, fmti->Lng);
				}else{
					if (strlen(vali) <= (unsigned int)(fmti->Lng)){
						strcpy((char *)SToSearch[i], (char *)vali);
					}else{
						strncpy((char *)SToSearch[i], (char *)vali, fmti->Lng);
						(((char *)SToSearch[i])[fmti->Lng]) = '\0';
					}
				}
			}
		}
		k++;
	}
	
	if (!err){
		/* On a trouvé tous les noms des variables à comparer, et on a fait	*/
		/* l'allocation et la copie des valeurs paramètres, ainsi que des	*/
		/* indicateurs, on a plus qu'à appeler la fonction rapide de		*/
		/* recherche dans un arbre binaire.									*/
		/* remarque: les shouldcmp=NO sont à NULL, ce qui explique pourquoi	*/
		/* nous n'avons pas besoin de passer le tableau ShouldCmp dans la	*/
		/* fonction AVLFind.												*/
		NodeRet = AVLFind(avl, SToSearch);
	}
	/* Libérer les allocations temporaires:									*/
	for (i = 0; i < nfmt; i++){
		if (SToSearch[i]) free(SToSearch[i]);
	}
	if (SToSearch) free(SToSearch);
	return NodeRet;
}
/****************************************************************************/
/* 162) LoadTAS2().															*/
/* Chargement d'un tas ordonné par insertion de clés, avec rééquillibrage.	*/
/* Le temps est cette fois-ci O(log n) et donc extrèmement perfomant.		*/
/* l'arbre est AVL.															*/
/* Cette fonction montre un exemple d'utilisation par chargement des clés	*/
/* depuis un fichier, ou bien par génération de clés aléatoire.				*/
/* Ce n'est pas une fonction "finalisée" mais permet de comprendre comment	*/
/* utiliser le tas AVL.														*/
/****************************************************************************/
short LoadTAS2(int *tbval, DSO_xGen *pGen)
{
	NODE	**tbn;
	NODE	*racine = NULL,
			*leaf;
	int		i = 1,	sens = 1;
	short   Retour = OK;
	int		r;
	long    l, j = 0, nb = 0;
	FILE	*f;
	char	tamp[250];
	
	/* Il y a 2 puissance(n+1) - 1 nodes dans un arbre de profondeur n:		*/
	r = (int)pow(2, NBLEVEL2+1);
	/* On alloue suffisament de mémoire pour un arbre complet de profondeur */
	/* n. Allocation du tableau:											*/
	tbn = (NODE **)calloc(r-1, sizeof(NODE *));
	if (!tbn){
		return KO;
	}
	/* Allocation des noeuds:                                                                                               */
	for (i = 0; i < r-1; i++){
		tbn[i] = (NODE *)calloc(1, sizeof(NODE));
		if (!tbn[i]){
			return KO;
		}
	}
	i = 1;
	
	UTI_BeginTask(pGen, "Création TAS(tri)", 2);
	f = fopen("c:\\msdev\\projects\\procdvpt\\cles3.txt", "r");
	/* Initialmisation du générateur de nombres aléatoires:					*/
	/* srand( (unsigned)time( NULL ) );*/
	while (i < r){
		leaf    =       tbn[i-1];
		/* leaf->cle       =       i;*/
		/* leaf->cle       =       r - i;*/
		leaf->key = (void **)calloc(1, sizeof(long *));
		l = sens*rand();
		leaf->key[0] = (long *)calloc(1, sizeof(long));
		*((long *)(leaf->key[0])) = l;
		
		if (fgets(tamp, 249, f)){
			/* leaf->cle       =       l = atoi(tamp);*/
		}else { break; }
		/* Retour  =       AVLInsert2(&racine, leaf);*/
		if (Retour != KO){
			if (i % 100 == 0){
				fprintf(stdout, "\r%0.6d\tRot=%0.6d\tPerm=%0.6d", i, NRotOp, NPerOp);
			}
			i++;
		}else{
			/* doublon: on passe pour essayer d'attraper random différent:  */
			j++;
			if (j >= 4*r){
				fprintf(stdout, "random limité !\n");
				if (sens == 1){
					sens = -sens;
					j = 0;
				} else break;
			}
		}
	}
	fclose(f);
	UTI_EndTaskName(pGen, "Création TAS(tri)");
	fprintf(
		stdout,
		"\nNbDbls=%0.6d.NRotat=%0.6d.NPermu=%0.6d.NbCles=%0.6d",
		NbDbls, NRotat, NPermu, NbCles
	);
	UTI_BeginTask(pGen, "Parcour", 2);
	nb = RecurDeepWalk(racine);
	FreeWalk(racine);
	UTI_EndTaskName(pGen, "Parcour");
	free(tbn);
	return OK;
}
/****************************************************************************/
/* ATTENTION !!! que ce soit pour cette fonction là ou la suivante !!!!		*/
/* il faudra verifier si on doit comparer Data ou SDat !!!!!!!!!!!!!!		*/
/*																			*/
/****************************************************************************/
DLLSO	double CmpAVL(DSO_xGen *pGen, When *ni, int evnS)
{
	int			i;
	char		*tbname[100];
	void		*tbkeys[100];
	UTI_LECT	*l, *avl;
	NODE		*fnd;
	/* -------------------------------------------------------------------- */
	/* Positionner l'AVL en mode recherche (cas particulier des RANGE		*/
	/* -------------------------------------------------------------------- */
	avl			=	pGen->TbLect[ni->TstVar.poslect];
	avl->MODE	=	AVLFIND;
	/* -------------------------------------------------------------------- */
	/* Renmplir la valeur de recherche pour la clé composite:				*/
	/* -------------------------------------------------------------------- */
	for (i = 0; i < ni->nkey; i++){
		l			=	pGen->TbLect[ni->PosVar[i].poslect];
		/* ---------------------------------------------------------------- */
		/* ICI c'est le nom du champ d'index que l'on veut et non le nom	*/
		/* du champ dont valeur courrante est à rechercher dansl'AVL		*/
		/* Donc le nom du champ source de recherche à faire conrrespondre au*/
		/* champs d'index.													*/
		/* ---------------------------------------------------------------- */
		tbname[i]	=	avl->FmtI[avl->avl->tbpos[i]].Name;
		/* ---------------------------------------------------------------- */
		/* Renseignement de la valeur source à chaercher.					*/
		/* ---------------------------------------------------------------- */
		if ((l->SDat) && (evnS >= 0)){
			if (l->SDat[evnS]){
				tbkeys[i]	=	l->SDat[evnS][ni->PosVar[i].posO];
			}else{
				DSO_Erreur(
					pGen,
					"Pas de SDat dans comparaison (filterLINE) file:%s. line:%d\n",
					__FILE__,
					__LINE__
				);
				tbkeys[i]	=	NULL;
			}
		}else{
			tbkeys[i]	=	l->Data[l->Curline][ni->PosVar[i].posO];
		}
		/* ---------------------------------------------------------------- */
		/* Ajout du 04/01/2006: contrôle de type:							*/
		/* ---------------------------------------------------------------- */
		if (avl->FmtI[avl->avl->tbpos[i]].Type != l->FmtI[ni->PosVar[i].posO].Type){
			DSO_Erreur(l->pGen, "Erreur: champ index: %s de type %d et non de type %d\n",
				avl->FmtI[avl->avl->tbpos[i]].Name,
				avl->FmtI[avl->avl->tbpos[i]].Type,
				l->FmtI[ni->PosVar[i].posO].Type);
			return 1;
		}
	}
	/* -------------------------------------------------------------------- */
	/* Tableaux remplis: crecherche de la clé composite:					*/
	/* -------------------------------------------------------------------- */
	fnd = AVLFindX(avl->avl, ni->nkey, tbname, tbkeys);
	if (fnd){
		/* ---------------------------------------------------------------- */
		/* Identiques: trouvé												*/
		return 0;
	}else{
		/* ---------------------------------------------------------------- */
		/* Différents: non trouvé											*/
		return 1;
	}
}
/****************************************************************************/
DLLSO	int AVLDellO(UTI_CEL* newcel, void *data)
{
	short		i;
	AVLT		*avl = (AVLT *)data;
	UTI_TYPI	*typi;
	void    **dat;
	UTI_LECT	**ld;
	
	/* On alloue la place:                  */
	dat = (void **)newcel->data;
	/* On teste avant tout si dat est non NULL:								*/
	/* En effet, dans le cas des structures de lectures liées à des			*/
	/* listes mémoire, lors de l'appel a UtiLectDelete(), on a fait			*/
	/* un free du tampon et de ses champs. OR, ce tampon correspond			*/
	/* à la dernière pseudoi structure lue, ce qui fait qu'on a en			*/
	/* fait déjà libéré la dernière pseudo structure de la liste qui		*/
	/* est donc susceptible d'être à NULL.									*/
	/* Pour se prémunir de tout problème, il suffit alors avant de			*/
	/* libérer le champ dat de la Cellule, de vérifier si il n'est			*/
	/* pas déjà à NULL.														*/
	if (!dat){
		return OK;
	}
	for (i = 0; i < avl->lec->NfmtI; i++){
		typi = &avl->lec->FmtI[i];
		switch(typi->Type){
				case ORA_STR:
				case ORA_INT:
				case ORA_FLO:
					if (dat[i]){
						free(dat[i]);
						dat[i]     =       NULL;
					}
				break;
				case DSO_PTR:
					DeleteDSO((DSO_xGen *)dat[i]);
				break;
				case DSO_LEC:
					ld = (UTI_LECT **)(dat[i]);
					UtiLectDelete((UTI_LECT *)(*ld));
					if (dat[i]){
						free(dat[i]);
						dat[i]     =       NULL;
					}
					/*UtiLectDelete((UTI_LECT *)(*dat[i]));*/
				break;
				case DSO_OBJ:
					/* TODO: dat[i] pointe sur un objet applicatif:	*/
					/* a terme, mettre un switch sur le type de ce	*/
					/* dernier, car dans certains cas ce ne sera pas*/
					/* un simple FREE:								*/
					if (dat[i]){
						free(dat[i]);
						dat[i]     =       NULL;
					}
				break;
				default:
					return KO;
				break;
		}
	}
	if (dat){
		free(dat);
		dat     =       NULL;
	}
	return  OK;
}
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
DLLSO	NODE *MakeNode(AVLT *avl, ...)
{
	NODE		*newnd = NULL;
	va_list		Marker;
	short		c, n, fin;
	char		*ni;
	char		*ci;
	long		*li;
	double		*di;
	void		**vi;
	DSO_xGen	*pGen	=	avl->lec->pGen;
	UTI_TYPI	*fmti	=	avl->lec->FmtI;
	int			 nfmti	=	avl->lec->NfmtI;

	/* Recherche des couples nom de champ, valeur de champ*/
	va_start (Marker, avl);
	c = 0;

	avl->lec->Data[0] = (void **)calloc(nfmti, sizeof(void *));
	fin = 0;
	while (!fin){
		if (c < nfmti){
			/* ni = nom de champ:										*/
			ni = va_arg(Marker, char*);
			if (ni){
				/* Recherche dans structure de lecture si champs existe	*/
				for (n = 0; n < nfmti; n++){
					if (!stricmp(fmti[n].Name, ni)){
						/* Ok le champ existe dans structure:			*/
						break;
					}
				}
				if (n == nfmti){
					/* On a pas trouvé => sortie et Erreur:				*/
					DSO_Erreur(
						pGen,
						"File:%s Line:%d. Init Synchro Champ:%s non trouvé\n",
						__FILE__,
						__LINE__,
						ni
					);
					return NULL;
				}
			}else{
				return NULL;		/* Nom de champ non trouvé:             */
			}
			/* Recherche de la valeur pour ce champ pour la positionner dans*/
			/* la pseudo structure:											*/
			switch(fmti[n].Type){
				case ORA_STR:
					ci = va_arg(Marker, char*);
					if (ci){
						avl->lec->Data[0][c]	=	(char *)calloc(strlen(ci)+1, sizeof(char));
						strcpy(avl->lec->Data[0][c], ci);
					}
				break;
				case ORA_INT:
					li = va_arg(Marker, long*);
					if (li){
						avl->lec->Data[0][c]	=	(long *)calloc(1, sizeof(long));
						*((long*)(avl->lec->Data[0][c])) = *li;
					}
				break;
				case ORA_FLO:
					di = va_arg(Marker, double*);
					if (di){
						avl->lec->Data[0][c]	=	(double *)calloc(1, sizeof(double));
						*((double*)(avl->lec->Data[0][c])) = *di;
					}
				break;
				case DSO_OBJ:
				case DSO_PTR:
				case DSO_LEC:
					vi = va_arg(Marker, void**);
					if (vi){
						avl->lec->Data[0][c]	=	(void **)calloc(1, sizeof(void *));
						/*memcpy(avl->lec->Data[0][c], *vi, sizeof(void*));*/
						avl->lec->Data[0][c] = vi;
					}
				break;
				default:
					return NULL;
				break;
			}
			c++;					/* champ de synchro suivant:			*/
		}else{
			/* tous les champs ont été trouvés:								*/
			break;
		}
	}
	va_end   (Marker);
	/* Création du NODE:													*/
	newnd			=	(NODE *)calloc(1, sizeof(NODE));
	newnd->key		=	avl->lec->Data[0];
	newnd->lsdata	=	NewListV();
	return newnd;
}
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
/*																			*/
/* Typiquement utilisé pour conserver un ensemble ordonné accessible d'objet*/
/* applicatifs internes (liste des clients).								*/
/*																			*/
/* La séquence utilisée en général est 	newnd:								*/
/*	=	MakeNode(avl, "IdLect", "ID1", "NumIdl", &a, "PtrLec", &f1, NULL);	*/
/* pour créer le noeud avec toutes les données à ajouter sous l'index (clé	*/
/* ccomprise).																*/
/*																			*/
/* Ensuite on appelle AVLInsert(node).										*/
/* -----------------------------------------------------------------------	*/
DLLSO	AVLT	*UtiLectCreatSAVLOnly
					(
						DSO_xGen	*pGen,
						UTI_TYPI	*fmti,
						short		nfmti, ...
						)

{
	AVLT		*avl = NULL;	/* ou arbre AVL si l'on préfère */
	short		i;
	char		*ci;
	va_list		Marker;

	/* ------------------------------------------------------------------------ */
	/* Initialisation des variables et champs servant à la création/gestion de	*/
	/* l'AVL:																	*/
	DSO_Trace(pGen, 2,"Initialisation d'un AVL sans lect...\n");

	/* On a le 1er indice "réutilisable" pour stocker le pointeur:			*/
	avl			=	(AVLT *)calloc(1, sizeof(AVLT));
	avl->lec	=	(UTI_LECT *)calloc(1, sizeof(UTI_LECT));
	avl->lec->Maxbuf = 1;

	avl->lec->Data		=	(void ***)calloc( avl->lec->Maxbuf, sizeof(void **));
	for (i = 0; i < avl->lec->Maxbuf; i++){
		avl->lec->Data[i]	=	NULL;
	}
	avl->Cmp2	=	StdYCmp;
	/* -------------------------------------------------------------------- */
	/* Maintenant il faut définir l'index et donc la clé:					*/
	/* - tbpos et nelt														*/
	/* allocation: MAX_SORT_COL colonnes d'Index maxi:						*/
	/* -------------------------------------------------------------------- */
	avl->tbpos	=	(int *)calloc(MAX_SORT_COL, sizeof(int));
	avl->modif	=	(int *)calloc(MAX_SORT_COL, sizeof(int));

	/* -------------------------------------------------------------------- */
	/* Copie des formats pour conserver les capacités de comparaison et		*/
	/* autres,																*/
	/* -------------------------------------------------------------------- */
	avl->lec->FmtI	=	avl->fmt		=	fmti;
	avl->lec->Nchp	=	avl->lec->NfmtI	=	nfmti;
	avl->lec->pGen	=	pGen;

	/* -------------------------------------------------------------------- */
	DSO_Trace(pGen, 3,"Chargement INDEX ObjApp(\n");
	/* -------------------------------------------------------------------- */
	/* La détermination de l'ordre réél et de l'ascendance, descendance des	*/
	/* champs participant au tri est déterminée ci-dessous.					*/
	/* -------------------------------------------------------------------- */
	va_start (Marker, nfmti);
	while (1){
		ci	=	va_arg(Marker, char *);
		if (ci){
			/* ------------------------------------------------------------ */
			/* Appeler la configuration des "modifiers" d'ordre de TRI:		*/
			/* ------------------------------------------------------------ */
			ConfigIdxCols(pGen, avl, ci);
		}else{
			break;  /* NULL marque la fin   */
		}
	}
	va_end   (Marker);
	DSO_Message(pGen, 0,"\n\t\t\t\t)\n");
	/* -------------------------------------------------------------------- */
	/* Initialisation de la liste globale des Nodes de l'arbre.				*/
	DSO_Trace(pGen, 2,"Création liste générale(Nodes ordonnés / linéaires...");
	avl->lsnodes = NewListF( StdFillO, LstDellO, StdFindO );

	/* -------------------------------------------------------------------- */
	/* Trace de sortie "correcte" de la fonction:							*/
	DSO_Message(pGen, -1,"Fin retour==ok\n");
	return avl;
}

/****************************************************************************/
/* Allocation d'un AVL pour les FLUX READ/WRITE;							*/
/****************************************************************************/
DLLSO	AVLT *AllocAVLLect(DSO_xGen *pGen)
{

	return(
		UtiLectCreatSAVLOnly(
			pGen,
			FmtTbLect,
			3,
			"IdLect", NULL
	));
}
/****************************************************************************/
/* Ajout d'une structure représentant un Process à l'arbre binaire indexé	*/
/* par PID des "clients" connectés.											*/
/****************************************************************************/
DLLSO	int AddUpdProcessRQ(long PID, DSO_xGen *srcg, AVLT *clients)
{
	short Retour = OK;
	NODE		*newnd;
	char		*user = "user_sys";

	/* Ajout du proceess appellant dans l'arbre (de DSO_xGen)				*/
	newnd	=	MakeNode(
		clients,
		"ProcId", &PID,  /* ID de source (clé)	*/
		"SystUs", user,  /* n° de source		*/
		"PtrApp", &srcg, /* &pointeur source	*/
		NULL			 /* TERMINATOR			*/
	);
	/* Fonction d'insetion de UTI_LECT(IdLect) dans l'arbre:				*/
	if (AVLInsert(clients, newnd)!=OK){
		Retour = KO;
	}else{
		Retour = OK;
	}
	/* Pour retrouver la structure indexé ID="ID2"							*/
	/*zo = GetpGen(pGen, clients, &PID);*/
	return Retour;
}
/****************************************************************************/
/* Allocation d'un AVL pour les process ID clients.							*/
/****************************************************************************/
DLLSO	AVLT *AllocAVLPrID(DSO_xGen *pGen)
{

	return(
		UtiLectCreatSAVLOnly(
			pGen,
			FmtProcess,
			3,
			"ProcId", NULL
	));
}
/****************************************************************************/
/* Allocation d'un AVL pour les process ID clients.							*/
/****************************************************************************/
DLLSO	AVLT *AllocAVLPrObj(DSO_xGen *pGen)
{

	return(
		UtiLectCreatSAVLOnly(
			pGen,
			FmtAppObj,
			2,
			"IdObj", NULL
	));
}
/****************************************************************************/
/****************************************************************************/
DLLSO	DSO_xGen * GetpGen(DSO_xGen *pGen, AVLT *avl, long *KeyVal)
{
	NODE				*newnd = NULL;
	NodeApplication		*ta;
	// retrouver le NODE par 'pid'
	newnd	=	AVLFindO(avl, "ProcId", KeyVal, NULL);
	if (!newnd) return NULL;

	// Retrouver le NodeLect (index unique)
	ta = (NodeApplication *)(((struct CELLULE *)newnd->lsdata->first)->data);
	// Renvoyer le pointeur d'UTI_LECT:
	return  (ta ? (*((struct XPGEN**)ta->PtrApp)) : NULL);
}
/****************************************************************************/
/****************************************************************************/
DLLSO	UTI_LECT * GetLect(DSO_xGen *pGen, AVLT *avl, char *KeyVal)
{
	NODE		*newnd = NULL;
	NodeLect	*ta;
	UTI_LECT	**lf;
	// retrouver le NODE
	newnd	=	AVLFindO(avl, "IdLect", KeyVal, NULL);
	if (!newnd) return NULL;

	// Retrouver le NodeLect (index unique)
	ta = (NodeLect *)(((struct CELLULE *)newnd->lsdata->first)->data);
	// Renvoyer le pointeur d'UTI_LECT:
	if (!ta) return NULL;
	lf = (struct LECT **)ta->PtrLec;
	return  ((*lf) ? (*lf) : NULL);

	//return  (ta ? (*((struct LECT **)ta->PtrLec)) : NULL);
}
/****************************************************************************/
/* Retourne pour l'instant un void* sur l'objet applicatif dont la clé est	*/
/* stockée dans l'arbre des objets applicatifs: pGen->Infos.				*/
/****************************************************************************/
DLLSO	void	*GetAppObj(DSO_xGen *pGen, char *KeyVal)
{
	NODE		*newnd = NULL;
	NodeObjApp	*ta;
	void		*lv;
	/* retrouver le NODE										*/
	newnd	=	AVLFindO(pGen->Infos, "IdObj", KeyVal, NULL);
	if (!newnd) return NULL;
	/* Retrouver le NodeObjApp									*/
	ta = (NodeObjApp *)(((struct CELLULE *)newnd->lsdata->first)->data);
	/* Renvoyer le pointeur de void contenant l'objet:			*/
	if (!ta) return NULL;
	/* On renvoie un int* déréférencé parceque il nous faut un type et que	*/
	/* void* ne peut l'être. Mais en réalité derrière il y a un pointeur de	*/
	/* structure:															*/
	lv =  (ta ? (*((int **)ta->PtrObj)) : NULL);
	return  lv;
}
//////////////////////////////////////////////////////////////////////////////
// Et autant de descripteurs internes que de besoins en AVL internes		//
//////////////////////////////////////////////////////////////////////////////
/****************************************************************************/
/* Positionnement de la valeur d'un paramètre.								*/
/* A inclure dans la LIB (voir liste).										*/
/****************************************************************************/
DLLSO	char *SetParm(DSO_xGen *pGen, char *nmopt, char *valopt)
{
	UTI_CEL *celi;
	char    **dat;
	
	pGen->lsparm->cur = pGen->lsparm->first;
	if (celi = StrFindO((void *)nmopt, 0, pGen->lsparm)){
		dat = (char **)celi->data;
		if (dat[1]){
			free (dat[1]);
		}
		dat[1] = (char *)calloc(100, sizeof(char));
		strcpy(dat[1], valopt);
		return ((char *)dat[1]);
	}else{
		return NULL;
	}
}
/****************************************************************************/
/* Positionnement de la valeur dun ID de colonnes.							*/
/* A inclure dans la LIB (voir liste).										*/
/****************************************************************************/
DLLSO	void	*GetRefID(UTI_LECT *l, long li, char *Nom)
{
	int			i;
	UTI_TYPI	*fmti;
	for (i = 0; i < l->NfmtI; i++){
		fmti	=	&(l->FmtI[i]);

		if (!stricmp(fmti->Name, Nom)){
			/* Ok colonne trouvée:           */
			break;
		}
	}
	if (i < l->NfmtI){
		/* trouvé:				*/
		return (l->Data[li][i]);
	}
	return NULL;
}
/****************************************************************************/
/* Cette fonction ne sert qu'à annuler le pointeur voulu (ID de la colonnes)*/
/* En effet, GetRefID renvoie un void* et non un void**. OR à l'exploitation*/
/* lorsque l'on veut des chaînes de caractères NULLES, il suffit d'y mettre	*/
/* une chaîne "" qui est convertie en VARCHAR2 NULL pour ORACLE.			*/
/* Par contre pour les NUMBERS qu'ils soient entier ou bien FLOAT, on peut	*/
/* mettre une valeur quelconque y compris zéro, mais pas NULL car il		*/
/* faudrait alors avoir un pointeur double** ptr et faire *ptr=NULL pour	*/
/* qu'à l'écriture on ait un NUMBER NUL ORACLE.								*/
/* Du coup avec la présente fonction SetRefID, on donne l'ID de la colonne	*/
/* et un pointeur qui peut être NULL. Si le pointeur est NULL on met		*/
/* vraiment NULL dans Data[l][c], ce qui provoquera bien un NUL ORACLE et	*/
/* non un zéro.																*/
/****************************************************************************/
DLLSO int	SetRefID(UTI_LECT *l, long li, char *Nom, void *ptrval)
{
	int			i;
	SCur		*pCur;
	UTI_TYPI	*fmti;
	for (i = 0; i < l->NfmtI; i++){
		fmti	=	&(l->FmtI[i]);

		if (!stricmp(fmti->Name, Nom)){
			/* Ok colonne trouvée:           */
			break;
		}
	}
	if (i < l->NfmtI){
		/* trouvé:				*/
		l->Data[li][i] = ptrval;

		/* Si ptrval est NULL, cela signifie que l'on a forcé à NULL.		*/
		/* Il est alors nécessaire deforcer l'indicateur de NULLITE du		*/
		/* select_dp->I[]:													*/
		if (!ptrval){
			pCur						=	l->pGen->Curs[l->cnx];
			pCur->select_dp->I[i][li]	=	(short)-1;
		}
	}else{
		return KO;
	}
	return OK;
}
/****************************************************************************/
/* Renvoie le 1er tableau de pointeurs présent sous la clé de "Node".		*/
/* On utilisera ensuite GetNext() pour accéder aux enregistrement suivants	*/
/* si il y en a.															*/
/****************************************************************************/
DLLSO	void	**GetFirst(NODE *nd)
{
	UTI_LST	*lst;

	if (!nd) return NULL;
	/* Le 1er élément de la liste de nd est lui même une liste de lignes	*/
	/* possédant la même valeur de clé (liste de 1 à n éléments et 1 si		*/
	/* UNIQUE index)														*/
	lst			=	(UTI_LST *)nd->lsdata;
	lst->cur	=	lst->first;
	return((void **)(lst->first->data));
}
/****************************************************************************/
/* Renvoie le 1er tableau de pointeurs présent sous la clé de "Node".		*/
/* On utilisera ensuite GetNext() pour accéder aux enregistrement suivants	*/
/* si il y en a.															*/
/****************************************************************************/
DLLSO	void	**GetLast(NODE *nd)
{
	UTI_LST	*lst;

	if (!nd) return NULL;
	/* Le 1er élément de la liste de nd est lui même une liste de lignes	*/
	/* possédant la même valeur de clé (liste de 1 à n éléments et 1 si		*/
	/* UNIQUE index)														*/
	lst			=	(UTI_LST *)nd->lsdata;
	lst->cur	=	lst->last;
	return((void **)(lst->last->data));
}
/****************************************************************************/
/* Renvoie l'élément suivant possédant une clé donnée dans un Node d'index.	*/
/* Un appel à GetFirst() doit avoir été fait initialement.					*/
/****************************************************************************/
DLLSO	void	**GetNext(NODE *nd)
{
	UTI_LST	*lst;
	void	**cur;

	if (!nd) return NULL;
	lst			=	(UTI_LST *)nd->lsdata;
	lst->cur	=	lst->cur->next;
	cur = (lst->cur) ? (void **)(lst->cur->data) : NULL;
	return cur;
}
/****************************************************************************/
/* Fonction déportée de valorisation des colonnes par règle de gestion		*/
/* niveau colonne lorsque l'on lit un BLOC de lignes.						*/
/* Maintenant, il faudra appeler la présente fonction après tout FetchORRead*/
/* du moins si l'on veut que les méthodes Convert soient appelées pour les	*/
/* Lectures FETCH.															*/
/****************************************************************************/
DLLSO	int CallRGCols(UTI_LECT *reflec)
{
	int	i, j;
	void	***datas;

	if (!(datas = reflec->Data)) return KO;
	/* ---------------------------------------------------------------------*/
	/* Boucle de récupération des données:									*/
	/* à chaque tour, on récupère Nbuf lignes de la requète					*/
	/* En sortie on a un tableau de Maxbuf (ou -) structures				*/
	/* de pointeurs struct[j]												*/
	/* ---------------------------------------------------------------------*/
	for (j = 0; j < reflec->Nbuf; j++){
        for (i = 0; i < reflec->NfmtI; i++){
			/* Si on a précisé 1 transformation supplémentaire pour le champ*/
			/* (un genre de règle de gestion), on l'applique.				*/
			if (reflec->FmtI[i].Convert){
 				(*reflec->FmtI[i].Convert)(reflec, i, j);
			}
		}
	}
	return OK;
}
/****************************************************************************/
/* Test de création d'un AVL mais sans SELECT, pour ajout ultérieur d'elts	*/
/* FONCTION qui marche mais qui doit être complètement validée par le temps	*/
/* 24/01/2006.																*/
/* Le but est de péparer l'AVL, puis d'effectuer les séquences de MakeNode	*/
/* et AVLInsert() pour le remplir. Typiquement cela sert à faire un AVL de	*/
/* constantes ou encore un AVL qui prend en entrée des données de listes	*/
/* externes.																*/
/****************************************************************************/
DLLSO	int	UtiLectCreateAVLAdd
					(
						UTI_LECT	**t,
						DSO_xGen	*pGen,
						char		*ReqName,
						int			nkey,		/* nombre de champs d'indexs*/
						char		**tbkey,
						UTI_TYPI	*FmtI,
						int			NfmtI
						)

{
	AVLT		*avl;			/* ou arbre AVL si l'on préfère */
	int			i;
	char		*ci;

	*t	=	(UTI_LECT *)calloc(1, sizeof(UTI_LECT));
	if (!*t) return KO;
	(*t)->ReqName	=	(char *)calloc(RQNAM, sizeof(char));
	(*t)->pGen		=	pGen;
	/* Allouer le tableau de pointeurs de structures:						*/
	(*t)->Maxbuf	=	1;	/* pour une liste, pas de tableau MAXARRAY	*/
	(*t)->Data		=	(void ***)calloc( (*t)->Maxbuf, sizeof(void **));
	for (i = 0; i < (*t)->Maxbuf; i++){
		(*t)->Data[i]	=	NULL;
	}
	(*t)->Curline		=	0;
	(*t)->Nbuf			=	0;
	(*t)->Maxbuf		=	1;	/* pour une liste, pas de tableau MAXARRAY	*/
	(*t)->WHEN			=	NULL;
	(*t)->TypeLecture	=	LISTE;
	(*t)->NfmtO			=	0;
	(*t)->FmtO			=	NULL;
	(*t)->NWarnErr		=	WARNERR;
	(*t)->LWarnErr		=	WARNERR;
	/* Le membre data sera rempli automatiquement par la description select_dp	*/
	/* On initialise ni le tableau de bufferisation, ni les pointeurs des		*/
	/* pseudo-structures:														*/
	(*t)->NbLigne		=	0;
	(*t)->SyncOrder		=	-1;
	/* Nom Symbolique de la requête:			*/
	if ((ReqName) && stricmp(ReqName, "none") && stricmp(ReqName, "") && stricmp(ReqName, "requete")){
		strcpy((*t)->ReqName, ReqName);
	}else{
		/* Nom par défaut de la structure de lecture: ReqnamXX ou XX est le n°	*/
		/* incrémental de connection du CURSEUR correspondant:					*/
		sprintf((*t)->ReqName, "LISTRead%0.2d", (*t)->cnx);
	}
	/* Recherche emplacement libre dans tableau d'ensemble des sources:		*/
	for (i = 0; i < MAX_LECT; i++){
		if (!pGen->TbLect[i]) break;
	}
	if (i == MAX_LECT-1){
		DSO_Erreur(
			pGen,
			"File:%s Line:%s Nombre Maxi de src Lect/Ecri (%d) dépassé!\n",
			__FILE__,
			__LINE__,
			MAX_LECT
		);
		FreeLect(*t);
		*t	=	NULL;
		return KO; /* plus de place */
	}
	/* On a le 1er indice "réutilisable" pour stocker le pointeur:			*/
	pGen->TbLect[i]	=	(*t);
	(*t)->poslect	=	i;
	pGen->nlect++;

	(*t)->FetchOrRead	=	BTreeLine;
	(*t)->PostFetch		=	NULL;

	avl			=	(AVLT *)calloc(1, sizeof(AVLT));
	avl->fmt	=	FmtI;			/* on pointe mais ne copie pas			*/
	avl->lec	=	*t;
	(*t)->avl	=	avl;
	avl->Cmp2	=	StdYCmp;
	/* -------------------------------------------------------------------- */
	/* Maintenant il faut définir l'index et donc la clé:				*/
	/* - tbpos et nelt													*/
	/* allocation: MAX_SORT_COL colonnes d'Index maxi:							*/
	/* -------------------------------------------------------------------- */
	avl->tbpos	=	(int *)calloc(MAX_SORT_COL, sizeof(int));
	avl->modif	=	(int *)calloc(MAX_SORT_COL, sizeof(int));

	/* -------------------------------------------------------------------- */
	/* Copie des formats pour conserver les capacités de comparaison et		*/
	/* autres, puisque l'on supprime la structure initiale f1.				*/
	/* -------------------------------------------------------------------- */
	(*t)->NfmtI			=	NfmtI;
	(*t)->Nchp			=	NfmtI;
	(*t)->FmtI		=	FmtICopy((*t)->FmtI, FmtI, NfmtI);
	(*t)->avl->lec	=	(*t);
	(*t)->avl->fmt	=	(*t)->FmtI;
	/* -------------------------------------------------------------------- */
	DSO_Trace(pGen, 3,"Chargement INDEX %s(\n", ReqName);
	/* -------------------------------------------------------------------- */

	/* -------------------------------------------------------------------- */
	for (i = 0; i < nkey; i++){
		ci	=	tbkey[i];
		if (ci){
			/* ------------------------------------------------------------ */
			/* Appeler la configuration des "modifiers" d'ordre de TRI:		*/
			/* ------------------------------------------------------------ */
			ConfigIdxCols(pGen, avl, ci);
		}else{
			break;  /* NULL marque la fin   */
		}
	}
	if (nkey == 1){
		DSO_Message(pGen, -1,"\n");
	}
	DSO_Message(pGen, -4,")\n");
	/* -------------------------------------------------------------------- */
	(*t)->memlist	=	avl->lsnodes	= NewListF( StdFillO, LstDellO, StdFindO );
	(*t)->memlist->cur	=	(*t)->memlist->first;
	DSO_Trace(pGen, 3,"Init Struc de Lecture(1)...ok\n");
	return OK;
}
/****************************************************************************/
/* 84) UtiGenStruct().														*/
/* Génération d'un fichier HEADER à l'aide d'une requète.					*/
/* - On génère un fichier HEADER de nom filename ouvert en mode Append (a+)	*/
/* - Dans ce fichier, on gnénère un typedef struct avec la structure		*/
/*   correspondante au SELECT (dynstmt et StrName)							*/
/* - Si FmtI est vrai, on génère en plus les structures formats nécessaires	*/
/*   pour la lecture des fichiers.											*/
/* Retour: OK si ok et KO sinon.											*/
/****************************************************************************/
int UtiGenStructFMTO(
			DSO_xGen	*pGen,
			char		*user,
			char		*password,
			char		*base,
			char		*dynstmt,
			char		*StrName,
			char		*filename,
			short		fmti,
			char		*table)
{
	UTI_LECT	*l;
	FILE		*f;
	int			Retour, i, nfmt;
	char		ChpName[50];
	fmti = fmti; /* COMPILO */
	f	=	(FILE *)fopen(filename, "a+");
	if (!f) return KO;
	/* On crée une structure d'exécution de requète, qui permettra en outre */
	/* d'analyser la select list:											*/
	Retour =
		UtiLectCreateFAuto(
				user, password, base,
                &l, pGen,
                dynstmt,
                "Requete"
		);
	/* On effectue aucune lecture, écriture ou bien exécution, mais on se   */
	/* contente de récupérer la définition des select_list pour la mettre   */
	/* dans le fichier de sortie:											*/
	nfmt	=	l->NfmtI;
	if (nfmt >= 1){
		fprintf(f, "\n/****************************************************************************/\n");
		fprintf(f, "/*************** Fichier Header Structures de lecture ***********************/\n");
		fprintf(f, "/****************************************************************************/\n");
		fprintf(f, "\n\n");
		fprintf(f, "typedef struct ST_%s{\n", StrName);
		
		for (i = 0; i < nfmt; i++){
			strcpy(ChpName, l->FmtI[i].Name);
			Lower(ChpName);

			switch (l->FmtI[i].Type){
				case    ORA_STR:
					fprintf(f, "\t\tchar\t*%s;\t/*\tC(%d)\t*/\n",   ChpName, l->FmtI[i].Lng);
					break;
				case    ORA_INT:
					fprintf(f, "\t\tlong\t*%s;\t/*\tN(%d)\t*/\n",   ChpName, l->FmtI[i].Lng);
					break;
				case    ORA_FLO:
					fprintf(f, "\t\tdouble\t*%s;\t/*\tF(%d)\t*/\n", ChpName, l->FmtI[i].Lng);
					break;
				default:
					/* Voir si on doit envisager d'autres type (a priori pas)	*/
					fprintf(f, "\t\tunknown\t*%s;\n", l->FmtI[i].Name);
					break;
			}
		}
		fprintf(f, "\n} S_%s;\n\n\n", StrName);
		fprintf(f, "\nUTI_TYPO\tTYPO_%s[%d]=\n{\n", table, nfmt);
		/* Seconde partie: description des formats FmtI si fichier:                                     */
		for (i = 0; i < nfmt; i++){
			strcpy(ChpName, l->FmtI[i].Name);
			Lower(ChpName);
			switch (l->FmtI[i].Type){
				case    ORA_STR:
					fprintf(f, "\t{0,\t0,\tORA_STR,\t%d,\tNULL,\t\"|\",\t\"%s\",\t0,\t0}", l->FmtI[i].Lng, ChpName);
					break;
				case    ORA_INT:
					fprintf(f, "\t{0,\t0,\tORA_INT,\t%d,\tNULL,\t\"|\",\t\"%s\",\t0,\t0}", l->FmtI[i].Lng, ChpName);
					break;
				case    ORA_FLO:
					fprintf(f, "\t{0,\t0,\tORA_FLO,\t%d,\tNULL,\t\"|\",\t\"%s\",\t0,\t0}", l->FmtI[i].Lng, ChpName);
					break;
				default:
					/* Voir si on doit envisager d'autres type, mais a priori pas.  */
					break;
			}
			if (i < nfmt - 1) fprintf(f, ",\n");else{
				fprintf(f, "\n};\n\n");
			}
		}
	}
	UtiLectDelete(l);
	fclose(f);
	return Retour;
}
/****************************************************************************/
/*																			*/
/* Fabriquer la VALUES(v1, vn) clause à partir d"une table passée en		*/
/* paramètres.																*/
/* On fabrique aussi au passage la clause SELECT							*/
/****************************************************************************/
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
			)
{
	UTI_TABLE	*TableFrom;
	UTI_COL		*ci;
	UTI_CEL		*curcel;
	int			nchp=0;
	char		Wname[50], Rname[50], Dfmt[50];
	
	if (Format){
		strcpy(Dfmt, Format);
	}else{
		strcpy(Dfmt, "'DD-MM-RRRR'");
	}
	/* Récupération de la decription des colonnes afin de pé-traiter les	*/
	/* différences de formats inter serveurs:								*/
	if (!(TableFrom = DescTable(pGen, tabfr, owner, userfr, pwdfr, bdfr))){
		DSO_Erreur(pGen,
			"Erreur: %d: %s. Impossible de décrire la table %s.\n",
			__LINE__, __FILE__, tabfr);
		return KO;
	}
	/* Recherche des colonnes de type DATE et génération de requête SELECT  */
	/* et de la requête INSERT:												*/
	strcpy(Wname, identif);
	strcpy(Rname, identif);

	strcpy(RqFrom, "SELECT ");
	sprintf(RqInto, "INSERT INTO %s VALUES(", tabto);
	curcel = TableFrom->LstCols->first;
	
	while (curcel){
		nchp++;
		ci = (UTI_COL *)curcel->data;
		if (!strcmp(ci->data_type, "DATE")){
			strcat(RqFrom, "TO_CHAR(");
			
			strcat(RqFrom, prefix);
			if (strlen(prefix)) strcat(RqFrom, ".");

			strcat(RqFrom, ci->column_name);

			strcat(RqFrom, ", "); strcat(RqFrom, Dfmt); strcat(RqFrom, ") ");
			strcat(RqFrom, ci->column_name);
			strcat(RqInto, "TO_DATE(");
			strcat(RqInto, ":");
			strcat(RqInto, Rname);
			strcat(RqInto, "#");
			strcat(RqInto, ci->column_name);

			strcat(RqInto, ", "); strcat(RqInto, Dfmt); strcat(RqInto, ") ");
		}else{
			strcat(RqFrom, prefix);
			if (strlen(prefix)) strcat(RqFrom, ".");
			strcat(RqFrom, ci->column_name);
			strcat(RqInto, ":");
			strcat(RqInto, Rname);
			strcat(RqInto, "#");
			strcat(RqInto, ci->column_name);
		}
		if (curcel->next){
			strcat(RqFrom, ",");
			strcat(RqInto, ",");
		}else{
			strcat(RqFrom, " FROM ");
			strcat(RqFrom, tabfr);
			strcat(RqFrom, " ");
			strcat(RqFrom, prefix);
			strcat(RqInto, ")");
		}
		/* Ajouter la colonne ou le TO_CHAR(date, 'DD-MM-RRRR') dans la		*/
		/* partie SELECT:													*/
		/* Ajouter la colonne ou le TO_DATE(date, 'DD-MM-RRRR') dans la		*/
		/* partie VALUES:													*/
		curcel = curcel->next;
	}
	/* Destruction de l'objet de type UTI_TABLE qui détruit sa liste ainsi  */
	/* que sa structure de lecture:											*/
	DelInfosTable(TableFrom);
	nchamps=&nchp;
	return OK;
}
/****************************************************************************/
/*																			*/
/* Fabriquer la VALUES(v1, vn) clause à partir d"une table passée en		*/
/* paramètres.																*/
/* On fabrique aussi au passage la clause SELECT							*/
/****************************************************************************/
int FromIntoclause2(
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
			)
{
	UTI_TABLE	*TableFrom;
	UTI_COL		*ci;
	UTI_CEL		*curcel;
	int			nchp=0;
	char		Wname[50], Rname[50], Dfmt[50];
	
	if (Format){
		strcpy(Dfmt, Format);
	}else{
		strcpy(Dfmt, "'DD-MM-RRRR'");
	}
	/* Récupération de la decription des colonnes afin de pé-traiter les	*/
	/* différences de formats inter serveurs:								*/
	if (!(TableFrom = DescTable(pGen, tabfr, owner, userfr, pwdfr, bdfr))){
		DSO_Erreur(pGen,
			"Erreur: %d: %s. Impossible de décrire la table %s.\n",
			__LINE__, __FILE__, tabfr);
		return KO;
	}
	/* Recherche des colonnes de type DATE et génération de requête SELECT  */
	/* et de la requête INSERT:												*/
	strcpy(Wname, identif);
	strcpy(Rname, identif);

	strcpy(RqFrom, "SELECT ");
	sprintf(RqInto, "INSERT INTO %s VALUES(", tabto);
	sprintf(WriteInto, "WRITE INTO %s(", FileTo);
	curcel = TableFrom->LstCols->first;
	
	while (curcel){
		nchp++;
		ci = (UTI_COL *)curcel->data;
		if (!strcmp(ci->data_type, "DATE")){
			strcat(RqFrom, "TO_CHAR(");
			
			strcat(RqFrom, prefix);
			if (strlen(prefix)) strcat(RqFrom, ".");

			strcat(RqFrom, ci->column_name);

			strcat(RqFrom, ", "); strcat(RqFrom, Dfmt); strcat(RqFrom, ") ");
			strcat(RqFrom, ci->column_name);
			strcat(RqInto, "TO_DATE(");
			strcat(RqInto, ":");
			strcat(RqInto, Rname);
			strcat(RqInto, "#");
			strcat(RqInto, ci->column_name);

			strcat(RqInto, ", "); strcat(RqInto, Dfmt); strcat(RqInto, ") ");
		}else{
			strcat(RqFrom, prefix);
			if (strlen(prefix)) strcat(RqFrom, ".");
			strcat(RqFrom, ci->column_name);
			strcat(RqInto, ":");
			strcat(RqInto, Rname);
			strcat(RqInto, "#");
			strcat(RqInto, ci->column_name);
		}
		strcat(WriteInto, ":");
		strcat(WriteInto,SourceForFile);
		strcat(WriteInto, "#");
		strcat(WriteInto, ci->column_name);
		if (curcel->next){
			strcat(RqFrom, ",");
			strcat(RqInto, ",");
			strcat(WriteInto, ",");
		}else{
			strcat(RqFrom, " FROM ");
			strcat(RqFrom, tabfr);
			strcat(RqFrom, " ");
			strcat(RqFrom, prefix);
			strcat(RqInto, ")");
			strcat(WriteInto, ")");
		}
		/* Ajouter la colonne ou le TO_CHAR(date, 'DD-MM-RRRR') dans la		*/
		/* partie SELECT:													*/
		/* Ajouter la colonne ou le TO_DATE(date, 'DD-MM-RRRR') dans la		*/
		/* partie VALUES:													*/
		curcel = curcel->next;
	}
	/* Destruction de l'objet de type UTI_TABLE qui détruit sa liste ainsi  */
	/* que sa structure de lecture:											*/
	DelInfosTable(TableFrom);
	nchamps=&nchp;
	return OK;
}
/****************************************************************************/
/*																			*/
/* Fonction permettant de tester la présence d'une table:					*/
/* En entrée:																*/
/* - Pointeur applicatif pGen sur objet application.						*/
/* - chaîne de connexion:													*/
/*		user,																*/
/*		password,															*/
/*		base																*/
/* - OWNER de la table pour le cas ou il n'y a pas de synomym.				*/
/* - En retour:																*/
/*   OK:	la table existe déjà:											*/
/*   FIN:	la table n'existe pas:											*/
/*   KO:	Erreur:															*/
/****************************************************************************/
DLLSO	int	ExisteTable(
			DSO_xGen	*pGen,
			char		*user,
			char		*pass,
			char		*base,
			char		*owne,
			char		*tabl
			){

	int			Retour = KO;
	char		stmt[300], tampon[100];
	UTI_LECT	*lstbl;
	/* ---------------------------------------------------------------------*/
	strcpy(
		tampon,
		"SELECT table_name, owner FROM all_tables WHERE table_name='%s' and owner=UPPER('%s')"
	);
	sprintf(stmt, tampon, tabl, owne);
	/* ---------------------------------------------------------------------*/
	/* Rechercher si la table existe:										*/
	/* ---------------------------------------------------------------------*/
	Retour =
		UtiLectCreateListReq(
			user, pass, base,
			&lstbl, pGen,
			stmt,
			"TMPSEARCHTB", AVL, "OWNER", NULL);
	if (Retour!=OK){
		DSO_Erreur(pGen, "Inpossible d'ouvrir la requête:%s!\n", stmt);
		return(KO);
	}
	/* ---------------------------------------------------------------------*/
	/* Il existe une clé => la table existe.								*/
	/* ---------------------------------------------------------------------*/
	if (lstbl->avl->NbCles > 0){
		Retour	=	OK;
	}else{
		Retour	=	FIN;
	}
	UtiLectDelete(lstbl);
	return Retour;
}
/****************************************************************************/
/* Fonction commune qui à partir du type de données exprimé façon ORACLE	*/
/* prépare la bonne contante à mettre avant le mot clé AS des ALIAS.		*/
/* Cette dernière analyse la chaîne par exemple NUMBER(6,2) VARCHAR2(50), ou*/
/* DATE, NUMBER ... et renvoie par exemple 0 pour un NUMBER (0 as ALIAS)	*/
/* ou encore '              ' as ALIAS DATE ...								*/
/****************************************************************************/
DLLSO	char *AsAlias(char *type, char *cnst)
{
	char		*c, *p, *x, stlng[10];
	int			lng1, lng2;

	/*----------------------------------------------------------------------*/
	/* Récupérer la longueur définie pour ce réceptacle un parenthèse		*/
	/* implque un NUMBER ou VARCHAR2(taille).								*/
	c = strchr(type, '(');
	if ((type) &&(c)){
		/* ---------------------------------------------------------------- */
		/* Extraire la taille:												*/
		p		=	strchr(c+1, ')');
		x		=	strchr(c+1, ',');
		if (p){
			if (x){
				strncpy(stlng, c+1, x-c);
				stlng[x-c-1]	=	'\0';
				lng1			=	atoi(stlng);
				strncpy(stlng, x+1, p-x);
				stlng[p-x-1]	=	'\0';
				lng2			=	atoi(stlng);
				/* Format NUMBER (n,p)							*/
				sprintf(cnst, "%*.*lf", lng1, lng2, 0.0);
			}else{
				strncpy(stlng, c+1, p-c);
				stlng[p-c-1]	=	'\0';
				lng1			=	atoi(stlng);
				lng2		=	0;
				if (strstr(type, "NUMBER")){
					sprintf(cnst, "%*.*ld", lng2, lng1, 0);
				}else{
					sprintf(cnst,
						"'%.*s'",
						lng1,
						"                                               "
					);
				}
			}
		}else{
			lng1 = lng2 = 0;
		}
	}else{
		memset(cnst, ' ', 99);
		cnst[99] = '\0';
		if (!_stricmp(type, "DATE")){
			lng1		=	14;
			lng2		=	0;
			cnst[0]		= '\'';
			cnst[lng1+1]	=	'\'';
			cnst[lng1+2]	=	'\0';
		}else if (!_stricmp(type, "NUMBER")){
			lng1	=	18;
			lng2	=	0;
			strcpy(cnst, "0");
		}else{
			return NULL;
		}
	}
	return cnst;
}

