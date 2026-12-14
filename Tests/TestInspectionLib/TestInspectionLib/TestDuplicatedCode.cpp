#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "InspectionLib/DuplicatedCode.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// Two functions in two files with the same body but for their locals'
// names: a finding at each, naming the other.  A body under
// DUPLICATED_CODE_MINIMUM_TOKENS isn't one.
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCodeWholeBodies(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "DuplicatedCode");
	cText.Add("A.cpp", "\
int Total(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	for (int i = 0; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 2;\n\
	}\n\
	return iSum;\n\
}\n\
int Small(int i) { return i + 1; }\n");
	cText.Add("B.cpp", "\
int Add(int* piData, int n)\n\
{\n\
	int iResult = 0;\n\
	for (int j = 0; j < n; j++)\n\
	{\n\
		iResult += piData[j] * 2;\n\
	}\n\
	return iResult;\n\
}\n\
int Tiny(int k) { return k + 1; }\n");

	AssertString("\
A.cpp:1:1: warning: [DuplicatedCode] Total's body is the same as Add (B.cpp:1).  Keep one and call it from the others.\n\
B.cpp:1:1: warning: [DuplicatedCode] Add's body is the same as Total (A.cpp:1).  Keep one and call it from the others.\n\
Analysed 2 files: 2 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A run of six statements written again in three functions, among other
// statements: a finding at the run's first statement in each, the runs
// inside it not reported.  A copy whose locals don't rename one for one,
// and one that uses a member where the others use a local, aren't the
// same.
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCodeRuns(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "DuplicatedCode");
	cText.Add("A.cpp", "\
struct SBox { int x; int y; };\n\
void Print(int);\n\
void Start(void);\n\
void First(SBox* psBox, int iWidth)\n\
{\n\
	Start();\n\
	int x = psBox->x;\n\
	int y = psBox->y;\n\
	if (x > iWidth)\n\
	{\n\
		x = iWidth;\n\
	}\n\
	Print(x + y);\n\
	Print(y);\n\
}\n\
void Second(SBox* psOther, int iMost)\n\
{\n\
	int a = psOther->x;\n\
	int b = psOther->y;\n\
	if (a > iMost)\n\
	{\n\
		a = iMost;\n\
	}\n\
	Print(a + b);\n\
	Print(b);\n\
	Print(2);\n\
}\n\
void Third(SBox* ps, int w)\n\
{\n\
	Print(3);\n\
	Print(4);\n\
	int p = ps->x;\n\
	int q = ps->y;\n\
	if (p > w)\n\
	{\n\
		p = w;\n\
	}\n\
	Print(p + q);\n\
	Print(q);\n\
}\n\
void Crossed(SBox* ps, int w)\n\
{\n\
	int p = ps->x;\n\
	int q = ps->y;\n\
	if (p > w)\n\
	{\n\
		q = w;\n\
	}\n\
	Print(p + q);\n\
	Print(q);\n\
}\n\
int x;\n\
void Member(SBox* ps, int w)\n\
{\n\
	int p = ps->x;\n\
	int q = ps->y;\n\
	if (x > w)\n\
	{\n\
		p = w;\n\
	}\n\
	Print(p + q);\n\
	Print(q);\n\
}\n");

	AssertString("\
A.cpp:7:2: warning: [DuplicatedCode] These 6 statements of First are also in Second (A.cpp:18) and 1 other place.  Extract them into a function and call it in each place (Extract Method).\n\
A.cpp:18:2: warning: [DuplicatedCode] These 6 statements of Second are also in First (A.cpp:7) and 1 other place.  Extract them into a function and call it in each place (Extract Method).\n\
A.cpp:32:2: warning: [DuplicatedCode] These 6 statements of Third are also in First (A.cpp:7) and 1 other place.  Extract them into a function and call it in each place (Extract Method).\n\
Analysed 1 files: 3 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A literal may be another of its kind (AnalysisPlan.txt question 2),
// unless literals aren't free (SetLiteralsFree(false)), or a place is a
// test's (question 3), when it must be the same.  A run's declarations that
// initialise nothing and its locals' calls with no arguments (sz.Kill())
// don't count to its six statements.
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCodeLiterals(void)
{
	CIndexedText	cText;
	CChars			sz;
	const char*		szSource;

	szSource = "\
struct SText { void Init(void); void Kill(void); void Add(const char* sz); };\n\
void Use(SText* ps);\n\
void Hello(void)\n\
{\n\
	SText	sz;\n\
	SText	szOther;\n\
	sz.Init();\n\
	sz.Add(\"Hello\");\n\
	sz.Add(\", \");\n\
	sz.Add(\"world\");\n\
	sz.Add(\"!\");\n\
	Use(&sz);\n\
	sz.Kill();\n\
}\n\
void Goodbye(void)\n\
{\n\
	SText	szText;\n\
	SText	szOther;\n\
	szText.Init();\n\
	szText.Add(\"Goodbye\");\n\
	szText.Add(\", \");\n\
	szText.Add(\"world\");\n\
	szText.Add(\"!\");\n\
	Use(&szText);\n\
	szText.Kill();\n\
}\n\
void Tidy(void)\n\
{\n\
	SText	sz1;\n\
	SText	sz2;\n\
	SText	sz3;\n\
	sz1.Init();\n\
	sz2.Init();\n\
	sz3.Init();\n\
	sz1.Kill();\n\
	sz2.Kill();\n\
	sz3.Kill();\n\
}\n\
void Clean(void)\n\
{\n\
	SText	szA;\n\
	SText	szB;\n\
	SText	szC;\n\
	szA.Init();\n\
	szB.Init();\n\
	szC.Init();\n\
	szA.Kill();\n\
	szB.Kill();\n\
	szC.Kill();\n\
}\n";

	cText.Init(NULL, "DuplicatedCode");
	((CDuplicatedCode*)cText.mcAnalysis.GetInspection("DuplicatedCode"))->SetLiteralsFree(false);
	cText.Add("A.cpp", szSource);
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

	cText.Init(NULL, "DuplicatedCode");
	cText.Add("Tests/A.cpp", szSource);
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

	cText.Init(NULL, "DuplicatedCode");
	cText.Add("A.cpp", szSource);
	AssertString("\
A.cpp:3:1: warning: [DuplicatedCode] Hello's body is the same as Goodbye (A.cpp:15).  Keep one and call it from the others.\n\
A.cpp:15:1: warning: [DuplicatedCode] Goodbye's body is the same as Hello (A.cpp:3).  Keep one and call it from the others.\n\
Analysed 1 files: 2 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A usage text's lines, calls given literals only: while literals are
// free they are any text's, so two usages aren't copies; with literals
// that must be the same, the same text written twice is.
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCodeLiteralCalls(void)
{
	CIndexedText	cText;
	CChars			sz;
	const char*		szSource;

	szSource = "\
int printf(const char* szFormat, ...);\n\
void Usage(void)\n\
{\n\
	printf(\"tool -a <file>\\n\");\n\
	printf(\"  Reads the file.\\n\");\n\
	printf(\"  Writes it again.\\n\");\n\
	printf(\"tool -b <file> <n>\\n\");\n\
	printf(\"  Reads the file %d times.\\n\", 2);\n\
	printf(\"  Writes nothing.\\n\");\n\
}\n\
void OtherUsage(void)\n\
{\n\
	printf(\"other -c\\n\");\n\
	printf(\"  Counts.\\n\");\n\
	printf(\"  Prints the count.\\n\");\n\
	printf(\"other -d <name>\\n\");\n\
	printf(\"  Deletes %s.\\n\", \"name\");\n\
	printf(\"  Says so.\\n\");\n\
}\n\
void SameUsage(void)\n\
{\n\
	printf(\"tool -a <file>\\n\");\n\
	printf(\"  Reads the file.\\n\");\n\
	printf(\"  Writes it again.\\n\");\n\
	printf(\"tool -b <file> <n>\\n\");\n\
	printf(\"  Reads the file %d times.\\n\", 2);\n\
	printf(\"  Writes nothing.\\n\");\n\
}\n";

	cText.Init(NULL, "DuplicatedCode");
	cText.Add("A.cpp", szSource);
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

	cText.Init(NULL, "DuplicatedCode");
	((CDuplicatedCode*)cText.mcAnalysis.GetInspection("DuplicatedCode"))->SetLiteralsFree(false);
	cText.Add("A.cpp", szSource);
	AssertString("\
A.cpp:2:1: warning: [DuplicatedCode] Usage's body is the same as SameUsage (A.cpp:20).  Keep one and call it from the others.\n\
A.cpp:20:1: warning: [DuplicatedCode] SameUsage's body is the same as Usage (A.cpp:2).  Keep one and call it from the others.\n\
Analysed 1 files: 2 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A //noinspection DuplicatedCode comment above one copy keeps its
// finding out; the other's stays.
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCodeSuppressed(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "DuplicatedCode");
	cText.Add("A.cpp", "\
int Total(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	for (int i = 0; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 2;\n\
	}\n\
	return iSum;\n\
}\n\
//noinspection DuplicatedCode\n\
int Add(int* piData, int n)\n\
{\n\
	int iResult = 0;\n\
	for (int j = 0; j < n; j++)\n\
	{\n\
		iResult += piData[j] * 2;\n\
	}\n\
	return iResult;\n\
}\n");

	AssertString("\
A.cpp:1:1: warning: [DuplicatedCode] Total's body is the same as Add (A.cpp:11).  Keep one and call it from the others.\n\
Analysed 1 files: 1 warnings, 0 for review, 1 suppressed.\n\
  DuplicatedCode (warning): 1, 1 suppressed\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCode(void)
{
	BeginTests();

	TestDuplicatedCodeWholeBodies();
	TestDuplicatedCodeRuns();
	TestDuplicatedCodeLiterals();
	TestDuplicatedCodeLiteralCalls();
	TestDuplicatedCodeSuppressed();

	TestStatistics();
}
