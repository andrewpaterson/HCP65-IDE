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
// A private field of a class with a destructor, a reference and a volatile
// one aren't found; a pointer to such a class is, and so is a function
// returning a reference.
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedPrivateMemberWritesElsewhere(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedPrivateMember");
	cText.AddWritten("Output/UnusedPrivateMember/A.cpp", "\
class CGuard { public: CGuard(void); ~CGuard(void); };\n\
CGuard::CGuard(void) {}\n\
CGuard::~CGuard(void) {}\n\
template<class T> class CKeeper { public: T* mpcT; ~CKeeper() { mpcT = 0; } T* Get(void) { return mpcT; } };\n\
template<class T> class CPlain { public: T* mpcT; T* Get(void) { return mpcT; } };\n\
class CPort\n\
{\n\
	volatile int	miControl;\n\
	int&	miAlias;\n\
	CGuard	mcGuard;\n\
	CGuard*	mpcGuard;\n\
	CKeeper<CPort>	mcKeeper;\n\
	int&	Alias(void) { return miAlias; }\n\
public:\n\
	CPort(int& i) : miAlias(i) { miControl = 1; miAlias = 2; mpcGuard = 0; }\n\
};\n");

	AssertString("\
Output/UnusedPrivateMember/A.cpp:11:10: warning: [UnusedPrivateMember] CPort::mpcGuard is private and written but never read.  Remove it and its writes (Remove field), keeping any calls in them.\n\
Output/UnusedPrivateMember/A.cpp:13:7: warning: [UnusedPrivateMember] CPort::Alias() is private and nothing calls it.  Delete it (Safe Delete).\n\
Analysed 1 files: 2 warnings, 0 for review, 0 suppressed.\n\
  UnusedPrivateMember (warning): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedPrivateMemberPtr(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedPrivateMember");
	cText.AddWritten("Output/UnusedPrivateMember/Held.cpp", "\
class CPointer { public: void* mpv; ~CPointer(); void operator=(void* pv) { mpv = pv; } }; template<class T> class Ptr : public CPointer { public: using CPointer::operator=; T* Get(void) { return (T*)mpv; } };\n\
class CShape { public: int miSides; };\n\
class CHolder\n\
{\n\
	Ptr<CShape>	mpLast;\n\
	Ptr<CShape>	mpNever;\n\
	int&	miFirst;\n\
	Ptr<CShape>	mpListed;\n\
	int	miListed;\n\
public:\n\
	void Declared(void* pv) { }\n\
	void Class(void) { Declared(&mpListed); Declared(&miListed); }\n\
	void Set(CShape* pcShape) { mpLast = pcShape; }\n\
};\n");

	AssertString("\
Output/UnusedPrivateMember/Held.cpp:5:14: warning: [UnusedPrivateMember] CHolder::mpLast is private and written but never read.  It is a Ptr, so it may be there to keep its object alive: if nothing needs that, remove it by hand.\n\
Output/UnusedPrivateMember/Held.cpp:6:14: warning: [UnusedPrivateMember] CHolder::mpNever is private and never used.  It is a Ptr, so it may be there to keep its object alive: if nothing needs that, remove it by hand.\n\
Output/UnusedPrivateMember/Held.cpp:7:7: warning: [UnusedPrivateMember] CHolder::miFirst is private and never used.  Delete it (Safe Delete).\n\
Output/UnusedPrivateMember/Held.cpp:8:14: warning: [UnusedPrivateMember] CHolder::mpListed is private and never used.  It is a Ptr, so it may be there to keep its object alive: if nothing needs that, remove it by hand.\n\
Analysed 1 files: 4 warnings, 0 for review, 0 suppressed.\n\
  UnusedPrivateMember (warning): 4\n", cText.Run(&sz));
	sz.Kill();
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
	TestUnusedPrivateMemberWritesElsewhere();
	TestUnusedPrivateMemberPtr();

	TestStatistics();
}

