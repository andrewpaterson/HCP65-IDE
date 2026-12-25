#include <stdlib.h>
#include <string.h>
#include "BaseLib/ArrayRecords.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/Atomic.h"
#include "BaseLib/Timer.h"
#include "BuildLib/BuildWorkspace.h"
#include "IndexLib/WorkspaceIndex.h"
#include "IndexLib/SystemHeaders.h"
#include "TestLib/Assert.h"


#define TEST_WORKSPACE_INDEX_SAMPLE		"Input" _FS_ "Sample" _FS_ "Sample.sln"
#define TEST_WORKSPACE_INDEX_TARGET		"Input" _FS_ "Target" _FS_ "Target.sln"
#define TEST_WORKSPACE_INDEX_TARGET_SFT	"Input" _FS_ "Target" _FS_ "TargetSFT.sln"
#define TEST_WORKSPACE_INDEX_TARGET_PC	"Input" _FS_ "Target" _FS_ "TargetPC.sln"
#define TEST_WORKSPACE_INDEX_LIBC65		"Input" _FS_ "Target" _FS_ "Libc65"
#define TEST_WORKSPACE_INDEX_RUNTIME		"Input" _FS_ "Runtime" _FS_ "Runtime.sln"
#define TEST_WORKSPACE_INDEX_NO_RUNTIME	"Input" _FS_ "Runtime" _FS_ "NoRuntime.sln"
#define TEST_WORKSPACE_INDEX_THREAD_MARKS	"Input" _FS_ "ThreadMarks" _FS_ "ThreadMarks.sln"
#define TEST_WORKSPACE_INDEX_TYPEDEFS		"Input" _FS_ "Typedefs" _FS_ "Typedefs.sln"
#define TEST_WORKSPACE_INDEX_UNINCLUDED	"Input" _FS_ "Unincluded" _FS_ "Unincluded.sln"
#define TEST_WORKSPACE_INDEX_FORGET		"Input" _FS_ "Forget" _FS_ "Forget.sln"
#define TEST_WORKSPACE_INDEX_SYSTEM_ROOT	"HCP65_IDE_SYSTEM_ROOT"


//////////////////////////////////////////////////////////////////////////
//
// Where GCC's headers for Linux are looked for (HCP65_IDE_SYSTEM_ROOT)
// set to szRoot, or taken away for NULL.
//
//////////////////////////////////////////////////////////////////////////
static void TestWorkspaceIndexSetSystemRoot(const char* szRoot)
{
#ifdef _WIN32
	_putenv_s(TEST_WORKSPACE_INDEX_SYSTEM_ROOT, (szRoot != NULL) ? szRoot : "");
#else
	if (szRoot != NULL)
	{
		setenv(TEST_WORKSPACE_INDEX_SYSTEM_ROOT, szRoot, 1);
	}
	else
	{
		unsetenv(TEST_WORKSPACE_INDEX_SYSTEM_ROOT);
	}
#endif
}


//////////////////////////////////////////////////////////////////////////
//
// The system root as it was (empty for none), set in pszDest, so it can
// be put back (TestWorkspaceIndexRestoreSystemRoot).
//
//////////////////////////////////////////////////////////////////////////
static void TestWorkspaceIndexKeepSystemRoot(CChars* pszDest)
{
	pszDest->Init((getenv(TEST_WORKSPACE_INDEX_SYSTEM_ROOT) != NULL) ? getenv(TEST_WORKSPACE_INDEX_SYSTEM_ROOT) : "");
}


