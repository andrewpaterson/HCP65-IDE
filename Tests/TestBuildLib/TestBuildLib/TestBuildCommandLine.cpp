#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/MemoryDrive.h"
#include "BaseLib/FatFormat.h"
#include "BaseLib/FatImageFile.h"
#include "BuildLib/Build.h"
#include "BuildLib/BuildWorkspace.h"
#include "BuildLib/BuildCommandLine.h"
#include "TestLib/Assert.h"


bool TestBuildEndsWith(const char* szText, const char* szEnd);


#define TEST_COMMAND_LINE_LIBC65	".." _FS_ ".." _FS_ ".." _FS_ ".." _FS_ "HCP65" _FS_ "Libraries" _FS_ "Libc65"
#define TEST_COMMAND_LINE_OUTPUT	"Output" _FS_ "CommandLine"
#define TEST_COMMAND_LINE_LIBRARIES	".." _FS_ ".." _FS_ ".." _FS_ ".." _FS_ "CommonLibraries" _FS_ "Libraries"


//The command line with the lines it writes kept, not printed.
class CTestBuildCommandLine : public CBuildCommandLine
{
public:
	CArrayChars	maszLines;

	void Init(void)
	{
		CBuildCommandLine::Init();
		maszLines.Init();
	}

	void Kill(void) override
	{
		maszLines.Kill();
		CBuildCommandLine::Kill();
	}

	bool HasLine(const char* szText)
	{
		size	i;

		for (i = 0; i < maszLines.NumElements(); i++)
		{
			if (strstr(maszLines.GetText(i), szText))
			{
				return true;
			}
		}
		return false;
	}

	size FindLine(const char* szText)
	{
		size	i;

		for (i = 0; i < maszLines.NumElements(); i++)
		{
			if (strstr(maszLines.GetText(i), szText))
			{
				return i;
			}
		}
		return MAX_SIZE;
	}

	char* GetLastLine(void)
	{
		return (maszLines.NumElements() > 0) ? maszLines.GetText(maszLines.NumElements() - 1) : (char*)"";
	}

