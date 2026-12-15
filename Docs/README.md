# SERDA — LaTeX manuscript

An editable, single-column academic draft typeset from `Word SERDA (1)(1).docx`, with the visual style of the supplied Emerging Science Journal paper. No publication metadata has been inferred.

## Upload to Overleaf

1. Download `SERDA-Overleaf-Title.zip` without extracting it.
2. Open Overleaf, select **New Project → Upload Project**, and upload the ZIP.
3. Open project settings (Menu or Settings), set the compiler to **XeLaTeX**, and set the main document to `main.tex`.
4. Click **Recompile**. Recompile again if longtable column widths need a second pass.

The ZIP has `main.tex` directly at its root. All dependencies are standard TeX Live packages; no external scripts, local paths, shell escape, or separate font uploads are required. The preamble selects Times New Roman if available, otherwise TeX Gyre Termes or Liberation Serif. Mathematics uses TeX Gyre Termes Math or Latin Modern Math. Font availability may affect line breaks and pagination on Overleaf.

## Project files

- `main.tex` — root document; imports all four original manuscript sections.
- `preamble.tex` — page geometry, fonts, headings, captions, running header/footer, and reusable `\optimal{value}` notation.
- `sections/` — Introduction, Method Details, Results and Discussion, Conclusion, in original order.
- `tables/table-01.tex` to `tables/table-24.tex` — native editable LaTeX tables. Five long tables repeat their column headings on subsequent pages.
- `figures/` — original two embedded PNG assets, unchanged.
- `algorithms/serda-pseudocode.txt` — original pseudocode, read with `\VerbatimInput` so whitespace and operators are preserved.
- `conversion-report.md` — verification results and source issues (not included in the manuscript).

To edit the prose or equations, open the corresponding section file. To edit numeric values or tables, open the corresponding table file. To change the layout, edit `preamble.tex`. To replace a figure, upload an image and update the relative path in the appropriate section. The source has no bibliography section, so none has been fabricated.

The supplied project was compiled successfully using local XeLaTeX (TeX Live 2025/dev); Overleaf's online environment was not accessed directly.

## Edit the title and authors

Open `main.tex` and replace `[Paper Title]` and `[Author Name(s)]` in `\PaperTitle` and `\PaperAuthors`. These are editable placeholders, not inferred manuscript metadata. The title and author block is centered; no abstract, keywords, affiliation, article history or journal masthead is added. All original section, table, figure and pseudocode files remain unchanged.
