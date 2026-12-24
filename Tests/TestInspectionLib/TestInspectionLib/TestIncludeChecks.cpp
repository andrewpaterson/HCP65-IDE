#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BuildLib/BuildWorkspace.h"
#include "IndexLib/SolutionSettings.h"
#include "IndexLib/WorkspaceIndex.h"
#include "TestLib/Assert.h"
#include "InspectionLib/Analysis.h"
#include "IndexText.h"


#define TEST_INCLUDE_CHECKS_FOLDER		"Input" _FS_ "Includes"
#define TEST_INCLUDE_CHECKS_SOLUTION	"Input" _FS_ "Includes" _FS_ "Includes.sln"
#define TEST_INCLUDE_FAULTS_FOLDER		"Input" _FS_ "IncludeFaults"
#define TEST_INCLUDE_FAULTS_SOLUTION	"Input" _FS_ "IncludeFaults" _FS_ "IncludeFaults.sln"


//////////////////////////////////////////////////////////////////////////
//
// The Includes solution indexed and analysed by the check szOnly, with
// the workspace the includes checks read (its files from the disk),
// printed with its files relative to its folder.
//
//////////////////////////////////////////////////////////////////////////
char* AnalyseIncludesSolution(const char* szOnly, CChars* pszDest, const char* szSolution = TEST_INCLUDE_CHECKS_SOLUTION, const char* szFolder = TEST_INCLUDE_CHECKS_FOLDER)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CDiskFileTexts		cTexts;
	CAnalysis			cAnalysis;
	CFileUtil			cFileUtil;
	CChars				szRoot;

	cWorkspace.Init();
	AssertTrue(cWorkspace.Open(szSolution));
	cIndex.Init(&cWorkspace);
	cIndex.StartIndexing();
	cIndex.WaitForIndexing();

	szRoot.Init(szFolder);
	cFileUtil.FullPath(&szRoot);
	cAnalysis.Init(cIndex.GetIndex(), szRoot.Text());
	cAnalysis.AddInspections(szOnly);
	cAnalysis.SetWorkspace(&cIndex, &cTexts);
	cAnalysis.Run();
	PrintAnalysis(&cAnalysis, pszDest);
	cAnalysis.Kill();
	szRoot.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
	return pszDest->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// Two headers that #include each other, once, at the first; a header
