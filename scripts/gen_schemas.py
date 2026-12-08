import os, cairosvg
os.makedirs("docs/schemas", exist_ok=True)
S = {}
S["01_architecture_dso_xgen"] = '''<svg xmlns="http://www.w3.org/2000/svg" width="800" height="320">
<rect width="800" height="320" fill="#f8fafc" rx="10"/>
<text x="400" y="32" font-family="Arial" font-size="17" font-weight="bold" fill="#0f172a" text-anchor="middle">1. Architecture Centrale DSO_xGen &amp; Contextes Oracle Pro*C</text>
<rect x="250" y="50" width="300" height="65" fill="#1e3a8a" rx="8"/>
<text x="400" y="78" font-family="Arial" font-size="14" font-weight="bold" fill="#fff" text-anchor="middle">DSO_xGen (Contexte Global)</text>
<text x="400" y="100" font-family="Arial" font-size="11" fill="#dbeafe" text-anchor="middle">Parametres | GENCTX | TbLect[] | Traces</text>
<rect x="40" y="155" width="215" height="125" fill="#fff" stroke="#2563eb" stroke-width="2" rx="8"/>
<text x="147" y="182" font-family="Arial" font-size="13" font-weight="bold" fill="#1e40af" text-anchor="middle">Flux Oracle (Pro*C)</text>
<text x="147" y="210" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">SQL_CONTEXT &amp; SQLDA</text>
<text x="147" y="232" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">ARRAY FETCH / INSERT</text>
<text x="147" y="254" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">Multi-bases &amp; Multi-threads</text>
<rect x="292" y="155" width="215" height="125" fill="#fff" stroke="#059669" stroke-width="2" rx="8"/>
<text x="400" y="182" font-family="Arial" font-size="13" font-weight="bold" fill="#065f46" text-anchor="middle">Flux Fichiers &amp; Memoire</text>
<text x="400" y="210" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">Fixe / Delimite / Offsets</text>
<text x="400" y="232" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">SQL*Loader (.bad/.err)</text>
<text x="400" y="254" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">Debit &gt; 1,6 M lignes/s</text>
<rect x="545" y="155" width="215" height="125" fill="#fff" stroke="#7c3aed" stroke-width="2" rx="8"/>
<text x="652" y="182" font-family="Arial" font-size="13" font-weight="bold" fill="#5b21b6" text-anchor="middle">Moteur ETL &amp; Regles</text>
<text x="652" y="210" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">Arbres AVL multi-cles</text>
<text x="652" y="232" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">Arbres syntaxiques WHEN</text>
<text x="652" y="254" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">Sync &amp; Ruptures multi-niveaux</text>
</svg>'''
S["02_flux_sqlda_utilect"] = '''<svg xmlns="http://www.w3.org/2000/svg" width="800" height="290">
<rect width="800" height="290" fill="#f8fafc" rx="10"/>
<text x="400" y="32" font-family="Arial" font-size="17" font-weight="bold" fill="#0f172a" text-anchor="middle">2. Descripteur Universel UTI_LECT &amp; Buffer Dynamique SQLDA</text>
<rect x="30" y="65" width="185" height="175" fill="#e0f2fe" stroke="#0284c7" stroke-width="2" rx="8"/>
<text x="122" y="95" font-family="Arial" font-size="13" font-weight="bold" fill="#0369a1" text-anchor="middle">Sources Heterogenes</text>
<text x="122" y="130" font-family="Arial" font-size="11" fill="#0f172a" text-anchor="middle">- Curseur Oracle (SELECT)</text>
<text x="122" y="158" font-family="Arial" font-size="11" fill="#0f172a" text-anchor="middle">- Fichier plat (Fixe/CSV)</text>
<text x="122" y="186" font-family="Arial" font-size="11" fill="#0f172a" text-anchor="middle">- Arbre AVL / Memoire</text>
<rect x="275" y="55" width="250" height="195" fill="#fff" stroke="#1e293b" stroke-width="2" rx="8"/>
<text x="400" y="85" font-family="Arial" font-size="14" font-weight="bold" fill="#0f172a" text-anchor="middle">Structure UTI_LECT</text>
<text x="400" y="114" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">select_dp / bind_dp (SQLDA)</text>
<text x="400" y="138" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">Data[Maxbuf][Nchp] (Buffer bloc)</text>
<text x="400" y="162" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">FetchOrRead() (Polymorphe)</text>
<text x="400" y="186" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">Ruptures &amp; cumuls automatiques</text>
<text x="400" y="214" font-family="Arial" font-size="12" fill="#059669" font-weight="bold" text-anchor="middle">Debit &gt; 1,6 M lignes/s</text>
<rect x="585" y="65" width="185" height="175" fill="#dcfce7" stroke="#16a34a" stroke-width="2" rx="8"/>
<text x="677" y="95" font-family="Arial" font-size="13" font-weight="bold" fill="#15803d" text-anchor="middle">Cibles &amp; Sorties</text>
<text x="677" y="130" font-family="Arial" font-size="11" fill="#0f172a" text-anchor="middle">- Tables Oracle</text>
<text x="677" y="158" font-family="Arial" font-size="11" fill="#0f172a" text-anchor="middle">- Fichiers formates</text>
<text x="677" y="186" font-family="Arial" font-size="11" fill="#0f172a" text-anchor="middle">- Index AVL memoire</text>
</svg>'''

