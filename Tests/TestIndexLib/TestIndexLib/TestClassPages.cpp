#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "BuildLib/BuildWorkspace.h"
#include "SupportLib/DiagramFonts.h"
#include "IndexLib/WorkspaceIndex.h"
#include "IndexLib/ClassRelations.h"
#include "IndexLib/ClassPages.h"
#include "IndexLib/MethodCallers.h"
#include "TestLib/Assert.h"


#define TEST_CLASS_PAGES_FOLDER		"Input" _FS_ "ClassRings"
#define TEST_CLASS_PAGES_SOLUTION	TEST_CLASS_PAGES_FOLDER _FS_ "ClassRings.sln"
#define TEST_CLASS_PAGES_FONTS		".." _FS_ ".." _FS_ ".." _FS_ "HCP65IDE" _FS_ "HCP65IDE" _FS_ "Resources"
#define TEST_CLASS_PAGES_OUTPUT		"Output" _FS_ "ClassPages"
#define TEST_CLASS_PAGES_CALLERS_FOLDER	"Input" _FS_ "Callers"
#define TEST_CLASS_PAGES_CALLERS	TEST_CLASS_PAGES_CALLERS_FOLDER _FS_ "Callers.sln"


//////////////////////////////////////////////////////////////////////////
//
// The class pages of the ClassRings solution's Maps.md (Maps.h's
// description) and Sprites.md, which isn't there: what they are made of
// (CClassPages::Print) and their diagrams, linking their classes' pages.
//
//////////////////////////////////////////////////////////////////////////
void TestClassPagesWorkspace(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CClassRelations		cRelations;
	CClassPages			cPages;
	CDiagramFonts		cFonts;
	CFileUtil			cFileUtil;
	CTextFile			cFile;
	CArrayChars			aszProblems;
	CArrayChars			aszPages;
	CArrayChars			aszWritten;
	CChars				szRoot;
	CChars				szPage;
	CChars				szPrinted;
	CChars				szErrors;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_CLASS_PAGES_SOLUTION));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	aszProblems.Init();
	cIndex.TakeIndexingProblems(&aszProblems);
	AssertSize(0, aszProblems.NumElements());
	aszProblems.Kill();
	cRelations.Init();
	cRelations.Run(&cIndex);

	cFonts.Init();
	AssertTrue(cFonts.LoadFolder(TEST_CLASS_PAGES_FONTS));
	szRoot.Init(TEST_CLASS_PAGES_FOLDER);
	cFileUtil.FullPath(&szRoot);
	aszPages.Init();
	szPage.Init(&szRoot);
	cFileUtil.AppendToPath(&szPage, "Maps.md");
	aszPages.Add(szPage.Text());
	szPage.Kill();
	szPage.Init(&szRoot);
	cFileUtil.AppendToPath(&szPage, "Missing.md");
	aszPages.Add(szPage.Text());
	szPage.Kill();

	cPages.Init(&cRelations, &cFonts);
	szErrors.Init();
	AssertSize(2, cPages.Find(&aszPages, &szErrors));
	szPrinted.Init();
	AssertSize(2, cPages.Print(szRoot.Text(), &szPrinted));
	AssertString(
		"helper\tSTile\tCTileGrid\tMaps.h\t9\n"
		"comment\tSTile\tA tile's place in a grid.\n"
		"member\tSTile\tpublic\tfield\tMaps.h\t11\tint x\t-\n"
		"member\tSTile\tpublic\tfield\tMaps.h\t12\tint y\t-\n"
		"page\tMaps.md\tclassrings\tCTileGrid\tMaps.h\t18\n"
		"design\tCTileGrid\tDocs/maps.md\n"
		"comment\tCTileGrid\tA grid of tiles.\n"
		"member\tCTileGrid\tprotected\tfield\tMaps.h\t21\tSTile* mpsTiles\t-\n"
		"member\tCTileGrid\tprotected\tfield\tMaps.h\t22\tint miCount\t-\n"
		"member\tCTileGrid\tpublic\tfunction\tMaps.h\t25\tvoid Init(int iCount)\t-\n"
		"member\tCTileGrid\tpublic\tfunction\tMaps.h\t26\tint Count(void) const\t0\n"
		"member\tCTileGrid\tpublic\tfunction\tMaps.h\t27\tbool Place(int x, int y)\t0\n"
		"member\tCTileGrid\tprivate\tfunction\tMaps.h\t31\tvoid Clear(void)\t0\n", szPrinted.Text());
	AssertTrue(StringStartsWith(szErrors.Text(), aszPages.GetText(1)));
	AssertNotNull(strstr(szErrors.Text(), "Missing.h, declares no class the solutions index.\n"));
	AssertInt(0, cPages.FindClass("STile"));
	AssertInt(-1, cPages.FindClass("CSprite"));

	//noinspection StaleCommentName: the class is the test input solution's, which the analysed solutions don't index.
	//CTileGrid's out diagram, its box for STile linking to STile's section of CTileGrid's page; nothing uses CTileGrid,
	//so it has no in diagram.  Drawn again, it isn't written again.
	cFileUtil.RemoveDir(TEST_CLASS_PAGES_OUTPUT);
	AssertTrue(cFileUtil.MakeDir(TEST_CLASS_PAGES_OUTPUT));
	aszWritten.Init();
	AssertSize(1, cPages.Draw(TEST_CLASS_PAGES_OUTPUT, &aszWritten));
	AssertSize(1, aszWritten.NumElements());
	AssertString("CTileGrid-out", aszWritten.GetText(0));
	AssertSize(1, cPages.NumWritten());
	cFile.Init();
	AssertTrue(cFile.Read(TEST_CLASS_PAGES_OUTPUT _FS_ "CTileGrid-out.svg"));
	AssertNotNull(strstr(cFile.Text(), "<a href=\"../../../classrings/classes/CTileGrid/#stile\">"));
	AssertNotNull(strstr(cFile.Text(), "<title>CTileGrid: what it derives from, holds and uses</title>"));
	cFile.Kill();
	AssertSize(1, cPages.Draw(TEST_CLASS_PAGES_OUTPUT, &aszWritten));
	AssertSize(1, cPages.NumWritten());
	szPrinted.Kill();
	aszWritten.Kill();
	szErrors.Kill();
	cPages.Kill();
	aszPages.Kill();
	szRoot.Kill();
	cFonts.Kill();
	cRelations.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many other classes call a member function, the website's measure
