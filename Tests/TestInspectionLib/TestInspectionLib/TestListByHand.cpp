#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//The declarations the tests' files use.
#define LIST_BY_HAND_DECLARATIONS "\
struct SNode { SNode* psNext; SNode* psPrevious; SNode* psChild; SNode* psParent; SNode* apsNext[2]; int iValue; };\n"


//////////////////////////////////////////////////////////////////////////
//
// Lists walked by hand: psNext walked three times (to its end in a while,
// and along it in two for loops; one finding, at the first, with the
// count), and psPrevious once (inside the outer psNext loop: the finding
// is at the inner loop).
//
//////////////////////////////////////////////////////////////////////////
void TestListByHandFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ListByHand");
	cText.Add("A.cpp", LIST_BY_HAND_DECLARATIONS "\
void Append(SNode* psHead, SNode* psNode)\n\
{\n\
	while (psHead->psNext != 0)\n\
	{\n\
		psHead = psHead->psNext;\n\
	}\n\
	psHead->psNext = psNode;\n\
}\n\
int Sum(SNode* psHead)\n\
{\n\
	SNode*	ps;\n\
	int		iSum;\n\
	iSum = 0;\n\
	for (ps = psHead; ps != 0; ps = ps->psNext)\n\
	{\n\
		iSum += ps->iValue;\n\
	}\n\
	return iSum;\n\
}\n\
int Count(SNode* psHead)\n\
{\n\
	SNode*	ps;\n\
	SNode*	psChild;\n\
	int		iCount;\n\
	iCount = 0;\n\
	for (ps = psHead; ps != 0; ps = ps->psNext)\n\
	{\n\
		for (psChild = ps->psPrevious; psChild != 0; psChild = psChild->psPrevious)\n\
		{\n\
			iCount++;\n\
		}\n\
	}\n\
	return iCount;\n\
}\n");

	AssertString("\
A.cpp:4:2: note: [ListByHand] Append walks a list by hand along psNext (3 loops walk it).  A CArrayTemplatePtr does it if the list is only added to, a CLinkedListTemplate if elements leave its middle (BaseLib's Choosing a Collection).  Use one, or keep the finding out if the list is a chain hanging off a map's entry (the next of the same key), saying so.\n\
A.cpp:29:3: note: [ListByHand] Count walks a list by hand along psPrevious.  A CArrayTemplatePtr does it if the list is only added to, a CLinkedListTemplate if elements leave its middle (BaseLib's Choosing a Collection).  Use one, or keep the finding out if the list is a chain hanging off a map's entry (the next of the same key), saying so.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  ListByHand (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Steps that aren't a list's walk: a step outside any loop, a step
// through a call (p = p->Next()), a step two fields along, a step from
// another pointer, a climb up a tree (psParent, psChild) and a step into
// an array (apsNext[0]).  None reported.
//
//////////////////////////////////////////////////////////////////////////
void TestListByHandNotReported(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ListByHand");
	cText.Add("A.cpp", LIST_BY_HAND_DECLARATIONS "\
class CItem\n\
{\n\
public:\n\
	CItem*	Next(void);\n\
	SNode*	psNode;\n\
};\n\
SNode* Second(SNode* psHead)\n\
{\n\
	psHead = psHead->psNext;\n\
	return psHead;\n\
}\n\
int Items(CItem* pcItem)\n\
{\n\
	int	iCount;\n\
	iCount = 0;\n\
	while (pcItem != 0)\n\
	{\n\
		pcItem = pcItem->Next();\n\
		iCount++;\n\
	}\n\
	return iCount;\n\
}\n\
int Deep(SNode* psHead)\n\
{\n\
	int	iCount;\n\
	iCount = 0;\n\
	while (psHead != 0)\n\
	{\n\
		psHead = psHead->psChild->psNext;\n\
		iCount++;\n\
	}\n\
	return iCount;\n\
}\n\
int Other(SNode* psHead, SNode* psOther)\n\
{\n\
	int	iCount;\n\
	iCount = 0;\n\
	while (psHead != 0)\n\
	{\n\
		psHead = psOther->psNext;\n\
		iCount++;\n\
	}\n\
	return iCount;\n\
}\n\
int Depth(SNode* psNode)\n\
{\n\
	int	iDepth;\n\
	iDepth = 0;\n\
	while (psNode != 0)\n\
	{\n\
		psNode = psNode->psParent;\n\
		iDepth++;\n\
	}\n\
	for (; psNode != 0; psNode = psNode->psChild)\n\
	{\n\
		iDepth++;\n\
	}\n\
	while (psNode != 0)\n\
	{\n\
		psNode = psNode->apsNext[0];\n\
	}\n\
	return iDepth;\n\
}\n");

	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  ListByHand (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestListByHand(void)
{
	BeginTests();

	TestListByHandFound();
	TestListByHandNotReported();

	TestStatistics();
}

