#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// Letter tests written out, each reported at its statement with the
// helper: a letter or '_' (IsAsciiNameStart) in any order, a letter, a
// digit or '_' (IsAsciiNameCharacter), a subject that is an element or
// a dereference, one in a loop's condition (at the loop), one in an if
// inside a loop (at the if, not the loop too), and one with a further
// term (the ranges are still the helper's).
//
//////////////////////////////////////////////////////////////////////////
void TestCharacterTestFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "CharacterTest");
	cText.Add("A.cpp", "\
bool Start(char c)\n\
{\n\
	return ((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || (c == '_');\n\
}\n\
bool Middle(char c)\n\
{\n\
	return (c == '_') || ((c >= '0') && (c <= '9')) || ((c >= 'A') && (c <= 'Z')) || ((c >= 'a') && (c <= 'z'));\n\
}\n\
bool First(const char* sz)\n\
{\n\
	return (sz[0] >= 'a' && sz[0] <= 'z') || (sz[0] >= 'A' && sz[0] <= 'Z') || (sz[0] == '_');\n\
}\n\
const char* Skip(const char* sz)\n\
{\n\
	while (((*sz >= 'a') && (*sz <= 'z')) || ((*sz >= 'A') && (*sz <= 'Z')) || ((*sz >= '0') && (*sz <= '9')) || (*sz == '_'))\n\
	{\n\
		sz++;\n\
	}\n\
	return sz;\n\
}\n\
int Count(const char* sz, int iLength)\n\
{\n\
	int	i;\n\
	int	iCount;\n\
	iCount = 0;\n\
	for (i = 0; i < iLength; i++)\n\
	{\n\
		if (((sz[i] >= 'a') && (sz[i] <= 'z')) || ((sz[i] >= 'A') && (sz[i] <= 'Z')) || (sz[i] == '_'))\n\
		{\n\
			iCount++;\n\
		}\n\
	}\n\
	return iCount;\n\
}\n\
bool Label(char c)\n\
{\n\
	return ((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || (c == '_') || (c == '.');\n\
}\n");

	AssertString("\
A.cpp:3:2: note: [CharacterTest] Start tests c for a letter or '_' with the ranges written out, as IsAsciiNameStart (BaseLib/StringHelper.h) does.  Call it.\n\
A.cpp:7:2: note: [CharacterTest] Middle tests c for a letter, a digit or '_' with the ranges written out, as IsAsciiNameCharacter (BaseLib/StringHelper.h) does.  Call it.\n\
A.cpp:11:2: note: [CharacterTest] First tests sz[0] for a letter or '_' with the ranges written out, as IsAsciiNameStart (BaseLib/StringHelper.h) does.  Call it.\n\
A.cpp:15:2: note: [CharacterTest] Skip tests *sz for a letter, a digit or '_' with the ranges written out, as IsAsciiNameCharacter (BaseLib/StringHelper.h) does.  Call it.\n\
A.cpp:28:3: note: [CharacterTest] Count tests sz[i] for a letter or '_' with the ranges written out, as IsAsciiNameStart (BaseLib/StringHelper.h) does.  Call it.\n\
A.cpp:37:2: note: [CharacterTest] Label tests c for a letter or '_' with the ranges written out, as IsAsciiNameStart (BaseLib/StringHelper.h) does.  Call it.\n\
Analysed 1 files: 0 warnings, 6 for review, 0 suppressed.\n\
  CharacterTest (review): 6\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Tests that aren't the helpers': letters only (no '_'), two characters'
// ranges (a capital then a small letter), the ranges in an if-else
// ladder (not one test), the letters in one if and '_' in the next,
// and the helpers' own bodies.  None reported.
//
//////////////////////////////////////////////////////////////////////////
void TestCharacterTestNotReported(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "CharacterTest");
	cText.Add("A.cpp", "\
bool Letter(char c)\n\
{\n\
	return ((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z'));\n\
}\n\
bool Word(char c, char cNext)\n\
{\n\
	return ((c >= 'A') && (c <= 'Z')) && ((cNext >= 'a') && (cNext <= 'z')) || (c == '_');\n\
}\n\
int Kind(char c)\n\
{\n\
	if ((c >= 'a') && (c <= 'z'))\n\
	{\n\
		return 1;\n\
	}\n\
	else if ((c >= 'A') && (c <= 'Z'))\n\
	{\n\
		return 2;\n\
	}\n\
	else if (c == '_')\n\
	{\n\
		return 3;\n\
	}\n\
	return 0;\n\
}\n\
bool Separate(char c)\n\
{\n\
	bool	bValid;\n\
	bValid = false;\n\
	if (((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')))\n\
	{\n\
		bValid = true;\n\
	}\n\
	if ((c == ':') || (c == '_'))\n\
	{\n\
		bValid = true;\n\
	}\n\
	return bValid;\n\
}\n\
bool IsAsciiNameStart(char c)\n\
{\n\
	return ((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || (c == '_');\n\
}\n");

	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  CharacterTest (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharacterTest(void)
{
	BeginTests();

	TestCharacterTestFound();
	TestCharacterTestNotReported();

	TestStatistics();
}

