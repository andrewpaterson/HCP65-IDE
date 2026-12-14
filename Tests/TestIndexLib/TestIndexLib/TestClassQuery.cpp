#include "BaseLib/FileUtil.h"
#include "BuildLib/BuildWorkspace.h"
#include "IndexLib/WorkspaceIndex.h"
#include "IndexLib/ClassQuery.h"
#include "TestLib/Assert.h"


#define TEST_CLASS_QUERY_SOLUTION	"Input" _FS_ "ClassQuery" _FS_ "ClassQuery.sln"


//////////////////////////////////////////////////////////////////////////
//
// What the query finds in Input/ClassQuery by the words and the shapes
// (NULL for none), each "<class> <file>:<line> (<why>) <comment>" with
// "|" for the comment's new lines, joined by new lines.
//
//////////////////////////////////////////////////////////////////////////
static void TestClassQueryRun(CWorkspaceIndex* pcIndex, const char* szWords, const char* szShapes, CChars* pszDest)
{
	CClassQuery				cQuery;
	CArrayClassQueryMatches	asMatches;
	SClassQueryMatch*		psMatch;
	size					i;

	cQuery.Init();
	if (szWords)
	{
		cQuery.AddWords(szWords);
	}
	if (szShapes)
	{
		AssertTrue(cQuery.AddShapes(szShapes));
	}
	asMatches.Init();
	cQuery.Run(pcIndex, &asMatches);
	pszDest->Init();
	for (i = 0; i < asMatches.NumElements(); i++)
	{
		psMatch = asMatches.Get(i);
		pszDest->Append(i == 0 ? "" : "\n")->Append(psMatch->szKey)->Append(' ')->Append(FindPathFileName(psMatch->szFile.Text()));
		pszDest->Append(':')->Append(psMatch->iLine + 1)->Append(" (")->Append(psMatch->szWhy)->Append(") ")->Append(psMatch->szComment);
	}
	pszDest->Replace('\n', '|');
	pszDest->Replace("|C", "\nC");
	CClassQuery::KillMatches(&asMatches);
	cQuery.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Classes found by the words in their names, comments and fields, and by
// the shapes of their fields; the comment over a template's line is the
// class's; a class with no comment has none; a field declared second of
// a declaration has the declaration's type.
//
//////////////////////////////////////////////////////////////////////////
void TestClassQueryWorkspace(void)
{
	CBuildWorkspace	cWorkspace;
	CWorkspaceIndex	cIndex;
	CArrayChars		aszProblems;
	CChars			szFound;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_CLASS_QUERY_SOLUTION));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	aszProblems.Init();
	cIndex.TakeIndexingProblems(&aszProblems);
	AssertSize(0, aszProblems.NumElements());
	aszProblems.Kill();

	TestClassQueryRun(&cIndex, "pool", NULL, &szFound);
	AssertString("CChunkPool Pool.h:6 (name \"pool\") Chunks of one size kept for reuse.", szFound.Text());
	szFound.Kill();

	TestClassQueryRun(&cIndex, "REUSE,nothing", NULL, &szFound);
	AssertString("CChunkPool Pool.h:6 (comment \"reuse\") Chunks of one size kept for reuse.", szFound.Text());
	szFound.Kill();

	TestClassQueryRun(&cIndex, NULL, "pointer,count", &szFound);
	AssertString("CChunkPool Pool.h:6 (holds a pointer mpvChunks, a count muiUsed) Chunks of one size kept for reuse.", szFound.Text());
	szFound.Kill();

	TestClassQueryRun(&cIndex, NULL, "self", &szFound);
	AssertString("CListNode Pool.h:21 (holds a self mpcNext) A node of a list|by hand.", szFound.Text());
	szFound.Kill();

	TestClassQueryRun(&cIndex, "value", "count", &szFound);
	AssertString("CPlain Pool.h:29 (field miValue \"value\"; holds a count miValue) ", szFound.Text());
	szFound.Kill();

	TestClassQueryRun(&cIndex, "value", NULL, &szFound);
	AssertString("CListNode Pool.h:21 (field mValue \"value\") A node of a list|by hand.\nCPlain Pool.h:29 (field miValue \"value\") ", szFound.Text());
	szFound.Kill();

	TestClassQueryRun(&cIndex, "milast", NULL, &szFound);
	AssertString("CChunkPool Pool.h:6 (field miLast \"milast\") Chunks of one size kept for reuse.", szFound.Text());
	szFound.Kill();

	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The shapes' names, and what a field's type is taken as.
//
//////////////////////////////////////////////////////////////////////////
void TestClassQueryShapes(void)
{
	CClassQuery	cQuery;

	cQuery.Init();
	AssertTrue(cQuery.AddShapes("pointer,count"));
	AssertInt(CLASS_QUERY_POINTER | CLASS_QUERY_COUNT, cQuery.GetShapes());
	AssertFalse(cQuery.AddShapes("pointer,list"));
	cQuery.AddWords("pool, Chunk,,pool");
	AssertSize(2, cQuery.NumWords());
	cQuery.Kill();

	AssertTrue(IsClassQueryIntegerType("size"));
	AssertTrue(IsClassQueryIntegerType("unsigned int"));
	AssertTrue(IsClassQueryIntegerType("const int32"));
	AssertFalse(IsClassQueryIntegerType("CChars"));
	AssertFalse(IsClassQueryIntegerType("sized"));
	AssertFalse(IsClassQueryIntegerType(""));

	AssertTrue(IsClassQueryPointerType("void*"));
	AssertTrue(IsClassQueryPointerType("Ptr<CThing>"));
	AssertTrue(IsClassQueryPointerType("CPointer"));
	AssertFalse(IsClassQueryPointerType("CArrayTemplate<SThing*>"));
	AssertFalse(IsClassQueryPointerType("CPointers"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestClassQuery(void)
{
	BeginTests();

	TestClassQueryShapes();
	TestClassQueryWorkspace();

	TestStatistics();
}

