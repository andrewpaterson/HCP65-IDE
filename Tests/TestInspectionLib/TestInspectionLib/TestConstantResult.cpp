#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A function that does some work and returns success (true) on every
// path is found.  Not one returning another constant (RESULT_Ok: a fact),  Not one that returns two values or a variable, a constant's
// getter (its body only the return), a virtual function, a void one, an
// error helper a caller returns (Fail), nor a callback (Handler).
//
//////////////////////////////////////////////////////////////////////////
void TestConstantResultReturns(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ConstantResult");
	cText.Add("Main.cpp", "\
enum EResult { RESULT_Ok, RESULT_Failed };\n\
int giCount;\n\
bool Init(int i);\n\
bool Init(int i) { giCount = i; return true; }\n\
bool Check(int i) { if (i > 3) { return true; } giCount++; return true; }\n\
EResult Run(int i) { giCount += i; return EResult::RESULT_Ok; }\n\
bool Test(int i) { if (i > 3) { return false; } return true; }\n\
int Size(int i) { giCount = i; return giCount; }\n\
int Width(void) { return 8; }\n\
void Clear(void) { giCount = 0; return; }\n\
class CShape { public: virtual bool Draw(int i) { giCount = i; return true; } };\n\
bool Fail(int i) { giCount = i; return false; }\n\
bool Load(int i) { if (i < 0) { return Fail(i); } return true; }\n\
bool Handler(int i) { giCount = i; return true; }\n\
bool (*gpfHandler)(int) = Handler;\n");

	AssertString("\
Main.cpp:3:6: note: [ConstantResult] Init(int) returns true on every path, so its result tells its callers nothing.  Make it return nothing, and take out its callers' tests of it (Change Signature).\n\
Main.cpp:5:6: note: [ConstantResult] Check(int) returns true on every path, so its result tells its callers nothing.  Make it return nothing, and take out its callers' tests of it (Change Signature).\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  ConstantResult (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestConstantResult(void)
{
	BeginTests();

	TestConstantResultReturns();

	TestStatistics();
}

