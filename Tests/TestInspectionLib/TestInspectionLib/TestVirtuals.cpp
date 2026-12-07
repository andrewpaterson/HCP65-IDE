#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


#define VIRTUALS_SOURCE "\
class CShape\n\
{\n\
public:\n\
	virtual			~CShape() {}\n\
	virtual int		Area(void) = 0;\n\
	virtual int		Sides(void) { return 0; }\n\
	virtual void	Log(void) {}\n\
};\n\
class CSquare : public CShape\n\
{\n\
public:\n\
	int		Area(void) override { return 4; }\n\
	int		Sides(void) override { return 4; }\n\
};\n\
class CReader\n\
{\n\
public:\n\
	virtual int		Read(void) = 0;\n\
};\n\
class CFileReader : public CReader { public: int Read(void) override { return 1; } };\n\
class CTextReader : public CReader { public: int Read(void) override { return 2; } };\n\
class CPlain\n\
{\n\
public:\n\
	virtual void	Draw(void);\n\
};\n\
void CPlain::Draw(void) {}\n\
class CCallback\n\
{\n\
public:\n\
	virtual void	Called(void) = 0;\n\
};\n\
class CHandler : public CCallback { public: void Called(void) override {} };\n"


//////////////////////////////////////////////////////////////////////////
//
// An abstract class one class derives from is found; not one two derive
// from, nor a pure interface (CCallback: no field, no base, all pure).
//
//////////////////////////////////////////////////////////////////////////
void TestVirtualsSingleImplementation(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "SingleImplementation");
	cText.mcAnalysis.AddProgramFile("Shapes.cpp");
	cText.Add("Shapes.cpp", VIRTUALS_SOURCE);

	AssertString("\
Shapes.cpp:1:7: note: [SingleImplementation] CShape is abstract and only CSquare derives from it.  Until a second class does, push its members down into CSquare and use that (Push Members Down).\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  SingleImplementation (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A virtual function nothing overrides, overriding nothing, is found; not
// a destructor, one that is overridden, nor an override.
//
//////////////////////////////////////////////////////////////////////////
void TestVirtualsNeverOverridden(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "NeverOverriddenVirtual");
	cText.mcAnalysis.AddProgramFile("Shapes.cpp");
	cText.Add("Shapes.cpp", VIRTUALS_SOURCE);

	AssertString("\
Shapes.cpp:7:15: note: [NeverOverriddenVirtual] CShape::Log() is virtual, but it overrides nothing and nothing overrides it.  Make it an ordinary function.\n\
Shapes.cpp:25:15: note: [NeverOverriddenVirtual] CPlain::Draw() is virtual, but it overrides nothing and nothing overrides it.  Make it an ordinary function.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  NeverOverriddenVirtual (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A library's classes are still checked, but the message says the finding
// holds only in this solution: another may derive or override.
//
//////////////////////////////////////////////////////////////////////////
void TestVirtualsLibrary(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "SingleImplementation");
	cText.Add("Shapes.cpp", VIRTUALS_SOURCE);
	AssertString("\
Shapes.cpp:1:7: note: [SingleImplementation] CShape is a library's abstract class and in this solution only CSquare derives from it.  If no other solution derives from it, push its members down into CSquare and use that (Push Members Down).\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  SingleImplementation (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

	cText.Init(NULL, "NeverOverriddenVirtual");
	cText.Add("Shapes.cpp", VIRTUALS_SOURCE);
	AssertString("\
Shapes.cpp:7:15: note: [NeverOverriddenVirtual] CShape::Log() is a library's virtual, but in this solution it overrides nothing and nothing overrides it.  If no other solution overrides it, make it an ordinary function.\n\
Shapes.cpp:25:15: note: [NeverOverriddenVirtual] CPlain::Draw() is a library's virtual, but in this solution it overrides nothing and nothing overrides it.  If no other solution overrides it, make it an ordinary function.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  NeverOverriddenVirtual (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVirtuals(void)
{
	BeginTests();

	TestVirtualsSingleImplementation();
	TestVirtualsNeverOverridden();
	TestVirtualsLibrary();

	TestStatistics();
}

