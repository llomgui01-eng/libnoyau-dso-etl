#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "noyau_orac.h"
#include "noyau_proc.h"
#include "noyau_util.h"

typedef struct {
    char   *rec_type, *tx_id, *region_code;
    long   *cust_id;
    char   *prod_code, *sale_date;
    double *qty, *net_amt, *vat_amt, *gross_amt, *mov_cnt;
    char   *valid_flag;
    double *TOT00QTY, *TOT01NET_AMT; /* Niveau 1 : Fin (Region, Cust, Prod, Date) */
    double *TOT02QTY, *TOT03NET_AMT; /* Niveau 2 : Client (Region, Cust)          */
    double *TOT04QTY, *TOT05NET_AMT; /* Niveau 3 : Region (Region)                */
} RuptRow;

static UTI_LECT *gAvlReg = NULL, *gAvlCust = NULL, *gAvlProd = NULL, *gFMov = NULL;
static FILE *gOutFin = NULL, *gOutCust = NULL, *gOutReg = NULL;
static long gNbValides = 0, gNbFin = 0, gNbCust = 0, gNbReg = 0;
static double gSumFinNet = 0.0, gSumCustNet = 0.0, gSumRegNet = 0.0;

int RgPrepareRupt(UTI_LECT *l, int elt, long j)
{
    RuptRow *r = (RuptRow *)l->Data[l->Curline];
    NODE *ndReg, *ndCust, *ndProd;
    StdConvChar(l, elt, j);
    if (!r->rec_type || strncmp(r->rec_type, "MOV", 3) != 0) return OK;
    if (!r->net_amt) r->net_amt = (double *)calloc(1, sizeof(double));
    if (!r->valid_flag) r->valid_flag = (char *)calloc(2, sizeof(char));

    ndReg  = AVLFindO(gAvlReg->avl,  "REGION_CODE", r->region_code, NULL);
    ndCust = AVLFindO(gAvlCust->avl, "CUST_ID",     r->cust_id,     NULL);
    ndProd = AVLFindO(gAvlProd->avl, "PROD_CODE",   r->prod_code,   NULL);
    if (ndReg && ndCust && ndProd) {
        void **p = (void **)ndProd->lsdata->first->data;
        void **c = (void **)ndCust->lsdata->first->data;
        void **g = (void **)ndReg->lsdata->first->data;
        double q = r->qty ? *(r->qty) : 0.0;
        double gross = q * (*(double *)p[2]);
        if (((char *)p[4])[0] == 'Y' && gross <= (*(double *)c[4])) {
            *(r->net_amt) = gross * (1.0 - (*(double *)g[3]));
            r->valid_flag[0] = '1';
            gNbValides++;
            return OK;
        }
    }
    if (r->qty) *(r->qty) = 0.0;
    *(r->net_amt) = 0.0;
    r->valid_flag[0] = '0';
    return OK;
}

#define NBFMT_R 12
UTI_TYPI FmtRupt[NBFMT_R + 5] = {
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
    {0, 0, ORA_STR,  2, RgPrepareRupt, NULL, "VALID_FLAG", 0},
    {0, 0, ORA_FLO, 16, NULL, NULL, "QTY",       0},
    {0, 0, ORA_FLO, 16, NULL, NULL, "NET_AMT",   0},
    {0, 0, ORA_FLO, 16, NULL, NULL, "VAT_AMT",   0},
    {0, 0, ORA_FLO, 16, NULL, NULL, "GROSS_AMT", 0},
    {0, 0, ORA_FLO, 10, NULL, NULL, "MOV_CNT",   0}
};

int CallOnRuptFin(UTI_LECT *l, int evS)
{
    RuptRow *c = (RuptRow *)l->Data[l->Curline];
    RuptRow *p = (RuptRow *)l->SDat[evS];
    int okC = (l->status == OK && c && c->rec_type && strncmp(c->rec_type, "MOV", 3) == 0);
    double q = (okC && c->qty) ? *(c->qty) : 0.0;
    double n = (okC && c->net_amt) ? *(c->net_amt) : 0.0;

    if (p && p->rec_type && strncmp(p->rec_type, "MOV", 3) == 0 && *(p->TOT00QTY) > 0.0) {
        fprintf(gOutFin, "%s;%ld;%s;%s;%.2f;%.2f\n",
                p->region_code, p->cust_id ? *(p->cust_id) : 0L, p->prod_code, p->sale_date,
                *(p->TOT00QTY), *(p->TOT01NET_AMT));
        gSumFinNet += *(p->TOT01NET_AMT);
        gNbFin++;
    }
    if (p) {
        *(p->TOT00QTY) = q; *(p->TOT01NET_AMT) = n;
        *(p->TOT02QTY) += q; *(p->TOT03NET_AMT) += n;
        *(p->TOT04QTY) += q; *(p->TOT05NET_AMT) += n;
    }
    return OK;
}

int CallOnRuptCust(UTI_LECT *l, int evS)
{
    RuptRow *p = (RuptRow *)l->SDat[evS];
    if (p && p->rec_type && strncmp(p->rec_type, "MOV", 3) == 0 && *(p->TOT02QTY) > 0.0) {
        fprintf(gOutCust, "%s;%ld;%.2f;%.2f\n",
                p->region_code, p->cust_id ? *(p->cust_id) : 0L,
                *(p->TOT02QTY), *(p->TOT03NET_AMT));
        gSumCustNet += *(p->TOT03NET_AMT);
        gNbCust++;
        *(p->TOT02QTY) = 0.0; *(p->TOT03NET_AMT) = 0.0;
    }
    return CallOnRuptFin(l, evS);
}

