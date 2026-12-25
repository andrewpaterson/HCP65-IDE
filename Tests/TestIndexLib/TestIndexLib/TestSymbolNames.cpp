#include "BaseLib/FileUtil.h"
#include "BuildLib/BuildWorkspace.h"
#include "IndexLib/SymbolNames.h"
#include "IndexLib/WorkspaceIndex.h"
#include "TestLib/Assert.h"


#define TEST_SYMBOL_NAMES_SOLUTION	"Input" _FS_ "Names" _FS_ "Names.sln"


//////////////////////////////////////////////////////////////////////////
//
// What szName names: "One: " or "Several: " and the symbols' keys sorted,
// spaces between them, or "None".
//
//////////////////////////////////////////////////////////////////////////
static void AssertSymbolNames(const char* szExpected, const char* szName, CCPPIndex* pcIndex)
{
	CSymbolNames		cNames;
	CArrayInt			aiFound;
	CArrayChars			aszKeys;
	CChars				szFound;
	ESymbolNameFound	eFound;
	size				i;

	cNames.Init(pcIndex);
	aiFound.Init();
	eFound = cNames.Find(szName, &aiFound);
	aszKeys.Init();
	for (i = 0; i < aiFound.NumElements(); i++)
	{
		aszKeys.Add(pcIndex->GetSymbol((size)aiFound.GetValue(i))->mszKey.Text());
	}
	aszKeys.QuickSort();
	szFound.Init((eFound == SNF_None) ? "None" : ((eFound == SNF_One) ? "One:" : "Several:"));
	for (i = 0; i < aszKeys.NumElements(); i++)
	{
		szFound.Append(' ')->Append(aszKeys.GetText(i));
	}
	AssertString(szExpected, szFound.Text());
	szFound.Kill();
	aszKeys.Kill();
	aiFound.Kill();
	cNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A name is the symbols with that whole name, else what its class inherits,
// else those whose names end with it; more than one thing is said to be.
//
//////////////////////////////////////////////////////////////////////////
void TestSymbolNamesFind(void)
{
	CBuildWorkspace	cWorkspace;
	CWorkspaceIndex	cIndex;
	CArrayChars		aszProblems;
	CCPPIndex*		pcIndex;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_SYMBOL_NAMES_SOLUTION));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	aszProblems.Init();
	cIndex.TakeIndexingProblems(&aszProblems);
	AssertSize(0, aszProblems.NumElements());
	aszProblems.Kill();
	pcIndex = cIndex.GetIndex();

	//The whole name: a function's overloads together, or the one with the parameters written.
	AssertSymbolNames("One: CLamp", "CLamp", pcIndex);
	AssertSymbolNames("One: CLamp", "::CLamp", pcIndex);
	AssertSymbolNames("One: CLamp::CLamp()", "CLamp::CLamp", pcIndex);
	AssertSymbolNames("One: CLamp::Set(char const*, int) CLamp::Set(int)", "CLamp::Set", pcIndex);
	AssertSymbolNames("One: CLamp::Set(char const*, int)", "CLamp::Set(const char *, int)", pcIndex);
	AssertSymbolNames("One: CLamp::Get() const", "CLamp::Get(void)", pcIndex);
	AssertSymbolNames("One: CLamp::miLevel", "CLamp::miLevel", pcIndex);
	AssertSymbolNames("None", "CLamp::Set(float)", pcIndex);
	AssertSymbolNames("One: Red", "Red", pcIndex);

	//A macro without its '#' or with it, and an enumerator with its enum or without.
	AssertSymbolNames("One: #LAMP_COUNT", "LAMP_COUNT", pcIndex);
	AssertSymbolNames("One: #LAMP_COUNT", "#LAMP_COUNT", pcIndex);
	AssertSymbolNames("One: ELampState::LS_On", "ELampState::LS_On", pcIndex);
	AssertSymbolNames("One: ELampState::LS_On", "LS_On", pcIndex);

	//What a class inherits, from its bases' bases and from a template: its own first.
	AssertSymbolNames("One: CLamp::Set(char const*, int) CLamp::Set(int)", "CTinyDeskLamp::Set", pcIndex);
	AssertSymbolNames("One: CLamp::Set(int)", "CTinyDeskLamp::Set(int)", pcIndex);
	AssertSymbolNames("One: CDeskLamp::Get(int)", "CTinyDeskLamp::Get", pcIndex);
	AssertSymbolNames("One: CHolder::Take()", "CTinyDeskLamp::Take", pcIndex);
	AssertSymbolNames("None", "CTinyDeskLamp::Glow", pcIndex);

	//The end of a name, when it is one thing's.
	AssertSymbolNames("One: CLamp::OnlyHere()", "OnlyHere", pcIndex);
	AssertSymbolNames("One: Blue::Shine(int)", "Shine(int)", pcIndex);

	//Several things: a macro and a function, the same names in two namespaces and in two classes.  Each is given once.
	AssertSymbolNames("Several: #Dim Dim(CLamp*, int)", "Dim", pcIndex);
	AssertSymbolNames("One: Dim(CLamp*, int)", "Dim(CLamp*, int)", pcIndex);
	AssertSymbolNames("Several: Blue::Shine(int) Red::Shine() SInside::Shine", "Shine", pcIndex);
	AssertSymbolNames("Several: Blue::CBulb Red::CBulb", "CBulb", pcIndex);
	AssertSymbolNames("Several: Blue::CBulb::Glow() Red::CBulb::Glow()", "CBulb::Glow", pcIndex);
	AssertSymbolNames("One: Red::CBulb::Glow()", "Red::CBulb::Glow", pcIndex);

	//Nothing, and a function's own locals: only a class's members there have a name of their own.
	AssertSymbolNames("None", "OnlyInside", pcIndex);
	AssertSymbolNames("None", "SInside", pcIndex);
	AssertSymbolNames("None", "Lamp", pcIndex);
	AssertSymbolNames("None", "", pcIndex);
	AssertSymbolNames("None", "::", pcIndex);
	AssertSymbolNames("None", "CLamp::", pcIndex);
	AssertSymbolNames("None", "(int)", pcIndex);

	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestSymbolNames(void)
{
	BeginTests();

	TestSymbolNamesFind();

	TestStatistics();
}

