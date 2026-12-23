#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A definition's parameter its body never names is found: a free
// function's, a member's and a constructor's.  Not a declaration's, a
// virtual's or an override's, one whose function's address is taken,
// main's or an unnamed one, nor one of an overload with as many
// parameters or of a member whose signature another class has and whose
// same parameter it uses (CVoid::Load's iSize: CFloat's uses it; both
// Loads' pi is found), nor a function type's.
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedParameterDefinitions(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedParameter");
	cText.Add("A.cpp", "\
int Add(int a, int b) { return a; }\n\
int Declared(int x);\n\
int Declared(int x) { return 0; }\n\
class CBase { public: virtual int Run(int i) { return 0; } };\n\
class CDerived : public CBase { public: int Run(int i) override { return 1; } };\n\
int Handler(int i) { return 0; }\n\
int (*gpf)(int) = Handler;\n\
struct SPoint { int x; SPoint(int ix, int iy) : x(ix) {} };\n\
class CShape { public: int Area(int iScale); };\n\
int CShape::Area(int iScale) { return 0; }\n\
int Unnamed(int) { return 0; }\n\
class CGuard { public: CGuard(const char* sz) { } CGuard(const int* pi) { } };\n\
class CFloat { public: bool Load(int* pi, int iSize) { return iSize > 0; } };\n\
class CVoid { public: bool Load(int* pi, int iSize) { return true; } };\n\
int Call(int (*pf)(int iValue)) { return pf(1); }\n\
int Local(void) { int (*pf)(int iOther) = Handler; int Declared(int iThird); return pf(1); }\n\
int main(int argc, char** argv) { return Add(1, 2) + Declared(3) + Unnamed(4); }\n");

	AssertString("\
A.cpp:1:20: note: [UnusedParameter] Parameter b of Add(int, int) is never used.  Remove it (Change Signature).\n\
A.cpp:3:18: note: [UnusedParameter] Parameter x of Declared(int) is never used.  Remove it (Change Signature).\n\
A.cpp:8:43: note: [UnusedParameter] Parameter iy of SPoint::SPoint(int, int) is never used.  Remove it (Change Signature).\n\
A.cpp:10:22: note: [UnusedParameter] Parameter iScale of CShape::Area(int) is never used.  Remove it (Change Signature).\n\
A.cpp:13:39: note: [UnusedParameter] Parameter pi of CFloat::Load(int*, int) is never used.  Remove it (Change Signature).\n\
A.cpp:14:38: note: [UnusedParameter] Parameter pi of CVoid::Load(int*, int) is never used.  Remove it (Change Signature).\n\
Analysed 1 files: 0 warnings, 6 for review, 0 suppressed.\n\
  UnusedParameter (review): 6\n", cText.Run(&sz));
	sz.Kill();

	//Each carries its fix: the function's key and the parameter's place, from 0.
	AssertInt(IF_RemoveParameter, cText.mcAnalysis.GetFinding(0)->eFix);
	AssertString("Add(int, int)", cText.mcAnalysis.GetFinding(0)->szSymbol.Text());
	AssertInt(1, cText.mcAnalysis.GetFinding(0)->iParameter);
	AssertString("SPoint::SPoint(int, int)", cText.mcAnalysis.GetFinding(2)->szSymbol.Text());
	AssertInt(1, cText.mcAnalysis.GetFinding(2)->iParameter);
	AssertString("CFloat::Load(int*, int)", cText.mcAnalysis.GetFinding(4)->szSymbol.Text());
	AssertInt(0, cText.mcAnalysis.GetFinding(4)->iParameter);
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedParameter(void)
{
	BeginTests();

	TestUnusedParameterDefinitions();

	TestStatistics();
}

