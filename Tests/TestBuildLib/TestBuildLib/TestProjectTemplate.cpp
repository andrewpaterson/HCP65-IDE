#include <stdlib.h>
#include <string.h>
#ifdef LINUX_GNU
#include <sys/stat.h>
#endif // LINUX_GNU
#include "BaseLib/FileUtil.h"
#include "BaseLib/DiskFile.h"
#include "BuildLib/ProjectTemplate.h"
#include "TestLib/Assert.h"


//A copy of Input/ProjectTemplate: Shared (a project outside the template, which its projects and solutions name) and
//Templates/Words, the template (NewProjectPlan.txt step 1).
#define TEST_PROJECT_TEMPLATE_INPUT		"Input" _FS_ "ProjectTemplate"
#define TEST_PROJECT_TEMPLATE_ROOT		"Output" _FS_ "ProjectTemplate"
#define TEST_PROJECT_TEMPLATE_WORDS		TEST_PROJECT_TEMPLATE_ROOT _FS_ "Templates" _FS_ "Words"
#define TEST_PROJECT_TEMPLATE_MADE		TEST_PROJECT_TEMPLATE_ROOT _FS_ "Made" _FS_ "Deeper"

//The GUIDs Input's projects and solutions have.
#define TEST_PROJECT_TEMPLATE_SHARED_GUID	"0F1E2D3C-4B5A-4978-8695-A4B3C2D1E0F9"
#define TEST_PROJECT_TEMPLATE_WORDS_GUID	"11111111-2222-4333-8444-555555555555"
#define TEST_PROJECT_TEMPLATE_HOST_GUID		"66666666-7777-4888-9999-AAAAAAAAAAAA"
#define TEST_PROJECT_TEMPLATE_WORDS_SLN		"ABCDEF01-2345-4678-89AB-CDEF01234567"
#define TEST_PROJECT_TEMPLATE_HOST_SLN		"76543210-FEDC-4A98-B654-3210FEDCBA98"


//////////////////////////////////////////////////////////////////////////
//
// szFile's bytes in pszDest; false if it can't be read.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadTestTemplateFile(const char* szFile, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	char*		pcData;
	size		uiSize;

	pszDest->Set("");
	pcData = (char*)cFileUtil.ReadAll(szFile, &uiSize);
	if (pcData == NULL)
	{
		return false;
	}
	pszDest->Append(pcData, uiSize);
	free(pcData);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// szText written to szFile.
