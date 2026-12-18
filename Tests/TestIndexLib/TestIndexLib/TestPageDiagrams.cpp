#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "IndexLib/PageDiagrams.h"
#include "TestLib/Assert.h"


#define TEST_PAGE_DIAGRAMS_FOLDER	"Output" _FS_ "Diagrams"
#define TEST_PAGE_DIAGRAMS_FONTS	".." _FS_ ".." _FS_ ".." _FS_ "HCP65IDE" _FS_ "HCP65IDE" _FS_ "Resources"


//A page with a flowchart that has an accessible title, the same flowchart again, one under a heading and a block
//that isn't a flowchart.
static const char*	gszTestDiagramsPage =
	"# Stages\n"
	"\n"
	"```mermaid\n"
	"flowchart LR\n"
	"    a[\"One<br>two\"] --> b\n"
	"\taccTitle:  A test\n"
	"```\n"
	"\n"
	"```mermaid\n"
	"flowchart  LR\n"
	"a[\"One<br>two\"]   -->  b\n"
	"accTitle: A test\n"
	"```\n"
	"\n"
	"## Chain\n"
	"\n"
	"- In a list:\n"
	"\n"
	"    ```mermaid\n"
	"    graph TD\n"
	"        x --> y --> z\n"
	"    ```\n"
	"\n"
	"```mermaid\n"
	"sequenceDiagram\n"
	"    a->>b: hello\n"
	"```\n";