S["03_arbre_avl_multicles"] = '''<svg xmlns="http://www.w3.org/2000/svg" width="800" height="290">
<rect width="800" height="290" fill="#f8fafc" rx="10"/>
<text x="400" y="32" font-family="Arial" font-size="17" font-weight="bold" fill="#0f172a" text-anchor="middle">3. Arbre Equilibre Multi-Cles AVLT &amp; Recherche O(log n)</text>
<circle cx="400" cy="90" r="28" fill="#1d4ed8"/>
<text x="400" y="94" font-family="Arial" font-size="12" font-weight="bold" fill="#fff" text-anchor="middle">NODE M</text>
<line x1="375" y1="106" x2="250" y2="155" stroke="#334155" stroke-width="2"/>
<line x1="425" y1="106" x2="550" y2="155" stroke="#334155" stroke-width="2"/>
<circle cx="235" cy="170" r="25" fill="#2563eb"/>
<text x="235" y="174" font-family="Arial" font-size="11" font-weight="bold" fill="#fff" text-anchor="middle">NODE F</text>
<circle cx="565" cy="170" r="25" fill="#2563eb"/>
<text x="565" y="174" font-family="Arial" font-size="11" font-weight="bold" fill="#fff" text-anchor="middle">NODE T</text>
<rect x="130" y="215" width="540" height="52" fill="#eff6ff" stroke="#3b82f6" rx="6"/>
<text x="400" y="237" font-family="Arial" font-size="12" font-weight="bold" fill="#1e3a8a" text-anchor="middle">API : UtiLectCreateListReq(..., AVL, "CLE1", "CLE2", NULL) + AVLFindO()</text>
<text x="400" y="256" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">Rotations LL/RR/LR/RL + Charge utile (lsdata) ou Offsets fichier disque</text>
</svg>'''
S["04_arbre_syntaxique_when"] = '''<svg xmlns="http://www.w3.org/2000/svg" width="800" height="290">
<rect width="800" height="290" fill="#f8fafc" rx="10"/>
<text x="400" y="32" font-family="Arial" font-size="17" font-weight="bold" fill="#0f172a" text-anchor="middle">4. Compilateur de Regles Metier : Arbre Syntaxique WHEN</text>
<rect x="140" y="50" width="520" height="32" fill="#ede9fe" stroke="#7c3aed" rx="6"/>
<text x="400" y="71" font-family="Courier New" font-size="12" font-weight="bold" fill="#4c1d95" text-anchor="middle">STATUS_CODE == "OPEN" &amp;&amp; (QTY &gt;= 5 || SEGMENT == "VIP")</text>
<rect x="355" y="102" width="90" height="32" fill="#6d28d9" rx="6"/>
<text x="400" y="123" font-family="Arial" font-size="12" font-weight="bold" fill="#fff" text-anchor="middle">AND (&amp;&amp;)</text>
<rect x="125" y="165" width="210" height="36" fill="#fff" stroke="#7c3aed" stroke-width="2" rx="6"/>
<text x="230" y="188" font-family="Courier New" font-size="11" font-weight="bold" fill="#1e293b" text-anchor="middle">STATUS_CODE == "OPEN"</text>
<rect x="520" y="165" width="90" height="32" fill="#7c3aed" rx="6"/>
<text x="565" y="186" font-family="Arial" font-size="12" font-weight="bold" fill="#fff" text-anchor="middle">OR (||)</text>
<rect x="420" y="225" width="120" height="32" fill="#fff" stroke="#7c3aed" rx="6"/>
<text x="480" y="246" font-family="Courier New" font-size="11" fill="#1e293b" text-anchor="middle">QTY &gt;= 5</text>
<rect x="595" y="225" width="160" height="32" fill="#fff" stroke="#7c3aed" rx="6"/>
<text x="675" y="246" font-family="Courier New" font-size="11" fill="#1e293b" text-anchor="middle">SEGMENT == "VIP"</text>
</svg>'''

