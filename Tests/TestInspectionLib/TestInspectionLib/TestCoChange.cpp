/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestInspectionLib

Codaphela TestInspectionLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestInspectionLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestInspectionLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "TestLib/Assert.h"
#include "InspectionLib/ChangeHistory.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A commit changing szFirst's line in szFirstFile and, if szSecond isn't
// NULL, szSecond's in szSecondFile, as "git log -p -U0" writes it
// (CChangeHistory::AddLogArguments).
//
//////////////////////////////////////////////////////////////////////////
static void AddCommit(CChars* pszLog, const char* szFirstFile, const char* szFirst, const char* szSecondFile, const char* szSecond)
{
	pszLog->Append("commit\n\n");
	pszLog->AppendList("diff --git a/", szFirstFile, " b/", szFirstFile, "\nindex 1111111..2222222 100644\n--- a/", szFirstFile, "\n+++ b/", szFirstFile, "\n", NULL);
	pszLog->AppendList("@@ -3 +3 @@ void ", szFirst, "(void)\n-	iCount = 1;\n+	iCount = 2;\n", NULL);
	if (szSecond != NULL)
	{
		pszLog->AppendList("diff --git a/", szSecondFile, " b/", szSecondFile, "\nindex 1111111..2222222 100644\n--- a/", szSecondFile, "\n+++ b/", szSecondFile, "\n", NULL);
		pszLog->AppendList("@@ -3 +3 @@ void ", szSecond, "(void)\n-	iCount = 1;\n+	iCount = 2;\n", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The log the checks' runs read: CA::Go and CB::Run changed together 5
// times of 6, CA::Load and CB::Run 5 (Load starts an object's life), CA::Call
// and CB::Called 5 (one calls the other), CA::Rare and CB::Rare once.
//
//////////////////////////////////////////////////////////////////////////
static void MakeLog(CChars* pszLog)
{
	int		i;

	pszLog->Init();
	for (i = 0; i < 5; i++)
	{
		AddCommit(pszLog, "A.cpp", "CA::Go", "B.cpp", "CB::Run");
		AddCommit(pszLog, "A.cpp", "CA::Load", "B.cpp", "CB::Run");
		AddCommit(pszLog, "A.cpp", "CA::Call", "B.cpp", "CB::Called");
	}
	AddCommit(pszLog, "A.cpp", "CA::Go", NULL, NULL);
	AddCommit(pszLog, "A.cpp", "CA::Rare", "B.cpp", "CB::Rare");
}


//////////////////////////////////////////////////////////////////////////
//
// A stand-in for RunGit: MakeLog's text, whatever the repository.
//
//////////////////////////////////////////////////////////////////////////
static bool RunMadeGit(const char* szDirectory, CArrayChars* paszArguments, CChars* pszOutput, CChars* pszErrors)
{
	CChars	szLog;

	MakeLog(&szLog);
	pszOutput->Append(szLog);
	szLog.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each commit's functions, by its hunks' headers, and each pair's commits.
//
//////////////////////////////////////////////////////////////////////////
void TestChangeHistoryRead(void)
{
	CChangeHistory	cHistory;
	CChars			szLog;
	int32			iGo;
	int32			iRun;

	MakeLog(&szLog);
	cHistory.Init();
	cHistory.AddLog(szLog.Text());
	AssertSize(17, cHistory.NumCommits());
	AssertSize(7, cHistory.NumFunctions());
	iGo = cHistory.Find("CA::Go");
	iRun = cHistory.Find("CB::Run");
	AssertTrue(iGo >= 0);
	AssertTrue(iRun >= 0);
	AssertInt(-1, cHistory.Find("CA::Missing"));
	AssertInt(6, cHistory.GetChanges((size)iGo));
	AssertInt(10, cHistory.GetChanges((size)iRun));
	AssertInt(5, cHistory.GetTogether((size)iGo, (size)iRun));
	AssertInt(5, cHistory.GetTogether((size)iRun, (size)iGo));
	AssertSize(4, cHistory.NumPairs());
	cHistory.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A hunk that adds a function below another (comments, then the function)
// is the new function's, not the header's; a hunk in a function is the
// header's; a deleted file's hunks are no function's.
//
//////////////////////////////////////////////////////////////////////////
void TestChangeHistoryAddedFunction(void)
{
	CChangeHistory	cHistory;

	cHistory.Init();
	cHistory.AddLog("\
commit\n\
\n\
diff --git a/A.cpp b/A.cpp\n\
--- a/A.cpp\n\
+++ b/A.cpp\n\
@@ -10,0 +11,8 @@ void CA::Go(void)\n\
+\n\
+//////////\n\
+// Added.\n\
+//////////\n\
+void CA::Added(int iCount)\n\
+{\n\
+	iCount++;\n\
+}\n\
@@ -20 +28 @@ int CA::Other(void)\n\
-	return 1;\n\
+	return 2;\n\
diff --git a/Gone.cpp b/Gone.cpp\n\
--- a/Gone.cpp\n\
+++ /dev/null\n\
@@ -1,3 +0,0 @@ void CGone::Went(void)\n\
-void CGone::Went(void)\n\
-{\n\
-}\n");
	AssertSize(1, cHistory.NumCommits());
	AssertSize(2, cHistory.NumFunctions());
	AssertInt(-1, cHistory.Find("CA::Go"));
	AssertTrue(cHistory.Find("CA::Added") >= 0);
	AssertTrue(cHistory.Find("CA::Other") >= 0);
	AssertInt(-1, cHistory.Find("CGone::Went"));
	cHistory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function's first line gives its scoped name; a declaration, an
// indented line and a name with no scope give none.
//
//////////////////////////////////////////////////////////////////////////
void TestChangeHistoryDefinedName(void)
{
	size	uiStart;
	size	uiLength;

	AssertTrue(CChangeHistory::ReadDefinedName("void CA::Go(int i)", 18, &uiStart, &uiLength));
	AssertSize(5, uiStart);
	AssertSize(6, uiLength);
	AssertTrue(CChangeHistory::ReadDefinedName("CA::~CA()", 9, &uiStart, &uiLength));
	AssertSize(0, uiStart);
	AssertSize(7, uiLength);
	AssertFalse(CChangeHistory::ReadDefinedName("void CA::Go(int i);", 19, &uiStart, &uiLength));
	AssertFalse(CChangeHistory::ReadDefinedName("	x = CA::Go(1)", 14, &uiStart, &uiLength));
	AssertFalse(CChangeHistory::ReadDefinedName("static void Go(void)", 20, &uiStart, &uiLength));
	AssertFalse(CChangeHistory::ReadDefinedName("int iCount;", 11, &uiStart, &uiLength));
}


//////////////////////////////////////////////////////////////////////////
//
// CA::Go and CB::Run, changed together 5 times and not calling each
// other, are reported; not CA::Load (its object's life), not CA::Call
// (it calls CB::Called), not CA::Rare (once).
//
//////////////////////////////////////////////////////////////////////////
void TestCoChangeFound(void)
{
	CIndexedText	cText;
	CArrayChars		aszRepositories;
	CChars			sz;

	cText.Init(NULL, "CoChange");
	cText.AddWritten("Output/CoChange/A.cpp", "\
class CB { public: void Run(void); void Called(void); void Rare(void); };\n\
class CA { public: CB* pcB; void Go(void); void Load(void); void Call(void); void Rare(void); };\n\
void CA::Go(void)\n\
{\n\
}\n\
void CA::Load(void)\n\
{\n\
}\n\
void CA::Call(void)\n\
{\n\
	pcB->Called();\n\
}\n\
void CA::Rare(void)\n\
{\n\
}\n\
void CB::Run(void)\n\
{\n\
}\n\
void CB::Called(void)\n\
{\n\
}\n\
void CB::Rare(void)\n\
{\n\
}\n");
	aszRepositories.Init();
	aszRepositories.Add("Output/CoChange");
	cText.mcAnalysis.SetHistory(RunMadeGit, &aszRepositories);
	aszRepositories.Kill();

	AssertString("\
Output/CoChange/A.cpp:3:1: note: [CoChange] CA::Go changed in the same commits as CB::Run (A.cpp:16) 5 times, of the 6 commits that changed it, and they don't call each other: what they share is written in each.  Keep it in one place they all use (a table, a function).\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  CoChange (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Without the history (CAnalysis::SetHistory not called) nothing is
// reported.
//
//////////////////////////////////////////////////////////////////////////
void TestCoChangeNoHistory(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "CoChange");
	cText.AddWritten("Output/CoChange/A.cpp", "\
class CA { public: void Go(void); };\n\
void CA::Go(void)\n\
{\n\
}\n");
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  CoChange (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCoChange(void)
{
	BeginTests();

	TestChangeHistoryRead();
	TestChangeHistoryAddedFunction();
	TestChangeHistoryDefinedName();
	TestCoChangeFound();
	TestCoChangeNoHistory();

	TestStatistics();
}

