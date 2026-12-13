/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65Index

Codaphela HCP65Index is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65Index is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65Index.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/ArrayChars.h"
#include "BuildLib/BuildWorkspace.h"
#include "BuildLib/BuildCommandLine.h"
#include "IndexLib/WorkspaceIndex.h"
#include "IndexLib/SymbolTable.h"
#include "IndexLib/ReferenceResolver.h"
#include "IndexLib/PageExamples.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPProofDump.h"
#include "GitLib/GitRepository.h"
#include "InspectionLib/Analysis.h"


#define HCP65_INDEX_EXIT_OK			0
#define HCP65_INDEX_EXIT_FAILED		1
#define HCP65_INDEX_EXIT_USAGE		2


//The solutions' index, which with -progress says on stderr each unit it has indexed, relative to -root, and with
//-dumps writes what each unit's preprocessor and parser made (CCPPProofDump), for CppCompilerLib's
//ConsolidationPlan.txt step 10-0.
class CHCP65Index : public CWorkspaceIndex
{
protected:
	const char*		mszRoot;
	size			muiRootLength;
	bool			mbProgress;
	const char*		mszDumps;
	const char*		mszDumpsFull;

public:
	void			SetProgress(const char* szRoot, bool bProgress);
	void			SetDumps(const char* szDumps, const char* szFull);

protected:
	const char*		Shown(const char* szFileName);
	void			UnitIndexed(const char* szFileName, size uiIndexed, size uiToIndex) override;
	void			UnitParsed(const char* szFileName, CParsedUnit* pcUnit) override;
};


//////////////////////////////////////////////////////////////////////////
//
// With bProgress each unit indexed is printed, its file relative to
// szRoot when it is under it.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Index::SetProgress(const char* szRoot, bool bProgress)
{
	mszRoot = szRoot;
	muiRootLength = StrLen(szRoot);
	mbProgress = bProgress;
}


//////////////////////////////////////////////////////////////////////////
//
// With szDumps (NULL for none) each unit's tokens and syntax tree are
// written there (CCPPProofDump::WriteUnit), as hashes, and in full for
// the units whose dumps' names have szFull in them ("*" for every unit,
// NULL for none).
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Index::SetDumps(const char* szDumps, const char* szFull)
{
	mszDumps = szDumps;
	mszDumpsFull = szFull;
}


//////////////////////////////////////////////////////////////////////////
//
// The file relative to the root when it is under it, else as given.
//
//////////////////////////////////////////////////////////////////////////
const char* CHCP65Index::Shown(const char* szFileName)
{
	if ((muiRootLength > 0) && (memcmp(szFileName, mszRoot, muiRootLength) == 0))
	{
		if ((szFileName[muiRootLength] == '/') || (szFileName[muiRootLength] == '\\'))
		{
			return &szFileName[muiRootLength + 1];
		}
		else if ((mszRoot[muiRootLength - 1] == '/') || (mszRoot[muiRootLength - 1] == '\\'))
		{
			return &szFileName[muiRootLength];
		}
	}
	return szFileName;
}


//////////////////////////////////////////////////////////////////////////
//
// "hcp65index: indexed 412 of 1830: CommonLibraries/.../Chars.cpp", on
// stderr so stdout stays the summary and the problems.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Index::UnitIndexed(const char* szFileName, size uiIndexed, size uiToIndex)
{
	if (!mbProgress)
	{
		return;
	}
	fprintf(stderr, "hcp65index: indexed %d of %d: %s\n", (int)uiIndexed, (int)uiToIndex, Shown(szFileName));
	fflush(stderr);
}


