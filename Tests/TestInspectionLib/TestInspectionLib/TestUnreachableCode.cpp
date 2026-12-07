#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A statement after a return, break or continue in its block is found.
// Not a case or a label after one, a statement after the block the jump
// is in, nor one after a jump inside an #if.
//
//////////////////////////////////////////////////////////////////////////
void TestUnreachableCodeJumps(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnreachableCode");
	cText.AddWritten("Output/UnreachableCode/Main.cpp", "\
int giCount;\n\
int Early(int i)\n\
{\n\
	if (i > 3)\n\
	{\n\
		return 1;\n\
	}\n\
	return 0;\n\
	giCount++;\n\
}\n\
int Loop(int i)\n\
{\n\
	while (i > 0)\n\
	{\n\
		i--;\n\
		continue;\n\
		giCount++;\n\
	}\n\
	switch (i)\n\
	{\n\
	case 1:\n\
		giCount = 1;\n\
		break;\n\
	case 2:\n\
		giCount = 2;\n\
		break;\n\
	}\n\
	goto Done;\n\
Done:\n\
	return i;\n\
}\n\
int Configured(int i)\n\
{\n\
#ifndef _WIN32\n\
	return 0;\n\
#endif\n\
	return i;\n\
}\n");

	AssertString("\
Output/UnreachableCode/Main.cpp:9:2: note: [UnreachableCode] This statement can't be reached: the return before it (line 8) leaves the block.  Delete it, or move it before the return.\n\
Output/UnreachableCode/Main.cpp:17:3: note: [UnreachableCode] This statement can't be reached: the continue before it (line 16) leaves the block.  Delete it, or move it before the continue.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  UnreachableCode (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnreachableCode(void)
{
	BeginTests();

	TestUnreachableCodeJumps();

	TestStatistics();
}

