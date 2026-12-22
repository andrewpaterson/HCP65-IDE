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
//
//////////////////////////////////////////////////////////////////////////
void TestUnusedField(void)
{
	BeginTests();

	TestUnusedFieldFound();

	TestStatistics();
}

