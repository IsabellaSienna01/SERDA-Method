# SERDA manuscript — conversion and verification report

## 1. Source and scope

- Content source: `Word SERDA (1)(1).docx`.
- Visual reference only: `Bilqis SAM 2026 (1)(1).pdf` (17 pages, A4, Times New Roman body approximately 9.96 pt; dark navy section headings and numbered captions).
- Output: 22-page, single-column, A4 LaTeX manuscript and a standalone source project.
- No SAM text, authors, DOI, journal issue information, or research data were transferred.

The DOCX package was inspected directly, including its document XML, run properties, table grid, 90 native OMML math objects, and two original embedded PNGs. The package contains no separate headers, footers, footnotes, endnotes, Word chart parts, text boxes, hyperlink elements, merged cells, or tracked insertion/deletion elements. The repository URL is present as literal manuscript text.

## 2. Content verification

| Component | Original DOCX | Converted LaTeX | Result |
|---|---:|---:|---|
| Main sections | 4 | 4 | Pass |
| Body paragraphs / paragraph records (including captions, equation-only blocks, drawing anchors, and pseudocode) | 195 | 195 represented | Pass — mapped to appropriate LaTeX environments |
| Ordinary nonempty prose / subheading paragraph records, excluding captions, section headings, separate formulas and notation legend | 102 | 102 | Pass — text comparison, ignoring whitespace and markup |
| Tables | 24 | 24 | Pass |
| Table rows, including original header rows | 503 | 503 | Pass — excludes repeated continuation headers |
| Table cells, including empty cells | 3,709 | 3,709 | Pass — each cell checked against the source |
| Native OMML math objects | 90 | 90 | Pass — ordered token comparison |
| Additional equations typed as formatted Word text (AP, Dv, IP) | 3 | 3 | Pass — native LaTeX math, original tags |
| Total math objects and separate typed formulas | 93 | 93 | Pass — source object count, not an equation-number count |
| Figures | 2 | 2 | Pass — original PNG bytes identical |
| Table and figure captions | 26 | 26 | Pass — caption text and numbering |
| Pseudocode blocks | 1 | 1 | Pass — exact extracted text and indentation, plus terminal file newline |
| Formal citation entries / reference list | 0 / absent | 0 / absent | Not applicable; no references added |

Verification methods: paragraph-level comparison of source text and the generated LaTeX, independent cell-by-cell comparison of the actual table files, independent flattening of OMML mathematical tokens compared with the converted math (including delimiters and n-ary symbols; the check is not a formal equivalence proof), direct byte comparisons of the images, and direct pseudocode string comparison. All 90 native math-object token comparisons matched; 102 ordinary text paragraph comparisons and 3,709 cell comparisons returned zero mismatches. Equation numbering and scripts were retained from the Word objects, including equations typed with formatted subscripts. Caption numbers and text were checked separately. The 195 body paragraph records are represented as 102 ordinary prose/subheading records, 56 equation-only OMML records, 3 typed formula records, 4 section headings, 24 table captions, 2 figure captions, 2 image records, 1 pseudocode record, and 1 notation-legend record. Visual whitespace changes do not count as manuscript content differences.

## 3. Authorized notation change — Table 17

The 69 dataset rows and 11 columns were preserved, including the eight compared-method columns and the separate Optimal Solution column. Exact numeric equality was checked using the original values (no rounding or alteration). All optimal method results are marked with a regular-weight asterisk immediately following the original value. The Optimal Solution reference column is regular and unmarked. The original legend `Bold values equal the optimal solution.` is replaced only with `* Optimal Solution`.

| Method | Starred cells |
|---|---:|
| SERDA | 57 |
| VAM | 36 |
| SAM | 48 |
| CSM | 45 |
| RBSM | 45 |
| IHW | 40 |
| THP | 29 |
| FVAM | 28 |
| Total | 328 |

These counts match both the original bold flags in Table 17 and the reported frequencies in Table 18. Table 23 retains its separate, meaningful bold convention for row maxima; no stars were added to percentage or iteration tables.

## 4. Layout and permitted formatting adjustments

- A4 page size; left/right margins of approximately 59.5/55.5 PDF points based on reference page geometry; body begins at approximately 60 points from the top.
- 10 pt Times-style text, 12 pt navy section headings, justified text, paragraph indent, one column, numbered captions, horizontal table rules, right-aligned page footer in `Page | n` format.
- Section label punctuation changed from `1.` to `1-`, etc., as authorized. Original section title text remains unchanged.
- Display equations use native editable mathematics, left alignment and right-aligned tags where the source provides numbers. Table widths, type sizes, line wrapping and page breaks are adjusted to fit the paper format.
- The local environment does not have usable Times New Roman or TeX Gyre Termes OpenType fonts under those family names. Local compilation used Liberation Serif and Latin Modern Math. Overleaf can select TeX Gyre Termes and its math font if available. This is a visual approximation, not an identical reproduction of the journal's proprietary template.
- A neutral running header `SERDA Method | Manuscript draft` and page numbers beginning at 1 are formatting metadata. The source does not provide a paper title, authors, affiliations, abstract, keywords, article history, DOI, publication metadata, declarations, or references; these are intentionally absent rather than invented. No publication is implied.
- The flowchart is the original 448 × 1770 PNG. Its inherent width and detail limit small-text legibility; no redraw or enhancement has been applied. The chart is the original 2005 × 1120 PNG.
- The reference's journal masthead and first-page publication block cannot be reproduced without adding metadata that is absent from the original.

## 5. Potential issues in the original (intentionally unchanged)

These are illustrative source inconsistencies, not corrections or an exhaustive scientific review:

- Introduction refers to the comparison as Table 2, although the comparison table is labeled Table 1.
- Iteration 1 row-average equations label the fourth calculation as `AVG` with subscript `S1` again; this was not changed to `S4`.
- In Iteration 1, the third column penalty calculation states `0.50` while Table 5 lists `0.05`; both original values remain.
- The total transportation cost equation is cited as Equation 1 in the narrative, but its displayed Word math object does not contain a visible number. No number has been added to it. Equation tags 2–13 that exist in the source remain.
- Original step numbering, spellings (such as `Penalti`), decimal separators, and differences between expressions and narrative were retained.

## 6. Compilation and visual review

- Local compiler: XeLaTeX, TeX Live 2025/dev (Debian).
- Final compilation: two successive successful passes using `-interaction=nonstopmode -halt-on-error`.
- Final log: no reported overfull boxes, missing-character warnings, unresolved references, or package warnings.
- Rendered 22-page PDF checked using page thumbnails for every page and selected larger views of equations and wide comparison tables. No obvious overlap or clipping was observed. This is not a full manual character-by-character visual proof of every printed glyph.
- All source files use relative paths. The project has no external script dependencies at compile time.
- Overleaf's online service was not directly tested; its font selection and TeX Live version may produce slightly different page breaks.

## 7. Conclusion

The automated content checks found no unauthorized textual, numeric, or equation-token differences in the components checked. All four sections, 24 tables, two figures, original pseudocode, and identified equations are included. The authorized star notation and formatting adjustments are documented above. Although the structural and token-level comparisons were successful, this report does not claim a separate exhaustive manual visual proof of every equation or glyph, nor official journal-template certification.

## Follow-up revision: title and author block

At the user’s request, editable title and author placeholders have been added to main.tex, with no other front matter. All section, table, figure and algorithm files remain byte-identical to the previous conversion. The original conversion report above describes the initial version.
