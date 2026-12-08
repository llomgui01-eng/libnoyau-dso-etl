from docx import Document
from docx.shared import Inches, Pt, RGBColor

def build_doc1():
    md = """# Architecture & Conception Detaillee — Bibliotheque ETL DSO (`libnoyau.so`)

## 1. Presentation Generale & Objectifs
La bibliotheque **DSO (`libnoyau.so`)** est un moteur ETL natif en C / Pro*C concu pour les traitements batch et temps reel a tres haut debit (> 1,6 million de lignes/s) entre bases Oracle (`SQL_CONTEXT` / `SQLDA`), fichiers plats (longueur fixe, delimites, indexation par offsets) et structures memoire equilibrees (**Arbres AVL**).

![Architecture DSO_xGen](schemas/01_architecture_dso_xgen.svg)

## 2. Contexte Global (`DSO_xGen`) & Multi-Threading Pro*C
* `DSO_InitApp()` : initialise les parametres de ligne de commande (`/user=.../passwd=.../base=...`), alloue le contexte Oracle principal (`GENCTX`), ouvre le journal d'execution et controle les fenetres horaires.
* Isolation des connexions : chaque descripteur `UTI_LECT` peut executer ses requetes sur la connexion principale ou sur une instance Oracle distante distincte.

## 3. Descripteur Universel `UTI_LECT` & Buffer Dynamique `SQLDA`
La structure `UTI_LECT` unifie l'acces aux donnees quelle que soit leur origine (curseur Oracle `SELECT`, fichier plat fixe ou delimite, liste chainee ou arbre `AVLT` en memoire).
* **Lecture par blocs (`ARRAY FETCH`)** : remplit un tampon memoire `Data[Maxbuf][Nchp]` en une seule passe reseau.
* **Polymorphisme** : la methode `FetchOrRead()` avance ligne a ligne dans le tampon et recharge automatiquement le bloc suivant.

![Flux SQLDA et UTI_LECT](schemas/02_flux_sqlda_utilect.svg)

## 4. Arbres Equilibres Multi-Cles (`AVLT`) & Indexation Fichier
* `UtiLectCreateListReq(..., AVL, "CLE1", "CLE2", NULL)` charge un referentiel Oracle ou un fichier en arbre AVL equilibre (rotations LL, RR, LR, RL).
* `AVLFindO()` effectue des recherches multicriteres en complexite logarithmique **O(log n)**.
* **Mode Offset Disque** : permet d'indexer en RAM uniquement les cles et positions `ftell()` d'un fichier volumineux pour un acces direct par `fseek()`.

![Arbre AVL Multi-Cles](schemas/03_arbre_avl_multicles.svg)

## 5. Compilateur de Regles Metier (`WHEN` / `RGFilterLINE`)
Les expressions de filtrage et de routage (`STATUS_CODE == "OPEN" && (QTY >= 5 || SEGMENT == "VIP")`) sont compilees une seule fois en arbre syntaxique binaire (`When`) au demarrage, puis evaluees en memoire sans re-analyse textuelle.

![Arbre Syntaxique WHEN](schemas/04_arbre_syntaxique_when.svg)

## 6. Synchronisation Multi-Sources (`UTI_SYNC`) & Ruptures
* `SyncCreateByName()` / `Synchronize()` : compare simultanement deux flux tries (ex. fichier de reference et table cible Oracle) et declenche automatiquement les actions `INSERT`, `UPDATE` ou `DELETE`.
* `UtiLectInitRupt2()` : detecte les ruptures hierarchiques sur N niveaux de cles et calcule automatiquement les sous-totaux (`TOT00...`).

![Synchronisation et Ruptures](schemas/05_synchronisation_ruptures.svg)
"""
    open("docs/01_ARCHITECTURE_CONCEPTION_DSO.md", "w", encoding="utf-8").write(md)
    doc = Document()
    doc.add_heading("Architecture & Conception Detaillee — Bibliotheque ETL DSO", 0)
    imgs = [
        "docs/schemas/01_architecture_dso_xgen.png",
        "docs/schemas/02_flux_sqlda_utilect.png",
        "docs/schemas/03_arbre_avl_multicles.png",
        "docs/schemas/04_arbre_syntaxique_when.png",
        "docs/schemas/05_synchronisation_ruptures.png",
    ]
    idx = 0
    for line in md.splitlines():
        if line.startswith("# "): continue
        elif line.startswith("## "): doc.add_heading(line[3:], level=1)
        elif line.startswith("![") and idx < len(imgs):
            doc.add_picture(imgs[idx], width=Inches(6.2))
            idx += 1
        elif line.strip(): doc.add_paragraph(line)
    doc.save("docs/01_ARCHITECTURE_CONCEPTION_DSO.docx")
    print("[OK] Document 1 (.md + .docx) genere.")

build_doc1()
