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
// Pairs alike only in their shape (CNearDuplicates::IsShapeOnly) aren't
// reported: two switches of different constants (a clock's registers,
// macros, and an opcode table), and two bodies in different folders
// naming nothing in common but their locals.  The same two switches
// sharing a constant (3) are.
//
//////////////////////////////////////////////////////////////////////////
void TestNearDuplicateShapeOnly(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "NearDuplicate");
	cText.Add("Clock/A.cpp", "\
#define CLOCK_SECONDS 0\n\
#define CLOCK_MINUTES 1\n\
#define CLOCK_HOURS 2\n\
#define CLOCK_DAY 3\n\
#define CLOCK_WEEK 4\n\
#define CLOCK_MONTH 5\n\
#define CLOCK_YEAR 6\n\
#define CLOCK_CENTURY 7\n\
bool IsTimeRegister(int iAddress)\n\
{\n\
	switch (iAddress)\n\
	{\n\
	case CLOCK_SECONDS:\n\
	case CLOCK_MINUTES:\n\
	case CLOCK_HOURS:\n\
	case CLOCK_DAY:\n\
	case CLOCK_WEEK:\n\
	case CLOCK_MONTH:\n\
	case CLOCK_YEAR:\n\
	case CLOCK_CENTURY:\n\
		return true;\n\
	default:\n\
		return false;\n\
	}\n\
}\nint Sum(int* aiValues, int iCount)\n\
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
	cText.Add("Opcodes/B.cpp", "\
bool IsCall(int iOpcode)\n\
{\n\
	switch (iOpcode)\n\
	{\n\
	case 0x22:\n\
	case 0x20:\n\
	case 0xFC:\n\
	case 0x5C:\n\
	case 0x4C:\n\
	case 0xDC:\n\
	case 0x6C:\n\
	case 0x7C:\n\
	case 0x6B:\n\
		return true;\n\
	default:\n\
		return false;\n\
	}\n\
}\nint Total(int* piData, int n)\n\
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
Analysed 2 files: 0 warnings, 0 for review, 0 suppressed.\n\
  NearDuplicate (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

	cText.Init(NULL, "NearDuplicate");
	cText.Add("Clock/A.cpp", "\
#define CLOCK_SECONDS 0\n\
#define CLOCK_MINUTES 1\n\
#define CLOCK_HOURS 2\n\
#define CLOCK_DAY 3\n\
#define CLOCK_WEEK 4\n\
#define CLOCK_MONTH 5\n\
#define CLOCK_YEAR 6\n\
#define CLOCK_CENTURY 7\n\
bool IsTimeRegister(int iAddress)\n\
{\n\
	switch (iAddress)\n\
	{\n\
	case CLOCK_SECONDS:\n\
	case CLOCK_MINUTES:\n\
	case CLOCK_HOURS:\n\
	case CLOCK_DAY:\n\
	case CLOCK_WEEK:\n\
	case CLOCK_MONTH:\n\
	case CLOCK_YEAR:\n\
	case CLOCK_CENTURY:\n\
		return true;\n\
	default:\n\
		return false;\n\
	}\n\
}\n");
	cText.Add("Opcodes/B.cpp", "\
bool IsCall(int iOpcode)\n\
{\n\
	switch (iOpcode)\n\
	{\n\
	case 0x22:\n\
	case 0x20:\n\
	case 0xFC:\n\
	case 0x5C:\n\
	case 3:\n\
	case 0xDC:\n\
	case 0x6C:\n\
	case 0x7C:\n\
	case 0x6B:\n\
		return true;\n\
	default:\n\
		return false;\n\
	}\n\
}\n");
	AssertString("\
Clock/A.cpp:9:1: note: [NearDuplicate] IsTimeRegister's body is 92% the same as IsCall (B.cpp:1): copied and changed.  Keep one, what differs passed to it.\n\
Opcodes/B.cpp:1:1: note: [NearDuplicate] IsCall's body is 92% the same as IsTimeRegister (A.cpp:9): copied and changed.  Keep one, what differs passed to it.\n\
Analysed 2 files: 0 warnings, 2 for review, 0 suppressed.\n\
  NearDuplicate (review): 2\n", cText.Run(&sz));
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
	TestNearDuplicateShapeOnly();

	TestStatistics();
}
