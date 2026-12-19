#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "IndexLib/PageDiagrams.h"
#include "IndexLib/MarkdownParser.h"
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
	AssertString("docs/page.md:24:1: error: a mermaid block the site can't draw: only a flowchart of nodes and --> edges, and a class diagram, are read\n", szErrors.Text());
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


//The site's class diagram on SupportLib's maps (images.md), as a page writes it: CSpriteMap, its bases, what holds it
//and what it holds.
static const char*	gszTestClassDiagram =
	"classDiagram\n"
	"    direction TB\n"
	"    %% SupportLib's maps\n"
	"    accTitle: The maps\n"
	"    CObject <|-- CBaseMap\n"
	"    CBaseMap <|-- CBlockMap\n"
	"    CBlockMap <|-- CSpriteMap\n"
	"    <<abstract>> CBaseMap\n"
	"    class CSpriteMap {\n"
	"        #CArraySprite masSprites\n"
	"        +AddSprite(Ptr~CImageCel~ pCel, int32 x, int32 y) bool\n"
	"        #Ptr~CImage~ mpViewport\n"
	"        +Draw()*\n"
	"        +Count() size$\n"
	"    }\n"
	"    class IDrawable {\n"
	"        <<interface>>\n"
	"    }\n"
	"    CSpriteMap ..|> IDrawable\n"
	"    CSpriteMap : +Clear()\n"
	"    CLabel *-- CSpriteMap : mpSpriteMap\n"
	"    CCircuitPainter o-- CSpriteMap : mpcSprites\n"
	"    CMapFontDraw --> CSpriteMap\n"
	"    CSpriteMap ..> CInt32Rect : clips to\n"
	"    CSpriteMap -- SSprite\n";


