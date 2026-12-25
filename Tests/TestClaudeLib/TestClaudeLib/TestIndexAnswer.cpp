#include "ClaudeLib/IndexAnswer.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A file's places are under its name, which is said again after another
// file or a line of another kind.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexAnswerPlaces(void)
{
	CIndexAnswer	cAnswer;

	cAnswer.Init();
	AssertSize(0, cAnswer.GetLength());
	cAnswer.AddLine("Workspace Shapes.");
	AssertTrue(cAnswer.AddPlace("/code/Shape.cpp", 18, "CShape::Move(int,int) call", "Draw();"));
	AssertTrue(cAnswer.AddPlace("/code/Shape.cpp", 20, NULL, "Draw(); //again"));
	AssertTrue(cAnswer.AddPlace("/code/Main.cpp", 0, "documentation", NULL));
	AssertTrue(cAnswer.AddPlace("/code/Shape.cpp", 21, "", ""));
	cAnswer.AddLine("Also:");
	AssertTrue(cAnswer.AddPlace("/code/Shape.cpp", 22, NULL, "}"));
	AssertTrue(cAnswer.AddItem("CShape, class"));
	cAnswer.AddCut("Ask for less.");
	AssertString("Workspace Shapes.\n"
				 "/code/Shape.cpp\n"
				 "  19: CShape::Move(int,int) call: Draw();\n"
				 "  21: Draw(); //again\n"
				 "/code/Main.cpp\n"
				 "  1: documentation\n"
				 "/code/Shape.cpp\n"
				 "  22:\n"
				 "Also:\n"
				 "/code/Shape.cpp\n"
				 "  23: }\n"
				 "CShape, class\n", cAnswer.GetText());
	AssertSize(6, cAnswer.NumPlaces());
	AssertSize(0, cAnswer.NumLeftOut());
	AssertFalse(cAnswer.IsError());

	cAnswer.SetError("There is no such symbol.");
	AssertString("There is no such symbol.", cAnswer.GetText());
	AssertTrue(cAnswer.IsError());
	cAnswer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Places past the most there may be are counted, and the end says how many
// there were.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexAnswerCutPlaces(void)
{
	CIndexAnswer	cAnswer;
	CChars			szText;
	int32			i;

	cAnswer.Init();
	for (i = 0; i < INDEX_ANSWER_PLACES; i++)
	{
		AssertTrue(cAnswer.AddPlace("A.cpp", i, NULL, "x"));
	}
	AssertFalse(cAnswer.AddPlace("A.cpp", i, NULL, "x"));
	AssertFalse(cAnswer.AddPlace("B.cpp", 0, NULL, "x"));
	AssertFalse(cAnswer.AddItem("x"));
	AssertSize(INDEX_ANSWER_PLACES, cAnswer.NumPlaces());
	AssertSize(3, cAnswer.NumLeftOut());
	cAnswer.AddCut("Give a folder.");
	szText.Init(cAnswer.GetText());
	AssertTrue(szText.EndsWith("  199: x\n  200: x\nCut: 200 of 203 are listed. Give a folder.\n"));
	szText.Kill();
	cAnswer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An answer that would be too long stops before the place that makes it so,
// and a shorter one after that isn't let in out of its order.  A line still
// goes in.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexAnswerCutLength(void)
{
	CIndexAnswer	cAnswer;
	CChars			szLong;
	size			uiLength;

	szLong.Init('x', 1000);
	cAnswer.Init();
	while (cAnswer.AddItem(szLong.Text()))
	{
	}
	AssertSize(23, cAnswer.NumPlaces());
	AssertSize(23 * 1001, cAnswer.GetLength());
	AssertFalse(cAnswer.AddItem("x"));
	AssertSize(2, cAnswer.NumLeftOut());
	uiLength = cAnswer.GetLength();
	cAnswer.AddLine("The end.");
	AssertSize(uiLength + 9, cAnswer.GetLength());
	cAnswer.Kill();
	szLong.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Places that are only counted, as a list's past its first few are, are in
// what is said of the cut, and none is let in after them.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexAnswerLeftOut(void)
{
	CIndexAnswer	cAnswer;

	cAnswer.Init();
	AssertTrue(cAnswer.AddItem("One"));
	cAnswer.AddLeftOut(0);
	AssertTrue(cAnswer.AddItem("Two"));
	cAnswer.AddLeftOut(7);
	AssertFalse(cAnswer.AddItem("Three"));
	cAnswer.AddCut("Give more of the name.");
	AssertString("One\nTwo\nCut: 2 of 10 are listed. Give more of the name.\n", cAnswer.GetText());
	cAnswer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A long line of code is cut, before a character that would be cut in two.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexAnswerCode(void)
{
	CIndexAnswer	cAnswer;
	CChars			szCode;
	CChars			szExpected;

	szCode.Init('x', INDEX_ANSWER_CODE);
	cAnswer.Init();
	cAnswer.AddPlace("A.cpp", 0, NULL, szCode.Text());
	szExpected.Init("A.cpp\n  1: ");
	szExpected.Append(szCode)->Append("\n");
	AssertString(szExpected.Text(), cAnswer.GetText());
	cAnswer.Kill();
	szExpected.Kill();
	szCode.Kill();

	//The two bytes of the last character are either side of the cut.
	szCode.Init('x', INDEX_ANSWER_CODE - 1);
	szExpected.Init("A.cpp\n  1: ");
	szExpected.Append(szCode)->Append("...\n");
	szCode.Append("\xc3\xa9 and more");
	cAnswer.Init();
	cAnswer.AddPlace("A.cpp", 0, NULL, szCode.Text());
	AssertString(szExpected.Text(), cAnswer.GetText());
	cAnswer.Kill();
	szExpected.Kill();
	szCode.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexAnswer(void)
{
	BeginTests();

	TestIndexAnswerPlaces();
	TestIndexAnswerCutPlaces();
	TestIndexAnswerCutLength();
	TestIndexAnswerLeftOut();
	TestIndexAnswerCode();

	TestStatistics();
}

