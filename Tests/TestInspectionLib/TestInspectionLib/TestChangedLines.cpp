#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "TestLib/Assert.h"
#include "InspectionLib/ChangedLines.h"
#include "IndexText.h"


//A "git diff -U0" of three files: src/A.cpp changed in three hunks (line 3 replaced, two lines added after line 10,
//three removed after line 20), B.cpp deleted, C.cpp added.
#define CHANGED_LINES_DIFF "\
diff --git a/src/A.cpp b/src/A.cpp\n\
index 1111111..2222222 100644\n\
--- a/src/A.cpp\n\
+++ b/src/A.cpp\n\
@@ -3 +3 @@ void A(void)\n\
-	int	i;\n\
+	int	j;\n\
@@ -10,0 +11,2 @@ void A(void)\n\
+	j = 1;\n\
+	j++;\n\
@@ -20,3 +21,0 @@ void A(void)\n\
-	a;\n\
-	b;\n\
-	c;\n\
diff --git a/B.cpp b/B.cpp\n\
deleted file mode 100644\n\
index 3333333..0000000\n\
--- a/B.cpp\n\
+++ /dev/null\n\
@@ -1,2 +0,0 @@\n\
-int b;\n\
-int c;\n\
diff --git a/C.cpp b/C.cpp\n\
new file mode 100644\n\
index 0000000..4444444\n\
--- /dev/null\n\
+++ b/C.cpp\n\
@@ -0,0 +1,3 @@\n\
+int x;\n\
+int y;\n\
+int z;\n"


//////////////////////////////////////////////////////////////////////////
//
// A diff's hunks read as lines from 0: a line replaced, lines added, a
// hunk that only removes (the line above it), a file deleted (none), a
// file added (all its lines), a file git doesn't track (every line), and
// the files named with either separator.
//
//////////////////////////////////////////////////////////////////////////
void TestChangedLinesDiff(void)
{
	CChangedLines	cChanged;

	cChanged.Init();
	cChanged.AddDiff("Repo", CHANGED_LINES_DIFF);
	cChanged.AddWholeFile("Repo", "src/D.cpp");

	AssertSize(3, cChanged.NumFiles());
	AssertFalse(cChanged.GetFile(0)->bWhole);
	AssertSize(3, cChanged.GetFile(0)->asRanges.NumElements());
	AssertTrue(cChanged.GetFile(2)->bWhole);

	AssertFalse(cChanged.IsChanged("Repo/src/A.cpp", 1));
	AssertTrue(cChanged.IsChanged("Repo/src/A.cpp", 2));
	AssertTrue(cChanged.IsChanged("Repo\\src\\A.cpp", 2));
	AssertFalse(cChanged.IsChanged("Repo/src/A.cpp", 3));
	AssertFalse(cChanged.IsChanged("Repo/src/A.cpp", 9));
	AssertTrue(cChanged.IsChanged("Repo/src/A.cpp", 10));
	AssertTrue(cChanged.IsChanged("Repo/src/A.cpp", 11));
	AssertFalse(cChanged.IsChanged("Repo/src/A.cpp", 12));
	AssertFalse(cChanged.IsChanged("Repo/src/A.cpp", 19));
	AssertTrue(cChanged.IsChanged("Repo/src/A.cpp", 20));
	AssertFalse(cChanged.IsChanged("Repo/src/A.cpp", 21));

	AssertFalse(cChanged.IsChanged("Repo/B.cpp", 0));
	AssertTrue(cChanged.IsChanged("Repo/C.cpp", 0));
	AssertTrue(cChanged.IsChanged("Repo/C.cpp", 2));
	AssertFalse(cChanged.IsChanged("Repo/C.cpp", 3));
	AssertTrue(cChanged.IsChanged("Repo/src/D.cpp", 0));
	AssertTrue(cChanged.IsChanged("Repo/src/D.cpp", 500));
	AssertFalse(cChanged.IsChanged("Repo/A.cpp", 2));
	AssertFalse(cChanged.IsChanged("Other/src/A.cpp", 2));

	cChanged.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An analysis with changed lines: two findings, only the one on a changed
// line printed, then how many there were on them; the summary still
// counts both.
//
//////////////////////////////////////////////////////////////////////////
void TestChangedLinesAnalysis(void)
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
@@ -9 +9 @@\n\
-	psB = 0;\n\
+	psB = (SB*)malloc(sizeof(SB));\n");

	cText.Init(NULL, "MallocObject");
	cText.Add("A.cpp", "\
void* malloc(unsigned long long uiSize);\n\
struct SB { int i; };\n\
SB* psA;\n\
SB* psB;\n\
void Make(void)\n\
{\n\
	psA = (SB*)malloc(sizeof(SB));\n\
\n\
	psB = (SB*)malloc(sizeof(SB));\n\
}\n");
	cText.SetChanged(&cChanged);

	AssertString("\
A.cpp:9:2: note: [MallocObject] Make allocates one SB with a cast and its size, as NewMalloc<SB>() (BaseLib/ConstructorCall.h) does, which also zeroes it and runs its constructor.  Call it.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
On the changed lines: 1 finding, shown above.\n\
  MallocObject (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
	cChanged.Kill();
	szFolder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChangedLines(void)
{
	BeginTests();

	TestChangedLinesDiff();
	TestChangedLinesAnalysis();

	TestStatistics();
}

