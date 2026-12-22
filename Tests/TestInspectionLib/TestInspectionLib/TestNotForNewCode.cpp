#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "TestLib/Assert.h"
#include "InspectionLib/ChangedLines.h"
#include "IndexText.h"


//The test's file: CMapStringInt and CSetString used on lines 4, 7 and 8, CHashMapString on line 9.
#define NOT_FOR_NEW_CODE_SOURCE "\
class CMapStringInt { public: int i; };\n\
class CSetString { public: int i; };\n\
class CHashMapString { public: int i; };\n\
CMapStringInt	gcOld;\n\
void Make(void)\n\
{\n\
	CMapStringInt	cNames;\n\
	CSetString		cSet;\n\
	CHashMapString	cNew;\n\
}\n"


//////////////////////////////////////////////////////////////////////////
//
// Lines 7 to 9 changed: the CMapStringInt and CSetString declared there
// are reported, naming what to use; the global on line 4, unchanged, and
// CHashMapString aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestNotForNewCodeChanged(void)
{
	CIndexedText	cText;
	CChangedLines	cChanged;
	CFileUtil		cFileUtil;
	CChars			szFolder;
	CChars			sz;

	szFolder.Init();
	cFileUtil.CurrentDirectory(&szFolder);
	cChanged.Init();
	cChanged.AddDiff(szFolder.Text(), "\
diff --git a/A.cpp b/A.cpp\n\
--- a/A.cpp\n\
+++ b/A.cpp\n\
@@ -7,0 +7,3 @@\n\
+	CMapStringInt	cNames;\n\
+	CSetString		cSet;\n\
+	CHashMapString	cNew;\n");

	cText.Init(NULL, "NotForNewCode");
	cText.Add("A.cpp", NOT_FOR_NEW_CODE_SOURCE);
	cText.SetChanged(&cChanged);

	AssertString("\
A.cpp:7:2: note: [NotForNewCode] CMapStringInt is not for new code (BaseLib's Choosing a Collection): use a CHashMapString.\n\
A.cpp:8:2: note: [NotForNewCode] CSetString is not for new code (BaseLib's Choosing a Collection): use a CHashSetString.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
On the changed lines: 2 findings, shown above.\n\
  NotForNewCode (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
	cChanged.Kill();
	szFolder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A run without changed lines (the IDE's Analyse Solution, or
// hcp65index -analyse without -changed): nothing reported.
//
//////////////////////////////////////////////////////////////////////////
void TestNotForNewCodeWholeRun(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "NotForNewCode");
	cText.Add("A.cpp", NOT_FOR_NEW_CODE_SOURCE);

	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  NotForNewCode (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNotForNewCode(void)
{
	BeginTests();

	TestNotForNewCodeChanged();
	TestNotForNewCodeWholeRun();

	TestStatistics();
}

