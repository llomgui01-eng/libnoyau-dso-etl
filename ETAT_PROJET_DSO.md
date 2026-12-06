# ETAT_PROJET_DSO.md — Point de restauration (2026-12-06)

## 1. Objectif & Règles de travail
- Remettre en état de compiler et tester sous Linux (64 bits) la bibliothèque ETL C / Pro*C Oracle de production (2006), nettoyer les références métier, puis publier en open source sur GitHub (puis finaliser l'extension v18 sur les contextes partagés dans une branche dédiée).
- Méthode : tutoiement, réponses courtes et lisibles (tablette Android via xRDP), une petite étape à la fois, sauvegarde Git à chaque palier.

## 2. Environnement validé sur `mint-dev` (MintCloneMX45GM)
- VM Linux Mint 22.3 (x86_64), **4 Go RAM** (3,8 GiB), 34 Go disque libre.
- Outils : `gcc 13.3.0`, `make 4.3`, `gdb 15.1`, `git 2.43.0`, `podman`, VS Code.
- Oracle Instant Client 21.15 : `ORACLE_HOME=/opt/oracle/instantclient_21_15` (`proc`, `sdk/include`, `libclntsh.so`).
- Conteneur Podman **`oracle-free`** (Oracle Database 23ai Free) actif sur le port `1521` (`STATUS: healthy`).
  - Admin SYS : `sys/OracleTest123@//localhost:1521/FREEPDB1`
  - Schéma de test : `dso_test/DsoTest123@//localhost:1521/FREEPDB1` (alias TNS `FREEPDB1` dans `tns/tnsnames.ora`)
  - Tables dans `dso_test` : `DSOTRT`, `OBJ_TRT`, et `BENCH_DATA` (**50 000 lignes**).

## 3. État du code (`~/Documents/Projet_DSO_Prod`)
- `src/` : sources de production UTF-8 (`noyau_comm.c/.h`, `noyau_orac.pc/.h`, `noyau_proc.pc/.h`, `noyau_util.c/.h`).
- `tests/test_dso.c` : programme de test C lié à `build/libnoyau.so`.
- **Test réel validé (`[CODE RETOUR] 0`)** : lecture de **50 000 lignes** depuis `BENCH_DATA` en **0,018 s** (~2,8 millions lignes/s) avec ouverture/fermeture propre (`DSO_InitApp` / `DSO_FinApp`).
- Historique Git (`master`) :
  - `bf440a1` : Palier 1 (`libnoyau.so` compilée et liée sans symbole manquant).
  - `1cb48ea` : Palier 2 (correction `use-after-free` et `*dj`).
  - Palier 3 (ce commit) : correction 64 bits `int nchp;` + double `fclose(pGen->err)` dans `DSO_FinApp`, validation d'exécution à 50 000 lignes.

## 4. Prochaines étapes
1. **Tests étendus ETL** : tester écriture/insertion (`UtiWriteCreateFAuto`), export/lecture fichier CSV (`UtiLectCreateFic`), et suivi `DSOTRT`/`OBJ_TRT`.
2. **Nettoyage Open Source** : supprimer les identifiants métier en dur (ex. `"bergere14"`, `"AGAP_BCK_PP"` dans `src/noyau_comm.c`, chemins Windows `C:\SFRI1_GAP\...` dans `src/noyau_util.h`), ajouter `README.md` et `LICENSE`.
3. **Publication GitHub** sur `master`, puis ouverture de la branche `v18-contextes-partages` pour finaliser le partage de contexte Oracle.
