#include "BuildLib/BuildWorkspace.h"
#include "IndexLib/IndexOrder.h"
#include "IndexLib/WorkspaceIndex.h"
#include "TestLib/Assert.h"


#define TEST_INDEX_LAZY_SOLUTION	"Input" _FS_ "Lazy" _FS_ "Lazy.sln"


//////////////////////////////////////////////////////////////////////////
//
// The Lazy solution indexed on iThreads threads: its index in its own
// order, and what its phases' times say.
//
//////////////////////////////////////////////////////////////////////////
static void TestIndexLazyIndex(bool bLazy, int iThreads, bool bTwice, CChars* pszOrder, CChars* pszTimes)
{
	CBuildWorkspace	cWorkspace;
	CWorkspaceIndex	cIndex;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_INDEX_LAZY_SOLUTION));
	cIndex.Init(&cWorkspace);
	cIndex.SetThreads(iThreads);
	cIndex.SetTimes(true);
	cIndex.SetLazyHeaders(bLazy);
	cIndex.StartIndexing();
	if (bTwice)
	{
		//Started again before it is done, or just after: nothing is left of what the first recorded.
		cIndex.StartIndexing();
	}
	cIndex.WaitForIndexing();

	pszOrder->Init();
	CIndexOrder::Print(cIndex.GetIndex(), pszOrder);
	pszTimes->Init();
	cIndex.PrintTimes(pszTimes);

	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A project's units but its first leave the header declarations they don't
// use unparsed, and the index is the same, its order too, as with every
// unit parsing all of its headers: on one thread or several, whatever
// order they do the units in, and when the indexing is started again.
// Late.cpp and Tools' Nearer.cpp, which aren't their projects' first units,
// record the headers those didn't include, 6 of the 19 declarations.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexLazySame(void)
{
	CChars	szWhole;
	CChars	szWholeTimes;
	CChars	szLazy;
	CChars	szLazyTimes;
	int		iThreads;

	TestIndexLazyIndex(false, 1, false, &szWhole, &szWholeTimes);
	AssertTrue(szWhole.Contains("CHolder"));
	AssertFalse(szWholeTimes.Contains("times: lazy"));

	for (iThreads = 1; iThreads <= 4; iThreads++)
	{
		TestIndexLazyIndex(true, iThreads, iThreads >= 3, &szLazy, &szLazyTimes);
		AssertString(szWhole.Text(), szLazy.Text());
		AssertTrue(szLazyTimes.Contains("times: lazy\t7 units left 47 header declarations unparsed, used 29 of them, and read 29 of those from their blocks\n"));
		AssertTrue(szLazyTimes.Contains("times: records\t19 header declarations in "));
		szLazyTimes.Kill();
		szLazy.Kill();
	}

	szWholeTimes.Kill();
	szWhole.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexLazy(void)
{
	BeginTests();

	TestIndexLazySame();

	TestStatistics();
}

