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

| Files | Are | From |
|---|---|---|
| `**/*.md` | Source | |
| `Analysis prototypes/*.py` | Source | |
