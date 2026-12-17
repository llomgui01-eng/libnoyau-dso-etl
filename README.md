# libnoyau — Moteur ETL Haute Performance C / Pro*C pour Oracle

Bibliotheque partagee (`libnoyau.so`) pour le traitement batch massif hybride (fichiers plats + Oracle SQLDA vectoriel) sans SQL embarque specifique par traitement.

## Benchmarks (Linux x86_64 + Oracle 23ai Free)
- `test_dso` (SQLDA Array Fetch/Bind 50k lignes) : **0,0161 s** (**3,10 M lignes/s**)
- `test_composite_etl` (3 AVL + split + synchro 4D 80k mvt) : **0,1327 s** (**602 919 mvt/s**)
- `test_ruptures_multiniveaux` (cascade 3 niveaux) : **0,0932 s** (**858 000 mvt/s**)
- `test_shared_context` (partage contexte `/oramod=SHARE`) : **0,0072 s** (1 session OCI)

## Documentation & Licence
Guides complets dans `docs/` (`Manuel_Reference_Noyau_DSO.docx` et `Guide_Architecture_Exemples_Metier_DSO.docx`). Licence **MIT** (`LICENSE`).

## Architecture portable & genèse multi-SGBD
Conçu initialement sur **Sybase** puis porté sur **Oracle (Pro*C et OCI)**, le noyau isole strictement l'accès aux données derrière la pseudo-structure générique `UTI_LECT`. Toute la logique métier (indexation mémoire AVL, moteur d'expressions `SyntaxAnalyze`, synchronisation $N$-sources `UTI_SYNC`, ruptures hiérarchiques `UtiLectInitRupt2`) est écrite en **C pur** et peut être adaptée à d'autres moteurs relationnels (PostgreSQL, SQLite, ODBC).

## Philosophie de transmission & Absence de maintenance
Ce logiciel est **offert gratuitement et sans limitation d'usage** (licence **MIT**, tel quel / *AS IS*) dans un esprit de partage et de transmission de savoir-faire technique. En raison de mon âge et de ma santé, **je n'assurerai ni support technique ni maintenance corrective ou évolutive** : le code et la documentation intégrale (`docs/Manuel_Reference_Noyau_DSO.docx`, 2 822 paragraphes) sont mis à disposition de la communauté pour être étudiés, adaptés et repris librement.

## Contribution volontaire (« À votre bon cœur, messieurs dames »)
Aucune contrepartie n'est demandée pour utiliser ou modifier ce projet. Toutefois, si ce travail vous est utile et que vous souhaitez soutenir la pérennisation de mes développements et expérimentations logicielles, vous pouvez contribuer librement au financement d'une mini-station **Ryzen (~400 €)** dédiée à mes projets.
