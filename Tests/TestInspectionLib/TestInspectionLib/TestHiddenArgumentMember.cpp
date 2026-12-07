#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A member saved, set and put back round a call is found, and one set and
// reset to the opposite round a call, once per function.  Not a guard
// (only ifs' conditions read mbBusy), one reset with no call between, nor
// one reset in another block.
//
//////////////////////////////////////////////////////////////////////////
void TestHiddenArgumentMemberFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "HiddenArgumentMember");
	cText.AddWritten("Output/HiddenArgumentMember/View.cpp", "\
class CView\n\
{\n\
public:\n\
	bool	mbClip;\n\
	bool	mbLaying;\n\
	bool	mbBusy;\n\
	int		miDepth;\n\
	void	Paint(void);\n\
	int		Arrange(void);\n\
	void	Handle(void);\n\
	void	Draw(void);\n\
	void	Layout(void);\n\
	void	Event(void);\n\
	void	Quiet(void);\n\
	void	Branch(bool b);\n\
};\n\
void CView::Paint(void) { if (mbClip) { miDepth++; } }\n\
int CView::Arrange(void) { return mbLaying ? 1 : 0; }\n\
void CView::Handle(void)\n\
{\n\
	if (mbBusy)\n\
	{\n\
		return;\n\
	}\n\
	Paint();\n\
}\n\
void CView::Draw(void)\n\
{\n\
	bool	bOld;\n\
\n\
	bOld = mbClip;\n\
	mbClip = false;\n\
	Paint();\n\
	mbClip = bOld;\n\
	mbLaying = true;\n\
	Arrange();\n\
	mbLaying = false;\n\
}\n\
void CView::Layout(void)\n\
{\n\
	mbLaying = true;\n\
	Arrange();\n\
	mbLaying = false;\n\
}\n\
void CView::Event(void)\n\
{\n\
	mbBusy = true;\n\
	Handle();\n\
	mbBusy = false;\n\
}\n\
void CView::Quiet(void)\n\
{\n\
	mbLaying = true;\n\
	miDepth = 2;\n\
	mbLaying = false;\n\
}\n\
void CView::Branch(bool b)\n\
{\n\
	mbLaying = true;\n\
	Arrange();\n\
	if (b)\n\
	{\n\
		mbLaying = false;\n\
	}\n\
}\n");

	AssertString("\
Output/HiddenArgumentMember/View.cpp:31:2: note: [HiddenArgumentMember] CView::Draw sets mbClip and mbLaying round the calls it makes and puts them back after: hidden arguments to the code those calls run.  Pass them as parameters, or a small struct of them, instead.\n\
Output/HiddenArgumentMember/View.cpp:41:2: note: [HiddenArgumentMember] CView::Layout sets mbLaying round the calls it makes and puts it back after: a hidden argument to the code those calls run.  Pass it as a parameter instead.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  HiddenArgumentMember (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A member set round calls in HIDDEN_ARGUMENT_CONTEXT_FUNCTIONS functions
// of its class is the class's context (a parser's scope), and another
// object's member set round a call (a test's setup) isn't an argument of
// the function's own class: neither is found.  Two functions setting one
// are.
//
//////////////////////////////////////////////////////////////////////////
void TestHiddenArgumentMemberContext(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "HiddenArgumentMember");
	cText.AddWritten("Output/HiddenArgumentMember/Parser.cpp", "\
class CParser\n\
{\n\
public:\n\
	int		miScope;\n\
	bool	mbNested;\n\
	bool	mbFlag;\n\
	int		Peek(void);\n\
	void	ParseA(void);\n\
	void	ParseB(void);\n\
	void	ParseC(void);\n\
	void	ParseD(void);\n\
};\n\
int CParser::Peek(void) { return mbNested ? miScope : 0; }\n\
void CParser::ParseA(void)\n\
{\n\
	int	iOld;\n\
\n\
	iOld = miScope;\n\
	miScope = 1;\n\
	Peek();\n\
	miScope = iOld;\n\
	mbNested = true;\n\
	Peek();\n\
	mbNested = false;\n\
}\n\
void CParser::ParseB(void)\n\
{\n\
	int	iOld;\n\
\n\
	iOld = miScope;\n\
	miScope = 2;\n\
	Peek();\n\
	miScope = iOld;\n\
}\n\
void CParser::ParseC(void)\n\
{\n\
	int	iOld;\n\
\n\
	iOld = miScope;\n\
	miScope = 3;\n\
	Peek();\n\
	miScope = iOld;\n\
	mbNested = true;\n\
	Peek();\n\
	mbNested = false;\n\
}\n\
void TestParser(void)\n\
{\n\
	CParser	cParser;\n\
\n\
	cParser.mbFlag = true;\n\
	cParser.Peek();\n\
	cParser.mbFlag = false;\n\
}\n");

	AssertString("\
Output/HiddenArgumentMember/Parser.cpp:22:2: note: [HiddenArgumentMember] CParser::ParseA sets mbNested round the calls it makes and puts it back after: a hidden argument to the code those calls run.  Pass it as a parameter instead.\n\
Output/HiddenArgumentMember/Parser.cpp:43:2: note: [HiddenArgumentMember] CParser::ParseC sets mbNested round the calls it makes and puts it back after: a hidden argument to the code those calls run.  Pass it as a parameter instead.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  HiddenArgumentMember (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A member no other function reads (dead), one HIDDEN_ARGUMENT_MOST_READERS
// + 1 functions read (the class's state), and a function saving
// HIDDEN_ARGUMENT_SNAPSHOT_MEMBERS members round a call (a snapshot) aren't
// found.  A member two functions read is.
//
//////////////////////////////////////////////////////////////////////////
void TestHiddenArgumentMemberReaders(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "HiddenArgumentMember");
	cText.AddWritten("Output/HiddenArgumentMember/Reader.cpp", "\
class CReader\n\
{\n\
public:\n\
	bool	mbDead;\n\
	bool	mbWide;\n\
	bool	mbTwo;\n\
	int		miA;\n\
	int		miB;\n\
	int		miC;\n\
	int		ReadA(void);\n\
	int		ReadB(void);\n\
	int		ReadC(void);\n\
	void	Dead(void);\n\
	void	Wide(void);\n\
	void	Two(void);\n\
	void	Snapshot(void);\n\
};\n\
int CReader::ReadA(void) { return (mbWide || mbTwo) ? miA + miB + miC : 0; }\n\
int CReader::ReadB(void) { return (mbWide || mbTwo) ? 1 : 0; }\n\
int CReader::ReadC(void) { return mbWide ? 1 : 0; }\n\
void CReader::Dead(void)\n\
{\n\
	mbDead = true;\n\
	ReadA();\n\
	mbDead = false;\n\
}\n\
void CReader::Wide(void)\n\
{\n\
	mbWide = true;\n\
	ReadA();\n\
	mbWide = false;\n\
}\n\
void CReader::Two(void)\n\
{\n\
	mbTwo = true;\n\
	ReadA();\n\
	mbTwo = false;\n\
}\n\
void CReader::Snapshot(void)\n\
{\n\
	int	iA;\n\
	int	iB;\n\
	int	iC;\n\
\n\
	iA = miA;\n\
	iB = miB;\n\
	iC = miC;\n\
	miA = 0;\n\
	miB = 0;\n\
	miC = 0;\n\
	ReadA();\n\
	miA = iA;\n\
	miB = iB;\n\
	miC = iC;\n\
}\n");

	AssertString("\
Output/HiddenArgumentMember/Reader.cpp:35:2: note: [HiddenArgumentMember] CReader::Two sets mbTwo round the calls it makes and puts it back after: a hidden argument to the code those calls run.  Pass it as a parameter instead.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  HiddenArgumentMember (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestHiddenArgumentMember(void)
{
	BeginTests();

	TestHiddenArgumentMemberFound();
	TestHiddenArgumentMemberContext();
	TestHiddenArgumentMemberReaders();

	TestStatistics();
}