// that #includes itself, which no unit #includes (the projects' headers
// are looked at, not only the index's).  Not A.cpp and B.cpp, which
// #include each other's library's headers.
//
//////////////////////////////////////////////////////////////////////////
void TestHeaderIncludeCycleFound(void)
{
	CChars	sz;

	AssertString("\
LibA/A.h:3:1: note: [HeaderIncludeCycle] A.h, A2.h and back to A.h #include each other in turn: which comes first decides what each sees.  Break the cycle with a forward declaration, or move what they share into a header of its own.\n\
LibA/Self.h:3:1: note: [HeaderIncludeCycle] Self.h #includes itself: its include guard makes the #include do nothing.  Remove it.\n\
Analysed 11 files: 0 warnings, 2 for review, 0 suppressed.\n\
  HeaderIncludeCycle (review): 2\n", AnalyseIncludesSolution("HeaderIncludeCycle", &sz));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// LibA's A.cpp #includes LibB's B.h and LibB's B.cpp LibA's A.h: a
// cycle, broken at the first edge with the fewest #includes (one each).
//
//////////////////////////////////////////////////////////////////////////
void TestLayerViolationCycle(void)
{
	CChars	sz;

	AssertString("\
LibA/A.cpp:2:11: note: [LayerViolation] LibA #includes LibB's B.h, but LibB reaches LibA too (LibB > LibA): neither is below the other.  Of the cycle's #includes these are the fewest: move what they need into LibA, or below both.\n\
Analysed 11 files: 0 warnings, 1 for review, 0 suppressed.\n\
  LayerViolation (review): 1\n", AnalyseIncludesSolution("LayerViolation", &sz));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// High #includes Low's header, and Other is beside them.  Low's CountPort
// and Other's write out what High's IsHighPort returns, which neither can
// call.  High's CountSlot is told of Low's IsSlot, not Other's
// IsOtherSlot, which has the same expression and is found first; and
// IsSlot and IsOtherSlot, neither of which can call the other, are both
// kept.
//
//////////////////////////////////////////////////////////////////////////
void TestHelperBypassedLayers(void)
{
	CChars	sz;

	AssertString("\
High/High.cpp:11:1: note: [HelperBypassed] IsHighSlot returns what IsSlot (Low.cpp:8) does.  Keep one.\n\
High/High.cpp:19:2: note: [HelperBypassed] This is what IsSlot (Low.cpp:8) returns.  Call it.\n\
Analysed 6 files: 0 warnings, 2 for review, 0 suppressed.\n\
  HelperBypassed (review): 2\n", AnalyseIncludesSolution("HelperBypassed", &sz, "Input" _FS_ "Layers" _FS_ "Layers.sln", "Input" _FS_ "Layers"));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// LibB's Hygiene.cpp names nothing of B.h, nor does Sizes.h: those
// #includes go.  Hygiene.cpp uses Helpers.h's functions and only a macro of
// Sizes.h: those stay.  All.h is only #includes, for its #includers.  Of
// Helpers.h's functions Twice, not inline, static, a template or defined
// in its class, and CHelper::Put, defined outside it, are defined again in
// each unit: Hygiene.cpp and Twice.cpp #include it.
//
//////////////////////////////////////////////////////////////////////////
void TestIncludeHygieneFound(void)
{
	CChars	sz;

	AssertString("\
LibB/Helpers.h:8:5: note: [IncludeHygiene] Twice(int) is defined in a header without inline, and 2 units #include it: each defines it, so two linked into one program don't link.  Make it inline, or move its body to a source file.\n\
LibB/Helpers.h:41:14: note: [IncludeHygiene] CHelper::Put() is defined in a header without inline, and 2 units #include it: each defines it, so two linked into one program don't link.  Make it inline, or move its body to a source file.\n\
LibB/Hygiene.cpp:1:11: note: [IncludeHygiene] Nothing this file names comes from \"LibB/B.h\", nor any macro of it: remove the #include (Optimise #includes, Ctrl+Alt+O, does).\n\
LibB/Sizes.h:3:11: note: [IncludeHygiene] Nothing this file names comes from \"LibB/B.h\", nor any macro of it: remove the #include (Optimise #includes, Ctrl+Alt+O, does, and gives the files that needed it through this one their own).\n\
Analysed 11 files: 0 warnings, 4 for review, 0 suppressed.\n\
  IncludeHygiene (review): 4\n", AnalyseIncludesSolution("IncludeHygiene", &sz));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE checks' IncludeFaults, IncludeHygiene's share: Rack.h's Slots.h
// and Text.cpp's Spare.h go; not the #includes of code included as text
// (Table.cpp), the test data (SampleUnit.cpp), those named only in a
// macro, a template or an #ifdef (Scale.h, Box.h, Port.cpp), nor
// Text.cpp's strings' #include lines.
//
//////////////////////////////////////////////////////////////////////////
void TestIncludeHygieneFaults(void)
{
	CChars	sz;

	AssertString("\
Rack.h:3:11: note: [IncludeHygiene] Nothing this file names comes from \"Slots.h\", nor any macro of it: remove the #include (Optimise #includes, Ctrl+Alt+O, does, and gives the files that needed it through this one their own).\n\
Text.cpp:1:11: note: [IncludeHygiene] Nothing this file names comes from \"Spare.h\", nor any macro of it: remove the #include (Optimise #includes, Ctrl+Alt+O, does).\n\
Analysed 32 files: 0 warnings, 2 for review, 0 suppressed.\n\
  IncludeHygiene (review): 2\n", AnalyseIncludesSolution("IncludeHygiene", &sz, TEST_INCLUDE_FAULTS_SOLUTION, TEST_INCLUDE_FAULTS_FOLDER));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// IncludeFaults with Rack.h an exported header (its solution's settings
// say so): its #include of Slots.h, which it names nothing of, is what it
// gives its includers, so only Text.cpp's Spare.h goes.
//
//////////////////////////////////////////////////////////////////////////
void TestIncludeHygieneExported(void)
{
	CFileUtil			cFileUtil;
	SSolutionSettings	sSettings;
	CChars				sz;

	cFileUtil.RemoveDir("Output" _FS_ "IncludeFaultsExported");
	AssertTrue(cFileUtil.CopyDir(TEST_INCLUDE_FAULTS_FOLDER, "Output" _FS_ "IncludeFaultsExported"));
	sSettings.Init();
	AssertTrue(sSettings.Read("Output" _FS_ "IncludeFaultsExported" _FS_ "IncludeFaults.sln"));
	sSettings.szExported.Set("Rack.h");
	AssertTrue(sSettings.Write("Output" _FS_ "IncludeFaultsExported" _FS_ "IncludeFaults.sln"));
	sSettings.Kill();

	AssertString("\
Text.cpp:1:11: note: [IncludeHygiene] Nothing this file names comes from \"Spare.h\", nor any macro of it: remove the #include (Optimise #includes, Ctrl+Alt+O, does).\n\
Analysed 32 files: 0 warnings, 1 for review, 0 suppressed.\n\
  IncludeHygiene (review): 1\n", AnalyseIncludesSolution("IncludeHygiene", &sz, "Output" _FS_ "IncludeFaultsExported" _FS_ "IncludeFaults.sln", "Output" _FS_ "IncludeFaultsExported"));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file of the copy of a solution, written over if it is there.
//
//////////////////////////////////////////////////////////////////////////
static void WriteIncludeFaultsFile(const char* szFolder, const char* szName, const char* szText)
{
	CTextFile	cFile;
	CChars		szPath;

	szPath.Init(szFolder)->Append(_FS_)->Append(szName);
	cFile.Init(szText);
	AssertTrue(cFile.Write(szPath.Text()));
	cFile.Kill();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file written into the copy of a solution, and the copy's project
// given it.
//
//////////////////////////////////////////////////////////////////////////
static void AddIncludeFaultsFile(const char* szFolder, const char* szName, const char* szText, bool bUnit)
{
	CTextFile	cFile;
	CChars		szPath;
	CChars		szProject;
	CChars		szItem;

	WriteIncludeFaultsFile(szFolder, szName, szText);

	szPath.Init(szFolder)->Append(_FS_ "IncludeFaults.vcxproj");
	cFile.Init();
	AssertTrue(cFile.Read(szPath.Text()));
	szProject.Init(cFile.Text());
	cFile.Kill();
	szItem.Init(bUnit ? "    <ClCompile Include=\"Text.cpp\" />\r\n" : "    <ClInclude Include=\"Spare.h\" />\r\n");
	szItem.Append(bUnit ? "    <ClCompile Include=\"" : "    <ClInclude Include=\"")->Append(szName)->Append("\" />\r\n");
	AssertInt(1, (int)szProject.Replace(bUnit ? "    <ClCompile Include=\"Text.cpp\" />\r\n" : "    <ClInclude Include=\"Spare.h\" />\r\n", szItem.Text()));
	cFile.Init(szProject.Text());
	AssertTrue(cFile.Write(szPath.Text()));
	cFile.Kill();
	szItem.Kill();
	szProject.Kill();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// IncludeFaults with Chunk.h, whose CHUNK_SIZE uses Units.h's MB without
// #including it, and Pad.cpp, which expands CHUNK_SIZE: Pad.cpp's
// #include of Units.h stays, its macro used in a macro it uses.
//
//////////////////////////////////////////////////////////////////////////
void TestIncludeHygieneMacroBody(void)
{
	CFileUtil	cFileUtil;
	CChars		sz;

	cFileUtil.RemoveDir("Output" _FS_ "IncludeFaultsMacroBody");
	AssertTrue(cFileUtil.CopyDir(TEST_INCLUDE_FAULTS_FOLDER, "Output" _FS_ "IncludeFaultsMacroBody"));
	AddIncludeFaultsFile("Output" _FS_ "IncludeFaultsMacroBody", "Chunk.h", "#define CHUNK_SIZE\t(6 MB)\n", false);
	AddIncludeFaultsFile("Output" _FS_ "IncludeFaultsMacroBody", "Units.h", "#define MB\t*(1024LL*1024LL)\n", false);
	AddIncludeFaultsFile("Output" _FS_ "IncludeFaultsMacroBody", "Pad.cpp", "#include \"Chunk.h\"\n#include \"Units.h\"\n\nlong long PadSize(void)\n{\n\treturn CHUNK_SIZE;\n}\n", true);

	AssertString("\
Rack.h:3:11: note: [IncludeHygiene] Nothing this file names comes from \"Slots.h\", nor any macro of it: remove the #include (Optimise #includes, Ctrl+Alt+O, does, and gives the files that needed it through this one their own).\n\
Text.cpp:1:11: note: [IncludeHygiene] Nothing this file names comes from \"Spare.h\", nor any macro of it: remove the #include (Optimise #includes, Ctrl+Alt+O, does).\n\
Analysed 35 files: 0 warnings, 2 for review, 0 suppressed.\n\
  IncludeHygiene (review): 2\n", AnalyseIncludesSolution("IncludeHygiene", &sz, "Output" _FS_ "IncludeFaultsMacroBody" _FS_ "IncludeFaults.sln", "Output" _FS_ "IncludeFaultsMacroBody"));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// IncludeFaults with a comment above the #includes nothing comes from:
// one naming the check keeps the finding out and counts it, in a file with
// nothing after its #include (Text.cpp, which isn't counted as analysed:
// the index has nothing of it) and with the check named beside
// another and the reason on two lines (Rack.h).  One naming another check
// doesn't, nor one with a blank line under it, nor one above the #include
// before it.
//
//////////////////////////////////////////////////////////////////////////
void TestIncludeHygieneKept(void)
{
	CFileUtil	cFileUtil;
	CChars		sz;

	cFileUtil.RemoveDir("Output" _FS_ "IncludeFaultsKept");
	AssertTrue(cFileUtil.CopyDir(TEST_INCLUDE_FAULTS_FOLDER, "Output" _FS_ "IncludeFaultsKept"));
	WriteIncludeFaultsFile("Output" _FS_ "IncludeFaultsKept", "Text.cpp", "//noinspection IncludeHygiene: another build's code needs it.\n#include \"Spare.h\"\n");
	WriteIncludeFaultsFile("Output" _FS_ "IncludeFaultsKept", "Rack.h",
		"#ifndef __RACK_H__\n#define __RACK_H__\n//noinspection NearDuplicate, IncludeHygiene: another build's code\n//needs it.\n#include \"Slots.h\"\n\nclass CRack\n{\npublic:\n	int	miHeight;\n};\n\n\n#endif // __RACK_H__\n");
	AddIncludeFaultsFile("Output" _FS_ "IncludeFaultsKept", "Other.cpp", "//noinspection NearDuplicate: not this check.\n#include \"Spare.h\"\n\nint giOther;\n", true);
	AddIncludeFaultsFile("Output" _FS_ "IncludeFaultsKept", "Apart.cpp", "//noinspection IncludeHygiene: nothing is on the next line.\n\n#include \"Spare.h\"\n\nint giApart;\n", true);
	AddIncludeFaultsFile("Output" _FS_ "IncludeFaultsKept", "Second.cpp", "//noinspection IncludeHygiene: the first only.\n#include \"Spare.h\"\n#include \"Slots.h\"\n\nint giSecond;\n", true);

	AssertString("\
Apart.cpp:3:11: note: [IncludeHygiene] Nothing this file names comes from \"Spare.h\", nor any macro of it: remove the #include (Optimise #includes, Ctrl+Alt+O, does).\n\
Other.cpp:2:11: note: [IncludeHygiene] Nothing this file names comes from \"Spare.h\", nor any macro of it: remove the #include (Optimise #includes, Ctrl+Alt+O, does).\n\
Second.cpp:3:11: note: [IncludeHygiene] Nothing this file names comes from \"Slots.h\", nor any macro of it: remove the #include (Optimise #includes, Ctrl+Alt+O, does).\n\
Analysed 34 files: 0 warnings, 3 for review, 3 suppressed.\n\
  IncludeHygiene (review): 3, 3 suppressed\n", AnalyseIncludesSolution("IncludeHygiene", &sz, "Output" _FS_ "IncludeFaultsKept" _FS_ "IncludeFaults.sln", "Output" _FS_ "IncludeFaultsKept"));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIncludeChecks(void)
{
	BeginTests();

	TestHeaderIncludeCycleFound();
	TestLayerViolationCycle();
	TestHelperBypassedLayers();
	TestIncludeHygieneFound();
	TestIncludeHygieneFaults();
	TestIncludeHygieneExported();
	TestIncludeHygieneMacroBody();
	TestIncludeHygieneKept();

	TestStatistics();
}
