#include <stdio.h>
#include <time.h>
#include "noyau_util.h"

int main(int argc, char *argv[])
{
    DSO_xGen Gen, *pGen = &Gen;
    clock_t t0, t1;
    int ret;

    if (DSO_InitApp(pGen, "/user/passwd/base/module/app/date/source/heure/delai/oramod/trace", argc, argv) != OK) return 1;

    t0 = clock();
    ret = UtiSQLLoader(pGen, "data/orders_batch.ctl", pGen->MainUname, pGen->MainPassw, pGen->MainInsta);
    t1 = clock();

    printf("==========================================\n");
    printf("[LOADER] Code retour : %d | Temps CPU : %.4f s\n", ret, (double)(t1 - t0) / CLOCKS_PER_SEC);
    printf("==========================================\n");

    DSO_FinApp(pGen);
    return (ret == OK) ? 0 : 1;
}
