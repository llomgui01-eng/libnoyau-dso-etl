#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "noyau_util.h"

int main(int argc, char *argv[])
{
    DSO_xGen Gen, *pGen = &Gen;
    UTI_LECT *l1 = NULL;
    long count = 0;
    clock_t t0, t1;
    double sec;

    if (DSO_InitApp(pGen, "/user/passwd/base/module/app/date/source/heure/delai/oramod/trace", argc, argv) != OK) {
        fprintf(stderr, "[ERREUR] Echec DSO_InitApp\n");
        DSO_FinApp(pGen);
        return 1;
    }

    if (UtiLectCreateFAuto(
            pGen->MainUname, pGen->MainPassw, pGen->MainInsta,
            &l1, pGen,
            "SELECT id_ligne, code_cat, libelle, montant FROM BENCH_DATA",
            "LECT_BENCH") != OK) {
        fprintf(stderr, "[ERREUR] Echec UtiLectCreateFAuto\n");
        DSO_FinApp(pGen);
        return 1;
    }

    t0 = clock();
    while (l1->FetchOrRead(l1) == OK) {
        count++;
    }
    t1 = clock();

    sec = (double)(t1 - t0) / CLOCKS_PER_SEC;
    printf("==========================================\n");
    printf("[SUCCES] Lignes lues : %ld\n", count);
    printf("[PERF]   Temps CPU   : %.4f s (%.0f lignes/s)\n", sec, sec > 0 ? count / sec : 0);
    printf("==========================================\n");

    DSO_FinApp(pGen);
    return 0;
}
