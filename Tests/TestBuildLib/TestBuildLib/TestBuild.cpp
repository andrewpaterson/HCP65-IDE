#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/Timer.h"
#include "ThreadLib/ProcessFork.h"
#include "CppCompiler65Lib/CPP65ListingIndex.h"
#include "BuildLib/SolutionBuild.h"
#include "BuildLib/BuildWorkspace.h"
#include "BuildLib/BuildUpToDate.h"
#include "BuildLib/HCP65Build.h"
#include "TestLib/Assert.h"


#define TEST_BUILD_LIBC65	".." _FS_ ".." _FS_ ".." _FS_ ".." _FS_ "HCP65" _FS_ "Libraries" _FS_ "Libc65"


//////////////////////////////////////////////////////////////////////////
//
// Builds all of a project (a solution of its own) in a configuration, its
// output in Output\<szRoot>, polling until it has finished.  The lines it
// wrote are added to paszLines.
//
//////////////////////////////////////////////////////////////////////////
EBuildState TestBuildProject(CSolutionBuild* pcBuild, CVcxSolution* pcSolution, CBuildConfiguration* pcConfiguration, const char* szRoot, CArrayChars* paszLines)
{
	CChars	szDirectory;
	int		i;

	szDirectory.Init("Output" _FS_);
	szDirectory.Append(szRoot);
	pcBuild->SetRebuild(true);  //Whatever an earlier run left: TestBuildGCCUpToDate is where that is looked at.
	pcBuild->Start(pcSolution, pcConfiguration, szDirectory.Text(), TEST_BUILD_LIBC65, paszLines);
	szDirectory.Kill();
	for (i = 0; (i < 60000) && pcBuild->Poll(paszLines); i++)
	{
		ThreadSleep(10);
	}
	return pcBuild->GetState();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a line of paszLines contains szText.
//
//////////////////////////////////////////////////////////////////////////
bool TestBuildHasLine(CArrayChars* paszLines, const char* szText)
{
	size	i;

	for (i = 0; i < paszLines->NumElements(); i++)
	{
		if (strstr(paszLines->GetText(i), szText))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool TestBuildEndsWith(const char* szText, const char* szEnd)
{
	size	uiLength;
	size	uiEnd;

	uiLength = strlen(szText);
	uiEnd = strlen(szEnd);
	return (uiLength >= uiEnd) && (strcmp(szText + uiLength - uiEnd, szEnd) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Tiny compiled for the W65C816 with its include directory and define:
// its listing is in Listing\HCP65C816\Debug, indexed by Maths.cpp's lines.
// Broken doesn't compile.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildHCP65(void)
{
	CVcxSolution				cSolution;
	CBuildConfiguration			cConfiguration;
	CSolutionBuild				cBuild;
	CArrayChars					aszLines;
	CFileUtil					cFileUtil;
	CChars						szListing;
	CChars						szSource;
	CCPP65ListingIndex			cIndex;
	CArrayCPP65ListingPlaces	asPlaces;

	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Input" _FS_ "Tiny" _FS_ "Tiny.vcxproj"));
	cConfiguration.Init("Debug|HCP65C816", BT_W65C816, "Debug|Win32");
	cBuild.Init();
	aszLines.Init();
	AssertInt(BS_NotStarted, cBuild.GetState());
	AssertInt(BS_Succeeded, TestBuildProject(&cBuild, &cSolution, &cConfiguration, "HCP65", &aszLines));
	AssertTrue(TestBuildHasLine(&aszLines, "Tiny: Debug|Win32"));
	AssertString("Debug|HCP65C816 build succeeded.", aszLines.GetText(aszLines.NumElements() - 1));
	AssertString("Debug|HCP65C816 build succeeded.", cBuild.GetProgress());
	AssertFalse(cBuild.IsRunning());

	szListing.Init();
	cBuild.GetBuild()->GetListingDirectory(&szListing);
	AssertString("Output" _FS_ "HCP65" _FS_ "Listing" _FS_ "HCP65C816" _FS_ "Debug", szListing.Text());
	cFileUtil.AppendToPath(&szListing, "Tiny" _FS_ "Maths.lst");
	cIndex.Init();
	AssertTrue(cIndex.ReadListing(szListing.Text()));
	szSource.Init("Input" _FS_ "Tiny" _FS_ "Maths.cpp");
	cFileUtil.FullPath(&szSource);
	asPlaces.Init();
	cIndex.GetPlaces(szSource.Text(), 5, &asPlaces);
	AssertSize(1, asPlaces.NumElements());
	asPlaces.Kill();
	szSource.Kill();
	cIndex.Kill();
	szListing.Kill();
	cSolution.Kill();

	aszLines.ReInit();
	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Input" _FS_ "Broken" _FS_ "Broken.vcxproj"));
	AssertInt(BS_Failed, TestBuildProject(&cBuild, &cSolution, &cConfiguration, "HCP65Broken", &aszLines));
	AssertTrue(TestBuildHasLine(&aszLines, "Broken.cpp"));
	AssertString("Debug|HCP65C816 build failed.", aszLines.GetText(aszLines.NumElements() - 1));
	cSolution.Kill();

	aszLines.Kill();
	cBuild.Kill();
	cConfiguration.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Writes Output\MachineDefine\Machine.vcxproj, a library of one unit that
// compiles only if szDefine is defined, and no other machine's is.
//
//////////////////////////////////////////////////////////////////////////
static void TestBuildWriteMachineProject(const char* szDefine, const char* szOther)
{
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		szText;

	cFileUtil.TouchDir("Output" _FS_ "MachineDefine");
	cFile.Init("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
		"<Project DefaultTargets=\"Build\" ToolsVersion=\"16.0\" xmlns=\"http://schemas.microsoft.com/developer/msbuild/2003\">\n"
		"  <ItemGroup Label=\"ProjectConfigurations\">\n"
		"    <ProjectConfiguration Include=\"Debug|Win32\">\n"
		"      <Configuration>Debug</Configuration>\n"
		"      <Platform>Win32</Platform>\n"
		"    </ProjectConfiguration>\n"
		"  </ItemGroup>\n"
		"  <PropertyGroup Condition=\"'$(Configuration)|$(Platform)'=='Debug|Win32'\" Label=\"Configuration\">\n"
		"    <ConfigurationType>StaticLibrary</ConfigurationType>\n"
		"  </PropertyGroup>\n"
		"  <ItemGroup>\n"
		"    <ClCompile Include=\"Machine.cpp\" />\n"
		"  </ItemGroup>\n"
		"</Project>\n");
	AssertTrue(cFile.Write("Output" _FS_ "MachineDefine" _FS_ "Machine.vcxproj"));
	cFile.Kill();
	szText.Init("#ifndef ");
	szText.Append(szDefine);
	szText.Append("\n#error \"Not built for its machine.\"\n#endif\n#ifdef ");
	szText.Append(szOther);
	szText.Append("\n#error \"Built for two machines.\"\n#endif\n\nint Machine(void) { return 1; }\n");
	cFile.Init(szText.Text());
	AssertTrue(cFile.Write("Output" _FS_ "MachineDefine" _FS_ "Machine.cpp"));
	cFile.Kill();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A W65C816 configuration compiles its units with its platform's machine
// define: Debug|SFT65C816 with __SFT65__ and not __HCP65__,
// Debug|HCP65C816 the other way about, and a unit asking for the other
// machine's fails.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildHCP65MachineDefine(void)
{
	CVcxSolution		cSolution;
	CBuildConfiguration	cSFT;
	CBuildConfiguration	cHCP65;
	CSolutionBuild		cBuild;
	CArrayChars			aszLines;
	CFileUtil			cFileUtil;

	cSFT.Init("Debug|SFT65C816", BT_W65C816, "Debug|Win32");
	cHCP65.Init("Debug|HCP65C816", BT_W65C816, "Debug|Win32");
	cBuild.Init();
	aszLines.Init();

	TestBuildWriteMachineProject("__SFT65__", "__HCP65__");
	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Output" _FS_ "MachineDefine" _FS_ "Machine.vcxproj"));
	AssertInt(BS_Succeeded, TestBuildProject(&cBuild, &cSolution, &cSFT, "MachineDefine" _FS_ "SFT", &aszLines));
	aszLines.ReInit();
	AssertInt(BS_Failed, TestBuildProject(&cBuild, &cSolution, &cHCP65, "MachineDefine" _FS_ "HCP65", &aszLines));
	AssertTrue(TestBuildHasLine(&aszLines, "Not built for its machine."));
	cSolution.Kill();

	TestBuildWriteMachineProject("__HCP65__", "__SFT65__");
	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Output" _FS_ "MachineDefine" _FS_ "Machine.vcxproj"));
	aszLines.ReInit();
	AssertInt(BS_Succeeded, TestBuildProject(&cBuild, &cSolution, &cHCP65, "MachineDefine" _FS_ "HCP65", &aszLines));
	aszLines.ReInit();
	AssertInt(BS_Failed, TestBuildProject(&cBuild, &cSolution, &cSFT, "MachineDefine" _FS_ "SFT", &aszLines));
	AssertTrue(TestBuildHasLine(&aszLines, "Not built for its machine."));
	cSolution.Kill();

	aszLines.Kill();
	cBuild.Kill();
	cHCP65.Kill();
	cSFT.Kill();
	cFileUtil.RemoveDir("Output" _FS_ "MachineDefine");
}


//////////////////////////////////////////////////////////////////////////
//
// Libc65 from the solution's rows, which build it in the solution's HCP65
// configurations alone (the user's ruling).  Runtime.sln lists
// Release|HCP65C816 and builds Libc65 in it: the build is handed no
// directory, and the program has its system header and is linked with the
// runtime, which isn't compiled as a project of the program's.
// NoRuntime.sln lists the configuration without it, which the build says
// and fails for, whatever directory it is handed.  Beside the program,
// its debug info and the linker's map (NextIDEWork.txt item 17, step 4:
// the IDE's Profile command reads them).
//
//////////////////////////////////////////////////////////////////////////
void TestBuildHCP65Runtime(void)
{
	CBuildWorkspaceSolution	cSolution;
	CBuildConfiguration*	pcConfiguration;
	CSolutionBuild			cBuild;
	CArrayChars				aszLines;
	CFileUtil				cFileUtil;
	int						i;

	cSolution.Init();
	AssertTrue(cSolution.Open("Input" _FS_ "Runtime" _FS_ "Runtime.sln"));
	AssertTrue(cSolution.mcSolution.FindProjectByName("Libc65")->IsLoaded());
	pcConfiguration = cSolution.mcConfigurations.FindConfiguration("Release|HCP65C816");
	AssertNotNull(pcConfiguration);
	AssertTrue(pcConfiguration->HasExecutable());
	cBuild.Init();
	aszLines.Init();
	cFileUtil.RemoveDir("Output" _FS_ "Runtime");
	cBuild.SetRebuild(true);
	AssertTrue(cBuild.Start(&cSolution.mcSolution, pcConfiguration, "Output" _FS_ "Runtime", NULL, &aszLines));
	for (i = 0; (i < 60000) && cBuild.Poll(&aszLines); i++)
	{
		ThreadSleep(10);
	}
	AssertInt(BS_Succeeded, cBuild.GetState());
	AssertTrue(TestBuildHasLine(&aszLines, "Runtime: Release|"));
	AssertFalse(TestBuildHasLine(&aszLines, "Libc65: Release|"));
	AssertFalse(TestBuildHasLine(&aszLines, "stdint.h"));
	AssertTrue(cFileUtil.Exists("Output" _FS_ "Runtime" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "r.exe"));
	AssertTrue(cFileUtil.Exists("Output" _FS_ "Runtime" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "r.exe.debug"));
	AssertTrue(cFileUtil.Exists("Output" _FS_ "Runtime" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "r.exe.map"));
	cSolution.Kill();

	aszLines.ReInit();
	cSolution.Init();
	AssertTrue(cSolution.Open("Input" _FS_ "Runtime" _FS_ "NoRuntime.sln"));
	pcConfiguration = cSolution.mcConfigurations.FindConfiguration("Release|HCP65C816");
	AssertNotNull(pcConfiguration);
	AssertFalse(cBuild.Start(&cSolution.mcSolution, pcConfiguration, "Output" _FS_ "NoRuntime", TEST_BUILD_LIBC65, &aszLines));
	AssertInt(BS_Failed, cBuild.GetState());
	AssertTrue(TestBuildHasLine(&aszLines, "NoRuntime builds no Libc65 in Release|HCP65C816: the runtime and the system headers are its."));
	cSolution.Kill();

	aszLines.Kill();
	cBuild.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An HCP65 program built again compiles nothing, its units being as its
// .objects folder has them, and Rebuild All compiles everything: the same
// program, listings and warnings each time.  Without that folder it takes
// Libc65's units from those kept beside Libc65.  A listing that is no unit's
// goes, with Rebuild All or without.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildHCP65UnitsDirectory(void)
{
	static const char*		szOutput = "Output" _FS_ "RuntimeUnits" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "r.exe";
	static const char*		szUnits = "Output" _FS_ "RuntimeUnits" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "r.exe.objects";
	static const char*		szIndex = "Output" _FS_ "RuntimeUnits" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "r.exe.objects" _FS_ "Units";
	static const char*		szListing = "Output" _FS_ "RuntimeUnits" _FS_ "Listing" _FS_ "HCP65C816" _FS_ "Release" _FS_ "Runtime" _FS_ "Left.lst";
	static const char*		szFirst = "Output" _FS_ "RuntimeUnits" _FS_ "First.exe";
	CBuildWorkspaceSolution	cSolution;
	CSolutionBuild			cBuild;
	CArrayChars				aszLines;
	CFileUtil				cFileUtil;
	CTextFile				cFile;
	int						iBuild;
	int						i;
	bool					bCompiled;

	cSolution.Init();
	AssertTrue(cSolution.Open("Input" _FS_ "Runtime" _FS_ "Runtime.sln"));
	cBuild.Init();
	cFileUtil.RemoveDir("Output" _FS_ "RuntimeUnits");
	for (iBuild = 0; iBuild < 4; iBuild++)
	{
		if (iBuild == 3)
		{
			AssertTrue(cFileUtil.RemoveDir(szUnits));
		}
		aszLines.Init();
		cBuild.SetRebuild((iBuild % 2) == 0);
		AssertTrue(cBuild.Start(&cSolution.mcSolution, cSolution.mcConfigurations.FindConfiguration("Release|HCP65C816"), "Output" _FS_ "RuntimeUnits", NULL, &aszLines));
		for (i = 0; (i < 60000) && cBuild.Poll(&aszLines); i++)
		{
			ThreadSleep(10);
		}
		AssertInt(BS_Succeeded, cBuild.GetState());
		bCompiled = false;
		for (i = 0; i < (int)aszLines.NumElements(); i++)
		{
			bCompiled |= aszLines.Get((size)i)->EndsWith(" units were already compiled.");
		}
		AssertBool((iBuild % 2) == 1, bCompiled);
		if (iBuild == 0)
		{
			AssertTrue(cFileUtil.Copy(szOutput, szFirst));
		}
		AssertTrue(cFileUtil.Compare(szFirst, szOutput));
		AssertTrue(cFileUtil.Exists(szIndex));
		AssertFalse(cFileUtil.Exists(szListing));
		cFile.Init("Left");
		AssertTrue(cFile.Write(szListing));
		cFile.Kill();
		aszLines.Kill();
	}
	cBuild.Kill();
	cSolution.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Tiny built by MSBuild, as Visual Studio does; Broken fails.  MSBuild is
// only on Windows.
//
//////////////////////////////////////////////////////////////////////////
#ifdef _WIN32
void TestBuildMSVC(void)
{
	CVcxSolution			cSolution;
	CBuildConfiguration		cConfiguration;
	CSolutionBuild			cBuild;
	CArrayChars				aszLines;
	CChars					szMSBuild;

	szMSBuild.Init();
	AssertTrue(CMSVCBuild::FindMSBuild(&szMSBuild));
	AssertTrue(szMSBuild.EndsWithIgnoreCase("MSBuild.exe"));
	szMSBuild.Kill();

	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Input" _FS_ "Tiny" _FS_ "Tiny.vcxproj"));
	cConfiguration.Init("Debug|Win32", BT_MSVC, "Debug|Win32");
	cBuild.Init();
	aszLines.Init();
	AssertInt(BS_Succeeded, TestBuildProject(&cBuild, &cSolution, &cConfiguration, "MSVC", &aszLines));
	AssertTrue(TestBuildHasLine(&aszLines, "MSBuild Debug|Win32"));
	AssertTrue(TestBuildHasLine(&aszLines, "Tiny.lib"));
	AssertString("Debug|Win32 build succeeded.", aszLines.GetText(aszLines.NumElements() - 1));
	cSolution.Kill();

	aszLines.ReInit();
	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Input" _FS_ "Broken" _FS_ "Broken.vcxproj"));
	AssertInt(BS_Failed, TestBuildProject(&cBuild, &cSolution, &cConfiguration, "MSVCBroken", &aszLines));
	AssertTrue(TestBuildHasLine(&aszLines, "Broken.cpp"));
	AssertTrue(TestBuildHasLine(&aszLines, "exited with"));
	cSolution.Kill();

	aszLines.Kill();
	cBuild.Kill();
	cConfiguration.Kill();
}
#endif // _WIN32


//////////////////////////////////////////////////////////////////////////
//
// A GCC-x64 configuration is Linux's: anywhere else its build doesn't
// start, and says so.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildGCCNotLinux(void)
{
	CVcxSolution			cSolution;
	CBuildConfiguration		cConfiguration;
	CSolutionBuild			cBuild;
	CArrayChars				aszLines;

	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Input" _FS_ "Tiny" _FS_ "Tiny.vcxproj"));
	cConfiguration.Init("Debug|GCC-x64", BT_GCC, "Debug|Win32");
	cBuild.Init();
	aszLines.Init();
	AssertInt(BS_Failed, TestBuildProject(&cBuild, &cSolution, &cConfiguration, "GCC", &aszLines));
	AssertTrue(TestBuildHasLine(&aszLines, "A GCC-x64 configuration is built on Linux."));
	AssertSize(0, ((CCommandBuild*)cBuild.GetBuild())->NumCommands());
	aszLines.Kill();
	cBuild.Kill();
	cSolution.Kill();
	cConfiguration.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Tiny with GCC: g++ -c with its include directory and define, then ar.
// Without g++ on the path the build fails saying so.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildGCC(void)
{
	CVcxSolution			cSolution;
	CBuildConfiguration		cConfiguration;
	CSolutionBuild			cBuild;
	CArrayChars				aszLines;
	CCommandBuild*			pcCommands;
	SBuildCommand*			psCompile;
	EBuildState				eState;

	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Input" _FS_ "Tiny" _FS_ "Tiny.vcxproj"));
	cConfiguration.Init("Debug|GCC-x64", BT_GCC, "Debug|Win32");
	cBuild.Init();
	aszLines.Init();
	eState = TestBuildProject(&cBuild, &cSolution, &cConfiguration, "GCC", &aszLines);

	pcCommands = (CCommandBuild*)cBuild.GetBuild();
	AssertSize(2, pcCommands->NumCommands());
	psCompile = pcCommands->GetCommand(0);
	AssertString("g++", psCompile->szExecutable.Text());
	AssertString("Maths.cpp", psCompile->szDescription.Text());
	AssertString("-c", psCompile->aszArguments.GetText(0));
	AssertTrue(psCompile->aszArguments.Contains("-DTINY_DEBUG"));
	AssertTrue(TestBuildEndsWith(psCompile->aszArguments.GetText(psCompile->aszArguments.NumElements() - 1), "Maths.o"));
	//Tiny has no GCC-x64 configuration: it is built as its Win32 one, with that one's defines and no options (they
	//are a GCC-x64 configuration's: TestBuildGCCConfiguration).
	AssertTrue(TestBuildHasLine(&aszLines, "No GCC-x64 configuration, built as Win32: Tiny."));
	AssertFalse(psCompile->aszArguments.Contains("-DLINUX_GNU"));
	AssertFalse(psCompile->aszArguments.Contains("-m64"));
	AssertFalse(psCompile->aszArguments.Contains("-g"));
	AssertString("ar", pcCommands->GetCommand(1)->szExecutable.Text());
	AssertTrue(TestBuildEndsWith(pcCommands->GetCommand(1)->aszArguments.GetText(1), "libTiny.a"));

	if (eState == BS_Failed)
	{
		//No GCC here.
		AssertTrue(TestBuildHasLine(&aszLines, "Could not run g++."));
	}
	else
	{
		AssertInt(BS_Succeeded, eState);
	}

	aszLines.Kill();
	cBuild.Kill();
	cSolution.Kill();
	cConfiguration.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Polls a build until it has finished.
//
//////////////////////////////////////////////////////////////////////////
static EBuildState TestBuildWait(CSolutionBuild* pcBuild, CArrayChars* paszLines)
{
	int	i;

	for (i = 0; (i < 60000) && pcBuild->Poll(paszLines); i++)
	{
		ThreadSleep(10);
	}
	return pcBuild->GetState();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of paszLines say a unit has compiled, "Name.cpp (3/20)".
//
//////////////////////////////////////////////////////////////////////////
static size TestBuildNumUnitLines(CArrayChars* paszLines)
{
	size		i;
	size		uiUnits;
	const char*	szLine;

	uiUnits = 0;
	for (i = 0; i < paszLines->NumElements(); i++)
	{
		szLine = paszLines->GetText(i);
		if (TestBuildEndsWith(szLine, ")") && strstr(szLine, " (") && strchr(szLine, '/') && !strchr(szLine, ':'))
		{
			uiUnits++;
		}
	}
	return uiUnits;
}


//////////////////////////////////////////////////////////////////////////
//
// A build cancelled as soon as it starts (Build > Cancel): the compiler
// starts no more units, so fewer compile than in a build never cancelled;
// it ends cancelled, its last line saying so, and writes no program.
// Built again, the program is the same bytes as one never cancelled.
// The cancelled build is given a delay before it compiles, which Cancel
// ends, or on a busy machine every unit can compile before Cancel is
// called.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildHCP65Cancel(void)
{
	CBuildWorkspaceSolution	cSolution;
	CBuildConfiguration*	pcConfiguration;
	CSolutionBuild			cBuild;
	CArrayChars				aszLines;
	CFileUtil				cFileUtil;
	const char*				szProgram;
	const char*				szFirst;
	size					uiUnits;

	szProgram = "Output" _FS_ "Cancel" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Release" _FS_ "r.exe";
	szFirst = "Output" _FS_ "CancelFirst.exe";
	cSolution.Init();
	AssertTrue(cSolution.Open("Input" _FS_ "Runtime" _FS_ "Runtime.sln"));
	pcConfiguration = cSolution.mcConfigurations.FindConfiguration("Release|HCP65C816");
	AssertNotNull(pcConfiguration);
	cBuild.Init();
	aszLines.Init();
	cFileUtil.RemoveDir("Output" _FS_ "Cancel");
	cFileUtil.Delete(szFirst);

	//Never cancelled.
	cBuild.SetRebuild(true);
	AssertTrue(cBuild.Start(&cSolution.mcSolution, pcConfiguration, "Output" _FS_ "Cancel", NULL, &aszLines));
	AssertInt(BS_Succeeded, TestBuildWait(&cBuild, &aszLines));
	uiUnits = TestBuildNumUnitLines(&aszLines);
	AssertTrue(uiUnits > 1);
	AssertTrue(cFileUtil.Copy(szProgram, szFirst));
	AssertTrue(cFileUtil.Delete(szProgram));

	//Cancelled before a unit has compiled.
	aszLines.ReInit();
	cBuild.SetDelay(60000);
	AssertTrue(cBuild.Start(&cSolution.mcSolution, pcConfiguration, "Output" _FS_ "Cancel", NULL, &aszLines));
	AssertTrue(cBuild.IsRunning());
	cBuild.Cancel();
	AssertInt(BS_Cancelled, TestBuildWait(&cBuild, &aszLines));
	AssertString("Release|HCP65C816 build cancelled.", aszLines.GetText(aszLines.NumElements() - 1));
	AssertTrue(TestBuildNumUnitLines(&aszLines) < uiUnits);
	AssertFalse(cFileUtil.Exists(szProgram));

	//Built again.
	aszLines.ReInit();
	cBuild.SetDelay(0);
	AssertTrue(cBuild.Start(&cSolution.mcSolution, pcConfiguration, "Output" _FS_ "Cancel", NULL, &aszLines));
	AssertInt(BS_Succeeded, TestBuildWait(&cBuild, &aszLines));
	AssertTrue(cFileUtil.Compare(szProgram, szFirst));

	cSolution.Kill();
	aszLines.Kill();
	cBuild.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A GCC build leaves what is up to date (the user's ruling).  A copy of
// Tiny built, then again: nothing is run.  Its header written again, the
// file that includes it is compiled and its library archived; Rebuild All
// builds it all whatever is there; and a compile that fails leaves
// nothing that looks up to date, so the next build compiles it.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildGCCUpToDate(void)
{
	CVcxSolution			cSolution;
	CBuildConfiguration		cConfiguration;
	CSolutionBuild			cBuild;
	CArrayChars				aszLines;
	CArrayChars				aszDependencies;
	CFileUtil				cFileUtil;
	CTextFile				cFile;
	CChars					szSource;
	CChars					szHeader;

	cFileUtil.RemoveDir("Output" _FS_ "UpToDate");
	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "Tiny", "Output" _FS_ "UpToDate"));
	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Output" _FS_ "UpToDate" _FS_ "Tiny.vcxproj"));
	cConfiguration.Init("Debug|GCC-x64", BT_GCC, "Debug|Win32");
	cBuild.Init();
	aszLines.Init();
	cBuild.Start(&cSolution, &cConfiguration, NULL, NULL, &aszLines);
	if (TestBuildWait(&cBuild, &aszLines) == BS_Failed)
	{
		//No GCC here.
		AssertTrue(TestBuildHasLine(&aszLines, "Could not run g++."));
	}
	else
	{
		AssertSize(2, ((CCommandBuild*)cBuild.GetBuild())->NumCommands());
		AssertFalse(TestBuildHasLine(&aszLines, "Up to date"));

		//What the compiler says it read: the source and its header.
		aszDependencies.Init();
		AssertTrue(ReadBuildDependencies("Output" _FS_ "UpToDate" _FS_ "Output" _FS_ "GCC-x64" _FS_ "Debug" _FS_ "Objects" _FS_ "Tiny" _FS_ "Maths.d", &aszDependencies));
		AssertSize(2, aszDependencies.NumElements());
		AssertTrue(TestBuildEndsWith(aszDependencies.GetText(0), "Maths.cpp"));
		AssertTrue(TestBuildEndsWith(aszDependencies.GetText(1), "Maths.h"));
		aszDependencies.Kill();

		aszLines.ReInit();
		cBuild.Start(&cSolution, &cConfiguration, NULL, NULL, &aszLines);
		AssertInt(BS_Succeeded, TestBuildWait(&cBuild, &aszLines));
		AssertSize(0, ((CCommandBuild*)cBuild.GetBuild())->NumCommands());
		AssertTrue(TestBuildHasLine(&aszLines, "Up to date: 2 of 2."));
		AssertTrue(TestBuildHasLine(&aszLines, "Nothing to build."));

		//The header written again.
		szHeader.Init("Output" _FS_ "UpToDate" _FS_ "Include" _FS_ "Maths.h");
		cFile.Init();
		AssertTrue(cFile.Read(szHeader.Text()));
		ThreadSleep(20);
		AssertTrue(cFile.Write(szHeader.Text()));
		cFile.Kill();
		szHeader.Kill();
		aszLines.ReInit();
		cBuild.Start(&cSolution, &cConfiguration, NULL, NULL, &aszLines);
		AssertInt(BS_Succeeded, TestBuildWait(&cBuild, &aszLines));
		AssertSize(2, ((CCommandBuild*)cBuild.GetBuild())->NumCommands());
		AssertString("Maths.cpp", ((CCommandBuild*)cBuild.GetBuild())->GetCommand(0)->szDescription.Text());
		AssertString("Archiving Tiny", ((CCommandBuild*)cBuild.GetBuild())->GetCommand(1)->szDescription.Text());

		//Rebuild All.
		aszLines.ReInit();
		cBuild.SetRebuild(true);
		cBuild.Start(&cSolution, &cConfiguration, NULL, NULL, &aszLines);
		AssertInt(BS_Succeeded, TestBuildWait(&cBuild, &aszLines));
		AssertSize(2, ((CCommandBuild*)cBuild.GetBuild())->NumCommands());
		cBuild.SetRebuild(false);

		//A source that doesn't compile, then put right with its old text: its object wasn't left from before.
		szSource.Init("Output" _FS_ "UpToDate" _FS_ "Maths.cpp");
		cFile.Init("this isn't C++\n");
		AssertTrue(cFile.Write(szSource.Text()));
		cFile.Kill();
		aszLines.ReInit();
		cBuild.Start(&cSolution, &cConfiguration, NULL, NULL, &aszLines);
		AssertInt(BS_Failed, TestBuildWait(&cBuild, &aszLines));
		AssertTrue(cFileUtil.Copy("Input" _FS_ "Tiny" _FS_ "Maths.cpp", szSource.Text()));
		szSource.Kill();
		aszLines.ReInit();
		cBuild.Start(&cSolution, &cConfiguration, NULL, NULL, &aszLines);
		AssertInt(BS_Succeeded, TestBuildWait(&cBuild, &aszLines));
		AssertSize(2, ((CCommandBuild*)cBuild.GetBuild())->NumCommands());
	}

	aszLines.Kill();
	cBuild.Kill();
	cSolution.Kill();
	cConfiguration.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Tools with GCC in Release: two applications linked, the library
// archived.  Its projects have no GCC-x64 configuration, so no compile or
// link has an option of the build's own.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildGCCRelease(void)
{
	CVcxSolution			cSolution;
	CBuildConfiguration		cConfiguration;
	CSolutionBuild			cBuild;
	CArrayChars				aszLines;
	CCommandBuild*			pcCommands;
	SBuildCommand*			psCommand;
	EBuildState				eState;
	size					i;
	int						iCompiles;
	int						iLinks;
	CFileUtil				cFileUtil;

	//An application is linked where an older build put its objects' folder.
	cFileUtil.RemoveDir("Output" _FS_ "GCCRelease");
	cSolution.Init();
	AssertTrue(cSolution.Read("Input" _FS_ "Workspace" _FS_ "Tools" _FS_ "Tools.sln"));
	cConfiguration.Init("Release|GCC-x64", BT_GCC, "Release|Win32");
	cBuild.Init();
	aszLines.Init();
	eState = TestBuildProject(&cBuild, &cSolution, &cConfiguration, "GCCRelease", &aszLines);

	pcCommands = (CCommandBuild*)cBuild.GetBuild();
	iCompiles = 0;
	iLinks = 0;
	for (i = 0; i < pcCommands->NumCommands(); i++)
	{
		psCommand = pcCommands->GetCommand(i);
		if (psCommand->aszArguments.Contains("-c"))
		{
			iCompiles++;
			AssertFalse(psCommand->aszArguments.Contains("-DLINUX_GNU"));
			AssertFalse(psCommand->aszArguments.Contains("-O3"));
		}
		else if (psCommand->szDescription.StartsWith("Linking "))
		{
			iLinks++;
			AssertFalse(psCommand->aszArguments.Contains("-m64"));
			AssertFalse(psCommand->aszArguments.Contains("-Wl,--gc-sections"));
		}
	}
	AssertInt(3, iCompiles);
	AssertInt(2, iLinks);

	//The compiles run beside each other, and the archive after them; each link runs alone.
	for (i = 0; i < pcCommands->NumCommands(); i++)
	{
		psCommand = pcCommands->GetCommand(i);
		AssertInt(psCommand->aszArguments.Contains("-c") ? 1 : (psCommand->szDescription.StartsWith("Archiving ") ? 2 : 0), psCommand->iBeside);
	}

	if (eState == BS_Failed)
	{
		//No GCC here.
		AssertTrue(TestBuildHasLine(&aszLines, "Could not run g++."));
	}
	else
	{
		AssertInt(BS_Succeeded, eState);
	}

	aszLines.Kill();
	cBuild.Kill();
	cSolution.Kill();
	cConfiguration.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A project with a GCC-x64 configuration of its own is built with it,
// whichever solution configuration the build names (Debug|x64 here): its
// defines and its ClCompile AdditionalOptions, and none of the options a
// project without one is given; its type and include directory are its
// x64 configuration's.  Its link has its Link AdditionalOptions and its
// AdditionalDependencies, a bare name as -l<name>.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildGCCConfiguration(void)
{
	CVcxSolution			cSolution;
	CBuildConfiguration		cConfiguration;
	CSolutionBuild			cBuild;
	CArrayChars				aszLines;
	CCommandBuild*			pcCommands;
	SBuildCommand*			psCommand;
	EBuildState				eState;
	CFileUtil				cFileUtil;
	CTextFile				cFile;
	size					uiDefine;

	cFileUtil.RemoveDir("Output" _FS_ "Grouped");
	cFileUtil.TouchDir("Output" _FS_ "Grouped" _FS_ "Include");
	cFile.Init("<Project>\n"
		"  <ItemGroup Label=\"ProjectConfigurations\">\n"
		"    <ProjectConfiguration Include=\"Debug|x64\"/>\n"
		"  </ItemGroup>\n"
		"  <PropertyGroup Condition=\"'$(Configuration)|$(Platform)'=='Debug|x64'\">\n"
		"    <ConfigurationType>Application</ConfigurationType>\n"
		"    <IncludePath>$(ProjectDir)Include;$(IncludePath)</IncludePath>\n"
		"  </PropertyGroup>\n"
		"  <ItemDefinitionGroup Condition=\"'$(Configuration)|$(Platform)'=='Debug|x64'\">\n"
		"    <ClCompile><PreprocessorDefinitions>GROUPED_MSVC</PreprocessorDefinitions></ClCompile>\n"
		"  </ItemDefinitionGroup>\n"
		"  <ItemDefinitionGroup Condition=\"'$(Configuration)|$(Platform)'=='Debug|GCC-x64'\">\n"
		"    <ClCompile>\n"
		"      <PreprocessorDefinitions>GROUPED_GCC=7;%(PreprocessorDefinitions)</PreprocessorDefinitions>\n"
		"      <AdditionalOptions>-O1 -fno-strict-aliasing %(AdditionalOptions)</AdditionalOptions>\n"
		"    </ClCompile>\n"
		"    <Link>\n"
		"      <AdditionalOptions>-s</AdditionalOptions>\n"
		"      <AdditionalDependencies>m;%(AdditionalDependencies)</AdditionalDependencies>\n"
		"    </Link>\n"
		"  </ItemDefinitionGroup>\n"
		"  <ItemGroup>\n"
		"    <ClCompile Include=\"Main.cpp\"/>\n"
		"  </ItemGroup>\n"
		"</Project>\n");
	AssertTrue(cFile.Write("Output" _FS_ "Grouped" _FS_ "Grouped.vcxproj"));
	cFile.Kill();
	cFile.Init("#include \"Grouped.h\"\n#include <math.h>\n\nint main(int argc, char* argv[])\n{\n\treturn (int)floor((double)argc) + GROUPED_GCC - GROUPED_HEADER - 1;\n}\n");
	AssertTrue(cFile.Write("Output" _FS_ "Grouped" _FS_ "Main.cpp"));
	cFile.Kill();
	cFile.Init("#define GROUPED_HEADER 7\n");
	AssertTrue(cFile.Write("Output" _FS_ "Grouped" _FS_ "Include" _FS_ "Grouped.h"));
	cFile.Kill();

	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Output" _FS_ "Grouped" _FS_ "Grouped.vcxproj"));
	cConfiguration.Init("Debug|GCC-x64", BT_GCC, "Debug|x64");
	cBuild.Init();
	aszLines.Init();
	eState = TestBuildProject(&cBuild, &cSolution, &cConfiguration, "Grouped" _FS_ "Build", &aszLines);
	AssertFalse(TestBuildHasLine(&aszLines, "No GCC-x64 configuration, built as x64: Grouped."));

	pcCommands = (CCommandBuild*)cBuild.GetBuild();
	AssertSize(2, pcCommands->NumCommands());
	psCommand = pcCommands->GetCommand(0);
	AssertString("Main.cpp", psCommand->szDescription.Text());
	uiDefine = psCommand->aszArguments.GetIndex("-DGROUPED_GCC=7");
	AssertTrue(uiDefine != ARRAY_ELEMENT_NOT_FOUND);
	AssertString("-O1", psCommand->aszArguments.GetText(uiDefine + 1));
	AssertString("-fno-strict-aliasing", psCommand->aszArguments.GetText(uiDefine + 2));
	AssertFalse(psCommand->aszArguments.Contains("-DGROUPED_MSVC"));
	AssertFalse(psCommand->aszArguments.Contains("-DLINUX_GNU"));
	AssertFalse(psCommand->aszArguments.Contains("-g"));
	AssertFalse(psCommand->aszArguments.Contains("-march=haswell"));
	AssertTrue(TestBuildEndsWith(psCommand->aszArguments.GetText(3), "Include"));

	psCommand = pcCommands->GetCommand(1);
	AssertString("Linking Grouped", psCommand->szDescription.Text());
	AssertString("-s", psCommand->aszArguments.GetText(0));
	AssertString("-o", psCommand->aszArguments.GetText(1));
	AssertString("-lm", psCommand->aszArguments.GetText(psCommand->aszArguments.NumElements() - 1));
	AssertFalse(psCommand->aszArguments.Contains("-m64"));
	AssertTrue((eState == BS_Succeeded) || TestBuildHasLine(&aszLines, "Could not run g++."));

	aszLines.Kill();
	cBuild.Kill();
	cConfiguration.Kill();
	cSolution.Kill();
	cFileUtil.RemoveDir("Output" _FS_ "Grouped");
}


//////////////////////////////////////////////////////////////////////////
//
// Excluded has three sources: Kept.cpp, NotInDebug.cpp (ExcludedFromBuild
// for Debug|Win32) and Never.cpp (for every configuration); the two stop a
// build that compiles them where they are excluded.  GCC compiles one in
// Debug and two in Release, and the HCP65 build of Debug succeeds.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildExcludedFromBuild(void)
{
	CVcxSolution			cSolution;
	CBuildConfiguration		cConfiguration;
	CSolutionBuild			cBuild;
	CArrayChars				aszLines;
	CCommandBuild*			pcCommands;
	EBuildState				eState;
	CFileUtil				cFileUtil;

	cFileUtil.RemoveDir("Output" _FS_ "Excluded");
	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Input" _FS_ "Excluded" _FS_ "Excluded.vcxproj"));
	aszLines.Init();

	cConfiguration.Init("Debug|GCC-x64", BT_GCC, "Debug|Win32");
	cBuild.Init();
	eState = TestBuildProject(&cBuild, &cSolution, &cConfiguration, "Excluded", &aszLines);
	pcCommands = (CCommandBuild*)cBuild.GetBuild();
	AssertSize(2, pcCommands->NumCommands());
	AssertString("Kept.cpp", pcCommands->GetCommand(0)->szDescription.Text());
	AssertString("ar", pcCommands->GetCommand(1)->szExecutable.Text());
	AssertSize(3, pcCommands->GetCommand(1)->aszArguments.NumElements());
	AssertTrue((eState == BS_Succeeded) || TestBuildHasLine(&aszLines, "Could not run g++."));
	cBuild.Kill();
	cConfiguration.Kill();

	aszLines.ReInit();
	cConfiguration.Init("Release|GCC-x64", BT_GCC, "Release|Win32");
	cBuild.Init();
	eState = TestBuildProject(&cBuild, &cSolution, &cConfiguration, "Excluded", &aszLines);
	pcCommands = (CCommandBuild*)cBuild.GetBuild();
	AssertSize(3, pcCommands->NumCommands());
	AssertString("Kept.cpp", pcCommands->GetCommand(0)->szDescription.Text());
	AssertString("NotInDebug.cpp", pcCommands->GetCommand(1)->szDescription.Text());
	AssertSize(4, pcCommands->GetCommand(2)->aszArguments.NumElements());
	AssertTrue((eState == BS_Succeeded) || TestBuildHasLine(&aszLines, "Could not run g++."));
	cBuild.Kill();
	cConfiguration.Kill();

	aszLines.ReInit();
	cConfiguration.Init("Debug|HCP65C816", BT_W65C816, "Debug|Win32");
	cBuild.Init();
	AssertInt(BS_Succeeded, TestBuildProject(&cBuild, &cSolution, &cConfiguration, "Excluded", &aszLines));
	AssertTrue(TestBuildHasLine(&aszLines, "Kept.cpp (1/1)"));
	cBuild.Kill();
	cConfiguration.Kill();

	aszLines.Kill();
	cSolution.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The HCP65 build compiles the sources the project's items name, as the
// project is read (before, it read the file again as text and paired what
// it found with the items by position).  Paired has an item in a comment
// (Gone.cpp, which isn't there), Kept.cpp, Quoted.cpp (its Include in
// single quotes) and Never.cpp (excluded from the build): only Kept.cpp
// and Quoted.cpp are compiled.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildHCP65Sources(void)
{
	CVcxSolution				cSolution;
	CBuildConfiguration			cConfiguration;
	CSolutionBuild				cBuild;
	CArrayChars					aszLines;
	CHCP65BuildProject*			pcProject;

	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Input" _FS_ "Paired" _FS_ "Paired.vcxproj"));
	cConfiguration.Init("Debug|HCP65C816", BT_W65C816, "Debug|Win32");
	cBuild.Init();
	aszLines.Init();
	AssertInt(BS_Succeeded, TestBuildProject(&cBuild, &cSolution, &cConfiguration, "HCP65Paired", &aszLines));
	AssertSize(1, ((CHCP65Build*)cBuild.GetBuild())->GetDescription()->NumProjects());
	pcProject = ((CHCP65Build*)cBuild.GetBuild())->GetDescription()->GetProject(0);
	AssertSize(2, pcProject->maszSources.NumElements());
	AssertString("Kept.cpp", pcProject->maszSources.GetText(0));
	AssertString("Quoted.cpp", pcProject->maszSources.GetText(1));
	aszLines.Kill();
	cBuild.Kill();
	cConfiguration.Kill();
	cSolution.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A Makefile project with GCC: its build command, run by the shell in its
// folder, and its output the build's.  One without a command is built as
// before (it has nothing to compile); one whose command fails fails the
// build; one whose command has macros has them expanded.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildMakefile(void)
{
	CVcxSolution			cSolution;
	CBuildConfiguration		cConfiguration;
	CSolutionBuild			cBuild;
	CArrayChars				aszLines;
	CCommandBuild*			pcCommands;
	SBuildCommand*			psCommand;
	EBuildState				eState;

	cConfiguration.Init("Debug|GCC-x64", BT_GCC, "Debug|Win32");

	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Input" _FS_ "Makefile" _FS_ "Made.vcxproj"));
	cBuild.Init();
	aszLines.Init();
	eState = TestBuildProject(&cBuild, &cSolution, &cConfiguration, "Makefile", &aszLines);
	pcCommands = (CCommandBuild*)cBuild.GetBuild();
	AssertSize(1, pcCommands->NumCommands());
	psCommand = pcCommands->GetCommand(0);
	AssertString("Building Made: echo Page.md:1:1: warning: made in the project folder", psCommand->szDescription.Text());
	AssertTrue(TestBuildEndsWith(psCommand->szDirectory.Text(), "Makefile"));
	AssertString("echo Page.md:1:1: warning: made in the project folder", psCommand->aszArguments.GetText(psCommand->aszArguments.NumElements() - 1));
	AssertInt(BS_Succeeded, eState);
	AssertTrue(TestBuildHasLine(&aszLines, "Page.md:1:1: warning: made in the project folder"));
	aszLines.Kill();
	cBuild.Kill();
	cSolution.Kill();

	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Input" _FS_ "Makefile" _FS_ "Unmade.vcxproj"));
	cBuild.Init();
	aszLines.Init();
	eState = TestBuildProject(&cBuild, &cSolution, &cConfiguration, "Makefile", &aszLines);
	AssertSize(0, ((CCommandBuild*)cBuild.GetBuild())->NumCommands());
	AssertInt(BS_Succeeded, eState);
	AssertTrue(TestBuildHasLine(&aszLines, "Nothing to build."));
	aszLines.Kill();
	cBuild.Kill();
	cSolution.Kill();

	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Input" _FS_ "Makefile" _FS_ "Failing.vcxproj"));
	cBuild.Init();
	aszLines.Init();
	eState = TestBuildProject(&cBuild, &cSolution, &cConfiguration, "Makefile", &aszLines);
	AssertSize(1, ((CCommandBuild*)cBuild.GetBuild())->NumCommands());
	AssertInt(BS_Failed, eState);
	aszLines.Kill();
	cBuild.Kill();
	cSolution.Kill();

	//Its MSBuild macros are expanded first, as Visual Studio does (before, the shell took $(ProjectName) for a command
	//to run).
	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Input" _FS_ "Makefile" _FS_ "Macros.vcxproj"));
	cBuild.Init();
	aszLines.Init();
	eState = TestBuildProject(&cBuild, &cSolution, &cConfiguration, "Makefile", &aszLines);
	psCommand = ((CCommandBuild*)cBuild.GetBuild())->GetCommand(0);
	AssertString("echo Macros built as Debug", psCommand->aszArguments.GetText(psCommand->aszArguments.NumElements() - 1));
	AssertInt(BS_Succeeded, eState);
	AssertTrue(TestBuildHasLine(&aszLines, "Macros built as Debug"));
	aszLines.Kill();
	cBuild.Kill();
	cSolution.Kill();

	cConfiguration.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The program TestBuildMakefileCancel's command runs (this one,
// --test-build-late started marker ms): it makes the file started, and
// the file marker ms milliseconds later.  Only the C library is used: none
// of the tests' set up is done for it.
//
//////////////////////////////////////////////////////////////////////////
int TestBuildLateMain(int argc, char* argv[])
{
	FILE*	pFile;

	if (argc < 3)
	{
		return 2;
	}
	pFile = fopen(argv[0], "w");
	if (pFile)
	{
		fclose(pFile);
	}
	ThreadSleep(atoi(argv[2]));
	pFile = fopen(argv[1], "w");
	if (pFile)
	{
		fclose(pFile);
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A build cancelled while its command runs stops what the command
// started: a Makefile project whose command runs this program to write a
// file three seconds on, cancelled once it has started, is "build
// cancelled." and the file is never written (it is with CCommandBuild's
// group taken out).  MSBuild builds it on Windows (the command run by
// cmd.exe under it), the shell with GCC on Linux.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildMakefileCancel(void)
{
	CVcxSolution			cSolution;
	CBuildConfiguration		cConfiguration;
	CSolutionBuild			cBuild;
	CArrayChars				aszLines;
	CFileUtil				cFileUtil;
	CTextFile				cFile;
	CChars					szExecutable;
	CChars					szFolder;
	CChars					szStarted;
	CChars					szMarker;
	CChars					szProject;
	int64					iStarted;
	int						i;

	szExecutable.Init();
	AssertTrue(GetThisExecutable(&szExecutable));
	szFolder.Init("Output" _FS_ "MakefileCancel");
	cFileUtil.RemoveDir(szFolder.Text());
	cFileUtil.MakeDir(szFolder.Text());
	cFileUtil.FullPath(&szFolder);
	szStarted.Init(szFolder);
	cFileUtil.AppendToPath(&szStarted, "Started.txt");
	szMarker.Init(szFolder);
	cFileUtil.AppendToPath(&szMarker, "Late.txt");
	szProject.Init(szFolder);
	cFileUtil.AppendToPath(&szProject, "Late.vcxproj");

	//The command echoes after the program, so the shell runs it as a program of its own rather than as itself.
	cFile.Init();
	cFile.mcText.Append("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n");
	cFile.mcText.Append("<Project DefaultTargets=\"Build\" ToolsVersion=\"14.0\" xmlns=\"http://schemas.microsoft.com/developer/msbuild/2003\">\n");
	cFile.mcText.Append("  <ItemGroup Label=\"ProjectConfigurations\">\n");
	cFile.mcText.Append("    <ProjectConfiguration Include=\"Debug|Win32\">\n");
	cFile.mcText.Append("      <Configuration>Debug</Configuration>\n");
	cFile.mcText.Append("      <Platform>Win32</Platform>\n");
	cFile.mcText.Append("    </ProjectConfiguration>\n");
	cFile.mcText.Append("  </ItemGroup>\n");
	cFile.mcText.Append("  <PropertyGroup Label=\"Globals\">\n");
	cFile.mcText.Append("    <ProjectGuid>{5D2E8B61-7C1A-4E9F-8A3B-1F6D9E4C2B07}</ProjectGuid>\n");
	cFile.mcText.Append("    <RootNamespace>Late</RootNamespace>\n");
	cFile.mcText.Append("    <Keyword>MakeFileProj</Keyword>\n");
	cFile.mcText.Append("  </PropertyGroup>\n");
	cFile.mcText.Append("  <Import Project=\"$(VCTargetsPath)\\Microsoft.Cpp.Default.props\" />\n");
	cFile.mcText.Append("  <PropertyGroup Condition=\"'$(Configuration)|$(Platform)'=='Debug|Win32'\" Label=\"Configuration\">\n");
	cFile.mcText.Append("    <ConfigurationType>Makefile</ConfigurationType>\n");
	cFile.mcText.Append("  </PropertyGroup>\n");
	cFile.mcText.Append("  <Import Project=\"$(VCTargetsPath)\\Microsoft.Cpp.props\" />\n");
	cFile.mcText.Append("  <PropertyGroup Condition=\"'$(Configuration)|$(Platform)'=='Debug|Win32'\">\n");
	cFile.mcText.Append("    <NMakeBuildCommandLine>\"");
	cFile.mcText.Append(szExecutable.Text());
	cFile.mcText.Append("\" --test-build-late \"");
	cFile.mcText.Append(szStarted.Text());
	cFile.mcText.Append("\" \"");
	cFile.mcText.Append(szMarker.Text());
	cFile.mcText.Append("\" 3000 &amp;&amp; echo late finished</NMakeBuildCommandLine>\n");
	cFile.mcText.Append("  </PropertyGroup>\n");
	cFile.mcText.Append("  <Import Project=\"$(VCTargetsPath)\\Microsoft.Cpp.targets\" />\n");
	cFile.mcText.Append("</Project>\n");
	AssertTrue(cFile.Write(szProject.Text()));
	cFile.Kill();

#ifdef _WIN32
	cConfiguration.Init("Debug|Win32", BT_MSVC, "Debug|Win32");
#else
	cConfiguration.Init("Debug|GCC-x64", BT_GCC, "Debug|Win32");
#endif // _WIN32
	cSolution.Init();
	AssertTrue(cSolution.ReadProject(szProject.Text()));
	cBuild.Init();
	aszLines.Init();
	AssertTrue(cBuild.Start(&cSolution, &cConfiguration, "Output" _FS_ "MakefileCancelBuild", NULL, &aszLines));
	for (i = 0; (i < 6000) && !cFileUtil.Exists(szStarted.Text()) && cBuild.Poll(&aszLines); i++)
	{
		ThreadSleep(10);
	}
	iStarted = GetDebugTickCount();
	AssertTrue(cFileUtil.Exists(szStarted.Text()));
	AssertTrue(cBuild.IsRunning());
	cBuild.Cancel();
	AssertInt(BS_Cancelled, TestBuildWait(&cBuild, &aszLines));
	AssertTrue(TestBuildEndsWith(aszLines.GetText(aszLines.NumElements() - 1), "build cancelled."));
	AssertFalse(aszLines.Contains("late finished"));  //A whole line: on Linux the command's description has it.

	//Past when it would have written the file.
	while (GetDebugTickCount() - iStarted < 4500)
	{
		ThreadSleep(50);
	}
	AssertFalse(cFileUtil.Exists(szMarker.Text()));

	aszLines.Kill();
	cBuild.Kill();
	cSolution.Kill();
	cConfiguration.Kill();
	szProject.Kill();
	szMarker.Kill();
	szStarted.Kill();
	szFolder.Kill();
	szExecutable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The program TestBuildBeside's commands run (this one, --test-build-step
// name exit +other... !other... -other...), in the folder its files are
// made in.  It makes the file name.started, then waits until the one each
// +other makes is there, so two that wait for each other exit only if they
// run at once; !other must have ended already and -other must not have
// been started.  It writes two lines, makes name.ended and exits with
// exit, or with 9 if the others weren't as they should be.  Only the C
// library is used: none of the tests' set up is done for it.
//
//////////////////////////////////////////////////////////////////////////
static bool TestBuildStepHas(const char* szName, const char* szKind)
{
	char	szFile[256];
	FILE*	pFile;

	snprintf(szFile, sizeof(szFile), "%s.%s", szName, szKind);
	pFile = fopen(szFile, "r");
	if (pFile)
	{
		fclose(pFile);
	}
	return pFile != NULL;
}


static void TestBuildStepMake(const char* szName, const char* szKind)
{
	char	szFile[256];
	FILE*	pFile;

	snprintf(szFile, sizeof(szFile), "%s.%s", szName, szKind);
	pFile = fopen(szFile, "w");
	if (pFile)
	{
		fclose(pFile);
	}
}


int TestBuildStepMain(int argc, char* argv[])
{
	int	i;
	int	iWait;

	if (argc < 2)
	{
		return 2;
	}
	TestBuildStepMake(argv[0], "started");
	printf("%s says one\n", argv[0]);
	fflush(stdout);
	for (i = 2; i < argc; i++)
	{
		for (iWait = 0; (argv[i][0] == '+') && (iWait < 1000) && !TestBuildStepHas(&argv[i][1], "started"); iWait++)
		{
			ThreadSleep(10);
		}
		if (((argv[i][0] == '+') && !TestBuildStepHas(&argv[i][1], "started")) ||
			((argv[i][0] == '!') && !TestBuildStepHas(&argv[i][1], "ended")) ||
			((argv[i][0] == '-') && TestBuildStepHas(&argv[i][1], "started")))
		{
			printf("%s: not as it should be: %s\n", argv[0], argv[i]);
			return 9;
		}
	}
	printf("%s says two\n", argv[0]);
	TestBuildStepMake(argv[0], "ended");
	return atoi(argv[1]);
}


//////////////////////////////////////////////////////////////////////////
//
// A build of TestBuildStepMain's steps: each of mszSteps' lines is a
// command's number to run beside (SBuildCommand::iBeside) and its
// arguments, "1 A 0 +B".
//
//////////////////////////////////////////////////////////////////////////
class CTestStepsBuild : public CCommandBuild
{
public:
	const char**	maszSteps;
	const char*		mszFolder;
	const char*		mszExecutable;

protected:
	bool AddCommands(CArrayChars* paszLines) override
	{
		SBuildCommand*	psCommand;
		CArrayChars		aszWords;
		CChars			szStep;
		size			i;
		size			j;

		for (i = 0; maszSteps[i] != NULL; i++)
		{
			szStep.Init(maszSteps[i]);
			aszWords.Init();
			szStep.Split(&aszWords, ' ');
			psCommand = AddCommand(mszExecutable, mszFolder, aszWords.GetText(1));
			psCommand->iBeside = atoi(aszWords.GetText(0));
			psCommand->aszArguments.Add("--test-build-step");
			for (j = 1; j < aszWords.NumElements(); j++)
			{
				psCommand->aszArguments.Add(aszWords.GetText(j));
			}
			aszWords.Kill();
			szStep.Kill();
		}
		return true;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A build of steps run to its end, iAtOnce at once, or cancelled once the
// step szCancelAt has started if that isn't NULL.
//
//////////////////////////////////////////////////////////////////////////
static EBuildState TestBuildSteps(const char** aszSteps, int iAtOnce, const char* szCancelAt, CArrayChars* paszLines)
{
	CTestStepsBuild			cBuild;
	CVcxSolution			cSolution;
	CBuildConfiguration		cConfiguration;
	CFileUtil				cFileUtil;
	CChars					szExecutable;
	CChars					szFolder;
	CChars					szStarted;
	EBuildState				eState;
	int						i;

	szExecutable.Init();
	AssertTrue(GetThisExecutable(&szExecutable));
	szFolder.Init("Output" _FS_ "Steps");
	cFileUtil.RemoveDir(szFolder.Text());
	AssertTrue(cFileUtil.MakeDir(szFolder.Text()));
	cFileUtil.FullPath(&szFolder);
	szStarted.Init(szFolder);
	cFileUtil.AppendToPath(&szStarted, szCancelAt ? szCancelAt : "");
	szStarted.Append(".started");

	cSolution.Init();
	cConfiguration.Init("Debug|GCC-x64", BT_GCC, "Debug|Win32");
	cBuild.Init(&cSolution, &cConfiguration, "Output");
	cBuild.maszSteps = aszSteps;
	cBuild.mszFolder = szFolder.Text();
	cBuild.mszExecutable = szExecutable.Text();
	cBuild.SetAtOnce(iAtOnce);
	AssertTrue(cBuild.Start(paszLines));
	for (i = 0; (i < 6000) && cBuild.Poll(paszLines); i++)
	{
		if (szCancelAt && cFileUtil.Exists(szStarted.Text()))
		{
			cBuild.Cancel();
		}
		ThreadSleep(5);
	}
	eState = cBuild.GetState();
	cBuild.Kill();
	cConfiguration.Kill();
	cSolution.Kill();
	szStarted.Kill();
	szFolder.Kill();
	szExecutable.Kill();
	return eState;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file a step makes ("A.ended") is there after its build.
//
//////////////////////////////////////////////////////////////////////////
static bool TestBuildStepFile(const char* szFile)
{
	CFileUtil	cFileUtil;
	CChars		szPath;
	bool		bResult;

	szPath.Init("Output" _FS_ "Steps");
	cFileUtil.AppendToPath(&szPath, szFile);
	bResult = cFileUtil.Exists(szPath.Text());
	szPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Commands that can run beside each other do, and the rest wait their
// turn: A, B and C each wait for the others to have started; the command
// alone finds them ended and D not started; D and E, after it, run
// beside each other but F, of another number, waits for both.  What each
// writes is together, whichever ends first.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildBeside(void)
{
	const char*	aszSteps[] = { "1 A 0 +B +C", "1 B 0 +A +C", "1 C 0 +A +B", "0 Alone 0 !A !B !C -D -E -F", "1 D 0 +E !Alone -F", "1 E 0 +D !Alone -F", "2 F 0 !D !E", NULL };
	const char*	aszTwo[] = { "1 A 0 +C", "1 B 0 +A -C", "1 C 0 +A !B", NULL };
	const char*	aszOne[] = { "1 A 0 -B", "1 B 0 !A", NULL };
	const char*	aszNames[] = { "A", "B", "C", "Alone", "D", "E", "F" };
	CArrayChars	aszLines;
	CChars		szLine;
	size		uiLine;
	size		i;

	aszLines.Init();
	AssertInt(BS_Succeeded, TestBuildSteps(aszSteps, 8, NULL, &aszLines));
	AssertSize(7 * 3 + 1, aszLines.NumElements());
	for (i = 0; i < 7; i++)
	{
		uiLine = aszLines.GetIndex(aszNames[i]);
		AssertTrue(uiLine < 7 * 3);
		AssertSize(0, uiLine % 3);
		szLine.Init(aszNames[i]);
		szLine.Append(" says one");
		AssertString(szLine.Text(), aszLines.GetText(uiLine + 1));
		szLine.Set(aszNames[i]);
		szLine.Append(" says two");
		AssertString(szLine.Text(), aszLines.GetText(uiLine + 2));
		szLine.Kill();
	}

	//No more at once than it is told: A waits for C, which is started only once B has
	//ended; and one at a time is in order.
	aszLines.ReInit();
	AssertInt(BS_Succeeded, TestBuildSteps(aszTwo, 2, NULL, &aszLines));
	aszLines.ReInit();
	AssertInt(BS_Succeeded, TestBuildSteps(aszOne, 1, NULL, &aszLines));
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One that fails beside others: those running finish and say what they
// wrote, no more are started, and the build has failed.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildBesideFails(void)
{
	const char*	aszSteps[] = { "1 A 3 +B", "1 B 0 +A", "1 C 0", "2 D 0", NULL };
	CArrayChars	aszLines;

	aszLines.Init();
	AssertInt(BS_Failed, TestBuildSteps(aszSteps, 2, NULL, &aszLines));
	AssertTrue(aszLines.Contains("A says two"));
	AssertTrue(aszLines.Contains("B says two"));
	AssertTrue(TestBuildStepFile("B.ended"));
	AssertTrue(TestBuildHasLine(&aszLines, "exited with 3."));
	AssertFalse(TestBuildStepFile("D.started"));
	AssertString("Debug|GCC-x64 build failed.", aszLines.GetText(aszLines.NumElements() - 1));
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Cancelled, every program running is stopped (A and B, waiting for one
// that never starts) and no more are started.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildBesideCancel(void)
{
	const char*	aszSteps[] = { "1 A 0 +B +Never", "1 B 0 +A +Never", "1 C 0", NULL };
	CArrayChars	aszLines;

	aszLines.Init();
	AssertInt(BS_Cancelled, TestBuildSteps(aszSteps, 2, "B", &aszLines));
	AssertFalse(TestBuildStepFile("A.ended"));
	AssertFalse(TestBuildStepFile("B.ended"));
	AssertFalse(TestBuildStepFile("C.started"));
	AssertSize(1, aszLines.NumElements());
	AssertString("Debug|GCC-x64 build cancelled.", aszLines.GetText(0));
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Tools has two applications and a library.  An HCP65 build, which links
// the solution into one program, builds the startup project and the
// library and leaves the other application out; told of none it builds
// them all.  GCC and MSVC link each application: the startup project's is
// what a run configuration without a tool runs.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildStartupProject(void)
{
	CVcxSolution			cSolution;
	CBuildConfiguration		cConfiguration;
	CBuildConfiguration		cGCC;
	CBuildConfiguration		cMSVC;
	CSolutionBuild			cBuild;
	CArrayChars				aszLines;
	CArrayBuildProjects		asProjects;
	CChars					szPath;
	CChars					szExpected;
	CFileUtil				cFileUtil;
	int						i;

	cSolution.Init();
	AssertTrue(cSolution.Read("Input" _FS_ "Workspace" _FS_ "Tools" _FS_ "Tools.sln"));
	cConfiguration.Init("Release|HCP65C816", BT_W65C816, "Release|Win32");
	cBuild.Init();
	aszLines.Init();

	cBuild.Start(&cSolution, &cConfiguration, "Output" _FS_ "StartupSecond", TEST_BUILD_LIBC65, &aszLines, "Second");
	for (i = 0; (i < 60000) && cBuild.Poll(&aszLines); i++)
	{
		ThreadSleep(10);
	}
	AssertInt(BS_Succeeded, cBuild.GetState());
	AssertString("Second", cBuild.GetBuild()->GetStartupProject());
	AssertTrue(TestBuildHasLine(&aszLines, "Second: Release|Win32"));
	AssertTrue(TestBuildHasLine(&aszLines, "Shared: Release|Win32"));
	AssertFalse(TestBuildHasLine(&aszLines, "First: Release|Win32"));
	AssertFalse(TestBuildHasLine(&aszLines, "First.cpp"));

	//Every project it builds, and those of them that go into one program.
	asProjects.Init();
	cBuild.GetBuild()->GetProjects(&asProjects);
	AssertSize(3, asProjects.NumElements());
	AssertFalse(asProjects.Get(0)->bLibrary);
	AssertTrue(asProjects.Get(2)->bLibrary);
	cBuild.GetBuild()->GetProjects(&asProjects, true);
	AssertSize(2, asProjects.NumElements());
	AssertString("Second", asProjects.Get(0)->pcProject->GetName());
	AssertString("Shared", asProjects.Get(1)->pcProject->GetName());
	asProjects.Kill();

	//Told of no startup project it builds both applications, as it always did.
	aszLines.ReInit();
	cBuild.Start(&cSolution, &cConfiguration, "Output" _FS_ "StartupNone", TEST_BUILD_LIBC65, &aszLines);
	for (i = 0; (i < 60000) && cBuild.Poll(&aszLines); i++)
	{
		ThreadSleep(10);
	}
	AssertString("", cBuild.GetBuild()->GetStartupProject());
	AssertTrue(TestBuildHasLine(&aszLines, "First: Release|Win32"));
	AssertTrue(TestBuildHasLine(&aszLines, "Second: Release|Win32"));

	//Where GCC links an application.
	cGCC.Init("Release|GCC-x64", BT_GCC, "Release|Win32");
	szExpected.Init();
	CBuild::GetDirectory("Output" _FS_ "Root", &cGCC, "Output", &szExpected);
	cFileUtil.FullPath(&szExpected);
	cFileUtil.AppendToPath(&szExpected, "Second");
	szPath.Init();
	CGCCBuild::GetExecutablePath("Output" _FS_ "Root", &cGCC, "Second", &szPath);
	AssertString(szExpected.Text(), szPath.Text());
	AssertTrue(strstr(szPath.Text(), "GCC") != NULL);
	cGCC.Kill();

	//Where MSVC does: Visual Studio's folder for Win32, as the project says none.  Not in a configuration it hasn't.
	cMSVC.Init("Release|Win32", BT_MSVC, "Release|Win32");
	AssertTrue(CMSVCBuild::GetExecutablePath(&cSolution, &cMSVC, cSolution.GetProject(1), &szPath));
	szExpected.Set("Input" _FS_ "Workspace" _FS_ "Tools" _FS_ "Release" _FS_ "Second.exe");
	cFileUtil.FullPath(&szExpected);
	AssertString(szExpected.Text(), szPath.Text());
	cMSVC.Kill();
	cMSVC.Init("Debug|x64", BT_MSVC, "Debug|x64");
	AssertFalse(CMSVCBuild::GetExecutablePath(&cSolution, &cMSVC, cSolution.GetProject(1), &szPath));
	cMSVC.Kill();
	szPath.Kill();
	szExpected.Kill();

	aszLines.Kill();
	cBuild.Kill();
	cConfiguration.Kill();
	cSolution.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of Sum and Cold the build put on a page of their own, from its
// listing: an aligned prologue's "sbc" then "and 0xFF00" in the function's
// code (main's frame is aligned too, and a multiply has "and 0xFF00" of
// its own); -1 if it isn't there.
//
//////////////////////////////////////////////////////////////////////////
int TestBuildAlignedFrames(const char* szRoot)
{
	CTextFile	cFile;
	CChars		szListing;
	const char*	sz;
	const char*	szLine;
	const char*	szFunction;
	int			iAligned;

	szListing.Init("Output" _FS_);
	szListing.Append(szRoot);
	szListing.Append(_FS_ "Listing" _FS_ "HCP65C816" _FS_ "Release" _FS_ "Profiled" _FS_ "Profiled.lst");
	cFile.Init();
	iAligned = -1;
	if (cFile.Read(szListing.Text()))
	{
		iAligned = 0;
		for (sz = strstr(cFile.Text(), "\tand 0xFF00"); sz; sz = strstr(sz + 1, "\tand 0xFF00"))
		{
			//The line before it, and the label of the function it is in (not a line's __dbg label).
			for (szLine = sz; (szLine > cFile.Text()) && (szLine[-1] == '\t'); szLine--)
			{
			}
			for (szLine = szLine - 1; (szLine > cFile.Text()) && (szLine[-1] != '\n'); szLine--)
			{
			}
			if (strncmp(szLine, "\t\tsbc ", 6) != 0)
			{
				continue;
			}
			for (szFunction = szLine; (szFunction > cFile.Text()) && !((szFunction[-1] == '\n') && (szFunction[0] == '_') && (szFunction[1] != '_')); szFunction--)
			{
			}
			if ((strncmp(szFunction, "_Sum__", 6) == 0) || (strncmp(szFunction, "_Cold__", 7) == 0))
			{
				iAligned++;
			}
		}
	}
	cFile.Kill();
	szListing.Kill();
	return iAligned;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes a profile beside the copy of Profiled: Cold measured called once
// with few direct page accesses (with a fingerprint other than its code's
// when bStale), Sum many.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildWriteProfile(bool bStale)
{
	CTextFile	cFile;

	cFile.Init(bStale ?
		"cycles 1000\nfunction _Cold__FPii 3 1 0 1 0 0\nfunction _Sum__FPiii 100000 5 0 0 0 0\n" :
		"cycles 1000\nfunction _Cold__FPii 3 1 0 0 0 0\nfunction _Sum__FPiii 100000 5 0 0 0 0\n");
	AssertTrue(cFile.Write("Output" _FS_ "Profiled" _FS_ "Profiled.Release-HCP65C816.profile"));
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A W65C816 build is given the profile beside its startup project,
// <project>.<configuration>.profile (NextIDEWork.txt item 17, step 5):
// without one Sum's and Cold's loops put both their frames on a page; with
// one that measured Cold called once with few accesses, only Sum's, and
// the build says which profile it used.  -no-profile (SetNoProfile) and
// UseProfile false build without it; a function whose code changed since
// (another fingerprint) is built as without one.  The 65C64's build isn't
// given it.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildHCP65Profile(void)
{
	CVcxSolution			cSolution;
	CBuildConfiguration		cConfiguration;
	CBuildConfiguration		c65C64;
	CSolutionBuild			cBuild;
	CArrayChars				aszLines;
	CFileUtil				cFileUtil;
	CChars					szProfile;

	cFileUtil.RemoveDir("Output" _FS_ "Profiled");
	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "Profiled", "Output" _FS_ "Profiled"));
	cSolution.Init();
	AssertTrue(cSolution.ReadProject("Output" _FS_ "Profiled" _FS_ "Profiled.vcxproj"));
	cConfiguration.Init("Release|HCP65C816", BT_W65C816, "Release|Win32");
	cBuild.Init();
	aszLines.Init();

	szProfile.Init();
	CHCP65Build::GetProfileFile(cSolution.GetProject(0)->GetProject(), &cConfiguration, &szProfile);
	AssertTrue(TestBuildEndsWith(szProfile.Text(), _FS_ "Profiled.Release-HCP65C816.profile"));
	szProfile.Kill();

	AssertInt(BS_Succeeded, TestBuildProject(&cBuild, &cSolution, &cConfiguration, "ProfiledNone", &aszLines));
	AssertFalse(TestBuildHasLine(&aszLines, "Profile:"));
	AssertInt(2, TestBuildAlignedFrames("ProfiledNone"));

	TestBuildWriteProfile(false);
	aszLines.ReInit();
	AssertInt(BS_Succeeded, TestBuildProject(&cBuild, &cSolution, &cConfiguration, "ProfiledUsed", &aszLines));
	AssertTrue(TestBuildHasLine(&aszLines, "Profile: Profiled.Release-HCP65C816.profile"));
	AssertInt(1, TestBuildAlignedFrames("ProfiledUsed"));

	aszLines.ReInit();
	cBuild.SetNoProfile(true);
	AssertInt(BS_Succeeded, TestBuildProject(&cBuild, &cSolution, &cConfiguration, "ProfiledNoProfile", &aszLines));
	AssertFalse(TestBuildHasLine(&aszLines, "Profile:"));
	AssertInt(2, TestBuildAlignedFrames("ProfiledNoProfile"));
	cBuild.SetNoProfile(false);

	aszLines.ReInit();
	cConfiguration.SetUseProfile(false);
	AssertInt(BS_Succeeded, TestBuildProject(&cBuild, &cSolution, &cConfiguration, "ProfiledUnused", &aszLines));
	AssertFalse(TestBuildHasLine(&aszLines, "Profile:"));
	AssertInt(2, TestBuildAlignedFrames("ProfiledUnused"));
	cConfiguration.SetUseProfile(true);

	TestBuildWriteProfile(true);
	aszLines.ReInit();
	AssertInt(BS_Succeeded, TestBuildProject(&cBuild, &cSolution, &cConfiguration, "ProfiledStale", &aszLines));
	AssertTrue(TestBuildHasLine(&aszLines, "Profile: Profiled.Release-HCP65C816.profile"));
	AssertInt(2, TestBuildAlignedFrames("ProfiledStale"));

	c65C64.Init("Release|HCP65C64", BT_65C64, "Release|Win32");
	aszLines.ReInit();
	AssertInt(BS_Succeeded, TestBuildProject(&cBuild, &cSolution, &c65C64, "Profiled65C64", &aszLines));
	AssertFalse(TestBuildHasLine(&aszLines, "Profile:"));
	c65C64.Kill();

	aszLines.Kill();
	cBuild.Kill();
	cConfiguration.Kill();
	cSolution.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBuild(void)
{
	BeginTests();

	TestBuildHCP65();
	TestBuildHCP65MachineDefine();
	TestBuildHCP65Runtime();
	TestBuildHCP65UnitsDirectory();
	TestBuildHCP65Profile();
	TestBuildHCP65Cancel();
	TestBuildMakefileCancel();
	TestBuildBeside();
	TestBuildBesideFails();
	TestBuildBesideCancel();
	TestBuildStartupProject();
#ifdef _WIN32
	TestBuildMSVC();
#endif // _WIN32
#ifdef LINUX_GNU
	TestBuildGCC();
	TestBuildGCCRelease();
	TestBuildGCCUpToDate();
	TestBuildGCCConfiguration();
	TestBuildExcludedFromBuild();
	TestBuildHCP65Sources();
	TestBuildMakefile();
#else
	TestBuildGCCNotLinux();
#endif // LINUX_GNU

	TestStatistics();
}

