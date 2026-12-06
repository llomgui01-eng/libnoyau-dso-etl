/* ------------------------------------------------------------------------	*/
/*						MONITORING			                                */
/*																			*/
/* ------------------------------------------------------------------------	*/


/* ------------------------------------------------------------------------	*/
/*				Fonction Interface Monitoring                               */
/* ------------------------------------------------------------------------	*/
DLLSO	int DSO_BeginTraceBase(DSO_xGen *pGen, UTI_LECT *l1, long seq);
DLLSO	int DSO_EndTraceBase(UTI_LECT *l1, long seq, short etat);
DLLSO	int DSO_TraceBase(UTI_LECT *l1, char *msg, long seq);
DLLSO	int DSO_ErreurBase(DSO_xGen *pGen, UTI_LECT *l1,
					 long id_trt, double *id_rejet, short cd_rejet,
					 char *lib_rejet, char *val_rejet );
DLLSO	int DSO_WarningBase(
				UTI_LECT *l1, long id_trt,
				char *cd_warn, char *lib_warn, char *val_warn);


#define MONITORING

