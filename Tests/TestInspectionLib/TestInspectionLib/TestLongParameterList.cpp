#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A function of eight parameters or more is found, at its declaration,
// with its bools counted when there are two or more; a virtual family
// once, at its base.  Not one of seven, nor one whose parameters are all
// of one type, each name ending in a digit (a matrix's elements).
//
//////////////////////////////////////////////////////////////////////////
void TestLongParameterListFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "LongParameterList");
	cText.Add("A.cpp", "\
int Eight(int a, int b, int c, int d, int e, int f, int g, char* h);\n\
int Eight(int a, int b, int c, int d, int e, int f, int g, char* h) { return a; }\n\
int Seven(int a, int b, int c, int d, int e, int f, int g) { return a; }\n\
float Det(float f11, float f12, float f13, float f21, float f22, float f23, float f31, float f32, float f33) { return f11; }\n\
float Det3(float a1, float a2, float a3, float b1, float b2, float b3, float c1, float c2, float c3) { return a1; }\n\
float Mixed(float f11, float f12, float f13, float f21, float f22, float f23, float f31, float f32, int i33) { return f11; }\n\
class CBase { public: virtual void Draw(int x, int y, int w, int h, bool bFill, bool bClip, bool bBlend, int iColour) {} };\n\
class CDerived : public CBase { public: void Draw(int x, int y, int w, int h, bool bFill, bool bClip, bool bBlend, int iColour) override {} };\n");

	AssertString("\
A.cpp:1:5: note: [LongParameterList] Eight(int, int, int, int, int, int, int, char*) takes 8 parameters.  Group those that go together into a struct (Introduce Parameter Object), or split the function.\n\
A.cpp:6:7: note: [LongParameterList] Mixed(float, float, float, float, float, float, float, float, int) takes 9 parameters.  Group those that go together into a struct (Introduce Parameter Object), or split the function.\n\
A.cpp:7:36: note: [LongParameterList] CBase::Draw(int, int, int, int, bool, bool, bool, int) takes 8 parameters, 3 of them bools.  Group those that go together into a struct (Introduce Parameter Object), or split the function.\n\
Analysed 1 files: 0 warnings, 3 for review, 0 suppressed.\n\
  LongParameterList (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLongParameterList(void)
{
	BeginTests();

	TestLongParameterListFound();

	TestStatistics();
}