//////////////////////////////////////////////////////////////////////////
//
// A diagram's name is the website's: the same FNV-1a hash of the same
// text with its blanks made single spaces (tools/diagrams.py computes
// diagram-34ed8d93cb31212c for this one), whatever the blanks were.
//
//////////////////////////////////////////////////////////////////////////
void TestPageDiagramsName(void)
{
	CArrayChars	aszLines;
	CChars		szName;

	aszLines.Init();
	aszLines.Add("flowchart LR");
	aszLines.Add("    a[\"One<br>two\"] --> b");
	aszLines.Add("\taccTitle:  A  test");
	szName.Init();
	CPageDiagrams::GetName(&aszLines, &szName);
	AssertString("diagram-34ed8d93cb31212c", szName.Text());
	aszLines.Kill();

	aszLines.Init();
	aszLines.Add("");
	aszLines.Add("flowchart \t LR   ");
	aszLines.Add("a[\"One<br>two\"]  -->   b  accTitle: A");
	aszLines.Add("test");
	szName.Clear();
	CPageDiagrams::GetName(&aszLines, &szName);
	AssertString("diagram-34ed8d93cb31212c", szName.Text());
	aszLines.Kill();

	aszLines.Init();
	szName.Clear();
	CPageDiagrams::GetName(&aszLines, &szName);
	AssertString("diagram-cbf29ce484222325", szName.Text());
	aszLines.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The accessible title is read, and printed.
//
//////////////////////////////////////////////////////////////////////////
void TestPageDiagramsTitle(void)
{
	CMermaidFlowchart	cFlowchart;
	CChars				szPrinted;

	cFlowchart.Init();
	AssertTrue(cFlowchart.Read("flowchart LR\n  accTitle:   The stages  \n  a --> b\n"));
	AssertString("The stages", cFlowchart.GetTitle());
	AssertSize(2, cFlowchart.NumNodes());
	szPrinted.Init();
	cFlowchart.Print(&szPrinted);
	AssertString("flowchart LR\n  accTitle: The stages\n  a \"a\"\n  b \"b\"\n  a --> b\n", szPrinted.Text());
	szPrinted.Kill();
	AssertTrue(cFlowchart.Read("flowchart LR\n  a --> b\n"));
	AssertString("", cFlowchart.GetTitle());
	AssertFalse(cFlowchart.Read("accTitle: before the header\nflowchart LR\n  a --> b\n"));
	cFlowchart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A page's flowcharts drawn: the two blocks that differ only in blanks
// are one diagram, the list's is drawn, the sequence diagram is an error
// at its fence's line.  The SVGs have their titles (accTitle:, else the
// heading above) and the labels' lines.  Drawn again nothing is written;
// a diagram no page drew is removed, other files kept.
//
//////////////////////////////////////////////////////////////////////////
void TestPageDiagramsDraw(void)
{
	CPageDiagrams	cDiagrams;
	CFileUtil		cFileUtil;
	CChars			szErrors;
	CArrayChars		aszFiles;
	CTextFile		cFile;
	CChars			szFile;
	size			i;
	size			uiTitled;
	size			uiChain;

	cFileUtil.RemoveDir(TEST_PAGE_DIAGRAMS_FOLDER);
	AssertTrue(cDiagrams.Init(TEST_PAGE_DIAGRAMS_FOLDER, TEST_PAGE_DIAGRAMS_FONTS));
	szErrors.Init();
	cDiagrams.DrawPage("docs/page.md", gszTestDiagramsPage, &szErrors);
	AssertString("docs/page.md:24:1: error: a mermaid block the site can't draw: only a flowchart of nodes and --> edges is read\n", szErrors.Text());
	AssertSize(2, cDiagrams.NumDiagrams());
	AssertSize(2, cDiagrams.NumWritten());
	AssertSize(1, cDiagrams.NumErrors());
	cDiagrams.Kill();

	aszFiles.Init();
	cFileUtil.FindFilesWithExtension(TEST_PAGE_DIAGRAMS_FOLDER, "svg", &aszFiles);
	AssertSize(2, aszFiles.NumElements());
	uiTitled = 0;
	uiChain = 0;
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		cFile.Init();
		AssertTrue(cFile.Read(aszFiles.GetText(i)));
		AssertTrue(strstr(cFile.Text(), "<svg ") == cFile.Text());
		if (strstr(cFile.Text(), "<title>A test</title>") != NULL)
		{
			uiTitled++;
			AssertNotNull(strstr(cFile.Text(), ">One</text>"));
			AssertNotNull(strstr(cFile.Text(), ">two</text>"));
		}
		if (strstr(cFile.Text(), "<title>Chain</title>") != NULL)
		{
			uiChain++;
			AssertNotNull(strstr(cFile.Text(), ">z</text>"));
		}
		cFile.Kill();
	}
	AssertSize(1, uiTitled);
	AssertSize(1, uiChain);
	aszFiles.Kill();

	szFile.Init(TEST_PAGE_DIAGRAMS_FOLDER);
	cFileUtil.AppendToPath(&szFile, "diagram-0000000000000000.svg");
	cFile.Init();
	cFile.mcText.AppendSubString("<svg/>", 6);
	AssertTrue(cFile.Write(szFile.Text()));
	cFile.Kill();
	szFile.Kill();
	szFile.Init(TEST_PAGE_DIAGRAMS_FOLDER);
	cFileUtil.AppendToPath(&szFile, "other.svg");
	cFile.Init();
	cFile.mcText.AppendSubString("<svg/>", 6);
	AssertTrue(cFile.Write(szFile.Text()));
	cFile.Kill();
	szFile.Kill();

	AssertTrue(cDiagrams.Init(TEST_PAGE_DIAGRAMS_FOLDER, TEST_PAGE_DIAGRAMS_FONTS));
	szErrors.Clear();
	cDiagrams.DrawPage("docs/page.md", gszTestDiagramsPage, &szErrors);
	AssertSize(2, cDiagrams.NumDiagrams());
	AssertSize(0, cDiagrams.NumWritten());
	AssertSize(1, cDiagrams.RemoveOthers());
	cDiagrams.Kill();
	aszFiles.Init();
	cFileUtil.FindFilesWithExtension(TEST_PAGE_DIAGRAMS_FOLDER, "svg", &aszFiles);
	AssertSize(3, aszFiles.NumElements());
	aszFiles.Kill();
	szErrors.Kill();

	AssertFalse(cDiagrams.Init(TEST_PAGE_DIAGRAMS_FOLDER, "Missing"));
	cDiagrams.Kill();
	cFileUtil.RemoveDir(TEST_PAGE_DIAGRAMS_FOLDER);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPageDiagrams(void)
{
	BeginTests();

	TestPageDiagramsName();
	TestPageDiagramsTitle();
	TestPageDiagramsDraw();

	TestStatistics();
}
