#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "InspectionLib/NearDuplicate.h"
#include "InspectionLib/NearDuplicates.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// Two functions in two files, one copied from the other and its test
// widened: a finding at each, naming the other.  The same body but for
// its locals isn't near (DuplicatedCode's), nor is one under
// NEAR_DUPLICATES_MINIMUM_TOKENS.
//
//////////////////////////////////////////////////////////////////////////
void TestNearDuplicateChanged(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "NearDuplicate");
	cText.Add("A.cpp", "\
int Sum(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	int i;\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		if (aiValues[i] > 0)\n\
		{\n\
			iSum += aiValues[i] * 2;\n\
		}\n\
	}\n\
	return iSum;\n\
}\n\
int Same(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	int i;\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		if (aiValues[i] > 0)\n\
		{\n\
			iSum += aiValues[i] * 2;\n\
		}\n\
	}\n\
	return iSum;\n\
}\n\
int Small(int i) { return i + 1; }\n");
	cText.Add("B.cpp", "\
int Total(int* piData, int n)\n\
{\n\
	int iResult = 0;\n\
	int j;\n\
	for (j = 0; j < n; j++)\n\
	{\n\
		if ((piData[j] > 0) && (piData[j] < 100))\n\
		{\n\
			iResult += piData[j] * 2;\n\
		}\n\
	}\n\
	return iResult;\n\
}\n\
int Tiny(int k) { return k + 2; }\n");

	AssertString("\
A.cpp:1:1: note: [NearDuplicate] Sum's body is 80% the same as Total (B.cpp:1): copied and changed.  Keep one, what differs passed to it.\n\
A.cpp:14:1: note: [NearDuplicate] Same's body is 80% the same as Total (B.cpp:1): copied and changed.  Keep one, what differs passed to it.\n\
B.cpp:1:1: note: [NearDuplicate] Total's body is 80% the same as Sum (A.cpp:1) and 1 other place: copied and changed.  Keep one, what differs passed to it.\n\
Analysed 2 files: 0 warnings, 3 for review, 0 suppressed.\n\
  NearDuplicate (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A //noinspection NearDuplicate comment above one of a pair keeps both
// findings out (CAnalysis::SetFindingPair): the one in the other file
// names only it.
//
//////////////////////////////////////////////////////////////////////////
void TestNearDuplicateSuppressed(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "NearDuplicate");
	cText.Add("A.cpp", "\
//noinspection NearDuplicate\n\
int Sum(int* aiValues, int iCount)\n\
{\n\
	int iSum = 0;\n\
	int i;\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		if (aiValues[i] > 0)\n\
		{\n\
			iSum += aiValues[i] * 2;\n\
		}\n\
	}\n\
	return iSum;\n\
}\n");
	cText.Add("B.cpp", "\
int Total(int* piData, int n)\n\
{\n\
	int iResult = 0;\n\
	int j;\n\
	for (j = 0; j < n; j++)\n\
	{\n\
		if ((piData[j] > 0) && (piData[j] < 100))\n\
		{\n\
			iResult += piData[j] * 2;\n\
		}\n\
	}\n\
	return iResult;\n\
}\n");

	AssertString("\
Analysed 2 files: 0 warnings, 0 for review, 2 suppressed.\n\
  NearDuplicate (review): 0, 2 suppressed\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A family: functions of one shape, each calling another function.  The
// pair is found, but differs only in the names it uses, so isn't
// reported.
//
//////////////////////////////////////////////////////////////////////////
void TestNearDuplicateFamily(void)
{
	CIndexedText		cText;
	CChars				sz;
	CCPPIndex			cIndex;
	CNearDuplicates		cNear;
	const char*			szSource;

	szSource = "\
int Count(void);\n\
int Size(void);\n\
int CountAll(int iTimes)\n\
{\n\
	int iResult = 0;\n\
	int i;\n\
	for (i = 0; i < iTimes; i++)\n\
	{\n\
		iResult += Count();\n\
	}\n\
	if (iResult > 10)\n\
	{\n\
		return 10;\n\
	}\n\
	return iResult;\n\
}\n\
int SizeAll(int iTimes)\n\
{\n\
	int iResult = 0;\n\
	int i;\n\
	for (i = 0; i < iTimes; i++)\n\
	{\n\
		iResult += Size();\n\
	}\n\
	if (iResult > 10)\n\
	{\n\
		return 10;\n\
	}\n\
	return iResult;\n\
}\n";

	cIndex.Init();
	IndexText(&cIndex, "A.cpp", szSource);
	cNear.Init(&cIndex);
	cNear.Find();
	AssertSize(1, cNear.NumPairs());
	AssertTrue(cNear.GetPair(0)->IsFamily());
	cNear.Kill();
	cIndex.Kill();

	cText.Init(NULL, "NearDuplicate");
	cText.Add("A.cpp", szSource);
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  NearDuplicate (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNearDuplicate(void)
{
	BeginTests();

	TestNearDuplicateChanged();
	TestNearDuplicateSuppressed();
	TestNearDuplicateFamily();

	TestStatistics();
}
