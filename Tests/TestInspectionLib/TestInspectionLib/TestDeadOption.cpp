#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A bool or enum field its Init (or its default initialiser) sets, read,
// and never set to anything else is found.  Not one set to two values,
// to a variable, one set only outside its Init (a zeroed struct's), one
// whose address is taken or that a macro is given, nor one of a class
// that zeroes itself.
//
//////////////////////////////////////////////////////////////////////////
void TestDeadOptionFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "DeadOption");
	cText.AddWritten("Output/DeadOption/Main.cpp", "\
void* memset(void* pv, int i, unsigned long ul);\n\
#define TAKE(x) Take(&x)\n\
void Take(bool* pb);\n\
enum EMode\n\
{\n\
	M_Fast,\n\
	M_Slow,\n\
};\n\
class CFile\n\
{\n\
public:\n\
	bool	mbReset;\n\
	EMode	meMode;\n\
	bool	mbOpen;\n\
	bool	mbDirty;\n\
	bool	mbShared = false;\n\
	bool	mbTaken;\n\
	bool	mbMacro;\n\
	void	Init(bool bDirty);\n\
	void	Open(void);\n\
	int		Read(void);\n\
};\n\
struct SNode\n\
{\n\
	bool	bLeaf;\n\
};\n\
class CZeroed\n\
{\n\
public:\n\
	bool	mbFull;\n\
	void	Init(void) { memset(this, 0, sizeof(CZeroed)); mbFull = true; }\n\
	bool	IsFull(void) { return mbFull; }\n\
};\n\
void CFile::Init(bool bDirty)\n\
{\n\
	mbReset = true;\n\
	meMode = EMode::M_Fast;\n\
	mbOpen = false;\n\
	mbDirty = bDirty;\n\
	mbTaken = false;\n\
	mbMacro = false;\n\
	Take(&mbTaken);\n\
	TAKE(mbMacro);\n\
}\n\
void CFile::Open(void)\n\
{\n\
	mbOpen = true;\n\
}\n\
int CFile::Read(void)\n\
{\n\
	SNode	sNode;\n\
	memset(&sNode, 0, sizeof(SNode));\n\
	sNode.bLeaf = true;\n\
	if (mbReset || mbOpen || mbDirty || mbShared || mbTaken || mbMacro || sNode.bLeaf)\n\
	{\n\
		return 1;\n\
	}\n\
	return meMode == M_Slow ? 2 : 0;\n\
}\n\
int main(void)\n\
{\n\
	CFile	cFile;\n\
	CZeroed	cZeroed;\n\
	cFile.Init(true);\n\
	cFile.Open();\n\
	cZeroed.Init();\n\
	return cFile.Read() + cZeroed.IsFull();\n\
}\n");

	AssertString("\
Output/DeadOption/Main.cpp:12:7: note: [DeadOption] CFile::mbReset is only ever set to true (1 place), so the code that tests it for another value never runs.  Set it where it should change, or make it a constant and delete that code.\n\
Output/DeadOption/Main.cpp:13:8: note: [DeadOption] CFile::meMode is only ever set to M_Fast (1 place), so the code that tests it for another value never runs.  Set it where it should change, or make it a constant and delete that code.\n\
Output/DeadOption/Main.cpp:16:7: note: [DeadOption] CFile::mbShared is only ever set to false (1 place), so the code that tests it for another value never runs.  Set it where it should change, or make it a constant and delete that code.\n\
Analysed 1 files: 0 warnings, 3 for review, 0 suppressed.\n\
  DeadOption (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDeadOption(void)
{
	BeginTests();

	TestDeadOptionFound();

	TestStatistics();
}

