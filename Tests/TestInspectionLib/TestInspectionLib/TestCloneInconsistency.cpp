#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "InspectionLib/CloneInconsistency.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A function copied for another struct, its type renamed in the
// declaration and the cast but not in the sizeof: a finding at the
// sizeof's statement.  The original isn't reported: it has SA in all
// three places.
//
//////////////////////////////////////////////////////////////////////////
void TestCloneInconsistencyMissed(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "CloneInconsistency");
	cText.Add("A.cpp", "\
struct SA { int a; };\n\
struct SB { int a; int b; };\n\
void* Allocate(int iSize);\n\
int MakeA(int iCount)\n\
{\n\
	SA* ps;\n\
	int i;\n\
	ps = (SA*)Allocate(sizeof(SA) * iCount);\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		ps[i].a = i;\n\
	}\n\
	return iCount;\n\
}\n\
int MakeB(int iCount)\n\
{\n\
	SB* ps;\n\
	int i;\n\
	ps = (SB*)Allocate(sizeof(SA) * iCount);\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		ps[i].a = i;\n\
		ps[i].b = 0;\n\
	}\n\
	return iCount;\n\
}\n");

	AssertString("\
A.cpp:19:2: note: [CloneInconsistency] MakeB has SA here, as MakeA (A.cpp:4) does, but SB in the 2 other places it has SA: a rename missed when copying?  Check what it should be.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  CloneInconsistency (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same copy with the name used again elsewhere in it: a name of its
// own there, not one left from the copy, so not reported.
//
//////////////////////////////////////////////////////////////////////////
void TestCloneInconsistencyOwnName(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "CloneInconsistency");
	cText.Add("A.cpp", "\
struct SA { int a; };\n\
struct SB { int a; int b; };\n\
void* Allocate(int iSize);\n\
int MakeA(int iCount)\n\
{\n\
	SA* ps;\n\
	int i;\n\
	ps = (SA*)Allocate(sizeof(SA) * iCount);\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		ps[i].a = i;\n\
	}\n\
	return iCount;\n\
}\n\
int MakeB(int iCount)\n\
{\n\
	SB* ps;\n\
	int i;\n\
	ps = (SB*)Allocate(sizeof(SA) * iCount);\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		ps[i].a = i;\n\
		ps[i].b = sizeof(SA);\n\
	}\n\
	return iCount;\n\
}\n");

	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  CloneInconsistency (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCloneInconsistency(void)
{
	BeginTests();

	TestCloneInconsistencyMissed();
	TestCloneInconsistencyOwnName();

	TestStatistics();
}
