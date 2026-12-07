#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A program's class template only ever written with one set of arguments
// is found, however they are spaced.  Not one written with two, nor a
// library's.
//
//////////////////////////////////////////////////////////////////////////
void TestTemplateOneInstantiationPrograms(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "TemplateOneInstantiation");
	cText.mcAnalysis.AddProgramFile("Output/TemplateOneInstantiation/Main.cpp");
	cText.AddWritten("Output/TemplateOneInstantiation/Main.cpp", "\
template<class M, int N>\n\
class CBuffer\n\
{\n\
public:\n\
	M			maData[N];\n\
	CBuffer<M, N>*	mpcNext;\n\
};\n\
template<class M>\n\
class CPair\n\
{\n\
public:\n\
	M	mFirst;\n\
	M	mSecond;\n\
};\n\
CBuffer<char, 16>	gcLine;\n\
CBuffer< char,16 >	gcOther;\n\
CPair<int>			gcInts;\n\
CPair<float>		gcFloats;\n");
	cText.AddWritten("Output/TemplateOneInstantiation/Lib.h", "\
template<class M>\n\
class CBox\n\
{\n\
public:\n\
	M	mValue;\n\
};\n\
CBox<int>	gcBox;\n");

	AssertString("\
Output/TemplateOneInstantiation/Main.cpp:2:7: note: [TemplateOneInstantiation] CBuffer is a template, but it is only ever CBuffer<char,16>.  Make it a class of those arguments.\n\
Analysed 2 files: 0 warnings, 1 for review, 0 suppressed.\n\
  TemplateOneInstantiation (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTemplateOneInstantiation(void)
{
	BeginTests();

	TestTemplateOneInstantiationPrograms();

	TestStatistics();
}

