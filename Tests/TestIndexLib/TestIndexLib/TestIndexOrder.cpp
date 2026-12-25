#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPPreprocessor.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CppParser.h"
#include "CppCompilerLib/CPPSemanticPass.h"
#include "CppCompilerLib/TranslationUnit.h"
#include "IndexLib/IndexOrder.h"
#include "IndexLib/SymbolTable.h"
#include "TestLib/Assert.h"


#define TEST_INDEX_ORDER_FILE	"Output" _FS_ "IndexOrder.txt"

//Two units with nothing in common, so that which is added first changes only the index's order.
static const char*	gszIndexOrderShapes = "\
struct SBase\n\
{\n\
	virtual int Run(void);\n\
};\n\
struct SLeaf : public SBase\n\
{\n\
	int Run(void);\n\
};\n";
static const char*	gszIndexOrderUse = "\
//noinspection UnusedFunction: only a test\n\
int Use(int i)\n\
{\n\
	return i;\n\
}\n";


//////////////////////////////////////////////////////////////////////////
//
// szSource, which includes nothing, added to the index as the unit
// szFileName.
//
//////////////////////////////////////////////////////////////////////////
static void AddIndexOrderUnit(CCPPIndex* pcIndex, const char* szFileName, const char* szSource)
{
	CCPPSemanticPass	cPass;
	CTranslationUnit	cFile;
	CCPPPreprocessor	cPreprocessor;
	CCPPTokeniser		cTokeniser;
	CCPPSyntaxTree		cTree;
	CCPPParser			cParser;

	cFile.Init((char*)szFileName, NULL, false);
	cFile.SetContents((char*)szSource);
	cPreprocessor.Init(NULL);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));
	cPreprocessor.Kill();
	cTokeniser.Init();
	AssertTrue(cTokeniser.Tokenise(cFile.GetTokens()));
	cTree.Init(&cTokeniser);
	cParser.Init(&cTokeniser, &cTree);
	cParser.Parse();
	cParser.Kill();
	cPass.Init();
	cPass.Check(&cTree);

	pcIndex->AddUnit(&cTokeniser, &cTree, &cPass);

	cPass.Kill();
	cTree.Kill();
	cTokeniser.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An index's text: its files, then its symbols by their numbers, each
// with its places, whether it is virtual, and its base and derived
// classes, then the //noinspection comments.  Write writes the same text.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexOrderPrint(void)
{
	CCPPIndex	cIndex;
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		sz;

	cIndex.Init();
	AddIndexOrderUnit(&cIndex, "Shapes.cpp", gszIndexOrderShapes);
	AddIndexOrderUnit(&cIndex, "Use.cpp", gszIndexOrderUse);

	sz.Init();
	CIndexOrder::Print(&cIndex, &sz);
	AssertString("\
file\t0\tShapes.cpp\n\
file\t1\tUse.cpp\n\
symbol\t0\tfunction\tSBase::Run()\tvirtual\n\
at\t0:3:14:3\t0\t11\t0\t2\n\
symbol\t1\tclass\tSLeaf\n\
at\t0:5:8:5\t1\t0\t0\t1\n\
bases\t2\n\
symbol\t2\tclass\tSBase\n\
at\t0:1:8:5\t1\t0\t0\t2\n\
at\t0:5:23:5\t2\t6\t0\t1\n\
derived\t1\n\
symbol\t3\tfunction\tSLeaf::Run()\n\
at\t0:7:6:3\t0\t11\t0\t1\n\
symbol\t4\tfunction\tUse(int)\n\
at\t1:2:5:3\t1\t11\t0\t4\n\
symbol\t5\tother\t@Use.cpp:2:9:i\n\
at\t1:2:13:1\t0\t10\t0\t4\n\
at\t1:4:9:1\t2\t2\t0\t4\n\
suppression\t1:2:1\tUnusedFunction\n", sz.Text());

	cFileUtil.Delete(TEST_INDEX_ORDER_FILE);
	AssertTrue(CIndexOrder::Write(&cIndex, TEST_INDEX_ORDER_FILE));
	cFile.Init();
	AssertTrue(cFile.Read(TEST_INDEX_ORDER_FILE));
	AssertString(sz.Text(), cFile.Text());
	cFile.Kill();
	sz.Kill();
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same units added in another order: the sorted symbol table is the
// same, and the order's text isn't, which is what it is for.  Added in the
// same order, it is the same.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexOrderDiffers(void)
{
	CCPPIndex		acIndex[3];
	CSymbolTable	cTable;
	CChars			aszOrder[3];
	CChars			aszTable[3];
	size			i;

	for (i = 0; i < 3; i++)
	{
		acIndex[i].Init();
		if (i != 1)
		{
			AddIndexOrderUnit(&acIndex[i], "Shapes.cpp", gszIndexOrderShapes);
		}
		AddIndexOrderUnit(&acIndex[i], "Use.cpp", gszIndexOrderUse);
		if (i == 1)
		{
			AddIndexOrderUnit(&acIndex[i], "Shapes.cpp", gszIndexOrderShapes);
		}
		aszOrder[i].Init();
		CIndexOrder::Print(&acIndex[i], &aszOrder[i]);
		aszTable[i].Init();
		cTable.Init(NULL);
		cTable.Gather(&acIndex[i]);
		cTable.Print(&aszTable[i]);
		cTable.Kill();
	}

	AssertString(aszTable[0].Text(), aszTable[1].Text());
	AssertFalse(aszOrder[0].Equals(&aszOrder[1]));
	AssertString(aszOrder[0].Text(), aszOrder[2].Text());

	for (i = 0; i < 3; i++)
	{
		aszTable[i].Kill();
		aszOrder[i].Kill();
		acIndex[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexOrder(void)
{
	BeginTests();

	TestIndexOrderPrint();
	TestIndexOrderDiffers();

	TestStatistics();
}
