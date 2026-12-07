#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A function declared in three source files is found once, at its first
// declaration; one in a header and a source file too.  Not a function and
// a template the index gives one key, in one file, nor one defined in two
// files (two programs' TestMutex, each declared by its own main).
//
//////////////////////////////////////////////////////////////////////////
void TestRedundantDeclarationFiles(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RedundantDeclaration");
	cText.Add("Shared.h", "\
int Shared(int i);\n\
int Get(int i);\n\
template<class M> M Get(int i);\n");
	cText.Add("A.cpp", "\
void Helper(void);\n\
void Helper(void) {}\n\
int Shared(int i) { return i; }\n");
	cText.Add("B.cpp", "\
void Helper(void);\n\
int Shared(int i);\n\
int UseB(void) { Helper(); return Shared(1); }\n");
	cText.Add("C.cpp", "\
void Helper(void);\n\
int UseC(void) { Helper(); return 0; }\n");
	cText.Add("MainA.cpp", "\
void TestMutex(void);\n\
int MainA(void) { TestMutex(); return 0; }\n");
	cText.Add("MutexA.cpp", "\
void TestMutex(void) {}\n");
	cText.Add("MainB.cpp", "\
void TestMutex(void);\n\
int MainB(void) { TestMutex(); return 0; }\n");
	cText.Add("MutexB.cpp", "\
void TestMutex(void) { int i = 0; }\n");

	AssertString("\
A.cpp:1:6: note: [RedundantDeclaration] Helper() is declared in 3 files: here and B.cpp:1 and 1 other place.  Declare it once, in a header they include.\n\
B.cpp:2:5: note: [RedundantDeclaration] Shared(int) is declared in 2 files: here and Shared.h:1.  Keep the header's, and include the header where the others are.\n\
Analysed 8 files: 0 warnings, 2 for review, 0 suppressed.\n\
  RedundantDeclaration (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRedundantDeclaration(void)
{
	BeginTests();

	TestRedundantDeclarationFiles();

	TestStatistics();
}

