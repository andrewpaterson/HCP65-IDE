#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "InspectionLib/EnumFactScatter.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// An enum's facts in four functions outside Kind.h and Kind.cpp: switches
// whose case groups return or assign what calls nothing, or a chain of
// its values.  One finding at the enum.  A switch doing work for each
// value is dispatch; one case group of facts, or a single compare, isn't
// enough; its own files don't count; another enum in fewer functions
// isn't reported.
//
//////////////////////////////////////////////////////////////////////////
void TestEnumFactScatterScattered(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "EnumFactScatter");
	cText.Add("Kind.h", "\
enum EKind { K_A, K_B, K_C, K_D }; enum ESide { S_LEFT, S_RIGHT }; void Work(int i);\n\
int Size(EKind e);\n");
	cText.Add("Kind.cpp", "\
enum EKind { K_A, K_B, K_C, K_D }; enum ESide { S_LEFT, S_RIGHT }; void Work(int i);\n\
int Size(EKind e) { switch (e) { case K_A: return 1; case K_B: return 2; default: return 4; } }\n");
	cText.Add("A.cpp", "\
enum EKind { K_A, K_B, K_C, K_D }; enum ESide { S_LEFT, S_RIGHT }; void Work(int i);\n\
int A(EKind e, ESide s) { switch (e) { case K_B: return 1; case K_C: return 3; default: return s == S_LEFT; } }\n");
	cText.Add("B.cpp", "\
enum EKind { K_A, K_B, K_C, K_D }; enum ESide { S_LEFT, S_RIGHT }; void Work(int i);\n\
bool B(EKind e) { return e == K_A || e == K_B || e == K_C; }\n\
bool B2(EKind e) { return e == K_A; }\n");
	cText.Add("C.cpp", "\
enum EKind { K_A, K_B, K_C, K_D }; enum ESide { S_LEFT, S_RIGHT }; void Work(int i);\n\
void C(EKind e) { switch (e) { case K_A: Work(1); break; case K_B: Work(2); break; default: break; } }\n\
int C2(EKind e) { switch (e) { case K_A: return 1; default: return 0; } }\n");
	cText.Add("D.cpp", "\
enum EKind { K_A, K_B, K_C, K_D }; enum ESide { S_LEFT, S_RIGHT }; void Work(int i);\n\
int D(EKind e, ESide s) { int i; switch (s) { case S_LEFT: return 0; default: break; } switch (e) { case K_D: i = 1; break; case K_C: i = 2; break; default: i = 0; } return i; }\n");
	cText.Add("E.cpp", "\
enum EKind { K_A, K_B, K_C, K_D }; enum ESide { S_LEFT, S_RIGHT }; void Work(int i);\n\
const char* E(EKind e) { switch (e) { case K_A: return \"a\"; case K_B: return \"b\"; default: return \"\"; } }\n");

	AssertString("\
Kind.h:1:6: note: [EnumFactScatter] EKind has facts of its values written in 4 functions outside its files: A (A.cpp:2), B (B.cpp:2), D (D.cpp:2) and 1 more.  Keep the facts those functions know about its values beside it, in a table or functions of it, and use them.\n\
Analysed 7 files: 0 warnings, 1 for review, 0 suppressed.\n\
  EnumFactScatter (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A result's type, which more functions return than anything declares,
// isn't reported: its values are tested where each call returns.
//
//////////////////////////////////////////////////////////////////////////
void TestEnumFactScatterResult(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "EnumFactScatter");
	cText.Add("Result.h", "\
enum EResult { R_OK, R_ERROR, R_NONE };\n\
EResult Open(void);\n\
EResult Read(void);\n\
EResult Write(void);\n\
EResult Seek(void);\n\
EResult Close(void);\n");
	cText.Add("A.cpp", "\
enum EResult { R_OK, R_ERROR, R_NONE };\n\
bool A(EResult r) { return r == R_OK || r == R_NONE; }\n");
	cText.Add("B.cpp", "\
enum EResult { R_OK, R_ERROR, R_NONE };\n\
bool B(EResult r) { return r == R_ERROR || r == R_NONE; }\n");
	cText.Add("C.cpp", "\
enum EResult { R_OK, R_ERROR, R_NONE };\n\
int C(EResult r) { switch (r) { case R_OK: return 1; case R_ERROR: return 2; default: return 0; } }\n");
	cText.Add("D.cpp", "\
enum EResult { R_OK, R_ERROR, R_NONE };\n\
bool D(EResult r) { return r == R_OK || r == R_ERROR; }\n");

	AssertString("\
Analysed 5 files: 0 warnings, 0 for review, 0 suppressed.\n\
  EnumFactScatter (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestEnumFactScatter(void)
{
	BeginTests();

	TestEnumFactScatterScattered();
	TestEnumFactScatterResult();

	TestStatistics();
}
