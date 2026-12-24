#include "BaseLib/FileUtil.h"
#include "BaseLib/MapStringInt.h"
#include "BaseLib/TextFile.h"
#include "InspectionLib/ChangedLines.h"
#include "InspectionLib/InspectionProfile.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A .inspections file in a folder of Output/Profile, which is emptied
// first by the test that begins with it.
//
//////////////////////////////////////////////////////////////////////////
static void WriteProfile(const char* szFolder, const char* szText)
{
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		szName;

	szName.Init(szFolder);
	szName.Append("/" INSPECTION_PROFILE_FILE);
	cFileUtil.FixSeparators(&szName);
	cFileUtil.TouchDir(szName.Text(), true);
	cFile.Init(szText);
	AssertTrue(cFile.Write(szName.Text()));
	cFile.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest file over a file that names a check decides whether it is
// on for it; a check none names is on; a file above the root isn't read.
//
//////////////////////////////////////////////////////////////////////////
void TestInspectionProfileNearest(void)
{
	CInspectionProfile	cProfile;
	CFileUtil			cFileUtil;
	CChars				szName;
	size				uiFiles;

	cFileUtil.RemoveDir("Output/Profile");
	WriteProfile("Output/Profile", "StubBody off\n");
	WriteProfile("Output/Profile/Root", "# What isn't wanted here.\nUnusedLocal off\nTodoComment off  # we use them\n\n");
	WriteProfile("Output/Profile/Root/Tools", "UnusedLocal on\r\nUnusedField off\r\n");

	cProfile.Init("Output/Profile/Root/", NULL);
	cProfile.AddFolders("Output/Profile/Root/A.cpp");
	AssertSize(1, cProfile.NumFiles());
	AssertFalse(cProfile.IsOn("UnusedLocal", "Output/Profile/Root/A.cpp"));
	AssertFalse(cProfile.IsOn("UnusedLocal", "Output/Profile/Root/Deep/Down/B.cpp"));
	AssertFalse(cProfile.IsOn("TodoComment", "Output/Profile/Root/Tools/C.cpp"));
	AssertTrue(cProfile.IsOn("UnusedLocal", "Output/Profile/Root/Tools/C.cpp"));
	AssertTrue(cProfile.IsOn("UnusedLocal", "Output/Profile/Root/Tools/Deep/D.cpp"));
	AssertFalse(cProfile.IsOn("UnusedField", "Output/Profile/Root/Tools/C.cpp"));
	AssertTrue(cProfile.IsOn("UnusedField", "Output/Profile/Root/A.cpp"));
	AssertTrue(cProfile.IsOn("StubBody", "Output/Profile/Root/A.cpp"));
	AssertTrue(cProfile.IsOn("UnusedLocal", "Output/Profile/Other/A.cpp"));

	//Whichever separator the files are named with, a folder's file is read once.
	szName.Init("Output/Profile/Root/A.cpp");
	cFileUtil.FixSeparators(&szName);
	uiFiles = cProfile.NumFiles();
	AssertFalse(cProfile.IsOn("UnusedLocal", szName.Text()));
	AssertSize(uiFiles, cProfile.NumFiles());
	szName.Kill();

	//Whether it has to be run at all: not one off at the root that no file read turns on.
	AssertTrue(cProfile.IsOnAnywhere("UnusedLocal"));
	AssertFalse(cProfile.IsOnAnywhere("TodoComment"));
	AssertTrue(cProfile.IsOnAnywhere("UnusedField"));
	AssertTrue(cProfile.IsOnAnywhere("StubBody"));
	AssertSize(2, cProfile.NumFiles());
	cProfile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file's text with a check's state set: its comments and its other lines
// stay.
//
//////////////////////////////////////////////////////////////////////////
static void AssertSetLine(const char* szExpected, const char* szText, const char* szCheck, EInspectionState eState)
{
	CChars	sz;

	sz.Init();
	AssertTrue(CInspectionProfile::SetLine(szText, szCheck, eState, &sz));
	AssertString(szExpected, sz.Text());
	sz.Kill();
}


void TestInspectionProfileSetLine(void)
{
	CChars	sz;

	AssertSetLine("UnusedLocal off\n", "", "UnusedLocal", IPS_Off);
	AssertSetLine("# Ours.\nStubBody off\nUnusedLocal off\n", "# Ours.\nStubBody off", "UnusedLocal", IPS_Off);
	AssertSetLine("# Ours.\nUnusedLocal off  # kept\nStubBody on\n", "# Ours.\nUnusedLocal on  # kept\nStubBody on\n", "UnusedLocal", IPS_Off);
	AssertSetLine("# Ours.\nStubBody off\n", "# Ours.\nUnusedLocal off  # noisy\nStubBody off\n", "UnusedLocal", IPS_On);
	AssertSetLine("UnusedLocal review\n", "", "UnusedLocal", IPS_Review);
	AssertSetLine("UnusedLocal warning  # kept\r\nStubBody off\r\n", "UnusedLocal review  # kept\r\nStubBody off\r\n", "UnusedLocal", IPS_Warning);
	AssertSetLine("UnusedLocal review", "UnusedLocal off", "UnusedLocal", IPS_Review);
	AssertSetLine("UnusedLocal off\n", "UnusedLocal warning\n", "UnusedLocal", IPS_Off);
	AssertSetLine("StubBody review\n", "UnusedLocal warning\nStubBody review\n", "UnusedLocal", IPS_On);

	sz.Init();
	AssertFalse(CInspectionProfile::SetLine("UnusedLocal off\n", "UnusedLocal", IPS_Off, &sz));
	sz.Clear();
	AssertFalse(CInspectionProfile::SetLine("StubBody off\n", "UnusedLocal", IPS_On, &sz));
	sz.Clear();
	AssertFalse(CInspectionProfile::SetLine("UnusedLocal on\n", "UnusedLocal", IPS_On, &sz));
	sz.Clear();
	AssertFalse(CInspectionProfile::SetLine("UnusedLocal review\n", "UnusedLocal", IPS_Review, &sz));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest file that names a check gives it its tier, "on" the check's
// own; a word that is no state is a line that can't be read.
//
//////////////////////////////////////////////////////////////////////////
void TestInspectionProfileState(void)
{
	CInspectionProfile	cProfile;
	CFileUtil			cFileUtil;

	cFileUtil.RemoveDir("Output/Profile");
	WriteProfile("Output/Profile/Root", "UnusedLocal review\nStubBody warning  # matters here\nTodoComment off\nUnusedField warnings\nUnusedField Review\nUnusedField review now\n");
	WriteProfile("Output/Profile/Root/Tools", "UnusedLocal on\nStubBody off\nTodoComment review\n");

	cProfile.Init("Output/Profile/Root/", NULL);
	cProfile.AddFolders("Output/Profile/Root/Tools/C.cpp");
	AssertInt(IPS_Review, cProfile.GetState("UnusedLocal", "Output/Profile/Root/A.cpp"));
	AssertInt(IPS_On, cProfile.GetState("UnusedLocal", "Output/Profile/Root/Tools/C.cpp"));
	AssertInt(IPS_Warning, cProfile.GetState("StubBody", "Output/Profile/Root/Deep/B.cpp"));
	AssertInt(IPS_Off, cProfile.GetState("StubBody", "Output/Profile/Root/Tools/C.cpp"));
	AssertInt(IPS_Review, cProfile.GetState("TodoComment", "Output/Profile/Root/Tools/C.cpp"));
	AssertInt(IPS_On, cProfile.GetState("UnusedField", "Output/Profile/Root/A.cpp"));
	AssertTrue(cProfile.IsOn("UnusedLocal", "Output/Profile/Root/A.cpp"));

	//Off at the root, a tier in a folder under it turns it on there.
	AssertTrue(cProfile.IsOnAnywhere("TodoComment"));
	cProfile.Kill();

	AssertInt(IT_Warning, CInspectionProfile::GetTier(IPS_On, IT_Warning));
	AssertInt(IT_Review, CInspectionProfile::GetTier(IPS_On, IT_Review));
	AssertInt(IT_Warning, CInspectionProfile::GetTier(IPS_Warning, IT_Review));
	AssertInt(IT_Review, CInspectionProfile::GetTier(IPS_Review, IT_Warning));
	cFileUtil.RemoveDir("Output/Profile");
}


//////////////////////////////////////////////////////////////////////////
//
// A finding's tier is what its own file's folder says.  The summary has
// both of a check's counts where it has both, else its one tier, the
// root's for a check that found nothing, and what each file sets.
//
//////////////////////////////////////////////////////////////////////////
void TestInspectionProfileFindingTier(void)
{
	CIndexedText	cText;
	CFileUtil		cFileUtil;
	CChars			sz;

	cFileUtil.RemoveDir("Output/Profile");
	WriteProfile("Output/Profile/Root", "UnusedStaticFunction review\n");
	WriteProfile("Output/Profile/Root/Tools", "UnusedStaticFunction on\n");

	cText.Init("Output/Profile/Root");
	cText.AddWritten("Output/Profile/Root/A.cpp", "static int Unused(void) { return 1; }\n");
	cText.AddWritten("Output/Profile/Root/Tools/B.cpp", "static int Unused(void) { return 2; }\n");
	AssertString("\
Tools/B.cpp:1:12: warning: [UnusedStaticFunction] Unused() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
A.cpp:1:12: note: [UnusedStaticFunction] Unused() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
Analysed 2 files: 1 warnings, 1 for review, 0 suppressed.\n\
  UnusedStaticFunction: 1 warning, 1 for review\n\
Severities set by .inspections: UnusedStaticFunction review\n", cText.Run(&sz));
	AssertSize(1, cText.mcAnalysis.NumFindings(IT_Warning));
	AssertSize(1, cText.mcAnalysis.NumFindings(IT_Review));
	AssertInt(IT_Review, cText.mcAnalysis.GetFinding(0)->eTier);
	AssertInt(IT_Warning, cText.mcAnalysis.GetFinding(1)->eTier);
	sz.Kill();
	cText.Kill();

	cText.Init("Output/Profile/Root");
	cText.AddWritten("Output/Profile/Root/A.cpp", "static int Unused(void) { return 1; }\n");
	AssertString("\
A.cpp:1:12: note: [UnusedStaticFunction] Unused() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  UnusedStaticFunction (review): 1\n\
Severities set by .inspections: UnusedStaticFunction review\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

	cText.Init("Output/Profile/Root");
	cText.AddWritten("Output/Profile/Root/A.cpp", "int Used(void) { return 1; }\n");
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  UnusedStaticFunction (review): 0\n\
Severities set by .inspections: UnusedStaticFunction review\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
	cFileUtil.RemoveDir("Output/Profile");
}


//////////////////////////////////////////////////////////////////////////
//
// A run leaves a turned-off check's findings out, and its count when no
// file turns it on; the summary names what each file turns off, and a
// line that names no check or says no state.  A run over a change says
// which checks the change turned off or set for review.
//
//////////////////////////////////////////////////////////////////////////
void TestInspectionProfileRun(void)
{
	CIndexedText	cText;
	CChangedLines	cChanged;
	CFileUtil		cFileUtil;
	CMapStringInt	cCounts;
	CChars			sz;

	cFileUtil.RemoveDir("Output/Profile");
	WriteProfile("Output/Profile/Root", "UnusedStaticFunction off\nNoSuchCheck off\nUnusedStaticFunction maybe\n");
	WriteProfile("Output/Profile/Root/Tools", "UnusedStaticFunction on\n");

	cText.Init("Output/Profile/Root");
	cText.AddWritten("Output/Profile/Root/A.cpp", "static int Unused(void) { return 1; }\n");
	cText.AddWritten("Output/Profile/Root/Tools/B.cpp", "static int Unused(void) { return 2; }\n");
	AssertString("\
Tools/B.cpp:1:12: warning: [UnusedStaticFunction] Unused() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
Analysed 2 files: 1 warnings, 0 for review, 0 suppressed.\n\
  UnusedStaticFunction (warning): 1\n\
Turned off by .inspections: UnusedStaticFunction\n\
.inspections:2:1: warning: NoSuchCheck is no check of Analyse's.\n\
.inspections:3:1: warning: a line is a check's name and on, off, warning or review.\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

	cFileUtil.RemoveDir("Output/Profile/Root/Tools");
	WriteProfile("Output/Profile/Root", "UnusedStaticFunction off\n");
	cChanged.Init();
	cChanged.AddWholeFile("Output/Profile/Root", ".inspections");
	cText.Init("Output/Profile/Root");
	cText.SetChanged(&cChanged);
	cText.AddWritten("Output/Profile/Root/A.cpp", "static int Unused(void) { return 1; }\n");
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
On the changed lines: 0 findings, shown above.\n\
Turned off by .inspections: UnusedStaticFunction\n\
This change turns off: UnusedStaticFunction (.inspections).\n", cText.Run(&sz));
	sz.Kill();
	cCounts.Init();
	cText.mcAnalysis.GetCounts(&cCounts);
	AssertInt(-1, cCounts.Get("UnusedStaticFunction"));
	cCounts.Kill();
	cText.Kill();
	cChanged.Kill();

	WriteProfile("Output/Profile/Root", "# Ours.\nUnusedStaticFunction review\n");
	cChanged.Init();
	cChanged.AddWholeFile("Output/Profile/Root", ".inspections");
	cText.Init("Output/Profile/Root");
	cText.SetChanged(&cChanged);
	cText.AddWritten("Output/Profile/Root/A.cpp", "int Used(void) { return 1; }\n");
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
On the changed lines: 0 findings, shown above.\n\
  UnusedStaticFunction (review): 0\n\
Severities set by .inspections: UnusedStaticFunction review\n\
This change sets for review: UnusedStaticFunction (.inspections).\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
	cChanged.Kill();
	cFileUtil.RemoveDir("Output/Profile");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestInspectionProfile(void)
{
	BeginTests();

	TestInspectionProfileNearest();
	TestInspectionProfileState();
	TestInspectionProfileSetLine();
	TestInspectionProfileFindingTier();
	TestInspectionProfileRun();

	TestStatistics();
}

