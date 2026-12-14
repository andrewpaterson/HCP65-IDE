#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//The declarations the loops call, the start of each test's file.
#define WORD_IN_LIST_DECLARATIONS "\
int strcmp(const char* sz1, const char* sz2);\n\
int StringCompare(const char* sz1, const char* sz2);\n\
int StringInsensitiveCompare(const char* sz1, const char* sz2);\n\
struct SRow { const char* szName; int iValue; };\n"


//////////////////////////////////////////////////////////////////////////
//
// Loops looking for a text in a list, each reported with the helper
// that does it: a list ended by a NULL and one counted, each compare's
// forms, the index declared in the loop, a break, braces or none, a
// compare ignoring letters' case (FindStringInListIgnoreCase) and a
// field of an array's structs (FindStringInTable).
//
//////////////////////////////////////////////////////////////////////////
void TestWordInListFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "WordInList");
	cText.Add("A.cpp", WORD_IN_LIST_DECLARATIONS "\
int Find(const char* szWord, const char** aszList)\n\
{\n\
	int	i;\n\
	for (i = 0; aszList[i] != 0; i++)\n\
	{\n\
		if (StringCompare(aszList[i], szWord) == 0)\n\
		{\n\
			return i;\n\
		}\n\
	}\n\
	return -1;\n\
}\n\
bool Has(const char* szWord, const char** aszList, int iCount)\n\
{\n\
	for (int i = 0; i < iCount; ++i)\n\
		if (!strcmp(szWord, aszList[i]))\n\
			return true;\n\
	return false;\n\
}\n\
int Stop(const char* szWord, const char** aszList, int iCount)\n\
{\n\
	int	i;\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		if (0 == strcmp(aszList[i], szWord)) break;\n\
	}\n\
	return i;\n\
}\n\
int Case(const char* szWord, const char** aszList, int iCount)\n\
{\n\
	int	i;\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		if (StringInsensitiveCompare(aszList[i], szWord) == 0) { return i; }\n\
	}\n\
	return -1;\n\
}\n\
int Row(const char* szWord, SRow* asRows, int iCount)\n\
{\n\
	int	i;\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		if (StringCompare(asRows[i].szName, szWord) == 0)\n\
		{\n\
			return asRows[i].iValue;\n\
		}\n\
	}\n\
	return -1;\n\
}\n");

	AssertString("\
A.cpp:8:2: note: [WordInList] Find's loop looks for a text in a list of texts by hand, as FindStringInList (BaseLib/StringHelper.h) does.  Call it.\n\
A.cpp:19:2: note: [WordInList] Has's loop looks for a text in a list of texts by hand, as FindStringInList (BaseLib/StringHelper.h) does.  Call it.\n\
A.cpp:27:2: note: [WordInList] Stop's loop looks for a text in a list of texts by hand, as FindStringInList (BaseLib/StringHelper.h) does.  Call it.\n\
A.cpp:36:2: note: [WordInList] Case's loop looks for a text in a list of texts by hand, as FindStringInListIgnoreCase (BaseLib/StringHelper.h) does.  Call it.\n\
A.cpp:45:2: note: [WordInList] Row's loop looks for a text in a list of texts by hand, as FindStringInTable (BaseLib/StringHelper.h) does.  Call it.\n\
Analysed 1 files: 0 warnings, 5 for review, 0 suppressed.\n\
  WordInList (review): 5\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Loops that aren't a look for a text: two lists compared side by side,
// a branch doing more than leave, a text compared at the next index, a
// compare that isn't for equality, a while loop, and BaseLib's helper's
// own loop.  None reported.
//
//////////////////////////////////////////////////////////////////////////
void TestWordInListNotReported(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "WordInList");
	cText.Add("A.cpp", WORD_IN_LIST_DECLARATIONS "\
void Log(const char* sz);\n\
int Pairs(const char** aszLeft, const char** aszRight, int iCount)\n\
{\n\
	int	i;\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		if (StringCompare(aszLeft[i], aszRight[i]) == 0) { return i; }\n\
	}\n\
	return -1;\n\
}\n\
int More(const char* szWord, const char** aszList, int iCount)\n\
{\n\
	int	i;\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		if (StringCompare(aszList[i], szWord) == 0)\n\
		{\n\
			Log(szWord);\n\
			return i;\n\
		}\n\
	}\n\
	return -1;\n\
}\n\
int Next(const char* szWord, const char** aszList, int iCount)\n\
{\n\
	int	i;\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		if (StringCompare(aszList[i + 1], szWord) == 0) { return i; }\n\
	}\n\
	return -1;\n\
}\n\
int Before(const char* szWord, const char** aszList, int iCount)\n\
{\n\
	int	i;\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		if (StringCompare(aszList[i], szWord) < 0) { return i; }\n\
	}\n\
	return -1;\n\
}\n\
int While(const char* szWord, const char** aszList)\n\
{\n\
	int	i;\n\
	i = 0;\n\
	while (aszList[i])\n\
	{\n\
		if (StringCompare(aszList[i], szWord) == 0) { return i; }\n\
		i++;\n\
	}\n\
	return -1;\n\
}\n\
int FindStringInList(const char* szWord, const char** aszList)\n\
{\n\
	int	i;\n\
	for (i = 0; aszList[i] != 0; i++)\n\
	{\n\
		if (StringCompare(aszList[i], szWord) == 0) { return i; }\n\
	}\n\
	return -1;\n\
}\n");

	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  WordInList (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWordInList(void)
{
	BeginTests();

	TestWordInListFound();
	TestWordInListNotReported();

	TestStatistics();
}

