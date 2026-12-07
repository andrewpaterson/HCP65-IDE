#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "InspectionLib/UnusedLibraryFunction.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A program's function nothing calls but itself is found, at its
// declaration.  Not one whose address is taken, a constructor, destructor,
// operator or virtual function, a private, static or extern "C" one, main,
// one whose name another body has (a template's call the index can't
// resolve), nor a library's.
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedFunctionProgram(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedFunction");
	cText.mcAnalysis.AddProgramFile("Main.cpp");
	cText.Add("Main.cpp", "\
int LibUsed(void);\n\
int Helper(void) { return 1; }\n\
int Dead(void) { return 2; }\n\
int Recurse(int i) { return i ? Recurse(i - 1) : 0; }\n\
int Pointed(void) { return 3; }\n\
int (*gpfPointed)(void) = Pointed;\n\
class CApp\n\
{\n\
public:\n\
	CApp() {}\n\
	~CApp() {}\n\
	void	Run(void);\n\
	void	Stop(void);\n\
	void	Reached(void) {}\n\
	virtual void	Draw(void) {}\n\
	bool	operator==(const CApp& c) { return true; }\n\
private:\n\
	void	Hidden(void) {}\n\
};\n\
void CApp::Run(void) { Helper(); LibUsed(); }\n\
void CApp::Stop(void) {}\n\
extern \"C\" void Interrupt(void) {}\n\
static void Internal(void) {}\n\
template<class M> void Reach(M* p) { p->Reached(); }\n\
int main(void) { CApp c; c.Run(); return 0; }\n");
	cText.Add("Lib.cpp", "\
int LibUsed(void) { return 1; }\n\
int LibUnused(void) { return 2; }\n\
class CList { public: void Add(int i); void Remove(int i) {} };\n\
void CList::Add(int i) {}\n");

	AssertString("\
Main.cpp:3:5: note: [UnusedFunction] Dead() is never called.  Delete it (Safe Delete).\n\
Main.cpp:4:5: note: [UnusedFunction] Recurse(int) is never called.  Delete it (Safe Delete).\n\
Main.cpp:13:7: note: [UnusedFunction] CApp::Stop() is never called.  Delete it (Safe Delete).\n\
Main.cpp:24:24: note: [UnusedFunction] Reach(M*) is never called.  Delete it (Safe Delete).\n\
Analysed 2 files: 0 warnings, 4 for review, 0 suppressed.\n\
  UnusedFunction (review): 4\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A library's function nothing in the solution calls is for review: another
// solution may call it.  A program's isn't judged.
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedFunctionLibrary(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedLibraryFunction");
	cText.mcAnalysis.AddProgramFile("Main.cpp");
	cText.Add("Main.cpp", "\
int LibUsed(void);\n\
int Helper(void) { return 1; }\n\
int Dead(void) { return 2; }\n\
int Recurse(int i) { return i ? Recurse(i - 1) : 0; }\n\
int Pointed(void) { return 3; }\n\
int (*gpfPointed)(void) = Pointed;\n\
class CApp\n\
{\n\
public:\n\
	CApp() {}\n\
	~CApp() {}\n\
	void	Run(void);\n\
	void	Stop(void);\n\
	void	Reached(void) {}\n\
	virtual void	Draw(void) {}\n\
	bool	operator==(const CApp& c) { return true; }\n\
private:\n\
	void	Hidden(void) {}\n\
};\n\
void CApp::Run(void) { Helper(); LibUsed(); }\n\
void CApp::Stop(void) {}\n\
extern \"C\" void Interrupt(void) {}\n\
static void Internal(void) {}\n\
template<class M> void Reach(M* p) { p->Reached(); }\n\
int main(void) { CApp c; c.Run(); return 0; }\n");
	cText.Add("Lib.cpp", "\
int LibUsed(void) { return 1; }\n\
int LibUnused(void) { return 2; }\n\
class CList { public: void Add(int i); void Remove(int i) {} };\n\
void CList::Add(int i) {}\n");

	AssertString("\
Lib.cpp:2:5: note: [UnusedLibraryFunction] LibUnused() is a library's and nothing in this solution calls it.  If no other solution does, delete it (Safe Delete).\n\
Lib.cpp:3:28: note: [UnusedLibraryFunction] CList::Add(int) is a library's and nothing in this solution calls it.  If no other solution does, delete it (Safe Delete).\n\
Lib.cpp:3:45: note: [UnusedLibraryFunction] CList::Remove(int) is a library's and nothing in this solution calls it.  If no other solution does, delete it (Safe Delete).\n\
Analysed 2 files: 0 warnings, 3 for review, 0 suppressed.\n\
  UnusedLibraryFunction (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedFunction(void)
{
	BeginTests();

	TestUnusedFunctionProgram();
	TestUnusedFunctionLibrary();

	TestStatistics();
}

