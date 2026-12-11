#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "noyau_util.h"

static UTI_LECT *gAvlReg  = NULL;
static UTI_LECT *gAvlCust = NULL;
static UTI_LECT *gAvlProd = NULL;
static FILE     *gFReject = NULL;
static double gQ=0, gN=0, gV=0, gG=0, gC=0;
static long gNbLu = 0, gNbRejet = 0, gNbInsert = 0, gNbUpdate = 0, gNbSup = 0;
static int gLastEv = -1;
static double gGrpQty = 0, gGrpNet = 0, gGrpVat = 0, gGrpGross = 0, gGrpCnt = 0;

static UTI_LECT *gWUpd = NULL;
static UTI_LECT *gWIns = NULL;
static UTI_LECT *gFMov = NULL;

typedef struct {
    char   *rec_type;
    long   *tx_id;
    char   *region_code;
    long   *cust_id;
    char   *prod_code;
    char   *sale_date;
    double *qty;
    double *net_amt;
    double *vat_amt;
    double *gross_amt;
    double *mov_cnt;
    char   *valid_flag;
    double *QTY;
    double *NET_AMT;
    double *VAT_AMT;
    double *GROSS_AMT;
    double *MOV_CNT;
} MovRow;

int RgValidateMove(UTI_LECT *l, int elt, long j)
{
    MovRow *r = (MovRow *)l->Data[l->Curline];
    NODE *ndReg, *ndCust, *ndProd;
    const char *motif = NULL;

    StdConvChar(l, elt, j);
    if (!r->rec_type || strncmp(r->rec_type, "MOV", 3) != 0) return OK;

    gNbLu++;
    if (!r->net_amt)   r->net_amt   = (double *)calloc(1, sizeof(double));
    if (!r->vat_amt)   r->vat_amt   = (double *)calloc(1, sizeof(double));
    if (!r->gross_amt) r->gross_amt = (double *)calloc(1, sizeof(double));
    if (!r->mov_cnt)   r->mov_cnt   = (double *)calloc(1, sizeof(double));
    if (!r->valid_flag) r->valid_flag = (char *)calloc(2, sizeof(char));

    ndReg  = AVLFindO(gAvlReg->avl,  "REGION_CODE", r->region_code, NULL);
    ndCust = AVLFindO(gAvlCust->avl, "CUST_ID",     r->cust_id,     NULL);
    ndProd = AVLFindO(gAvlProd->avl, "PROD_CODE",   r->prod_code,   NULL);

    if (!ndReg)       motif = "UNKNOWN_REGION";
    else if (!ndCust) motif = "UNKNOWN_CUSTOMER";
    else if (!ndProd) motif = "UNKNOWN_PRODUCT";
    else {
        void **prodRow = (void **)ndProd->lsdata->first->data;
        void **custRow = (void **)ndCust->lsdata->first->data;
        void **regRow  = (void **)ndReg->lsdata->first->data;
        char   active  = ((char *)prodRow[4])[0];
        double price   = *(double *)prodRow[2];
        double vatRate = *(double *)prodRow[3];
        double disc    = *(double *)regRow[3];
        double credMax = *(double *)custRow[4];
        double q       = r->qty ? *(r->qty) : 0.0;
        double gross   = q * price;

        if (active != 'Y') {
            motif = "INACTIVE_PRODUCT";
        } else if (gross > credMax) {
            motif = "CREDIT_LIMIT_EXCEEDED";
        } else {
            double net = gross * (1.0 - disc);
            double vat = net * vatRate;
            *(r->net_amt)   = net;
            *(r->vat_amt)   = vat;
            *(r->gross_amt) = net + vat;
            *(r->mov_cnt)   = 1.0;
            r->valid_flag[0] = '1'; gQ+=q; gN+=net; gV+=vat; gG+=(net+vat); gC+=1.0;
            return OK;
        }
    }

    gNbRejet++;
    r->valid_flag[0] = '0';
    *(r->net_amt) = *(r->vat_amt) = *(r->gross_amt) = *(r->mov_cnt) = 0.0;
    if (gFReject) {
        fprintf(gFReject, "REJ;%ld;%s;%.0f;%s;%s;%.0f;%s\n",
                r->tx_id ? *(r->tx_id) : 0L,
                r->region_code ? r->region_code : "",
                (double)(r->cust_id ? *(r->cust_id) : 0L),
                r->prod_code ? r->prod_code : "",
                r->sale_date ? r->sale_date : "",
                r->qty ? *(r->qty) : 0.0,
                motif);
    }
    return OK;
}

