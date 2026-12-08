# DSO ETL Core (`libnoyau.so`) — Moteur ETL Haute Performance en C / Pro*C

Bibliotheque ETL native (C / Oracle Pro*C) concue pour le traitement de donnees a tres haut debit (**> 1,6 million de lignes/s** en 64 bits sous Linux).

## Fonctionnalites principales
* **Curseurs universels (`UTI_LECT`) & `SQLDA` dynamique** : lecture par blocs (`ARRAY FETCH`), fichiers plats (longueur fixe, delimites, indexation par offsets disque).
* **Arbres equilibres multi-cles (`AVLT`)** : chargement de referentiels en memoire et recherche logarithmique `O(log n)` (`AVLFindO`).
* **Compilateur de regles metier (`WHEN`)** : filtrage syntaxique precompile (`RGFilterLINE` / `RGFilterFILE`).
* **Synchronisation & Ruptures (`UTI_SYNC`)** : comparaison multi-sources (`INSERT` / `UPDATE` / `DELETE`) et ruptures hierarchiques avec cumuls.
* **Pilotage SQL*Loader integre** : generation dynamique de fichiers de controle et gestion des rejets (`.bad` / `.err`).

## Demarrage rapide
```bash
make
make test
```

## Documentation
* [01 - Architecture & Conception Detaillee](docs/01_ARCHITECTURE_CONCEPTION_DSO.md) (et `.docx`)
* [02 - Manuel Utilisateur & Exemples](docs/02_MANUEL_UTILISATEUR_EXEMPLES.md) (et `.docx`)

## Licence & Soutien
Code source publie sous licence **Apache 2.0**. Si cette bibliotheque vous est utile, vous pouvez soutenir son auteur independant via GitHub Sponsors.