static void TestWorkspaceIndexRestoreSystemRoot(CChars* pszKept)
{
	TestWorkspaceIndexSetSystemRoot(pszKept->Empty() ? NULL : pszKept->Text());
	pszKept->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A Linux root folder called szName in Output, its full path set in
// pszDest: with bGCC GCC 15's header folders as Linux has them, with a
// limits.h that takes its values from g++'s own macros as GCC's does, and
// in usr/include OnlyLinux.h (SOnlyLinux), both of which
// TestWorkspaceIndexTarget's Target.cpp includes in a GCC configuration;
// without, empty.
//
//////////////////////////////////////////////////////////////////////////
static void TestWorkspaceIndexMakeLinuxRoot(const char* szName, bool bGCC, CChars* pszDest)
{
	static const char*	aszFolders[] = { "usr/include/c++/15", "usr/include/x86_64-linux-gnu/c++/15", "usr/lib/gcc/x86_64-linux-gnu/15/include" };
	CFileUtil			cFileUtil;
	CChars				szFolder;
	CTextFile			cHeader;
	size				i;

	pszDest->Init("Output" _FS_);
	pszDest->Append(szName);
	cFileUtil.FullPath(pszDest);
	cFileUtil.RemoveDir(pszDest->Text());
	AssertTrue(cFileUtil.TouchDir(pszDest->Text(), false));
	if (bGCC)
	{
		for (i = 0; i < sizeof(aszFolders) / sizeof(char*); i++)
		{
			szFolder.Init(pszDest);
			szFolder.Append('/');
			szFolder.Append(aszFolders[i]);
			AssertTrue(cFileUtil.TouchDir(szFolder.Text(), false));
			szFolder.Kill();
		}
		szFolder.Init(pszDest);
		szFolder.Append("/usr/include/OnlyLinux.h");
		cHeader.Init("struct SOnlyLinux { int i; };\n");
		AssertTrue(cHeader.Write(szFolder.Text()));
		cHeader.Kill();
		szFolder.Kill();

		szFolder.Init(pszDest);
		szFolder.Append("/usr/lib/gcc/x86_64-linux-gnu/15/include/limits.h");
		cHeader.Init("#define CHAR_BIT __CHAR_BIT__\n"
			"#define SCHAR_MAX __SCHAR_MAX__\n"
			"#define SHRT_MAX __SHRT_MAX__\n"
			"#define INT_MAX __INT_MAX__\n"
			"#define LONG_MAX __LONG_MAX__\n"
			"#define LLONG_MAX __LONG_LONG_MAX__\n");
		AssertTrue(cHeader.Write(szFolder.Text()));
		cHeader.Kill();
		szFolder.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestWorkspaceIndexEndsWith(const char* szName, const char* szEnd)
{
	size	uiName;
	size	uiEnd;

	uiName = strlen(szName);
	uiEnd = strlen(szEnd);
	return (uiName >= uiEnd) && (StringCompare(&szName[uiName - uiEnd], szEnd) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the index has a place of szKey in a file whose name ends with
// szFile.
//
//////////////////////////////////////////////////////////////////////////
static bool TestWorkspaceIndexHasPlaceIn(CCPPIndex* pcIndex, const char* szKey, const char* szFile)
{
	CCPPIndexSymbol*	pcSymbol;
	size				i;

	pcSymbol = pcIndex->FindSymbol(szKey);
	if (pcSymbol == NULL)
	{
		return false;
	}
	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		if (TestWorkspaceIndexEndsWith(pcIndex->GetFileName(pcSymbol->GetLocation(i)->uiFile), szFile))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The sample solution indexed with its first configuration, Debug|x64:
// both .cpp files (the .asm isn't C++), the header they share gathered
// once, the include path's header found, the project's own define and
// MSVC's for x64 and Debug defined, and a member call through a pointer
// resolved to the member it calls.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexSample(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CCPPIndex*			pcIndex;
	SCPPIndexLocation*	psDefinition;
	CArrayChars			aszProblems;
	CChars				szUnit;
	size				uiIndexed;
	size				uiToIndex;
	size				uiProject;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_SAMPLE));
	AssertSize(1, cWorkspace.NumProjects());

	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();

	cIndex.GetIndexingProgress(&uiIndexed, &uiToIndex);
	AssertSize(2, uiToIndex);
	AssertSize(2, uiIndexed);
	AssertFalse(cIndex.IsIndexing());
	AssertSize(1, cIndex.NumIndexings());
	AssertTrue(cIndex.GetIndexingMilliseconds() >= 0);

	aszProblems.Init();
	cIndex.TakeIndexingProblems(&aszProblems);
	AssertSize(0, aszProblems.NumElements());
	aszProblems.Kill();
	AssertSize(0, cIndex.NumIndexingProblemUnits());

	pcIndex = cIndex.GetIndex();
	AssertNotNull(pcIndex->FindSymbol("CShape"));
	AssertNotNull(pcIndex->FindSymbol("CShape::Init(int)"));
	AssertNotNull(pcIndex->FindSymbol("CountSides(CShape*)"));
	AssertNotNull(pcIndex->FindSymbol("SExtra"));
	AssertNotNull(pcIndex->FindSymbol("UseExtra(SExtra*)"));

	//The member call in Main.cpp is a place of CShape::GetSides, which Shape.h declares and Shape.cpp defines.
	AssertTrue(TestWorkspaceIndexHasPlaceIn(pcIndex, "CShape::GetSides()", "Main.cpp"));
	AssertTrue(TestWorkspaceIndexHasPlaceIn(pcIndex, "CShape::GetSides()", "Shape.h"));
	AssertTrue(TestWorkspaceIndexHasPlaceIn(pcIndex, "CShape::GetSides()", "Shape.cpp"));

	//Debug|x64: the project's define, and MSVC's for x64 and Debug.
	AssertNotNull(pcIndex->FindSymbol("ProjectDefined()"));
	AssertNotNull(pcIndex->FindSymbol("Wide()"));
	AssertNotNull(pcIndex->FindSymbol("Debugging()"));
	AssertNull(pcIndex->FindSymbol("Narrow()"));

	//The header both units include (where CShape is defined) was gathered by the first to include it, Main.cpp, the
	//first job: units are merged in their order.
	psDefinition = pcIndex->FindSymbol("CShape")->GetDefinition();
	AssertNotNull(psDefinition);
	AssertTrue(TestWorkspaceIndexEndsWith(pcIndex->GetFileName(psDefinition->uiFile), "Shape.h"));
	szUnit.Init();
	AssertTrue(cIndex.GetIncluder(pcIndex->GetFileName(psDefinition->uiFile), &uiProject, &szUnit));
	AssertSize(0, uiProject);
	AssertTrue(szUnit.EndsWith("Main.cpp"));
	szUnit.Kill();

	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Indexed again as Release|Win32 (a build configuration a solution
// that lists no toolchain's has for each of its own): the project's
// Debug|x64 define is gone, and MSVC's are Win32's and not Debug's.  The
// headers preprocessed for Debug|x64 are forgotten with its projects:
// kept, the new projects' files found what was preprocessed from the old
// ones' freed text, and the headers' #defines failed in most runs.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexConfiguration(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CCPPIndex*			pcIndex;
	CArrayChars			aszProblems;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_SAMPLE));
	cIndex.Init(&cWorkspace);

	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	AssertNotNull(cIndex.GetIndex()->FindSymbol("Wide()"));
	AssertTrue(cIndex.NumCachedHeaders() > 0);

	cIndex.SetConfiguration("Release|Win32");
	AssertString("Release|Win32", cIndex.GetConfiguration());
	AssertSize(0, cIndex.NumCachedHeaders());
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	AssertSize(2, cIndex.NumIndexings());
	aszProblems.Init();
	cIndex.TakeIndexingProblems(&aszProblems);
	AssertSize(0, aszProblems.NumElements());
	aszProblems.Kill();

	pcIndex = cIndex.GetIndex();
	AssertNotNull(pcIndex->FindSymbol("CountSides(CShape*)"));
	AssertNotNull(pcIndex->FindSymbol("Narrow()"));
	AssertNull(pcIndex->FindSymbol("Wide()"));
	AssertNull(pcIndex->FindSymbol("ProjectDefined()"));
	AssertNull(pcIndex->FindSymbol("Debugging()"));

	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace indexed with szConfiguration, with no problems.
//
//////////////////////////////////////////////////////////////////////////
static void TestWorkspaceIndexTargetIndex(CWorkspaceIndex* pcIndex, const char* szConfiguration)
{
	CArrayChars	aszProblems;

	pcIndex->SetConfiguration(szConfiguration);
	pcIndex->StartIndexing();
	pcIndex->WaitForIndexing();
	aszProblems.Init();
	pcIndex->TakeIndexingProblems(&aszProblems);
	AssertSize(0, aszProblems.NumElements());
	aszProblems.Kill();
	AssertNotNull(pcIndex->GetIndex()->FindSymbol("Always()"));
}


//////////////////////////////////////////////////////////////////////////
//
// A solution read with an HCP65 build configuration is indexed as
// hcp65build compiles it: the target's defines, its platform's machine's
// (__HCP65__, or __SFT65__ for SFT65C816) and none of MSVC's, and
// Libc65's headers for the system's.  Read with a GCC one it has GCC's
// defines for Linux, those of the project's GCC-x64 configuration and
// Linux's headers, here a made root's, on Windows as on Linux.  Read with
// MSVC's it is as before.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexTarget(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CCPPIndex*			pcIndex;
	CChars				szKept;
	CChars				szRoot;
	CFileUtil			cFileUtil;

	TestWorkspaceIndexKeepSystemRoot(&szKept);
	TestWorkspaceIndexMakeLinuxRoot("LinuxRoot", true, &szRoot);
	TestWorkspaceIndexSetSystemRoot(szRoot.Text());

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_TARGET));
	cIndex.Init(&cWorkspace);
	cIndex.SetLibc65Directory(TEST_WORKSPACE_INDEX_LIBC65);
	pcIndex = cIndex.GetIndex();

	TestWorkspaceIndexTargetIndex(&cIndex, "Debug|Win32");
	AssertNotNull(pcIndex->FindSymbol("OnHost()"));
	AssertNull(pcIndex->FindSymbol("OnHCP65()"));
	AssertNull(pcIndex->FindSymbol("OnSFT65()"));
	AssertNull(pcIndex->FindSymbol("OnW65C816()"));
	AssertNull(pcIndex->FindSymbol("On65C64()"));
	AssertNull(pcIndex->FindSymbol("SOnly65"));
	AssertNull(pcIndex->FindSymbol("OnLinux()"));
	AssertNull(pcIndex->FindSymbol("WithLinuxDefine()"));
	AssertNull(pcIndex->FindSymbol("SOnlyLinux"));

	TestWorkspaceIndexTargetIndex(&cIndex, "Debug|GCC-x64");
	AssertNull(pcIndex->FindSymbol("OnHost()"));
	AssertNotNull(pcIndex->FindSymbol("OnLinux()"));
	AssertNotNull(pcIndex->FindSymbol("WithLinuxLimits()"));
	AssertNotNull(pcIndex->FindSymbol("WithLinuxLongLimits()"));
	AssertNotNull(pcIndex->FindSymbol("WithLinuxDefine()"));
	AssertNotNull(pcIndex->FindSymbol("SOnlyLinux"));
	AssertFalse(cIndex.IsMissingGCCDirectories());
	AssertNull(pcIndex->FindSymbol("OnW65C816()"));
	AssertNull(pcIndex->FindSymbol("SOnly65"));

	TestWorkspaceIndexTargetIndex(&cIndex, "Debug|HCP65C816");
	AssertNull(pcIndex->FindSymbol("OnHost()"));
	AssertNotNull(pcIndex->FindSymbol("OnW65C816()"));
	AssertNotNull(pcIndex->FindSymbol("WithAssembly()"));
	AssertNull(pcIndex->FindSymbol("On65C64()"));
	AssertNotNull(pcIndex->FindSymbol("SOnly65"));
	AssertNull(pcIndex->FindSymbol("OnLinux()"));
	AssertNull(pcIndex->FindSymbol("WithLinuxDefine()"));
	AssertNotNull(pcIndex->FindSymbol("OnHCP65()"));
	AssertNull(pcIndex->FindSymbol("OnSFT65()"));

	TestWorkspaceIndexTargetIndex(&cIndex, "Debug|HCP65C64");
	AssertNull(pcIndex->FindSymbol("OnHost()"));
	AssertNull(pcIndex->FindSymbol("OnW65C816()"));
	AssertNull(pcIndex->FindSymbol("WithAssembly()"));
	AssertNotNull(pcIndex->FindSymbol("On65C64()"));
	AssertNotNull(pcIndex->FindSymbol("SOnly65"));
	AssertNotNull(pcIndex->FindSymbol("OnHCP65()"));
	AssertNull(pcIndex->FindSymbol("OnSFT65()"));

	cIndex.Kill();
	cWorkspace.Kill();

	//The same project for the SFT board: the W65C816's defines, and the board's machine's in place of the HCP65's.
	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_TARGET_SFT));
	cIndex.Init(&cWorkspace);
	cIndex.SetLibc65Directory(TEST_WORKSPACE_INDEX_LIBC65);
	pcIndex = cIndex.GetIndex();
	TestWorkspaceIndexTargetIndex(&cIndex, "Debug|SFT65C816");
	AssertNull(pcIndex->FindSymbol("OnHost()"));
	AssertNotNull(pcIndex->FindSymbol("OnW65C816()"));
	AssertNotNull(pcIndex->FindSymbol("SOnly65"));
	AssertNotNull(pcIndex->FindSymbol("OnSFT65()"));
	AssertNull(pcIndex->FindSymbol("OnHCP65()"));
	cIndex.Kill();
	cWorkspace.Kill();

	TestWorkspaceIndexRestoreSystemRoot(&szKept);
	cFileUtil.RemoveDir(szRoot.Text());
	szRoot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two solutions read together with a host configuration both have: the
