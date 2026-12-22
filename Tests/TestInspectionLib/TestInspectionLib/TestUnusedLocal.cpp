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
// A local whose writes do something though nothing reads it isn't found: a
// reference (what it is bound to is written), a volatile one, and one of a
// class whose destructor is defined out of it.  A pointer to such a class,
// a pointer to volatile, and one declared beside a reference are.
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedLocalWritesElsewhere(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedLocal");
	cText.AddWritten("Output/UnusedLocal/A.cpp", "\
class CGuard { public: CGuard(void); ~CGuard(void); };\n\
CGuard::CGuard(void) {}\n\
CGuard::~CGuard(void) {}\n\
template<class T> class CKeeper { public: T* mpcT; ~CKeeper() { mpcT = 0; } T* Get(void) { return mpcT; } };\n\
template<class T> class CPlain { public: T* mpcT; T* Get(void) { return mpcT; } };\n\
int Run(int* pi)\n\
{\n\
	int&	iAlias = pi[1];\n\
	volatile int	iDelay;\n\
	CGuard	cGuard;\n\
	CGuard*	pcGuard;\n\
	volatile int*	piPort;\n\
	int&	iOther = pi[2], iBeside;\n\
	CKeeper<CGuard>	cKeeper;\n\
	CPlain<CGuard>	cPlain;\n\
	iAlias = 4;\n\
	iDelay = 0;\n\
	pcGuard = 0;\n\
	piPort = 0;\n\
	iOther = 3;\n\
	iBeside = 3;\n\
	return pi[1];\n\
}\n");

	AssertString("\
Output/UnusedLocal/A.cpp:11:10: warning: [UnusedLocal] Local pcGuard in Run(int*) is assigned but never read.  Remove it and its assignments (Remove variable), keeping any calls in them.\n\
Output/UnusedLocal/A.cpp:12:16: warning: [UnusedLocal] Local piPort in Run(int*) is assigned but never read.  Remove it and its assignments (Remove variable), keeping any calls in them.\n\
Output/UnusedLocal/A.cpp:13:23: warning: [UnusedLocal] Local iBeside in Run(int*) is assigned but never read.  Remove it and its assignments (Remove variable), keeping any calls in them.\n\
Output/UnusedLocal/A.cpp:15:17: warning: [UnusedLocal] Local cPlain in Run(int*) is never used.  Remove it (Remove variable), keeping any call in its initialiser.\n\
Analysed 1 files: 4 warnings, 0 for review, 0 suppressed.\n\
  UnusedLocal (warning): 4\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedLocalReferenceNotWritten(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedLocal");
	cText.AddWritten("Output/UnusedLocal/Bound.cpp", "\
class CGuard { public: CGuard(void); ~CGuard(void); };\n\
CGuard::CGuard(void) {}\n\
CGuard::~CGuard(void) {}\n\
class CDerived : public CGuard { public: int mi; };\n\
int Run(int* pi)\n\
{\n\
	CDerived	cDerived;\n\
	int&	iFirst = pi[0];\n\
	int&	iSecond = pi[1];\n\
	const CGuard&	cHeld = CGuard();\n\
	iSecond = 3;\n\
	return pi[1];\n\
}\n");

	AssertString("\
Output/UnusedLocal/Bound.cpp:8:7: warning: [UnusedLocal] Local iFirst in Run(int*) is never used.  Remove it (Remove variable), keeping any call in its initialiser.\n\
Analysed 1 files: 1 warnings, 0 for review, 0 suppressed.\n\
  UnusedLocal (warning): 1\n", cText.Run(&sz));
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
	TestUnusedLocalWritesElsewhere();
	TestUnusedLocalReferenceNotWritten();

	TestStatistics();
}