S["05_synchronisation_ruptures"] = '''<svg xmlns="http://www.w3.org/2000/svg" width="800" height="290">
<rect width="800" height="290" fill="#f8fafc" rx="10"/>
<text x="400" y="32" font-family="Arial" font-size="17" font-weight="bold" fill="#0f172a" text-anchor="middle">5. Synchronisation Multi-Sources (UTI_SYNC) &amp; Ruptures</text>
<rect x="35" y="75" width="210" height="65" fill="#dbeafe" stroke="#2563eb" stroke-width="2" rx="8"/>
<text x="140" y="102" font-family="Arial" font-size="12" font-weight="bold" fill="#1e40af" text-anchor="middle">Flux A (Reference / Fichier)</text>
<text x="140" y="122" font-family="Arial" font-size="11" fill="#1e3a8a" text-anchor="middle">Trie sur cle (REGION, CUST_ID)</text>
<rect x="35" y="165" width="210" height="65" fill="#dcfce7" stroke="#16a34a" stroke-width="2" rx="8"/>
<text x="140" y="192" font-family="Arial" font-size="12" font-weight="bold" fill="#15803d" text-anchor="middle">Flux B (Table Oracle Cible)</text>
<text x="140" y="212" font-family="Arial" font-size="11" fill="#14532d" text-anchor="middle">Trie sur cle (REGION, CUST_ID)</text>
<rect x="295" y="75" width="230" height="155" fill="#fff" stroke="#0f172a" stroke-width="2" rx="8"/>
<text x="410" y="102" font-family="Arial" font-size="13" font-weight="bold" fill="#0f172a" text-anchor="middle">Moteur Synchronize()</text>
<text x="410" y="128" font-family="Arial" font-size="11" fill="#059669" text-anchor="middle">Cle A &lt; Cle B -&gt; INSERT</text>
<text x="410" y="152" font-family="Arial" font-size="11" fill="#2563eb" text-anchor="middle">Cle A == Cle B -&gt; UPDATE</text>
<text x="410" y="176" font-family="Arial" font-size="11" fill="#dc2626" text-anchor="middle">Cle A &gt; Cle B -&gt; DELETE</text>
<text x="410" y="205" font-family="Arial" font-size="11" fill="#475569" text-anchor="middle">+ Callbacks Ruptures (Debut/Fin)</text>
<rect x="570" y="85" width="195" height="135" fill="#f1f5f9" stroke="#64748b" stroke-width="2" rx="8"/>
<text x="667" y="114" font-family="Arial" font-size="12" font-weight="bold" fill="#0f172a" text-anchor="middle">Cumuls &amp; Audit</text>
<text x="667" y="142" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">- Sous-totaux par niveau</text>
<text x="667" y="166" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">- Journal DSOTRT / OBJ_TRT</text>
<text x="667" y="190" font-family="Arial" font-size="11" fill="#334155" text-anchor="middle">- Rejets .bad / .err</text>
</svg>'''

for k, v in S.items():
    open(f"docs/schemas/{k}.svg", "w", encoding="utf-8").write(v)
    cairosvg.svg2png(bytestring=v.encode("utf-8"), write_to=f"docs/schemas/{k}.png", scale=2.0)
print("[SUCCES] 5 schemas SVG et PNG generes dans docs/schemas/")
