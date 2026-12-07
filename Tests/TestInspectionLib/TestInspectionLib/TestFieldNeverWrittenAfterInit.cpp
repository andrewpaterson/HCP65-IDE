#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A field set only in its Init, always to the same constant, and read is
// found.  Not one set from a parameter, one changed after, a bool (that
// is DeadOption's), nor one never read.
//
//////////////////////////////////////////////////////////////////////////
void TestFieldNeverWrittenAfterInitFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "FieldNeverWrittenAfterInit");
	cText.AddWritten("Output/FieldNeverWrittenAfterInit/Main.cpp", "\
class CBuffer\n\
{\n\
public:\n\
	int		miLimit;\n\
	int		miSize;\n\
	int		miUsed;\n\
	int		miSpare;\n\
	bool	mbOpen;\n\
	void	Init(int iSize);\n\
	void	Add(void);\n\
	int		Free(void);\n\
};\n\
void CBuffer::Init(int iSize)\n\
{\n\
	miLimit = 1024;\n\
	miSize = iSize;\n\
	miUsed = 0;\n\
	miSpare = 7;\n\
	mbOpen = true;\n\
}\n\
void CBuffer::Add(void)\n\
{\n\
	miUsed++;\n\
}\n\
int CBuffer::Free(void)\n\
{\n\
	return mbOpen ? miLimit - miSize - miUsed : 0;\n\
}\n\
int main(void)\n\
{\n\
	CBuffer	cBuffer;\n\
	cBuffer.Init(3);\n\
	cBuffer.Add();\n\
	return cBuffer.Free();\n\
}\n");

	AssertString("\
Output/FieldNeverWrittenAfterInit/Main.cpp:4:7: note: [FieldNeverWrittenAfterInit] CBuffer::miLimit is only set where its object starts, always to 1024, and never changes.  Make it a constant (static const or #define) and delete the field.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  FieldNeverWrittenAfterInit (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFieldNeverWrittenAfterInit(void)
{
	BeginTests();

	TestFieldNeverWrittenAfterInitFound();

	TestStatistics();
}

