# libnoyau — Moteur ETL Haute Performance C / Pro*C pour Oracle

Bibliotheque partagee (`libnoyau.so`) pour le traitement batch massif hybride (fichiers plats + Oracle SQLDA vectoriel) sans SQL embarque specifique par traitement.

## Benchmarks (Linux x86_64 + Oracle 23ai Free)
- `test_dso` (SQLDA Array Fetch/Bind 50k lignes) : **0,0161 s** (**3,10 M lignes/s**)
- `test_composite_etl` (3 AVL + split + synchro 4D 80k mvt) : **0,1327 s** (**602 919 mvt/s**)
- `test_ruptures_multiniveaux` (cascade 3 niveaux) : **0,0932 s** (**858 000 mvt/s**)
- `test_shared_context` (partage contexte `/oramod=SHARE`) : **0,0072 s** (1 session OCI)

## Documentation & Licence
Guides complets dans `docs/` (`Manuel_Reference_Noyau_DSO.docx` et `Guide_Architecture_Exemples_Metier_DSO.docx`). Licence **MIT** (`LICENSE`).
