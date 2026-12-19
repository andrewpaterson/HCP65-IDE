# Reports

Research reports behind the IDE's plans: each is a `.md` file, with the research notes it was written from in the
folder of the same name beside it.

- `Cpp analysis for AI written code.md` (2026-11-29): the literature on C++ code analysis and on the faults and bad
  patterns AI coding introduces, as a reading guide for the HCP65 IDE.  `HCP65IDE/HCP65IDE/AnalysisPlan.txt` is
  planned from it.  Its five sets of notes say how far each work cited was checked.
- `Analysis prototypes/` (2026-12-07): the scripts that measured AnalysisPlan.txt's Step 0b checks over CommonLibraries
  and HCP65-IDE (RepeatedValueSet and StringDispatch, HiddenArgumentMember, HelperBypassed, LongParameterList and
  DataClump), and drew the samples whose precision is in its S6.  Run from the folder holding the checkouts; each
  says how in its first lines.  Text only: the checks proper use the index and the syntax tree.
  `structure.py` and `nearduplicates.py` (2026-12-17) measured its Step 0c checks the same way, over HCP65 too (what a
  read of the HCP65 emulator found that the command didn't); `test_structure.py` tests their rules on small sources.
- `Class explorer measurements/` (2026-12-18): `HCP65IDE/HCP65IDE/ClassExplorerPlan.txt` steps 0b and 0c.
  `rings.py` reads `hcp65index -relations`' links (made over the site's five solutions, `-root` the checkouts'
  folder) and the five repositories' git history, and writes `report.md` (the rings' sizes, and how often each
  measure of importance picks classes changed in the same commits as the centre) and `handcheck.md` (step 0d's sheet
  for the user); its first lines say how to run it.  `test_rings.py` tests its rules on a small graph.  `radial.py`
  (2026-12-19) is the prototype of the explorer's ring layout (the plan's step 3): it draws a class's rings as an SVG.
  `export_rings.py` writes the rings it would draw for five classes as text, CommonLibraries' TestSupportLib's
  `Input/Diagrams/Rings.txt`, which SupportLib's ring layout is tested against.

| Files | Are | From |
|---|---|---|
| `*.md`, `Cpp analysis for AI written code/*.md` | Source | |
| `Analysis prototypes/*.py` | Source | |
| `Class explorer measurements/*.py` | Source | |
| `Class explorer measurements/report.md`, `Class explorer measurements/handcheck.md` | Generated | `rings.py` over `hcp65index -relations` (2026-12-19, the repositories at that day's commits; the overrides and body links since then) |