#define NBFMT_MOV 12
UTI_TYPI FmtMov[NBFMT_MOV + 5] = {
    {0, 0, ORA_STR,  4, NULL,           ";", "REC_TYPE",    0},
    {0, 0, ORA_INT, 10, NULL,           ";", "TX_ID",       0},
    {0, 0, ORA_STR, 10, NULL,           ";", "REGION_CODE", 0},
    {0, 0, ORA_INT, 10, NULL,           ";", "CUST_ID",     0},
    {0, 0, ORA_STR, 12, NULL,           ";", "PROD_CODE",   0},
    {0, 0, ORA_STR, 10, NULL,           ";", "SALE_DATE",   0},
    {0, 0, ORA_FLO, 10, NULL,           ";", "QTY",         0},
    {0, 0, ORA_FLO, 16, NULL,           NULL, "NET_AMT",    0},
    {0, 0, ORA_FLO, 16, NULL,           NULL, "VAT_AMT",    0},
    {0, 0, ORA_FLO, 16, NULL,           NULL, "GROSS_AMT",  0},
    {0, 0, ORA_FLO, 10, NULL,           NULL, "MOV_CNT",    0},
    {0, 0, ORA_STR,  2, RgValidateMove, NULL, "VALID_FLAG", 0},
    {0, 0, ORA_FLO, 16, NULL, NULL, "QTY",       0},
    {0, 0, ORA_FLO, 16, NULL, NULL, "NET_AMT",   0},
    {0, 0, ORA_FLO, 16, NULL, NULL, "VAT_AMT",   0},
    {0, 0, ORA_FLO, 16, NULL, NULL, "GROSS_AMT", 0},
    {0, 0, ORA_FLO, 10, NULL, NULL, "MOV_CNT",   0}
};

int OnRuptChange(UTI_LECT *l, int evS) {
    MovRow *p = (MovRow *)l->SDat[evS], *c = (MovRow *)l->Data[l->Curline];
    int ok = (l->status == OK && c && c->valid_flag && c->valid_flag[0] == '1');
    double cQ = ok ? *(c->qty) : 0, cN = ok ? *(c->net_amt) : 0, cV = ok ? *(c->vat_amt) : 0, cG = ok ? *(c->gross_amt) : 0, cC = ok ? 1.0 : 0;
    if (p && (gC - cC) > 0.5 && gLastEv >= 0) {
        *(p->QTY) = gQ - cQ; *(p->NET_AMT) = gN - cN; *(p->VAT_AMT) = gV - cV; *(p->GROSS_AMT) = gG - cG; *(p->MOV_CNT) = gC - cC;
        if (gLastEv == 0) { if (UtiWrite(gWIns, evS, OK) == KO) return KO; gNbInsert++; }
        else              { if (UtiWrite(gWUpd, evS, OK) == KO) return KO; gNbUpdate++; }
    }
    gQ = cQ; gN = cN; gV = cV; gG = cG; gC = cC;
    return OK;
}
int OnRuptAccum(UTI_LECT *l, int evS) { (void)l; (void)evS; return OK; }

