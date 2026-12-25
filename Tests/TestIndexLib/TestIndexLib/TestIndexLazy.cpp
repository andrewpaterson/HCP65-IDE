#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BuildLib/BuildWorkspace.h"
#include "IndexLib/IndexOrder.h"
#include "IndexLib/WorkspaceIndex.h"
#include "TestLib/Assert.h"


#define TEST_INDEX_LAZY_FOLDER		"Input" _FS_ "Lazy" _FS_
#define TEST_INDEX_LAZY_SOLUTION	TEST_INDEX_LAZY_FOLDER "Lazy.sln"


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
// The unit szUnit of the workspace's first project parsed again, as an
// edited file is, and checked: how many header declarations it left
// unparsed, and what it names in Holder.h ("line:column symbol", a line
// each, in the index's order).
//
//////////////////////////////////////////////////////////////////////////
static size TestIndexLazyParse(CWorkspaceIndex* pcIndex, const char* szUnit, bool bRecord, const char* szWholeHeader, CChars* pszNames)
{
	CParsedUnit			cUnit;
	CCPPSemanticPass	cPass;
	CCPPIndex			cNames;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	CFileUtil			cFileUtil;
	CChars				szFile;
	CChars				szErrors;
	CChars				sz;
	size				uiSkipped;
	size				i;
	size				j;

	szFile.Init(TEST_INDEX_LAZY_FOLDER);
	szFile.Append(szUnit);
	cFileUtil.FullPath(&szFile);
	szErrors.Init();
	cUnit.Init();
	pcIndex->UseHeaderRecords(&cUnit, 0, bRecord);
	if (szWholeHeader)
	{
		cUnit.AddWholeHeader(szWholeHeader);
	}
	AssertTrue(pcIndex->ParseUnit(0, szFile.Text(), NULL, &cUnit, &szErrors));
	AssertString("", szErrors.Text());
	uiSkipped = cUnit.mcParser.NumLazySkipped();

	pszNames->Clear();
	cPass.Init();
	cUnit.Check(&cPass, false);
	cNames.Init();
	cNames.AddUnit(&cUnit.mcTokeniser, &cUnit.mcTree, &cPass);
	for (i = 0; i < cNames.NumSymbols(); i++)
	{
		pcSymbol = cNames.GetSymbol(i);
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			sz.Init(cNames.GetFileName(psLocation->uiFile));
			if (sz.EndsWith("Holder.h"))
			{
				pszNames->Append(psLocation->iLine + 1)->Append(':')->Append(psLocation->iColumn + 1)->Append(' ')->Append(pcSymbol->mszKey)->AppendNewLine();
			}
			sz.Kill();
		}
	}
	cNames.Kill();
	cPass.Kill();
	cUnit.Kill();
	szErrors.Kill();
	szFile.Kill();
	return uiSkipped;
}


