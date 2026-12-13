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
//
//////////////////////////////////////////////////////////////////////////
void TestSourceText(void)
{
	BeginTests();

	TestSourceTextSplitTopLevel();
	TestSourceTextAngleBrackets();
	TestSourceTextTemplateParameterNames();

	TestStatistics();
}
