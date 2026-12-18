# ETAT_PROJET_DSO.md — Point de restauration (2026-12-06 soir)

## 1. Objectif & Règles de travail
- Remettre en état de compiler, éprouver et publier en open source (GitHub) la suite logicielle ETL de l'auteur :
  1. **Bibliothèque cœur C / Pro*C (`libnoyau.so`)** : socle stable de production (2006) sur `master`, puis finalisation de l'extension **contextes partagés (`v18`)** sur une branche dédiée.
  2. **Suites à venir** : bibliothèques **OCI / C++**, puis **librairie d'opérateurs mathématiques C++** utilisables en formules.
- Méthode : tutoiement, réponses courtes et très lisibles (tablette Android via xRDP), une petite étape à la fois, sauvegarde Git à chaque palier.

## 2. Environnement validé sur `mint-dev` (MintCloneMX45GM)
- VM Linux Mint 22.3 (x86_64), **4 Go RAM** (`4048 Mo`), 34 Go disque libre.
- Outils : `gcc 13.3.0`, `make 4.3`, `gdb 15.1`, `git 2.43.0`, `podman`, VS Code.
- Oracle Instant Client 21.15 : `ORACLE_HOME=/opt/oracle/instantclient_21_15` (`proc`, `sdk/include`, `libclntsh.so`).
- Conteneur Podman **`oracle-free`** (Oracle Database 23ai Free) sur le port `1521` (si arrêté au redémarrage de la VM, relancer avec : `podman start oracle-free`).
  - Admin SYS : `sys/OracleTest123@//localhost:1521/FREEPDB1`
  - Schéma de test : `dso_test/DsoTest123@//localhost:1521/FREEPDB1` (alias TNS `FREEPDB1` dans `~/Documents/Projet_DSO_Prod/tns/tnsnames.ora`).
  - Tables actuelles dans `dso_test` : `DSOTRT`, `OBJ_TRT`, `BENCH_DATA` (**50 000 lignes**).

## 3. État du code (`~/Documents/Projet_DSO_Prod`)
- `core_lib/` : archive brute copiée depuis `xscope-MX45GM:/home/maint/core_lib` (encodage ISO-8859-1, intacte).
- `src/` : sources de production UTF-8 (`noyau_comm.c/.h`, `noyau_orac.pc/.h`, `noyau_proc.pc/.h`, `noyau_util.c/.h`).
- `exemples_metier/` : `noytst.pc`, `NoyTst.h`, `moteur.h`, `DefGest.h`, `DefSAMPLE.h`.
- `tests/test_dso.c` : benchmark validé (`[CODE RETOUR] 0`, lecture de **50 000 lignes** en **0,018 s**, ~2,8 millions lignes/s).
- Historique Git (`master`) :
  - `bf440a1` : Palier 1 (`libnoyau.so` compilée et liée sans symbole manquant).
  - `1cb48ea` : Palier 2 (correction `use-after-free` et `*dj`).
  - `357932a` : Palier 3 (correction 64 bits `int nchp;` + double `fclose`, validation 50 000 lignes).

## 4. Programme prévu pour la prochaine séance
1. **Nettoyage Open Source (`src/`)** : supprimer les reliquats métier en dur (`"bergere14"`, `"AGAP_BCK_PP"` dans `noyau_comm.c`, chemins `C:\SFRI1_GAP\...` dans `noyau_util.h`), ajouter `README.md` et `LICENSE`.
2. **Banc d'essai ETL complet** : inspecter `exemples_metier/noytst.pc` et `moteur.h` pour créer un jeu de données fictives avec **règles de gestion**, **ruptures**, **tables de référentiel en arbres AVL** et **écritures par blocs**.
3. **Branche `v18-contextes-partages`** : créer une branche Git dédiée (sans casser `master`) pour intégrer et valider la mutualisation de contexte Oracle (`DeleteContext` / `LstLect`).
4. **Étapes ultérieures** : bibliothèques **OCI / C++** et **moteur d'opérateurs mathématiques C++**.

## 5. Mise à jour du 2026-12-09 (Palier 4 validé + Palier 5 en cours)
- **Palier 4 commité (`2cdb158` sur `master`)** :
  - Nettoyage Open Source de `src/` (`bergere14`, `AGAP_BCK_PP`, chemins `VC98` / `SFRI1_GAP` supprimés).
  - Fix 64 bits `sprintf` chevauchants dans `src/noyau_util.c` (6 occurrences) et `UtiLectSortFic` (`fopen` `"wb"` + suppression double `fclose`).
  - **SQL*Loader intégré (`tests/test_loader.c`)** : validé (`Code retour : 0`, 19 500 lignes filtrées `WHEN ((#8) = 'OPEN')` et insérées en `0,1079 s`).
  - **Tri/Indexation AVL sur fichier (`tests/test_sort_index.c`)** : validé (`Code retour : 0`, 20 000 lignes triées multi-critères en `0,6320 s`).
- **Palier 5 en cours (`tests/test_composite_etl.c`)** :
  - Tables `REF_PRODUCTS` (8 produits) et `SALES_CONSOLIDATED` (14 000 clés pré-chargées pour `UPDATE`) créées dans `dso_test`.
  - Fichier `data/sales_movements.dat` généré (**80 020 mouvements** : 28 000 clés valides + anomalies métier pour split vers `data/sales_rejects.dat`).
  - **Prochaine commande au retour** : `cat COMP_ETL.err` pour finaliser l'exécution de `test_composite_etl`.
