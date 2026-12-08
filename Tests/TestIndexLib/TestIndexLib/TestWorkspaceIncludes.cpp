#include "BaseLib/FileUtil.h"
#include "IndexLib/ProjectProperties.h"
#include "IndexLib/WorkspaceIncludes.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// The #includes FindIncludeDirectives finds in szText, a line each:
// "<line> <name>", then " system" and " braces" as they are.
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
		szResult.Append(psDirective->bSystem ? " system" : "")->Append(psDirective->bInBraces ? " braces" : "")->AppendNewLine();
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
// them: IncludesPlan.txt B2).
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
// each open a function's body open one (IncludesPlan.txt B1).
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
// A project's test data, as its properties name it: a name in any of its
// folders, a path with * and ?, a folder and all in it; in any case, with
// / or \; not a file of another folder (IncludesPlan.txt B3).
//
//////////////////////////////////////////////////////////////////////////
void TestProjectPropertiesTestData(void)
{
	SProjectProperties	sProperties;

	sProperties.Init();
	sProperties.szTestData.Set("TestUnit*.cpp; Input\\ ;Data/Head?.h");
	AssertTrue(sProperties.IsTestData("/code/Test/Test.vcxproj", "/code/Test/TestUnit1.cpp"));
	AssertTrue(sProperties.IsTestData("/code/Test/Test.vcxproj", "/code/Test/Deep/testunit22.CPP"));
	AssertTrue(sProperties.IsTestData("/code/Test/Test.vcxproj", "/code/Test/Input/Any/File.h"));
	AssertTrue(sProperties.IsTestData("/code/Test/Test.vcxproj", "/code/Test/Data/Head1.h"));
	AssertFalse(sProperties.IsTestData("/code/Test/Test.vcxproj", "/code/Test/Data/Head12.h"));
	AssertFalse(sProperties.IsTestData("/code/Test/Test.vcxproj", "/code/Test/Deep/Data/Head1.h"));
	AssertFalse(sProperties.IsTestData("/code/Test/Test.vcxproj", "/code/Test/TestUnit.h"));
	AssertFalse(sProperties.IsTestData("/code/Test/Test.vcxproj", "/code/Other/TestUnit1.cpp"));
	AssertFalse(sProperties.IsTestData("/code/Test/Test.vcxproj", "/code/Test/InputFile.cpp"));
	sProperties.szTestData.Set("");
	AssertFalse(sProperties.IsTestData("/code/Test/Test.vcxproj", "/code/Test/TestUnit1.cpp"));
	sProperties.Kill();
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
	TestProjectPropertiesTestData();

	TestStatistics();
}