// one whose first configuration is GCC's is read in it, and the one whose
// first is a 65's stays in that.  One neither has changes nothing, and
// the chosen configuration comes before it.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexHostConfiguration(void)
{
	CBuildWorkspace	cWorkspace;
	CWorkspaceIndex	cIndex;

	cWorkspace.Init();
	AssertSize(0, cWorkspace.AddSolution(TEST_WORKSPACE_INDEX_TARGET_PC));
	AssertSize(1, cWorkspace.AddSolution(TEST_WORKSPACE_INDEX_TARGET_SFT));
	cIndex.Init(&cWorkspace);
	AssertString("Debug|GCC-x64", cIndex.GetSolutionConfiguration(0));
	AssertString("Debug|SFT65C816", cIndex.GetSolutionConfiguration(1));

	cIndex.SetHostConfiguration("Debug|MSVC-x64");
	AssertString("Debug|MSVC-x64", cIndex.GetSolutionConfiguration(0));
	AssertString("Debug|SFT65C816", cIndex.GetSolutionConfiguration(1));

	cIndex.SetHostConfiguration("Debug|Missing");
	AssertString("Debug|GCC-x64", cIndex.GetSolutionConfiguration(0));
	AssertString("Debug|SFT65C816", cIndex.GetSolutionConfiguration(1));

	cIndex.SetHostConfiguration("Debug|GCC-x64");
	cIndex.SetConfiguration("Debug|MSVC-x64");
	AssertString("Debug|MSVC-x64", cIndex.GetSolutionConfiguration(0));
	AssertString("Debug|MSVC-x64", cIndex.GetSolutionConfiguration(1));

	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A GCC configuration read where Linux's headers aren't (on Windows, no
// WSL distribution has them): the rest is indexed, and in place of each
// <...> include that wasn't found one problem says why.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexNoGCCHeaders(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CArrayChars			aszProblems;
	CChars				szKept;
	CChars				szRoot;
	CFileUtil			cFileUtil;

	TestWorkspaceIndexKeepSystemRoot(&szKept);
	TestWorkspaceIndexMakeLinuxRoot("EmptyRoot", false, &szRoot);
	TestWorkspaceIndexSetSystemRoot(szRoot.Text());

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_TARGET));
	cIndex.Init(&cWorkspace);
	cIndex.SetConfiguration("Debug|GCC-x64");
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	AssertTrue(cIndex.IsMissingGCCDirectories());
	AssertNotNull(cIndex.GetIndex()->FindSymbol("OnLinux()"));
	AssertNull(cIndex.GetIndex()->FindSymbol("SOnlyLinux"));

	aszProblems.Init();
	cIndex.TakeIndexingProblems(&aszProblems);
	AssertSize(1, aszProblems.NumElements());
	if (aszProblems.NumElements() == 1)
	{
		AssertTrue(aszProblems.Get(0)->StartsWith("Debug|GCC-x64 is read with Linux's own headers"));
		AssertTrue(aszProblems.Get(0)->EndsWith("its #include <...> lines are skipped."));
	}
	aszProblems.Kill();

	cIndex.Kill();
	cWorkspace.Kill();

	TestWorkspaceIndexRestoreSystemRoot(&szKept);
	cFileUtil.RemoveDir(szRoot.Text());
	szRoot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the workspace's unit szFile is checked with the compiler's
// warning of a string given to a pointer: one of the options a project
// may have of its own.
//
//////////////////////////////////////////////////////////////////////////
static bool TestWorkspaceIndexWarnsStringToPointer(CWorkspaceIndex* pcIndex, const char* szFile)
{
	CParsedUnit	cUnit;
	CChars		szFileName;
	CChars		szErrors;
	CFileUtil	cFileUtil;
	size		uiProject;
	bool		bWarns;

	szFileName.Init("Input" _FS_ "Runtime" _FS_);
	szFileName.Append(szFile);
	cFileUtil.FullPath(&szFileName);
	szErrors.Init();
	cUnit.Init();
	uiProject = pcIndex->FindProjectOfFile(szFileName.Text());
	bWarns = (uiProject != WORKSPACE_NO_PROJECT) && pcIndex->ParseUnit(uiProject, szFileName.Text(), NULL, &cUnit, &szErrors) && cUnit.mcOptions.mbWarnStringToPointer;
	cUnit.Kill();
	szErrors.Kill();
	szFileName.Kill();
	return bWarns;
}


//////////////////////////////////////////////////////////////////////////
//
// The project a file is an item of, by any path to it: its own, one with
// ".." in it, or in another case (the projects' items are found in any
// case).  None for a file no project has (before, the Solution Explorer,
// the code model and the index each had an answer).
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexProjectOfFile(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CChars				szFile;
	CChars				szOther;
	CFileUtil			cFileUtil;
	size				uiProject;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_RUNTIME));
	cIndex.Init(&cWorkspace);
	szFile.Init("Input" _FS_ "Runtime" _FS_ "Own.cpp");
	cFileUtil.FullPath(&szFile);
	uiProject = cIndex.FindProjectOfFile(szFile.Text());
	AssertTrue(uiProject != WORKSPACE_NO_PROJECT);

	szOther.Init(szFile);
	szOther.Replace(_FS_ "Own.cpp", _FS_ "Libc65" _FS_ ".." _FS_ "Own.cpp");
	AssertSize(uiProject, cIndex.FindProjectOfFile(szOther.Text()));
	szOther.Set(szFile);
	szOther.Replace(_FS_ "Own.cpp", _FS_ "OWN.CPP");
	AssertSize(uiProject, cIndex.FindProjectOfFile(szOther.Text()));
	AssertSize(WORKSPACE_NO_PROJECT, cIndex.FindProjectOfFile("Nowhere.cpp"));

	szOther.Kill();
	szFile.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A solution read with an HCP65 configuration has the system headers its
