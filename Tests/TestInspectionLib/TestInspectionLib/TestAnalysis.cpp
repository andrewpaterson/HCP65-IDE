#include <string.h>
#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A suppression's names, as the index keeps them, joined by commas.
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysisNamesInclude(void)
{
	AssertTrue(CAnalysis::NamesInclude("UnusedStaticFunction", "UnusedStaticFunction"));
	AssertTrue(CAnalysis::NamesInclude("UnusedLocal,UnusedStaticFunction", "UnusedStaticFunction"));
	AssertTrue(CAnalysis::NamesInclude("UnusedLocal,UnusedStaticFunction", "UnusedLocal"));
	AssertFalse(CAnalysis::NamesInclude("UnusedStaticFunctions", "UnusedStaticFunction"));
	AssertFalse(CAnalysis::NamesInclude("UnusedStatic,Function", "UnusedStaticFunction"));
	AssertFalse(CAnalysis::NamesInclude("", "UnusedStaticFunction"));
}


//////////////////////////////////////////////////////////////////////////
//
// A finding a //noinspection comment applies to is taken out and
// counted: the comment above a declaration, or at the end of the line
// before it, naming its check.  The last run's count is shown beside
// this run's, with the findings or without them.
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysisSuppression(void)
{
	CIndexedText	cText;
	CChars			sz;
	CMapStringInt	cLast;

	cText.Init();
	cText.Add("A.cpp", "\
//noinspection UnusedStaticFunction\n\
static int Kept(void) { return 1; }\n\
static int Gone(void) { return 2; }\n\
static int Also(void) { return 3; }  //noinspection UnusedStaticFunction\n\
static int Next(void) { return 4; }\n\
//noinspection UnusedLocal\n\
static int Other(void) { return 5; }\n");

	AssertString("\
A.cpp:3:12: warning: [UnusedStaticFunction] Gone() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
A.cpp:4:12: warning: [UnusedStaticFunction] Also() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
A.cpp:7:12: warning: [UnusedStaticFunction] Other() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
Analysed 1 files: 3 warnings, 0 for review, 2 suppressed.\n\
  UnusedStaticFunction (warning): 3, 2 suppressed\n", cText.Run(&sz));
	sz.Kill();

	cLast.Init();
	cLast.Put("UnusedStaticFunction", 3);
	sz.Init();
	cText.mcAnalysis.Print(&sz, true, &cLast);
	AssertString("\
A.cpp:3:12: warning: [UnusedStaticFunction] Gone() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
A.cpp:4:12: warning: [UnusedStaticFunction] Also() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
A.cpp:7:12: warning: [UnusedStaticFunction] Other() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
Analysed 1 files: 3 warnings, 0 for review, 2 suppressed.\n\
  UnusedStaticFunction (warning): 3, last run 3, 2 suppressed\n", sz.Text());
	sz.Kill();

	sz.Init();
	cText.mcAnalysis.Print(&sz, true, &cLast, false);
	AssertString("\
Analysed 1 files: 3 warnings, 0 for review, 2 suppressed.\n\
  UnusedStaticFunction (warning): 3, last run 3, 2 suppressed\n", sz.Text());
	sz.Kill();

	cLast.Kill();
	cLast.Init();
	cText.mcAnalysis.GetCounts(&cLast);
	AssertInt(3, cLast.Get("UnusedStaticFunction", -1));
	cLast.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Only the files under the root are analysed, printed relative to it;
// the units that didn't parse are listed.
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysisRoot(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init("/Repo");
	cText.Add("/Repo/Src/A.cpp", "\
static int Unused(void) { return 1; }\n");
	cText.Add("/Other/B.cpp", "\
static int Unused(void) { return 2; }\n");
	cText.mcAnalysis.AddUnparsed("/Repo/Src/Broken.cpp");

	AssertString("\
Src/A.cpp:1:12: warning: [UnusedStaticFunction] Unused() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
Analysed 1 files: 1 warnings, 0 for review, 0 suppressed.\n\
  UnusedStaticFunction (warning): 1\n\
Not analysed, units that didn't parse: 1\n\
  Src/Broken.cpp\n", cText.Run(&sz));
	sz.Kill();

	sz.Init();
	cText.mcAnalysis.PrintFinding(&sz, cText.mcAnalysis.GetFinding(0), false);
	PortableFindingFiles(&sz);
	AssertString("/Repo/Src/A.cpp:1:12: warning: [UnusedStaticFunction] Unused() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n", sz.Text());
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A symbol an unused check would report is left out when a unit that
// didn't parse has its name: what that unit does with it isn't in the
// index (CCPPTokeniser's Floating was once reported unused, and deleted,
// while CppTokeniser.cpp defined and called it).  The summary counts
// them.
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysisUnparsedNames(void)
{
	CIndexedText	cText;
	CChars			sz;
	CFileUtil		cFileUtil;
	CTextFile		cFile;
	CChars			szBroken;

	szBroken.Init("Output/Unparsed/Broken.cpp");
	cFileUtil.FixSeparators(&szBroken);
	cFileUtil.TouchDir(szBroken.Text(), true);
	cFile.Init("\
int Use(CTank* pcTank) { return Floating() + pcTank->Leak(; }\n");
	AssertTrue(cFile.Write(szBroken.Text()));
	cFile.Kill();

	cText.Init(NULL, "UnusedLibraryFunction");
	cText.Add("Lib.cpp", "\
int Floating(void) { return 1; }\n\
int Sinking(void) { return 2; }\n\
class CTank\n\
{\n\
private:\n\
	int	Leak(void);\n\
	int	Drip(void);\n\
};\n\
int CTank::Leak(void) { return 1; }\n\
int CTank::Drip(void) { return 2; }\n");
	cText.mcAnalysis.AddUnparsed(szBroken.Text());

	AssertString("\
Lib.cpp:2:5: note: [UnusedLibraryFunction] Sinking() is a library's and nothing in this solution calls it.  If no other solution does, delete it (Safe Delete).\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  UnusedLibraryFunction (review): 1\n\
Not analysed, units that didn't parse: 1\n\
  Output/Unparsed/Broken.cpp\n\
Left out of the unused checks, named in those units: 1\n", cText.Run(&sz));
	AssertSize(1, cText.mcAnalysis.NumLeftOut());
	sz.Kill();
	cText.Kill();

	//A private member too, by its own check.
	cText.Init(NULL, "UnusedPrivateMember");
	cText.Add("Lib.cpp", "\
class CTank\n\
{\n\
private:\n\
	int	Leak(void);\n\
	int	Drip(void);\n\
};\n\
int CTank::Leak(void) { return 1; }\n\
int CTank::Drip(void) { return 2; }\n");
	cText.mcAnalysis.AddUnparsed(szBroken.Text());
	cText.Run(&sz);
	AssertSize(1, cText.mcAnalysis.NumFindings());
	AssertSize(1, cText.mcAnalysis.NumLeftOut());
	sz.Kill();
	cText.Kill();
	szBroken.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A symbol an unused check would report is left out when conditional code
// names it at a place the index has nothing for: code this configuration
// leaves out (before, CCPPPreprocessor::AddNumberDefine was reported
// unused: its calls were all in a file that is "#ifdef _WIN32" from its
// first line, read in a GCC configuration).  A name in the comment or the
// string there doesn't count, nor one outside an #if; the summary counts
// them.
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysisConditionalNames(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedLibraryFunction");
	cText.AddWritten("Output/Conditional/Lib.cpp", "\
#ifndef __LIB_H__\n\
#define __LIB_H__\n\
int Floating(void) { return 1; }\n\
int Sinking(void) { return 2; }\n\
int Drifting(void) { return 3; }\n\
#ifdef NOT_DEFINED_HERE\n\
//Sinking isn't called here.\n\
int Use(void) { return Floating() + Text(\"Sinking\"); }\n\
#endif\n\
#endif\n");

	AssertString("\
Output/Conditional/Lib.cpp:4:5: note: [UnusedLibraryFunction] Sinking() is a library's and nothing in this solution calls it.  If no other solution does, delete it (Safe Delete).\n\
Output/Conditional/Lib.cpp:5:5: note: [UnusedLibraryFunction] Drifting() is a library's and nothing in this solution calls it.  If no other solution does, delete it (Safe Delete).\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  UnusedLibraryFunction (review): 2\n\
Left out of the unused checks, named in code this configuration leaves out: 1\n", cText.Run(&sz));
	AssertSize(1, cText.mcAnalysis.NumLeftOutConditional());
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each check's count is kept beside the first solution, its extension
// replaced by .analysis, and read back by the next run.
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysisCounts(void)
{
	CIndexedText	cText;
	CChars			sz;
	CMapStringInt	cCounts;
	CFileUtil		cFileUtil;

	sz.Init();
	CAnalysis::GetCountsFile("/Repo/HCP65IDE.sln", &sz);
	AssertString("/Repo/HCP65IDE.analysis", sz.Text());
	sz.Kill();
	sz.Init();
	CAnalysis::GetCountsFile("Folder.d/Project", &sz);
	AssertString("Folder.d/Project.analysis", sz.Text());
	sz.Kill();

	cFileUtil.MakeDir("Output");
	cFileUtil.Delete("Output/Counts.analysis");
	cCounts.Init();
	AssertFalse(CAnalysis::ReadCounts("Output/Counts.analysis", &cCounts));
	AssertSize(0, cCounts.NumElements());

	cText.Init();
	cText.Add("A.cpp", "\
static int Gone(void) { return 1; }\n\
static int Also(void) { return 2; }\n");
	sz.Init();
	cText.Run(&sz);
	sz.Kill();
	AssertTrue(cText.mcAnalysis.WriteCounts("Output/Counts.analysis"));
	cText.Kill();

	AssertTrue(CAnalysis::ReadCounts("Output/Counts.analysis", &cCounts));
	AssertSize(1, cCounts.NumElements());
	AssertInt(2, cCounts.Get("UnusedStaticFunction", -1));
	cCounts.Kill();
}


//A check that cancels the run it is in, as another thread would (Build > Cancel), or counts its runs.
class CTestCancelInspection : public CInspection
{
public:
	bool	mbCancel;
	int		miRuns;

	const char*		GetName(void) override { return "TestCancel"; }
	EInspectionTier	GetTier(void) override { return IT_Review; }
	const char*		GetFinds(void) override { return "Nothing: `a | b`."; }
	const char*		GetDo(void) override { return "Nothing | more."; }
	void			Inspect(CAnalysis* pcAnalysis) override
	{
		miRuns++;
		if (mbCancel)
		{
			pcAnalysis->Cancel();
		}
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A run counts its checks as it finishes each (NumInspected, the IDE's
// progress), and a cancelled one stops before its next check: cancelled
// by its second check, the third never runs; cancelled before it starts,
// none does.
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysisCancel(void)
{
	CIndexedText			cText;
	CChars					sz;
	CTestCancelInspection*	pcCancel;
	CTestCancelInspection*	pcAfter;

	cText.Init();
	cText.Add("A.cpp", "static int Gone(void) { return 1; }\n");
	AssertSize(1, cText.mcAnalysis.NumInspections());
	AssertSize(0, cText.mcAnalysis.NumInspected());
	sz.Init();
	cText.Run(&sz);
	sz.Kill();
	AssertSize(1, cText.mcAnalysis.NumInspected());
	AssertFalse(cText.mcAnalysis.IsCancelled());
	cText.Kill();

	cText.Init();
	cText.Add("A.cpp", "static int Gone(void) { return 1; }\n");
	pcCancel = NewMalloc<CTestCancelInspection>();
	pcCancel->mbCancel = true;
	pcCancel->miRuns = 0;
	cText.mcAnalysis.AddInspection(pcCancel);
	pcAfter = NewMalloc<CTestCancelInspection>();
	pcAfter->mbCancel = false;
	pcAfter->miRuns = 0;
	cText.mcAnalysis.AddInspection(pcAfter);
	AssertSize(3, cText.mcAnalysis.NumInspections());
	cText.mcAnalysis.Run();
	AssertTrue(cText.mcAnalysis.IsCancelled());
	AssertInt(1, pcCancel->miRuns);
	AssertInt(0, pcAfter->miRuns);
	AssertSize(2, cText.mcAnalysis.NumInspected());
	cText.Kill();

	cText.Init();
	cText.Add("A.cpp", "static int Gone(void) { return 1; }\n");
	cText.mcAnalysis.Cancel();
	cText.mcAnalysis.Run();
	AssertSize(0, cText.mcAnalysis.NumInspected());
	AssertSize(0, cText.mcAnalysis.NumFindings());
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every check says what it finds and what to do, and they are listed by
// name as a table's rows, their own "|"s escaped.
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysisChecks(void)
{
	CAnalysis				cAnalysis;
	CTestCancelInspection*	pcTest;
	CInspection*			pcInspection;
	CChars					sz;
	size					i;

	cAnalysis.Init(NULL, NULL);
	cAnalysis.AddInspections();
	AssertSize(101, cAnalysis.NumInspections());
	cAnalysis.SortInspections();
	for (i = 0; i < cAnalysis.NumInspections(); i++)
	{
		pcInspection = cAnalysis.GetInspection(i);
		AssertTrue(strlen(pcInspection->GetFinds()) > 20);
		AssertTrue(strlen(pcInspection->GetDo()) > 10);
		if (i > 0)
		{
			AssertTrue(StringInsensitiveCompare(cAnalysis.GetInspection(i - 1)->GetName(), pcInspection->GetName()) < 0);
		}
	}
	cAnalysis.Kill();

	cAnalysis.Init(NULL, NULL);
	pcTest = NewMalloc<CTestCancelInspection>();
	pcTest->mbCancel = false;
	pcTest->miRuns = 0;
	cAnalysis.AddInspection(pcTest);
	sz.Init();
	cAnalysis.PrintChecks(&sz);
	AssertString("| TestCancel (review) | Nothing: `a \\| b`. | Nothing \\| more. |\n", sz.Text());
	sz.Kill();
	cAnalysis.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A test's file: one in a folder whose name starts Test, not a file whose
// own name does, nor one in a Test folder in a Libraries folder (TestLib).
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysisTestFile(void)
{
	AssertTrue(CAnalysis::IsTestFile("/Repo/Tests/TestBaseLib/TestChars.cpp"));
	AssertTrue(CAnalysis::IsTestFile("HCP65-Emulator/TestHCP65Lib/TestHCP65Lib/TestHCP65Kernal.h"));
	AssertFalse(CAnalysis::IsTestFile("Libraries/TestLib/Assert.cpp"));
	AssertFalse(CAnalysis::IsTestFile("/Repo/Libraries/TestLib/Assert.cpp"));
	AssertTrue(CAnalysis::IsTestFile("/Repo/Libraries/TestLib/Tests/A.cpp"));
	AssertTrue(CAnalysis::IsTestFile("/Repo/MyLibraries/TestLib/A.cpp"));
	AssertTrue(CAnalysis::IsTestFile("TestLib/A.cpp"));
	AssertTrue(CAnalysis::IsTestFile("Tests\\A.cpp"));
	AssertFalse(CAnalysis::IsTestFile("Libraries/BaseLib/TestHelpers.cpp"));
	AssertFalse(CAnalysis::IsTestFile("Libraries/HCP65-Tester/Tester.cpp"));
	AssertFalse(CAnalysis::IsTestFile("TestA.cpp"));
	AssertFalse(CAnalysis::IsTestFile("Libraries/MyTests/A.cpp"));
}


//////////////////////////////////////////////////////////////////////////
//
// Each name is always the same other name, both ways: neither can be
// matched again with another.
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysisMatchRenamed(void)
{
	CArrayInt	aiPairs;

	aiPairs.Init();
	AssertTrue(CAnalysis::MatchRenamed(&aiPairs, 1, 2));
	AssertTrue(CAnalysis::MatchRenamed(&aiPairs, 2, 1));
	AssertTrue(CAnalysis::MatchRenamed(&aiPairs, 3, 3));
	AssertSize(6, aiPairs.NumElements());
	AssertTrue(CAnalysis::MatchRenamed(&aiPairs, 1, 2));
	AssertTrue(CAnalysis::MatchRenamed(&aiPairs, 3, 3));
	AssertFalse(CAnalysis::MatchRenamed(&aiPairs, 1, 4));
	AssertFalse(CAnalysis::MatchRenamed(&aiPairs, 4, 2));
	AssertFalse(CAnalysis::MatchRenamed(&aiPairs, 1, 3));
	AssertSize(6, aiPairs.NumElements());
	aiPairs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// By the hash, which is unsigned, then the body, then the statement.
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysisCompareHashPlaces(void)
{
	AssertInt(0, CAnalysis::CompareHashPlaces(5, 1, 2, 5, 1, 2));
	AssertInt(-1, CAnalysis::CompareHashPlaces(5, 9, 9, 6, 1, 2));
	AssertInt(1, CAnalysis::CompareHashPlaces(0x8000000000000000ULL, 1, 2, 1, 1, 2));
	AssertInt(-1, CAnalysis::CompareHashPlaces(5, 1, 9, 5, 2, 2));
	AssertInt(1, CAnalysis::CompareHashPlaces(5, 1, 3, 5, 1, 2));
	AssertInt(-1, CAnalysis::CompareHashPlaces(5, 1, -1, 5, 1, 0));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysis(void)
{
	BeginTests();

	TestAnalysisNamesInclude();
	TestAnalysisSuppression();
	TestAnalysisRoot();
	TestAnalysisUnparsedNames();
	TestAnalysisConditionalNames();
	TestAnalysisCounts();
	TestAnalysisCancel();
	TestAnalysisChecks();
	TestAnalysisTestFile();
	TestAnalysisMatchRenamed();
	TestAnalysisCompareHashPlaces();

	TestStatistics();
}