int CallOnRuptRegion(UTI_LECT *l, int evS)
{
    RuptRow *p = (RuptRow *)l->SDat[evS];
    if (p && p->rec_type && strncmp(p->rec_type, "MOV", 3) == 0 && *(p->TOT04QTY) > 0.0) {
        fprintf(gOutReg, "%s;%.2f;%.2f\n", p->region_code, *(p->TOT04QTY), *(p->TOT05NET_AMT));
        gSumRegNet += *(p->TOT05NET_AMT);
        gNbReg++;
        *(p->TOT04QTY) = 0.0; *(p->TOT05NET_AMT) = 0.0;
    }
    return CallOnRuptCust(l, evS);
}

int CallOnRuptNone(UTI_LECT *l, int evS)
{
    RuptRow *c = (RuptRow *)l->Data[l->Curline];
    RuptRow *p = (RuptRow *)l->SDat[evS];
    if (l->status == OK && p && c && c->rec_type && strncmp(c->rec_type, "MOV", 3) == 0) {
        double q = c->qty ? *(c->qty) : 0.0;
        double n = c->net_amt ? *(c->net_amt) : 0.0;
        *(p->TOT00QTY) += q; *(p->TOT01NET_AMT) += n;
        *(p->TOT02QTY) += q; *(p->TOT03NET_AMT) += n;
        *(p->TOT04QTY) += q; *(p->TOT05NET_AMT) += n;
    }
    return OK;
}

MASK MaskRupt3[4] = {
    { RUPTON, RUPTQQ, RUPTQQ, RUPTQQ },
    { RUPTOF, RUPTON,  RUPTQQ, RUPTQQ },
    { RUPTOF, RUPTOF,  RUPTOR,  RUPTOR  },
    { RUPTOF, RUPTOF,  RUPTOF,  RUPTOF  }
};
UTI_FCTRUPT EvnRupt3[4] = { CallOnRuptRegion, CallOnRuptCust, CallOnRuptFin, CallOnRuptNone };

int main(int argc, char *argv[])
{
    DSO_xGen Gen, *pGen = &Gen;
    clock_t t0, t1;
    double sec;

    if (DSO_InitApp(pGen, "/user/passwd/base/module/app/date/source/heure/delai/oramod/trace", argc, argv) != OK) return 1;
    gOutFin  = fopen("data/sales_consolidated_roll.dat", "w");
    gOutCust = fopen("data/sales_summary_customer.dat", "w");
    gOutReg  = fopen("data/sales_summary_region.dat", "w");

    if (UtiLectCreateListReq(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &gAvlReg, pGen, "SELECT REGION_CODE, REGION_NAME, TAX_RATE, DISCOUNT FROM REF_REGIONS", "AVL_REG", AVL, "REGION_CODE", NULL) != OK) return 1;
    if (UtiLectCreateListReq(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &gAvlCust, pGen, "SELECT CUST_ID, REGION_CODE, SEGMENT, CUST_NAME, CREDIT_MAX FROM REF_CUSTOMERS", "AVL_CUST", AVL, "CUST_ID", NULL) != OK) return 1;
    if (UtiLectCreateListReq(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &gAvlProd, pGen, "SELECT PROD_CODE, CATEGORY, UNIT_PRICE, VAT_RATE, ACTIVE_FLAG FROM REF_PRODUCTS", "AVL_PROD", AVL, "PROD_CODE", NULL) != OK) return 1;

    if (UtiLectCreateFic(&gFMov, "data/", "sales_movements.dat", pGen, NBFMT_R, FmtRupt, 1, "MOV", 1, 1) != OK) return 1;
    if (UtiLectInitRupt2(gFMov, 4, MaskRupt3, EvnRupt3, 4, 6,
        "REGION_CODE", "CUST_ID", "PROD_CODE", "SALE_DATE",
        "MOV#QTY", "MOV#NET_AMT", "MOV#QTY", "MOV#NET_AMT", "MOV#QTY", "MOV#NET_AMT") != OK) return 1;

    t0 = clock();
    while ((*gFMov->FetchOrRead)(gFMov) == OK);
    t1 = clock();
    sec = (double)(t1 - t0) / CLOCKS_PER_SEC;

    if (gOutFin) fclose(gOutFin);
    if (gOutCust) fclose(gOutCust);
    if (gOutReg) fclose(gOutReg);

    printf("\n====================================================================\n");
    printf("[RUPTURES 3 NIVEAUX] CPU : %.4f s | Mvt valides : %ld\n", sec, gNbValides);
    printf("  - Niveau 1 (Fin Cle 4D) : %ld groupes | Total Net = %.2f\n", gNbFin, gSumFinNet);
    printf("  - Niveau 2 (Client)     : %ld groupes | Total Net = %.2f\n", gNbCust, gSumCustNet);
    printf("  - Niveau 3 (Region)     : %ld groupes | Total Net = %.2f\n", gNbReg, gSumRegNet);
    printf("====================================================================\n");
    UtiLectDelete(gFMov); UtiLectDelete(gAvlProd); UtiLectDelete(gAvlCust); UtiLectDelete(gAvlReg);
    DSO_FinApp(pGen);
    return 0;
}