MASK MaskRupt[2] = { {RUPTOR, RUPTOR, RUPTOR, RUPTOR}, {RUPTOF, RUPTOF, RUPTOF, RUPTOF} };
UTI_FCTRUPT EvnRupt[2] = { OnRuptChange, OnRuptAccum };
UTI_TRIPLET PevnAdd[2] = {{"MOV", SYNCINF, "R_CONS"}, {"R_CONS", SYNCSUP, "MOV"}};
UTI_TRIPLET PevnUpd[2] = {{"MOV", SYNCHRO, "R_CONS"}, {"R_CONS", SYNCHRO, "MOV"}};
UTI_TRIPLET PevnSup[2] = {{"MOV", SYNCSUP, "R_CONS"}, {"R_CONS", SYNCINF, "MOV"}};
short OnSyncSup(struct SYNC *S) { (void)S; gNbSup++; return OK; }
static void FillTot(MovRow *c) {
    if (!c->QTY) c->QTY=(double*)calloc(1,sizeof(double));
    if (!c->NET_AMT) c->NET_AMT=(double*)calloc(1,sizeof(double));
    if (!c->VAT_AMT) c->VAT_AMT=(double*)calloc(1,sizeof(double));
    if (!c->GROSS_AMT) c->GROSS_AMT=(double*)calloc(1,sizeof(double));
    if (!c->MOV_CNT) c->MOV_CNT=(double*)calloc(1,sizeof(double));
    *(c->QTY)=c->qty?*(c->qty):0; *(c->NET_AMT)=c->net_amt?*(c->net_amt):0; *(c->VAT_AMT)=c->vat_amt?*(c->vat_amt):0; *(c->GROSS_AMT)=c->gross_amt?*(c->gross_amt):0; *(c->MOV_CNT)=1.0;
}
short OnSyncAdd(struct SYNC *S) { MovRow *c=(MovRow*)gFMov->Data[gFMov->Curline]; (void)S; if (c && c->valid_flag && c->valid_flag[0]=='1') { if (gWIns->UpdatOrWrit(gWIns, -1, gFMov->status)==KO) return KO; gNbInsert++; } return OK; }
short OnSyncUpd(struct SYNC *S) { MovRow *c=(MovRow*)gFMov->Data[gFMov->Curline]; (void)S; if (c && c->valid_flag && c->valid_flag[0]=='1') { if (gWUpd->UpdatOrWrit(gWUpd, -1, gFMov->status)==KO) return KO; gNbUpdate++; } return OK; }
UTI_EVNT SyncEvts[3] = { {PevnAdd, OnSyncAdd, ISACTIV}, {PevnUpd, OnSyncUpd, ISACTIV}, {PevnSup, OnSyncSup, ISACTIV} };

