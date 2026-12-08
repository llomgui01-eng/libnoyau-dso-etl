#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "noyau_util.h"

int main(int argc, char *argv[])
{
    DSO_xGen Gen, *pGen = &Gen;
    UTI_LECT *lReg = NULL, *lCust = NULL, *lOrd = NULL, *lIns = NULL;
    NODE *ndReg = NULL, *ndCust = NULL;
    long nb_lu = 0, nb_valide = 0, nb_rejet = 0;
    clock_t t0, t1;
    double sec;

    if (DSO_InitApp(pGen, "/user/passwd/base/module/app/date/source/heure/delai/oramod/trace", argc, argv) != OK) return 1;

    UtiLectCreateListReq(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &lReg, pGen,
        "SELECT REGION_CODE, REGION_NAME, TAX_RATE, DISCOUNT FROM REF_REGIONS", "AVL_REGIONS", AVL, "REGION_CODE", NULL);
    UtiLectCreateListReq(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &lCust, pGen,
        "SELECT CUST_ID, REGION_CODE, SEGMENT, CREDIT_MAX FROM REF_CUSTOMERS", "AVL_CUSTOMERS", AVL, "CUST_ID", NULL);

    UtiLectCreateFAuto(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &lOrd, pGen,
        "SELECT ORDER_ID, REGION_CODE, CUST_ID, QTY, UNIT_PRICE, STATUS_CODE FROM ORDERS_SRC ORDER BY REGION_CODE, CUST_ID, ORDER_ID", "LECT_ORDERS");
    UtiLectCreateFAuto(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &lIns, pGen,
        "SELECT 1 FROM DUAL", "EXEC_INS");

    t0 = clock();
    while (lOrd->FetchOrRead(lOrd) == OK) {
        void   **row     = (void **)lOrd->Data[lOrd->Curline];
        long *pOrderId = (double *)row[0];
        char   *pRegCode = (char *)row[1];
        long *pCustId  = (double *)row[2];
        long *pQty     = (double *)row[3];
        float *pPrice   = (double *)row[4];
        char   *pStatus  = (char *)row[5];

        nb_lu++;
        if (nb_lu == 1) {
            printf("[DEBUG L1] ID=%ld REG=[%s] CUST=%ld QTY=%ld STATUS=[%s]\n",
                   *pOrderId, pRegCode, *pCustId, *pQty, pStatus);
        }

        ndReg  = AVLFindO(lReg->avl, "REGION_CODE", pRegCode, NULL);
        ndCust = AVLFindO(lCust->avl, "CUST_ID", pCustId, NULL);
        if (!ndReg || !ndCust) { nb_rejet++; continue; }

        if (strncmp(pStatus, "OPEN", 4) == 0 && *pQty >= 5) {
            void   **regRow  = (void **)ndReg->lsdata->first->data;
            void   **custRow = (void **)ndCust->lsdata->first->data;
            double net   = (*pQty) * (*pPrice) * (1.0 - *(double *)regRow[3]);
            double tax   = net * (*(double *)regRow[2]);
            char sql_ins[512];
            snprintf(sql_ins, sizeof(sql_ins),
                "INSERT INTO ORDERS_TGT VALUES (%ld, '%s', %ld, '%s', %.2f, %.2f, %.2f)",
                *pOrderId, pRegCode, *pCustId, (char *)custRow[2], net, tax, net + tax);
            UtiExeRequ2(lIns, sql_ins);
            nb_valide++;
        }
    }
    UtiExeRequ2(lIns, "COMMIT");
    t1 = clock();
    sec = (double)(t1 - t0) / CLOCKS_PER_SEC;

    printf("[PERF]  Lignes lues : %ld en %.4f s (%.0f lignes/s)\n", nb_lu, sec, sec > 0 ? nb_lu / sec : 0);
    printf("[BILAN] Validees & inserees : %ld | Rejets AVL (UNKNOWN) : %ld\n", nb_valide, nb_rejet);

    UtiLectDelete(lIns); UtiLectDelete(lOrd); UtiLectDelete(lCust); UtiLectDelete(lReg);
    DSO_FinApp(pGen);
    return 0;
}
