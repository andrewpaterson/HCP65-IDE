#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// An unused function beside a used variant of its name in the same scope
// is found (ParseOld beside Parse, DrawV2 beside DrawV1).  Not a used one,
// one without a used variant, nor a variant in another class.
//
//////////////////////////////////////////////////////////////////////////
void TestNameVariantPairFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "NameVariantPair");
	cText.AddWritten("Output/NameVariantPair/Main.cpp", "\
class CParser\n\
{\n\
public:\n\
	int Parse(int i);\n\
	int ParseOld(int i);\n\
	int DrawV1(int i);\n\
	int DrawV2(int i);\n\
	int Lonely(int i);\n\
};\n\
class COther\n\
{\n\
public:\n\
	int Parse(int i);\n\
	int Size(int i);\n\
};\n\
class CThird\n\
{\n\
public:\n\
	int SizeOld(int i);\n\
};\n\
int CParser::Parse(int i) { return i; }\n\
int CParser::ParseOld(int i) { return i + 1; }\n\
int CParser::DrawV1(int i) { return i; }\n\
int CParser::DrawV2(int i) { return i + 2; }\n\
int CParser::Lonely(int i) { return i + 3; }\n\
int COther::Parse(int i) { return i; }\n\
int COther::Size(int i) { return i; }\n\
int CThird::SizeOld(int i) { return i; }\n\
int main(void)\n\
{\n\
	CParser	cParser;\n\
	COther	cOther;\n\
	return cParser.Parse(1) + cParser.DrawV1(2) + cOther.Size(3) + cOther.Parse(4);\n\
}\n");

	AssertString("\
Output/NameVariantPair/Main.cpp:5:6: note: [NameVariantPair] CParser::ParseOld(int) is never called, and CParser::Parse, a variant of its name, is: kept beside its replacement?  Delete it (Safe Delete).\n\
Output/NameVariantPair/Main.cpp:7:6: note: [NameVariantPair] CParser::DrawV2(int) is never called, and CParser::DrawV1, a variant of its name, is: kept beside its replacement?  Delete it (Safe Delete).\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  NameVariantPair (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNameVariantPair(void)
{
	BeginTests();

	TestNameVariantPairFound();

	TestStatistics();
}

