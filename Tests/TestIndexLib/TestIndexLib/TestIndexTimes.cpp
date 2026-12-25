#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/ArrayChars.h"
#include "BuildLib/BuildWorkspace.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "IndexLib/IndexTimes.h"
#include "IndexLib/WorkspaceIndex.h"
#include "TestLib/Assert.h"


#define TEST_INDEX_TIMES_SAMPLE		"Input" _FS_ "Sample" _FS_ "Sample.sln"


//////////////////////////////////////////////////////////////////////////
//
// The phases' times are added up and printed with their shares, a project
// with no units has no line, and what the units left unparsed and what was
// recorded for them are said once a unit could leave anything.  Cleared, nothing is left of them.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTimesPhases(void)
{
	CIndexTimes			cTimes;
	CCPPTokeniser		cTokeniser;
	SIndexUnitTokens	sUnit;
	CArrayChars			aszProjects;
	CChars				sz;

	cTimes.Init();
	aszProjects.Init();
	aszProjects.Add("NoUnits");
	cTimes.Add(IP_Parse, 1000000);
	cTimes.Add(IP_Check, 2500000);
	cTimes.Add(IP_Parse, 500000);
	cTimes.Add(IP_Merge, 999);
	AssertLong(1500000, cTimes.GetMicroseconds(IP_Parse));
	AssertLong(0, cTimes.GetMicroseconds(IP_Gather));

	sz.Init();
	cTimes.Print(&aszProjects, 2100, 2, &sz);
	AssertString("\
times: 2100 ms by the clock on 2 threads; 4000 ms of the threads' time in the phases\n\
times: phase\tpreprocess\t0 ms\t0.0%\n\
times: phase\ttokenise\t0 ms\t0.0%\n\
times: phase\tparse\t1500 ms\t37.5%\n\
times: phase\tcheck\t2500 ms\t62.5%\n\
times: phase\tgather\t0 ms\t0.0%\n\
times: phase\tunit checks\t0 ms\t0.0%\n\
times: phase\tmerge\t0 ms\t0.0%\n\
times: all\t0 units\t0 tokens\t0.0%\t0.0%\t0.0%\t(in headers each project's first unit includes, its first two, its first four)\n\
times: waiting\t0 gathered units at most, for the ones before them to be merged\n", sz.Text());
	sz.Kill();

	//Two units that could leave header declarations unparsed, and one that couldn't.
	cTokeniser.Init();
	memset(&sUnit, 0, sizeof(sUnit));
	cTimes.AddUnit(&sUnit, &cTokeniser);
	sUnit.uiJob = 1;
	sUnit.bLazy = true;
	sUnit.iSkipped = 10;
	sUnit.iLoaded = 4;
	sUnit.iRead = 3;
	cTimes.AddUnit(&sUnit, &cTokeniser);
	sUnit.uiJob = 2;
	cTimes.AddUnit(&sUnit, &cTokeniser);
	cTokeniser.Kill();
	//The most that waited at once is kept, and what each project's first unit recorded is added up.
	cTimes.AddWaiting(3);
	cTimes.AddWaiting(7);
	cTimes.AddWaiting(2);
	cTimes.AddRecords(5, 2048);
	cTimes.AddRecords(4, 1024);
	sz.Init();
	cTimes.Print(&aszProjects, 2100, 1, &sz);
	AssertTrue(sz.Contains("on 1 thread; "));
	AssertTrue(sz.Contains("times: project\tNoUnits\t3 units\t0 tokens\t0.0%\t0.0%\t0.0%\n"));
	AssertTrue(sz.EndsWith("times: lazy\t2 units left 20 header declarations unparsed, used 8 of them, and read 6 of those from their blocks\n\
times: records\t9 header declarations in 3 KB\n"));
	AssertTrue(sz.Contains("times: waiting\t7 gathered units at most, "));
	sz.Kill();

	cTimes.Clear();
	AssertLong(0, cTimes.GetMicroseconds(IP_Parse));
	sz.Init();
	cTimes.Print(&aszProjects, 0, 1, &sz);
	AssertFalse(sz.Contains("times: project"));
	AssertFalse(sz.Contains("times: lazy"));
	AssertFalse(sz.Contains("times: records"));
	AssertTrue(sz.Contains("times: waiting\t0 gathered units at most, "));
	AssertTrue(sz.Contains("times: all\t0 units\t0 tokens"));
	sz.Kill();

	aszProjects.Kill();
	cTimes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The sample solution's 144 tokens: Main.cpp is its first unit, and of
// Shape.cpp's the 25 in Shape.h, which Main.cpp includes too, are all that
// could be spared.  With both units first there are none.  An index that
// isn't timed counts nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTimesWorkspace(void)
{
	CBuildWorkspace	cWorkspace;
	CWorkspaceIndex	cIndex;
	CChars			sz;
	int				i;

	for (i = 0; i < 2; i++)
	{
		cWorkspace.Init();
		AssertTrue(cWorkspace.Open(TEST_INDEX_TIMES_SAMPLE));
		cIndex.Init(&cWorkspace);
		cIndex.SetThreads(2);
		cIndex.SetTimes(i == 1);
		cIndex.StartIndexing();
		cIndex.WaitForIndexing();

		sz.Init();
		cIndex.PrintTimes(&sz);
		AssertTrue(sz.Contains(" on 2 threads; "));
		if (i == 0)
		{
			AssertTrue(sz.Contains("times: all\t0 units\t0 tokens\t"));
		}
		else
		{
			AssertTrue(sz.Contains("times: project\tSample\t2 units\t144 tokens\t17.4%\t0.0%\t0.0%\n"));
			AssertTrue(sz.Contains("times: all\t2 units\t144 tokens\t17.4%\t0.0%\t0.0%\t"));
		}
		sz.Kill();
		cIndex.Kill();
		cWorkspace.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTimes(void)
{
	BeginTests();

	TestIndexTimesPhases();
	TestIndexTimesWorkspace();

	TestStatistics();
}