// of a method's importance: its own class's calls and a free function's don't count,
// a class's calls count once, and an override counts the calls of what
// it overrides.  The house's methods are told apart.
//
//////////////////////////////////////////////////////////////////////////
void TestClassPagesCallers(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CCPPIndex*			pcIndex;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_CLASS_PAGES_CALLERS));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	pcIndex = cIndex.GetIndex();

	AssertInt(pcIndex->FindSymbolIndex("CShape"), FindMethodClass(pcIndex, pcIndex->FindSymbolIndex("CShape::Sides()")));
	AssertInt(-1, FindMethodClass(pcIndex, pcIndex->FindSymbolIndex("Measure(CShape*)")));
	AssertSize(2, CountOtherCallerClasses(pcIndex, pcIndex->FindSymbolIndex("CShape::Sides()")));
	AssertSize(1, CountOtherCallerClasses(pcIndex, pcIndex->FindSymbolIndex("CShape::Area()")));
	AssertSize(1, CountOtherCallerClasses(pcIndex, pcIndex->FindSymbolIndex("CSquare::Area()")));
	AssertSize(1, CountOtherCallerClasses(pcIndex, pcIndex->FindSymbolIndex("CSquare::Twice()")));
	AssertSize(0, CountOtherCallerClasses(pcIndex, pcIndex->FindSymbolIndex("CShape::Unused()")));

	AssertTrue(IsHouseMethod("CShape::Init()"));
	AssertTrue(IsHouseMethod("NS::CShape::CShape(int)"));
	AssertTrue(IsHouseMethod("CShape::~CShape()"));
	AssertFalse(IsHouseMethod("CShape::Initialise()"));
	AssertFalse(IsHouseMethod("CShape::Sides()"));
	AssertFalse(IsHouseMethod("Init()"));

	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a class page's members inherit: each override's
