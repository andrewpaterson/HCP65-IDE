#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// An enum's enumerators nothing names are found, in one finding that
// names them.  Not its first, a bound (Num, Max...), nor any of an enum
// something casts to.  The arrays the enum's count sizes are named.
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedEnumeratorFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedEnumerator");
	cText.AddWritten("Output/UnusedEnumerator/Main.cpp", "\
enum EColour\n\
{\n\
	C_None,\n\
	C_Red,\n\
	C_Green,\n\
	C_Blue,\n\
	C_NumColours,\n\
};\n\
enum EShape\n\
{\n\
	S_Square,\n\
	S_Round,\n\
	S_Oval,\n\
};\n\
enum ECommand\n\
{\n\
	CMD_Load,\n\
	CMD_Save,\n\
	CMD_Quit,\n\
};\n\
const char*	gaszColours[C_NumColours] =\n\
{\n\
	\"none\", \"red\", \"green\", \"blue\",\n\
};\n\
int	gaiColours[C_NumColours] = { 0, 1, 2, 3 };\n\
int main(void)\n\
{\n\
	EColour		eColour;\n\
	EShape		eShape;\n\
	ECommand	eCommand;\n\
	int			iRead;\n\
	iRead = 2;\n\
	eColour = C_Red;\n\
	eShape = S_Round;\n\
	eCommand = (ECommand)iRead;\n\
	return (eColour == C_Red) + (eShape == S_Round) + (eCommand == CMD_Load);\n\
}\n");

	AssertString("\
Output/UnusedEnumerator/Main.cpp:5:2: note: [UnusedEnumerator] 2 of EColour's 5 enumerators are never used in this solution: C_Green, C_Blue.  Delete what isn't wanted (Safe Delete).  gaszColours and gaiColours are sized by C_NumColours: Safe Delete takes an enumerator's row out of each too.\n\
Output/UnusedEnumerator/Main.cpp:13:2: note: [UnusedEnumerator] EShape::S_Oval is never used in this solution.  Delete what isn't wanted (Safe Delete).\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  UnusedEnumerator (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedEnumerator(void)
{
	BeginTests();

	TestUnusedEnumeratorFound();

	TestStatistics();
}

