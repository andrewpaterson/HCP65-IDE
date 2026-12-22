#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A private field never read and a private function nothing but itself
// calls are found.  Not a public or protected member, a struct's, a
// constructor, an operator or a virtual function, nor a friend.
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedPrivateMemberClass(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedPrivateMember");
	cText.Add("A.cpp", "\
class CBox\n\
{\n\
	int		miSize;\n\
	int		miOld;\n\
	int		miNever;\n\
	void	Grow(void);\n\
	void	Shrink(void);\n\
	void	Unused(void);\n\
	CBox(const CBox& c);\n\
	void	operator=(const CBox& c);\n\
	virtual void	Draw(void);\n\
	friend void	Swap(CBox* pc);\n\
public:\n\
	CBox() {}\n\
	~CBox() {}\n\
	int		miPublic;\n\
	void	Init(void) { miOld = 1; miSize = 0; Grow(); }\n\
	int		Size(void) { return miSize; }\n\
protected:\n\
	int		miKept;\n\
private:\n\
	static int	siCount;\n\
};\n\
void CBox::Grow(void) { miSize++; }\n\
void CBox::Shrink(void) { Shrink(); }\n\
int CBox::siCount = 0;\n\
struct SBox { int miOpen; };\n\
template<class T>\n\
class CList\n\
{\n\
	T*	mp;\n\
	T*	mpOld;\n\
public:\n\
	T*	Get(void) { return mp; }\n\
};\n");

	AssertString("\
A.cpp:4:7: warning: [UnusedPrivateMember] CBox::miOld is private and written but never read.  Remove it and its writes (Remove field), keeping any calls in them.\n\
A.cpp:5:7: warning: [UnusedPrivateMember] CBox::miNever is private and never used.  Delete it (Safe Delete).\n\
A.cpp:7:7: warning: [UnusedPrivateMember] CBox::Shrink() is private and nothing calls it.  Delete it (Safe Delete).\n\
A.cpp:8:7: warning: [UnusedPrivateMember] CBox::Unused() is private and nothing calls it.  Delete it (Safe Delete).\n\
A.cpp:22:13: warning: [UnusedPrivateMember] CBox::siCount is private and never used.  Delete it (Safe Delete).\n\
A.cpp:32:5: warning: [UnusedPrivateMember] CList::mpOld is private and never used.  Delete it (Safe Delete).\n\
Analysed 1 files: 6 warnings, 0 for review, 0 suppressed.\n\
  UnusedPrivateMember (warning): 6\n", cText.Run(&sz));
	sz.Kill();
	AssertInt(IF_RemoveVariable, cText.mcAnalysis.GetFinding(0)->eFix);
	AssertInt(IF_SafeDelete, cText.mcAnalysis.GetFinding(1)->eFix);
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedPrivateMember(void)
{
	BeginTests();

	TestUnusedPrivateMemberClass();

	TestStatistics();
}

