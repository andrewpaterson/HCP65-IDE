#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "InspectionLib/RepeatedExpression.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// Two statements written the same, but for a local's name, in three
// functions: one finding, at the first place, naming the next.  The
// statements alone, inside the pair, aren't reported again, nor is a
// statement under REPEATED_EXPRESSION_MINIMUM_TOKENS written as often.
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedExpressionPair(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RepeatedExpression");
	cText.Add("A.cpp", "\
struct SBox { int x; int y; int iWidth; int iHeight; };\n\
int Area(SBox* psBox)\n\
{\n\
	int iInner;\n\
	iInner = (psBox->iWidth - 2) * (psBox->iHeight - 2);\n\
	iInner = iInner + (psBox->x * 3) + psBox->y;\n\
	return iInner + 1;\n\
}\n\
int Cost(SBox* psItem)\n\
{\n\
	int iArea;\n\
	iArea = (psItem->iWidth - 2) * (psItem->iHeight - 2);\n\
	iArea = iArea + (psItem->x * 3) + psItem->y;\n\
	return iArea + 2;\n\
}\n");
	cText.Add("B.cpp", "\
struct SBox { int x; int y; int iWidth; int iHeight; };\n\
int Weight(SBox* ps)\n\
{\n\
	int i;\n\
	i = (ps->iWidth - 2) * (ps->iHeight - 2);\n\
	i = i + (ps->x * 3) + ps->y;\n\
	return i * 4;\n\
}\n");

	AssertString("\
A.cpp:5:2: note: [RepeatedExpression] Area's two statements (34 tokens) are written the same in 3 places, as in Cost (A.cpp:12) and 1 other place: a function, or a value, not named.  Write it once and call it.\n\
Analysed 2 files: 0 warnings, 1 for review, 0 suppressed.\n\
  RepeatedExpression (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same pair in two places only: not reported.
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedExpressionTwice(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RepeatedExpression");
	cText.Add("A.cpp", "\
struct SBox { int x; int y; int iWidth; int iHeight; };\n\
int Area(SBox* psBox)\n\
{\n\
	int iInner;\n\
	iInner = (psBox->iWidth - 2) * (psBox->iHeight - 2);\n\
	iInner = iInner + (psBox->x * 3) + psBox->y;\n\
	return iInner + 1;\n\
}\n\
int Cost(SBox* psItem)\n\
{\n\
	int iArea;\n\
	iArea = (psItem->iWidth - 2) * (psItem->iHeight - 2);\n\
	iArea = iArea + (psItem->x * 3) + psItem->y;\n\
	return iArea + 2;\n\
}\n");

	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  RepeatedExpression (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One call whose arguments are all variables (a pointer, an address, an
// accessor's result, this), in three places: the call itself, not
// reported.  The same call passing true again is.
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedExpressionCallOfVariables(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RepeatedExpression");
	cText.Add("A.cpp", "\
class CName { public: const char* Text(void); };\n\
class CFinder\n\
{\n\
public:\n\
	int		miPlace;\n\
	void	Add(CFinder* pc, int* pi, const char* sz);\n\
	void	Mark(CFinder* pc, int* pi, const char* sz, bool b);\n\
	void	First(CName* pcName);\n\
	void	Second(CName* pcOther);\n\
	void	Third(CName* pcThird);\n\
	void	Fourth(CName* pcName);\n\
	void	Fifth(CName* pcOther);\n\
	void	Sixth(CName* pcThird);\n\
};\n\
void CFinder::First(CName* pcName) { this->Add(this, &miPlace, pcName->Text()); }\n\
void CFinder::Second(CName* pcOther) { this->Add(this, &miPlace, pcOther->Text()); }\n\
void CFinder::Third(CName* pcThird) { this->Add(this, &miPlace, pcThird->Text()); }\n\
void CFinder::Fourth(CName* pcName) { this->Mark(this, &miPlace, pcName->Text(), true); }\n\
void CFinder::Fifth(CName* pcOther) { this->Mark(this, &miPlace, pcOther->Text(), true); }\n\
void CFinder::Sixth(CName* pcThird) { this->Mark(this, &miPlace, pcThird->Text(), true); }\n");

	AssertString("\
A.cpp:18:39: note: [RepeatedExpression] CFinder::Fourth's statement (18 tokens) is written the same in 3 places, as in CFinder::Fifth (A.cpp:19) and 1 other place: a function, or a value, not named.  Write it once and call it.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  RepeatedExpression (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A macro's use written the same in three places isn't reported: the
// macro is the name the statement has.
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedExpressionMacro(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RepeatedExpression");
	cText.Add("A.cpp", "\
#define KILL(p) if (p) { p->Kill(); p->Free(); p = 0; }\n\
struct SThing { void Kill(void); void Free(void); };\n\
struct SHolder { SThing* mpsThing; void A(void); void B(void); void C(void); };\n\
void SHolder::A(void)\n\
{\n\
	KILL(mpsThing);\n\
}\n\
void SHolder::B(void)\n\
{\n\
	KILL(mpsThing);\n\
}\n\
void SHolder::C(void)\n\
{\n\
	KILL(mpsThing);\n\
}\n");

	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  RepeatedExpression (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedExpression(void)
{
	BeginTests();

	TestRepeatedExpressionPair();
	TestRepeatedExpressionTwice();
	TestRepeatedExpressionCallOfVariables();
	TestRepeatedExpressionMacro();

	TestStatistics();
}
