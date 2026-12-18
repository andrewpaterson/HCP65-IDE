# Resources

What the IDE loads at run time from its folder's `Resources`: the fonts its window draws with, Inter for the
interface (its italic for a page's preview) and JetBrains Mono for code.  The website serves the same files, so its
text and its diagrams' labels are measured with the fonts the IDE draws with (CommonLibraries' `DiagramPlan.txt` A).

| Files | Are | From |
|---|---|---|
| `InterVariable.ttf` | Third-party | Inter 4.001 (variable), by Rasmus Andersson, rsms.me/inter, under the SIL Open Font License 1.1. |
| `InterVariable-Italic.ttf` | Third-party | Inter 4.001 (variable) Italic, the same release as `InterVariable.ttf`. |
| `JetBrainsMonoNL-Regular.ttf` | Third-party | JetBrains Mono NL 2.304, by JetBrains, jetbrains.com/lp/mono, under the SIL Open Font License 1.1. |
| `JetBrainsMonoNL-Bold.ttf`, `JetBrainsMonoNL-Italic.ttf`, `JetBrainsMonoNL-BoldItalic.ttf` | Third-party | JetBrains Mono NL 2.304, the same release as `JetBrainsMonoNL-Regular.ttf` (copied from TestSupportLib's `Input/Fonts`); the website's code and class diagrams use them. |
| `Inter-OFL.txt`, `JetBrainsMono-OFL.txt` | Third-party | The SIL Open Font License 1.1 the fonts are under: its text as in `HCP65/Fonts/Terminus-OFL.txt`, after each font's copyright line from its name table. |
