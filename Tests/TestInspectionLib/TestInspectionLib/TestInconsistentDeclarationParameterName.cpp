#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// Declarations named otherwise than their definitions: swapped, and one
// renamed.  Not a parameter one of them leaves unnamed, a default value
// (with a comma in it), a function pointer's, names the same, nor names
// differing only in their prefix or case.
//
//////////////////////////////////////////////////////////////////////////
void TestInconsistentDeclarationParameterNameDiffers(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "InconsistentDeclarationParameterName");
	cText.AddWritten("Output/InconsistentDeclarationParameterName/A.h", "\
int Free(int iCount,\n\
         const char* szName);\n\
int Prefix(int iLen, int pcinterruptVector);\n");
	cText.AddWritten("Output/InconsistentDeclarationParameterName/A.cpp", "\
class CA\n\
{\n\
public:\n\
	int	Set(int iWidth, int iHeight);\n\
	int	Same(int iX, int);\n\
	int	Defaults(int iX = 1, const char* szName = \"a,b\");\n\
	int	Pointer(void (*fFunc)(int), int iY);\n\
	int	Unnamed(int, CA*);\n\
};\n\
int CA::Set(int iHeight, int iWidth) { return iWidth; }\n\
int CA::Same(int iX, int iY) { return iX + iY; }\n\
int CA::Defaults(int iX, const char* szName) { return iX; }\n\
int CA::Pointer(void (*fFunc)(int), int iY) { return iY; }\n\
int CA::Unnamed(int i, CA* pc) { return i; }\n\
int Free(int iNumber, const char* szName) { return iNumber; }\n\
int Prefix(int uiLen, int pcInterruptVector) { return uiLen; }\n");

	AssertString("\
Output/InconsistentDeclarationParameterName/A.cpp:4:6: note: [InconsistentDeclarationParameterName] CA::Set(int, int) is declared with iWidth, iHeight where its definition (A.cpp:10) has iHeight, iWidth: one was renamed and the other left.  Rename to match.\n\
Output/InconsistentDeclarationParameterName/A.h:1:5: note: [InconsistentDeclarationParameterName] Free(int, char const*) is declared with iCount where its definition (A.cpp:15) has iNumber: one was renamed and the other left.  Rename to match.\n\
Analysed 2 files: 0 warnings, 2 for review, 0 suppressed.\n\
  InconsistentDeclarationParameterName (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestInconsistentDeclarationParameterName(void)
{
	BeginTests();

	TestInconsistentDeclarationParameterNameDiffers();

	TestStatistics();
}
