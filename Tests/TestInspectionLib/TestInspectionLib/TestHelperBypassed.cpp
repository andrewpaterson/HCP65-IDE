#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "InspectionLib/HelperBypassed.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A free function's expression written out, its parameter filled by
// another operand: call it.  Where what is before it binds more tightly,
// it isn't the expression.  A static helper written out in another file
// is to be moved, unless it is only parameters and literals.  A helper
// with the same expression is a duplicate.
//
//////////////////////////////////////////////////////////////////////////
void TestHelperBypassedFree(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "HelperBypassed");
	cText.Add("Digits.cpp", "\
const char gcFirst = 'A';\n\
static bool IsDigitStatic(char c) { return c >= '1' && c <= '8'; }\n\
bool IsDigit(char c) { return c >= '0' && c <= '9'; }\n\
static bool IsUpper(char c) { return c >= gcFirst && c <= 'Z'; }\n\
bool IsLetter(char c) { return c >= 'a' && c <= 'z'; }\n");
	cText.Add("User.cpp", "\
const char gcFirst = 'A';\n\
bool IsLower(char x) { return x >= 'a' && x <= 'z'; }\n\
int Count(const char* sz, int x)\n\
{\n\
	int i = 0;\n\
	while (sz[i] >= '0' && sz[i] <= '9')\n\
	{\n\
		i++;\n\
	}\n\
	if (x + sz[i] >= '0' && sz[i] <= '9' || (x >= '1' && x <= '8'))\n\
	{\n\
		i++;\n\
	}\n\
	if (sz[0] >= gcFirst && sz[0] <= 'Z')\n\
	{\n\
		i++;\n\
	}\n\
	return i;\n\
}\n");

	AssertString("\
User.cpp:2:1: note: [HelperBypassed] IsLower returns what IsLetter (Digits.cpp:5) does.  Keep one.\n\
User.cpp:6:2: note: [HelperBypassed] This is what IsDigit (Digits.cpp:3) returns.  Call it.\n\
User.cpp:14:2: note: [HelperBypassed] This is what IsUpper (Digits.cpp:4) returns, but it is static in its file.  Move it where both can call it, and call it.\n\
Analysed 2 files: 0 warnings, 3 for review, 0 suppressed.\n\
  HelperBypassed (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A member function's expression of its class's members: written out in
// the class or one derived from it, or after an object of it, call it.
// Another class's member of the same name isn't it, and a loop's bound
// stays a bound.
//
//////////////////////////////////////////////////////////////////////////
void TestHelperBypassedMembers(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "HelperBypassed");
	cText.Add("List.cpp", "\
struct CList\n\
{\n\
	int		miUsed;\n\
	bool	IsEmpty(void) { return miUsed == 0; }\n\
	bool	IsIn(int i) { return i < miUsed + 1; }\n\
	void	Clear(void);\n\
};\n\
struct COther\n\
{\n\
	int		miUsed;\n\
	void	Clear(void) { if (miUsed == 0) { return; } miUsed = 0; }\n\
};\n\
struct CDerived : public CList\n\
{\n\
	void	Clear(void) { if (miUsed == 0) { return; } miUsed = 0; }\n\
};\n\
void CList::Clear(void)\n\
{\n\
	for (int i = 0; i < miUsed + 1; i++) { }\n\
	if (miUsed == 0)\n\
	{\n\
		return;\n\
	}\n\
	miUsed = 0;\n\
}\n\
bool Use(CList* pcList, COther* pcOther)\n\
{\n\
	if (pcOther->miUsed == 0)\n\
	{\n\
		return false;\n\
	}\n\
	return pcList->miUsed == 0;\n\
}\n");

	AssertString("\
List.cpp:15:21: note: [HelperBypassed] This is what CList::IsEmpty (List.cpp:4) returns.  Call it.\n\
List.cpp:20:2: note: [HelperBypassed] This is what CList::IsEmpty (List.cpp:4) returns.  Call it.\n\
List.cpp:32:2: note: [HelperBypassed] This is what CList::IsEmpty (List.cpp:4) returns for pcList.  Call it.\n\
Analysed 1 files: 0 warnings, 3 for review, 0 suppressed.\n\
  HelperBypassed (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A helper of no parameter or member is a constant (a macro's expansion
// returned): not searched for.  A cast names no thing.  Two helpers of
// one expression in two classes, not using their members, are
// duplicates, the member kept as the one more code can call.
//
//////////////////////////////////////////////////////////////////////////
void TestHelperBypassedNotHelpers(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "HelperBypassed");
	cText.Add("Space.cpp", "\
typedef unsigned long size;\n\
bool IsGap(char c) { return c == ' ' || c == '\\t'; }\n\
struct CText { static bool IsBlank(char c) { return c == ' ' || c == '\\t'; } };\n\
size Invalid(void) { return (size)-1 - 2; }\n\
size Index(size i) { return (size)(i - 1); }\n\
size Use(size j, char c)\n\
{\n\
	if (c == ' ' || c == '\\t')\n\
	{\n\
		return (size)(j - 1);\n\
	}\n\
	return (size)-1 - 2;\n\
}\n");

	AssertString("\
Space.cpp:2:1: note: [HelperBypassed] IsGap returns what CText::IsBlank (Space.cpp:3) does.  Keep one.\n\
Space.cpp:8:2: note: [HelperBypassed] This is what CText::IsBlank (Space.cpp:3) returns.  Call it.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  HelperBypassed (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestHelperBypassed(void)
{
	BeginTests();

	TestHelperBypassedFree();
	TestHelperBypassedMembers();
	TestHelperBypassedNotHelpers();

	TestStatistics();
}
