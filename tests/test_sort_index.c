#include <stdio.h>
#include <time.h>
#include "noyau_util.h"

#define NBFMT_ORD 8
UTI_TYPI FmtOrders[NBFMT_ORD] = {
    {0, 0, ORA_INT, 10, NULL, ";", "ORDER_ID",    0},
    {0, 0, ORA_STR, 10, NULL, ";", "REGION_CODE", 0},
    {0, 0, ORA_INT,  8, NULL, ";", "CUST_ID",     0},
    {0, 0, ORA_STR, 10, NULL, ";", "SEGMENT",     0},
    {0, 0, ORA_FLO, 12, NULL, ";", "NET_AMOUNT",  0},
    {0, 0, ORA_FLO, 12, NULL, ";", "TAX_AMOUNT",  0},
    {0, 0, ORA_FLO, 12, NULL, ";", "GROSS_TOTAL", 0},
    {0, 0, ORA_STR, 10, NULL, ";", "STATUS_CODE", 0}
};

int main(int argc, char *argv[])
{
    DSO_xGen Gen, *pGen = &Gen;
    clock_t t0, t1;
    int ret;

    if (DSO_InitApp(pGen, "/user/passwd/base/module/app/date/source/heure/delai/oramod/trace", argc, argv) != OK) return 1;

    t0 = clock();
    ret = UtiLectSortFic("data/", "orders_batch.dat", "data/", "orders_sorted.dat",
                         pGen, NBFMT_ORD, FmtOrders, 1, 5000, "SORT_ORDERS", 0, 0,
                         "REGION_CODE", "ORDER_ID", "DESC", NULL);
    t1 = clock();

    printf("\n==========================================\n");
    printf("[SORT_INDEX] Code retour : %d | Temps CPU : %.4f s\n", ret, (double)(t1 - t0) / CLOCKS_PER_SEC);
    printf("==========================================\n");

    DSO_FinApp(pGen);
    return (ret == OK) ? 0 : 1;
}
