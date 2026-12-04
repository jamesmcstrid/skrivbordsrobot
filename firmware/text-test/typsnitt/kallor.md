# Typsnittens källor och licenser

Alla tre typsnitten har licensen SIL Open Font License 1.1 (OFL). Den tillåter att typsnittet används, ändras och byggs in i program, också program som säljs. Kraven är att licenstexten följer med och att typsnittet inte säljs för sig. Ingen av de tre licenserna har något reserverat namn (Reserved Font Name), så tabellen i `src/typsnitt.cpp` får heta efter typsnittet trots att den är omgjord.

Licenstexten ligger bredvid varje fil. När ett typsnitt byggs in i `firmware/lo` ska dess licenstext följa med i samma mapp.

Hämtade 2026-12-04 från Googles typsnittsarkiv på GitHub, `github.com/google/fonts`, grenen `main`. Filerna är oförändrade, bara omdöpta till kebab-case.

| Fil | Typsnitt | Hämtad från | Licens | sha256, början |
|---|---|---|---|---|
| `inter.ttf` | Inter, variabel (vikt och optisk storlek). Copyright 2020 The Inter Project Authors | `ofl/inter/Inter[opsz,wght].ttf` | `inter-ofl.txt` | `29160a80ff49ddca` |
| `nunito.ttf` | Nunito, variabel (vikt). Copyright 2014 The Nunito Project Authors | `ofl/nunito/Nunito[wght].ttf` | `nunito-ofl.txt` | `bb55a5ca5c204233` |
| `atkinson-hyperlegible-next.ttf` | Atkinson Hyperlegible Next, variabel (vikt). Copyright 2020-2024 The Atkinson Hyperlegible Next Project Authors | `ofl/atkinsonhyperlegiblenext/AtkinsonHyperlegibleNext[wght].ttf` | `atkinson-hyperlegible-next-ofl.txt` | `5a455d1cfa099b60` |

Projektsidor: Inter `github.com/rsms/inter`, Nunito `github.com/googlefonts/nunito`, Atkinson Hyperlegible Next `github.com/googlefonts/atkinson-hyperlegible-next`.

## Så görs tabellen

`skapa-typsnitt.py` ritar varje tecken med FreeType i fyra gånger storleken och skalar ner, så att varje bildpunkt får sin täckning. Täckningen sparas med fyra bitar (16 nivåer). Skriptet skriver `src/typsnitt.cpp`. Vikt, storlekar och tecken står överst i skriptet.

Skriptet behöver Python 3 med Pillow, byggt med FreeType och raqm (raqm ger kerningen). Pillow från pip har FreeType. raqm kan saknas, till exempel på Windows, och då säger skriptet till.

```
python3 skapa-typsnitt.py              # alla tre
python3 skapa-typsnitt.py inter        # bara Inter, som i firmware/lo när valet är gjort
```

På maskinen där testet skrevs finns Pillow i `/root/.local/share/uv/tools/cad/bin/python`.
