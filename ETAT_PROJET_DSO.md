# ETAT_PROJET_DSO.md — Point de restauration (2026-12-06)

## 1. Objectif & Règles de travail
- Remettre en état de compiler et tester sous Linux (64 bits) la bibliothèque ETL C / Pro*C Oracle de production (2006), nettoyer les références métier, puis publier en open source sur GitHub (et ensuite finaliser l'extension v18 sur les contextes partagés dans une branche dédiée).
- Méthode : tutoiement, réponses courtes et lisibles (tablette Android via xRDP), une petite étape à la fois, sauvegarde Git à chaque palier.

## 2. Environnement validé sur `mint-dev` (MintCloneMX45GM)
- VM Linux Mint 22.3 (x86_64), **4 Go RAM** (3,8 GiB), 34 Go disque libre.
- Outils : `gcc 13.3.0`, `make 4.3`, `gdb 15.1`, `git 2.43.0`, `podman`, VS Code.
- Oracle Instant Client 21.15 : `ORACLE_HOME=/opt/oracle/instantclient_21_15` (`proc`, `sdk/include`, `libclntsh.so`).
- Base de données locale : conteneur Podman **`oracle-free`** (Oracle Database 23ai Free) actif sur le port `1521` (`STATUS: healthy`).
  - Admin SYS : `sys/OracleTest123@//localhost:1521/FREEPDB1`
  - Schéma de test : `dso_test/DsoTest123@//localhost:1521/FREEPDB1`
  - Tables créées dans `dso_test` : `DSOTRT`, `OBJ_TRT`, et `BENCH_DATA` (**50 000 lignes**).

## 3. État du code (`~/Documents/Projet_DSO_Prod`)
- `core_lib/` : archive brute copiée depuis `xscope-MX45GM:/home/maint/core_lib` (encodage ISO-8859-1, conservée intacte).
- `src/` : sources de production converties en UTF-8 (`noyau_comm.c/.h`, `noyau_orac.pc/.h`, `noyau_proc.pc/.h`, `noyau_util.c/.h`).
- `exemples_metier/` : `noytst.pc`, `NoyTst.h`, `moteur.h`, `DefGCE.h`, `DefSPIFI.h`.
- `build/libnoyau.so` : **compilée et liée avec succès** (`ldd -r` : zéro symbole manquant).
- Historique Git (`master`) :
  - `bf440a1` : Palier 1 (`libnoyau.so` compilée et liée sans symbole manquant).
  - `1cb48ea` : Palier 2 (correction `use-after-free` dans `noyau_proc.pc` et `*dj` dans `noyau_util.c`).

## 4. À faire ensuite
1. Écrire, compiler et exécuter `tests/test_dso.pc` contre `build/libnoyau.so` sur `BENCH_DATA` (50 000 lignes).
2. Nettoyer les identifiants métier en dur (ex. `"bergere14"`, `"AGAP_BCK_PP"` dans `src/noyau_comm.c`, chemins Windows `C:\SFRI1_GAP\...` dans `src/noyau_util.h`) et traiter les warnings 64 bits restants (`-Wformat`).
3. Rédiger `README.md` / `LICENSE` propres et publier `master` sur GitHub.
4. Ouvrir une branche `v18-contextes-partages` pour intégrer l'extension de partage de contexte (`DeleteContext` / `LstLect`).