//
//////////////////////////////////////////////////////////////////////////
static void WriteTestTemplateFile(const char* szFile, const char* szText)
{
	CFileUtil	cFileUtil;
	CDiskFile	cFile;

	cFileUtil.TouchDir(szFile, true);
	cFile.Init(szFile);
	AssertTrue(cFile.Open(EFM_Write_Replace));
	cFile.Write(szText, strlen(szText), 1);
	cFile.Close();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The GUID after szMark in szText (36 characters), or "".
//
//////////////////////////////////////////////////////////////////////////
static void GetTestTemplateGuid(const char* szText, const char* szMark, CChars* pszDest)
{
	const char*	szFound;

	pszDest->Set("");
	szFound = strstr(szText, szMark);
	if ((szFound != NULL) && (strlen(szFound + strlen(szMark)) >= 36))
	{
		pszDest->AppendSubString(szFound + strlen(szMark), 36);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A fresh copy of Input's template in Output, with what builds and the
// IDE would leave in it (which isn't copied).
//
//////////////////////////////////////////////////////////////////////////
static void TestProjectTemplateCopyInput(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(TEST_PROJECT_TEMPLATE_ROOT);
	cFileUtil.MakeDir("Output");
	AssertTrue(cFileUtil.CopyDir(TEST_PROJECT_TEMPLATE_INPUT, TEST_PROJECT_TEMPLATE_ROOT));
	WriteTestTemplateFile(TEST_PROJECT_TEMPLATE_WORDS _FS_ "Words" _FS_ "Output" _FS_ "HCP65C816" _FS_ "Debug" _FS_ "words.cop", "COP");
	WriteTestTemplateFile(TEST_PROJECT_TEMPLATE_WORDS _FS_ "Host" _FS_ "Listing" _FS_ "Host.lst", "LISTING");
	WriteTestTemplateFile(TEST_PROJECT_TEMPLATE_WORDS _FS_ "Host" _FS_ "Host.hcp65user", "<User/>");
	WriteTestTemplateFile(TEST_PROJECT_TEMPLATE_WORDS _FS_ "Words.layout.user", "<Layout/>");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestProjectTemplateRead(void)
{
	CProjectTemplate	cTemplate;
	CArrayChars			aszTemplates;
	CChars				szWhyNot;
	CChars				szFolder;

	TestProjectTemplateCopyInput();
	szWhyNot.Init();
	cTemplate.Init();
	AssertTrue(cTemplate.Read(TEST_PROJECT_TEMPLATE_WORDS, &szWhyNot));
	AssertString("Words program", cTemplate.GetName());
	AssertString("A program and the host that runs it.", cTemplate.GetDescription());
	AssertString("Words", cTemplate.GetWord());
	AssertString("Words.hcp65workspace", cTemplate.GetOpen());
	AssertFalse(cTemplate.Read(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Shared", &szWhyNot));
	AssertTrue(szWhyNot.EndsWith("isn't a project template's description."));

	//A description that names a file to open that isn't there, or a word that isn't letters and digits.
	WriteTestTemplateFile(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Bad" _FS_ "Template.xml", "<ProjectTemplate Name=\"Bad\" Word=\"Bad\" Open=\"Bad.sln\"/>");
	AssertFalse(cTemplate.Read(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Bad", &szWhyNot));
	AssertTrue(szWhyNot.EndsWith("'s Open isn't a file of the template."));
	WriteTestTemplateFile(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Bad" _FS_ "Template.xml", "<ProjectTemplate Name=\"Bad\" Word=\"Bad_Word\" Open=\"Template.xml\"/>");
	AssertFalse(cTemplate.Read(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Bad", &szWhyNot));
	AssertTrue(szWhyNot.EndsWith("'s Word isn't letters and digits."));
	cTemplate.Kill();

	//Only the folders with a Template.xml are templates.
	aszTemplates.Init();
	FindProjectTemplates(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Templates", &aszTemplates);
	AssertSize(1, aszTemplates.NumElements());
	szFolder.Init();
	if (aszTemplates.NumElements() == 1)
	{
		CFileUtil().GetFileName(&szFolder, aszTemplates.GetText(0));
	}
	AssertString("Words", szFolder.Text());
	szFolder.Kill();
	aszTemplates.Kill();
	szWhyNot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestProjectTemplateReplaceWord(void)
{
	CProjectTemplate	cTemplate;
	CChars				szWhyNot;
	CChars				szResult;

	szWhyNot.Init();
	szResult.Init();
	cTemplate.Init();
	AssertTrue(cTemplate.Read(TEST_PROJECT_TEMPLATE_WORDS, &szWhyNot));

	cTemplate.ReplaceWord("SWordsJob WORDS_ID words.cop __WORDS_JOB_H__ Words/Words.sln", "Mandel", &szResult, true);
	AssertString("SMandelJob MANDEL_ID mandel.cop __MANDEL_JOB_H__ Mandel/Mandel.sln", szResult.Text());
	cTemplate.ReplaceWord("Swords WORDSMITH wordsmith Words2 2words MyWords", "Mandel", &szResult, true);
	AssertString("Swords WORDSMITH wordsmith Words2 2words MyWords", szResult.Text());
	cTemplate.ReplaceWord("words of wisdom, and words", "Mandel", &szResult, true);
	AssertString("words of wisdom, and mandel", szResult.Text());
	cTemplate.ReplaceWord("words of wisdom", "Mandel", &szResult, false);
	AssertString("mandel of wisdom", szResult.Text());

	cTemplate.Kill();
	szResult.Kill();
	szWhyNot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestProjectTemplateNames(void)
{
	CFileUtil	cFileUtil;
	CChars		szWhyNot;

	szWhyNot.Init();
	AssertTrue(IsProjectNameUsable("Mandel", &szWhyNot));
	AssertTrue(IsProjectNameUsable("Fft2", &szWhyNot));
	AssertFalse(IsProjectNameUsable("", &szWhyNot));
	AssertString("A name is needed.", szWhyNot.Text());
	AssertFalse(IsProjectNameUsable("mandel", &szWhyNot));
	AssertString("A name starts with a capital letter.", szWhyNot.Text());
	AssertFalse(IsProjectNameUsable("Mandel_Brot", &szWhyNot));
	AssertString("A name has only letters and digits.", szWhyNot.Text());
	AssertFalse(IsProjectNameUsable("Mandel Brot", &szWhyNot));
	AssertFalse(IsProjectNameUsable("AbcdefghijabcdefghijabcdefghijabcdefghijabcdefghijabcdefghijABCDE", &szWhyNot));
	AssertString("A name is at most 64 letters and digits.", szWhyNot.Text());

	cFileUtil.MakeDir(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Locations" _FS_ "Empty");
	WriteTestTemplateFile(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Locations" _FS_ "Full" _FS_ "Notes.txt", "Taken");
	WriteTestTemplateFile(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Locations" _FS_ "File", "A file");
	AssertTrue(IsProjectLocationUsable(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Locations", "Absent", &szWhyNot));
	AssertTrue(IsProjectLocationUsable(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Locations", "Empty", &szWhyNot));
	AssertTrue(IsProjectLocationUsable(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Nowhere" _FS_ "Yet", "Mandel", &szWhyNot));
	AssertFalse(IsProjectLocationUsable(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Locations", "Full", &szWhyNot));
	AssertTrue(szWhyNot.EndsWith("Full has files in it already."));
	AssertFalse(IsProjectLocationUsable(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Locations", "File", &szWhyNot));
	AssertTrue(szWhyNot.EndsWith("File is a file already."));
	AssertFalse(IsProjectLocationUsable(TEST_PROJECT_TEMPLATE_ROOT _FS_ "Locations" _FS_ "File", "Mandel", &szWhyNot));
	AssertTrue(szWhyNot.EndsWith("File isn't a folder."));
	AssertFalse(IsProjectLocationUsable("", "Mandel", &szWhyNot));
	AssertString("A location is needed.", szWhyNot.Text());
	szWhyNot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestProjectTemplateGuids(void)
{
	CChars	szFirst;
	CChars	szSecond;
	size	i;

	szFirst.Init();
	szSecond.Init();
	MakeProjectGuid(&szFirst);
	MakeProjectGuid(&szSecond);
	AssertSize(36, szFirst.Length());
	AssertFalse(szFirst.Equals(szSecond));
	for (i = 0; i < szFirst.Length(); i++)
	{
		if ((i == 8) || (i == 13) || (i == 18) || (i == 23))
		{
			AssertChar('-', szFirst.GetChar(i));
		}
		else
		{
			AssertTrue(((szFirst.GetChar(i) >= '0') && (szFirst.GetChar(i) <= '9')) || ((szFirst.GetChar(i) >= 'A') && (szFirst.GetChar(i) <= 'F')));
		}
	}
	AssertChar('4', szFirst.GetChar(14));
	szSecond.Kill();
	szFirst.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Mandel made from Words a folder deeper than the template is: its
// names, the paths out of it (to Shared) reaching the same files, new
// GUIDs that agree, Shared's kept, bytes kept, what isn't copied.
//
//////////////////////////////////////////////////////////////////////////
void TestProjectTemplateMake(void)
{
	CProjectTemplate	cTemplate;
	CFileUtil			cFileUtil;
	CChars				szWhyNot;
	CChars				szOpen;
	CChars				szText;
	CChars				szExpected;
	CChars				szWordsGuid;
	CChars				szHostGuid;
	CChars				szWordsSln;
	CChars				szHostSln;
	CChars				szLower;
	CChars				szSource;
	bool				bMade;

	TestProjectTemplateCopyInput();
	szWhyNot.Init();
	szOpen.Init();
	szText.Init();
	cTemplate.Init();
	AssertTrue(cTemplate.Read(TEST_PROJECT_TEMPLATE_WORDS, &szWhyNot));
	bMade = cTemplate.Make("Mandel", TEST_PROJECT_TEMPLATE_MADE, &szOpen, &szWhyNot);
	AssertString("", bMade ? "" : szWhyNot.Text());
	AssertTrue(szOpen.EndsWith(_FS_ "Made" _FS_ "Deeper" _FS_ "Mandel" _FS_ "Mandel.hcp65workspace"));
	AssertTrue(cFileUtil.Exists(szOpen.Text()));
	AssertFalse(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ ".Mandel.new"));

	//The files, renamed; nothing a build or the IDE left, and not Template.xml.
	AssertTrue(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "MandelJob.h"));
	AssertTrue(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Mandel" _FS_ "Mandel.cpp"));
	AssertTrue(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Mandel" _FS_ "Mandel.sln"));
	AssertTrue(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Mandel" _FS_ "Mandel.vcxproj"));
	AssertTrue(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Host" _FS_ "Host.vcxproj"));
	AssertTrue(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Host" _FS_ ".run" _FS_ "Host Debug.hcp65run"));
	AssertFalse(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Template.xml"));
	AssertFalse(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Mandel" _FS_ "Output"));
	AssertFalse(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Host" _FS_ "Listing"));
	AssertFalse(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Host" _FS_ "Host.hcp65user"));
	AssertFalse(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Mandel.layout.user"));

	//The word in its three forms, whole words only, a Keep text left.
	AssertTrue(ReadTestTemplateFile(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "MandelJob.h", &szText));
	AssertString("#ifndef __MANDEL_JOB_H__\n#define __MANDEL_JOB_H__\n\n\n//The job block mandel.cop (Mandel.cpp) and its host share; words of wisdom stay.  Swords, WORDSMITH, wordsmith and\n//Words2 aren't the word.\n#define MANDEL_ID\t\t0x57525753\n#define MANDEL_COUNT\t\t8\n\nstruct SMandelJob\n{\n\tint\taiValues[MANDEL_COUNT];\n};\n\n\n#endif // __MANDEL_JOB_H__\n", szText.Text());
	AssertTrue(ReadTestTemplateFile(szOpen.Text(), &szText));
	AssertString("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<Workspace Configuration=\"Debug|HCP65C816\">\n  <Solution File=\"Host/Host.sln\" Startup=\"true\"/>\n  <Solution File=\"Mandel/Mandel.sln\"/>\n</Workspace>\n", szText.Text());

	//A project: the paths to Shared a folder further up, the ones in the template renamed, a new GUID.
	AssertTrue(ReadTestTemplateFile(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Mandel" _FS_ "Mandel.vcxproj", &szText));
	AssertTrue(szText.Contains("<AdditionalIncludeDirectories>..\\..\\..\\..\\Shared\\Include;..;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>"));
	AssertTrue(szText.Contains("<ClCompile Include=\"..\\..\\..\\..\\Shared\\Shared.cpp\" />"));
	AssertTrue(szText.Contains("<ClCompile Include=\"Mandel.cpp\" />"));
	AssertTrue(szText.Contains("<ClInclude Include=\"..\\MandelJob.h\" />"));
	AssertTrue(szText.Contains("<RootNamespace>Mandel</RootNamespace>"));
	AssertTrue(szText.Contains("<Coprocessor>mandel.cop</Coprocessor>"));
	AssertTrue(szText.Contains("<ProjectConfiguration Include=\"Debug|Win32\">"));
	AssertTrue(szText.Contains("<Import Project=\"$(VCTargetsPath)\\Microsoft.Cpp.Default.props\" />"));
	szWordsGuid.Init();
	GetTestTemplateGuid(szText.Text(), "<ProjectGuid>{", &szWordsGuid);
	AssertSize(36, szWordsGuid.Length());
	AssertFalse(szWordsGuid.Equals(TEST_PROJECT_TEMPLATE_WORDS_GUID));

	//A solution: the new GUID in its rows, Shared's kept and its path a folder further up, a new SolutionGuid; its BOM
	//and CRLFs kept.
	AssertTrue(ReadTestTemplateFile(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Mandel" _FS_ "Mandel.sln", &szText));
	AssertTrue(szText.StartsWith("\xEF\xBB\xBF\r\nMicrosoft Visual Studio Solution File"));
	szExpected.Init("Project(\"{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}\") = \"Mandel\", \"Mandel.vcxproj\", \"{");
	szExpected.Append(szWordsGuid)->Append("}\"\r\nEndProject\r\nProject(\"{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}\") = \"Shared\", \"..\\..\\..\\..\\Shared\\Shared.vcxproj\", \"{" TEST_PROJECT_TEMPLATE_SHARED_GUID "}\"\r\n");
	AssertTrue(szText.Contains(szExpected.Text()));
	szExpected.Set("\t\t{");
	szExpected.Append(szWordsGuid)->Append("}.Debug|HCP65C816.ActiveCfg = Debug|Win32\r\n\t\t{" TEST_PROJECT_TEMPLATE_SHARED_GUID "}.Debug|HCP65C816.ActiveCfg");
	AssertTrue(szText.Contains(szExpected.Text()));
	szWordsSln.Init();
	GetTestTemplateGuid(szText.Text(), "SolutionGuid = {", &szWordsSln);
	AssertSize(36, szWordsSln.Length());
	AssertFalse(szWordsSln.Equals(TEST_PROJECT_TEMPLATE_WORDS_SLN));
	AssertFalse(szText.Contains(TEST_PROJECT_TEMPLATE_WORDS_GUID));

	//The host: its reference to the program's project has the new GUID (written in lower case, made upper: the same
	//GUID); its folder with a trailing separator keeps it; its BOM and CRLFs.
	AssertTrue(ReadTestTemplateFile(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Host" _FS_ "Host.vcxproj", &szText));
	AssertTrue(szText.StartsWith("\xEF\xBB\xBF<?xml version=\"1.0\" encoding=\"utf-8\"?>\r\n"));
	AssertTrue(szText.Contains("<!-- host.exe loads mandel.cop. -->\r\n"));
	AssertTrue(szText.Contains("<AdditionalIncludeDirectories>..\\..\\..\\..\\Shared\\Include\\</AdditionalIncludeDirectories>"));
	szLower.Init(szWordsGuid);
	szLower.LowerCase();
	szExpected.Set("<ProjectReference Include=\"..\\Mandel\\Mandel.vcxproj\">\r\n      <Project>{");
	szExpected.Append(szLower)->Append("}</Project>");
	AssertTrue(szText.ContainsIgnoreCase(szExpected.Text()));
	szHostGuid.Init();
	GetTestTemplateGuid(szText.Text(), "<ProjectGuid>{", &szHostGuid);
	AssertFalse(szHostGuid.Equals(TEST_PROJECT_TEMPLATE_HOST_GUID));
	AssertFalse(szHostGuid.Equals(szWordsGuid));
	AssertTrue(ReadTestTemplateFile(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Host" _FS_ "Host.sln", &szText));
	AssertTrue(szText.Contains(szHostGuid.Text()));
	szHostSln.Init();
	GetTestTemplateGuid(szText.Text(), "SolutionGuid = {", &szHostSln);
	AssertFalse(szHostSln.Equals(TEST_PROJECT_TEMPLATE_HOST_SLN));
	AssertFalse(szHostSln.Equals(szWordsSln));

	//The card's and the run configuration's paths: the run's relative to the solution's folder, not .run's.
	AssertTrue(ReadTestTemplateFile(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Host" _FS_ "Host.hcp65card", &szText));
	AssertString("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<Card Image=\"Output\\Host.img\" Base=\"..\\..\\..\\..\\Shared\\Blank.img\">\n  <Program File=\"Output\\$(Platform)\\$(Configuration)\\host.exe\" Path=\"\\host.exe\"/>\n  <Program File=\"..\\Mandel\\Output\\$(Platform)\\$(Configuration)\\mandel.cop\" Path=\"\\mandel.cop\"/>\n</Card>\n", szText.Text());
	AssertTrue(ReadTestTemplateFile(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Host" _FS_ ".run" _FS_ "Host Debug.hcp65run", &szText));
	AssertString("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<RunConfiguration Name=\"Host Debug\" Configuration=\"Debug|HCP65C816\" Arguments=\"--machine Machines/Coprocessor.xml\" Card=\"Host.hcp65card\">\n  <Load File=\"..\\..\\..\\..\\Shared\\Boot.rom\" Address=\"0x0\"/>\n</RunConfiguration>\n", szText.Text());

	//A file that isn't text is copied as it is.
	szSource.Init();
	AssertTrue(ReadTestTemplateFile(TEST_PROJECT_TEMPLATE_WORDS _FS_ "Picture.bin", &szSource));
	AssertTrue(ReadTestTemplateFile(TEST_PROJECT_TEMPLATE_MADE _FS_ "Mandel" _FS_ "Picture.bin", &szText));
	AssertSize(szSource.Length(), szText.Length());
	AssertTrue(memcmp(szSource.Text(), szText.Text(), szSource.Length()) == 0);

	//The same again is refused: the folder has files in it.
	AssertFalse(cTemplate.Make("Mandel", TEST_PROJECT_TEMPLATE_MADE, &szOpen, &szWhyNot));
	AssertTrue(szWhyNot.EndsWith("Mandel has files in it already."));

	//An empty folder is made into the project.
	cFileUtil.MakeDir(TEST_PROJECT_TEMPLATE_MADE _FS_ "Fft2");
	AssertTrue(cTemplate.Make("Fft2", TEST_PROJECT_TEMPLATE_MADE, &szOpen, &szWhyNot));
	AssertTrue(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ "Fft2" _FS_ "Fft2Job.h"));

	szSource.Kill();
	szHostSln.Kill();
	szWordsSln.Kill();
	szLower.Kill();
	szHostGuid.Kill();
	szWordsGuid.Kill();
	szExpected.Kill();
	cTemplate.Kill();
	szText.Kill();
	szOpen.Kill();
	szWhyNot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file that can't be read halfway through: nothing is left, neither
// the project's folder nor the hidden one it was written in.
//
//////////////////////////////////////////////////////////////////////////
void TestProjectTemplateFailure(void)
{
#ifdef LINUX_GNU
	CProjectTemplate	cTemplate;
	CFileUtil			cFileUtil;
	CChars				szWhyNot;
	CChars				szOpen;

	chmod(TEST_PROJECT_TEMPLATE_WORDS _FS_ "Words" _FS_ "Words.cpp", 0);
	szWhyNot.Init();
	szOpen.Init();
	cTemplate.Init();
	AssertTrue(cTemplate.Read(TEST_PROJECT_TEMPLATE_WORDS, &szWhyNot));
	AssertFalse(cTemplate.Make("Broken", TEST_PROJECT_TEMPLATE_MADE, &szOpen, &szWhyNot));
	AssertTrue(szWhyNot.EndsWith("Words.cpp couldn't be read."));
	AssertFalse(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ "Broken"));
	AssertFalse(cFileUtil.Exists(TEST_PROJECT_TEMPLATE_MADE _FS_ ".Broken.new"));
	chmod(TEST_PROJECT_TEMPLATE_WORDS _FS_ "Words" _FS_ "Words.cpp", 0644);
	cTemplate.Kill();
	szOpen.Kill();
	szWhyNot.Kill();
#endif // LINUX_GNU
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestProjectTemplate(void)
{
	BeginTests();

	TestProjectTemplateRead();
	TestProjectTemplateReplaceWord();
	TestProjectTemplateNames();
	TestProjectTemplateGuids();
	TestProjectTemplateMake();
	TestProjectTemplateFailure();

	TestStatistics();
}

