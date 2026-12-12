#include <stdio.h>
#include <time.h>
#include "noyau_orac.h"
#include "noyau_proc.h"
#include "noyau_util.h"

int main(int argc, char *argv[])
{
    DSO_xGen Gen, *pGen = &Gen;
    UTI_LECT *w1 = NULL, *w2 = NULL, *a1 = NULL, *a2 = NULL;
    clock_t t0, t1;
    if (DSO_InitApp(pGen, "/user/passwd/base/module/app/date/source/heure/delai/oramod/trace", argc, argv) != OK) return 1;
    t0 = clock();
    if (UtiWriteCreateFAuto(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &w1, pGen, "DELETE FROM SALES_CONSOLIDATED WHERE 1=0", "W1") != OK) return 1;
    if (UtiWriteCreateFAuto(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &w2, pGen, "DELETE FROM SALES_CONSOLIDATED WHERE 1=0", "W2") != OK) return 1;
    if (UtiLectCreateListReq(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &a1, pGen, "SELECT REGION_CODE, REGION_NAME, TAX_RATE, DISCOUNT FROM REF_REGIONS", "AVL1", AVL, "REGION_CODE", NULL) != OK) return 1;
    if (UtiLectCreateListReq(pGen->MainUname, pGen->MainPassw, pGen->MainInsta, &a2, pGen, "SELECT CUST_ID, REGION_CODE, SEGMENT, CUST_NAME, CREDIT_MAX FROM REF_CUSTOMERS", "AVL2", AVL, "CUST_ID", NULL) != OK) return 1;
    t1 = clock();
    printf("\n[SHARED CONTEXT] w1->ctx=%p | w2->ctx=%p | CPU=%.4f s\n",
           pGen->Curs[w1->cnx]->ctx, pGen->Curs[w2->cnx]->ctx,
           (double)(t1 - t0) / CLOCKS_PER_SEC);
    UtiLectDelete(w1); UtiLectDelete(w2); UtiLectDelete(a1); UtiLectDelete(a2);
    DSO_FinApp(pGen);
    return 0;
}