int main(int argc, char *argv[])
{
    DSO_xGen Gen, *pGen = &Gen;
    UTI_LECT *lDb = NULL;
    UTI_SYNC *Synchro = NULL;
    clock_t t0, t1;
    double sec;
    int ret;
    char *rqSel = "SELECT REGION_CODE, CUST_ID, PROD_CODE, SALE_DATE FROM SALES_CONSOLIDATED ORDER BY REGION_CODE, CUST_ID, PROD_CODE, SALE_DATE";
    char *rqUpd = "UPDATE SALES_CONSOLIDATED SET TOTAL_QTY = TOTAL_QTY + :MOV#QTY, NET_AMOUNT = NET_AMOUNT + :MOV#NET_AMT, VAT_AMOUNT = VAT_AMOUNT + :MOV#VAT_AMT, GROSS_AMOUNT = GROSS_AMOUNT + :MOV#GROSS_AMT, MOV_COUNT = MOV_COUNT + :MOV#MOV_CNT WHERE REGION_CODE = :MOV#REGION_CODE AND CUST_ID = :MOV#CUST_ID AND PROD_CODE = :MOV#PROD_CODE AND SALE_DATE = :MOV#SALE_DATE";
    char *rqIns = "INSERT INTO SALES_CONSOLIDATED (REGION_CODE, CUST_ID, PROD_CODE, SALE_DATE, TOTAL_QTY, NET_AMOUNT, VAT_AMOUNT, GROSS_AMOUNT, MOV_COUNT) VALUES (:MOV#REGION_CODE, :MOV#CUST_ID, :MOV#PROD_CODE, :MOV#SALE_DATE, :MOV#QTY, :MOV#NET_AMT, :MOV#VAT_AMT, :MOV#GROSS_AMT, :MOV#MOV_CNT)";

    if (DSO_InitApp(pGen, "/user/passwd/base/module/app/date/source/heure/delai/oramod/trace", argc, argv) != OK) return 1;
    gFReject = fopen("data/sales_rejects.dat", "w");
    if (gFReject) fprintf(gFReject, "TYPE;TX_ID;REGION_CODE;CUST_ID;PROD_CODE;SALE_DATE;QTY;REJECT_REASON\n");

    if (UtiLectCreateListReq(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &gAvlReg, pGen, "SELECT REGION_CODE, REGION_NAME, TAX_RATE, DISCOUNT FROM REF_REGIONS", "AVL_REG", AVL, "REGION_CODE", NULL) != OK) return 1;
    if (UtiLectCreateListReq(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &gAvlCust, pGen, "SELECT CUST_ID, REGION_CODE, SEGMENT, CUST_NAME, CREDIT_MAX FROM REF_CUSTOMERS", "AVL_CUST", AVL, "CUST_ID", NULL) != OK) return 1;
    if (UtiLectCreateListReq(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &gAvlProd, pGen, "SELECT PROD_CODE, CATEGORY, UNIT_PRICE, VAT_RATE, ACTIVE_FLAG FROM REF_PRODUCTS", "AVL_PROD", AVL, "PROD_CODE", NULL) != OK) return 1;
    if (UtiLectCreateFic(&gFMov, "data/", "sales_movements.dat", pGen, NBFMT_MOV, FmtMov, 1, "MOV", 1, 1) != OK) return 1;
    if (UtiLectCreateFAuto(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &lDb, pGen, rqSel, "R_CONS") != OK) return 1;

    Synchro = SyncCreateByName(2, 4, 3, SyncEvts, gFMov, lDb, "REGION_CODE", "CUST_ID", "PROD_CODE", "SALE_DATE");
    if (!Synchro) return 1;
    Synchro->null_on = 0;
    if (UtiLectInitRupt2(gFMov, 2, MaskRupt, EvnRupt, 4, 5, "REGION_CODE", "CUST_ID", "PROD_CODE", "SALE_DATE", "MOV#QTY", "MOV#NET_AMT", "MOV#VAT_AMT", "MOV#GROSS_AMT", "MOV#MOV_CNT") != OK) return 1;

    if (UtiWriteCreateFAuto(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &gWUpd, pGen, rqUpd, "W_UPD") != OK) return 1;
    if (UtiWriteCreateFAuto(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &gWIns, pGen, rqIns, "W_INS") != OK) return 1;
    RGFilterLINE("FLT_VAL1", "(MOV#VALID_FLAG)<>'1'", FILT, NULL, 1, gWIns, NULL);
    RGFilterLINE("FLT_VAL2", "(MOV#VALID_FLAG)<>'1'", FILT, NULL, 1, gWUpd, NULL);
    if (SyncInit(Synchro) != OK) return 1;

    t0 = clock();
    while ((ret = Synchronize(Synchro)) == OK);
    if (ret != KO) { if (gNbUpdate > 0) gWUpd->UpdatOrWrit(gWUpd, -1, FIN); if (gNbInsert > 0) gWIns->UpdatOrWrit(gWIns, -1, FIN); }
    t1 = clock();
    sec = (double)(t1 - t0) / CLOCKS_PER_SEC;
    if (gFReject) fclose(gFReject);

    printf("\n====================================================================\n");
    printf("[COMPOSITE ETL] Retour : %s | CPU : %.4f s (%.0f mvt/s)\n", (ret != KO) ? "OK (0)" : "KO (1)", sec, sec > 0 ? gNbLu / sec : 0);
    printf("  - Mouvements lus : %ld | Rejets AVL (split) : %ld\n", gNbLu, gNbRejet);
    printf("  - Cles UPDATE (blocs) : %ld | Cles INSERT (blocs) : %ld\n", gNbUpdate, gNbInsert); printf("  - Cles DB ignorees (Sup) : %ld\n", gNbSup);
    printf("====================================================================\n");

    DSO_SyncDelete(Synchro); UtiLectDelete(gAvlProd); UtiLectDelete(gAvlCust); UtiLectDelete(gAvlReg);
    DSO_FinApp(pGen);
    return (ret != KO) ? 0 : 1;
}
