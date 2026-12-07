#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A parameter every call (three or more) passes the same constant (a
// literal, a negative number, true, an enumerator) is found, and one every
// call leaves to its default.  Not one calls pass different values or a
// variable, a function with two calls, an overload, a virtual function,
// one whose address is taken, one whose sibling in the file has a
// parameter of the name that varies (eStack), nor one whose partner varies
// (iLow and iHigh).  The functions are a program's.
//
//////////////////////////////////////////////////////////////////////////
void TestConstantParameterCalls(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ConstantParameter");
	cText.mcAnalysis.AddProgramFile("Main.cpp");
	cText.Add("Main.cpp", "\
enum EMode { MODE_Read, MODE_Write };\n\
int Scale(int iValue, int iBy);\n\
int Offset(int iValue, int iAdd) { return iValue + iAdd; }\n\
int Clamp(int iValue, int iLow = -1) { return iValue < iLow ? iLow : iValue; }\n\
bool Open(const char* szName, EMode eMode, bool bCreate) { return bCreate; }\n\
int Twice(int iValue, int iBy) { return iValue * iBy; }\n\
int Over(int i) { return i; }\n\
int Over(int i, int j) { return i + j; }\n\
class CShape { public: virtual int Area(int iSide) { return iSide; } };\n\
int Pointed(int i) { return i; }\n\
int (*gpfPointed)(int) = Pointed;\n\
int EncodeA(int eStack, int eRegister) { return eStack | eRegister; }\n\
int EncodeB(int eStack) { return eStack; }\n\
int Range(int iLow, int iHigh) { return iHigh - iLow; }\n\
int Use(int a, CShape* pc)\n\
{\n\
	Open(\"a\", MODE_Read, true);\n\
	Open(\"b\", EMode::MODE_Read, true);\n\
	Open(\"c\", MODE_Read, true);\n\
	a += EncodeA(1, a) + EncodeA(1, 2) + EncodeA(1, 3) + EncodeB(a) + EncodeB(2) + Range(0, a) + Range(0, 4) + Range(0, 5);\n\
	return Scale(a, -2) + Scale(a + 1, -2) + Scale(a + 2, -2) + Offset(a, 1) + Offset(a, 2) + Offset(a, 1) + Clamp(a) + Clamp(4) + Clamp(5) + Twice(a, 2) + Twice(a, 2) + Over(1) + Over(1) + Over(1) + pc->Area(3) + pc->Area(3) + pc->Area(3) + Pointed(1) + Pointed(1) + Pointed(1);\n\
}\n\
int Scale(int iValue, int iBy) { return iValue * iBy; }\n");

	AssertString("\
Main.cpp:2:5: note: [ConstantParameter] Every call of Scale(int, int) (3) passes -2 as its parameter iBy.  Remove the parameter and use -2 in the body (Change Signature).\n\
Main.cpp:4:5: note: [ConstantParameter] Every call of Clamp(int, int) (3) leaves out its parameter iLow, so it is always its default.  Remove the parameter and use its default in the body (Change Signature).\n\
Main.cpp:5:6: note: [ConstantParameter] Every call of Open(char const*, EMode, bool) (3) passes MODE_Read as its parameter eMode.  Remove the parameter and use MODE_Read in the body (Change Signature).\n\
Main.cpp:5:6: note: [ConstantParameter] Every call of Open(char const*, EMode, bool) (3) passes true as its parameter bCreate.  Remove the parameter and use true in the body (Change Signature).\n\
Analysed 1 files: 0 warnings, 4 for review, 0 suppressed.\n\
  ConstantParameter (review): 4\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A library's public function may have calls in another solution, so it
// isn't judged; its static and private ones are.
//
//////////////////////////////////////////////////////////////////////////
void TestConstantParameterLibrary(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ConstantParameter");
	cText.Add("Lib.cpp", "\
int Public(int a, int b) { return a + b; }\n\
static int Internal(int a, int b) { return a - b; }\n\
class CList { public: int Get(int a) { return Hidden(a, 2) + Hidden(a + 1, 2) + Hidden(a + 2, 2); } private: int Hidden(int a, int b) { return a * b; } };\n\
int Use(int a) { return Public(a, 1) + Public(a + 1, 1) + Public(a + 2, 1) + Internal(a, 1) + Internal(a + 1, 1) + Internal(a + 2, 1); }\n");

	AssertString("\
Lib.cpp:2:12: note: [ConstantParameter] Every call of Internal(int, int) (3) passes 1 as its parameter b.  Remove the parameter and use 1 in the body (Change Signature).\n\
Lib.cpp:3:114: note: [ConstantParameter] Every call of CList::Hidden(int, int) (3) passes 2 as its parameter b.  Remove the parameter and use 2 in the body (Change Signature).\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  ConstantParameter (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A call may be compiled out under another configuration: not judged when
// the function's file has an #if.  A header's include guard isn't one.
//
//////////////////////////////////////////////////////////////////////////
void TestConstantParameterConditional(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ConstantParameter");
	cText.mcAnalysis.AddProgramFile("Output/ConstantParameter/Guarded.h");
	cText.mcAnalysis.AddProgramFile("Output/ConstantParameter/Configured.cpp");
	cText.AddWritten("Output/ConstantParameter/Guarded.h", "\
#ifndef __GUARDED_H__\n\
#define __GUARDED_H__\n\
inline int Guarded(int a, int b) { return a + b; }\n\
inline int UseGuarded(int a) { return Guarded(a, 1) + Guarded(a + 1, 1) + Guarded(a + 2, 1); }\n\
#endif\n");
	cText.AddWritten("Output/ConstantParameter/Configured.cpp", "\
static int Configured(int a, int b) { return a + b; }\n\
int UseConfigured(int a)\n\
{\n\
#ifdef _WIN32\n\
	a += Configured(a, a);\n\
#endif\n\
	return Configured(a, 1) + Configured(a + 1, 1) + Configured(a + 2, 1);\n\
}\n");

	AssertString("\
Output/ConstantParameter/Guarded.h:3:12: note: [ConstantParameter] Every call of Guarded(int, int) (3) passes 1 as its parameter b.  Remove the parameter and use 1 in the body (Change Signature).\n\
Analysed 2 files: 0 warnings, 1 for review, 0 suppressed.\n\
  ConstantParameter (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestConstantParameter(void)
{
	BeginTests();

	TestConstantParameterCalls();
	TestConstantParameterLibrary();
	TestConstantParameterConditional();

	TestStatistics();
}

