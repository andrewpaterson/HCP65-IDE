#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BuildLib/BuildWorkspace.h"
#include "IndexLib/WorkspaceIndex.h"
#include "IndexLib/SymbolTable.h"
#include "IndexLib/ReferenceResolver.h"
#include "TestLib/Assert.h"


#define TEST_SYMBOL_TABLE_SAMPLE		"Input" _FS_ "Sample" _FS_ "Sample.sln"
#define TEST_SYMBOL_TABLE_BASES			"Input" _FS_ "Bases" _FS_ "Bases.sln"


//////////////////////////////////////////////////////////////////////////
//
// The sample solution's table, rooted at its folder: a type links to its
// definition, a member function to its declaration in the header (not its
// definition in Shape.cpp), a function only a .cpp file declares to there,
// and the header found through the include path by its folder, a macro
// to its #define.  Parameters aren't in it.
//
//////////////////////////////////////////////////////////////////////////
void TestSymbolTableSample(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CSymbolTable		cTable;
	CChars				szText;
	SSymbolTableEntry*	psEntry;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_SYMBOL_TABLE_SAMPLE));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();

	cTable.Init("Input" _FS_ "Sample");
	cTable.Gather(cIndex.GetIndex());

	szText.Init();
	cTable.Print(&szText);
	AssertString(
		"#__EXTRA_H__\tmacro\tInclude/Extra.h\t2\n"
		"#__SHAPE_H__\tmacro\tShape.h\t2\n"
		"CShape\tclass\tShape.h\t5\n"
		"CShape::GetSides()\tfunction\tShape.h\t12\n"
		"CShape::Init(int)\tfunction\tShape.h\t11\n"
		"CShape::miSides\tfield\tShape.h\t8\n"
		"CountSides(CShape*)\tfunction\tMain.cpp\t6\n"
		"Debugging()\tfunction\tMain.cpp\t47\n"
		"ProjectDefined()\tfunction\tMain.cpp\t20\n"
		"SExtra\tclass\tInclude/Extra.h\t6\n"
		"SExtra::iValue\tfield\tInclude/Extra.h\t8\n"
		"UseExtra(SExtra*)\tfunction\tMain.cpp\t12\n"
		"Wide()\tfunction\tMain.cpp\t29\n", szText.Text());
	szText.Kill();

	AssertSize(13, cTable.NumEntries());
	psEntry = cTable.Find("CShape::GetSides()");
	AssertNotNull(psEntry);
	AssertString("Shape.h", psEntry->szFile.Text());
	AssertInt(12, psEntry->iLine);
	AssertInt(CPPSK_Function, psEntry->eKind);
	AssertNull(cTable.Find("CShape::GetSides"));
	AssertNull(cTable.Find("CountSides(CShape*)::pcShape"));

	cTable.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Rooted at a folder inside the solution's, only what is declared under
// it is kept; written, the file is the printed table.
//
//////////////////////////////////////////////////////////////////////////
void TestSymbolTableRoot(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CSymbolTable		cTable;
	CTextFile			cFile;
	CFileUtil			cFileUtil;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_SYMBOL_TABLE_SAMPLE));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();

	cTable.Init("Input" _FS_ "Sample" _FS_ "Include" _FS_);
	cTable.Gather(cIndex.GetIndex());
	AssertSize(3, cTable.NumEntries());

	cFileUtil.MakeDir("Output");
	AssertTrue(cTable.Write("Output" _FS_ "Symbols.txt"));
	cFile.Init();
	AssertTrue(cFile.Read("Output" _FS_ "Symbols.txt"));
	AssertString(
		"#__EXTRA_H__\tmacro\tExtra.h\t2\n"
		"SExtra\tclass\tExtra.h\t6\n"
		"SExtra::iValue\tfield\tExtra.h\t8\n", cFile.Text());
	cFile.Kill();

	cTable.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The key of the symbol szText names, "none" if it names none.
//
//////////////////////////////////////////////////////////////////////////
static const char* ResolvedKey(CReferenceResolver* pcResolver, const char* szText)
{
	SSymbolTableEntry*	psEntry;

	psEntry = pcResolver->ResolveSymbol(szText);
	return psEntry ? psEntry->szKey.Text() : "none";
}


//////////////////////////////////////////////////////////////////////////
//
// A class's bases are its line's last field, a template base by its
// template's key, and a reference finds a member through the class that
// inherits it: from a template base, from a base's base, and the class's
// own before a base's.  Written and read, the bases are kept.
//
//////////////////////////////////////////////////////////////////////////
void TestSymbolTableBases(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CSymbolTable		cTable;
	CSymbolTable		cRead;
	CReferenceResolver	cResolver;
	CChars				szText;
	CChars				szReadText;
	CFileUtil			cFileUtil;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_SYMBOL_TABLE_BASES));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();

	cTable.Init("Input" _FS_ "Bases");
	cTable.Gather(cIndex.GetIndex());

	szText.Init();
	cTable.Print(&szText);
	AssertString(
		"#__BASES_H__\tmacro\tBases.h\t2\n"
		"CDerived\tclass\tBases.h\t21\tCTemplateBase;CPlainBase\n"
		"CDerived::Shared()\tfunction\tBases.h\t24\n"
		"CGrandchild\tclass\tBases.h\t28\tCDerived\n"
		"CPlainBase\tclass\tBases.h\t13\n"
		"CPlainBase::Count()\tfunction\tBases.h\t16\n"
		"CPlainBase::Shared()\tfunction\tBases.h\t17\n"
		"CTemplateBase\tclass-template\tBases.h\t6\n"
		"CTemplateBase::Split(char)\tfunction\tBases.h\t9\n", szText.Text());

	cResolver.Init(&cTable, NULL);
	AssertString("CTemplateBase::Split(char)", ResolvedKey(&cResolver, "CDerived::Split"));
	AssertString("CTemplateBase::Split(char)", ResolvedKey(&cResolver, "CDerived::Split(char)"));
	AssertString("CPlainBase::Count()", ResolvedKey(&cResolver, "CDerived::Count"));
	AssertString("CPlainBase::Count()", ResolvedKey(&cResolver, "CGrandchild::Count(void)"));
	AssertString("CTemplateBase::Split(char)", ResolvedKey(&cResolver, "CGrandchild::Split"));
	AssertString("CDerived::Shared()", ResolvedKey(&cResolver, "CDerived::Shared"));
	AssertString("CDerived::Shared()", ResolvedKey(&cResolver, "CGrandchild::Shared"));
	AssertString("CPlainBase::Shared()", ResolvedKey(&cResolver, "CPlainBase::Shared"));
	AssertNull(cResolver.ResolveSymbol("CGrandchild::Split(int)"));
	AssertNull(cResolver.ResolveSymbol("CGrandchild::Missing"));
	AssertNull(cResolver.ResolveSymbol("CPlainBase::Split"));
	cResolver.Kill();

	cFileUtil.MakeDir("Output");
	AssertTrue(cTable.Write("Output" _FS_ "Bases.txt"));
	cRead.Init(NULL);
	AssertTrue(cRead.Read("Output" _FS_ "Bases.txt"));
	szReadText.Init();
	cRead.Print(&szReadText);
	AssertString(szText.Text(), szReadText.Text());
	szReadText.Kill();
	cRead.Kill();
	szText.Kill();

	cTable.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSymbolTable(void)
{
	BeginTests();

	TestSymbolTableSample();
	TestSymbolTableRoot();
	TestSymbolTableBases();

	TestStatistics();
}

