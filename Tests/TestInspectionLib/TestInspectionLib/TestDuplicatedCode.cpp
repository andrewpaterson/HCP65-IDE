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
// A literal may be another of its kind, unless literals aren't free
// (SetLiteralsFree(false)), or a place is a test's, when it must be the
// same (both the user's rulings).  A run's declarations that initialise
// nothing and its locals' calls with no arguments (sz.Kill()) don't count
// to its six statements.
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
A.cpp:3:1: warning: [DuplicatedCode] Hello's body is the same as Goodbye (A.cpp:15).  Keep one and call it from the others.  One literal differs, \"Hello\" here and \"Goodbye\" there.\n\
A.cpp:15:1: warning: [DuplicatedCode] Goodbye's body is the same as Hello (A.cpp:3).  Keep one and call it from the others.  One literal differs, \"Goodbye\" here and \"Hello\" there.\n\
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
// Two switches, each a table setting a local to a value by case: while
// literals are free every such table is any other (the switch, and its
// lines, are boilerplate then), so they aren't a copy
// (CIRDivisionPasses::LeavesRemainder and PNGReadHeader, 2026-12-15).
// With literals that must be the same, the same table twice still is.
// A switch that does more than set a local by case is a copy as before,
// its break;s counted (TestDuplicatedCodeSwitchCopy).
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCodeTables(void)
{
	CIndexedText	cText;
	CChars			sz;
	const char*		szSource;

	szSource = "\
bool Width(int iBits)\n\
{\n\
	int iWidth;\n\
	switch (iBits)\n\
	{\n\
	case 8:		iWidth = 1;		break;\n\
	case 16:	iWidth = 2;		break;\n\
	case 32:	iWidth = 4;		break;\n\
	case 64:	iWidth = 8;		break;\n\
	case 128:	iWidth = 16;	break;\n\
	default:	return false;\n\
	}\n\
	return iWidth > 2;\n\
}\n\
bool Samples(int iColour)\n\
{\n\
	int iSamples;\n\
	switch (iColour)\n\
	{\n\
	case 0:		iSamples = 1;	break;\n\
	case 2:		iSamples = 3;	break;\n\
	case 3:		iSamples = 1;	break;\n\
	case 4:		iSamples = 2;	break;\n\
	case 6:		iSamples = 4;	break;\n\
	default:	return false;\n\
	}\n\
	return iSamples != 3;\n\
}\n\
bool SameWidth(int iSize)\n\
{\n\
	int iBytes;\n\
	switch (iSize)\n\
	{\n\
	case 8:		iBytes = 1;		break;\n\
	case 16:	iBytes = 2;		break;\n\
	case 32:	iBytes = 4;		break;\n\
	case 64:	iBytes = 8;		break;\n\
	case 128:	iBytes = 16;	break;\n\
	default:	return false;\n\
	}\n\
	return iBytes > 2;\n\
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
A.cpp:1:1: warning: [DuplicatedCode] Width's body is the same as SameWidth (A.cpp:29).  Keep one and call it from the others.\n\
A.cpp:29:1: warning: [DuplicatedCode] SameWidth's body is the same as Width (A.cpp:1).  Keep one and call it from the others.\n\
Analysed 1 files: 2 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two switches that write a value through a pointer by case, copied: not
// tables (they do more than set a local), so their break;s count and
// they are a copy (Sound.cpp's ConvertSampleFromFloat and the image
// resampler's FromFloat).
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCodeSwitchCopy(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "DuplicatedCode");
	cText.Add("A.cpp", "\
void Write(void* pv, int eType, double f)\n\
{\n\
	switch (eType)\n\
	{\n\
	case 1:\n\
		*((char*)pv) = (char)f;\n\
		break;\n\
	case 2:\n\
		*((short*)pv) = (short)f;\n\
		break;\n\
	case 3:\n\
		*((int*)pv) = (int)f;\n\
		break;\n\
	case 4:\n\
		*((float*)pv) = (float)f;\n\
		break;\n\
	}\n\
}\n");
	cText.Add("B.cpp", "\
void Put(void* pvDest, int iKind, double fValue)\n\
{\n\
	switch (iKind)\n\
	{\n\
	case 1:\n\
		*((char*)pvDest) = (char)fValue;\n\
		break;\n\
	case 2:\n\
		*((short*)pvDest) = (short)fValue;\n\
		break;\n\
	case 3:\n\
		*((int*)pvDest) = (int)fValue;\n\
		break;\n\
	case 4:\n\
		*((float*)pvDest) = (float)fValue;\n\
		break;\n\
	}\n\
}\n");

	AssertString("\
A.cpp:1:1: warning: [DuplicatedCode] Write's body is the same as Put (B.cpp:1).  Keep one and call it from the others.\n\
B.cpp:1:1: warning: [DuplicatedCode] Put's body is the same as Write (A.cpp:1).  Keep one and call it from the others.\n\
Analysed 2 files: 2 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A run with boilerplate in it (a declaration that sets nothing) is one
// run: the chain of windows steps over it, as no window starts there
// (CDuplicatedCode::NextCounted).  Its count leaves the boilerplate out.
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCodeRunOverBoilerplate(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "DuplicatedCode");
	cText.Add("A.cpp", "\
int Sum(int* aiValues, int iCount, int iScale)\n\
{\n\
	int iFirst = aiValues[0] * iScale;\n\
	int iSecond = aiValues[1] * iScale;\n\
	int iThird = aiValues[2] * iScale;\n\
	int iFourth = aiValues[3] * iScale;\n\
	int iTotal;\n\
	iTotal = iFirst + iSecond;\n\
	iTotal += iThird * iFourth;\n\
	iTotal -= iCount * iScale;\n\
	iTotal ^= iFirst - iFourth;\n\
	return iTotal + iSecond;\n\
}\n");
	cText.Add("B.cpp", "\
int Mix(int* piData, int n, int iFactor)\n\
{\n\
	int iA = piData[0] * iFactor;\n\
	int iB = piData[1] * iFactor;\n\
	int iC = piData[2] * iFactor;\n\
	int iD = piData[3] * iFactor;\n\
	int iAll;\n\
	iAll = iA + iB;\n\
	iAll += iC * iD;\n\
	iAll -= n * iFactor;\n\
	iAll ^= iA - iD;\n\
	printf(\"%d\", iAll);\n\
	return iAll - iB;\n\
}\n");

	AssertString("\
A.cpp:3:2: warning: [DuplicatedCode] These 8 statements of Sum are also in Mix (B.cpp:3).  Extract them into a function and call it in each place (Extract Method).\n\
B.cpp:3:2: warning: [DuplicatedCode] These 8 statements of Mix are also in Sum (A.cpp:3).  Extract them into a function and call it in each place (Extract Method).\n\
Analysed 2 files: 2 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A //noinspection DuplicatedCode comment above one of two copies keeps
// both findings out: what isn't a copy one way isn't the other way.  With
// three copies, the other two are still each other's.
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
Analysed 1 files: 0 warnings, 0 for review, 2 suppressed.\n\
  DuplicatedCode (warning): 0, 2 suppressed\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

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
}\n\
int Sum(int* piItems, int iItems)\n\
{\n\
	int iAll = 0;\n\
	for (int k = 0; k < iItems; k++)\n\
	{\n\
		iAll += piItems[k] * 2;\n\
	}\n\
	return iAll;\n\
}\n");

	AssertString("\
A.cpp:1:1: warning: [DuplicatedCode] Total's body is the same as Add (A.cpp:11) and 1 other place.  Keep one and call it from the others.\n\
A.cpp:20:1: warning: [DuplicatedCode] Sum's body is the same as Total (A.cpp:1) and 1 other place.  Keep one and call it from the others.\n\
Analysed 1 files: 2 warnings, 0 for review, 1 suppressed.\n\
  DuplicatedCode (warning): 2, 1 suppressed\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Merge Duplicates for each finding, of the copies with its own literals or
// that two parameters would do for (a literal that differs the same way in
// two places is one): each copy named by its key, a copy a comment keeps
// and one with three others in none.  A run's says where it is in each
// body.
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCodeFixes(void)
{
	CIndexedText		cText;
	CChars				sz;
	SInspectionFinding*	psFinding;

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
int Sum(int* aiValues, int iCount, bool bUnused)\n\
{\n\
	int iSum = 0;\n\
	for (int i = 0; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 2;\n\
	}\n\
	return iSum;\n\
}\n\
int Triple(int* aiValues, int iCount)\n\
{\n\
	int iSum = 1;\n\
	for (int i = 1; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 3;\n\
	}\n\
	return iSum;\n\
}\n\
int Far(int* aiValues, int iCount)\n\
{\n\
	int iSum = 5;\n\
	for (int i = 4; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 7;\n\
	}\n\
	return iSum;\n\
}\n\
//noinspection DuplicatedCode: kept as it is.\n\
int Kept(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	for (int i = 0; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 2;\n\
	}\n\
	return iSum;\n\
}\n");
	AssertString("\
A.cpp:1:1: warning: [DuplicatedCode] Total's body is the same as Sum (A.cpp:10) and 3 other places.  Keep one and call it from the others.\n\
A.cpp:10:1: warning: [DuplicatedCode] Sum's body is the same as Total (A.cpp:1) and 3 other places.  Keep one and call it from the others.\n\
A.cpp:19:1: warning: [DuplicatedCode] Triple's body is the same as Total (A.cpp:1) and 3 other places.  Keep one and call it from the others.  3 literals differ, the first 1 here and 0 there.\n\
A.cpp:28:1: warning: [DuplicatedCode] Far's body is the same as Total (A.cpp:1) and 3 other places.  Keep one and call it from the others.  3 literals differ, the first 5 here and 0 there.\n\
Analysed 1 files: 4 warnings, 0 for review, 1 suppressed.\n\
  DuplicatedCode (warning): 4, 1 suppressed\n", cText.Run(&sz));
	sz.Kill();
	psFinding = cText.mcAnalysis.GetFinding(0);
	AssertInt(IF_MergeDuplicates, psFinding->eFix);
	AssertString("Total(int*, int)\nSum(int*, int, bool)\nTriple(int*, int)", psFinding->szSymbol.Text());
	AssertString("", psFinding->szStatements.Text());
	AssertString("Sum(int*, int, bool)\nTotal(int*, int)\nTriple(int*, int)", cText.mcAnalysis.GetFinding(1)->szSymbol.Text());
	AssertString("Triple(int*, int)\nTotal(int*, int)\nSum(int*, int, bool)", cText.mcAnalysis.GetFinding(2)->szSymbol.Text());
	AssertInt(IF_None, cText.mcAnalysis.GetFinding(3)->eFix);
	cText.Kill();

	cText.Init(NULL, "DuplicatedCode");
	cText.Add("B.cpp", "\
void Print(int);\n\
void Start(void);\n\
void First(int x)\n\
{\n\
	Start();\n\
	int y = x * x;\n\
	Print(x + y);\n\
	Print(y - x);\n\
	Print(y * 4 + x);\n\
	Print(y / 2 + x);\n\
	Print(x);\n\
}\n\
int Second(int a, int c)\n\
{\n\
	int b = a * a;\n\
	Print(a + b);\n\
	Print(b - a);\n\
	Print(b * 4 + a);\n\
	Print(b / 2 + a);\n\
	Print(a);\n\
	return c;\n\
}\n");
	AssertInt(true, cText.Run(&sz) != NULL);
	sz.Kill();
	AssertInt(2, (int)cText.mcAnalysis.NumFindings());
	psFinding = cText.mcAnalysis.GetFinding(1);
	AssertInt(IF_MergeDuplicates, psFinding->eFix);
	AssertString("Second(int, int)\nFirst(int)", psFinding->szSymbol.Text());
	AssertTrue(psFinding->szStatements.StartsWith("0 6 "));
	AssertTrue(psFinding->szStatements.Contains("\n1 6 "));
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A finding's runs found again once the code has changed: moved by an edit
// above it in its function, and gone once a token of it is another.
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCodeFixRuns(void)
{
	CIndexedText		cText;
	CArrayChars			aszKeys;
	CArrayChars			aszStatements;
	CArrayDuplicateRuns	asRuns;
	SInspectionFinding*	psFinding;
	CChars				sz;

	aszKeys.Init();
	aszStatements.Init();
	cText.Init(NULL, "DuplicatedCode");
	cText.Add("A.cpp", "\
void Print(int);\n\
void First(int x)\n\
{\n\
	int y = x * x;\n\
	Print(x + y);\n\
	Print(y - x);\n\
	Print(y * 4 + x);\n\
	Print(y / 2 + x);\n\
	Print(x);\n\
}\n\
int Second(int a, int c)\n\
{\n\
	int b = a * a;\n\
	Print(a + b);\n\
	Print(b - a);\n\
	Print(b * 4 + a);\n\
	Print(b / 2 + a);\n\
	Print(a);\n\
	return c;\n\
}\n");
	cText.Run(&sz);
	sz.Kill();
	psFinding = cText.mcAnalysis.GetFinding(0);
	AssertString("First(int)\nSecond(int, int)", psFinding->szSymbol.Text());
	psFinding->szSymbol.Split(&aszKeys, '\n');
	psFinding->szStatements.Split(&aszStatements, '\n');
	asRuns.Init();
	AssertSize(2, CDuplicatedCode::FindFixRuns(&cText.mcIndex, &aszKeys, &aszStatements, &asRuns));
	AssertInt(3, asRuns.Get(0)->iLine);
	AssertInt(1, asRuns.Get(0)->iColumn);
	AssertInt(8, asRuns.Get(0)->iEndLine);
	AssertInt(10, asRuns.Get(0)->iEndColumn);
	AssertInt(12, asRuns.Get(1)->iLine);
	asRuns.Kill();
	cText.Kill();

	cText.Init(NULL, "DuplicatedCode");
	cText.Add("A.cpp", "\
void Print(int);\n\
void First(int x)\n\
{\n\
	Print(7);\n\
	Print(8);\n\
	int y = x * x;\n\
	Print(x + y);\n\
	Print(y - x);\n\
	Print(y * 4 + x);\n\
	Print(y / 2 + x);\n\
	Print(x);\n\
}\n\
int Second(int a, int c)\n\
{\n\
	int b = a * a;\n\
	Print(a + b);\n\
	Print(b - a);\n\
	Print(b * 5 + a);\n\
	Print(b / 2 + a);\n\
	Print(a);\n\
	return c;\n\
}\n");
	asRuns.Init();
	AssertSize(1, CDuplicatedCode::FindFixRuns(&cText.mcIndex, &aszKeys, &aszStatements, &asRuns));
	AssertInt(5, asRuns.Get(0)->iLine);
	AssertInt(10, asRuns.Get(0)->iEndLine);
	AssertInt(-1, asRuns.Get(1)->iFile);
	asRuns.Kill();

	//Two runs of one function, one of them gone.
	aszKeys.Get(1)->Set("First(int)");
	aszStatements.Get(1)->Set(aszStatements.GetText(0));
	asRuns.Init();
	AssertSize(1, CDuplicatedCode::FindFixRuns(&cText.mcIndex, &aszKeys, &aszStatements, &asRuns));
	AssertInt(5, asRuns.Get(0)->iLine);
	AssertInt(-1, asRuns.Get(1)->iFile);
	asRuns.Kill();
	cText.Kill();
	aszStatements.Kill();
	aszKeys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The functions with a function's body, overloads too, whatever its length:
// not one with more than two others' literals, nor whose locals don't pair one
// for one.
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCodeSameBodies(void)
{
	CIndexedText	cText;
	CArrayChars		aszKeys;

	cText.Init(NULL, "DuplicatedCode");
	cText.Add("A.cpp", "\
int Next(int i) { return i + 1; }\n\
int After(int k) { return k + 1; }\n\
int After(int k, int m) { return k + 1; }\n\
int Second(int i) { return i + 2; }\n\
int Mixed(int i) { return (i + 1) * 2 - 3; }\n\
int MixedToo(int i) { return (i + 1) * 5 - 6; }\n\
int MixedFar(int i) { return (i + 7) * 8 - 9; }\n\
int Twice(int i) { return i + i; }\n\
int Both(int i, int j) { return i + j; }\n");
	aszKeys.Init();
	CDuplicatedCode::FindSameBodies(&cText.mcIndex, "After(int)", &aszKeys);
	AssertSize(4, aszKeys.NumElements());
	AssertString("After(int)", aszKeys.GetText(0));
	AssertString("Next(int)", aszKeys.GetText(1));
	AssertString("After(int, int)", aszKeys.GetText(2));
	AssertString("Second(int)", aszKeys.GetText(3));
	aszKeys.ReInit();
	CDuplicatedCode::FindSameBodies(&cText.mcIndex, "Mixed(int)", &aszKeys);
	AssertSize(2, aszKeys.NumElements());
	AssertString("MixedToo(int)", aszKeys.GetText(1));
	aszKeys.ReInit();
	CDuplicatedCode::FindSameBodies(&cText.mcIndex, "Twice(int)", &aszKeys);
	AssertSize(0, aszKeys.NumElements());
	CDuplicatedCode::FindSameBodies(&cText.mcIndex, "Missing(int)", &aszKeys);
	AssertSize(0, aszKeys.NumElements());
	aszKeys.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A test, a function of a test's file whose own name starts with the
// word Test, is neither reported nor a copy of anything: here four of
// them, one a member, have the body the file's other three functions
// have, which are reported as copies of each other alone.  Functions
// named Test in a file that is no test's are checked as any are.
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCodeTests(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "DuplicatedCode");
	cText.Add("Tests/A.cpp", "\
int TestTotal(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	for (int i = 0; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 2;\n\
	}\n\
	return iSum;\n\
}\n\
int TestSum(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	for (int i = 0; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 2;\n\
	}\n\
	return iSum;\n\
}\n\
int Test65Sum(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	for (int i = 0; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 2;\n\
	}\n\
	return iSum;\n\
}\n\
int Tester(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	for (int i = 0; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 2;\n\
	}\n\
	return iSum;\n\
}\n\
int Testing(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	for (int i = 0; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 2;\n\
	}\n\
	return iSum;\n\
}\n\
int Fill(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	for (int i = 0; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 2;\n\
	}\n\
	return iSum;\n\
}\n\
struct SThing { int TestRun(int* aiValues, int iCount); };\n\
int SThing::TestRun(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	for (int i = 0; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 2;\n\
	}\n\
	return iSum;\n\
}\n");
	cText.Add("B.cpp", "\
int TestAlpha(int* aiValues, int iCount)\n\
{\n\
	int iLeft = iCount;\n\
	int iMost = 0;\n\
	while (iLeft > 0)\n\
	{\n\
		iLeft--;\n\
		iMost = (aiValues[iLeft] > iMost) ? aiValues[iLeft] : iMost;\n\
	}\n\
	return iMost;\n\
}\n\
int TestBeta(int* aiValues, int iCount)\n\
{\n\
	int iLeft = iCount;\n\
	int iMost = 0;\n\
	while (iLeft > 0)\n\
	{\n\
		iLeft--;\n\
		iMost = (aiValues[iLeft] > iMost) ? aiValues[iLeft] : iMost;\n\
	}\n\
	return iMost;\n\
}\n");

	AssertString("\
B.cpp:1:1: warning: [DuplicatedCode] TestAlpha's body is the same as TestBeta (B.cpp:12).  Keep one and call it from the others.\n\
B.cpp:12:1: warning: [DuplicatedCode] TestBeta's body is the same as TestAlpha (B.cpp:1).  Keep one and call it from the others.\n\
Tests/A.cpp:28:1: warning: [DuplicatedCode] Tester's body is the same as Testing (A.cpp:37) and 1 other place.  Keep one and call it from the others.\n\
Tests/A.cpp:37:1: warning: [DuplicatedCode] Testing's body is the same as Tester (A.cpp:28) and 1 other place.  Keep one and call it from the others.\n\
Tests/A.cpp:46:1: warning: [DuplicatedCode] Fill's body is the same as Tester (A.cpp:28) and 1 other place.  Keep one and call it from the others.\n\
Analysed 2 files: 5 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 5\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

	AssertTrue(CDuplicatedCode::IsTestFunction("Tests/TestList/TestList.cpp", "TestListAdd"));
	AssertTrue(CDuplicatedCode::IsTestFunction("Tests/TestList/TestList.cpp", "Test"));
	AssertTrue(CDuplicatedCode::IsTestFunction("Tests/TestList/TestList.cpp", "main"));
	AssertFalse(CDuplicatedCode::IsTestFunction("Tests/TestList/TestList.cpp", "CTestList::main"));
	AssertFalse(CDuplicatedCode::IsTestFunction("Program/Program.cpp", "main"));
	AssertTrue(CDuplicatedCode::IsTestFunction("TestHCP65Lib/TestHCP65Kernal.cpp", "CKernalRun<T>::Test65C64"));
	AssertFalse(CDuplicatedCode::IsTestFunction("Tests/TestList/TestList.cpp", "CTestList::Add"));
	AssertFalse(CDuplicatedCode::IsTestFunction("Tests/TestList/TestList.cpp", "Testing"));
	AssertFalse(CDuplicatedCode::IsTestFunction("Tests/TestList/TestList.cpp", "AssertTestList"));
	AssertFalse(CDuplicatedCode::IsTestFunction("Libraries/BaseLib/List.cpp", "TestListAdd"));
	AssertFalse(CDuplicatedCode::IsTestFunction("Libraries/TestLib/Assert.cpp", "TestStatistics"));
}


//////////////////////////////////////////////////////////////////////////
//
// A macro's use is one statement, whatever the macro wrote: three lines
// of KILL and two more statements are five, no run; with a sixth
// statement they are one, six long.  A //noinspection comment above a
// macro's use keeps the run that starts there out, at both its places.
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCodeMacros(void)
{
	CIndexedText	cText;
	CChars			sz;
	const char*		szStart;

	szStart = "\
#define KILL(p) if (p) { p->Kill(); p->Free(); p = 0; }\n\
struct SThing { void Kill(void); void Free(void); };\n\
void Use(int i);\n";

	cText.Init(NULL, "DuplicatedCode");
	sz.Init(szStart);
	sz.Append("\
void First(SThing* psA, SThing* psB, SThing* psC, int i)\n\
{\n\
	Use(i);\n\
	KILL(psA);\n\
	KILL(psB);\n\
	KILL(psC);\n\
	Use(i + 1);\n\
}\n\
void Second(SThing* psX, SThing* psY, SThing* psZ, int n)\n\
{\n\
	Use(n);\n\
	Use(n);\n\
	KILL(psX);\n\
	KILL(psY);\n\
	KILL(psZ);\n\
	Use(n + 1);\n\
}\n");
	cText.Add("A.cpp", sz.Text());
	sz.Kill();
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

	cText.Init(NULL, "DuplicatedCode");
	sz.Init(szStart);
	sz.Append("\
void First(SThing* psA, SThing* psB, SThing* psC, int i)\n\
{\n\
	Use(i);\n\
	KILL(psA);\n\
	KILL(psB);\n\
	KILL(psC);\n\
	Use(i + 1);\n\
	Use(i + 2);\n\
}\n\
void Second(SThing* psX, SThing* psY, SThing* psZ, int n)\n\
{\n\
	Use(n);\n\
	Use(n);\n\
	KILL(psX);\n\
	KILL(psY);\n\
	KILL(psZ);\n\
	Use(n + 1);\n\
	Use(n + 2);\n\
}\n");
	cText.Add("A.cpp", sz.Text());
	sz.Kill();
	AssertString("\
A.cpp:6:2: warning: [DuplicatedCode] These 6 statements of First are also in Second (A.cpp:16).  Extract them into a function and call it in each place (Extract Method).\n\
A.cpp:16:2: warning: [DuplicatedCode] These 6 statements of Second are also in First (A.cpp:6).  Extract them into a function and call it in each place (Extract Method).\n\
Analysed 1 files: 2 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

	cText.Init(NULL, "DuplicatedCode");
	sz.Init(szStart);
	sz.Append("\
void First(SThing* psA, SThing* psB, SThing* psC, SThing* psD, SThing* psE, SThing* psF)\n\
{\n\
	KILL(psA);\n\
	KILL(psB);\n\
	KILL(psC);\n\
	KILL(psD);\n\
	KILL(psE);\n\
	KILL(psF);\n\
}\n\
void Second(SThing* psU, SThing* psV, SThing* psW, SThing* psX, SThing* psY, SThing* psZ, int n)\n\
{\n\
	Use(n);\n\
	//noinspection DuplicatedCode\n\
	KILL(psU);\n\
	KILL(psV);\n\
	KILL(psW);\n\
	KILL(psX);\n\
	KILL(psY);\n\
	KILL(psZ);\n\
}\n");
	cText.Add("A.cpp", sz.Text());
	sz.Kill();
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 2 suppressed.\n\
  DuplicatedCode (warning): 0, 2 suppressed\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An overload isn't a copy of the function it overloads: CStore's two
// Adds, the same but for a parameter's type, aren't reported, nor is the
// run that is the whole of both.  A function of another name with their
// body is a copy of the first of them, and two static functions of one
// name and the same parameters, each in its file, are copies as any are.
// Two operators of one name in one file are overloads.
//
//////////////////////////////////////////////////////////////////////////
void TestDuplicatedCodeOverloads(void)
{
	CIndexedText	cText;
	CChars			sz;
	const char*		szStore;

	szStore = "\
struct SSession { bool Add(int i, const char* sz); bool Add(int i, char* sz); };\n\
class CStore\n\
{\n\
public:\n\
	SSession* mpsSession;\n\
	bool Begin(void);\n\
	bool Refused(void);\n\
	bool Needs(void);\n\
	void End(void);\n\
	bool Add(int i, const char* sz);\n\
	bool Add(int i, char* sz);\n\
	bool Put(int i, char* sz);\n\
};\n\
bool CStore::Add(int i, const char* sz)\n\
{\n\
	bool bResult;\n\
	if (!Begin())\n\
	{\n\
		return Refused();\n\
	}\n\
	if (mpsSession != 0)\n\
	{\n\
		bResult = mpsSession->Add(i, sz);\n\
	}\n\
	else\n\
	{\n\
		bResult = Needs();\n\
	}\n\
	End();\n\
	return bResult;\n\
}\n\
bool CStore::Add(int i, char* sz)\n\
{\n\
	bool bResult;\n\
	if (!Begin())\n\
	{\n\
		return Refused();\n\
	}\n\
	if (mpsSession != 0)\n\
	{\n\
		bResult = mpsSession->Add(i, sz);\n\
	}\n\
	else\n\
	{\n\
		bResult = Needs();\n\
	}\n\
	End();\n\
	return bResult;\n\
}\n";

	cText.Init(NULL, "DuplicatedCode");
	cText.Add("A.cpp", szStore);
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

	cText.Init(NULL, "DuplicatedCode");
	sz.Init(szStore);
	sz.Append("\
bool CStore::Put(int i, char* sz)\n\
{\n\
	bool bResult;\n\
	if (!Begin())\n\
	{\n\
		return Refused();\n\
	}\n\
	if (mpsSession != 0)\n\
	{\n\
		bResult = mpsSession->Add(i, sz);\n\
	}\n\
	else\n\
	{\n\
		bResult = Needs();\n\
	}\n\
	End();\n\
	return bResult;\n\
}\n");
	cText.Add("A.cpp", sz.Text());
	sz.Kill();
	AssertString("\
A.cpp:14:1: warning: [DuplicatedCode] CStore::Add's body is the same as CStore::Put (A.cpp:50).  Keep one and call it from the others.\n\
A.cpp:50:1: warning: [DuplicatedCode] CStore::Put's body is the same as CStore::Add (A.cpp:14).  Keep one and call it from the others.\n\
Analysed 1 files: 2 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

	cText.Init(NULL, "DuplicatedCode");
	cText.Add("A.cpp", "\
static int Total(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	for (int i = 0; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 2;\n\
	}\n\
	return iSum;\n\
}\n");
	cText.Add("B.cpp", "\
static int Total(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	for (int i = 0; i < iCount; i++)\n\
	{\n\
		iSum += aiValues[i] * 2;\n\
	}\n\
	return iSum;\n\
}\n");
	AssertString("\
A.cpp:1:1: warning: [DuplicatedCode] Total's body is the same as Total (B.cpp:1).  Keep one and call it from the others.\n\
B.cpp:1:1: warning: [DuplicatedCode] Total's body is the same as Total (A.cpp:1).  Keep one and call it from the others.\n\
Analysed 2 files: 2 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

	//Operators, which the index has no symbols for.
	cText.Init(NULL, "DuplicatedCode");
	cText.Add("A.cpp", "\
struct SNumber { int i; SNumber operator + (int iOther); SNumber operator + (short iOther); void Set(int i); int Check(int i); };\n\
SNumber SNumber::operator + (int iOther)\n\
{\n\
	SNumber sResult;\n\
	if (Check(iOther))\n\
	{\n\
		sResult.Set(i + iOther);\n\
	}\n\
	else\n\
	{\n\
		sResult.Set(i);\n\
	}\n\
	return sResult;\n\
}\n\
SNumber SNumber::operator + (short iOther)\n\
{\n\
	SNumber sResult;\n\
	if (Check(iOther))\n\
	{\n\
		sResult.Set(i + iOther);\n\
	}\n\
	else\n\
	{\n\
		sResult.Set(i);\n\
	}\n\
	return sResult;\n\
}\n");
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  DuplicatedCode (warning): 0\n", cText.Run(&sz));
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
	TestDuplicatedCodeTests();
	TestDuplicatedCodeMacros();
	TestDuplicatedCodeOverloads();
	TestDuplicatedCodeLiteralCalls();
	TestDuplicatedCodeTables();
	TestDuplicatedCodeSwitchCopy();
	TestDuplicatedCodeRunOverBoilerplate();
	TestDuplicatedCodeSuppressed();
	TestDuplicatedCodeFixes();
	TestDuplicatedCodeFixRuns();
	TestDuplicatedCodeSameBodies();

	TestStatistics();
}
