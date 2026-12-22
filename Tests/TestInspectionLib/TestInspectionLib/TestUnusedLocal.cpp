#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A local never named again, and one only assigned, are found; one read,
// one whose address a call is given, one a macro declares, one of a class
// with a destructor (a guard, a holder) and one incremented in a test
// aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedLocalReads(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedLocal");
	cText.Add("A.cpp", "\
#define DECLARE_INDEX int iIndex\n\
int Count(int* pi) { return *pi; }\n\
int Open(void)\n\
{\n\
	int iUnused;\n\
	int iWritten;\n\
	int iRead;\n\
	int iCalled = Count(&iRead);\n\
	DECLARE_INDEX;\n\
	iWritten = 3;\n\
	iWritten++;\n\
	iRead = 2;\n\
	return iRead + iCalled;\n\
}\n\
void Loop(void)\n\
{\n\
	int i;\n\
	for (i = 0; i < 3; i++)\n\
	{\n\
	}\n\
	for (int j = 0; ; )\n\
	{\n\
		break;\n\
	}\n\
}\n\
class CGuard { public: CGuard(int* pi) {} ~CGuard() {} };\n\
template<class M> class Ptr { public: M* mp; ~Ptr() {} void operator=(M* p) { mp = p; } };\n\
class CPlain { public: int i; };\n\
int Guarded(int* pi)\n\
{\n\
	CGuard	cGuard(pi);\n\
	Ptr<CPlain>	pHeld;\n\
	CPlain	cPlain;\n\
	int		iCount;\n\
	pHeld = &cPlain;\n\
	iCount = 0;\n\
	if (iCount++ > 3) { return 1; }\n\
	return 0;\n\
}\n");

	AssertString("\
A.cpp:5:6: warning: [UnusedLocal] Local iUnused in Open() is never used.  Remove it (Remove variable), keeping any call in its initialiser.\n\
A.cpp:6:6: warning: [UnusedLocal] Local iWritten in Open() is assigned but never read.  Remove it and its assignments (Remove variable), keeping any calls in them.\n\
A.cpp:21:11: warning: [UnusedLocal] Local j in Loop() is never used.  Remove it (Remove variable), keeping any call in its initialiser.\n\
Analysed 1 files: 3 warnings, 0 for review, 0 suppressed.\n\
  UnusedLocal (warning): 3\n", cText.Run(&sz));
	//Remove variable fixes either, from the local's key, which is its place.
	AssertInt(IF_RemoveVariable, cText.mcAnalysis.GetFinding(0)->eFix);
	AssertInt(IF_RemoveVariable, cText.mcAnalysis.GetFinding(1)->eFix);
	AssertChar('@', cText.mcAnalysis.GetFinding(1)->szSymbol.Text()[0]);
	AssertTrue(cText.mcAnalysis.GetFinding(1)->szSymbol.EndsWith(":iWritten"));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedLocal(void)
{
	BeginTests();

	TestUnusedLocalReads();

	TestStatistics();
}