// build has: those of the project called Libc65 that the configuration's
// rows build, and that project's include directories, with no directory
// handed to the index.  One whose rows build no Libc65 has the directory
// handed, or none.  And a unit is checked with its project's own compile
// options where it has any, not only the program's.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexRuntime(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CArrayChars			aszProblems;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_RUNTIME));
	cIndex.Init(&cWorkspace);
	cIndex.SetConfiguration("Release|HCP65C816");
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	aszProblems.Init();
	cIndex.TakeIndexingProblems(&aszProblems);
	AssertSize(0, aszProblems.NumElements());
	aszProblems.Kill();
	AssertNotNull(cIndex.GetIndex()->FindSymbol("SFromRows"));
	AssertNotNull(cIndex.GetIndex()->FindSymbol("SSharedByRuntime"));
	AssertNotNull(cIndex.GetIndex()->FindSymbol("UsesRows(SFromRows*, SSharedByRuntime*)"));
	AssertTrue(TestWorkspaceIndexHasPlaceIn(cIndex.GetIndex(), "SFromRows", "Program.cpp"));

	AssertFalse(TestWorkspaceIndexWarnsStringToPointer(&cIndex, "Program.cpp"));
	AssertTrue(TestWorkspaceIndexWarnsStringToPointer(&cIndex, "Own.cpp"));
	cIndex.Kill();
	cWorkspace.Kill();

	//Its rows build no Libc65: nothing says where the system headers are.
	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_NO_RUNTIME));
	cIndex.Init(&cWorkspace);
	cIndex.SetConfiguration("Release|HCP65C816");
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	aszProblems.Init();
	cIndex.TakeIndexingProblems(&aszProblems);
	AssertTrue(aszProblems.NumElements() > 0);
	aszProblems.Kill();
	//Libc65's header is indexed as its project's own (no unit included it), but Program.cpp's use isn't a place of it.
	AssertNotNull(cIndex.GetIndex()->FindSymbol("SFromRows"));
	AssertFalse(TestWorkspaceIndexHasPlaceIn(cIndex.GetIndex(), "SFromRows", "Program.cpp"));
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A header the project lists that no unit includes is indexed as a unit
// of its own once the units are: Used.cpp, then Unused.h (Used.h, which
// Used.cpp includes, isn't one).  Unused.h is its own includer, and what
// it includes is still Used.cpp's.  Indexed again, the same.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexUnincluded(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psDefinition;
	CChars				szUnit;
	size				uiIndexed;
	size				uiToIndex;
	size				uiProject;
	int					iRound;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_UNINCLUDED));
	cIndex.Init(&cWorkspace);
	for (iRound = 0; iRound < 2; iRound++)
	{
		cIndex.StartIndexing();
		cIndex.WaitForIndexing();

		cIndex.GetIndexingProgress(&uiIndexed, &uiToIndex);
		AssertSize(2, uiToIndex);
		AssertSize(2, uiIndexed);
		AssertFalse(cIndex.IsIndexing());

		pcIndex = cIndex.GetIndex();
		AssertNotNull(pcIndex->FindSymbol("CUnused"));
		AssertNotNull(pcIndex->FindSymbol("CUnused::Count()"));
		AssertNotNull(pcIndex->FindSymbol("CUnused::mcUsed"));
		AssertTrue(TestWorkspaceIndexHasPlaceIn(pcIndex, "CUsed", "Unused.h"));

		szUnit.Init();
		pcSymbol = pcIndex->FindSymbol("CUnused");
		psDefinition = pcSymbol ? pcSymbol->GetDefinition() : NULL;
		AssertNotNull(psDefinition);
		AssertTrue(psDefinition && cIndex.GetIncluder(pcIndex->GetFileName(psDefinition->uiFile), &uiProject, &szUnit));
		AssertTrue(szUnit.EndsWith("Unused.h"));
		psDefinition = pcIndex->FindSymbol("CUsed")->GetDefinition();
		AssertNotNull(psDefinition);
		AssertTrue(cIndex.GetIncluder(pcIndex->GetFileName(psDefinition->uiFile), &uiProject, &szUnit));
		AssertTrue(szUnit.EndsWith("Used.cpp"));

		//The projects let go of to be read again (the IDE's external changes): the index is as it was, and so is which
		//unit included a header.
		cIndex.Reset();
		szUnit.Clear();
		uiProject = 7;
		AssertTrue(cIndex.GetIncluder(pcIndex->GetFileName(psDefinition->uiFile), &uiProject, &szUnit));
		AssertTrue(szUnit.EndsWith("Used.cpp"));
		AssertSize(0, uiProject);
		szUnit.Kill();
	}
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Which files are indexed: C and C++, whatever the case of the extension.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexSourceFiles(void)
{
	AssertTrue(IsIndexedSourceFile("Main.cpp"));
	AssertTrue(IsIndexedSourceFile("Old.CPP"));
	AssertTrue(IsIndexedSourceFile("a.cc"));
	AssertTrue(IsIndexedSourceFile("a.cxx"));
	AssertTrue(IsIndexedSourceFile("crt.c"));
	AssertFalse(IsIndexedSourceFile("Start.asm"));
	AssertFalse(IsIndexedSourceFile("Shape.h"));
	AssertFalse(IsIndexedSourceFile("Notes.txt"));
}


//////////////////////////////////////////////////////////////////////////
//
// One file whatever the case and separators of its names, and a path
// ending with another so (the Navigate menu's projects' files).
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexSameFile(void)
{
	AssertTrue(IsSameWorkspaceFile("Libraries/BaseLib/Chars.h", "libraries\\baselib\\CHARS.H"));
	AssertFalse(IsSameWorkspaceFile("Libraries/BaseLib/Chars.h", "Libraries/BaseLib/Chars.hpp"));
	AssertFalse(IsSameWorkspaceFile("Chars.h", "Char.h"));
	AssertTrue(EndsWithWorkspaceFile("/Repo/Libraries/BaseLib/Chars.h", "\\baselib\\chars.h"));
	AssertTrue(EndsWithWorkspaceFile("Chars.h", "Chars.h"));
	AssertTrue(EndsWithWorkspaceFile("Chars.h", ""));
	AssertFalse(EndsWithWorkspaceFile("Chars.h", "/Chars.h"));
	AssertFalse(EndsWithWorkspaceFile("/Repo/Libraries/BaseLib/Chars.h", "/Char.h"));
}


