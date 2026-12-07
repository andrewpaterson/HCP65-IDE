#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "InspectionLib/RepeatedValueSet.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// The same three enumerators tested by an || chain, an && chain of !=,
// and a case group returning true, in three files: a finding at each.
// Two values aren't a set; a case group that does work isn't a test; a
// chain over two expressions isn't one chain; a compare that is an
// operand of && isn't in an || chain.
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedValueSetNoHelper(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RepeatedValueSet");
	cText.Add("Token.h", "\
enum EToken { T_PLUS, T_MINUS, T_STAR, T_SLASH, T_OTHER };\n\
void Work(int i);\n");
	cText.Add("A.cpp", "\
enum EToken { T_PLUS, T_MINUS, T_STAR, T_SLASH, T_OTHER };\n\
int First(EToken e, int x)\n\
{\n\
	if (e == T_PLUS || e == T_MINUS || e == T_STAR)\n\
	{\n\
		x++;\n\
	}\n\
	if (e == T_PLUS || e == T_MINUS)\n\
	{\n\
		x--;\n\
	}\n\
	return x;\n\
}\n\
bool Fourth(EToken e, EToken f) { return e == T_PLUS || e == T_MINUS || (e == T_STAR && f == T_OTHER); }\n");
	cText.Add("B.cpp", "\
enum EToken { T_PLUS, T_MINUS, T_STAR, T_SLASH, T_OTHER };\n\
bool Second(EToken e, EToken f)\n\
{\n\
	bool	b;\n\
	b = (e != T_STAR) && (e != T_MINUS) && (e != T_PLUS);\n\
	return b || (e == T_PLUS || f == T_MINUS || e == T_STAR);\n\
}\n");
	cText.Add("C.cpp", "\
enum EToken { T_PLUS, T_MINUS, T_STAR, T_SLASH, T_OTHER }; void Work(int i);\n\
bool Third(EToken e)\n\
{\n\
	switch (e)\n\
	{\n\
	case T_PLUS:\n\
	case T_MINUS:\n\
	case T_STAR:\n\
		Work(1);\n\
		break;\n\
	default:\n\
		break;\n\
	}\n\
	switch (e)\n\
	{\n\
	case T_MINUS:\n\
	case T_STAR:\n\
	case T_PLUS:\n\
		return true;\n\
	}\n\
	return false;\n\
}\n");

	AssertString("\
A.cpp:4:2: warning: [RepeatedValueSet] {T_MINUS, T_PLUS, T_STAR} is tested here and in Second (B.cpp:5) and 1 other place.  Write a function that tests it, beside the values, and call it in each place.\n\
B.cpp:5:2: warning: [RepeatedValueSet] {T_MINUS, T_PLUS, T_STAR} is tested here and in First (A.cpp:4) and 1 other place.  Write a function that tests it, beside the values, and call it in each place.\n\
C.cpp:16:2: warning: [RepeatedValueSet] {T_MINUS, T_PLUS, T_STAR} is tested here and in First (A.cpp:4) and 1 other place.  Write a function that tests it, beside the values, and call it in each place.\n\
Analysed 4 files: 3 warnings, 0 for review, 0 suppressed.\n\
  RepeatedValueSet (warning): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function whose body is the test is a helper: the others are told to
// call the one in a header, and another helper of the same set is one to
// remove.
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedValueSetHelper(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RepeatedValueSet");
	cText.Add("Token.h", "\
enum EToken { T_PLUS, T_MINUS, T_STAR, T_SLASH, T_OTHER };\n\
inline bool IsSum(EToken e) { return e == T_PLUS || e == T_MINUS || e == T_SLASH; }\n");
	cText.Add("A.cpp", "\
enum EToken { T_PLUS, T_MINUS, T_STAR, T_SLASH, T_OTHER };\n\
int First(EToken e, int x)\n\
{\n\
	if (e == T_SLASH || e == T_MINUS || e == T_PLUS)\n\
	{\n\
		x++;\n\
	}\n\
	return x;\n\
}\n\
static bool IsAdding(EToken e)\n\
{\n\
	switch (e)\n\
	{\n\
	case T_PLUS:\n\
	case T_MINUS:\n\
	case T_SLASH:\n\
		return true;\n\
	default:\n\
		return false;\n\
	}\n\
}\n");

	AssertString("\
A.cpp:4:2: warning: [RepeatedValueSet] {T_MINUS, T_PLUS, T_SLASH} is what IsSum (Token.h:2) tests.  Call it.\n\
A.cpp:14:2: warning: [RepeatedValueSet] IsAdding tests {T_MINUS, T_PLUS, T_SLASH}, as IsSum (Token.h:2) does.  Keep one.\n\
Analysed 2 files: 2 warnings, 0 for review, 0 suppressed.\n\
  RepeatedValueSet (warning): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// String sets: two places in one file aren't enough, three are; each
// function that is only the test is a helper, the first the one to keep.
// Character sets are compared only within a folder, but a helper
// other files can call, a member, is named to every folder.
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedValueSetLiterals(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RepeatedValueSet");
	cText.Add("Strings.cpp", "\
//Names.\n\
struct SName { bool operator==(const char* sz) const; };\n\
bool A(SName& s) { return s == \"red\" || s == \"green\" || s == \"blue\"; }\n\
bool B(SName& s) { return s == \"blue\" || s == \"green\" || s == \"red\"; }\n\
bool C(SName& s) { return s == \"one\" || s == \"two\" || s == \"three\"; }\n\
bool D(SName& s) { return s == \"one\" || s == \"two\" || s == \"three\"; }\n\
bool E(SName& s) { return s == \"one\" || s == \"two\" || s == \"three\"; }\n");
	cText.Add("Left/Chars.cpp", "\
bool IsOpen(char c) { return c == '(' || c == '[' || c == '{'; }\n");
	cText.Add("Right/Chars.cpp", "\
bool Opens(char c) { return c == '(' || c == '[' || c == '{'; }\n");
	cText.Add("Base/Brackets.cpp", "\
struct CBrackets { static bool IsClosing(char c); };\n\
bool CBrackets::IsClosing(char c) { return ((c == ')') || (c == ']') || (c == '}')); }\n");
	cText.Add("Left/Close.cpp", "\
int Close(char c) { if (c == '}' || c == ')' || c == ']') { return 1; } return 0; }\n");

	AssertString("\
Left/Close.cpp:1:21: warning: [RepeatedValueSet] {')', ']', '}'} is what CBrackets::IsClosing (Brackets.cpp:2) tests.  Call it.\n\
Strings.cpp:6:20: warning: [RepeatedValueSet] D tests {\"one\", \"three\", \"two\"}, as C (Strings.cpp:5) does.  Keep one.\n\
Strings.cpp:7:20: warning: [RepeatedValueSet] E tests {\"one\", \"three\", \"two\"}, as C (Strings.cpp:5) does.  Keep one.\n\
Analysed 5 files: 3 warnings, 0 for review, 0 suppressed.\n\
  RepeatedValueSet (warning): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedValueSet(void)
{
	BeginTests();

	TestRepeatedValueSetNoHelper();
	TestRepeatedValueSetHelper();
	TestRepeatedValueSetLiterals();

	TestStatistics();
}