// functions above it, nearest first (CSquare::Area is virtual without
// saying so, as CShape's is), the classes it derives from, each of those
// no description describes printed once, with its members, and each
// everyday one (SInt32Vec2) named once with its group.
//
//////////////////////////////////////////////////////////////////////////
void TestClassPagesInherited(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CClassRelations		cRelations;
	CClassPages			cPages;
	CCPPIndex*			pcIndex;
	CFileUtil			cFileUtil;
	CArrayChars			aszPages;
	CArrayInt			aiOverridden;
	CChars				szRoot;
	CChars				szPage;
	CChars				szPrinted;
	CChars				szErrors;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_CLASS_PAGES_CALLERS));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	pcIndex = cIndex.GetIndex();
	aiOverridden.Init();
	GatherOverridden(pcIndex, pcIndex->FindSymbolIndex("CCircle::Area()"), &aiOverridden);
	AssertSize(3, aiOverridden.NumElements());
	AssertInt(pcIndex->FindSymbolIndex("CSquare::Area()"), aiOverridden.GetValue(1));
	AssertInt(pcIndex->FindSymbolIndex("CShape::Area()"), aiOverridden.GetValue(2));
	aiOverridden.Kill();
	aiOverridden.Init();
	GatherOverridden(pcIndex, pcIndex->FindSymbolIndex("CSquare::Twice()"), &aiOverridden);
	AssertSize(1, aiOverridden.NumElements());
	aiOverridden.Kill();

	cRelations.Init();
	cRelations.Run(&cIndex);
	szRoot.Init(TEST_CLASS_PAGES_CALLERS_FOLDER);
	cFileUtil.FullPath(&szRoot);
	aszPages.Init();
	szPage.Init(&szRoot);
	cFileUtil.AppendToPath(&szPage, "Circle.md");
	aszPages.Add(szPage.Text());
	szPage.Kill();
	szPage.Init(&szRoot);
	cFileUtil.AppendToPath(&szPage, "Corner.md");
	aszPages.Add(szPage.Text());
	szPage.Kill();
	cPages.Init(&cRelations, NULL);
	szErrors.Init();
	AssertSize(2, cPages.Find(&aszPages, &szErrors));
	AssertString("", szErrors.Text());
	szPrinted.Init();
	AssertSize(2, cPages.Print(szRoot.Text(), &szPrinted));
	AssertString(
		"page\tCircle.md\tcallers\tCCircle\tCircle.h\t7\n"
		"comment\tCCircle\tA square that grows round.\n"
		"member\tCCircle\tprotected\tfield\tCircle.h\t10\tint miRadius\t-\n"
		"member\tCCircle\tpublic\tfunction\tCircle.h\t13\tint Area(void) override\t2\n"
		"override\tCCircle\t13\tCSquare\t18\n"
		"override\tCCircle\t13\tCShape\t9\n"
		"member\tCCircle\tpublic\tfunction\tCircle.h\t14\tvoid Grow(void)\t0\n"
		"ancestors\tCCircle\tCSquare\tCShape\n"
		"page\tCorner.md\tcallers\tCCorner\tCorner.h\t7\n"
		"comment\tCCorner\tA corner of a square, where two of its sides meet.\n"
		"member\tCCorner\tpublic\tfield\tCorner.h\t10\tint miAngle\t-\n"
		"ancestors\tCCorner\tSInt32Vec2\n"
		"base\tCSquare\tCallers.h\t15\n"
		"member\tCSquare\tpublic\tfunction\tCallers.h\t18\tint Area(void) override\t-\n"
		"member\tCSquare\tpublic\tfunction\tCallers.h\t19\tint Twice(void)\t-\n"
		"base\tCShape\tCallers.h\t5\n"
		"member\tCShape\tpublic\tfunction\tCallers.h\t8\tvoid Init(void)\t-\n"
		"member\tCShape\tpublic\tfunction\tCallers.h\t9\tvirtual int Area(void)\t-\n"
		"member\tCShape\tpublic\tfunction\tCallers.h\t10\tint Sides(void)\t-\n"
		"member\tCShape\tpublic\tfunction\tCallers.h\t11\tint Unused(void)\t-\n"
		"base\tSInt32Vec2\tPoint.h\t5\n"
		"member\tSInt32Vec2\tpublic\tfield\tPoint.h\t7\tint x\t-\n"
		"member\tSInt32Vec2\tpublic\tfield\tPoint.h\t8\tint y\t-\n"
		"everyday\tSInt32Vec2\tgeometric\n", szPrinted.Text());
	szPrinted.Kill();
	szErrors.Kill();
	cPages.Kill();
	aszPages.Kill();
	szRoot.Kill();
	cRelations.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestClassPages(void)
{
	BeginTests();

	TestClassPagesWorkspace();
	TestClassPagesCallers();
	TestClassPagesInherited();

	TestStatistics();
}