//////////////////////////////////////////////////////////////////////////
//
// A workspace of iUnits units in Output/Order, each including Order.h,
// whose names depend on the macro only the first unit defines, and each
// expanding its macro over a class of its own; the first the longest, so
// on threads it is often merged last.
//
//////////////////////////////////////////////////////////////////////////
static void TestWorkspaceIndexMakeOrder(int iUnits, CChars* pszSolution)
{
	CFileUtil	cFileUtil;
	CChars		szFolder;
	CChars		szText;
	CChars		szItems;
	CChars		szFile;
	CTextFile	cFile;
	int			i;
	int			j;

	szFolder.Init("Output" _FS_ "Order");
	cFileUtil.FullPath(&szFolder);
	cFileUtil.RemoveDir(szFolder.Text());
	AssertTrue(cFileUtil.TouchDir(szFolder.Text(), false));

	szItems.Init();
	for (i = 0; i < iUnits; i++)
	{
		szText.Init();
		if (i == 0)
		{
			szText.Append("#define ORDER_FIRST\n");
		}
		szText.Append("#include \"Order.h\"\nstruct SUnit");
		szText.Append(i);
		szText.Append(" { int Size(void) { return 3; } };\nint Use");
		szText.Append(i);
		szText.Append("(void) { SUnit");
		szText.Append(i);
		szText.Append(" s; return ORDER_SIZE(s); }\n");
		for (j = 0; j < ((i == 0) ? 400 : 1); j++)
		{
			szText.Append("int Unit");
			szText.Append(i);
			szText.Append("_");
			szText.Append(j);
			szText.Append("(int k)\n{\n\tint\tn;\n\n\tn = k * ");
			szText.Append(j + 1);
			szText.Append(";\n\tif (n > 10)\n\t{\n\t\tn -= 10;\n\t}\n\treturn n + ");
			szText.Append((i == 0) ? "FirstBody();\n}\n" : "OtherBody();\n}\n");
		}
		szFile.Init(szFolder);
		szFile.Append(_FS_ "Unit");
		szFile.Append(i);
		szFile.Append(".cpp");
		cFile.Init(szText.Text());
		AssertTrue(cFile.Write(szFile.Text()));
		cFile.Kill();
		szFile.Kill();
		szText.Kill();
		szItems.Append("    <ClCompile Include=\"Unit");
		szItems.Append(i);
		szItems.Append(".cpp\" />\n");
	}

	szFile.Init(szFolder);
	szFile.Append(_FS_ "Order.h");
	cFile.Init("\
#ifndef ORDER_H\n\
#define ORDER_H\n\
#define ORDER_SIZE(s) (s).Size()\n\
#ifdef ORDER_FIRST\n\
inline int FirstBody(void) { return 1; }\n\
#else\n\
inline int OtherBody(void) { return 2; }\n\
#endif\n\
#endif\n");
	AssertTrue(cFile.Write(szFile.Text()));
	cFile.Kill();
	szFile.Kill();

	szFile.Init(szFolder);
	szFile.Append(_FS_ "Order.vcxproj");
	szText.Init("\
<?xml version=\"1.0\" encoding=\"utf-8\"?>\n\
<Project DefaultTargets=\"Build\" ToolsVersion=\"16.0\" xmlns=\"http://schemas.microsoft.com/developer/msbuild/2003\">\n\
  <ItemGroup Label=\"ProjectConfigurations\">\n\
    <ProjectConfiguration Include=\"Debug|x64\">\n\
      <Configuration>Debug</Configuration>\n\
      <Platform>x64</Platform>\n\
    </ProjectConfiguration>\n\
  </ItemGroup>\n\
  <PropertyGroup Label=\"Globals\">\n\
    <ProjectGuid>{4B7D2E19-6C3A-4E58-9F21-A83C5D07E6B4}</ProjectGuid>\n\
    <RootNamespace>Order</RootNamespace>\n\
  </PropertyGroup>\n\
  <Import Project=\"$(VCTargetsPath)\\Microsoft.Cpp.Default.props\" />\n\
  <PropertyGroup Condition=\"'$(Configuration)|$(Platform)'=='Debug|x64'\" Label=\"Configuration\">\n\
    <ConfigurationType>StaticLibrary</ConfigurationType>\n\
    <PlatformToolset>v142</PlatformToolset>\n\
  </PropertyGroup>\n\
  <Import Project=\"$(VCTargetsPath)\\Microsoft.Cpp.props\" />\n\
  <ItemGroup>\n");
	szText.Append(szItems);
	szText.Append("\
  </ItemGroup>\n\
  <ItemGroup>\n\
    <ClInclude Include=\"Order.h\" />\n\
  </ItemGroup>\n\
  <Import Project=\"$(VCTargetsPath)\\Microsoft.Cpp.targets\" />\n\
</Project>\n");
	cFile.Init(szText.Text());
	AssertTrue(cFile.Write(szFile.Text()));
	cFile.Kill();
	szText.Kill();
	szFile.Kill();

	pszSolution->Init(szFolder);
	pszSolution->Append(_FS_ "Order.sln");
	cFile.Init("\
Microsoft Visual Studio Solution File, Format Version 12.00\n\
# Visual Studio Version 16\n\
VisualStudioVersion = 16.0.31402.337\n\
MinimumVisualStudioVersion = 10.0.40219.1\n\
Project(\"{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}\") = \"Order\", \"Order.vcxproj\", \"{4B7D2E19-6C3A-4E58-9F21-A83C5D07E6B4}\"\n\
EndProject\n\
Global\n\
	GlobalSection(SolutionConfigurationPlatforms) = preSolution\n\
		Debug|x64 = Debug|x64\n\
	EndGlobalSection\n\
	GlobalSection(ProjectConfigurationPlatforms) = postSolution\n\
		{4B7D2E19-6C3A-4E58-9F21-A83C5D07E6B4}.Debug|x64.ActiveCfg = Debug|x64\n\
		{4B7D2E19-6C3A-4E58-9F21-A83C5D07E6B4}.Debug|x64.Build.0 = Debug|x64\n\
	EndGlobalSection\n\
EndGlobal\n");
	AssertTrue(cFile.Write(pszSolution->Text()));
	cFile.Kill();
	szItems.Kill();
	szFolder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace indexed on iThreads threads, its symbols and places
// (CCPPIndex::Print) and its bodies in their order in pszDest.
//
//////////////////////////////////////////////////////////////////////////
static void TestWorkspaceIndexPrintOrder(const char* szSolution, int iThreads, CChars* pszDest)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CCPPIndex*			pcIndex;
	SCPPIndexBody*		psBody;
	SCPPIndexLocation*	psDefinition;
	CChars				szUnit;
	size				uiProject;
	size				i;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(szSolution));
	cIndex.Init(&cWorkspace);
	cIndex.SetThreads(iThreads);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();

	pcIndex = cIndex.GetIndex();
	pszDest->Init();
	pcIndex->Print(pszDest);
	for (i = 0; i < pcIndex->GetBodies()->NumBodies(); i++)
	{
		psBody = pcIndex->GetBodies()->GetBody(i);
		pszDest->Append(psBody->szName);
		pszDest->Append(' ');
		pszDest->Append(psBody->iLine);
		pszDest->AppendNewLine();
	}

	//Order.h is the first unit's: its definitions, not the others' (theirs call OtherBody all the same).
	AssertNotNull(pcIndex->FindSymbol("FirstBody()"));
	AssertNotNull(pcIndex->FindSymbol("OtherBody()"));
	AssertNull(pcIndex->FindSymbol("OtherBody()")->GetDefinition());

	//Each unit's expansion of ORDER_SIZE keeps what its body names in Order.h, though the first unit gave the header.
	AssertTrue(TestWorkspaceIndexHasPlaceIn(pcIndex, "SUnit0::Size()", "Order.h"));
	AssertTrue(TestWorkspaceIndexHasPlaceIn(pcIndex, "SUnit9::Size()", "Order.h"));
	AssertTrue(TestWorkspaceIndexHasPlaceIn(pcIndex, "SUnit15::Size()", "Order.h"));
	szUnit.Init();
	psDefinition = pcIndex->FindSymbol("FirstBody()")->GetDefinition();
	AssertNotNull(psDefinition);
	AssertTrue(cIndex.GetIncluder(pcIndex->GetFileName(psDefinition->uiFile), &uiProject, &szUnit));
	AssertTrue(szUnit.EndsWith("Unit0.cpp"));
	szUnit.Kill();

	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The index is the same on eight threads, run after run, as on one: units
