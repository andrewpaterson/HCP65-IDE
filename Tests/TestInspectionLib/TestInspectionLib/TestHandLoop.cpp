#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "InspectionLib/HandLoop.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A loop skipping blanks and one reading digits: each reported, at its
// loop.  Its grouping parentheses don't matter.
//
//////////////////////////////////////////////////////////////////////////
void TestHandLoopShapes(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "HandLoop");
	cText.Add("A.cpp", "\
const char* Skip(const char* sz)\n\
{\n\
	while ((*sz == ' ') || (*sz == '\\t'))\n\
	{\n\
		sz++;\n\
	}\n\
	return sz;\n\
}\n\
int Read(const char* sz)\n\
{\n\
	int	i;\n\
	i = 0;\n\
	while (*sz >= '0' && *sz <= '9')\n\
	{\n\
		i = i * 10 + (*sz - '0');\n\
		sz++;\n\
	}\n\
	return i;\n\
}\n");

	AssertString("\
A.cpp:3:2: note: [HandLoop] Skip's loop skips spaces and tabs by hand, as SkipBlanks (BaseLib/StringHelper.h) does.  Call it.\n\
A.cpp:13:2: note: [HandLoop] Read's loop reads decimal digits by hand, as ReadDecimal (BaseLib/StringHelper.h) does.  Call it.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  HandLoop (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The helper's own loop, a loop skipping spaces only (SkipBlanks skips
// tabs too) and one zeroing an array: none reported.
//
//////////////////////////////////////////////////////////////////////////
void TestHandLoopNotReported(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "HandLoop");
	cText.Add("A.cpp", "\
const char* SkipBlanks(const char* szString)\n\
{\n\
	while ((*szString == ' ') || (*szString == '\\t'))\n\
	{\n\
		szString++;\n\
	}\n\
	return szString;\n\
}\n\
const char* SkipSpaces(const char* sz)\n\
{\n\
	while (*sz == ' ')\n\
	{\n\
		sz++;\n\
	}\n\
	return sz;\n\
}\n\
void Clear(int* ai, int iCount)\n\
{\n\
	int	i;\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		ai[i] = 0;\n\
	}\n\
}\n");

	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  HandLoop (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestHandLoop(void)
{
	BeginTests();

	TestHandLoopShapes();
	TestHandLoopNotReported();

	TestStatistics();
}
