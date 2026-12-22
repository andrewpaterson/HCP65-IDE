#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A public field nothing reads is found, written or not.  Not one that
// is read, a private one, a static one, one of a struct with padding, nor
// one of a class whose member functions aren't all defined.
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedFieldFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedField");
	cText.AddWritten("Output/UnusedField/Main.cpp", "\
struct SPoint\n\
{\n\
	int	iX;\n\
	int	iY;\n\
	int	iZ;\n\
	int	iW;\n\
	static const int	iDimensions = 3;\n\
};\n\
struct SHeader\n\
{\n\
	int	iMagic;\n\
	int	iPadding;\n\
};\n\
class CShape\n\
{\n\
public:\n\
	int	miSides;\n\
	int	miCorners;\n\
	void	Init(void);\n\
	void	Draw(void);\n\
private:\n\
	int	miPrivate;\n\
};\n\
class CHalf\n\
{\n\
public:\n\
	int	miCount;\n\
	void	Init(void);\n\
};\n\
void CShape::Init(void)\n\
{\n\
	miSides = 3;\n\
	miCorners = 3;\n\
	miPrivate = 1;\n\
}\n\
void CShape::Draw(void)\n\
{\n\
}\n\
int main(void)\n\
{\n\
	SPoint	sPoint;\n\
	SHeader	sHeader;\n\
	CShape	cShape;\n\
	CHalf	cHalf;\n\
	sPoint.iX = 1;\n\
	sPoint.iY = 2;\n\
	sPoint.iZ = 3;\n\
	sHeader.iMagic = 4;\n\
	cShape.Init();\n\
	cHalf.Init();\n\
	cShape.Draw();\n\
	return sPoint.iX + sPoint.iY + cShape.miSides;\n\
}\n");

	AssertString("\
Output/UnusedField/Main.cpp:5:6: note: [UnusedField] SPoint::iZ is written but never read in this solution.  Remove it and its writes (Remove field), keeping any calls in them.\n\
Output/UnusedField/Main.cpp:6:6: note: [UnusedField] SPoint::iW is never used in this solution.  Delete it (Safe Delete).\n\
Output/UnusedField/Main.cpp:18:6: note: [UnusedField] CShape::miCorners is written but never read in this solution.  Remove it and its writes (Remove field), keeping any calls in them.\n\
Analysed 1 files: 0 warnings, 3 for review, 0 suppressed.\n\
  UnusedField (review): 3\n", cText.Run(&sz));
	AssertInt(IF_RemoveVariable, cText.mcAnalysis.GetFinding(0)->eFix);
	AssertString("SPoint::iZ", cText.mcAnalysis.GetFinding(0)->szSymbol.Text());
	AssertInt(IF_SafeDelete, cText.mcAnalysis.GetFinding(1)->eFix);
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A field whose writes do something though nothing reads it isn't found:
// one of a class with a destructor, a reference, a volatile one, and a
// union's, the union named or not.  A pointer to a class with a destructor
// is, and so is a field after a union's end.
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedFieldWritesElsewhere(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedField");
	cText.AddWritten("Output/UnusedField/Elsewhere.cpp", "\
class CGuard { public: CGuard(void); ~CGuard(void); };\n\
CGuard::CGuard(void) {}\n\
CGuard::~CGuard(void) {}\n\
template<class T> class CKeeper { public: T* mpcT; ~CKeeper() { mpcT = 0; } T* Get(void) { return mpcT; } };\n\
template<class T> class CPlain { public: T* mpcT; T* Get(void) { return mpcT; } };\n\
struct SPort\n\
{\n\
	volatile int	iControl;\n\
	volatile int*	piMapped;\n\
	int&	iAlias;\n\
	CGuard	cGuard;\n\
	CGuard*	pcGuard;\n\
	CKeeper<SPort>	cKeeper;\n\
	CPlain<CGuard>	cPlain;\n\
};\n\
union UBits\n\
{\n\
	float	fValue;\n\
	int		iBits;\n\
};\n\
struct SValue\n\
{\n\
	union //Either.\n\
	{\n\
		float	fEither;\n\
		int		iOr;\n\
	};\n\
	int		iAfter;\n\
};\n\
int Run(SPort* psPort, UBits* puBits, SValue* psValue)\n\
{\n\
	psPort->iControl = 1;\n\
	psPort->piMapped = 0;\n\
	psPort->iAlias = 2;\n\
	psPort->pcGuard = 0;\n\
	puBits->fValue = 1.0f;\n\
	psValue->fEither = 1.0f;\n\
	psValue->iAfter = 1;\n\
	return puBits->iBits + psValue->iOr;\n\
}\n");

	AssertString("\
Output/UnusedField/Elsewhere.cpp:9:16: note: [UnusedField] SPort::piMapped is written but never read in this solution.  Remove it and its writes (Remove field), keeping any calls in them.\n\
Output/UnusedField/Elsewhere.cpp:12:10: note: [UnusedField] SPort::pcGuard is written but never read in this solution.  Remove it and its writes (Remove field), keeping any calls in them.\n\
Output/UnusedField/Elsewhere.cpp:14:17: note: [UnusedField] SPort::cPlain is never used in this solution.  Delete it (Safe Delete).\n\
Output/UnusedField/Elsewhere.cpp:28:7: note: [UnusedField] SValue::iAfter is written but never read in this solution.  Remove it and its writes (Remove field), keeping any calls in them.\n\
Analysed 1 files: 0 warnings, 4 for review, 0 suppressed.\n\
  UnusedField (review): 4\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedFieldPtr(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnusedField");
	cText.AddWritten("Output/UnusedField/Held.cpp", "\
class CPointer { public: void* mpv; ~CPointer(); void operator=(void* pv) { mpv = pv; } }; template<class T> class Ptr : public CPointer { public: using CPointer::operator=; T* Get(void) { return (T*)mpv; } };\n\
class CShape { public: int miSides; };\n\
class CHolder\n\
{\n\
public:\n\
	Ptr<CShape>	mpLast;\n\
	Ptr<CShape>	mpNever;\n\
	Ptr<CShape>	mpDrawn;\n\
	Ptr<CShape>*	mppList;\n\
	Ptr<CShape>	mpListed;\n\
	int	miListed;\n\
	void Declared(void* pv) { }\n\
	void Class(void) { Declared(&mpDrawn); Declared(&mpListed); Declared(&miListed); }\n\
	void Set(CShape* pcShape) { mpLast = pcShape; mpDrawn = pcShape; mppList = 0; }\n\
	int Draw(void) { return mpDrawn.Get()->miSides; }\n\
};\n\
int Run(CHolder* pcHolder, CShape* pcShape)\n\
{\n\
	Ptr<CShape>	pHeld;\n\
	pHeld = pcShape;\n\
	pcHolder->Set(pcShape);\n\
	return pcHolder->Draw();\n\
}\n");

	AssertString("\
Output/UnusedField/Held.cpp:6:14: note: [UnusedField] CHolder::mpLast is written but never read in this solution.  It is a Ptr, so it may be there to keep its object alive: if nothing needs that, remove it by hand.\n\
Output/UnusedField/Held.cpp:7:14: note: [UnusedField] CHolder::mpNever is never used in this solution.  It is a Ptr, so it may be there to keep its object alive: if nothing needs that, remove it by hand.\n\
Output/UnusedField/Held.cpp:9:15: note: [UnusedField] CHolder::mppList is written but never read in this solution.  Remove it and its writes (Remove field), keeping any calls in them.\n\
Output/UnusedField/Held.cpp:10:14: note: [UnusedField] CHolder::mpListed is never used in this solution.  It is a Ptr, so it may be there to keep its object alive: if nothing needs that, remove it by hand.\n\
Analysed 1 files: 0 warnings, 4 for review, 0 suppressed.\n\
  UnusedField (review): 4\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedField(void)
{
	BeginTests();

	TestUnusedFieldFound();
	TestUnusedFieldWritesElsewhere();
	TestUnusedFieldPtr();

	TestStatistics();
}

