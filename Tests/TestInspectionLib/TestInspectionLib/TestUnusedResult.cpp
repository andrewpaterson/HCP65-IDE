#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A function whose every call is a statement of its own is found.  Not
// one a call reads, one returning void, its own class or its parameter's
// type, one whose name another class's read function has, a builder's
// pointer when its family's are read, nor one whose address is taken.
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedResultFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedResult");
	cText.AddWritten("Output/UnusedResult/Main.cpp", "\
struct SVec\n\
{\n\
	int	iX;\n\
};\n\
SVec* VecSet(SVec* psDest, int iX) { psDest->iX = iX; return psDest; }\n\
class CList\n\
{\n\
public:\n\
	int		miCount;\n\
	int		Add(int i) { miCount += i; return miCount; }\n\
	int		Remove(int i) { miCount -= i; return miCount; }\n\
	void	Clear(void) { miCount = 0; }\n\
	CList*	Append(int i) { miCount += i; return this; }\n\
	int		Size(void) { return miCount; }\n\
};\n\
class CSet\n\
{\n\
public:\n\
	int		Size(void) { return 1; }\n\
};\n\
class CBuilder\n\
{\n\
public:\n\
	SVec	msVec;\n\
	SVec*	AddPoint(void) { return &msVec; }\n\
	SVec*	AddLine(void) { return &msVec; }\n\
	int		Count(void) { return 1; }\n\
};\n\
void Call(int (CBuilder::*Count)(void));\n\
int main(void)\n\
{\n\
	CList	cList;\n\
	CSet	cSet;\n\
	SVec	sVec;\n\
	cList.Clear();\n\
	cList.Add(2);\n\
	cList.Add(3);\n\
	cList.Remove(1);\n\
	cList.Append(4);\n\
	cSet.Size();\n\
	VecSet(&sVec, 5);\n\
	CBuilder	cBuilder;\n\
	cBuilder.AddLine();\n\
	cBuilder.AddPoint()->iX = 6;\n\
	cBuilder.Count();\n\
	Call(&CBuilder::Count);\n\
	return cList.Remove(0) + cList.Size();\n\
}\n");

	AssertString("\
Output/UnusedResult/Main.cpp:10:7: note: [UnusedResult] No call of CList::Add(int) (2 calls in this solution) reads its result.  Make it return void, or use the result where it is called.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  UnusedResult (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedResult(void)
{
	BeginTests();

	TestUnusedResultFound();

	TestStatistics();
}