// are merged in their order and a header is the first unit's that
// included it, whichever thread finished first.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexSameEachRun(void)
{
	CChars	szSolution;
	CChars	szOne;
	CChars	szThreads;
	int		i;

	TestWorkspaceIndexMakeOrder(16, &szSolution);
	TestWorkspaceIndexPrintOrder(szSolution.Text(), 1, &szOne);
	for (i = 0; i < 4; i++)
	{
		TestWorkspaceIndexPrintOrder(szSolution.Text(), 8, &szThreads);
		AssertString(szOne.Text(), szThreads.Text());
		szThreads.Kill();
	}
	szOne.Kill();
	szSolution.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// GCC's headers' folders are of its newest version, by its numbers, named
// as its folder is (before, 4.9.2's were looked for in 4).
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexGCCVersions(void)
{
	AssertTrue(CompareGCCVersions("13", "9") > 0);
	AssertTrue(CompareGCCVersions("4.10", "4.9.2") > 0);
	AssertTrue(CompareGCCVersions("4.9.2", "4.9") > 0);
	AssertTrue(CompareGCCVersions("4.9", "4.9.2") < 0);
	AssertInt(0, CompareGCCVersions("13", "13"));

	static const char*	aszFolders[] = { "usr/include/c++/4.9.2", "usr/include/x86_64-linux-gnu/c++/4.9.2", "usr/lib/gcc/x86_64-linux-gnu/4.9.2/include", "usr/lib/gcc/x86_64-linux-gnu/4.4" };
	CFileUtil			cFileUtil;
	CArrayChars			aszFound;
	CChars				szRoot;
	CChars				szFolder;
	CChars				szKept;
	size				i;

	szRoot.Init("Output" _FS_ "GCCRoot");
	cFileUtil.FullPath(&szRoot);
	cFileUtil.RemoveDir(szRoot.Text());
	for (i = 0; i < sizeof(aszFolders) / sizeof(char*); i++)
	{
		szFolder.Init(szRoot);
		szFolder.Append('/');
		szFolder.Append(aszFolders[i]);
		AssertTrue(cFileUtil.TouchDir(szFolder.Text(), false));
		szFolder.Kill();
	}
	TestWorkspaceIndexKeepSystemRoot(&szKept);
	TestWorkspaceIndexSetSystemRoot(szRoot.Text());
	aszFound.Init();
	AssertTrue(FindGCCHeaderDirectories(&aszFound));
	AssertTrue(aszFound.NumElements() >= 3);
	if (aszFound.NumElements() >= 3)
	{
		AssertTrue(strstr(aszFound.GetText(0), "usr/include/c++/4.9.2") != NULL);
		AssertTrue(strstr(aszFound.GetText(2), "x86_64-linux-gnu/4.9.2/include") != NULL);
	}
	aszFound.Kill();
	TestWorkspaceIndexRestoreSystemRoot(&szKept);
	cFileUtil.RemoveDir(szRoot.Text());
	szRoot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// BaseLib's ThreadRole.h marks, in a header two units include and in each
// unit, through the workspace's include folders: the header's are kept
// once (its first unit gathers them), and each is of the symbol it marks,
// but for one in a function's body, which marks nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexThreadMarks(void)
{
	CBuildWorkspace			cWorkspace;
	CWorkspaceIndex			cIndex;
	CCPPIndex*				pcIndex;
	SCPPIndexThreadMark*	psMark;
	CArrayChars				aszProblems;
	CArrayChars				aszMarks;
	CChars					szMark;
	CChars					szFile;
	CFileUtil				cFileUtil;
	size					i;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_THREAD_MARKS));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();

	aszProblems.Init();
	cIndex.TakeIndexingProblems(&aszProblems);
	AssertSize(0, aszProblems.NumElements());
	aszProblems.Kill();

	pcIndex = cIndex.GetIndex();
	aszMarks.Init();
	for (i = 0; i < pcIndex->NumThreadMarks(); i++)
	{
		psMark = pcIndex->GetThreadMark(i);
		szFile.Init();
		cFileUtil.GetFileName(&szFile, pcIndex->GetFileName(psMark->uiFile));
		szMark.Init(GetCPPThreadMarkName((ECPPThreadMark)psMark->uiKind));
		szMark.Append('(');
		szMark.Append(psMark->szThread);
		szMark.Append(") ");
		szMark.Append(szFile);
		szMark.Append(':');
		szMark.Append(psMark->iLine + 1);
		szMark.Append(' ');
		szMark.Append(psMark->bInBody ? "(in a body)" : (psMark->iSymbol >= 0) ? pcIndex->GetSymbol((size)psMark->iSymbol)->mszKey.Text() : "(none)");
		aszMarks.Add(szMark.Text());
		szMark.Kill();
		szFile.Kill();
	}
	aszMarks.QuickSort();
	AssertSize(4, aszMarks.NumElements());
	if (aszMarks.NumElements() == 4)
	{
		AssertString("THREAD_ON(Edits) B.cpp:4 UseModel(CModel*)", aszMarks.GetText(0));
		AssertString("THREAD_ON(Window) A.cpp:6 (in a body)", aszMarks.GetText(1));
		AssertString("THREAD_ROLE(Edits) Model.h:18 CModel::msEdits", aszMarks.GetText(2));
		AssertString("THREAD_WAITS(Edits) Model.h:21 CModel::WaitForEdits()", aszMarks.GetText(3));
	}
	aszMarks.Kill();

	cIndex.Kill();
	cWorkspace.Kill();
}


//A workspace index whose test holds the index's mutex, as a merge or an analysis does.
class CTestHeldIndex : public CWorkspaceIndex
{
public:
	void	LockIndex(void) { mcIndexMutex.Lock(); }
	void	UnlockIndex(void) { mcIndexMutex.Unlock(); }
};


//What the progress asked from another thread answered.
struct STestHeldIndexProgress
{
	CTestHeldIndex*	pcIndex;
	size			uiIndexed;
	size			uiToIndex;
	bool			bIndexing;
	size			uiProblemUnits;
	int64			iMilliseconds;
	int32			iAnswered;		//1 once all were answered (AtomicStore).
};


