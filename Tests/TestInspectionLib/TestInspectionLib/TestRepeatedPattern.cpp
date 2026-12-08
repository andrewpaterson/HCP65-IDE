#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "InspectionLib/RepeatedPattern.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// The same four calls one after another in five functions: one finding,
// at the first, naming them and the next.
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedPatternFive(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RepeatedPattern");
	cText.Add("A.cpp", "\
void Open(int i);\n\
void Seek(int i);\n\
void ReadHeader(int i);\n\
void Close(int i);\n\
void LoadA(int i)\n\
{\n\
	Open(i);\n\
	Seek(i);\n\
	ReadHeader(i);\n\
	Close(i);\n\
}\n\
void LoadB(int i)\n\
{\n\
	Open(i);\n\
	Seek(i);\n\
	ReadHeader(i);\n\
	Close(i);\n\
	Open(2);\n\
}\n\
void LoadC(int i)\n\
{\n\
	Open(i);\n\
	Seek(i);\n\
	ReadHeader(i);\n\
	Close(i);\n\
}\n\
void LoadD(int i)\n\
{\n\
	Open(i);\n\
	Seek(i);\n\
	ReadHeader(i);\n\
	Close(i);\n\
}\n\
void LoadE(int i)\n\
{\n\
	Open(i);\n\
	Seek(i);\n\
	ReadHeader(i);\n\
	Close(i);\n\
}\n\
");

	AssertString("\
A.cpp:5:1: note: [RepeatedPattern] LoadA calls Open, Seek, ReadHeader and Close one after another, as 4 other functions do (LoadB (A.cpp:12) first): a helper not written.  Write it and call it.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  RepeatedPattern (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In four functions only: not reported.
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedPatternFour(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RepeatedPattern");
	cText.Add("A.cpp", "\
void Open(int i);\n\
void Seek(int i);\n\
void ReadHeader(int i);\n\
void Close(int i);\n\
void LoadA(int i)\n\
{\n\
	Open(i);\n\
	Seek(i);\n\
	ReadHeader(i);\n\
	Close(i);\n\
}\n\
void LoadB(int i)\n\
{\n\
	Open(i);\n\
	Seek(i);\n\
	ReadHeader(i);\n\
	Close(i);\n\
}\n\
void LoadC(int i)\n\
{\n\
	Open(i);\n\
	Seek(i);\n\
	ReadHeader(i);\n\
	Close(i);\n\
}\n\
void LoadD(int i)\n\
{\n\
	Open(i);\n\
	Seek(i);\n\
	ReadHeader(i);\n\
	Close(i);\n\
}\n\
");

	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  RepeatedPattern (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedPattern(void)
{
	BeginTests();

	TestRepeatedPatternFive();
	TestRepeatedPatternFour();

	TestStatistics();
}
