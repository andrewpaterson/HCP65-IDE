#include "BaseLib/FileUtil.h"
#include "IndexLib/SolutionSettings.h"
#include "IndexLib/WorkspaceIncludes.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// The #includes FindIncludeDirectives finds in szText, a line each:
// "<line> <name>", then " next", " system" and " braces" as they are.
//
//////////////////////////////////////////////////////////////////////////
static void TestIncludeDirectivesCheck(const char* szText, const char* szExpected)
{
	CArrayIncludeDirectives	asDirectives;
	SIncludeDirective*		psDirective;
	CChars					szResult;
	size					i;

	asDirectives.Init();
	FindIncludeDirectives(szText, strlen(szText), &asDirectives);
	szResult.Init();
	for (i = 0; i < asDirectives.NumElements(); i++)
	{
		psDirective = asDirectives.Get(i);
		szResult.Append(psDirective->iLine + 1)->Append(' ');
		szResult.AppendSubString(szText, psDirective->uiNameStart, psDirective->uiNameEnd);
		szResult.Append(psDirective->bNext ? " next" : "")->Append(psDirective->bSystem ? " system" : "")->Append(psDirective->bInBraces ? " braces" : "")->AppendNewLine();
	}
	AssertString(szExpected, szResult.Text());
	szResult.Kill();
	asDirectives.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Lines that start #include in a string continued with a \, in a raw
// string and in a /* comment aren't #includes (TestPreprocessor.cpp's
// strings had them, and Optimise #includes put its new #includes among
// them).
//
//////////////////////////////////////////////////////////////////////////
void TestIncludeDirectivesLiterals(void)
{
	TestIncludeDirectivesCheck(
		"#include \"A.h\"\n"
		"const char* gsz = \"\\\n"
		"#include \\\"Lost.h\\\"\\n\\\n"
		"#include <Lost.h>\\n\";\n"
		"const char* gszRaw = R\"x(\n"
		"#include \"Raw.h\"\n"
		")x\";\n"
		"/* a comment\n"
		"#include \"Comment.h\"\n"
		"*/ int gi; /* another */\n"
		"#include \"B.h\"\n"
		"char gc = '\"';\n"
		"#include \"C.h\"\n",
		"1 A.h\n11 B.h\n13 C.h\n");
}


//////////////////////////////////////////////////////////////////////////
//
// An #include inside braces is code included as text (a table, a
// function's statements, an X-macro list); extern "C"'s braces and those
// on a directive's lines don't count, and two branches of an #if that
// each open a function's body open one.
//
//////////////////////////////////////////////////////////////////////////
void TestIncludeDirectivesBraces(void)
{
	TestIncludeDirectivesCheck(
		"#include \"A.h\"\n"
		"extern \"C\"\n"
		"{\n"
		"#include \"C.h\"\n"
		"}\n"
		"int gai[] =\n"
		"{\n"
		"#include \"Table.inl\"\n"
		"};\n"
		"#define BEGIN {\n"
		"#define BLOCK(x) \\\n"
		"\t{ x; \\\n"
		"\t{\n"
		"#include \"B.h\"\n"
		"#ifdef WIDE\n"
		"void Sum(int i) {\n"
		"#else\n"
		"void Sum(void) {\n"
		"#endif\n"
		"#include \"Sum.inc\"\n"
		"}\n"
		"#include <D.h>\n",
		"1 A.h\n4 C.h\n8 Table.inl braces\n14 B.h\n20 Sum.inc braces\n22 D.h system\n");
}


//////////////////////////////////////////////////////////////////////////
//
// GCC's #include_next is an #include that says it is one; a name that
// only starts with it isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestIncludeDirectivesNext(void)
{
	TestIncludeDirectivesCheck(
		"#include_next <math.h>\n"
		"# include_next \"A.h\"\n"
		"#include_nexts <B.h>\n"
		"#include <math.h>\n",
		"1 math.h next system\n2 A.h next\n4 math.h system\n");
}


//The folder TestSolutionSettingsFiles' paths are under: one absolute on the platform (a path from / has no drive
//on Windows, so the solution's folder would be put before it).
#ifdef _WIN32
#define TEST_CODE_ROOT	"C:/code"
#else
#define TEST_CODE_ROOT	"/code"
#endif


//////////////////////////////////////////////////////////////////////////
//
// A solution's files, as its settings name them: a path with * and ?,
// relative to the solution's folder, climbing out of it with ../; a
// folder and all in it; a name alone, a file of that name in the
// solution's folder or one the solution has as an item; in any case, with
// / or \; not a file of another folder.
//
//////////////////////////////////////////////////////////////////////////
void TestSolutionSettingsFiles(void)
{
	SSolutionSettings	sSettings;

	sSettings.Init();
	sSettings.szTestData.Set("TestUnit*.cpp; Input\\ ;Data/Head?.h");
	AssertTrue(sSettings.IsTestData(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/TestUnit1.cpp", false));
	AssertTrue(sSettings.IsTestData(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/Deep/testunit22.CPP", false));
	AssertTrue(sSettings.IsTestData(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/Input/Any/File.h", false));
	AssertTrue(sSettings.IsTestData(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/Data/Head1.h", false));
	AssertFalse(sSettings.IsTestData(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/Data/Head12.h", false));
	AssertFalse(sSettings.IsTestData(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/Deep/Data/Head1.h", false));
	AssertFalse(sSettings.IsTestData(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/TestUnit.h", false));
	AssertFalse(sSettings.IsTestData(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Other/TestUnit1.cpp", false));
	AssertTrue(sSettings.IsTestData(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Other/TestUnit1.cpp", true));
	AssertFalse(sSettings.IsTestData(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/InputFile.cpp", false));
	AssertFalse(sSettings.IsExported(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/TestUnit1.cpp", false));

	sSettings.szExported.Set("../Lib/TestLib/Assert.h;../Lib/Bundle/");
	AssertTrue(sSettings.IsExported(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Lib/TestLib/Assert.h", false));
	AssertTrue(sSettings.IsExported(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/../Lib/TestLib/assert.H", false));
	AssertTrue(sSettings.IsExported(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Lib/Bundle/All.h", false));
	AssertFalse(sSettings.IsExported(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Lib/TestLib/AssertStatistics.h", true));
	AssertFalse(sSettings.IsExported(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/Lib/TestLib/Assert.h", false));

	sSettings.szTestData.Set("");
	AssertFalse(sSettings.IsTestData(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/TestUnit1.cpp", false));
	sSettings.Kill();

	AssertTrue(IsInSolutionFolder(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/Deep/A.h"));
	AssertFalse(IsInSolutionFolder(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/TestOther/A.h"));
	AssertFalse(IsInSolutionFolder(TEST_CODE_ROOT "/Test/Test.sln", "\\\\wsl$\\Ubuntu\\usr\\include\\stdio.h"));
	AssertFalse(IsInSolutionFolder(TEST_CODE_ROOT "/Test/Test.sln", "//wsl$/Ubuntu/usr/include/stdio.h"));
}


//////////////////////////////////////////////////////////////////////////
//
// A solution's settings written to its .hcp65solution and read again:
// each only if it is given; none read for a solution without one.
//
//////////////////////////////////////////////////////////////////////////
void TestSolutionSettingsFile(void)
{
	SSolutionSettings	sSettings;
	CFileUtil			cFileUtil;
	CChars				szFile;

	cFileUtil.MakeDir("Output/SolutionSettings");
	cFileUtil.Delete("Output/SolutionSettings/Test.hcp65solution");
	szFile.Init();
	AssertString("Output/SolutionSettings/Test.hcp65solution", AppendSolutionSettingsFile("Output/SolutionSettings/Test.sln", &szFile));
	szFile.Kill();

	sSettings.Init();
	AssertFalse(sSettings.Read("Output/SolutionSettings/Test.sln"));
	sSettings.szExported.Set("../TestLib/Assert.h");
	AssertTrue(sSettings.Write("Output/SolutionSettings/Test.sln"));
	sSettings.Kill();

	sSettings.Init();
	sSettings.szTestData.Set("Left.cpp");
	AssertTrue(sSettings.Read("Output/SolutionSettings/Test.sln"));
	AssertString("", sSettings.szTestData.Text());
	AssertString("../TestLib/Assert.h", sSettings.szExported.Text());
	sSettings.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The #includes a file needs though it names nothing of theirs, as
// Optimise #includes keeps them: "File>Include" entries, the file from
// the solution's folder.  A file's are replaced together; another's are
// left; they are written and read with the rest.
//
//////////////////////////////////////////////////////////////////////////
void TestSolutionSettingsNeeded(void)
{
	SSolutionSettings	sSettings;
	CArrayChars			aszIncludes;
	CFileUtil			cFileUtil;

	sSettings.Init();
	aszIncludes.Init();
	aszIncludes.Add("IROpcode.h");
	aszIncludes.Add("BaseLib/Numbers.h");
	AssertTrue(sSettings.SetNeeded(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/Deep/IRBlock.h", &aszIncludes));
	AssertString("Deep/IRBlock.h>IROpcode.h;Deep/IRBlock.h>BaseLib/Numbers.h", sSettings.szNeeded.Text());
	AssertFalse(sSettings.SetNeeded(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/Deep/IRBlock.h", &aszIncludes));
	AssertTrue(sSettings.IsNeeded(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/Deep/IRBlock.h", "IROpcode.h"));
	AssertTrue(sSettings.IsNeeded(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/deep/irblock.H", "BaseLib/Numbers.h"));
	AssertFalse(sSettings.IsNeeded(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/Deep/IRBlock.h", "Other.h"));
	AssertFalse(sSettings.IsNeeded(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/IRBlock.h", "IROpcode.h"));

	aszIncludes.ReInit();
	aszIncludes.Add("NameSet.h");
	AssertTrue(sSettings.SetNeeded(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Lib/PPHeaderCache.h", &aszIncludes));
	AssertString("Deep/IRBlock.h>IROpcode.h;Deep/IRBlock.h>BaseLib/Numbers.h;../Lib/PPHeaderCache.h>NameSet.h", sSettings.szNeeded.Text());
	AssertTrue(sSettings.IsNeeded(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Lib/PPHeaderCache.h", "NameSet.h"));

	aszIncludes.ReInit();
	AssertTrue(sSettings.SetNeeded(TEST_CODE_ROOT "/Test/Test.sln", TEST_CODE_ROOT "/Test/Deep/IRBlock.h", &aszIncludes));
	AssertString("../Lib/PPHeaderCache.h>NameSet.h", sSettings.szNeeded.Text());
	aszIncludes.Kill();

	cFileUtil.MakeDir("Output/SolutionSettings");
	AssertTrue(sSettings.Write("Output/SolutionSettings/Needed.sln"));
	sSettings.szNeeded.Set("");
	AssertTrue(sSettings.Read("Output/SolutionSettings/Needed.sln"));
	AssertString("../Lib/PPHeaderCache.h>NameSet.h", sSettings.szNeeded.Text());
	sSettings.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWorkspaceIncludes(void)
{
	BeginTests();

	TestIncludeDirectivesLiterals();
	TestIncludeDirectivesBraces();
	TestIncludeDirectivesNext();
	TestSolutionSettingsFiles();
	TestSolutionSettingsFile();
	TestSolutionSettingsNeeded();

	TestStatistics();
}
