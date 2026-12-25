#include "BaseLib/LeakDetector.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestWorkspaceIndex(void);
void TestIndexOrder(void);
void TestIndexTimes(void);
void TestIndexLazy(void);
void TestSymbolTable(void);
void TestReferences(void);
void TestWorkspacePages(void);
void TestDocsSite(void);
void TestPageExamples(void);
void TestMarkdownHighlighter(void);
void TestMarkdownParser(void);
void TestWorkspaceIncludes(void);
void TestSourceText(void);
void TestClassQuery(void);
void TestMemberUsages(void);
void TestSymbolNames(void);
void TestClassRelations(void);
void TestClassRings(void);
void TestClassPages(void);
void TestPageDiagrams(void);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(void)
{
	int iResult;

	BreakOnAllocation(0);
	InitTotalStatistics();
	TypesInit();
	TypeConverterInit();
	MemoryInit();

	TestWorkspaceIndex();
	TestIndexOrder();
	TestIndexTimes();
	TestIndexLazy();
	TestSymbolTable();
	TestReferences();
	TestWorkspacePages();
	TestDocsSite();
	TestPageExamples();
	TestMarkdownHighlighter();
	TestMarkdownParser();
	TestWorkspaceIncludes();
	TestSourceText();
	TestClassQuery();
	TestMemberUsages();
	TestSymbolNames();
	TestClassRelations();
	TestClassRings();
	TestClassPages();
	TestPageDiagrams();

	MemoryKill();
	TypeConverterKill();
	TypesKill();
	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

