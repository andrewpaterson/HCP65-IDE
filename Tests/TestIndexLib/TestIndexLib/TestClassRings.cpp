#include "BaseLib/FileUtil.h"
#include "BuildLib/BuildWorkspace.h"
#include "SupportLib/DiagramFonts.h"
#include "SupportLib/DiagramRingLayout.h"
#include "IndexLib/WorkspaceIndex.h"
#include "IndexLib/ClassRelations.h"
#include "IndexLib/ClassRings.h"
#include "TestLib/Assert.h"


#define TEST_CLASS_RINGS_SOLUTION	"Input" _FS_ "ClassRings" _FS_ "ClassRings.sln"
#define TEST_CLASS_RINGS_FONTS		".." _FS_ ".." _FS_ ".." _FS_ "HCP65IDE" _FS_ "HCP65IDE" _FS_ "Resources"


static const char*	gaszTestClassRingBorders[] = { "solid", "dashed", "dotted" };
static const char*	gaszTestClassRingStyles[] = { "flow", "base", "holds", "uses", "value", "overrides", "body", "outer" };


//////////////////////////////////////////////////////////////////////////
//
// Classes by their keys, separated by spaces.
//
//////////////////////////////////////////////////////////////////////////
static void PrintTestClassRings(CClassRelations* pcRelations, CArrayInt* paiClasses, CChars* pszDest)
{
	size	i;

	for (i = 0; i < paiClasses->NumElements(); i++)
	{
		pszDest->Append((i > 0) ? " " : "");
		pszDest->Append(pcRelations->GetClassKey(paiClasses->GetValue(i)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A choice as "shown | common | hidden | outer (each via)".
//
//////////////////////////////////////////////////////////////////////////
static void PrintTestClassRingChoice(CClassRelations* pcRelations, SClassRingChoice* psChoice, CChars* pszDest)
{
	size	i;

	PrintTestClassRings(pcRelations, &psChoice->aiShown, pszDest);
	pszDest->Append(" | ");
	PrintTestClassRings(pcRelations, &psChoice->aiCommon, pszDest);
	pszDest->Append(" | ");
	PrintTestClassRings(pcRelations, &psChoice->aiHidden, pszDest);
	pszDest->Append(" |");
	for (i = 0; i < psChoice->aiOuter.NumElements(); i++)
	{
		pszDest->Append(' ')->Append(pcRelations->GetClassKey(psChoice->aiOuter.GetValue(i)));
		pszDest->Append('<')->Append(pcRelations->GetClassKey(psChoice->aiVias.GetValue(i)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A diagram before it is laid out, a line for each box ("ring border
// symbol: texts") and each line ("from > to style head: label").
//
//////////////////////////////////////////////////////////////////////////
static void PrintTestClassRingDiagram(CDiagram* pcDiagram, CChars* pszDest)
{
	SDiagramBox*	psBox;
	SDiagramLine*	psLine;
	SDiagramText*	psText;
	size			i;
	size			j;

	for (i = 0; i < pcDiagram->NumBoxes(); i++)
	{
		psBox = pcDiagram->GetBox(i);
		pszDest->Append(psBox->uiRing)->Append(' ')->Append(gaszTestClassRingBorders[psBox->uiBorder])->Append(' ');
		pszDest->Append(psBox->szSymbol)->Append(':');
		for (j = 0; j < psBox->asTexts.NumElements(); j++)
		{
			psText = psBox->asTexts.Get(j);
			pszDest->Append((j > 0) ? " | " : " ");
			pszDest->Append(psText->szText);
		}
		pszDest->AppendNewLine();
	}
	for (i = 0; i < pcDiagram->NumLines(); i++)
	{
		psLine = pcDiagram->GetLine(i);
		pszDest->Append(pcDiagram->GetBox(psLine->uiFrom)->szSymbol)->Append(" > ")->Append(pcDiagram->GetBox(psLine->uiTo)->szSymbol);
		pszDest->Append(' ')->Append(gaszTestClassRingStyles[psLine->uiStyle]);
		pszDest->Append((psLine->uiHead == DA_HollowTriangle) ? " hollow" : " triangle");
		if (!psLine->szLabel.Empty())
		{
			pszDest->Append(": ")->Append(psLine->szLabel);
		}
		pszDest->AppendNewLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The everyday groups: by name, the geometric types' pattern, and the
// collections' headers.
//
//////////////////////////////////////////////////////////////////////////
void TestClassRingsGroups(void)
{
	AssertTrue(CClassRings::IsGeometricName("SFloat3x3"));
	AssertTrue(CClassRings::IsGeometricName("SInt32Vec2"));
	AssertTrue(CClassRings::IsGeometricName("SBounds"));
	AssertTrue(CClassRings::IsGeometricName("CInt32Rect"));
	AssertFalse(CClassRings::IsGeometricName("SInt32Rect"));
	AssertFalse(CClassRings::IsGeometricName("SVec"));
	AssertFalse(CClassRings::IsGeometricName("CVec2"));
	AssertTrue(CClassRings::IsCollectionFile("/a/CommonLibraries/Libraries/BaseLib/ArrayTemplate.h"));
	AssertTrue(CClassRings::IsCollectionFile("C:\\a\\CommonLibraries\\Libraries\\StandardLib\\SetObject.h"));
	AssertTrue(CClassRings::IsCollectionFile("/a/CommonLibraries/Libraries/BaseLib/MapStringInt.h"));
	AssertTrue(CClassRings::IsCollectionFile("/a/CommonLibraries/Libraries/BaseLib/Set.h"));
	AssertFalse(CClassRings::IsCollectionFile("/a/CommonLibraries/Libraries/BaseLib/SetX.h"));
	AssertFalse(CClassRings::IsCollectionFile("/a/CommonLibraries/Libraries/BaseLib/Chars.h"));
	AssertFalse(CClassRings::IsCollectionFile("/a/CommonLibraries/Libraries/BaseLib/ArrayTemplate.cpp"));
	AssertFalse(CClassRings::IsCollectionFile("/a/CommonLibraries/Libraries/SupportLib/ArrayImages.h"));
	AssertInt(CRG_Objects, CClassRings::FindGroup("CObject", "/a/StandardLib/Object.h"));
	AssertInt(CRG_Text, CClassRings::FindGroup("CChars", "/a/BaseLib/Chars.h"));
	AssertInt(CRG_Numbers, CClassRings::FindGroup("SFixed", "/a/BaseLib/Fixed.h"));
	AssertInt(CRG_Geometric, CClassRings::FindGroup("SFloat4x4", "/a/BaseLib/GeometricTypes.h"));
	AssertInt(CRG_Collections, CClassRings::FindGroup("CArrayInt", "/a/CommonLibraries/Libraries/BaseLib/ArrayInt.h"));
	AssertInt(CRG_None, CClassRings::FindGroup("CImage", "/a/CommonLibraries/Libraries/SupportLib/Image.h"));
	AssertString("geometric", CClassRings::GetGroupName(CRG_Geometric));
	AssertString("", CClassRings::GetGroupName(CRG_None));
}


//////////////////////////////////////////////////////////////////////////
//
// Input/ClassRings' CSprite, out and in.  Out: its base CObject, an
// everyday ancestor in a folder of its own, gets its own box; CChars and
// SInt32Vec2 are listed; CPalette is held by value; CCel by two
// pointers; CDrawer named only in Paint's body.  Ring 2 is CFrame and
//noinspection StaleCommentName: the test's input declares it, which the analysed solutions don't build.
// CPixels (in a file of their own, linked to two ring 1 classes each, a
// tie broken by key), each by the ring 1 class adding most.  In: the
// classes holding and using it (CSpriteMap's fields by value first, a
// template of its pointers not), a test's class left out, and CGame
// holding one of them.  Its own fields fold after 8.
//
//////////////////////////////////////////////////////////////////////////
void TestClassRingsWorkspace(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CClassRelations		cRelations;
	CClassRings			cRings;
	SClassRingChoice	sChoice;
	CDiagram			cDiagram;
	CDiagramFonts		cFonts;
	CDiagramRingLayout	cLayout;
	CArrayChars			aszProblems;
	CChars				szFound;
	int32				iSprite;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_CLASS_RINGS_SOLUTION));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	aszProblems.Init();
	cIndex.TakeIndexingProblems(&aszProblems);
	AssertSize(0, aszProblems.NumElements());
	aszProblems.Kill();

	cRelations.Init();
	cRelations.Run(&cIndex);
	cRings.Init(&cRelations);
	iSprite = cRelations.FindClass("CSprite");
	AssertTrue(iSprite >= 0);
	AssertInt(CRG_Objects, cRings.GetGroup(cRelations.FindClass("CObject")));
	AssertInt(CRG_Text, cRings.GetGroup(cRelations.FindClass("CChars")));
	AssertInt(CRG_Geometric, cRings.GetGroup(cRelations.FindClass("SInt32Vec2")));
	AssertInt(CRG_None, cRings.GetGroup(iSprite));
	AssertTrue(cRings.CountsDown(iSprite, cRelations.FindClass("CObject")));
	AssertFalse(cRings.CountsDown(cRelations.FindClass("CChars"), cRelations.FindClass("CObject")));	//The same folder.
	AssertFalse(cRings.CountsDown(cRelations.FindClass("CObject"), iSprite));
	AssertInt(CRST_Strong, cRings.GetStrength(iSprite, cRelations.FindClass("CImage")));
	AssertInt(CRST_Uses, cRings.GetStrength(iSprite, cRelations.FindClass("CStage")));
	AssertInt(CRST_Body, cRings.GetStrength(cRelations.FindClass("CDrawer"), iSprite));
	AssertInt(CRST_None, cRings.GetStrength(iSprite, cRelations.FindClass("CGame")));

	szFound.Init();
	sChoice.Init();
	cRings.Choose(iSprite, CRS_Out, CLASS_RINGS_SIDE_BUDGET, CLASS_RINGS_OUTER_BUDGET, &sChoice);
	PrintTestClassRingChoice(&cRelations, &sChoice, &szFound);
	AssertString("CCel CImage CObject CPalette CDrawer | CChars SInt32Vec2 |  | CFrame<CCel CPixels<CPalette", szFound.Text());
	sChoice.Kill();

	//A budget of 2: CPalette by value, then CCel and CImage by pointer, CCel's share of links among CSprite's
	//neighbours as large as CImage's and its key first; the everyday ancestor all the same.
	szFound.ReInit();
	sChoice.Init();
	cRings.Choose(iSprite, CRS_Out, 2, 1, &sChoice);
	PrintTestClassRingChoice(&cRelations, &sChoice, &szFound);
	AssertString("CCel CObject CPalette | CChars SInt32Vec2 | CImage CDrawer | CFrame<CCel", szFound.Text());
	sChoice.Kill();

	szFound.ReInit();
	sChoice.Init();
	cRings.Choose(iSprite, CRS_In, CLASS_RINGS_SIDE_BUDGET, CLASS_RINGS_OUTER_BUDGET, &sChoice);
	PrintTestClassRingChoice(&cRelations, &sChoice, &szFound);
	AssertString("CSpriteMap CStage |  |  | CGame<CSpriteMap", szFound.Text());
	sChoice.Kill();

	szFound.ReInit();
	cDiagram.Init();
	AssertTrue(cRings.Build(iSprite, CRS_Out, true, NULL, &cDiagram));
	PrintTestClassRingDiagram(&cDiagram, &szFound);
	AssertString(
		"0 solid CSprite: CSprite |  | CChars\tmszName | SInt32Vec2\tmsPosition | int\tmiLayer | int\tmiFlags | int\tmiWidth | int\tmiHeight | int\tmiFrame | int\tmiSpeed | +2 more fields: 2 int | also uses: | CChars, SInt32Vec2\n"
		"1 solid CCel: CCel\n"
		"1 solid CImage: CImage\n"
		"1 solid CObject: CObject\n"
		"1 solid CPalette: CPalette\n"
		"1 dotted CDrawer: CDrawer\n"
		"2 solid CFrame: CFrame\n"
		"2 solid CPixels: CPixels\n"
		"CSprite > CCel holds triangle: mpcCel, mpcLastCel\n"
		"CSprite > CImage holds triangle: mpcImage\n"
		"CSprite > CObject base hollow\n"
		"CSprite > CPalette value triangle: mcPalette\n"
		"CSprite > CDrawer body triangle: Paint()\n"
		"CCel > CFrame outer triangle\n"
		"CPalette > CPixels outer triangle\n", szFound.Text());
	AssertSize(7, cDiagram.NumKeys());
	AssertInt(DF_CodeSmall, cDiagram.GetLine(0)->uiLabelFont);

	//Laid out as the website's class pages lay it out.
	cFonts.Init();
	AssertTrue(cFonts.LoadFolder(TEST_CLASS_RINGS_FONTS));
	cLayout.Init();
	AssertTrue(cLayout.Layout(&cDiagram, &cFonts));
	AssertSize(0, cLayout.NumCrossing());
	AssertTrue(cDiagram.IsKeyPlaced());
	cLayout.Kill();
	cDiagram.Kill();

	//In: the same centre (its lists measured with the fonts), the holders' fields naming it by value first, a user's
	//declaring functions.
	szFound.ReInit();
	cDiagram.Init();
	AssertTrue(cRings.Build(iSprite, CRS_In, false, &cFonts, &cDiagram));
	PrintTestClassRingDiagram(&cDiagram, &szFound);
	AssertString(
		"0 solid CSprite: CSprite |  | CChars\tmszName | SInt32Vec2\tmsPosition | int\tmiLayer | int\tmiFlags | int\tmiWidth | int\tmiHeight | int\tmiFrame | int\tmiSpeed | +2 more fields: 2 int | also uses: | CChars, SInt32Vec2\n"
		"1 solid CSpriteMap: CSpriteMap\n"
		"1 dashed CStage: CStage\n"
		"2 solid CGame: CGame\n"
		"CSpriteMap > CSprite value triangle: mcBack\nmacSprites\nmpcSprite\n"
		"CStage > CSprite uses triangle: Add()\n"
		"CGame > CSpriteMap outer triangle\n", szFound.Text());
	AssertSize(0, cDiagram.NumKeys());
	cLayout.Init();
	AssertTrue(cLayout.Layout(&cDiagram, &cFonts));
	cLayout.Kill();
	cDiagram.Kill();
	cFonts.Kill();

	//A test's class has no diagram.
	cDiagram.Init();
	AssertFalse(cRings.Build(cRelations.FindClass("CTestSprite"), CRS_Out, false, NULL, &cDiagram));
	AssertFalse(cRings.Build(-1, CRS_Out, false, NULL, &cDiagram));
	AssertSize(0, cDiagram.NumBoxes());
	cDiagram.Kill();

	szFound.Kill();
	cRings.Kill();
	cRelations.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestClassRings(void)
{
	BeginTests();

	TestClassRingsGroups();
	TestClassRingsWorkspace();

	TestStatistics();
}