//////////////////////////////////////////////////////////////////////////
//
// When a header is edited every project's records are dropped.  Until a
// parse is asked to make them again each parses everything; the first that
// is asked does and records, and the next leaves unparsed what that one
// had.  What a name in another header means is then what the edit made it
// mean: Holder.h's SPen names CShape, for which the edited Shape.h has a
// nearer class.  The records are no larger after a thousand edits.
//
// Shape.h and Holder.h have four declarations each that can be left, and
// Holder.h a namespace, which is recorded but looked into and never left.
// The edited Shape.h has a namespace more, and a class in it.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexLazyDropped(void)
{
	CBuildWorkspace	cWorkspace;
	CWorkspaceIndex	cIndex;
	CFileUtil		cFileUtil;
	CTextFile		cFile;
	CChars			szHeader;
	CChars			szHolder;
	CChars			szText;
	CChars			szNames;
	size			uiRecords;
	int				i;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_INDEX_LAZY_SOLUTION));
	cIndex.Init(&cWorkspace);
	cIndex.SetThreads(2);
	cIndex.SetLazyHeaders(true);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	AssertSize(19, cIndex.NumHeaderRecords());
	AssertTrue(cIndex.HasHeaderRecords(0));
	AssertTrue(cIndex.HasHeaderRecords(1));

	szHeader.Init(TEST_INDEX_LAZY_FOLDER "Shape.h");
	cFileUtil.FullPath(&szHeader);
	szHolder.Init(TEST_INDEX_LAZY_FOLDER "Holder.h");
	cFileUtil.FullPath(&szHolder);
	szNames.Init();

	//The records the indexing made; a header said to be parsed whole is, and only what it uses is looked for.
	AssertSize(8, TestIndexLazyParse(&cIndex, "Point.cpp", true, NULL, &szNames));
	AssertTrue(szNames.Contains("22:15 CShape\n"));
	AssertSize(8, TestIndexLazyParse(&cIndex, "Nothing.cpp", true, NULL, &szNames));
	AssertFalse(szNames.Contains("22:15 "));
	AssertSize(4, TestIndexLazyParse(&cIndex, "Nothing.cpp", true, szHolder.Text(), &szNames));
	AssertTrue(szNames.Contains("22:15 CShape\n"));
	AssertSize(19, cIndex.NumHeaderRecords());

	cFile.Init();
	AssertTrue(cFile.Read(szHeader.Text()));
	szText.Init("namespace Draw { class CShape { public: int Width(void) { return 1; } }; }\n");
	szText.Append(cFile.Text());
	cFile.Kill();
	uiRecords = 0;
	for (i = 0; i < 1000; i++)
	{
		cIndex.SetHeaderText(szHeader.Text(), szText.Text());
		if ((i > 1) && (i < 998))
		{
			//Only that the records don't grow.
			TestIndexLazyParse(&cIndex, "Nothing.cpp", true, NULL, &szNames);
			if (cIndex.NumHeaderRecords() != uiRecords)
			{
				AssertSize(uiRecords, cIndex.NumHeaderRecords());
				break;
			}
			continue;
		}
		AssertSize(0, cIndex.NumHeaderRecords());
		AssertFalse(cIndex.HasHeaderRecords(0));
		AssertFalse(cIndex.HasHeaderRecords(1));
		AssertSize(0, TestIndexLazyParse(&cIndex, "Point.cpp", false, NULL, &szNames));
		AssertSize(0, cIndex.NumHeaderRecords());
		AssertSize(0, TestIndexLazyParse(&cIndex, "Nothing.cpp", true, NULL, &szNames));
		AssertTrue(cIndex.HasHeaderRecords(0));
		AssertFalse(cIndex.HasHeaderRecords(1));
		uiRecords = cIndex.NumHeaderRecords();
		AssertSize(11, uiRecords);
		AssertSize(9, TestIndexLazyParse(&cIndex, "Point.cpp", true, NULL, &szNames));
		AssertSize(uiRecords, cIndex.NumHeaderRecords());
		AssertTrue(szNames.Contains("22:15 Draw::CShape\n"));
		AssertTrue(szNames.Contains("Draw::CShape::Width()\n"));
	}

	//The file's own text again.
	cIndex.SetHeaderText(szHeader.Text(), NULL);
	AssertSize(0, TestIndexLazyParse(&cIndex, "Nothing.cpp", true, NULL, &szNames));
	AssertSize(8, TestIndexLazyParse(&cIndex, "Point.cpp", true, NULL, &szNames));
	AssertTrue(szNames.Contains("22:15 CShape\n"));

	//Made again with the index.
	cIndex.ReindexAll();
	cIndex.WaitForIndexing();
	AssertSize(19, cIndex.NumHeaderRecords());

	szNames.Kill();
	szText.Kill();
	szHolder.Kill();
	szHeader.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexLazy(void)
{
	BeginTests();

	TestIndexLazySame();
	TestIndexLazyDropped();

	TestStatistics();
}

