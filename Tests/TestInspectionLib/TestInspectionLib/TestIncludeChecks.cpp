#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "BuildLib/BuildWorkspace.h"
#include "IndexLib/WorkspaceIndex.h"
#include "TestLib/Assert.h"
#include "InspectionLib/Analysis.h"


#define TEST_INCLUDE_CHECKS_FOLDER		"Input" _FS_ "Includes"
#define TEST_INCLUDE_CHECKS_SOLUTION	"Input" _FS_ "Includes" _FS_ "Includes.sln"


//////////////////////////////////////////////////////////////////////////
//
// The Includes solution indexed and analysed by the check szOnly, with
// the workspace the includes checks read (its files from the disk),
// printed with its files relative to its folder.
//
//////////////////////////////////////////////////////////////////////////
char* AnalyseIncludesSolution(const char* szOnly, CChars* pszDest)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CDiskFileTexts		cTexts;
	CAnalysis			cAnalysis;
	CFileUtil			cFileUtil;
	CChars				szRoot;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_INCLUDE_CHECKS_SOLUTION));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();

	szRoot.Init(TEST_INCLUDE_CHECKS_FOLDER);
	cFileUtil.FullPath(&szRoot);
	cAnalysis.Init(cIndex.GetIndex(), szRoot.Text());
	cAnalysis.AddInspections(szOnly);
	cAnalysis.SetWorkspace(&cIndex, &cTexts);
	cAnalysis.Run();
	pszDest->Init();
	cAnalysis.Print(pszDest, true);
	cAnalysis.Kill();
	szRoot.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
	return pszDest->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// Two headers that #include each other, once, at the first; a header
// that #includes itself, which no unit #includes (the projects' headers
// are looked at, not only the index's).  Not A.cpp and B.cpp, which
// #include each other's library's headers.
//
//////////////////////////////////////////////////////////////////////////
void TestHeaderIncludeCycleFound(void)
{
	CChars	sz;

	AssertString("\
LibA/A.h:3:1: note: [HeaderIncludeCycle] A.h, A2.h and back to A.h #include each other in turn: which comes first decides what each sees.  Break the cycle with a forward declaration, or move what they share into a header of its own.\n\
LibA/Self.h:3:1: note: [HeaderIncludeCycle] Self.h #includes itself: its include guard makes the #include do nothing.  Remove it.\n\
Analysed 5 files: 0 warnings, 2 for review, 0 suppressed.\n\
  HeaderIncludeCycle (review): 2\n", AnalyseIncludesSolution("HeaderIncludeCycle", &sz));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// LibA's A.cpp #includes LibB's B.h and LibB's B.cpp LibA's A.h: a
// cycle, broken at the first edge with the fewest #includes (one each).
//
//////////////////////////////////////////////////////////////////////////
void TestLayerViolationCycle(void)
{
	CChars	sz;

	AssertString("\
LibA/A.cpp:2:11: note: [LayerViolation] LibA #includes LibB's B.h, but LibB reaches LibA too (LibB > LibA): neither is below the other.  Of the cycle's #includes these are the fewest: move what they need into LibA, or below both.\n\
Analysed 5 files: 0 warnings, 1 for review, 0 suppressed.\n\
  LayerViolation (review): 1\n", AnalyseIncludesSolution("LayerViolation", &sz));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIncludeChecks(void)
{
	BeginTests();

	TestHeaderIncludeCycleFound();
	TestLayerViolationCycle();

	TestStatistics();
}
