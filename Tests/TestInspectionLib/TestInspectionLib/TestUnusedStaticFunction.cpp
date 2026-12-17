#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// Unused, used, used only by itself, by its address, and in an unnamed
// namespace.
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedStaticFunctionUnits(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init();
	cText.Add("A.cpp", "\
static int Unused(void) { return 1; }\n\
static int Used(void) { return 2; }\n\
static int Recurse(int i) { return (i > 0) ? Recurse(i - 1) : 0; }\n\
static void Handler(void) {}\n\
static int Declared(void);\n\
static int Declared(void) { return 3; }\n\
namespace\n\
{\n\
	int Hidden(void) { return 4; }\n\
	int Shown(void) { return 5; }\n\
}\n\
struct SPart { static int Make(void) { return 6; } };\n\
void (*gpfHandler)(void) = Handler;\n\
int Open(void) { return Used() + Shown(); }\n");

	AssertString("\
A.cpp:1:12: warning: [UnusedStaticFunction] Unused() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
A.cpp:3:12: warning: [UnusedStaticFunction] Recurse(int) is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
A.cpp:6:12: warning: [UnusedStaticFunction] Declared() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
A.cpp:9:6: warning: [UnusedStaticFunction] (anonymous)::Hidden() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
Analysed 1 files: 4 warnings, 0 for review, 0 suppressed.\n\
  UnusedStaticFunction (warning): 4\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two files' static functions of one name have one key: each is judged
// by its own file.  A header's static function isn't judged at all.
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedStaticFunctionSameName(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init();
	cText.Add("A.cpp", "\
static int Count(void) { return 1; }\n\
int OpenA(void) { return Count(); }\n");
	cText.Add("B.cpp", "\
static int Count(void) { return 2; }\n\
int OpenB(void) { return 0; }\n");
	cText.Add("C.h", "\
static int Helper(void) { return 3; }\n");

	AssertString("\
B.cpp:1:12: warning: [UnusedStaticFunction] Count() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
Analysed 3 files: 1 warnings, 0 for review, 0 suppressed.\n\
  UnusedStaticFunction (warning): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No check reports a finding in a ThirdParty folder: code the house
// doesn't change (CAnalysis::IsThirdParty).
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedStaticFunctionThirdParty(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init();
	cText.Add("ThirdParty/Zlib/A.cpp", "\
static int Unused(void) { return 1; }\n");
	cText.Add("B.cpp", "\
static int Unused(void) { return 1; }\n");

	AssertString("\
B.cpp:1:12: warning: [UnusedStaticFunction] Unused() is static and nothing in its file calls it, so nothing can.  Delete it (Safe Delete).\n\
Analysed 2 files: 1 warnings, 0 for review, 0 suppressed.\n\
  UnusedStaticFunction (warning): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedStaticFunction(void)
{
	BeginTests();

	TestUnusedStaticFunctionUnits();
	TestUnusedStaticFunctionSameName();
	TestUnusedStaticFunctionThirdParty();

	TestStatistics();
}