static void TestWorkspaceIndexAskProgress(void* pvData)
{
	STestHeldIndexProgress*	psProgress;
	CArrayChars				aszProblems;

	psProgress = (STestHeldIndexProgress*)pvData;
	psProgress->pcIndex->GetIndexingProgress(&psProgress->uiIndexed, &psProgress->uiToIndex);
	psProgress->bIndexing = psProgress->pcIndex->IsIndexing();
	psProgress->uiProblemUnits = psProgress->pcIndex->NumIndexingProblemUnits();
	psProgress->iMilliseconds = psProgress->pcIndex->GetIndexingMilliseconds();
	aszProblems.Init();
	psProgress->pcIndex->TakeIndexingProblems(&aszProblems);
	aszProblems.Kill();
	AtomicStore(&psProgress->iAnswered, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The indexing's progress, problems and time are answered while another
// thread holds the index's mutex: the IDE's UI thread asks them on every
// tick, and an analysis holds the index for half a minute.  Asked of a
// thread that waited, the answers would come only once the mutex was let
// go, after the 10 s given.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexProgressWhileHeld(void)
{
	CBuildWorkspace			cWorkspace;
	CTestHeldIndex			cIndex;
	STestHeldIndexProgress	sProgress;
	CNativeThread			cThread;
	int64					iStart;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_THREAD_MARKS));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();

	memset(&sProgress, 0, sizeof(sProgress));
	sProgress.pcIndex = &cIndex;
	sProgress.bIndexing = true;
	sProgress.iMilliseconds = -1;

	cIndex.LockIndex();
	cThread.Init();
	AssertTrue(cThread.Start(&TestWorkspaceIndexAskProgress, &sProgress));
	iStart = GetDebugTickCount();
	while ((AtomicLoad(&sProgress.iAnswered) == 0) && (GetDebugTickCount() - iStart < 10000))
	{
		ThreadSleep(1);
	}
	AssertInt(1, AtomicLoad(&sProgress.iAnswered));
	cIndex.UnlockIndex();
	cThread.Join();
	cThread.Kill();

	AssertSize(2, sProgress.uiToIndex);
	AssertSize(2, sProgress.uiIndexed);
	AssertFalse(sProgress.bIndexing);
	AssertSize(0, sProgress.uiProblemUnits);
	AssertTrue(sProgress.iMilliseconds >= 0);

	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A name a file declares with a typedef is never a need: Mine.cpp's
// typedef CGrid<int> CPairs and Pairs.h's class CPairs have the same key,
// so the index makes them one symbol, of the kind of whichever unit it
// read first.  The typedef's place is marked CPPIF_TYPEDEF, and Mine.cpp
// needs Grid.h, not Pairs.h, whichever that was.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexTypedefNeeds(void)
{
	CBuildWorkspace			cWorkspace;
	CWorkspaceIndex			cIndex;
	CCPPIndex*				pcIndex;
	CCPPIndexSymbol*		pcSymbol;
	SCPPIndexLocation*		psLocation;
	CArrayWorkspaceNeeds	asNeeds;
	SWorkspaceNeed*			psNeed;
	size					i;
	bool					bTypedef;
	bool					bGrid;
	bool					bPairs;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_TYPEDEFS));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();

	pcIndex = cIndex.GetIndex();
	pcSymbol = pcIndex->FindSymbol("CPairs");
	AssertNotNull(pcSymbol);
	bTypedef = false;
	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		if (TestWorkspaceIndexEndsWith(pcIndex->GetFileName(psLocation->uiFile), "Mine.cpp") && (psLocation->uiFlags & CPPIF_TYPEDEF))
		{
			bTypedef = true;
		}
		if (TestWorkspaceIndexEndsWith(pcIndex->GetFileName(psLocation->uiFile), "Pairs.h"))
		{
			AssertFalse(psLocation->uiFlags & CPPIF_TYPEDEF);
		}
	}
	AssertTrue(bTypedef);

	asNeeds.Init();
	cIndex.FindNeeds(NULL, NULL, &asNeeds);
	bGrid = false;
	bPairs = false;
	for (i = 0; i < asNeeds.NumElements(); i++)
	{
		psNeed = asNeeds.Get(i);
		if (psNeed->szUser.EndsWith("Mine.cpp"))
		{
			bGrid |= psNeed->szDeclared.EndsWith("Grid.h");
			bPairs |= psNeed->szDeclared.EndsWith("Pairs.h");
		}
	}
	AssertTrue(bGrid);
	AssertFalse(bPairs);
	KillWorkspaceNeeds(&asNeeds);

	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A unit parsed with a unit workspace (CWorkspaceIndex::TakeUnitWorkspace,
// as an index thread parses) is the unit parsed without one, and the
// workspace given back is the one taken next, with the memory the unit's
// tree had kept for the next unit's.  None is kept once the indexing
// has ended, nor after KillUnitWorkspaces.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexUnitWorkspaces(void)
{
	CBuildWorkspace			cWorkspace;
	CWorkspaceIndex			cIndex;
	CParsedUnit				cUnit;
	CParsedUnit				cPlain;
	CChars					szUnit;
	CChars					szErrors;
	CFileUtil				cFileUtil;
	size					uiProject;
	CCPP65UnitWorkspace*	pcUnitWorkspace;
	CCPP65UnitWorkspace*	pcAgain;
	size					uiSyntaxes;
	size					uiTokens;
	int						iRound;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_TYPEDEFS));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	AssertSize(0, cIndex.NumUnitWorkspaces());

	szUnit.Init("Input" _FS_ "Typedefs" _FS_ "PairsUse.cpp");
	cFileUtil.FullPath(&szUnit);
	uiProject = cIndex.FindProjectOfFile(szUnit.Text());
	AssertTrue(uiProject != WORKSPACE_NO_PROJECT);

	szErrors.Init();
	cPlain.Init();
	AssertTrue(cIndex.ParseUnit(uiProject, szUnit.Text(), NULL, &cPlain, &szErrors));
	uiSyntaxes = cPlain.mcTree.GetMemory()->NumSyntaxes();
	uiTokens = cPlain.mcTokeniser.NumTokens();
	AssertTrue(uiSyntaxes > 0);
	cPlain.Kill();

	pcUnitWorkspace = cIndex.TakeUnitWorkspace();
	for (iRound = 0; iRound < 3; iRound++)
	{
		szErrors.Clear();
		cUnit.Init(pcUnitWorkspace);
		AssertTrue(cIndex.ParseUnit(uiProject, szUnit.Text(), NULL, &cUnit, &szErrors));
		AssertSize(uiSyntaxes, cUnit.mcTree.GetMemory()->NumSyntaxes());
		AssertSize(uiTokens, cUnit.mcTokeniser.NumTokens());
		AssertSize(0, cUnit.mcTree.NumErrors());
		cUnit.Kill();

		cIndex.GiveBackUnitWorkspace(pcUnitWorkspace);
		AssertSize(1, cIndex.NumUnitWorkspaces());
		pcAgain = cIndex.TakeUnitWorkspace();
		AssertPointer(pcUnitWorkspace, pcAgain);
		AssertTrue(pcAgain->GetKeptMemory() > 0);
		AssertSize(0, cIndex.NumUnitWorkspaces());
	}
	cIndex.GiveBackUnitWorkspace(pcUnitWorkspace);
	cIndex.KillUnitWorkspaces();
	AssertSize(0, cIndex.NumUnitWorkspaces());

	szErrors.Kill();
	szUnit.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A unit parsed with texts of their own for several of its headers
// (CWorkspaceIndex::ParseUnit's paszHeaderFiles): each is preprocessed
// from its text where the unit includes it, in that parse alone.  With
// one header's text only, the other is read as it is on disk, which is
// how Optimise #includes' trial of a change to several headers failed.  A
// file in the list that isn't a header of the project is passed over.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexHeaderTexts(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CParsedUnit			cUnit;
	CChars				szUnit;
	CChars				szPairs;
	CChars				szGrid;
	CChars				szErrors;
	CArrayChars			aszFiles;
	CArrayChars			aszTexts;
	CFileUtil			cFileUtil;
	size				uiProject;
	const char*			szContents;

	szContents = "#include \"Pairs.h\"\n#include \"Grid.h\"\n#ifndef PAIRS_NEW\n#error no pairs\n#endif\n#ifndef GRID_NEW\n#error no grid\n#endif\nint Both(void) { return PAIRS_NEW + GRID_NEW; }\n";

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_TYPEDEFS));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();

	szUnit.Init("Input" _FS_ "Typedefs" _FS_ "PairsUse.cpp");
	cFileUtil.FullPath(&szUnit);
	szPairs.Init("Input" _FS_ "Typedefs" _FS_ "Pairs.h");
	cFileUtil.FullPath(&szPairs);
	szGrid.Init("Input" _FS_ "Typedefs" _FS_ "Grid.h");
	cFileUtil.FullPath(&szGrid);
	uiProject = cIndex.FindProjectOfFile(szUnit.Text());
	AssertTrue(uiProject != WORKSPACE_NO_PROJECT);

	//One header's text: the other is the file's, which has no GRID_NEW.
	szErrors.Init();
	cUnit.Init();
	AssertTrue(cIndex.ParseUnit(uiProject, szUnit.Text(), szContents, &cUnit, &szErrors, szPairs.Text(), "#define PAIRS_NEW 1\n"));
	AssertFalse(szErrors.Contains("no pairs"));
	AssertTrue(szErrors.Contains("no grid"));
	AssertSize(1, cUnit.masHeaderTexts.NumElements());
	cUnit.Kill();
	szErrors.Kill();

	//Both, one as the header and one in the list, with a file that is no header of the project in the list too.
	aszFiles.Init();
	aszTexts.Init();
	aszFiles.Add("NoSuchHeader.h");
	aszTexts.Add("#error never read\n");
	aszFiles.Add(szGrid.Text());
	aszTexts.Add("#define GRID_NEW 2\n");
	szErrors.Init();
	cUnit.Init();
	AssertTrue(cIndex.ParseUnit(uiProject, szUnit.Text(), szContents, &cUnit, &szErrors, szPairs.Text(), "#define PAIRS_NEW 1\n", &aszFiles, &aszTexts));
	AssertString("", szErrors.Text());
	AssertSize(2, cUnit.masHeaderTexts.NumElements());
	AssertSize(0, cUnit.mcTree.NumErrors());
	cUnit.Kill();
	szErrors.Kill();

	//Both in the list, and the same unit parsed again in the same CParsedUnit: the texts of the parse before are gone.
	aszFiles.Add(szPairs.Text());
	aszTexts.Add("#define PAIRS_NEW 1\n");
	szErrors.Init();
	cUnit.Init();
	AssertTrue(cIndex.ParseUnit(uiProject, szUnit.Text(), szContents, &cUnit, &szErrors, NULL, NULL, &aszFiles, &aszTexts));
	AssertString("", szErrors.Text());
	AssertSize(2, cUnit.masHeaderTexts.NumElements());
	cUnit.Kill();
	szErrors.Kill();

	//And none: the files as they are.
	szErrors.Init();
	cUnit.Init();
	AssertTrue(cIndex.ParseUnit(uiProject, szUnit.Text(), szContents, &cUnit, &szErrors));
	AssertTrue(szErrors.Contains("no pairs"));
	AssertTrue(szErrors.Contains("no grid"));
	AssertSize(0, cUnit.masHeaderTexts.NumElements());
	cUnit.Kill();
	szErrors.Kill();

	aszTexts.Kill();
	aszFiles.Kill();
	szGrid.Kill();
	szPairs.Kill();
	szUnit.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The index of Forget.sln (two projects that include Shared.h, the first
// with a header no unit includes) on iThreads threads, printed, with each
// project's headers forgotten once its jobs are done or kept.  Indexed
// twice: the second time the forgotten headers are read again.
//
//////////////////////////////////////////////////////////////////////////
static void TestWorkspaceIndexPrintForget(int iThreads, bool bForget, CChars* pszDest)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CCPPIndex*			pcIndex;
	CChars				szSecond;
	size				uiIndexed;
	size				uiToIndex;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_FORGET));
	AssertSize(2, cWorkspace.NumProjects());
	cIndex.Init(&cWorkspace);
	cIndex.SetThreads(iThreads);
	cIndex.SetForgetFinishedProjects(bForget);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();

	//Three units and Lonely.h, which none included.
	cIndex.GetIndexingProgress(&uiIndexed, &uiToIndex);
	AssertSize(4, uiToIndex);
	AssertSize(4, uiIndexed);
	if (bForget)
	{
		AssertSize(0, cIndex.NumCachedHeaders());
	}
	else
	{
		AssertTrue(cIndex.NumCachedHeaders() > 0);
	}

	pcIndex = cIndex.GetIndex();
	AssertNotNull(pcIndex->FindSymbol("FirstA(SShared*)"));
	AssertNotNull(pcIndex->FindSymbol("FirstB(SShared*)"));
	AssertNotNull(pcIndex->FindSymbol("SecondA(SShared*)"));
	AssertNotNull(pcIndex->FindSymbol("Lonely(SShared*)"));
	AssertNotNull(pcIndex->FindSymbol("SInner::miValue"));
	pszDest->Init();
	pcIndex->Print(pszDest);

	cIndex.StartIndexing();
	cIndex.WaitForIndexing();
	szSecond.Init();
	cIndex.GetIndex()->Print(&szSecond);
	AssertString(pszDest->Text(), szSecond.Text());
	szSecond.Kill();

	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A project's headers forgotten as soon as its jobs are done (hcp65index's
