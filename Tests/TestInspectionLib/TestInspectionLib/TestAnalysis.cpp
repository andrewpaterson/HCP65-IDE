#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A //noinspection comment's names, at the end of a line or on its own.
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysisSuppressedBy(void)
{
	AssertTrue(CAnalysis::IsSuppressedBy("//noinspection UnusedStaticFunction", "UnusedStaticFunction"));
	AssertTrue(CAnalysis::IsSuppressedBy("\t// noinspection UnusedLocal, UnusedStaticFunction\r", "UnusedStaticFunction"));
	AssertTrue(CAnalysis::IsSuppressedBy("int F(void)  //noinspection UnusedLocal,UnusedStaticFunction", "UnusedLocal"));
	AssertTrue(CAnalysis::IsSuppressedBy("int i;  //Kept.  //noinspection UnusedLocal", "UnusedLocal"));
	AssertFalse(CAnalysis::IsSuppressedBy("//noinspection UnusedStaticFunctions", "UnusedStaticFunction"));
	AssertFalse(CAnalysis::IsSuppressedBy("//noinspection UnusedStatic", "UnusedStaticFunction"));
	AssertFalse(CAnalysis::IsSuppressedBy("//noinspectionUnusedStaticFunction", "UnusedStaticFunction"));
	AssertFalse(CAnalysis::IsSuppressedBy("//Not used: noinspection UnusedStaticFunction", "UnusedStaticFunction"));
	AssertFalse(CAnalysis::IsSuppressedBy("//noinspection UnusedLocal, because UnusedStaticFunction", "UnusedStaticFunction"));
	AssertFalse(CAnalysis::IsSuppressedBy("int F(void);", "UnusedStaticFunction"));
}


//////////////////////////////////////////////////////////////////////////
//
// The comments directly above a line, blank lines between them, apply to
// it; a line of code above ends them.
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysisSuppressed(void)
{
	CArrayChars	aszLines;

	aszLines.Init();
	aszLines.Add("int a;  //noinspection UnusedLocal");
	aszLines.Add("//noinspection UnusedStaticFunction");
	aszLines.Add("");
	aszLines.Add("//////////");
	aszLines.Add("// The banner.");
	aszLines.Add("//////////");
	aszLines.Add("static int F(void) { return 0; }");
	aszLines.Add("static int G(void) { return 0; }");

	AssertTrue(CAnalysis::IsSuppressed(&aszLines, 0, "UnusedLocal"));
	AssertFalse(CAnalysis::IsSuppressed(&aszLines, 0, "UnusedStaticFunction"));
	AssertTrue(CAnalysis::IsSuppressed(&aszLines, 6, "UnusedStaticFunction"));
	AssertFalse(CAnalysis::IsSuppressed(&aszLines, 6, "UnusedLocal"));
	AssertFalse(CAnalysis::IsSuppressed(&aszLines, 7, "UnusedStaticFunction"));
	AssertFalse(CAnalysis::IsSuppressed(&aszLines, 8, "UnusedStaticFunction"));
	AssertFalse(CAnalysis::IsSuppressed(&aszLines, -1, "UnusedStaticFunction"));
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A finding suppressed is taken out and counted, and the last run's
// count is shown beside this run's.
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
static int Also(void) { return 3; }  //noinspection UnusedStaticFunction\n");

	AssertString("\
A.cpp:3:12: warning: [UnusedStaticFunction] Gone() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
Analysed 1 files: 1 warnings, 0 for review, 2 suppressed.\n\
  UnusedStaticFunction (warning): 1, 2 suppressed\n", cText.Run(&sz));
	sz.Kill();

	cLast.Init();
	cLast.Put("UnusedStaticFunction", 3);
	sz.Init();
	cText.mcAnalysis.Print(&sz, true, &cLast);
	AssertString("\
A.cpp:3:12: warning: [UnusedStaticFunction] Gone() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
Analysed 1 files: 1 warnings, 0 for review, 2 suppressed.\n\
  UnusedStaticFunction (warning): 1, last run 3, 2 suppressed\n", sz.Text());
	sz.Kill();

	cLast.Kill();
	cLast.Init();
	cText.mcAnalysis.GetCounts(&cLast);
	AssertInt(1, cLast.Get("UnusedStaticFunction", -1));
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
  /Repo/Src/Broken.cpp\n", cText.Run(&sz));
	sz.Kill();

	sz.Init();
	cText.mcAnalysis.PrintFinding(&sz, cText.mcAnalysis.GetFinding(0), false);
	AssertString("/Repo/Src/A.cpp:1:12: warning: [UnusedStaticFunction] Unused() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n", sz.Text());
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestAnalysis(void)
{
	BeginTests();

	TestAnalysisSuppressedBy();
	TestAnalysisSuppressed();
	TestAnalysisSuppression();
	TestAnalysisRoot();

	TestStatistics();
}

