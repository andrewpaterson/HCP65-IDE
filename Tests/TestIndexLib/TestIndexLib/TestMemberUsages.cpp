#include "BaseLib/FileUtil.h"
#include "BuildLib/BuildWorkspace.h"
#include "IndexLib/WorkspaceIndex.h"
#include "IndexLib/SymbolTable.h"
#include "IndexLib/ReferenceResolver.h"
#include "IndexLib/MemberUsages.h"
#include "BaseLib/ArrayRecords.h"
#include "TestLib/Assert.h"


#define TEST_MEMBER_USAGES_SOLUTION	"Input" _FS_ "Usages" _FS_ "Usages.sln"


//////////////////////////////////////////////////////////////////////////
//
// The uses of the members szNames names, as hcp65index -usages finds
// them, each "<file>:<line>: <container> <how> <symbol>" ("-" for no
// container), joined by new lines; "(none)" if szNames names nothing.
//
//////////////////////////////////////////////////////////////////////////
static void TestMemberUsagesRun(CCPPIndex* pcIndex, CReferenceResolver* pcResolver, const char* szNames, CChars* pszDest)
{
	CArrayChars			aszNames;
	CArrayInt			aiSymbols;
	CArrayMemberUsages	asUsages;
	SMemberUsage*		psUsage;
	size				i;
	size				uiNamed;

	aszNames.Init();
	SplitMemberNames(szNames, &aszNames);
	aiSymbols.Init();
	uiNamed = 0;
	for (i = 0; i < aszNames.NumElements(); i++)
	{
		uiNamed += FindMemberSymbols(pcIndex, pcResolver, aszNames.GetText(i), &aiSymbols);
	}
	asUsages.Init();
	FindMemberUsages(pcIndex, &aiSymbols, &asUsages);
	pszDest->Init();
	if (uiNamed == 0)
	{
		pszDest->Append("(none)");
	}
	for (i = 0; i < asUsages.NumElements(); i++)
	{
		psUsage = asUsages.Get(i);
		pszDest->Append((i == 0) ? "" : "\n")->Append(FindPathFileName(psUsage->szFile.Text()))->Append(':')->Append(psUsage->iLine + 1)->Append(": ");
		pszDest->Append(psUsage->szContainer.Empty() ? "-" : psUsage->szContainer.Text())->Append(' ')->Append(GetMemberUsageName(psUsage->uiUsage))->Append(' ')->Append(psUsage->szSymbol);
	}
	KillRecords(&asUsages);
	aiSymbols.Kill();
	aszNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A field's writes and reads, each in the function it is in; a function
// named without its parameters is all its overloads, with them only the
// one; an override's uses take in the calls through the function it
// overrides; a name naming nothing finds nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestMemberUsagesWorkspace(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CSymbolTable		cTable;
	CReferenceResolver	cResolver;
	CArrayChars			aszFiles;
	CArrayChars			aszProblems;
	CChars				szFound;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_MEMBER_USAGES_SOLUTION));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	aszProblems.Init();
	cIndex.TakeIndexingProblems(&aszProblems);
	AssertSize(0, aszProblems.NumElements());
	aszProblems.Kill();

	cTable.Init("");
	cTable.Gather(cIndex.GetIndex());
	aszFiles.Init();
	cResolver.Init(&cTable, &aszFiles);

	TestMemberUsagesRun(cIndex.GetIndex(), &cResolver, "CLamp::mbOn", &szFound);
	AssertString("Usages.cpp:4: CLamp::Init() write CLamp::mbOn\n"
				 "Usages.cpp:5: CLamp::Switch() write CLamp::mbOn\n"
				 "Usages.cpp:5: CLamp::Switch() read CLamp::mbOn\n"
				 "Usages.cpp:6: CLamp::Switch(bool) write CLamp::mbOn\n"
				 "Usages.cpp:7: CLamp::IsOn() read CLamp::mbOn", szFound.Text());
	szFound.Kill();

	TestMemberUsagesRun(cIndex.GetIndex(), &cResolver, "CLamp::Switch", &szFound);
	AssertString("Usages.cpp:10: CRoom::Light(CLamp*) call CLamp::Switch(bool)\n"
				 "Usages.cpp:11: Count(CLamp*) call CLamp::Switch()", szFound.Text());
	szFound.Kill();

	TestMemberUsagesRun(cIndex.GetIndex(), &cResolver, "CLamp::Switch(bool)", &szFound);
	AssertString("Usages.cpp:10: CRoom::Light(CLamp*) call CLamp::Switch(bool)", szFound.Text());
	szFound.Kill();

	TestMemberUsagesRun(cIndex.GetIndex(), &cResolver, "CBrightLamp::Glow", &szFound);
	AssertString("Usages.cpp:10: CRoom::Light(CLamp*) call CLamp::Glow()", szFound.Text());
	szFound.Kill();

	TestMemberUsagesRun(cIndex.GetIndex(), &cResolver, "CLamp::IsOn, CLamp::Switch(void)", &szFound);
	AssertString("Usages.cpp:10: CRoom::Light(CLamp*) call CLamp::IsOn()\n"
				 "Usages.cpp:11: Count(CLamp*) call CLamp::Switch()\n"
				 "Usages.cpp:11: Count(CLamp*) call CLamp::IsOn()", szFound.Text());
	szFound.Kill();

	TestMemberUsagesRun(cIndex.GetIndex(), &cResolver, "CLamp::Missing", &szFound);
	AssertString("(none)", szFound.Text());
	szFound.Kill();

	cResolver.Kill();
	aszFiles.Kill();
	cTable.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Names split at the commas outside their parameters, white space left
// out; the usages' names.
//
//////////////////////////////////////////////////////////////////////////
void TestMemberUsagesNames(void)
{
	CArrayChars	aszNames;

	aszNames.Init();
	SplitMemberNames(" CShape::Init(int, int) ,CShape::miSides,,CHolder<int,int>::Get ", &aszNames);
	AssertSize(3, aszNames.NumElements());
	AssertString("CShape::Init(int, int)", aszNames.GetText(0));
	AssertString("CShape::miSides", aszNames.GetText(1));
	AssertString("CHolder<int,int>::Get", aszNames.GetText(2));
	aszNames.Kill();

	AssertString("call", GetMemberUsageName(CPPUT_Call));
	AssertString("read", GetMemberUsageName(CPPUT_Read));
	AssertString("write", GetMemberUsageName(CPPUT_Write));
	AssertString("use", GetMemberUsageName(CPPUT_Other));
	AssertString("use", GetMemberUsageName(200));
}


//////////////////////////////////////////////////////////////////////////
//
// Each kind's name is read back as the kind, and no other text is.
//
//////////////////////////////////////////////////////////////////////////
void TestMemberUsagesKinds(void)
{
	uint8	uiUsage;
	uint8	uiFound;

	for (uiUsage = 0; uiUsage < CPPUT_NumUsageTypes; uiUsage++)
	{
		uiFound = CPPUT_NumUsageTypes;
		AssertTrue(FindMemberUsageName(GetMemberUsageName(uiUsage), &uiFound));
		AssertInt(uiUsage, uiFound);
	}
	AssertFalse(FindMemberUsageName("Call", &uiFound));
	AssertFalse(FindMemberUsageName("", &uiFound));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemberUsages(void)
{
	BeginTests();

	TestMemberUsagesNames();
	TestMemberUsagesKinds();
	TestMemberUsagesWorkspace();

	TestStatistics();
}