//////////////////////////////////////////////////////////////////////////
//
// The class diagram in szText, split at its line feeds as a fence's lines
// are.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadTestClassDiagram(CMermaidClassDiagram* pcClasses, const char* szText)
{
	CArrayChars	aszLines;
	bool		bRead;

	aszLines.Init();
	SplitMermaidLines(szText, &aszLines);
	bRead = pcClasses->Read(&aszLines);
	aszLines.Kill();
	return bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// A class diagram as Mermaid has it: classes declared or named by a
// relation, members in braces or after a colon, their visibility, a
// generic's ~ shown as < and >, a method's return type before its name, *
// and $ at the end, annotations in and out of braces; each relation's ends,
// line and label; the direction, the title and comments.
//
//////////////////////////////////////////////////////////////////////////
void TestPageDiagramsClassReader(void)
{
	CMermaidClassDiagram	cClasses;
	CChars					szPrinted;
	CArrayChars				aszLines;

	cClasses.Init();
	AssertTrue(ReadTestClassDiagram(&cClasses, gszTestClassDiagram));
	szPrinted.Init();
	cClasses.Print(&szPrinted);
	AssertString(
		"classDiagram TB \"The maps\"\n"
		"class CObject\n"
		"class CBaseMap <<abstract>>\n"
		"class CBlockMap\n"
		"class CSpriteMap\n"
		"  f masSprites | #CArraySprite masSprites\n"
		"  m AddSprite | +bool AddSprite(Ptr<CImageCel> pCel, int32 x, int32 y)\n"
		"  f mpViewport | #Ptr<CImage> mpViewport\n"
		"  ma Draw | +Draw()\n"
		"  ms Count | +size Count()\n"
		"  m Clear | +Clear()\n"
		"class IDrawable <<interface>>\n"
		"class CLabel\n"
		"class CCircuitPainter\n"
		"class CMapFontDraw\n"
		"class CInt32Rect\n"
		"class SSprite\n"
		"CObject <|-- CBaseMap\n"
		"CBaseMap <|-- CBlockMap\n"
		"CBlockMap <|-- CSpriteMap\n"
		"CSpriteMap ..|> IDrawable\n"
		"CLabel *-- CSpriteMap : mpSpriteMap\n"
		"CCircuitPainter o-- CSpriteMap : mpcSprites\n"
		"CMapFontDraw --> CSpriteMap\n"
		"CSpriteMap ..> CInt32Rect : clips to\n"
		"CSpriteMap -- SSprite\n", szPrinted.Text());
	AssertInt(-1, cClasses.GetErrorLine());
	AssertInt(10, cClasses.GetClass(3)->asMembers.Get(1)->iLine);
	szPrinted.Kill();

	aszLines.Init();
	aszLines.Add("%% first");
	aszLines.Add("  classDiagram");
	AssertTrue(CMermaidClassDiagram::IsClassDiagram(&aszLines));
	aszLines.ReInit();
	aszLines.Add("flowchart LR");
	AssertFalse(CMermaidClassDiagram::IsClassDiagram(&aszLines));
	aszLines.Kill();
	cClasses.Kill();
}


//A class diagram breaking a rule; the line it is on, from 0; and what is said.
struct STestClassDiagramError
{
	const char*	szText;
	int32		iLine;
	const char*	szError;
};


static const STestClassDiagramError	gasTestClassDiagramErrors[] =
{
	{ "classDiagram\nnote \"a note\"", 1, "notes, namespaces, links, clicks and styles aren't read" },
	{ "classDiagram\nnamespace Maps {", 1, "notes, namespaces, links, clicks and styles aren't read" },
	{ "classDiagram\nA => B", 1, "not a line a class diagram has: a class, a member, an annotation or a relation (A <|-- B, A *-- B, A o-- B, A --> B, A ..> B, A ..|> B, A -- B, A .. B)" },
	{ "classDiagram\n-x", 1, "not a line a class diagram has: a class, a member, an annotation or a relation, starting with a class's name" },
	{ "classDiagram\nA \"1\" --> \"*\" B", 1, "a relation's cardinality isn't read" },
	{ "classDiagram\nA --> \"*\" B", 1, "a relation's cardinality isn't read" },
	{ "classDiagram\nA <|--* B", 1, "a relation with a triangle has nothing at its other end" },
	{ "classDiagram\nA -->B", 1, "a relation's line is -- or .., an end on either side, then a space" },
	{ "classDiagram\nA --> B C", 1, "after a relation's classes only \" : \" and its label" },
	{ "classDiagram\n<<enumeration>> A", 1, "only <<interface>> and <<abstract>> are read" },
	{ "classDiagram\n<<interface>>", 1, "an annotation outside a class's braces names the class after it" },
	{ "classDiagram\nclass A {\n<<interface>> A\n}", 2, "an annotation in a class's braces is all its line" },
	{ "classDiagram\nclass A[\"The A\"]", 1, "after a class's name only a { opening its members: a label, a generic class or a style isn't read" },
	{ "classDiagram\nclass Square~Shape~", 1, "after a class's name only a { opening its members: a label, a generic class or a style isn't read" },
	{ "classDiagram\nclass A {\n+int x*\n}", 2, "only a method can be abstract" },
	{ "classDiagram\nclass A {\n+Draw) int(\n}", 2, "a method is its name, its parameters in brackets, then its return type if it has one" },
	{ "classDiagram\nclass A {\n+x[4]\n}", 2, "a field is its type and then its name" },
	{ "classDiagram\n\nclass A {\n+int x", 2, "the class's { has no }" },
	{ "classDiagram\n%% nothing", 0, "a class diagram with no classes" },
	{ "classDiagram\nclass 9A", 1, "a class's name is a C++ name" },
	{ NULL, 0, NULL },
};


//////////////////////////////////////////////////////////////////////////
//
// What strict Mermaid leaves out is an error, at its line: notes,
// namespaces, cardinality, other annotations, labels and generics on a
// class, an abstract field, a malformed member, an open brace.
//
//////////////////////////////////////////////////////////////////////////
void TestPageDiagramsClassErrors(void)
{
	CMermaidClassDiagram			cClasses;
	const STestClassDiagramError*	psError;

	cClasses.Init();
	for (psError = gasTestClassDiagramErrors; psError->szText != NULL; psError++)
	{
		AssertFalse(ReadTestClassDiagram(&cClasses, psError->szText));
		AssertString(psError->szError, cClasses.GetError());
		AssertInt(psError->iLine, cClasses.GetErrorLine());
		AssertSize(0, cClasses.NumClasses());
	}
	cClasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The diagram a class diagram makes: the first class with members is the
// centre, its fields before its methods, an abstract method italic, an
// abstract class's name bold italic under its annotation; a line to a
// base runs from the base (inheritance solid, realisation dashed), the
// others from the left class with their ends' marks; a name labels in
// code, other words in text.  A page's class diagram is drawn; a broken
// one is an error at its line.
//
//////////////////////////////////////////////////////////////////////////
void TestPageDiagramsClassDraw(void)
{
	CMermaidClassDiagram	cClasses;
	CDiagram				cDiagram;
	CPageDiagrams			cDiagrams;
	CFileUtil				cFileUtil;
	CChars					szErrors;
	CChars					szPage;
	SDiagramBox*			psBox;
	SDiagramLine*			psLine;

	cClasses.Init();
	AssertTrue(ReadTestClassDiagram(&cClasses, gszTestClassDiagram));
	cDiagram.Init();
	CPageDiagrams::MakeClassDiagram(&cClasses, NULL, &cDiagram);
	AssertSize(10, cDiagram.NumBoxes());
	AssertSize(9, cDiagram.NumLines());
	psBox = cDiagram.GetBox(cDiagram.FindBox("CSpriteMap"));
	AssertInt(DBS_Centre, psBox->uiStyle);
	AssertSize(9, psBox->asTexts.NumElements());
	AssertString("#Ptr<CImage> mpViewport", psBox->asTexts.Get(3)->szText.Text());
	AssertInt(DTK_Separator, psBox->asTexts.Get(4)->uiKind);
	AssertString("+Draw()", psBox->asTexts.Get(6)->szText.Text());
	AssertInt(DF_CodeItalic, psBox->asTexts.Get(6)->uiFont);
	AssertString("+bool AddSprite(Ptr<CImageCel> pCel, int32 x, int32 y)", psBox->asTexts.Get(5)->szText.Text());
	AssertFalse(psBox->asTexts.Get(6)->bUnderline);
	AssertTrue(psBox->asTexts.Get(7)->bUnderline);
	psBox = cDiagram.GetBox(cDiagram.FindBox("CBaseMap"));
	AssertInt(DBS_Box, psBox->uiStyle);
	AssertInt(DF_CodeBoldItalic, psBox->asTexts.Get(1)->uiFont);

	psLine = cDiagram.GetLine(0);
	AssertSize(cDiagram.FindBox("CObject"), psLine->uiFrom);
	AssertInt(DLS_Base, psLine->uiStyle);
	AssertInt(DA_HollowTriangle, psLine->uiTail);
	psLine = cDiagram.GetLine(3);
	AssertSize(cDiagram.FindBox("IDrawable"), psLine->uiFrom);
	AssertSize(cDiagram.FindBox("CSpriteMap"), psLine->uiTo);
	AssertInt(DLS_Overrides, psLine->uiStyle);
	psLine = cDiagram.GetLine(4);
	AssertSize(cDiagram.FindBox("CLabel"), psLine->uiFrom);
	AssertInt(DLS_Holds, psLine->uiStyle);
	AssertInt(DA_Diamond, psLine->uiTail);
	AssertInt(DA_None, psLine->uiHead);
	AssertInt(DF_CodeSmall, psLine->uiLabelFont);
	AssertInt(DA_HollowDiamond, cDiagram.GetLine(5)->uiTail);
	AssertInt(DA_Open, cDiagram.GetLine(6)->uiHead);
	psLine = cDiagram.GetLine(7);
	AssertInt(DLS_Uses, psLine->uiStyle);
	AssertInt(DA_Open, psLine->uiHead);
	AssertInt(DF_TextSmall, psLine->uiLabelFont);
	AssertInt(DA_None, cDiagram.GetLine(8)->uiHead);
	cDiagram.Kill();
	cClasses.Kill();

	cFileUtil.RemoveDir(TEST_PAGE_DIAGRAMS_FOLDER);
	AssertTrue(cDiagrams.Init(TEST_PAGE_DIAGRAMS_FOLDER, TEST_PAGE_DIAGRAMS_FONTS));
	szPage.Init("# Maps\n\n```mermaid\n");
	szPage.Append(gszTestClassDiagram);
	szPage.Append("```\n\n```mermaid\nclassDiagram\n    A <|-- B\n    note for A \"no\"\n```\n");
	szErrors.Init();
	cDiagrams.DrawPage("docs/maps.md", szPage.Text(), &szErrors);
	AssertString("docs/maps.md:34:1: error: a class diagram the site can't draw: notes, namespaces, links, clicks and styles aren't read\n", szErrors.Text());
	AssertSize(1, cDiagrams.NumDiagrams());
	AssertSize(1, cDiagrams.NumWritten());
	cDiagrams.Kill();
	szErrors.Kill();
	szPage.Kill();
	cFileUtil.RemoveDir(TEST_PAGE_DIAGRAMS_FOLDER);
}


//////////////////////////////////////////////////////////////////////////
//
// A class diagram is around its subject's class; with none, or one not
// in it, around the class with the most lines, of those the first with
// members.  The subject is the class whose section of a description
// (Name.md beside Name.h) the diagram is in, ## [`Class`] or
// ### [`Class::Member`]; another page has none.
//
//////////////////////////////////////////////////////////////////////////
void TestPageDiagramsSubject(void)
{
	static const char*		szPage = "# Grids\n"
									 "\n"
									 "```mermaid\n"
									 "classDiagram\n"
									 "  A -- CGrid\n"
									 "```\n"
									 "\n"
									 "## [`CGrid`]\n"
									 "\n"
									 "- In a list:\n"
									 "\n"
									 "    ```mermaid\n"
									 "    classDiagram\n"
									 "      B -- CGrid\n"
									 "    ```\n"
									 "\n"
									 "### [`CTile::Get`]\n"
									 "\n"
									 "```mermaid\n"
									 "classDiagram\n"
									 "  C -- CTile\n"
									 "```\n";
	CMermaidClassDiagram	cClasses;
	CMarkdownParser			cParser;
	CMarkdownDocument		cDocument;
	CMarkdownBlock*			pcRoot;
	CChars					szSubject;
	CDiagram				cDiagram;

	cClasses.Init();
	AssertTrue(ReadTestClassDiagram(&cClasses, gszTestClassDiagram));
	AssertSize(3, CPageDiagrams::FindCentre(&cClasses, NULL));
	AssertSize(1, CPageDiagrams::FindCentre(&cClasses, "CBaseMap"));
	AssertSize(3, CPageDiagrams::FindCentre(&cClasses, "CNothing"));
	cDiagram.Init();
	CPageDiagrams::MakeClassDiagram(&cClasses, "CBaseMap", &cDiagram);
	AssertInt(DBS_Centre, cDiagram.GetBox(1)->uiStyle);
	AssertInt(DBS_Box, cDiagram.GetBox(3)->uiStyle);
	cDiagram.Kill();
	cClasses.Kill();

	cClasses.Init();
	AssertTrue(ReadTestClassDiagram(&cClasses, "classDiagram\n  A -- B\n  class B {\n    +X()\n  }\n  C -- D\n"));
	AssertSize(1, CPageDiagrams::FindCentre(&cClasses, NULL));
	cClasses.Kill();
	cClasses.Init();
	AssertTrue(ReadTestClassDiagram(&cClasses, "classDiagram\n  A -- B\n  B -- C\n"));
	AssertSize(1, CPageDiagrams::FindCentre(&cClasses, ""));
	cClasses.Kill();

	cDocument.Init();
	cParser.Init(NULL, NULL);
	cParser.Parse(szPage, "Input" _FS_ "Pages" _FS_ "Site" _FS_ "Libraries" _FS_ "Grids" _FS_ "Grid.md", &cDocument);
	pcRoot = cDocument.GetRoot();
	szSubject.Init();
	CPageDiagrams::FindSubject(&cDocument, pcRoot->GetChild(1), &szSubject);
	AssertString("", szSubject.Text());
	CPageDiagrams::FindSubject(&cDocument, pcRoot->GetChild(3)->GetChild(0)->GetChild(1), &szSubject);
	AssertString("CGrid", szSubject.Text());
	CPageDiagrams::FindSubject(&cDocument, pcRoot->GetChild(5), &szSubject);
	AssertString("CTile", szSubject.Text());

	cDocument.Clear("Input" _FS_ "Pages" _FS_ "Site" _FS_ "Libraries" _FS_ "Grids" _FS_ "Notes.md");
	cParser.Parse(szPage, "Input" _FS_ "Pages" _FS_ "Site" _FS_ "Libraries" _FS_ "Grids" _FS_ "Notes.md", &cDocument);
	CPageDiagrams::FindSubject(&cDocument, cDocument.GetRoot()->GetChild(5), &szSubject);
	AssertString("", szSubject.Text());
	szSubject.Kill();
	cParser.Kill();
	cDocument.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many times szFind is in szText.
//
//////////////////////////////////////////////////////////////////////////
static int CountTestSubstrings(const char* szText, const char* szFind)
{
	int			iCount;
	const char*	sz;

	iCount = 0;
	for (sz = strstr(szText, szFind); sz != NULL; sz = strstr(sz + 1, szFind))
	{
		iCount++;
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// With the site's symbol table (Input/Table: CHub points at CNear, which
// holds CDeep; CFar is linked to nothing), a class diagram's names are
// checked: CMissing names no class and Gone no member of CHub, each an
// error at its line.  Around CHub, CNear (ring 1) and CDeep (ring 2) are
// drawn as they are, CFar and CMissing lighter.
//
//////////////////////////////////////////////////////////////////////////
void TestPageDiagramsTable(void)
{
	CPageDiagrams	cDiagrams;
	CFileUtil		cFileUtil;
	CChars			szErrors;
	CArrayChars		aszFiles;
	CTextFile		cFile;
	CClassRelations	cRelations;

	cRelations.Init();
	AssertTrue(cRelations.Read("class\tCA\tLib/A.h\t3\t0\nclass\tCB\tLib/B.h\t4\t1\nlink\tCA\tCB\tuses\t2\n"));
	AssertSize(2, cRelations.NumClasses());
	AssertString("CB", cRelations.GetClassKey(1));
	AssertString("Lib/B.h", cRelations.GetClassFileName(1));
	AssertTrue(cRelations.GetClass(1)->bTest);
	AssertInt(3, cRelations.GetClass(1)->iLine);
	AssertInt(2, cRelations.GetCount(0, 1, CRK_Uses));
	AssertInt(1, cRelations.FindClass("CB"));
	AssertInt(-1, cRelations.FindClass("CC"));
	cRelations.Kill();
	cRelations.Init();
	AssertFalse(cRelations.Read("class\tCA\tLib/A.h\t3\t0\nlink\tCA\tCC\tuses\t2\n"));
	cRelations.Kill();

	cFileUtil.RemoveDir(TEST_PAGE_DIAGRAMS_FOLDER);
	AssertTrue(cDiagrams.Init(TEST_PAGE_DIAGRAMS_FOLDER, TEST_PAGE_DIAGRAMS_FONTS));
	cDiagrams.SetTable("Input" _FS_ "Table");
	szErrors.Init();
	cDiagrams.DrawPage("docs/hubs.md", "\
# Hubs\n\
\n\
```mermaid\n\
classDiagram\n\
    class CHub {\n\
        #CNear* mpcNear\n\
        +Draw()\n\
        +Gone()\n\
    }\n\
    class CNear\n\
    class CDeep\n\
    class CFar\n\
    class CMissing\n\
    CHub o-- CNear\n\
    CNear *-- CDeep\n\
    CHub ..> CFar\n\
    CHub ..> CMissing\n\
```\n", &szErrors);
	AssertString("\
docs/hubs.md:8:1: error: the class diagram's CHub member Gone names no member of CHub\n\
docs/hubs.md:13:1: error: the class diagram's CMissing names no class the indexed solutions declare\n", szErrors.Text());
	AssertSize(2, cDiagrams.NumErrors());
	cDiagrams.Kill();

	aszFiles.Init();
	cFileUtil.FindFilesWithExtension(TEST_PAGE_DIAGRAMS_FOLDER, "svg", &aszFiles);
	AssertSize(1, aszFiles.NumElements());
	cFile.Init();
	AssertTrue(cFile.Read(aszFiles.GetText(0)));
	AssertInt(1, CountTestSubstrings(cFile.Text(), "diagram-box-centre"));
	AssertInt(2, CountTestSubstrings(cFile.Text(), "diagram-box-minor"));
	AssertInt(2, CountTestSubstrings(cFile.Text(), "diagram-box-box"));
	cFile.Kill();
	aszFiles.Kill();
	szErrors.Kill();
	cFileUtil.RemoveDir(TEST_PAGE_DIAGRAMS_FOLDER);

	cFileUtil.RemoveDir(TEST_PAGE_DIAGRAMS_FOLDER);
	AssertTrue(cDiagrams.Init(TEST_PAGE_DIAGRAMS_FOLDER, TEST_PAGE_DIAGRAMS_FONTS));
	cDiagrams.SetTable("Input" _FS_ "NoTable");
	szErrors.Init();
	cDiagrams.DrawPage("docs/hubs.md", "```mermaid\nclassDiagram\n    class CHub\n```\n```mermaid\nclassDiagram\n    class CFar\n```\n", &szErrors);
	AssertString("Input" _FS_ "NoTable:1:1: error: the symbol table (symbols.txt, files.txt and relations.txt) can't be read\n", szErrors.Text());
	cDiagrams.Kill();
	szErrors.Kill();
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
	TestPageDiagramsClassReader();
	TestPageDiagramsClassErrors();
	TestPageDiagramsClassDraw();
	TestPageDiagramsSubject();
	TestPageDiagramsTable();

	TestStatistics();
}
