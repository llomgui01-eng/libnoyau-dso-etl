from docx import Document

md = """# Manuel Utilisateur & Guide Pratique — Bibliotheque ETL DSO (`libnoyau.so`)

## 1. Convention d'Appel & Parametres Ligne de Commande
Tout executable lie a `libnoyau.so` s'initialise via `DSO_InitApp()` avec une chaine unique d'arguments separes par `/` :

```bash
./mon_programme "/user=etl_user/passwd=etl_pass/base=ORCL/module=IMPORT_ORD/app=ETL_DEMO/date=08-12-2026:14.00/source=ORACLE/heure=2359/delai=1/oramod=1/trace=1"
```

| Parametre | Description | Exemple |
| :--- | :--- | :--- |
| `user` / `passwd` | Compte et mot de passe Oracle principal | `etl_user` / `etl_pass` |
| `base` | Alias TNS de l'instance Oracle | `ORCL` ou `FREEPDB1` |
| `module` / `app` | Identifiant du traitement et de l'application | `IMPORT_ORD` / `ETL_DEMO` |
| `date` | Date/heure logique du traitement (`JJ-MM-AAAA:HH.MM`) | `08-12-2026:14.00` |
| `heure` / `delai` | Heure limite d'execution (`HHMM`) et pas d'attente (s) | `2359` / `1` |
| `trace` | Niveau de verbosite du journal (`0`, `1` ou `2`) | `1` |

## 2. Modele de Donnees Generique des Exemples
Tous les exemples de ce manuel s'appuient sur un schema decisionnel standard de gestion des commandes :
* `REF_REGIONS (REGION_CODE, REGION_NAME, TAX_RATE, DISCOUNT)`
* `REF_CUSTOMERS (CUST_ID, REGION_CODE, SEGMENT, CUST_NAME, CREDIT_MAX)`
* `ORDERS_SRC (ORDER_ID, REGION_CODE, CUST_ID, QTY, UNIT_PRICE, STATUS_CODE)`
* `ORDERS_TGT (ORDER_ID, REGION_CODE, CUST_ID, SEGMENT, NET_AMOUNT, TAX_AMOUNT, GROSS_TOTAL)`

## 3. Exemple 1 : Lecture Haute Performance par Blocs (`ARRAY FETCH`)
```c
DSO_xGen Gen, *pGen = &Gen;
UTI_LECT *lOrd = NULL;
DSO_InitApp(pGen, "/user/passwd/base/module/app/date/source/heure/delai/oramod/trace", argc, argv);
UtiLectCreateFAuto(pGen->MainUname, pGen->MainPassw, pGen->MainInsta,
    &lOrd, pGen, "SELECT ORDER_ID, REGION_CODE, QTY, UNIT_PRICE FROM ORDERS_SRC", "LECT_ORDERS");
while (lOrd->FetchOrRead(lOrd) == OK) {
    void **row = (void **)lOrd->Data[lOrd->Curline];
    /* Traitement de la ligne courante en memoire */
}
UtiLectDelete(lOrd);
DSO_FinApp(pGen);
```

## 4. Exemple 2 : Chargement de Referentiel en Arbre AVL & Jointure O(log n)
```c
UTI_LECT *lReg = NULL;
UtiLectCreateListReq(pGen->MainUname, pGen->MainPassw, pGen->MainInsta,
    &lReg, pGen, "SELECT REGION_CODE, REGION_NAME, TAX_RATE, DISCOUNT FROM REF_REGIONS",
    "AVL_REGIONS", AVL, "REGION_CODE", NULL);

NODE *nd = AVLFindO(lReg->avl, "REGION_CODE", "EU_WEST", NULL);
if (nd && nd->lsdata->first) {
    void **regRow = (void **)nd->lsdata->first->data;
    /* Acces direct aux colonnes TAX_RATE et DISCOUNT */
}
```

## 5. Exemple 3 : Fichier Plat de Reference & Chargement SQL*Loader Integre
Format exemple de fichier plat a longueur fixe (`data/regions_ref.dat`) :
```text
EU_WEST   Europe Ouest                            0.2000 0.0500
EU_NORTH  Europe Nord                             0.2500 0.0300
NA_EAST   Amerique Nord Est                       0.0800 0.0400
APAC_01   Asie Pacifique                          0.1000 0.0200
```
La fonction `UtiSQLLoader()` pilote automatiquement `sqlldr` avec gestion des clauses `WHEN` multiples et collecte des rejets dans `.bad` et `.err`.

## 6. Compilation & Integration sous Linux 64 bits
```bash
gcc -g -fcommon -O2 -Isrc -I$ORACLE_HOME/sdk/include mon_prog.c \
    -Lbuild -lnoyau -L$ORACLE_HOME -lclntsh -lm -Wl,-rpath,'$ORIGIN' -o mon_prog
```
"""

open("docs/02_MANUEL_UTILISATEUR_EXEMPLES.md", "w", encoding="utf-8").write(md)
doc = Document()
doc.add_heading("Manuel Utilisateur & Guide Pratique — Bibliotheque ETL DSO", 0)
for line in md.splitlines():
    if line.startswith("# "): continue
    elif line.startswith("## "): doc.add_heading(line[3:], level=1)
    elif line.startswith("```"): continue
    elif line.strip(): doc.add_paragraph(line)
doc.save("docs/02_MANUEL_UTILISATEUR_EXEMPLES.docx")
print("[OK] Document 2 (.md + .docx) genere.")
