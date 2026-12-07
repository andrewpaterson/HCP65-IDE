#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A program's functions only dead ones call are found: the helpers of one
// nothing calls, two that only call each other, a private member only a
// dead member calls.  Not the dead one itself (UnusedFunction's), one a run
// function calls too, nor one a library's function calls (another
// solution may run it), nor what that one calls (Leaf).
//
//////////////////////////////////////////////////////////////////////////
void TestDeadClusterProgram(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "DeadCluster");
	cText.mcAnalysis.AddProgramFile("Main.cpp");
	cText.Add("Main.cpp", "\
int Helper(int i);\n\
int Leaf(void) { return 1; }\n\
int Helper(int i) { return i + Leaf(); }\n\
int Dead(void) { return Helper(2); }\n\
int PingA(int i);\n\
int PingB(int i) { return i ? PingA(i - 1) : 0; }\n\
int PingA(int i) { return i ? PingB(i - 1) : 1; }\n\
int Shared(void) { return 3; }\n\
int Used(void) { return Shared(); }\n\
int Kept(void) { return Leaf(); }\n\
class CApp\n\
{\n\
public:\n\
	void	Run(void);\n\
	void	Unused(void);\n\
private:\n\
	int		Count(void) { return 4; }\n\
};\n\
void CApp::Unused(void) { Count(); Shared(); }\n\
void CApp::Run(void) { Used(); }\n\
int main(void) { CApp c; c.Run(); return 0; }\n");
	cText.Add("Lib.cpp", "\
int Kept(void);\n\
int LibCalls(void) { return Kept(); }\n");

	AssertString("\
Main.cpp:1:5: note: [DeadCluster] Helper(int) is called only by functions that are never run: Dead() (Main.cpp:4).  Delete them together (Safe Delete).\n\
Main.cpp:5:5: note: [DeadCluster] PingA(int) is called only by functions that are never run: PingB(int) (Main.cpp:6).  Delete them together (Safe Delete).\n\
Main.cpp:6:5: note: [DeadCluster] PingB(int) is called only by functions that are never run: PingA(int) (Main.cpp:7).  Delete them together (Safe Delete).\n\
Main.cpp:17:7: note: [DeadCluster] CApp::Count() is called only by functions that are never run: CApp::Unused() (Main.cpp:19).  Delete them together (Safe Delete).\n\
Analysed 2 files: 0 warnings, 4 for review, 0 suppressed.\n\
  DeadCluster (review): 4\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDeadCluster(void)
{
	BeginTests();

	TestDeadClusterProgram();

	TestStatistics();
}

