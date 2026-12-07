#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A body that only passes its parameters on, each once (in any order, or
// none), whose function one place calls, is found.  Not one that passes
// one twice or an expression, one two places call, a member called from
// outside its class, a virtual function, an overload, nor a callback (its
// address is taken).
//
//////////////////////////////////////////////////////////////////////////
void TestForwardingFunctionCalls(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ForwardingFunction");
	cText.Add("Main.cpp", "\
int Add(int a, int b) { return a + b; }\n\
int Forward(int a, int b) { return Add(a, b); }\n\
int Swapped(int a, int b) { return Add(b, a); }\n\
int Twice(int a, int b) { return Add(a, a); }\n\
int Changed(int a, int b) { return Add(a, b + 1); }\n\
int TwoCallers(int a, int b) { return Add(a, b); }\n\
void Done(void);\n\
void Stop(void) { Done(); }\n\
class CList { public: int Count(int a) { return Add(a, a); } int Get(int a) { return CList::Count(a); } int Size(int a) { return Get(a) + 1; } int Public(int a) { return Count(a); } virtual int Virtual(int a) { return Count(a); } };\n\
int Over(int a) { return Add(a, 1); }\n\
int Over(int a, int b) { return Add(a, b); }\n\
int Use(int a) { CList c; c.Virtual(a); return Forward(a, a) + Swapped(a, a) + Twice(a, a) + Changed(a, a) + TwoCallers(a, a) + c.Size(a) + c.Public(a) + Over(a) + Over(a, a); }\n\
int Other(int a) { Stop(); return TwoCallers(a, a); }\n\
void Done(void) {}\n\
int Callback(int a, int b) { return Add(a, b); }\n\
int (*gpfCallback)(int, int) = Callback;\n");

	AssertString("\
Main.cpp:2:1: note: [ForwardingFunction] Forward(int, int) only calls Add with its parameters, and only Use(int) calls it.  Inline it (Inline Function), so that Use(int) calls Add.\n\
Main.cpp:3:1: note: [ForwardingFunction] Swapped(int, int) only calls Add with its parameters, and only Use(int) calls it.  Inline it (Inline Function), so that Use(int) calls Add.\n\
Main.cpp:8:1: note: [ForwardingFunction] Stop() only calls Done, and only Other(int) calls it.  Inline it (Inline Function), so that Other(int) calls Done.\n\
Main.cpp:9:62: note: [ForwardingFunction] CList::Get(int) only calls CList::Count with its parameters, and only CList::Size(int) calls it.  Inline it (Inline Function), so that CList::Size(int) calls CList::Count.\n\
Analysed 1 files: 0 warnings, 4 for review, 0 suppressed.\n\
  ForwardingFunction (review): 4\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A body inside an #if, or with one in it, may do more under another
// configuration: not found.  An include guard isn't such an #if.
//
//////////////////////////////////////////////////////////////////////////
void TestForwardingFunctionConditional(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ForwardingFunction");
	cText.AddWritten("Output/ForwardingFunction/Shim.h", "\
#ifndef __SHIM_H__\n\
#define __SHIM_H__\n\
int Add(int a, int b);\n\
#if !defined(__W65C816__)\n\
inline int Add32(int a, int b) { return Add(a, b); }\n\
#endif\n\
inline int Pause(int a)\n\
{\n\
#ifdef _WIN32\n\
	return a;\n\
#else\n\
	return Add(a, a);\n\
#endif\n\
}\n\
inline int Plain(int a, int b) { return Add(a, b); }\n\
int Use(int a) { return Add32(a, a) + Pause(a) + Plain(a, a); }\n\
#endif\n");

	AssertString("\
Output/ForwardingFunction/Shim.h:15:1: note: [ForwardingFunction] Plain(int, int) only calls Add with its parameters, and only Use(int) calls it.  Inline it (Inline Function), so that Use(int) calls Add.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  ForwardingFunction (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestForwardingFunction(void)
{
	BeginTests();

	TestForwardingFunctionCalls();
	TestForwardingFunctionConditional();

	TestStatistics();
}