	bool OpenAndPutOnCard(const char* szFile, CBuildConfiguration* pcConfiguration)
	{
		return mcWorkspace.Open(szFile) && (mcWorkspace.NumSolutions() == 1) && PutOnCard(0, pcConfiguration);
	}

protected:
	void WriteLine(const char* szLine) override
	{
		maszLines.Add(szLine);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Options start with - or --, any case; -config and -libc65 take the
// next argument.  One file, and an unknown option or a missing value is
// refused, saying why.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLineParse(void)
{
	CTestBuildCommandLine	cCommandLine;

	const char* aszGood[] = { "hcp65build", "--CONFIG", "Release|HCP65C816", "Program.sln", "-card", "-quiet", "-libc65", "Lib" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(8, aszGood));
	AssertString("Program.sln", cCommandLine.GetFile());
	AssertString("Release|HCP65C816", cCommandLine.GetConfiguration());
	AssertString("Lib", cCommandLine.GetLibc65());
	AssertTrue(cCommandLine.IsCard());
	AssertTrue(cCommandLine.IsQuiet());
	AssertFalse(cCommandLine.IsHelp());
	AssertSize(0, cCommandLine.maszLines.NumElements());
	cCommandLine.Kill();

	const char* aszPlain[] = { "hcp65build", "Program.sln" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(2, aszPlain));
	AssertString("", cCommandLine.GetConfiguration());
	AssertFalse(cCommandLine.IsCard());
	AssertFalse(cCommandLine.IsQuiet());
	cCommandLine.Kill();

	const char* aszHelp[] = { "hcp65build", "-help" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(2, aszHelp));
	AssertTrue(cCommandLine.IsHelp());
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("-config"));
	cCommandLine.Kill();

	const char* aszNone[] = { "hcp65build" };
	cCommandLine.Init();
	AssertFalse(cCommandLine.Parse(1, aszNone));
	AssertString("No solution, project, configurations or workspace to build.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	const char* aszTwo[] = { "hcp65build", "A.sln", "B.sln" };
	cCommandLine.Init();
	AssertFalse(cCommandLine.Parse(3, aszTwo));
	AssertString("Only one file can be built: A.sln and B.sln.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	const char* aszUnknown[] = { "hcp65build", "A.sln", "-fast" };
	cCommandLine.Init();
	AssertFalse(cCommandLine.Parse(3, aszUnknown));
	AssertString("Unknown option -fast.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	const char* aszStartup[] = { "hcp65build", "A.sln", "-startup", "Second", "-config", "Release|HCP65C816" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(6, aszStartup));
	AssertString("Second", cCommandLine.GetStartupProject());
	AssertString("Release|HCP65C816", cCommandLine.GetConfiguration());
	cCommandLine.Kill();

	const char* aszNoStartup[] = { "hcp65build", "A.sln", "-startup" };
	cCommandLine.Init();
	AssertFalse(cCommandLine.Parse(3, aszNoStartup));
	AssertString("Option -startup needs a value.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	//-startup must name an application of a solution built: a library isn't one.
	const char* aszBadStartup[] = { "hcp65build", "Input" _FS_ "Workspace" _FS_ "Tools" _FS_ "Tools.sln", "-startup", "Shared", "-libc65", TEST_COMMAND_LINE_LIBC65 };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(6, aszBadStartup));
	AssertInt(BUILD_EXIT_USAGE, cCommandLine.Run(NULL));
	AssertString("No solution has an application called Shared to be its startup project.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	const char* aszMissing[] = { "hcp65build", "A.sln", "-config" };
	cCommandLine.Init();
	AssertFalse(cCommandLine.Parse(3, aszMissing));
	AssertString("Option -config needs a value.", cCommandLine.GetLastLine());
	cCommandLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// -quiet leaves out the lines that only say how the build is going.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLineProgress(void)
{
	AssertTrue(CBuildCommandLine::IsProgressLine("Maths.cpp (12/40)"));
	AssertTrue(CBuildCommandLine::IsProgressLine("CalculatorError.cpp (17/781)"));
	AssertTrue(CBuildCommandLine::IsProgressLine("ErrorHandler.cpp (compiled again)"));
	AssertTrue(CBuildCommandLine::IsProgressLine("Tiny: Debug|Win32"));
	AssertTrue(CBuildCommandLine::IsProgressLine("Segment $010000, 512 bytes."));

	AssertFalse(CBuildCommandLine::IsProgressLine("stdlib.cpp (8, 10): Could not include file \"BaseLib/TrueMallocator.h\""));
	AssertFalse(CBuildCommandLine::IsProgressLine("Objects.cpp (606, 26): Warning: Loop counter narrower than its bound. [i]"));
	AssertFalse(CBuildCommandLine::IsProgressLine("Debug|HCP65C816 build failed."));
	AssertFalse(CBuildCommandLine::IsProgressLine("Wrote 512 bytes to Output\\HCP65C816\\Debug\\p.exe."));
	AssertFalse(CBuildCommandLine::IsProgressLine("Missing symbol (in Main.cpp)"));
	AssertFalse(CBuildCommandLine::IsProgressLine("Ratio (1/)"));
	AssertFalse(CBuildCommandLine::IsProgressLine(""));
}


//////////////////////////////////////////////////////////////////////////
//
// Libc65 is found in a directory above the one given.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLineFindLibc65(void)
{
	CFileUtil	cFileUtil;
	CChars		szFound;
	CChars		szExpected;

	szFound.Init();
	AssertTrue(CBuildCommandLine::FindLibc65("Input" _FS_ "Tiny", &szFound));
	szExpected.Init(TEST_COMMAND_LINE_LIBC65);
	cFileUtil.FullPath(&szExpected);
	AssertString(szExpected.Text(), szFound.Text());
	szExpected.Kill();
	szFound.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Tiny (copied, so its output goes in Output) built from the command
// line: its first HCP65 configuration (a project by itself, so Debug|HCP65C816
// of the defaults) without -config, or the one named; Broken fails; a
// file or configuration that isn't there is a usage error.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLineRun(void)
{
	CTestBuildCommandLine	cCommandLine;
	CFileUtil				cFileUtil;
	CTextFile				cFile;
	CChars					szLibc65;

	cFileUtil.RemoveDir(TEST_COMMAND_LINE_OUTPUT);
	AssertTrue(cFileUtil.TouchDir(TEST_COMMAND_LINE_OUTPUT));
	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "Tiny", TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny"));
	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "Broken", TEST_COMMAND_LINE_OUTPUT _FS_ "Broken"));

	const char* aszDefault[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny" _FS_ "Tiny.vcxproj", "-libc65", TEST_COMMAND_LINE_LIBC65 };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(4, aszDefault));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertString("Debug|HCP65C816", cCommandLine.GetConfiguration());
	AssertTrue(cCommandLine.HasLine("Tiny: Debug|Win32"));
	AssertString("Debug|HCP65C816 build succeeded.", cCommandLine.GetLastLine());
	AssertTrue(cFileUtil.Exists(TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny" _FS_ "Listing" _FS_ "HCP65C816" _FS_ "Debug" _FS_ "Tiny" _FS_ "Maths.lst"));
	AssertString("", cCommandLine.GetLayouts());
	cCommandLine.Kill();

	const char* aszNoLayouts[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny" _FS_ "Tiny.vcxproj", "-layouts" };
	cCommandLine.Init();
	AssertFalse(cCommandLine.Parse(3, aszNoLayouts));
	AssertString("Option -layouts needs a value.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	//No -libc65 and a tool directory without Libc65 above it: it is found above the file.
	const char* aszFound[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny" _FS_ "Tiny.vcxproj" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(2, aszFound));
#ifdef _WIN32
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run("C:\\"));
#else
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run("/"));
#endif
	szLibc65.Init(TEST_COMMAND_LINE_LIBC65);
	cFileUtil.FullPath(&szLibc65);
	AssertString(szLibc65.Text(), cCommandLine.GetLibc65());
	szLibc65.Kill();
	cCommandLine.Kill();

	const char* aszQuiet[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny" _FS_ "Tiny.vcxproj", "-config", "Debug|HCP65C64", "-quiet", "-libc65", TEST_COMMAND_LINE_LIBC65 };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(7, aszQuiet));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertFalse(cCommandLine.HasLine("Tiny: Debug|Win32"));
	AssertString("Debug|HCP65C64 build succeeded.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	const char* aszBroken[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Broken" _FS_ "Broken.vcxproj", "-quiet", "-libc65", TEST_COMMAND_LINE_LIBC65 };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(5, aszBroken));
	AssertInt(BUILD_EXIT_FAILED, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("Broken.cpp"));
	AssertString("Debug|HCP65C816 build failed.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	const char* aszConfiguration[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny" _FS_ "Tiny.vcxproj", "-config", "Fast|HCP65C816", "-libc65", TEST_COMMAND_LINE_LIBC65 };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(6, aszConfiguration));
	AssertInt(BUILD_EXIT_USAGE, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("No configuration Fast|HCP65C816. There are: \"Debug|Win32\""));
	cCommandLine.Kill();

	const char* aszMissing[] = { "hcp65build", "Nothing.sln" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(2, aszMissing));
	AssertInt(BUILD_EXIT_USAGE, cCommandLine.Run(NULL));
	AssertString("Could not find Nothing.sln.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	//A solution's build configurations were once a file beside it, which isn't read any more (the user's ruling): given
	//one, it says so; and a build of a solution that still has one says so and goes on.
	cFile.Init("<BuildConfigurations>\n</BuildConfigurations>\n");
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny" _FS_ "Tiny.hcp65build"));
	cFile.Kill();
	const char* aszOldFile[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny" _FS_ "Tiny.hcp65build" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(2, aszOldFile));
	AssertInt(BUILD_EXIT_USAGE, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("Tiny.hcp65build isn't read any more: a solution's build configurations are its own"));
	cCommandLine.Kill();
	const char* aszWithOldFile[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny" _FS_ "Tiny.vcxproj", "-libc65", TEST_COMMAND_LINE_LIBC65 };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(4, aszWithOldFile));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("Tiny.hcp65build isn't read any more: a solution's build configurations are its own, its projects say"));
	cFileUtil.Delete(TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny" _FS_ "Tiny.hcp65build");
	cCommandLine.Kill();

	const char* aszLibc65[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny" _FS_ "Tiny.vcxproj", "-libc65", "NoLibc65" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(4, aszLibc65));
	AssertInt(BUILD_EXIT_USAGE, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("Libc65 isn't at "));
	cCommandLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the command line given parses, with the last line it wrote if
// it doesn't.
//
//////////////////////////////////////////////////////////////////////////
static bool TestBuildCommandLineParses(int iArgc, const char** aszArgv, CChars* pszLastLine)
{
	CTestBuildCommandLine	cCommandLine;
	bool					bResult;

	cCommandLine.Init();
	bResult = cCommandLine.Parse(iArgc, aszArgv);
	pszLastLine->Set(cCommandLine.GetLastLine());
	cCommandLine.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two listings are the same but for when they were compiled (the
// .fingerprint lines).
//
//////////////////////////////////////////////////////////////////////////
static bool TestBuildSameListing(const char* szListing1, const char* szListing2)
{
	CTextFile	cFile1;
	CTextFile	cFile2;
	CChars		szText1;
	CChars		szText2;
	CArrayChars	aszLines1;
	CArrayChars	aszLines2;
	size		i;
	size		j;
	bool		bResult;

	cFile1.Init();
	cFile2.Init();
	bResult = cFile1.Read(szListing1) && cFile2.Read(szListing2);
	if (bResult)
	{
		szText1.Init(cFile1.Text());
		szText2.Init(cFile2.Text());
		aszLines1.Init();
		aszLines2.Init();
		szText1.Split(&aszLines1, '\n');
		szText2.Split(&aszLines2, '\n');
		for (i = 0, j = 0; bResult && ((i < aszLines1.NumElements()) || (j < aszLines2.NumElements())); i++, j++)
		{
			while ((i < aszLines1.NumElements()) && strstr(aszLines1.GetText(i), ".fingerprint"))
			{
				i++;
			}
			while ((j < aszLines2.NumElements()) && strstr(aszLines2.GetText(j), ".fingerprint"))
			{
				j++;
			}
			if ((i < aszLines1.NumElements()) != (j < aszLines2.NumElements()))
			{
				bResult = false;
			}
			else if (i < aszLines1.NumElements())
			{
				bResult = strcmp(aszLines1.GetText(i), aszLines2.GetText(j)) == 0;
			}
		}
		aszLines2.Kill();
		aszLines1.Kill();
		szText2.Kill();
		szText1.Kill();
	}
	cFile2.Kill();
	cFile1.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Numbers are decimal, 0x or $ hexadecimal.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLinePlainNumbers(void)
{
	int64	iValue;
	uint32	uiValue;

	AssertTrue(BuildParseNumber("16", &iValue));
	AssertLong(16, iValue);
	AssertTrue(BuildParseNumber("0x180000", &iValue));
	AssertLong(0x180000, iValue);
	AssertTrue(BuildParseNumber("$FF", &iValue));
	AssertLong(0xFF, iValue);
	AssertFalse(BuildParseNumber("", &iValue));
	AssertFalse(BuildParseNumber("$", &iValue));
	AssertFalse(BuildParseNumber("12a", &iValue));
	AssertTrue(BuildParseUint32("$FFFFFFFF", &uiValue));
	AssertIntHex(0xFFFFFFFF, uiValue);
	AssertFalse(BuildParseUint32("-1", &uiValue));
	AssertFalse(BuildParseUint32("0x100000000", &uiValue));
}


//////////////////////////////////////////////////////////////////////////
//
// A plain command line as one PowerShell command: what PowerShell would
// read as something else (@ splatting, a comma's array, a space) is in
// single quotes, a single quote in it doubled.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLinePlainPowerShell(void)
{
	CArrayChars	aszArguments;
	CChars		szLine;

	aszArguments.Init();
	aszArguments.Add("-D");
	aszArguments.Add("A=1");
	aszArguments.Add("-I+");
	aszArguments.Add("..\\Libraries");
	aszArguments.Add("@Base Lib.units");
	aszArguments.Add("0,0x80,0");
	aszArguments.Add("it's");
	szLine.Init();
	CBuildPlain::MakePowerShellLine("D:\\Tools\\hcp65build.exe", &aszArguments, &szLine);
	AssertString("& D:\\Tools\\hcp65build.exe -D A=1 -I+ ..\\Libraries '@Base Lib.units' '0,0x80,0' 'it''s'", szLine.Text());
	CBuildPlain::MakePowerShellLine("C:\\Program Files\\hcp65build.exe", &aszArguments, &szLine);
	AssertTrue(szLine.StartsWith("& 'C:\\Program Files\\hcp65build.exe' -D"));
	szLine.Kill();
	aszArguments.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A plain command line: projects and their sources, include directories
// for every unit or for a project, defines, the program and @files.
// What doesn't go together is refused, saying why.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLinePlainParse(void)
{
	CTestBuildCommandLine	cCommandLine;
	CBuildConfiguration		cConfiguration;
	CHCP65BuildDescription*	pcDescription;
	CHCP65BuildProject*		pcProject;
	CTextFile				cFile;
	CChars					szLine;
	CChars					szError;

	const char* aszPlain[] = { "hcp65build", "-I", "Everyone", "-program", "Main", "-dir", "Main", "-I+", "Inc", "-D", "MAIN=1", "Main.cpp", "Other.asm",
							   "-lib", "Lib", "Lib.cpp", "-exe", "main.exe", "-entry", "Start", "-limit", "$200000", "-symbol", "UserHeapSize=0x20000", "-nofloats" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(25, aszPlain));
	AssertTrue(cCommandLine.IsPlain());
	pcDescription = cCommandLine.GetPlain()->GetDescription();
	AssertSize(1, pcDescription->mcIncludes.NumIncludes());
	AssertString("Everyone", pcDescription->mcIncludes.GetDirectory(0));
	AssertFalse(pcDescription->mcIncludes.HasSubDirectories(0));
	AssertSize(2, pcDescription->NumProjects());
	pcProject = pcDescription->GetProject(0);
	AssertString("Main", pcProject->mszName.Text());
	AssertString("Main", pcProject->mszDirectory.Text());
	AssertFalse(pcProject->mbLibrary);
	AssertSize(1, pcProject->mcIncludes.NumIncludes());
	AssertString("Inc", pcProject->mcIncludes.GetDirectory(0));
	AssertTrue(pcProject->mcIncludes.HasSubDirectories(0));
	AssertSize(1, pcProject->maszDefines.NumElements());
	AssertString("MAIN=1", pcProject->maszDefines.GetText(0));
	AssertSize(2, pcProject->maszSources.NumElements());
	AssertString("Other.asm", pcProject->maszSources.GetText(1));
	pcProject = pcDescription->GetProject(1);
	AssertString("Lib", pcProject->mszName.Text());
	AssertString(".", pcProject->mszDirectory.Text());
	AssertTrue(pcProject->mbLibrary);

	szError.Init();
	AssertTrue(cCommandLine.GetPlain()->MakeConfiguration(&cConfiguration, &szError));
	AssertString("Plain|HCP65C816", cConfiguration.GetName());
	AssertTrue(cConfiguration.IsNoFloats());
	AssertTrue(cConfiguration.IsMathTables());
	AssertFalse(cConfiguration.IsPreferSize());
	AssertTrue(cConfiguration.IsWarnMissingOverride());
	AssertFalse(cConfiguration.IsExceptions());
	AssertFalse(cConfiguration.IsKeepUnusedObjects());
	AssertFalse(cConfiguration.IsWarnStringToPointer());
	AssertFalse(cConfiguration.IsWarnNarrowing());
	AssertFalse(cConfiguration.IsMultiWordCasts());
	AssertFalse(cConfiguration.IsCConversions());
	AssertFalse(cConfiguration.IsDebug());
	AssertString("", cConfiguration.GetUnoptimised());
	AssertTrue(cConfiguration.HasExecutable());
	AssertFalse(cConfiguration.HasImage());
	AssertString("main.exe", cConfiguration.GetExecutable()->GetFile());
	AssertString("Start", cConfiguration.GetExecutable()->GetEntry());
	AssertIntHex(0x200000, cConfiguration.GetExecutable()->GetLimit());
	AssertSize(1, cConfiguration.GetExecutable()->NumSymbols());
	AssertString("UserHeapSize", cConfiguration.GetExecutable()->GetSymbolName(0));
	AssertLongLongIntHex(0x20000, cConfiguration.GetExecutable()->GetSymbolValue(0));
	cConfiguration.Kill();
	szError.Kill();
	cCommandLine.Kill();

	//An image, for the 65C64.
	const char* aszImage[] = { "hcp65build", "-target", "65C64", "-program", "Rom", "Rom.cpp", "-image", "k.rom", "-size", "0x100", "-fill", "0", "-load", "$8000", "-text", "0x40000", "-region", "0,0x80,0", "-region", "0x100,0x180,0x80", "-no-mathtables", "-prefer-size", "-no-override-warning", "-exceptions", "-keep-unused-objects", "-warn-string-to-pointer", "-warn-narrowing", "-multi-word-casts", "-c-conversions", "-debug", "-unoptimised", "Rom", "-unoptimised", "Lib" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(34, aszImage));
	szError.Init();
	AssertTrue(cCommandLine.GetPlain()->MakeConfiguration(&cConfiguration, &szError));
	AssertString("Plain|HCP65C64", cConfiguration.GetName());
	AssertFalse(cConfiguration.IsMathTables());
	AssertTrue(cConfiguration.IsPreferSize());
	AssertFalse(cConfiguration.IsWarnMissingOverride());
	AssertTrue(cConfiguration.IsExceptions());
	AssertTrue(cConfiguration.IsKeepUnusedObjects());
	AssertTrue(cConfiguration.IsWarnStringToPointer());
	AssertTrue(cConfiguration.IsWarnNarrowing());
	AssertTrue(cConfiguration.IsMultiWordCasts());
	AssertTrue(cConfiguration.IsCConversions());
	AssertTrue(cConfiguration.IsDebug());
	AssertString("Rom, Lib", cConfiguration.GetUnoptimised());
	AssertTrue(cConfiguration.HasImage());
	AssertString("k.rom", cConfiguration.GetImage()->GetFile());
	AssertIntHex(0x100, cConfiguration.GetImage()->GetSize());
	AssertIntHex(0, cConfiguration.GetImage()->GetFill());
	AssertIntHex(0x8000, cConfiguration.GetImage()->GetLoad());
	AssertIntHex(0x40000, cConfiguration.GetImage()->GetText());
	AssertSize(2, cConfiguration.GetImage()->NumRegions());
	AssertIntHex(0x100, cConfiguration.GetImage()->GetRegion(1)->uiStart);
	AssertIntHex(0x80, cConfiguration.GetImage()->GetRegion(1)->uiOffset);
	AssertFalse(cConfiguration.GetImage()->HasLate());
	cConfiguration.Kill();
	szError.Kill();
	cCommandLine.Kill();

	//An image with late code (the kernal's OS2.SYS).
	const char* aszLate[] = { "hcp65build", "-program", "OS", "Kernal.cpp", "-image", "OS.SYS", "-size", "0x30100", "-region", "0xFF00,0x40000,0", "-late", "OS2.SYS,0x70000,0x7F000", "-late-entry", "_KernalLate", "-late-entry", "_KernalCopCall" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(16, aszLate));
	szError.Init();
	AssertTrue(cCommandLine.GetPlain()->MakeConfiguration(&cConfiguration, &szError));
	AssertTrue(cConfiguration.GetImage()->HasLate());
	AssertString("OS2.SYS", cConfiguration.GetImage()->GetLateFile());
	AssertIntHex(0x70000, cConfiguration.GetImage()->GetLateStart());
	AssertIntHex(0x7F000, cConfiguration.GetImage()->GetLateEnd());
	AssertSize(2, cConfiguration.GetImage()->NumLateEntries());
	AssertString("_KernalCopCall", cConfiguration.GetImage()->GetLateEntry(1));
	AssertFalse(cConfiguration.GetImage()->HasSeldom());
	cConfiguration.Kill();
	szError.Kill();
	cCommandLine.Kill();

	//An image with seldom code (the kernal's OS3.SYS).
	const char* aszSeldom[] = { "hcp65build", "-program", "OS", "Kernal.cpp", "-image", "OS.SYS", "-size", "0x30100", "-region", "0xFF00,0x40000,0", "-seldom", "OS3.SYS", "-seldom-entry", "_KernalCallProgram", "-seldom-forbidden", "_KernalIrqDispatch", "-seldom-forbidden", "_gauiKernalExports" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(18, aszSeldom));
	szError.Init();
	AssertTrue(cCommandLine.GetPlain()->MakeConfiguration(&cConfiguration, &szError));
	AssertTrue(cConfiguration.GetImage()->HasSeldom());
	AssertString("OS3.SYS", cConfiguration.GetImage()->GetSeldomFile());
	AssertSize(1, cConfiguration.GetImage()->NumSeldomEntries());
	AssertString("_KernalCallProgram", cConfiguration.GetImage()->GetSeldomEntry(0));
	AssertSize(2, cConfiguration.GetImage()->NumSeldomForbidden());
	AssertString("_gauiKernalExports", cConfiguration.GetImage()->GetSeldomForbidden(1));
	cConfiguration.Kill();
	szError.Kill();
	cCommandLine.Kill();

	//A module (a driver), linked to be put anywhere.
	const char* aszModule[] = { "hcp65build", "-program", "Driver", "Driver.cpp", "-module", "UART.DRV", "-entry", "_KernalCreateDriver", "-limit", "0x20000", "-nofloats", "-no-mathtables" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(12, aszModule));
	szError.Init();
	AssertTrue(cCommandLine.GetPlain()->MakeConfiguration(&cConfiguration, &szError));
	AssertTrue(cConfiguration.HasModule());
	AssertFalse(cConfiguration.HasExecutable());
	AssertTrue(cConfiguration.IsLinked());
	AssertString("UART.DRV", cConfiguration.GetModule()->GetFile());
	AssertString("UART.DRV", cConfiguration.GetProgramFile());
	AssertString("_KernalCreateDriver", cConfiguration.GetModule()->GetEntry());
	AssertIntHex(0x20000, cConfiguration.GetProgramLimit());
	cConfiguration.Kill();
	szError.Kill();
	cCommandLine.Kill();

	//A coprocessor program, linked into the coprocessor's own 1MB.
	const char* aszCoprocessor[] = { "hcp65build", "-program", "Matrix", "Matrix.cpp", "-coprocessor", "matrix.cop", "-entry", "CoprocStart", "-limit", "0x100000", "-no-mathtables" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(11, aszCoprocessor));
	szError.Init();
	AssertTrue(cCommandLine.GetPlain()->MakeConfiguration(&cConfiguration, &szError));
	AssertTrue(cConfiguration.HasCoprocessor());
	AssertFalse(cConfiguration.HasModule());
	AssertInt(BP_Coprocessor, cConfiguration.GetProgram());
	AssertTrue(cConfiguration.IsLinked());
	AssertString("matrix.cop", cConfiguration.GetCoprocessor()->GetFile());
	AssertString("matrix.cop", cConfiguration.GetProgramFile());
	AssertString("CoprocStart", cConfiguration.GetCoprocessor()->GetEntry());
	AssertIntHex(0x100000, cConfiguration.GetProgramLimit());
	cConfiguration.Kill();
	szError.Kill();
	cCommandLine.Kill();

	//Arguments from files, which read others; blank lines and # lines are skipped.
	cFile.Init("# The program\n\n-program\nFromFile\n@" TEST_COMMAND_LINE_OUTPUT _FS_ "Sources.args\n");
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Main.args"));
	cFile.Kill();
	cFile.Init("A.cpp\r\n  B.cpp  \r\n");
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Sources.args"));
	cFile.Kill();
	const char* aszFile[] = { "hcp65build", "@" TEST_COMMAND_LINE_OUTPUT _FS_ "Main.args", "-quiet" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(3, aszFile));
	AssertTrue(cCommandLine.IsPlain());
	AssertTrue(cCommandLine.IsQuiet());
	pcProject = cCommandLine.GetPlain()->GetDescription()->GetProject(0);
	AssertString("FromFile", pcProject->mszName.Text());
	AssertSize(2, pcProject->maszSources.NumElements());
	AssertString("A.cpp", pcProject->maszSources.GetText(0));
	AssertString("B.cpp", pcProject->maszSources.GetText(1));
	cCommandLine.Kill();

	szLine.Init();
	const char* aszNoFile[] = { "hcp65build", "@Nothing.args" };
	AssertFalse(TestBuildCommandLineParses(2, aszNoFile, &szLine));
	AssertString("Could not read the argument file Nothing.args.", szLine.Text());

	const char* aszSourceFirst[] = { "hcp65build", "A.cpp", "-program", "P" };
	AssertFalse(TestBuildCommandLineParses(4, aszSourceFirst, &szLine));
	AssertString("The source A.cpp must follow a -program or -lib.", szLine.Text());

	const char* aszDefineFirst[] = { "hcp65build", "-D", "X", "-program", "P", "A.cpp" };
	AssertFalse(TestBuildCommandLineParses(6, aszDefineFirst, &szLine));
	AssertString("-D must follow a -program or -lib.", szLine.Text());

	const char* aszEmpty[] = { "hcp65build", "-program", "P", "-lib", "L", "B.cpp" };
	AssertFalse(TestBuildCommandLineParses(6, aszEmpty, &szLine));
	AssertString("-program P has no sources.", szLine.Text());

	const char* aszNoEntry[] = { "hcp65build", "-program", "P", "A.cpp", "-exe", "p.exe" };
	AssertFalse(TestBuildCommandLineParses(6, aszNoEntry, &szLine));
	AssertString("-exe needs its entry symbol (-entry).", szLine.Text());

	const char* aszEntryOnly[] = { "hcp65build", "-program", "P", "A.cpp", "-entry", "Start" };
	AssertFalse(TestBuildCommandLineParses(6, aszEntryOnly, &szLine));
	AssertString("-entry is for an executable, a module or a coprocessor program: it needs -exe, -module or -coprocessor.", szLine.Text());

	const char* aszSymbolOnly[] = { "hcp65build", "-program", "P", "A.cpp", "-module", "p.drv", "-entry", "S", "-symbol", "Heap=1" };
	AssertFalse(TestBuildCommandLineParses(10, aszSymbolOnly, &szLine));
	AssertString("-symbol is for an executable: it needs -exe.", szLine.Text());

	const char* aszModuleNoEntry[] = { "hcp65build", "-program", "P", "A.cpp", "-module", "p.drv" };
	AssertFalse(TestBuildCommandLineParses(6, aszModuleNoEntry, &szLine));
	AssertString("-module needs its entry symbol (-entry).", szLine.Text());

	const char* aszCoprocessorNoEntry[] = { "hcp65build", "-program", "P", "A.cpp", "-coprocessor", "p.cop" };
	AssertFalse(TestBuildCommandLineParses(6, aszCoprocessorNoEntry, &szLine));
	AssertString("-coprocessor needs its entry symbol (-entry).", szLine.Text());

	const char* aszModuleAndCoprocessor[] = { "hcp65build", "-program", "P", "A.cpp", "-module", "p.drv", "-entry", "S", "-coprocessor", "p.cop" };
	AssertFalse(TestBuildCommandLineParses(10, aszModuleAndCoprocessor, &szLine));
	AssertString("Link one of an executable (-exe), an image (-image), a module (-module) and a coprocessor program (-coprocessor).", szLine.Text());

	const char* aszBoth[] = { "hcp65build", "-program", "P", "A.cpp", "-exe", "p.exe", "-entry", "S", "-image", "p.rom" };
	AssertFalse(TestBuildCommandLineParses(10, aszBoth, &szLine));
	AssertString("Link one of an executable (-exe), an image (-image), a module (-module) and a coprocessor program (-coprocessor).", szLine.Text());

	const char* aszExeAndModule[] = { "hcp65build", "-program", "P", "A.cpp", "-exe", "p.exe", "-entry", "S", "-module", "p.drv" };
	AssertFalse(TestBuildCommandLineParses(10, aszExeAndModule, &szLine));
	AssertString("Link one of an executable (-exe), an image (-image), a module (-module) and a coprocessor program (-coprocessor).", szLine.Text());

	const char* aszNoSize[] = { "hcp65build", "-program", "P", "A.cpp", "-image", "p.rom", "-region", "0,1,0" };
	AssertFalse(TestBuildCommandLineParses(8, aszNoSize, &szLine));
	AssertString("-image needs its size (-size).", szLine.Text());

	const char* aszNoRegion[] = { "hcp65build", "-program", "P", "A.cpp", "-image", "p.rom", "-size", "16" };
	AssertFalse(TestBuildCommandLineParses(8, aszNoRegion, &szLine));
	AssertString("-image needs a -region.", szLine.Text());

	const char* aszBigRegion[] = { "hcp65build", "-program", "P", "A.cpp", "-image", "p.rom", "-size", "16", "-region", "0,32,0" };
	AssertFalse(TestBuildCommandLineParses(10, aszBigRegion, &szLine));
	AssertString("-region 0,32,0 doesn't fit in the image's size.", szLine.Text());

	const char* aszLateNoEntry[] = { "hcp65build", "-program", "P", "A.cpp", "-image", "p.rom", "-size", "16", "-region", "0,16,0", "-late", "p2.rom,0x100,0x200" };
	AssertFalse(TestBuildCommandLineParses(12, aszLateNoEntry, &szLine));
	AssertString("-late needs a -late-entry, and -late-entry needs -late.", szLine.Text());

	const char* aszLateNoImage[] = { "hcp65build", "-program", "P", "A.cpp", "-late", "p2.rom,0x100,0x200", "-late-entry", "S" };
	AssertFalse(TestBuildCommandLineParses(8, aszLateNoImage, &szLine));
	AssertString("-size, -fill, -load, -text, -region, -hex, -late and -seldom are for an image: they need -image.", szLine.Text());

	const char* aszSeldomNoEntry[] = { "hcp65build", "-program", "P", "A.cpp", "-image", "p.rom", "-size", "16", "-region", "0,16,0", "-seldom", "p3.rom" };
	AssertFalse(TestBuildCommandLineParses(12, aszSeldomNoEntry, &szLine));
	AssertString("-seldom needs a -seldom-entry, and -seldom-entry and -seldom-forbidden need -seldom.", szLine.Text());

	const char* aszForbiddenNoSeldom[] = { "hcp65build", "-program", "P", "A.cpp", "-image", "p.rom", "-size", "16", "-region", "0,16,0", "-seldom-forbidden", "Irq" };
	AssertFalse(TestBuildCommandLineParses(12, aszForbiddenNoSeldom, &szLine));
	AssertString("-seldom needs a -seldom-entry, and -seldom-entry and -seldom-forbidden need -seldom.", szLine.Text());

	const char* aszHexNoImage[] = { "hcp65build", "-program", "P", "A.cpp", "-hex", "p.hex" };
	AssertFalse(TestBuildCommandLineParses(6, aszHexNoImage, &szLine));
	AssertString("-size, -fill, -load, -text, -region, -hex, -late and -seldom are for an image: they need -image.", szLine.Text());

	const char* aszSeldomNoImage[] = { "hcp65build", "-program", "P", "A.cpp", "-seldom", "p3.rom", "-seldom-entry", "S" };
	AssertFalse(TestBuildCommandLineParses(8, aszSeldomNoImage, &szLine));
	AssertString("-size, -fill, -load, -text, -region, -hex, -late and -seldom are for an image: they need -image.", szLine.Text());

	const char* aszBadLate[] = { "hcp65build", "-program", "P", "A.cpp", "-late", "0x100,0x200" };
	AssertFalse(TestBuildCommandLineParses(6, aszBadLate, &szLine));
	AssertString("-late is given <file>,<start>,<end> with its start below its end, not 0x100,0x200.", szLine.Text());

	const char* aszBadRegion[] = { "hcp65build", "-program", "P", "A.cpp", "-region", "0,32" };
	AssertFalse(TestBuildCommandLineParses(6, aszBadRegion, &szLine));
	AssertString("-region is given <start>,<end>,<offset>, not 0,32.", szLine.Text());

	const char* aszBadNumber[] = { "hcp65build", "-program", "P", "A.cpp", "-exe", "p.exe", "-entry", "S", "-limit", "lots" };
	AssertFalse(TestBuildCommandLineParses(10, aszBadNumber, &szLine));
	AssertString("-limit isn't given a number (decimal, 0x or $ hexadecimal): lots.", szLine.Text());

	const char* aszBadFill[] = { "hcp65build", "-program", "P", "A.cpp", "-fill", "256" };
	AssertFalse(TestBuildCommandLineParses(6, aszBadFill, &szLine));
	AssertString("-fill isn't given a number from 0 to 255: 256.", szLine.Text());

	const char* aszBadSymbol[] = { "hcp65build", "-program", "P", "A.cpp", "-symbol", "Heap" };
	AssertFalse(TestBuildCommandLineParses(6, aszBadSymbol, &szLine));
	AssertString("-symbol is given <name>=<number>, not Heap.", szLine.Text());

	const char* aszBadTarget[] = { "hcp65build", "-target", "GCC", "-program", "P", "A.cpp" };
	AssertFalse(TestBuildCommandLineParses(6, aszBadTarget, &szLine));
	AssertString("Unknown target GCC: W65C816 or 65C64.", szLine.Text());

	const char* aszConfig[] = { "hcp65build", "-program", "P", "A.cpp", "-config", "Release|HCP65C816" };
	AssertFalse(TestBuildCommandLineParses(6, aszConfig, &szLine));
	AssertString("-config is for a solution, not a plain command line (-program, -lib).", szLine.Text());

	const char* aszPlainInSolution[] = { "hcp65build", "Program.sln", "-exe", "p.exe" };
	AssertFalse(TestBuildCommandLineParses(4, aszPlainInSolution, &szLine));
	AssertString("Option -exe is for a plain command line (-program, -lib), not a solution.", szLine.Text());
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Split (Tiny, copied, with a source outside its directory:
// ..\Shared\Extra.cpp, a library of its own, Tiny.Shared) is written as a
// plain command line by -show-plain, and built from it compiles exactly
// what its project does: the same listings but for when they were
// compiled.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLinePlainSameAsProject(void)
{
	CTestBuildCommandLine	cCommandLine;
	CFileUtil				cFileUtil;
	CTextFile				cFile;
	CTextFile				cProject;
	CChars					szProject;

	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "Tiny", TEST_COMMAND_LINE_OUTPUT _FS_ "Split" _FS_ "Tiny"));
	AssertTrue(cFileUtil.TouchDir(TEST_COMMAND_LINE_OUTPUT _FS_ "Split" _FS_ "Shared"));
	cFile.Init("#include \"Maths.h\"\n\n\nint Twice(int a)\n{\n\treturn Triple(a, 0) - a;\n}\n");
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Split" _FS_ "Shared" _FS_ "Extra.cpp"));
	cFile.Kill();
	cProject.Init();
	AssertTrue(cProject.Read("Input" _FS_ "Tiny" _FS_ "Tiny.vcxproj"));
	szProject.Init(cProject.Text());
	cProject.Kill();
	AssertTrue(szProject.Replace("<ClCompile Include=\"Maths.cpp\" />", "<ClCompile Include=\"Maths.cpp\" />\n    <ClCompile Include=\"..\\Shared\\Extra.cpp\" />") > 0);
	cFile.Init(szProject.Text());
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Split" _FS_ "Tiny" _FS_ "Tiny.vcxproj"));
	cFile.Kill();
	szProject.Kill();

	//Its project built, then written as a plain command line.
	const char* aszProject[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Split" _FS_ "Tiny" _FS_ "Tiny.vcxproj", "-libc65", TEST_COMMAND_LINE_LIBC65 };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(4, aszProject));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("Extra.cpp"));
	cCommandLine.Kill();

	const char* aszShow[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Split" _FS_ "Tiny" _FS_ "Tiny.vcxproj", "-libc65", TEST_COMMAND_LINE_LIBC65, "-show-plain", TEST_COMMAND_LINE_OUTPUT _FS_ "Split.plain" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(6, aszShow));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("Tiny.units."));
	AssertTrue(cCommandLine.HasLine("PowerShell, in "));
	AssertTrue(TestBuildEndsWith(cCommandLine.GetLastLine(), "'@" TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny.units'"));
	AssertTrue(strstr(cCommandLine.GetLastLine(), " -lib Tiny -dir ") != NULL);
	AssertTrue(cFileUtil.Exists(TEST_COMMAND_LINE_OUTPUT _FS_ "Split.plain"));
	AssertTrue(cFileUtil.Exists(TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny.units"));
	cCommandLine.Kill();
	cFile.Init();
	AssertTrue(cFile.Read(TEST_COMMAND_LINE_OUTPUT _FS_ "Tiny.units"));
	AssertString("Maths.cpp\n.." _FS_ "Shared" _FS_ "Extra.cpp\n", cFile.Text());
	cFile.Kill();

	//Built from it, into listings of its own.
	const char* aszPlain[] = { "hcp65build", "@" TEST_COMMAND_LINE_OUTPUT _FS_ "Split.plain", "-listings", TEST_COMMAND_LINE_OUTPUT _FS_ "SplitPlain" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(4, aszPlain));
	AssertTrue(cCommandLine.IsPlain());
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("Tiny: Plain|HCP65C816"));
	AssertString("Plain|HCP65C816 build succeeded.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	AssertTrue(TestBuildSameListing(TEST_COMMAND_LINE_OUTPUT _FS_ "Split" _FS_ "Tiny" _FS_ "Listing" _FS_ "HCP65C816" _FS_ "Debug" _FS_ "Tiny" _FS_ "Maths.lst", TEST_COMMAND_LINE_OUTPUT _FS_ "SplitPlain" _FS_ "Tiny" _FS_ "Maths.lst"));
	AssertTrue(TestBuildSameListing(TEST_COMMAND_LINE_OUTPUT _FS_ "Split" _FS_ "Tiny" _FS_ "Listing" _FS_ "HCP65C816" _FS_ "Debug" _FS_ "Tiny.Shared" _FS_ "Extra.lst", TEST_COMMAND_LINE_OUTPUT _FS_ "SplitPlain" _FS_ "Tiny.Shared" _FS_ "Extra.lst"));

}


//////////////////////////////////////////////////////////////////////////
//
// A project's own compile options (its HCP65Compile group's) are its
// code's alone: Own is warned of a string literal converted to a char*
// and of an int converted to a char, and Linked, which does the same and
// is the program, isn't.  The plain
// command line says them after the project (-own) and builds the same.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLineOwnOptions(void)
{
	CTestBuildCommandLine	cCommandLine;

	const char* aszShow[] = { "hcp65build", "Input" _FS_ "Workspace" _FS_ "Linked" _FS_ "Linked.sln", "-config", "Release|HCP65C816", "-libc65", TEST_COMMAND_LINE_LIBC65, "-show-plain", TEST_COMMAND_LINE_OUTPUT _FS_ "Own.plain" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(8, aszShow));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertTrue(strstr(cCommandLine.GetLastLine(), " -own Debug=true -own WarnStringToPointer=true -own WarnNarrowing=true ") != NULL);
	AssertTrue(strstr(cCommandLine.GetLastLine(), " -nofloats -no-mathtables -prefer-size ") != NULL);
	AssertTrue(strstr(cCommandLine.GetLastLine(), " -exe l.exe -entry UserStart -limit 0x8000 -symbol UserHeapSize=0x100 -symbol UserStack=0x40") != NULL);
	cCommandLine.Kill();

	//An image's late and seldom code, as its settings say.
	const char* aszShowImage[] = { "hcp65build", "Input" _FS_ "Workspace" _FS_ "Linked" _FS_ "Linked.sln", "-config", "Release|HCP65C64", "-libc65", TEST_COMMAND_LINE_LIBC65, "-show-plain", TEST_COMMAND_LINE_OUTPUT _FS_ "Image.plain" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(8, aszShowImage));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertTrue(strstr(cCommandLine.GetLastLine(), " -image l.rom -size 0x110 ") != NULL);
	AssertTrue(strstr(cCommandLine.GetLastLine(), " -hex l.hex -late 'l2.rom,0x70000,0x7F000' -late-entry Late -late-entry Other -seldom l3.rom -seldom-entry Rare -seldom-entry Rarer -seldom-forbidden Irq") != NULL);
	cCommandLine.Kill();

	const char* aszPlain[] = { "hcp65build", "@" TEST_COMMAND_LINE_OUTPUT _FS_ "Own.plain", "-listings", TEST_COMMAND_LINE_OUTPUT _FS_ "OwnPlain" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(4, aszPlain));
	cCommandLine.Run(NULL);
	AssertTrue(cCommandLine.HasLine("Own.cpp (1, 30): Warning: A string literal is const"));
	AssertTrue(cCommandLine.HasLine("Own.cpp (2, 30): Warning: Integer conversion narrows"));
	AssertFalse(cCommandLine.HasLine("Linked.cpp (3, "));
	AssertFalse(cCommandLine.HasLine("Linked.cpp (4, "));
	cCommandLine.Kill();

	const char* aszBad[] = { "hcp65build", "-lib", "Own", "-own", "Fast=true", "Own.cpp" };
	cCommandLine.Init();
	AssertFalse(cCommandLine.Parse(6, aszBad));
	AssertTrue(cCommandLine.HasLine("-own takes Debug"));
	cCommandLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// hcp65build gives a W65C816 build the profile beside its startup project
// (NextIDEWork.txt item 17, step 5) and says so; -no-profile builds
// without it.  -show-plain writes it as -profile, and the plain command
// line built from that is given it too.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLineProfile(void)
{
	CTestBuildCommandLine	cCommandLine;
	CFileUtil				cFileUtil;
	CTextFile				cFile;

	cFileUtil.RemoveDir(TEST_COMMAND_LINE_OUTPUT _FS_ "Profiled");
	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "Profiled", TEST_COMMAND_LINE_OUTPUT _FS_ "Profiled"));
	cFile.Init("cycles 1000\nfunction _Cold__FPii 3 1 0 0 0 0\nfunction _Sum__FPiii 100000 5 0 0 0 0\n");
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Profiled" _FS_ "Profiled.Release-HCP65C816.profile"));
	cFile.Kill();

	const char* aszBuild[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Profiled" _FS_ "Profiled.vcxproj", "-libc65", TEST_COMMAND_LINE_LIBC65 };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(4, aszBuild));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("Profile: Profiled.Release-HCP65C816.profile"));
	cCommandLine.Kill();

	const char* aszNoProfile[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Profiled" _FS_ "Profiled.vcxproj", "-libc65", TEST_COMMAND_LINE_LIBC65, "-no-profile" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(5, aszNoProfile));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertFalse(cCommandLine.HasLine("Profile:"));
	cCommandLine.Kill();

	const char* aszShow[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Profiled" _FS_ "Profiled.vcxproj", "-libc65", TEST_COMMAND_LINE_LIBC65, "-show-plain", TEST_COMMAND_LINE_OUTPUT _FS_ "Profiled.plain" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(6, aszShow));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertTrue(strstr(cCommandLine.GetLastLine(), "Profiled.Release-HCP65C816.profile") != NULL);
	AssertTrue(strstr(cCommandLine.GetLastLine(), " -profile ") != NULL);
	cCommandLine.Kill();

	const char* aszPlain[] = { "hcp65build", "@" TEST_COMMAND_LINE_OUTPUT _FS_ "Profiled.plain", "-listings", TEST_COMMAND_LINE_OUTPUT _FS_ "ProfiledPlain" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(4, aszPlain));
	AssertTrue(cCommandLine.IsPlain());
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("Profile: Profiled.Release-HCP65C816.profile"));
	cCommandLine.Kill();

	const char* aszPlainNoProfile[] = { "hcp65build", "@" TEST_COMMAND_LINE_OUTPUT _FS_ "Profiled.plain", "-listings", TEST_COMMAND_LINE_OUTPUT _FS_ "ProfiledPlain", "-no-profile" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(5, aszPlainNoProfile));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertFalse(cCommandLine.HasLine("Profile:"));
	cCommandLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A plain command line linking an executable whose entry nothing in the
// program calls keeps it (an extern "C" Start).  Its source is given as a
// full path, and CommonLibraries without its sub directories (-I): Libc65's
// units find BaseLib's headers there.  An entry nothing defines says so.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLinePlainEntry(void)
{
	CTestBuildCommandLine	cCommandLine;
	CFileUtil				cFileUtil;
	CTextFile				cFile;
	CChars					szSource;

	cFileUtil.TouchDir(TEST_COMMAND_LINE_OUTPUT _FS_ "Entry");
	cFile.Init("extern \"C\" int Start(void)\n{\n\treturn 3;\n}\n");
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Entry" _FS_ "Entry.cpp"));
	cFile.Kill();
	szSource.Init(TEST_COMMAND_LINE_OUTPUT _FS_ "Entry" _FS_ "Entry.cpp");
	cFileUtil.FullPath(&szSource);

	const char* aszKept[] = { "hcp65build", "-quiet", "-libc65", TEST_COMMAND_LINE_LIBC65, "-I", TEST_COMMAND_LINE_LIBRARIES, "-program", "Entry", szSource.Text(),
							  "-exe", "entry.exe", "-entry", "_Start", "-o", TEST_COMMAND_LINE_OUTPUT _FS_ "Entry" _FS_ "Out", "-listings", TEST_COMMAND_LINE_OUTPUT _FS_ "Entry" _FS_ "Listing" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(17, aszKept));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertString("Plain|HCP65C816 build succeeded.", cCommandLine.GetLastLine());
	AssertTrue(cFileUtil.Exists(TEST_COMMAND_LINE_OUTPUT _FS_ "Entry" _FS_ "Out" _FS_ "entry.exe"));
	cCommandLine.Kill();

	const char* aszUndefined[] = { "hcp65build", "-quiet", "-libc65", TEST_COMMAND_LINE_LIBC65, "-I", TEST_COMMAND_LINE_LIBRARIES, "-program", "Entry", szSource.Text(),
								   "-exe", "entry.exe", "-entry", "_Nowhere", "-o", TEST_COMMAND_LINE_OUTPUT _FS_ "Entry" _FS_ "Out", "-listings", TEST_COMMAND_LINE_OUTPUT _FS_ "Entry" _FS_ "Listing" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(17, aszUndefined));
	AssertInt(BUILD_EXIT_FAILED, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("The entry _Nowhere is not defined."));
	AssertString("Plain|HCP65C816 build failed.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	szSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A coprocessor program has no kernal (CCPP65Builder::SetCoprocessor): one
// that prints doesn't build, the error naming stdio.cpp, which wants the
// kernal's device call; one that uses strings and the compiler's runtime
// does.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLinePlainCoprocessor(void)
{
	CTestBuildCommandLine	cCommandLine;
	CFileUtil				cFileUtil;
	CTextFile				cFile;
	CChars					szPrints;
	CChars					szCalculates;

	cFileUtil.TouchDir(TEST_COMMAND_LINE_OUTPUT _FS_ "Coprocessor");
	cFile.Init("#include <stdio.h>\nextern \"C\" int Start(void)\n{\n\tprintf(\"%d\\n\", 3);\n\treturn 0;\n}\n");
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Coprocessor" _FS_ "Prints.cpp"));
	cFile.Kill();
	cFile.Init("#include <string.h>\nchar gac[10];\nlong gl = 1234567;\nextern \"C\" int Start(void)\n{\n\tmemset(gac, 'a', 9);\n\treturn (int)(strlen(gac) + gl / 7);\n}\n");
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Coprocessor" _FS_ "Calculates.cpp"));
	cFile.Kill();
	szPrints.Init(TEST_COMMAND_LINE_OUTPUT _FS_ "Coprocessor" _FS_ "Prints.cpp");
	cFileUtil.FullPath(&szPrints);
	szCalculates.Init(TEST_COMMAND_LINE_OUTPUT _FS_ "Coprocessor" _FS_ "Calculates.cpp");
	cFileUtil.FullPath(&szCalculates);

	const char* aszPrints[] = { "hcp65build", "-quiet", "-libc65", TEST_COMMAND_LINE_LIBC65, "-I", TEST_COMMAND_LINE_LIBRARIES, "-program", "Prints", szPrints.Text(),
								"-coprocessor", "prints.cop", "-entry", "_Start", "-no-mathtables", "-o", TEST_COMMAND_LINE_OUTPUT _FS_ "Coprocessor" _FS_ "Out", "-listings", TEST_COMMAND_LINE_OUTPUT _FS_ "Coprocessor" _FS_ "Listing" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(18, aszPrints));
	AssertInt(BUILD_EXIT_FAILED, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("error: ___StdioDeviceCall.ax is used by stdio.cpp but no unit defines it: the program stops if it gets there."));
	cCommandLine.Kill();

	const char* aszCalculates[] = { "hcp65build", "-quiet", "-libc65", TEST_COMMAND_LINE_LIBC65, "-I", TEST_COMMAND_LINE_LIBRARIES, "-program", "Calculates", szCalculates.Text(),
								   "-coprocessor", "calculates.cop", "-entry", "_Start", "-no-mathtables", "-o", TEST_COMMAND_LINE_OUTPUT _FS_ "Coprocessor" _FS_ "Out", "-listings", TEST_COMMAND_LINE_OUTPUT _FS_ "Coprocessor" _FS_ "Listing" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(18, aszCalculates));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertTrue(cFileUtil.Exists(TEST_COMMAND_LINE_OUTPUT _FS_ "Coprocessor" _FS_ "Out" _FS_ "calculates.cop"));
	cCommandLine.Kill();

	szCalculates.Kill();
	szPrints.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An image with a hex file and seldom code (as the kernal's OS3.SYS): the
// build writes both beside the image, says how big the seldom code is, and
// writes its debug info beside it.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLinePlainSeldom(void)
{
	CTestBuildCommandLine	cCommandLine;
	CFileUtil				cFileUtil;
	CTextFile				cFile;
	CChars					szStart;
	CChars					szCode;

	cFileUtil.TouchDir(TEST_COMMAND_LINE_OUTPUT _FS_ "Seldom");
	cFile.Init("\t\t.section rodata.Vectors, at 0xFFFC, keep\n\t\t.word ResetStub\n"
			   "\t\t.section text.Stubs, at 0xFF00, keep\nResetStub:\n\t\tjml Start\n"
			   "\t\t.section text.Start, keep\nStart:\n\t\tclc\n\t\txce\n\t\tjsl _Often\n\t\tjsl _Rare\n\t\tstp\n");
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Seldom" _FS_ "Start.asm"));
	cFile.Kill();
	cFile.Init("static int giCount;\nextern \"C\" int Often(void)\n{\n\treturn ++giCount;\n}\nextern \"C\" int Rare(void)\n{\n\treturn Often() * 3 + giCount;\n}\n");
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Seldom" _FS_ "Code.cpp"));
	cFile.Kill();
	szStart.Init(TEST_COMMAND_LINE_OUTPUT _FS_ "Seldom" _FS_ "Start.asm");
	cFileUtil.FullPath(&szStart);
	szCode.Init(TEST_COMMAND_LINE_OUTPUT _FS_ "Seldom" _FS_ "Code.cpp");
	cFileUtil.FullPath(&szCode);

	const char* aszSeldom[] = { "hcp65build", "-libc65", TEST_COMMAND_LINE_LIBC65, "-I", TEST_COMMAND_LINE_LIBRARIES, "-program", "Seldom", szStart.Text(), szCode.Text(),
								"-image", "s.rom", "-hex", "s.hex", "-size", "0x10100", "-text", "0x10000", "-region", "0xFF00,0x20000,0", "-seldom", "s3.rom", "-seldom-entry", "_Rare",
								"-nofloats", "-no-mathtables", "-o", TEST_COMMAND_LINE_OUTPUT _FS_ "Seldom" _FS_ "Out", "-listings", TEST_COMMAND_LINE_OUTPUT _FS_ "Seldom" _FS_ "Listing" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse((int)(sizeof(aszSeldom) / sizeof(aszSeldom[0])), aszSeldom));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("Wrote it as Intel hex to "));
	AssertTrue(cFileUtil.Exists(TEST_COMMAND_LINE_OUTPUT _FS_ "Seldom" _FS_ "Out" _FS_ "s.hex"));
	AssertTrue(cCommandLine.HasLine("Wrote its seldom code, "));
	AssertTrue(cCommandLine.HasLine("Wrote its seldom code's debug info to "));
	AssertTrue(cFileUtil.Exists(TEST_COMMAND_LINE_OUTPUT _FS_ "Seldom" _FS_ "Out" _FS_ "s.rom"));
	AssertTrue(cFileUtil.Exists(TEST_COMMAND_LINE_OUTPUT _FS_ "Seldom" _FS_ "Out" _FS_ "s.rom.debug"));
	AssertTrue(cFileUtil.Exists(TEST_COMMAND_LINE_OUTPUT _FS_ "Seldom" _FS_ "Out" _FS_ "s3.rom"));
	AssertTrue(cFileUtil.Exists(TEST_COMMAND_LINE_OUTPUT _FS_ "Seldom" _FS_ "Out" _FS_ "s3.rom.debug"));
	cCommandLine.Kill();

	szCode.Kill();
	szStart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A program that calls a function no unit defines doesn't build: the
// Build tab names it (CHCP65Build::CheckMissing).  With -stub-missing (a
// configuration's StubMissing="true") it builds, the function a stub that
// stops the program, and the line is a warning.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLinePlainMissing(void)
{
	CTestBuildCommandLine	cCommandLine;
	CFileUtil				cFileUtil;
	CTextFile				cFile;
	CChars					szSource;

	cFileUtil.TouchDir(TEST_COMMAND_LINE_OUTPUT _FS_ "Missing");
	cFile.Init("int Elsewhere(int i);\nextern \"C\" int Start(void)\n{\n\treturn Elsewhere(3);\n}\n");
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Missing" _FS_ "Missing.cpp"));
	cFile.Kill();
	szSource.Init(TEST_COMMAND_LINE_OUTPUT _FS_ "Missing" _FS_ "Missing.cpp");
	cFileUtil.FullPath(&szSource);

	const char* aszMissing[] = { "hcp65build", "-quiet", "-libc65", TEST_COMMAND_LINE_LIBC65, "-I", TEST_COMMAND_LINE_LIBRARIES, "-program", "Missing", szSource.Text(),
								 "-exe", "missing.exe", "-entry", "_Start", "-o", TEST_COMMAND_LINE_OUTPUT _FS_ "Missing" _FS_ "Out", "-listings", TEST_COMMAND_LINE_OUTPUT _FS_ "Missing" _FS_ "Listing", "-stub-missing" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(17, aszMissing));
	AssertInt(BUILD_EXIT_FAILED, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("error: _Elsewhere__Fi.a is used by Missing.cpp but no unit defines it: the program stops if it gets there."));
	AssertString("Plain|HCP65C816 build failed.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(18, aszMissing));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("warning: _Elsewhere__Fi.a is used by Missing.cpp but no unit defines it: the program stops if it gets there."));
	AssertString("Plain|HCP65C816 build succeeded.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	szSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A 65C64 program links Libc65 as a W65C816 one does
// (CCPPTarget65C64::GetLibc65Units): one that calls strlen builds.  The
// 65C64 had no Libc65 units, so its programs couldn't call the C library
// ("_strlen.a is used by Length.cpp but no unit defines it").
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLinePlainLibc65On65C64(void)
{
	CTestBuildCommandLine	cCommandLine;
	CFileUtil				cFileUtil;
	CTextFile				cFile;

	cFileUtil.TouchDir(TEST_COMMAND_LINE_OUTPUT _FS_ "Length");
	cFile.Init("#include <string.h>\n\n\nchar\tgacText[8] = \"abc\";\n\nint main(void)\n{\n\treturn (int)strlen(gacText);\n}\n");
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Length" _FS_ "Length.cpp"));
	cFile.Kill();

	const char* aszLength[] = { "hcp65build", "-quiet", "-libc65", TEST_COMMAND_LINE_LIBC65, "-target", "65C64", "-I", TEST_COMMAND_LINE_LIBRARIES,
								"-program", "Length", TEST_COMMAND_LINE_LIBC65 _FS_ "Start65C64.asm", TEST_COMMAND_LINE_OUTPUT _FS_ "Length" _FS_ "Length.cpp",
								"-image", "length.bin", "-size", "0x100000", "-load", "0x10000", "-region", "0x10000,0x110000,0x0",
								"-o", TEST_COMMAND_LINE_OUTPUT _FS_ "Length" _FS_ "Out", "-listings", TEST_COMMAND_LINE_OUTPUT _FS_ "Length" _FS_ "Listing" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse((int)(sizeof(aszLength) / sizeof(aszLength[0])), aszLength));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertFalse(cCommandLine.HasLine("no unit defines it"));
	AssertString("Plain|HCP65C64 build succeeded.", cCommandLine.GetLastLine());
	AssertTrue(cFileUtil.Exists(TEST_COMMAND_LINE_OUTPUT _FS_ "Length" _FS_ "Out" _FS_ "length.bin"));
	cCommandLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// -layouts <file>: each class the build lays out, a line each and in order,
// as the build's target lays it out, from a plain command line and from a
// solution.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLineLayouts(void)
{
	static const char*		aszTargets[] = { "W65C816", "65C64" };
	static const char*		aszExpected[] =
	{
		"SInner Shapes.cpp(1) size 6 align 2 alignas 0 c@0 l@2\nSOuter Shapes.cpp(2) size 16 align 2 alignas 0 base SInner@0 d@6 s@14\n",
		"SInner Shapes.cpp(1) size 8 align 4 alignas 0 c@0 l@4\nSOuter Shapes.cpp(2) size 24 align 8 alignas 0 base SInner@0 d@8 s@16\n",
	};
	CTestBuildCommandLine	cCommandLine;
	CFileUtil				cFileUtil;
	CTextFile				cFile;
	CChars					szSource;
	size					ui;

	cFileUtil.TouchDir(TEST_COMMAND_LINE_OUTPUT _FS_ "Shapes");
	cFile.Init("struct SInner { char c; long l; };\nstruct SOuter : SInner { double d; short s; };\nint Size(void)\n{\n\tSOuter s;\n\treturn sizeof(s);\n}\n");
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Shapes" _FS_ "Shapes.cpp"));
	cFile.Kill();
	szSource.Init(TEST_COMMAND_LINE_OUTPUT _FS_ "Shapes" _FS_ "Shapes.cpp");
	cFileUtil.FullPath(&szSource);

	for (ui = 0; ui < 2; ui++)
	{
		const char* aszBuild[] = { "hcp65build", "-quiet", "-libc65", TEST_COMMAND_LINE_LIBC65, "-target", aszTargets[ui], "-program", "Shapes", szSource.Text(),
								   "-o", TEST_COMMAND_LINE_OUTPUT _FS_ "Shapes" _FS_ "Out", "-listings", TEST_COMMAND_LINE_OUTPUT _FS_ "Shapes" _FS_ "Listing", "-layouts", TEST_COMMAND_LINE_OUTPUT _FS_ "Shapes" _FS_ "Layouts.txt" };
		cCommandLine.Init();
		AssertTrue(cCommandLine.Parse(15, aszBuild));
		AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
		cCommandLine.Kill();
		cFile.Init();
		AssertTrue(cFile.Read(TEST_COMMAND_LINE_OUTPUT _FS_ "Shapes" _FS_ "Layouts.txt"));
		AssertString(aszExpected[ui], cFile.Text());
		cFile.Kill();
	}
	szSource.Kill();

	//A solution's build writes it too: Tiny with a class added.
	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "Tiny", TEST_COMMAND_LINE_OUTPUT _FS_ "Shapes" _FS_ "Tiny"));
	cFile.Init();
	AssertTrue(cFile.Read(TEST_COMMAND_LINE_OUTPUT _FS_ "Shapes" _FS_ "Tiny" _FS_ "Maths.cpp"));
	cFile.mcText.Append("struct SAdded { char c; long l; };\nint Added(void)\n{\n\tSAdded s;\n\treturn sizeof(s);\n}\n");
	AssertTrue(cFile.Write(TEST_COMMAND_LINE_OUTPUT _FS_ "Shapes" _FS_ "Tiny" _FS_ "Maths.cpp"));
	cFile.Kill();
	const char* aszSolution[] = { "hcp65build", TEST_COMMAND_LINE_OUTPUT _FS_ "Shapes" _FS_ "Tiny" _FS_ "Tiny.vcxproj", "-libc65", TEST_COMMAND_LINE_LIBC65, "-layouts", TEST_COMMAND_LINE_OUTPUT _FS_ "Shapes" _FS_ "Tiny.txt" };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(6, aszSolution));
	AssertString(TEST_COMMAND_LINE_OUTPUT _FS_ "Shapes" _FS_ "Tiny.txt", cCommandLine.GetLayouts());
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	cCommandLine.Kill();
	cFile.Init();
	AssertTrue(cFile.Read(TEST_COMMAND_LINE_OUTPUT _FS_ "Shapes" _FS_ "Tiny.txt"));
	AssertString("SAdded Maths.cpp(8) size 6 align 2 alignas 0 c@0 l@2\n", cFile.Text());
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szImage made a blank 8MB SD card image with a FAT16 volume.
//
//////////////////////////////////////////////////////////////////////////
static void TestBuildCommandLineBlankCard(const char* szImage)
{
	CMemoryDrive	cDrive;
	CDiskFile		cFile;

	AssertTrue(cDrive.Init((uint64)16384 * 512, 512));
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Card", 2, &cDrive));
	cFile.Init(szImage);
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertTrue(cFile.Write(cDrive.GetMemory(), (lsize)16384 * 512, 1) == 1);
	AssertTrue(cFile.Close());
	cFile.Kill();
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szText written to the file szFile.
//
//////////////////////////////////////////////////////////////////////////
static void TestBuildCommandLineWriteText(const char* szFile, const char* szText)
{
	CTextFile	cFile;

	cFile.Init(szText);
	AssertTrue(cFile.Write(szFile));
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The listings' directory keeps what else is in it: a plain command line
// deletes the .lst files an earlier build left there, in its folders too, and
// no other file, whether it links a program or only compiles.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLinePlainListings(void)
{
	static const char*		szListings = TEST_COMMAND_LINE_OUTPUT _FS_ "Kept" _FS_ "Listing";
	static const char*		szNotes = TEST_COMMAND_LINE_OUTPUT _FS_ "Kept" _FS_ "Listing" _FS_ "Notes.txt";
	static const char*		szInner = TEST_COMMAND_LINE_OUTPUT _FS_ "Kept" _FS_ "Listing" _FS_ "Mine" _FS_ "Notes.txt";
	static const char*		szOld = TEST_COMMAND_LINE_OUTPUT _FS_ "Kept" _FS_ "Listing" _FS_ "Old.lst";
	static const char*		szInnerOld = TEST_COMMAND_LINE_OUTPUT _FS_ "Kept" _FS_ "Listing" _FS_ "Mine" _FS_ "Old.lst";
	CTestBuildCommandLine	cCommandLine;
	CFileUtil				cFileUtil;
	CChars					szSource;
	int						iBuild;

	cFileUtil.TouchDir(TEST_COMMAND_LINE_OUTPUT _FS_ "Kept" _FS_ "Listing" _FS_ "Mine");
	szSource.Init(TEST_COMMAND_LINE_OUTPUT _FS_ "Kept" _FS_ "Kept.cpp");
	TestBuildCommandLineWriteText(szSource.Text(), "extern \"C\" int Start(void)\n{\n\treturn 3;\n}\n");
	cFileUtil.FullPath(&szSource);

	const char* aszBuild[] = { "hcp65build", "-quiet", "-libc65", TEST_COMMAND_LINE_LIBC65, "-I", TEST_COMMAND_LINE_LIBRARIES, "-program", "Kept", szSource.Text(),
							   "-o", TEST_COMMAND_LINE_OUTPUT _FS_ "Kept" _FS_ "Out", "-listings", szListings, "-exe", "kept.exe", "-entry", "_Start" };
	for (iBuild = 0; iBuild < 2; iBuild++)
	{
		TestBuildCommandLineWriteText(szNotes, "Mine");
		TestBuildCommandLineWriteText(szInner, "Mine");
		TestBuildCommandLineWriteText(szOld, "Old");
		TestBuildCommandLineWriteText(szInnerOld, "Old");

		//Only compiled, without -exe and its entry, then linked.
		cCommandLine.Init();
		AssertTrue(cCommandLine.Parse((iBuild == 0) ? 13 : 17, aszBuild));
		AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
		cCommandLine.Kill();
		AssertBool(iBuild == 1, cFileUtil.Exists(TEST_COMMAND_LINE_OUTPUT _FS_ "Kept" _FS_ "Out" _FS_ "kept.exe"));
		AssertTrue(cFileUtil.Exists(TEST_COMMAND_LINE_OUTPUT _FS_ "Kept" _FS_ "Listing" _FS_ "Kept.Kept" _FS_ "Kept.lst"));
		AssertTrue(cFileUtil.Exists(szNotes));
		AssertTrue(cFileUtil.Exists(szInner));
		AssertFalse(cFileUtil.Exists(szOld));
		AssertFalse(cFileUtil.Exists(szInnerOld));
	}
	szSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szName on the card szImage holds szExpected, and only that.
//
//////////////////////////////////////////////////////////////////////////
static void TestBuildCommandLineCardHolds(const char* szImage, const char* szName, const char* szExpected)
{
	void*	pvRead;
	size	uiRead;

	pvRead = NULL;
	uiRead = 0;
	AssertTrue(FatGetFileFromImage(szImage, szName, &pvRead, &uiRead));
	AssertSize(strlen(szExpected), uiRead);
	if (pvRead)
	{
		AssertMemory(szExpected, pvRead, uiRead);
		free(pvRead);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The Tiny project copied to TEST_COMMAND_LINE_OUTPUT\<szName>\Tiny, a
// blank card in its Cards folder as Test.img, and pcConfiguration's
// built program, 300 bytes from auiProgram, where it is built.
//
//////////////////////////////////////////////////////////////////////////
static void TestBuildCommandLineCardProject(const char* szName, CBuildConfiguration* pcConfiguration, uint8* auiProgram, size uiProgram)
{
	CFileUtil	cFileUtil;
	CDiskFile	cFile;
	CChars		szFolder;
	CChars		szProgram;
	CChars		szCard;
	size		i;

	szFolder.Init(TEST_COMMAND_LINE_OUTPUT _FS_);
	szFolder.Append(szName)->Append(_FS_ "Tiny");
	cFileUtil.RemoveDir(szFolder.Text());
	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "Tiny", szFolder.Text()));
	szCard.Init(szFolder);
	szCard.Append(_FS_ "Cards");
	AssertTrue(cFileUtil.TouchDir(szCard.Text()));
	szCard.Append(_FS_ "Test.img");
	TestBuildCommandLineBlankCard(szCard.Text());

	cFileUtil.FullPath(&szFolder);
	szProgram.Init();
	AssertTrue(CBuild::GetProgramPath(szFolder.Text(), pcConfiguration, &szProgram));
	for (i = 0; i < uiProgram; i++)
	{
		auiProgram[i] = (uint8)(i * 3 + 1);
	}
	AssertTrue(cFileUtil.TouchDir(szProgram.Text(), true));
	cFile.Init(szProgram.Text());
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertTrue(cFile.Write(auiProgram, uiProgram, 1) == 1);
	AssertTrue(cFile.Close());
	cFile.Kill();
	szProgram.Kill();
	szCard.Kill();
	szFolder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// -card writes the built program onto the configuration's card, whose
// path is relative to the solution's folder and written as Windows writes
// it ("Cards\Test.img"), as the IDE does before debugging (before,
// the two did it each their own way, and hcp65build left the backslashes
// in).
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLineCard(void)
{
	CTestBuildCommandLine	cCommandLine;
	CBuildConfiguration		cConfiguration;
	uint8					auiProgram[300];
	void*					pvRead;
	size					uiRead;

	cConfiguration.Init("Debug|HCP65C816", BT_W65C816, "Debug|Win32");
	cConfiguration.SetExecutable("tiny.exe", "main", 0);
	cConfiguration.SetCard("Cards\\Test.img", "\\tiny.exe");
	TestBuildCommandLineCardProject("Card", &cConfiguration, auiProgram, sizeof(auiProgram));

	cCommandLine.Init();
	AssertTrue(cCommandLine.OpenAndPutOnCard(TEST_COMMAND_LINE_OUTPUT _FS_ "Card" _FS_ "Tiny" _FS_ "Tiny.vcxproj", &cConfiguration));
	AssertTrue(cCommandLine.HasLine("Wrote "));
	cCommandLine.Kill();
	pvRead = NULL;
	uiRead = 0;
	AssertTrue(FatGetFileFromImage(TEST_COMMAND_LINE_OUTPUT _FS_ "Card" _FS_ "Tiny" _FS_ "Cards" _FS_ "Test.img", "\\tiny.exe", &pvRead, &uiRead));
	AssertSize(sizeof(auiProgram), uiRead);
	if (pvRead)
	{
		AssertMemory(auiProgram, pvRead, sizeof(auiProgram));
		free(pvRead);
	}
	cConfiguration.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// -card makes the whole card a run makes (PrepareBuildCard), not only the
// program on it: a copy of the run configuration's card base (what was on
// the card before is gone), its files and folders put on it, its start up
// lines written as \OS\STARTUP.TXT, and the program as its CardPath
// (before, test cards were made through the IDE because hcp65build wrote
// only the program).
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLineCardWhole(void)
{
	CTestBuildCommandLine	cCommandLine;
	CBuildConfiguration		cConfiguration;
	CFileUtil				cFileUtil;
	CChars					szBase;
	CChars					szSource;
	uint8					auiProgram[300];
	void*					pvRead;
	size					uiRead;

#define TEST_CARD_WHOLE_TINY	TEST_COMMAND_LINE_OUTPUT _FS_ "CardWhole" _FS_ "Tiny"
#define TEST_CARD_WHOLE_IMAGE	TEST_CARD_WHOLE_TINY _FS_ "Cards" _FS_ "Test.img"

	cConfiguration.Init("Debug|HCP65C816", BT_W65C816, "Debug|Win32");
	cConfiguration.SetExecutable("tiny.exe", "main", 0);
	cConfiguration.SetCard("Cards\\Test.img", "\\tiny.exe");
	TestBuildCommandLineCardProject("CardWhole", &cConfiguration, auiProgram, sizeof(auiProgram));
	AssertTrue(FatPutFileOnImage(TEST_CARD_WHOLE_IMAGE, "\\OLD.TXT", (void*)"old", 3));

	//The base, a file and a folder to put on the card, given as ApplyRunConfiguration gives them: full paths.
	szBase.Init(TEST_CARD_WHOLE_TINY _FS_ "Cards" _FS_ "Base.img");
	cFileUtil.FullPath(&szBase);
	TestBuildCommandLineBlankCard(szBase.Text());
	AssertTrue(FatPutFileOnImage(szBase.Text(), "\\OS\\OS.SYS", (void*)"kernal", 6));
	AssertTrue(FatPutFileOnImage(szBase.Text(), "\\BASE.TXT", (void*)"base", 4));
	cConfiguration.SetCardBase(szBase.Text());
	AssertTrue(cFileUtil.TouchDir(TEST_CARD_WHOLE_TINY _FS_ "Folder"));
	TestBuildCommandLineWriteText(TEST_CARD_WHOLE_TINY _FS_ "Folder" _FS_ "INNER.TXT", "inner");
	TestBuildCommandLineWriteText(TEST_CARD_WHOLE_TINY _FS_ "Extra.txt", "extra");
	szSource.Init(TEST_CARD_WHOLE_TINY _FS_ "Folder");
	cFileUtil.FullPath(&szSource);
	cConfiguration.AddCardFolder(szSource.Text(), "\\FOLDER");
	szSource.Set(TEST_CARD_WHOLE_TINY _FS_ "Extra.txt");
	cFileUtil.FullPath(&szSource);
	cConfiguration.AddCardFile(szSource.Text(), "\\EXTRA.TXT");
	cConfiguration.AddStartUpLine("console uart");
	cConfiguration.AddStartUpLine("run \\tiny.exe");

	cCommandLine.Init();
	AssertTrue(cCommandLine.OpenAndPutOnCard(TEST_CARD_WHOLE_TINY _FS_ "Tiny.vcxproj", &cConfiguration));
	AssertTrue(cCommandLine.HasLine("Copied "));
	AssertTrue(cCommandLine.HasLine("Wrote "));
	AssertTrue(cCommandLine.HasLine("Copied the folder "));
	cCommandLine.Kill();

	pvRead = NULL;
	uiRead = 0;
	AssertTrue(FatGetFileFromImage(TEST_CARD_WHOLE_IMAGE, "\\tiny.exe", &pvRead, &uiRead));
	AssertSize(sizeof(auiProgram), uiRead);
	if (pvRead)
	{
		AssertMemory(auiProgram, pvRead, sizeof(auiProgram));
		free(pvRead);
	}
	TestBuildCommandLineCardHolds(TEST_CARD_WHOLE_IMAGE, "\\OS\\OS.SYS", "kernal");
	TestBuildCommandLineCardHolds(TEST_CARD_WHOLE_IMAGE, "\\BASE.TXT", "base");
	TestBuildCommandLineCardHolds(TEST_CARD_WHOLE_IMAGE, "\\EXTRA.TXT", "extra");
	TestBuildCommandLineCardHolds(TEST_CARD_WHOLE_IMAGE, "\\FOLDER\\INNER.TXT", "inner");
	TestBuildCommandLineCardHolds(TEST_CARD_WHOLE_IMAGE, "\\OS\\STARTUP.TXT", "console uart\r\nrun \\tiny.exe\r\n");
	pvRead = NULL;
	AssertFalse(FatGetFileFromImage(TEST_CARD_WHOLE_IMAGE, "\\OLD.TXT", &pvRead, &uiRead));
	free(pvRead);

#undef TEST_CARD_WHOLE_IMAGE
#undef TEST_CARD_WHOLE_TINY
	szSource.Kill();
	szBase.Kill();
	cConfiguration.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// -card when nothing the build makes would go on a card says why and
// builds nothing (it once made no card and said nothing): no run
// configuration builds the configuration, the one that does has no card
// file, or its card file has no Program for what is built.  With a
// Program for it the build goes on.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLineCardMissing(void)
{
	CTestBuildCommandLine	cCommandLine;
	CFileUtil				cFileUtil;

	//Beside Input's Workspace, at the same depth, as Program.sln reaches Libc65 by a relative path.
	cFileUtil.RemoveDir("Output" _FS_ "CardMissing");
	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "Workspace", "Output" _FS_ "CardMissing"));
	AssertTrue(cFileUtil.TouchDir("Output" _FS_ "CardMissing" _FS_ "Program" _FS_ ".run"));
	const char* aszCard[] = { "hcp65build", "Output" _FS_ "CardMissing" _FS_ "Program" _FS_ "Program.sln", "-config", "Debug|HCP65C816", "-card", "-quiet", "-libc65", TEST_COMMAND_LINE_LIBC65 };

	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(8, aszCard));
	AssertInt(BUILD_EXIT_USAGE, cCommandLine.Run(NULL));
	AssertString("-card makes no card: no run configuration builds Debug|HCP65C816, and there are none.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	TestBuildCommandLineWriteText("Output" _FS_ "CardMissing" _FS_ "Program" _FS_ ".run" _FS_ "Release.hcp65run",
		"<RunConfiguration Name=\"Release\" Configuration=\"Release|HCP65C816\" Card=\"..\\Card.hcp65card\"/>\n");
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(8, aszCard));
	AssertInt(BUILD_EXIT_USAGE, cCommandLine.Run(NULL));
	AssertString("-card makes no card: no run configuration builds Debug|HCP65C816.  There are: Release (Release|HCP65C816).", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	TestBuildCommandLineWriteText("Output" _FS_ "CardMissing" _FS_ "Program" _FS_ ".run" _FS_ "Plain.hcp65run",
		"<RunConfiguration Name=\"Plain\" Configuration=\"Debug|HCP65C816\">\n  <StartUp Line=\"\\p.exe\"/>\n</RunConfiguration>\n");
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(8, aszCard));
	AssertInt(BUILD_EXIT_USAGE, cCommandLine.Run(NULL));
	AssertString("-card makes no card: the run configuration Plain has no card file.", cCommandLine.GetLastLine());
	cCommandLine.Kill();

	TestBuildCommandLineWriteText("Output" _FS_ "CardMissing" _FS_ "Program" _FS_ "Other.hcp65card",
		"<Card Image=\"Output\\Other.img\">\n  <Program File=\"Output\\$(Platform)\\$(Configuration)\\other.exe\" Path=\"\\p.exe\"/>\n</Card>\n");
	TestBuildCommandLineWriteText("Output" _FS_ "CardMissing" _FS_ "Program" _FS_ ".run" _FS_ "Plain.hcp65run",
		"<RunConfiguration Name=\"Plain\" Configuration=\"Debug|HCP65C816\" Card=\"Other.hcp65card\">\n  <StartUp Line=\"\\p.exe\"/>\n</RunConfiguration>\n");
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(8, aszCard));
	AssertInt(BUILD_EXIT_USAGE, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.HasLine("-card makes no card: the card file Other.hcp65card of the run configuration Plain has no Program for what the startup solution builds: "));
	AssertTrue(cCommandLine.HasLine("Debug" _FS_ "p.exe."));
	AssertFalse(cFileUtil.Exists("Output" _FS_ "CardMissing" _FS_ "Program" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Debug" _FS_ "p.exe"));
	cCommandLine.Kill();

	//The workspace's card has a Program for p.exe: the build goes on.  Program has no start up to link
	//(UserStart), so its link fails; TestBuildCommandLineCardWhole puts a program on a card.
	TestBuildCommandLineWriteText("Output" _FS_ "CardMissing" _FS_ "Program" _FS_ ".run" _FS_ "Plain.hcp65run",
		"<RunConfiguration Name=\"Plain\" Configuration=\"Debug|HCP65C816\" Card=\"..\\Card.hcp65card\">\n  <StartUp Line=\"\\p.exe\"/>\n</RunConfiguration>\n");
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(8, aszCard));
	AssertInt(BUILD_EXIT_FAILED, cCommandLine.Run(NULL));
	AssertFalse(cCommandLine.HasLine("-card makes no card"));
	AssertTrue(cCommandLine.HasLine("The entry UserStart is not defined."));
	cCommandLine.Kill();
	cFileUtil.RemoveDir("Output" _FS_ "CardMissing");
}


//////////////////////////////////////////////////////////////////////////
//
// -card on a workspace makes the startup solution's card once, after the
// whole build, as a run does: a solution built before it (Coproc, which
// Host loads) is put on it after its base is copied.  -card made a card
// after each solution's build, so Coproc's, built first, found no card to
// open ("Could not read ...Host.img") and the build failed.
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLineCardWorkspace(void)
{
	CTestBuildCommandLine	cCommandLine;
	CFileUtil				cFileUtil;
	void*					pvRead;
	size					uiRead;

	//Beside Input's CardWorkspace, at the same depth, as its solutions reach HCP65's libraries by relative paths.
	cFileUtil.RemoveDir("Output" _FS_ "CardWorkspace");
	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "CardWorkspace", "Output" _FS_ "CardWorkspace"));
	AssertTrue(cFileUtil.Exists("Output" _FS_ "CardWorkspace" _FS_ "Host" _FS_ ".run" _FS_ "Host.hcp65run"));
	AssertTrue(cFileUtil.TouchDir("Output" _FS_ "CardWorkspace" _FS_ "Cards"));
	TestBuildCommandLineBlankCard("Output" _FS_ "CardWorkspace" _FS_ "Cards" _FS_ "Base.img");

	const char* aszCard[] = { "hcp65build", "Output" _FS_ "CardWorkspace" _FS_ "CardWorkspace" BUILD_WORKSPACE_EXTENSION, "-card", "-quiet", "-libc65", TEST_COMMAND_LINE_LIBC65 };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(6, aszCard));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertFalse(cCommandLine.HasLine("Could not"));
	cCommandLine.Kill();

	pvRead = NULL;
	uiRead = 0;
	AssertTrue(FatGetFileFromImage("Output" _FS_ "CardWorkspace" _FS_ "Host" _FS_ "Output" _FS_ "Host.img", "\\h.exe", &pvRead, &uiRead));
	AssertTrue(uiRead > 0);
	if (pvRead)
	{
		free(pvRead);
	}
	pvRead = NULL;
	uiRead = 0;
	AssertTrue(FatGetFileFromImage("Output" _FS_ "CardWorkspace" _FS_ "Host" _FS_ "Output" _FS_ "Host.img", "\\c.cop", &pvRead, &uiRead));
	AssertTrue(uiRead > 0);
	if (pvRead)
	{
		free(pvRead);
	}
	TestBuildCommandLineCardHolds("Output" _FS_ "CardWorkspace" _FS_ "Host" _FS_ "Output" _FS_ "Host.img", "\\OS\\STARTUP.TXT", "\\h.exe\r\n");
	cFileUtil.RemoveDir("Output" _FS_ "CardWorkspace");
}


//////////////////////////////////////////////////////////////////////////
//
// A workspace of two solutions built: each solution in the workspace's
// build order, a line naming it before its build (before, the IDE and
// hcp65build each stepped through the order themselves; now
// CWorkspaceBuild does it for both).
//
//////////////////////////////////////////////////////////////////////////
void TestBuildCommandLineWorkspace(void)
{
	CTestBuildCommandLine	cCommandLine;
	CBuildWorkspace			cWorkspace;
	CFileUtil				cFileUtil;
	CArrayInt				aiOrder;
	CChars					szFirst;
	CChars					szSecond;

	//Two solutions of Runtime's project, beside it as Runtime.sln is (its Libc65 is a path from there).
	cFileUtil.RemoveDir("Output" _FS_ "Both");
	AssertTrue(cFileUtil.CopyDir("Input" _FS_ "Runtime", "Output" _FS_ "Both"));
	AssertTrue(cFileUtil.Copy("Input" _FS_ "Runtime" _FS_ "Runtime.sln", "Output" _FS_ "Both" _FS_ "First.sln"));
	AssertTrue(cFileUtil.Copy("Input" _FS_ "Runtime" _FS_ "Runtime.sln", "Output" _FS_ "Both" _FS_ "Second.sln"));
	cWorkspace.Init();
	AssertTrue(cWorkspace.Open("Output" _FS_ "Both" _FS_ "First.sln"));
	AssertSize(1, cWorkspace.AddSolution("Output" _FS_ "Both" _FS_ "Second.sln"));
	cWorkspace.SetConfiguration("Release|HCP65C816");
	AssertTrue(cWorkspace.Write("Output" _FS_ "Both" _FS_ "Both" BUILD_WORKSPACE_EXTENSION));
	aiOrder.Init();
	cWorkspace.GetBuildOrder("Release|HCP65C816", &aiOrder);
	AssertSize(2, aiOrder.NumElements());
	szFirst.Init("------ ");
	szFirst.Append(cWorkspace.GetSolution((size)aiOrder.GetValue(0))->mcSolution.GetName());
	szFirst.Append(": Release|HCP65C816 ------");
	szSecond.Init("------ ");
	szSecond.Append(cWorkspace.GetSolution((size)aiOrder.GetValue(1))->mcSolution.GetName());
	szSecond.Append(": Release|HCP65C816 ------");
	aiOrder.Kill();
	cWorkspace.Kill();

	const char* aszWorkspace[] = { "hcp65build", "Output" _FS_ "Both" _FS_ "Both" BUILD_WORKSPACE_EXTENSION, "-libc65", TEST_COMMAND_LINE_LIBC65 };
	cCommandLine.Init();
	AssertTrue(cCommandLine.Parse(4, aszWorkspace));
	AssertInt(BUILD_EXIT_SUCCEEDED, cCommandLine.Run(NULL));
	AssertTrue(cCommandLine.FindLine(szFirst.Text()) != MAX_SIZE);
	AssertTrue(cCommandLine.FindLine(szSecond.Text()) != MAX_SIZE);
	AssertTrue(cCommandLine.FindLine(szFirst.Text()) < cCommandLine.FindLine(szSecond.Text()));
	cCommandLine.Kill();
	szSecond.Kill();
	szFirst.Kill();
	cFileUtil.RemoveDir("Output" _FS_ "Both");
}


void TestBuildCommandLine(void)
{
	BeginTests();

	TestBuildCommandLineParse();
	TestBuildCommandLineProgress();
	TestBuildCommandLineFindLibc65();
	TestBuildCommandLineRun();
	TestBuildCommandLinePlainNumbers();
	TestBuildCommandLinePlainPowerShell();
	TestBuildCommandLinePlainParse();
	TestBuildCommandLinePlainSameAsProject();
	TestBuildCommandLineOwnOptions();
	TestBuildCommandLineProfile();
	TestBuildCommandLinePlainEntry();
	TestBuildCommandLinePlainListings();
	TestBuildCommandLinePlainMissing();
	TestBuildCommandLinePlainLibc65On65C64();
	TestBuildCommandLinePlainCoprocessor();
	TestBuildCommandLinePlainSeldom();
	TestBuildCommandLineLayouts();
	TestBuildCommandLineCard();
	TestBuildCommandLineCardWhole();
	TestBuildCommandLineCardMissing();
	TestBuildCommandLineCardWorkspace();
	TestBuildCommandLineWorkspace();

	TestStatistics();
}

