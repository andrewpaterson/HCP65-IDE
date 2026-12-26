#include "BaseLib/ArrayChars.h"
#include "IndexLib/SourceText.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// The pieces of a text between its commas at the top level, each joined
// into one line with '|' between them to compare.
//
//////////////////////////////////////////////////////////////////////////
void TestSourceTextSplitTopLevelJoined(const char* szExpected, size uiExpected, const char* szText, bool bAngles)
{
	CArrayChars	aszPieces;
	CChars		szJoined;
	size		i;

	aszPieces.Init();
	AssertSize(uiExpected, SplitSourceTopLevel(szText, strlen(szText), bAngles, &aszPieces));
	szJoined.Init();
	for (i = 0; i < aszPieces.NumElements(); i++)
	{
		szJoined.Append((i > 0) ? "|" : "");
		szJoined.Append(aszPieces.GetText(i));
	}
	AssertString(szExpected, szJoined.Text());
	szJoined.Kill();
	aszPieces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A text split at its commas outside brackets, parentheses, braces, angle
// brackets (when asked), comments and literals; white space around each
// piece taken off; no pieces for an empty text, an empty last one after
// a comma.
//
//////////////////////////////////////////////////////////////////////////
void TestSourceTextSplitTopLevel(void)
{
	TestSourceTextSplitTopLevelJoined("", 0, "", false);
	TestSourceTextSplitTopLevelJoined("a", 1, "  a ", false);
	TestSourceTextSplitTopLevelJoined("a|f(b, c)|d[1, 2]|{3, 4}", 4, "a, f(b, c), d[1, 2], {3, 4}", false);
	TestSourceTextSplitTopLevelJoined("\"x, y\"|',' /* , */|b // ,", 3, "\"x, y\", ',' /* , */, b // ,\n", false);
	TestSourceTextSplitTopLevelJoined("CMap<int|char>", 2, "CMap<int, char>", false);
	TestSourceTextSplitTopLevelJoined("CMap<int, char>|long", 2, "CMap<int, char>, long", true);
	TestSourceTextSplitTopLevelJoined("a|", 2, "a,", false);
}


//////////////////////////////////////////////////////////////////////////
//
// The first < of a text and the > closing it: nested ones and a > in
// parentheses stepped over.
//
//////////////////////////////////////////////////////////////////////////
void TestSourceTextAngleBrackets(void)
{
	const char*	szText;
	size		uiOpen;
	size		uiClose;

	szText = "CMap<CArray<int>, (N > 3)> m;";
	AssertTrue(FindSourceAngleBrackets(szText, strlen(szText), &uiOpen, &uiClose));
	AssertSize(4, uiOpen);
	AssertSize(25, uiClose);

	szText = "CMap<CArray<int>> m;";
	AssertTrue(FindSourceAngleBrackets(szText, strlen(szText), &uiOpen, &uiClose));
	AssertSize(4, uiOpen);
	AssertSize(16, uiClose);

	szText = "CMap<int m;";
	AssertFalse(FindSourceAngleBrackets(szText, strlen(szText), &uiOpen, &uiClose));
	szText = "int m;";
	AssertFalse(FindSourceAngleBrackets(szText, strlen(szText), &uiOpen, &uiClose));
}


//////////////////////////////////////////////////////////////////////////
//
// The names a template<...> declares: each parameter's last name without
// its default, a default holding a comma or a template's arguments kept
// whole, and only the first template<...>'s (a member template's
// follows a class template's).
//
//////////////////////////////////////////////////////////////////////////
void TestSourceTextTemplateParameterNames(void)
{
	CArrayChars	aszNames;

	aszNames.Init();
	AssertSize(2, FindSourceTemplateParameterNames("template <class M, int N = 4>", &aszNames));
	AssertString("M", aszNames.GetText(0));
	AssertString("N", aszNames.GetText(1));

	aszNames.ReInit();
	AssertSize(3, FindSourceTemplateParameterNames("template<class K, class V = CMap<K, int>, int N = f(1, 2)> template<class U>", &aszNames));
	AssertString("K", aszNames.GetText(0));
	AssertString("V", aszNames.GetText(1));
	AssertString("N", aszNames.GetText(2));

	aszNames.ReInit();
	AssertSize(1, FindSourceTemplateParameterNames("template <class... Ts>", &aszNames));
	AssertString("Ts", aszNames.GetText(0));

	aszNames.ReInit();
	AssertSize(0, FindSourceTemplateParameterNames("class C", &aszNames));
	aszNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file's opening skipped (its byte order mark, blanks and comments, not
// a string), and its include guard read: the same name on the next line
// that has anything; a different name, no name or no #define isn't one.
//
//////////////////////////////////////////////////////////////////////////
void TestSourceTextIncludeGuard(void)
{
	const char*			szText;
	SSourceIncludeGuard	sGuard;
	size				uiAt;

	szText = "\xEF\xBB\xBF// Banner\n/* More\n */\n\n#ifndef __A_H__\n#define __A_H__\n\nint i;\n#endif\n";
	uiAt = SkipSourceOpening(szText);
	AssertTrue(strncmp(&szText[uiAt], "#ifndef", 7) == 0);
	AssertTrue(FindSourceIncludeGuard(szText, uiAt, &sGuard));
	AssertSize(uiAt, sGuard.uiIfndef);
	AssertTrue(strncmp(&szText[sGuard.uiName], "__A_H__\n", 8) == 0);
	AssertSize(7, sGuard.uiNameEnd - sGuard.uiName);
	AssertTrue(strncmp(&szText[sGuard.uiDefine], "#define", 7) == 0);
	AssertString("\nint i;\n#endif\n", &szText[sGuard.uiAfter]);
	AssertFalse(FindSourceIncludeGuard(szText, 0, NULL));

	szText = "#ifndef A\n\n  #  define A\nint i;";
	AssertTrue(FindSourceIncludeGuard(szText, 0, &sGuard));
	AssertString("int i;", &szText[sGuard.uiAfter]);

	szText = "#ifndef A\n#define A";
	AssertTrue(FindSourceIncludeGuard(szText, 0, &sGuard));
	AssertSize(strlen(szText), sGuard.uiAfter);

	AssertFalse(FindSourceIncludeGuard("#ifndef A\n#define AB\n", 0, NULL));
	AssertFalse(FindSourceIncludeGuard("#ifndef A\n#define B\n", 0, NULL));
	AssertFalse(FindSourceIncludeGuard("#ifndef\n#define A\n", 0, NULL));
	AssertFalse(FindSourceIncludeGuard("#ifndef A\nint i;\n#define A\n", 0, NULL));
	AssertFalse(FindSourceIncludeGuard("#pragma once\n", 0, NULL));
	AssertFalse(FindSourceIncludeGuard("", 0, NULL));

	AssertSize(0, SkipSourceOpening("\"/* not a comment */\""));
	AssertSize(4, SkipSourceOpening("/**/x"));
	AssertSize(7, SkipSourceOpening("// open"));
}


//////////////////////////////////////////////////////////////////////////
//
// The start of a line, and of the // lines directly over it.
//
//////////////////////////////////////////////////////////////////////////
void TestSourceTextCommentStart(void)
{
	const char*	szText;

	szText = "int i;\n//One\n\t// two\nclass C;\n";
	AssertSize(0, FindSourceLineStart(szText, 3));
	AssertSize(7, FindSourceLineStart(szText, 7));
	AssertSize(21, FindSourceLineStart(szText, 26));
	AssertSize(7, FindSourceCommentStart(szText, 26));
	AssertSize(7, FindSourceCommentStart(szText, 21));
	AssertSize(0, FindSourceCommentStart(szText, 4));
	AssertSize(0, FindSourceCommentStart("//Only\nx", 7));
}


//////////////////////////////////////////////////////////////////////////
//
// The file, then the line, then the column.
//
//////////////////////////////////////////////////////////////////////////
void TestSourceTextComparePlaces(void)
{
	AssertInt(0, CompareSourcePlaces("a.cpp", 3, 7, "a.cpp", 3, 7));
	AssertTrue(CompareSourcePlaces("a.cpp", 9, 9, "b.cpp", 1, 1) < 0);
	AssertTrue(CompareSourcePlaces("b.cpp", 1, 1, "a.cpp", 9, 9) > 0);
	AssertInt(-1, CompareSourcePlaces("a.cpp", 2, 9, "a.cpp", 10, 1));
	AssertInt(1, CompareSourcePlaces("a.cpp", 10, 1, "a.cpp", 2, 9));
	AssertInt(-1, CompareSourcePlaces("a.cpp", 3, 6, "a.cpp", 3, 7));
	AssertInt(1, CompareSourcePlaces("a.cpp", 3, 7, "a.cpp", 3, 6));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSourceText(void)
{
	BeginTests();

	TestSourceTextSplitTopLevel();
	TestSourceTextAngleBrackets();
	TestSourceTextTemplateParameterNames();
	TestSourceTextIncludeGuard();
	TestSourceTextComparePlaces();
	TestSourceTextCommentStart();

	TestStatistics();
}