//////////////////////////////////////////////////////////////////////////
//
// With -dumps the unit's dump, named by its file relative to the root
// with each folder separator an underscore, so that units of the same
// name in two projects don't meet.
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Index::UnitParsed(const char* szFileName, CParsedUnit* pcUnit)
{
	CChars	szName;
	CChars	szErrors;
	bool	bFull;

	if (mszDumps == NULL)
	{
		return;
	}
	szName.Init(Shown(szFileName));
	szName.Replace('/', '_');
	szName.Replace('\\', '_');
	bFull = (mszDumpsFull != NULL) && ((StringCompare(mszDumpsFull, "*") == 0) || (StrIStr(szName.Text(), mszDumpsFull) != NULL));
	szErrors.Init();
	CCPPProofDump::WriteUnit(mszDumps, szName.Text(), pcUnit->mpcUnit->GetTokens(), &pcUnit->mcTree, bFull, &szErrors);
	if (!szErrors.Empty())
	{
		fprintf(stderr, "hcp65index: %s", szErrors.Text());
	}
	szErrors.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void PrintUsage(void)
{
	printf("hcp65index -root <folder> -out <file> [-problems] [-progress] [-config <name>] [-libc65 <directory>] [-threads <n>] [-dumps <folder> [-dumpsfull <text>]] <solution.sln>...\n");
	printf("  Indexes the solutions' C++ together, as the IDE does (in the build configuration -config names, \"Release|GCC-x64\",\n");
	printf("  else each solution's first), and writes the\n");
	printf("  symbol table: one line a symbol, <key> TAB <kind> TAB <file> TAB <line>, the file relative to -root.\n");
	printf("  Only symbols declared under -root are written.  -problems lists what the units couldn't include.\n");
	printf("  -progress prints each unit to stderr as it is indexed: \"hcp65index: indexed 412 of 1830: <file>\".\n");
	printf("  -dumps writes each unit's preprocessed tokens and syntax tree to the folder as hashes (<file>.dump, its\n");
	printf("  folders joined by _), and in full those whose names have -dumpsfull's text in them (* for all): a proof that\n");
	printf("  a change to the preprocessor or the parser\n");
	printf("  changed nothing (CppCompilerLib's CCPPProofDump), with -threads 1 so that the header cache is filled in the\n");
	printf("  same order each run (on its 12 threads a header included again may or may not show as skipped lines).\n");
	printf("  -threads sets how many threads index the units (8 by default).\n");
	printf("  A solution whose configuration is the W65C816's or the 65C64's is indexed as hcp65build compiles it, with\n");
	printf("  Libc65's headers: those of the Libc65 project its configuration builds; if it builds none, -libc65's, or\n");
	printf("  HCP65\\Libraries\\Libc65 found above the first solution.\n");
	printf("hcp65index -analyse [-root <folder>] [-config <name>] [-libc65 <directory>] [-threads <n>] [-progress] <solution.sln>...\n");
	printf("  Indexes the solutions as above and runs the IDE's Analyse Solution checks over the files under -root (by\n");
	printf("  default the git repository the first solution is in): each finding a line, <file>:<line>:<column>:\n");
	printf("  warning: [Check] <message> (a Review finding's \"note\"), the file relative to -root, then a summary.  A\n");
	printf("  //noinspection Check comment suppresses its findings in the declaration or statement after it.  Each\n");
	printf("  check's count is compared with the last run's, kept in <first solution>.analysis beside it.  The exit\n");
	printf("  code is 0 whatever is found, unless the solutions couldn't be read.\n");
	printf("hcp65index -resolve <table> -files <list> <page.md>...\n");
	printf("  Resolves the pages' references to code ([`Name`]) against a written table and a list of files (one a line,\n");
	printf("  relative to the table's root), and prints each reference's link or error and each plain span's warning\n");
	printf("  (CReferenceResolver::PrintPageReferences).\n");
	printf("hcp65index -examples [-libc65 <directory>] <solution.sln>... -pages <page.md>...\n");
	printf("  Compiles each page's ```cpp blocks as a unit of the project the page is an item of, after the lines of its\n");
	printf("  hidden <!-- cpp ... --> comment, and prints each error as <page>:<line>:<column>: error: <message>\n");
	printf("  (CPageExamples).\n");
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions added to a new workspace.  HCP65_INDEX_EXIT_FAILED, each
// one that couldn't be read said, if any couldn't.
//
//////////////////////////////////////////////////////////////////////////
static int OpenSolutions(CBuildWorkspace* pcWorkspace, CArrayChars* paszSolutions)
{
	size	uiSolution;
	size	i;
	int		iResult;

	iResult = HCP65_INDEX_EXIT_OK;
	pcWorkspace->Init();
	for (i = 0; i < paszSolutions->NumElements(); i++)
	{
		uiSolution = pcWorkspace->AddSolution(paszSolutions->GetText(i));
		if ((uiSolution == MAX_SIZE) || !pcWorkspace->GetSolution(uiSolution)->mbRead)
		{
			fprintf(stderr, "%s:1:1: error: hcp65index can't read the solution.\n", paszSolutions->GetText(i));
			iResult = HCP65_INDEX_EXIT_FAILED;
		}
	}
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace's index, read in szConfiguration (each solution's first
// if NULL), with this machine's compiler's headers and, for
// the solutions read with an HCP65 configuration that build no Libc65
// project (CWorkspaceIndex::AddLibc65), Libc65's: szLibc65 if it isn't
// NULL, else the one found above the first solution.
//
//////////////////////////////////////////////////////////////////////////
static void InitIndex(CWorkspaceIndex* pcIndex, CBuildWorkspace* pcWorkspace, const char* szConfiguration, const char* szLibc65, CArrayChars* paszSolutions)
{
	CFileUtil	cFileUtil;
	CChars		szDirectory;
	CChars		szFound;

	pcIndex->Init(pcWorkspace);
	if (szConfiguration != NULL)
	{
		pcIndex->SetConfiguration(szConfiguration);
	}
	pcIndex->AddDefaultSystemDirectories();
	if (szLibc65 != NULL)
	{
		pcIndex->SetLibc65Directory(szLibc65);
		return;
	}
	szDirectory.Init(paszSolutions->GetText(0));
	cFileUtil.FullPath(&szDirectory);
	cFileUtil.RemoveLastFromPath(&szDirectory);
	szFound.Init();
	if (CBuildCommandLine::FindLibc65(szDirectory.Text(), &szFound))
	{
		pcIndex->SetLibc65Directory(szFound.Text());
	}
	szFound.Kill();
	szDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions indexed into one symbol table for the website's
// references to code (HCP65/Website/DocsPlan.txt D1).
//
//////////////////////////////////////////////////////////////////////////
static int IndexSolutions(const char* szRoot, const char* szOut, const char* szConfiguration, const char* szLibc65, CArrayChars* paszSolutions, bool bProblems, bool bProgress, const char* szDumps, const char* szDumpsFull, int iThreads)
{
	CBuildWorkspace		cWorkspace;
	CHCP65Index			cIndex;
	CSymbolTable		cTable;
	CArrayChars			aszProblems;
	size				i;
	size				uiIndexed;
	size				uiToIndex;
	int					iResult;

	iResult = OpenSolutions(&cWorkspace, paszSolutions);

	if (iResult == HCP65_INDEX_EXIT_OK)
	{
		InitIndex(&cIndex, &cWorkspace, szConfiguration, szLibc65, paszSolutions);
		cIndex.SetProgress(szRoot, bProgress);
		cIndex.SetDumps(szDumps, szDumpsFull);
		cIndex.SetThreads(iThreads);
		if (cIndex.IsMissingSystemDirectories())
		{
			fprintf(stderr, "hcp65index: warning: some of the compiler's own headers aren't on this machine.\n");
		}
		cIndex.StartIndexing();
		cIndex.WaitForIndexing();
		cIndex.GetIndexingProgress(&uiIndexed, &uiToIndex);

		aszProblems.Init();
		cIndex.TakeIndexingProblems(&aszProblems);
		if (bProblems)
		{
			for (i = 0; i < aszProblems.NumElements(); i++)
			{
				printf("%s\n", aszProblems.GetText(i));
			}
		}

		cTable.Init(szRoot);
		cTable.Gather(cIndex.GetIndex());
		if (!cTable.Write(szOut))
		{
			fprintf(stderr, "%s:1:1: error: hcp65index can't write the symbol table.\n", szOut);
			iResult = HCP65_INDEX_EXIT_FAILED;
		}
		else
		{
			printf("hcp65index: %d symbols from %d units in %d ms; %d units couldn't include everything.\n", (int)cTable.NumEntries(), (int)uiIndexed, (int)cIndex.GetIndexingMilliseconds(), (int)cIndex.NumIndexingProblemUnits());
		}
		cTable.Kill();
		aszProblems.Kill();
		cIndex.Kill();
	}
	cWorkspace.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions indexed and the Analyse command's checks run over the
// files under szRoot (NULL for the repository the first solution is in,
// or its folder if it isn't in one): the findings and the summary
// printed (CAnalysis::Print), the files relative to the root.
//
//////////////////////////////////////////////////////////////////////////
static int AnalyseSolutions(const char* szRoot, const char* szConfiguration, const char* szLibc65, CArrayChars* paszSolutions, bool bProgress, int iThreads)
{
	CBuildWorkspace		cWorkspace;
	CHCP65Index			cIndex;
	CAnalysis			cAnalysis;
	CDiskFileTexts		cTexts;
	CArrayChars			aszProblems;
	CArrayChars			aszUnparsed;
	CArrayChars			aszPrograms;
	CFileUtil			cFileUtil;
	CChars				szFolder;
	CChars				szFound;
	CChars				szOutput;
	CChars				szSolution;
	CChars				szCounts;
	CMapStringInt		cLastCounts;
	bool				bLast;
	size				i;
	int					iResult;

	szFolder.Init(szRoot ? szRoot : paszSolutions->GetText(0));
	cFileUtil.FullPath(&szFolder);
	if (szRoot == NULL)
	{
		cFileUtil.RemoveLastFromPath(&szFolder);
		szFound.Init();
		if (FindGitRoot(szFolder.Text(), &szFound))
		{
			szFolder.Kill();
			szFolder.Init(szFound);
		}
		szFound.Kill();
	}

	iResult = OpenSolutions(&cWorkspace, paszSolutions);
	if (iResult == HCP65_INDEX_EXIT_OK)
	{
		InitIndex(&cIndex, &cWorkspace, szConfiguration, szLibc65, paszSolutions);
		cIndex.SetProgress(szFolder.Text(), bProgress);
		cIndex.SetDumps(NULL, NULL);
		cIndex.SetThreads(iThreads);
		if (cIndex.IsMissingSystemDirectories())
		{
			fprintf(stderr, "hcp65index: warning: some of the compiler's own headers aren't on this machine.\n");
		}
		cIndex.StartIndexing();
		cIndex.WaitForIndexing();
		aszProblems.Init();
		cIndex.TakeIndexingProblems(&aszProblems);
		aszProblems.Kill();

		cAnalysis.Init(cIndex.GetIndex(), szFolder.Text());
		cAnalysis.AddInspections();
		cAnalysis.SetWorkspace(&cIndex, &cTexts);
		aszUnparsed.Init();
		cIndex.GetUnparsedUnits(&aszUnparsed);
		for (i = 0; i < aszUnparsed.NumElements(); i++)
		{
			if (cAnalysis.IsAnalysed(aszUnparsed.GetText(i)))
			{
				cAnalysis.AddUnparsed(aszUnparsed.GetText(i));
			}
		}
		aszUnparsed.Kill();
		aszPrograms.Init();
		cIndex.GetProgramFiles(&aszPrograms);
		for (i = 0; i < aszPrograms.NumElements(); i++)
		{
			cAnalysis.AddProgramFile(aszPrograms.GetText(i));
		}
		aszPrograms.Kill();
		cAnalysis.Run();
		szCounts.Init(paszSolutions->GetText(0));
		cFileUtil.FullPath(&szCounts);
		szSolution.Init(szCounts.Text());
		szCounts.Clear();
		CAnalysis::GetCountsFile(szSolution.Text(), &szCounts);
		cLastCounts.Init();
		bLast = CAnalysis::ReadCounts(szCounts.Text(), &cLastCounts);
		szOutput.Init();
		cAnalysis.Print(&szOutput, true, bLast ? &cLastCounts : NULL);
		cAnalysis.WriteCounts(szCounts.Text());
		cLastCounts.Kill();
		szSolution.Kill();
		szCounts.Kill();
		//Which configuration each solution was read in: what one leaves out, another uses (RefactoringGapsPlan.txt C1).
		for (i = 0; i < paszSolutions->NumElements(); i++)
		{
			szSolution.Init();
			cFileUtil.GetFileName(&szSolution, paszSolutions->GetText(i));
			szOutput.Append("Read ")->Append(szSolution)->Append(" in ")->Append(cIndex.GetSolutionConfiguration(i) ? cIndex.GetSolutionConfiguration(i) : "no configuration")->AppendNewLine();
			szSolution.Kill();
		}
		fwrite(szOutput.Text(), 1, szOutput.Length(), stdout);
		szOutput.Kill();
		cAnalysis.Kill();
		cIndex.Kill();
	}
	cWorkspace.Kill();
	szFolder.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The pages' references to code resolved against a written table, for the
// website's build (HCP65/Website/DocsPlan.txt E1): the same code the IDE
// resolves them with.
//
//////////////////////////////////////////////////////////////////////////
static int ResolvePages(const char* szTable, const char* szFiles, CArrayChars* paszPages)
{
	CSymbolTable			cTable;
	CArrayChars				aszFiles;
	CReferenceResolver		cResolver;
	CTextFile				cPage;
	CArrayPageReferences	asReferences;
	CChars					szPrinted;
	size					i;
	int						iResult;

	iResult = HCP65_INDEX_EXIT_OK;
	cTable.Init(NULL);
	aszFiles.Init();
	if (!cTable.Read(szTable))
	{
		fprintf(stderr, "%s:1:1: error: hcp65index can't read the symbol table.\n", szTable);
		iResult = HCP65_INDEX_EXIT_FAILED;
	}
	else if (!CReferenceResolver::ReadFiles(szFiles, &aszFiles))
	{
		fprintf(stderr, "%s:1:1: error: hcp65index can't read the list of files.\n", szFiles);
		iResult = HCP65_INDEX_EXIT_FAILED;
	}
	else
	{
		cResolver.Init(&cTable, &aszFiles);
		szPrinted.Init();
		for (i = 0; i < paszPages->NumElements(); i++)
		{
			cPage.Init();
			if (!cPage.Read(paszPages->GetText(i)))
			{
				fprintf(stderr, "%s:1:1: error: hcp65index can't read the page.\n", paszPages->GetText(i));
				iResult = HCP65_INDEX_EXIT_FAILED;
			}
			else
			{
				asReferences.Init();
				cResolver.ResolvePage(cPage.Text(), &asReferences);
				szPrinted.Clear();
				CReferenceResolver::PrintPageReferences(paszPages->GetText(i), &asReferences, &szPrinted);
				fputs(szPrinted.Text(), stdout);
				CReferenceResolver::KillPageReferences(&asReferences);
			}
			cPage.Kill();
		}
		szPrinted.Kill();
		cResolver.Kill();
	}
	aszFiles.Kill();
	cTable.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The pages' ```cpp blocks compiled and checked, each as a unit of the
// project the page is an item of (HCP65/Website/DocsPlan.txt F1): the
// solutions' projects are read, not indexed.
//
//////////////////////////////////////////////////////////////////////////
static int CheckExamples(const char* szConfiguration, const char* szLibc65, CArrayChars* paszSolutions, CArrayChars* paszPages)
{
	CBuildWorkspace				cWorkspace;
	CWorkspaceIndex				cIndex;
	CPageExamples				cExamples;
	CArrayPageExampleProblems	asProblems;
	CTextFile					cPage;
	CChars						szPage;
	CChars						szPrinted;
	CFileUtil					cFileUtil;
	size						uiProject;
	size						i;
	int							iResult;

	iResult = OpenSolutions(&cWorkspace, paszSolutions);

	if (iResult == HCP65_INDEX_EXIT_OK)
	{
		InitIndex(&cIndex, &cWorkspace, szConfiguration, szLibc65, paszSolutions);
		szPrinted.Init();
		for (i = 0; i < paszPages->NumElements(); i++)
		{
			szPage.Init(paszPages->GetText(i));
			cFileUtil.FullPath(&szPage);
			uiProject = cIndex.FindProjectOfFile(szPage.Text());
			cPage.Init();
			if (uiProject == WORKSPACE_NO_PROJECT)
			{
				printf("%s:1:1: error: The page isn't an item of a project of the solutions, so its examples can't be compiled.\n", paszPages->GetText(i));
			}
			else if (!cPage.Read(paszPages->GetText(i)))
			{
				fprintf(stderr, "%s:1:1: error: hcp65index can't read the page.\n", paszPages->GetText(i));
				iResult = HCP65_INDEX_EXIT_FAILED;
			}
			else
			{
				cExamples.Init();
				asProblems.Init();
				cExamples.Scan(cPage.Text());
				cExamples.Check(&cIndex, uiProject, szPage.Text(), &asProblems);
				szPrinted.Clear();
				CPageExamples::PrintProblems(paszPages->GetText(i), &asProblems, &szPrinted);
				fputs(szPrinted.Text(), stdout);
				CPageExamples::KillProblems(&asProblems);
				cExamples.Kill();
			}
			cPage.Kill();
			szPage.Kill();
		}
		szPrinted.Kill();
		cIndex.Kill();
	}
	cWorkspace.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// hcp65index -root <folder> -out <file> [-problems] [-config <name>] [-libc65 <directory>] <solution.sln>...
// hcp65index -resolve <table> -files <list> <page.md>...
// hcp65index -examples [-libc65 <directory>] <solution.sln>... -pages <page.md>...
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	CArrayChars		aszArguments;	//The solutions, or with -resolve the pages.
	CArrayChars		aszPages;		//With -examples, after -pages.
	bool			bExamples;
	bool			bPages;
	bool			bAnalyse;
	const char*		szRoot;
	const char*		szOut;
	const char*		szTable;
	const char*		szFiles;
	const char*		szLibc65;
	const char*		szConfiguration;
	const char*		szDumps;
	const char*		szDumpsFull;
	int				iThreads;
	bool			bProblems;
	bool			bProgress;
	bool			bUsage;
	int				i;
	int				iResult;

	TypesInit();
	TypeConverterInit();
	MemoryInit();

	szRoot = NULL;
	szOut = NULL;
	szTable = NULL;
	szFiles = NULL;
	szLibc65 = NULL;
	szConfiguration = NULL;
	szDumps = NULL;
	szDumpsFull = NULL;
	iThreads = 0;
	bProblems = false;
	bProgress = false;
	bUsage = false;
	bExamples = false;
	bPages = false;
	bAnalyse = false;
	aszArguments.Init();
	aszPages.Init();
	for (i = 1; i < argc; i++)
	{
		if ((StringCompare(argv[i], "-root") == 0) && (i + 1 < argc))
		{
			szRoot = argv[++i];
		}
		else if ((StringCompare(argv[i], "-out") == 0) && (i + 1 < argc))
		{
			szOut = argv[++i];
		}
		else if ((StringCompare(argv[i], "-resolve") == 0) && (i + 1 < argc))
		{
			szTable = argv[++i];
		}
		else if ((StringCompare(argv[i], "-files") == 0) && (i + 1 < argc))
		{
			szFiles = argv[++i];
		}
		else if ((StringCompare(argv[i], "-libc65") == 0) && (i + 1 < argc))
		{
			szLibc65 = argv[++i];
		}
		else if ((StringCompare(argv[i], "-config") == 0) && (i + 1 < argc))
		{
			szConfiguration = argv[++i];
		}
		else if ((StringCompare(argv[i], "-dumps") == 0) && (i + 1 < argc))
		{
			szDumps = argv[++i];
		}
		else if ((StringCompare(argv[i], "-threads") == 0) && (i + 1 < argc))
		{
			iThreads = atoi(argv[++i]);
		}
		else if ((StringCompare(argv[i], "-dumpsfull") == 0) && (i + 1 < argc))
		{
			szDumpsFull = argv[++i];
		}
		else if (StringCompare(argv[i], "-problems") == 0)
		{
			bProblems = true;
		}
		else if (StringCompare(argv[i], "-progress") == 0)
		{
			bProgress = true;
		}
		else if (StringCompare(argv[i], "-examples") == 0)
		{
			bExamples = true;
		}
		else if (StringCompare(argv[i], "-pages") == 0)
		{
			bPages = true;
		}
		else if (StringCompare(argv[i], "-analyse") == 0)
		{
			bAnalyse = true;
		}
		else if (argv[i][0] == '-')
		{
			bUsage = true;
		}
		else if (bPages)
		{
			aszPages.Add(argv[i]);
		}
		else
		{
			aszArguments.Add(argv[i]);
		}
	}

	if (!bUsage && bAnalyse && !bExamples && !bPages && (szTable == NULL) && (szFiles == NULL) && (szOut == NULL) && (szDumps == NULL) && (aszArguments.NumElements() > 0))
	{
		iResult = AnalyseSolutions(szRoot, szConfiguration, szLibc65, &aszArguments, bProgress, iThreads);
	}
	else if (!bUsage && !bAnalyse && bExamples && bPages && (szTable == NULL) && (szFiles == NULL) && (szRoot == NULL) && (szOut == NULL) && (aszArguments.NumElements() > 0))
	{
		iResult = CheckExamples(szConfiguration, szLibc65, &aszArguments, &aszPages);
	}
	else if (!bUsage && !bAnalyse && !bExamples && !bPages && (szTable != NULL) && (szFiles != NULL) && (szRoot == NULL) && (szOut == NULL))
	{
		iResult = ResolvePages(szTable, szFiles, &aszArguments);
	}
	else if (!bUsage && !bAnalyse && !bExamples && !bPages && (szTable == NULL) && (szFiles == NULL) && (szRoot != NULL) && (szOut != NULL) && (aszArguments.NumElements() > 0))
	{
		iResult = IndexSolutions(szRoot, szOut, szConfiguration, szLibc65, &aszArguments, bProblems, bProgress, szDumps, szDumpsFull, iThreads);
	}
	else
	{
		PrintUsage();
		iResult = HCP65_INDEX_EXIT_USAGE;
	}
	aszPages.Kill();
	aszArguments.Kill();

	MemoryKill();
	TypeConverterKill();
	TypesKill();
	return iResult;
}