// way, SetForgetFinishedProjects) leave the index as it is with every
// header kept to the end, on one thread or eight, and no header kept.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexForgetFinishedProjects(void)
{
	CChars	szKept;
	CChars	szForgotten;

	TestWorkspaceIndexPrintForget(1, false, &szKept);
	TestWorkspaceIndexPrintForget(1, true, &szForgotten);
	AssertString(szKept.Text(), szForgotten.Text());
	szForgotten.Kill();
	TestWorkspaceIndexPrintForget(8, true, &szForgotten);
	AssertString(szKept.Text(), szForgotten.Text());
	szForgotten.Kill();
	szKept.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The threads that fit in the memory available: 2 GB for the indexing
// and 0.5 GB a thread, at least one and at most twelve, twelve if the
// memory isn't known.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexThreadsForMemory(void)
{
	uint64	uiGB;

	uiGB = (uint64)1024 * 1024 * 1024;
	AssertInt(12, CWorkspaceIndex::ThreadsForMemory(0));
	AssertInt(1, CWorkspaceIndex::ThreadsForMemory(uiGB));
	AssertInt(1, CWorkspaceIndex::ThreadsForMemory(2 * uiGB));
	AssertInt(1, CWorkspaceIndex::ThreadsForMemory(5 * uiGB / 2));
	AssertInt(2, CWorkspaceIndex::ThreadsForMemory(3 * uiGB));
	AssertInt(4, CWorkspaceIndex::ThreadsForMemory(4 * uiGB + uiGB / 3));
	AssertInt(5, CWorkspaceIndex::ThreadsForMemory(9 * uiGB / 2));
	AssertInt(11, CWorkspaceIndex::ThreadsForMemory(15 * uiGB / 2));
	AssertInt(12, CWorkspaceIndex::ThreadsForMemory(8 * uiGB));
	AssertInt(12, CWorkspaceIndex::ThreadsForMemory(128 * uiGB));
}


//////////////////////////////////////////////////////////////////////////
//
// A header given a text while the workspace is still being indexed waits
// for it: the units being parsed read the header's old text.  The next unit
// parsed has the new one.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexSetHeaderTextWaits(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CParsedUnit			cUnit;
	CChars				szUnit;
	CChars				szPairs;
	CChars				szErrors;
	CFileUtil			cFileUtil;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(TEST_WORKSPACE_INDEX_TYPEDEFS));
	cIndex.Init(&cWorkspace);
	szUnit.Init("Input" _FS_ "Typedefs" _FS_ "PairsUse.cpp");
	cFileUtil.FullPath(&szUnit);
	szPairs.Init("Input" _FS_ "Typedefs" _FS_ "Pairs.h");
	cFileUtil.FullPath(&szPairs);

	cIndex.StartIndexing();
	cIndex.SetHeaderText(szPairs.Text(), "#define PAIRS_NEW 1\n");
	AssertFalse(cIndex.IsIndexing());

	szErrors.Init();
	cUnit.Init();
	AssertTrue(cIndex.ParseUnit(cIndex.FindProjectOfFile(szUnit.Text()), szUnit.Text(), "#include \"Pairs.h\"\n#ifndef PAIRS_NEW\n#error no pairs\n#endif\n", &cUnit, &szErrors));
	AssertString("", szErrors.Text());
	cUnit.Kill();
	szErrors.Kill();

	szPairs.Kill();
	szUnit.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A unit that was never parsed has no tree to check, and only the
// preprocessor's messages for problems.
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndexUnparsedUnit(void)
{
	CParsedUnit			cUnit;
	CCPPSemanticPass	cPass;
	CArrayUnitProblems	asProblems;

	cUnit.Init();
	cPass.Init();
	AssertFalse(cUnit.Check(&cPass, false));
	cPass.Kill();

	asProblems.Init();
	cUnit.FindProblems("C:\\Unit.cpp (3, 1): No such file\n", "C:\\Unit.cpp", true, &asProblems);
	AssertSize(1, asProblems.NumElements());
	KillRecords(&asProblems);
	cUnit.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIndex(void)
{
	BeginTests();

	TestWorkspaceIndexSourceFiles();
	TestWorkspaceIndexSameFile();
	TestWorkspaceIndexSameEachRun();
	TestWorkspaceIndexSample();
	TestWorkspaceIndexUnincluded();
	TestWorkspaceIndexForgetFinishedProjects();
	TestWorkspaceIndexThreadsForMemory();
	TestWorkspaceIndexUnparsedUnit();
	TestWorkspaceIndexThreadMarks();
	TestWorkspaceIndexProgressWhileHeld();
	TestWorkspaceIndexConfiguration();
	TestWorkspaceIndexTarget();
	TestWorkspaceIndexHostConfiguration();
	TestWorkspaceIndexNoGCCHeaders();
	TestWorkspaceIndexRuntime();
	TestWorkspaceIndexProjectOfFile();
	TestWorkspaceIndexGCCVersions();
	TestWorkspaceIndexTypedefNeeds();
	TestWorkspaceIndexHeaderTexts();
	TestWorkspaceIndexSetHeaderTextWaits();
	TestWorkspaceIndexUnitWorkspaces();

	TestStatistics();
}

