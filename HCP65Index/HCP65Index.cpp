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
#include "BaseLib/SystemMemory.h"
#include "BaseLib/ArrayChars.h"
#include "BuildLib/BuildWorkspace.h"
#include "BuildLib/BuildCommandLine.h"
#include "IndexLib/WorkspaceIndex.h"
#include "IndexLib/SymbolTable.h"
#include "IndexLib/ReferenceResolver.h"
#include "IndexLib/PageExamples.h"
#include "IndexLib/PageDiagrams.h"
#include "IndexLib/ClassQuery.h"
#include "IndexLib/MemberUsages.h"
#include "BaseLib/ArrayRecords.h"
#include "IndexLib/ClassRelations.h"
#include "IndexLib/ClassPages.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPProofDump.h"
#include "GitLib/GitRepository.h"
#include "GitLib/GitCommand.h"
#include "GitLib/GitRepositories.h"
#include "InspectionLib/Analysis.h"
#include "InspectionLib/ChangedLines.h"
#include "InspectionLib/UnitInspections.h"
#include "IndexLib/IndexOrder.h"


#define HCP65_INDEX_EXIT_OK			0
#define HCP65_INDEX_EXIT_FAILED		1
#define HCP65_INDEX_EXIT_USAGE		2


//The solutions' index, which with -progress says on stderr each unit it has indexed, relative to -root, and with
//-dumps writes what each unit's preprocessor and parser made (CCPPProofDump), to be compared with the compiler's
//own dumps of the same units.
class CHCP65Index : public CWorkspaceIndex
{
protected:
	const char*		mszRoot;
	size			muiRootLength;
	bool			mbProgress;
	bool			mbParseErrors;
	const char*		mszDumps;
	const char*		mszDumpsFull;

public:
	void			SetProgress(const char* szRoot, bool bProgress, bool bParseErrors = false);
	void			SetDumps(const char* szDumps, const char* szFull);
	const char*		Shown(const char* szFileName);

protected:
	void			UnitIndexed(const char* szFileName, size uiIndexed, size uiToIndex) override;
	void			UnitParsed(const char* szFileName, CParsedUnit* pcUnit) override;
};


//////////////////////////////////////////////////////////////////////////
//
// With bProgress each unit indexed is printed, its file relative to
// szRoot when it is under it.  With bParseErrors each unit the parser
// found errors in is printed with the first of them: why the unit is one
// of -analyse's "units that didn't parse".
//
//////////////////////////////////////////////////////////////////////////
void CHCP65Index::SetProgress(const char* szRoot, bool bProgress, bool bParseErrors)
{
	mszRoot = szRoot;
	muiRootLength = StrLen(szRoot);
	mbProgress = bProgress;
	mbParseErrors = bParseErrors;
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

	if (mbParseErrors && (pcUnit->mcTree.NumErrors() > 0))
	{
		//One call a unit, so that the indexing threads' lines don't run into each other.
		fprintf(stderr, "hcp65index: didn't parse %s, %d %s, the first: %s\n", Shown(szFileName), (int)pcUnit->mcTree.NumErrors(), (pcUnit->mcTree.NumErrors() == 1) ? "error" : "errors", pcUnit->mcTree.GetError(0));
		fflush(stderr);
	}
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
	printf("hcp65index -root <folder> -out <file> [-relations] [-problems] [-progress] [-config <name>] [-libc65 <directory>] [-threads <n>] [-order <file>] [-times] [-nolazy] [-dumps <folder> [-dumpsfull <text>]] <solution.sln>...\n");
	printf("  Indexes the solutions' C++ together, as the IDE does (in the build configuration -config names, \"Release|GCC-x64\",\n");
	printf("  else each solution's first), and writes the\n");
	printf("  symbol table: one line a symbol, <key> TAB <kind> TAB <file> TAB <line>, the file relative to -root.\n");
	printf("  Only symbols declared under -root are written.  -problems lists what the units couldn't include, and on\n");
	printf("  stderr each unit the parser found errors in, with the first of them.\n");
	printf("  -relations prints every link between the classes, as -relations alone does (below), from the same index.\n");
	printf("  -progress prints each unit to stderr as it is indexed: \"hcp65index: indexed 412 of 1830: <file>\".\n");
	printf("  -dumps writes each unit's preprocessed tokens and syntax tree to the folder as hashes (<file>.dump, its\n");
	printf("  folders joined by _), and in full those whose names have -dumpsfull's text in them (* for all): a proof that\n");
	printf("  a change to the preprocessor or the parser\n");
	printf("  changed nothing (CppCompilerLib's CCPPProofDump), with -threads 1 so that the header cache is filled in the\n");
	printf("  same order each run (on its 12 threads a header included again may or may not show as skipped lines).\n");
	printf("  It parses every unit whole, as -nolazy does.\n");
	printf("  -threads sets how many threads index the units; without it, as many as the memory available holds\n");
	printf("  (2 GB, and 0.5 GB a thread), up to 12, and -progress prints how many.\n");
	printf("  -order writes the index in its own order (CIndexOrder): its files, each symbol by its number with its places\n");
	printf("  as the index holds them, then its suppressions, thread marks and findings.  Two runs' files are the same only\n");
	printf("  if the units were merged the same way, which the sorted table can't show.\n");
	printf("  -times prints where the indexing's time went (CIndexTimes), each line starting \"times:\": each phase's time\n");
	printf("  added up over the threads (preprocess, tokenise, parse, check, gather, unit checks, merge), then for each\n");
	printf("  project how many of the tokens its units parse are in headers its first unit includes, its first two and\n");
	printf("  its first four, then the same for them all, and the most gathered units that waited at once to be merged.\n");
	printf("  -nolazy parses all of every unit's headers.  Without it each project's units after its first leave the header\n");
	printf("  declarations they don't use unparsed (CWorkspaceIndex::SetLazyHeaders), and -times prints how many, and how\n");
	printf("  many were used after all.  The index is the same either way; -nolazy is there to compare the two.\n");
	printf("  -analyse takes -order, -times and -nolazy too.\n");
	printf("  A solution whose configuration is the W65C816's or the 65C64's is indexed as hcp65build compiles it, with\n");
	printf("  Libc65's headers: those of the Libc65 project its configuration builds; if it builds none, -libc65's, or\n");
	printf("  HCP65\\Libraries\\Libc65 found above the first solution.\n");
	printf("hcp65index -analyse [-root <folder>] [-config <name>] [-hostconfig <name>] [-libc65 <directory>] [-threads <n>] [-progress] [-changed <commit>] [-repository <folder>] <solution.sln>...\n");
	printf("  Indexes the solutions as above and runs the IDE's Analyse Solution checks over the files under -root (by\n");
	printf("  default the git repository the first solution is in): each finding a line, <file>:<line>:<column>:\n");
	printf("  warning: [Check] <message> (a Review finding's \"note\"), the file relative to -root, then a summary.  A\n");
	printf("  //noinspection Check comment suppresses its findings in the declaration or statement after it.  Each\n");
	printf("  check's count is compared with the last run's, kept in <first solution>.analysis beside it.  The exit\n");
	printf("  code is 0 whatever is found, unless the solutions couldn't be read.\n");
	printf("  -hostconfig (any form's) is the configuration of the solutions that haven't -config's, but those whose first\n");
	printf("  is the W65C816's or the 65C64's, which are read in that: \"Debug|MSVC-x64\" for the code only Windows compiles.\n");
	printf("  -changed prints only the findings on the lines the working tree's diff against <commit> touches (git diff\n");
	printf("  -U0 -b, in the repository the first solution is in: a line only realigned isn't changed, and a hunk that only\n");
	printf("  removes touches the line above it), and on the files git doesn't track, then how many those are; the\n");
	printf("  summary's counts are still the whole run's.  The exit code is 1 if git can't give the diff.\n");
	printf("  -changed <a>..<b> takes the lines the commits after <a> up to <b> touch, and no untracked files (the git\n");
	printf("  hook's run of one commit, <commit>~1..<commit>).  -repository reads the diff in the git repository <folder>\n");
	printf("  is in, not the first solution's (a commit to CommonLibraries, analysed through another repository's\n");
	printf("  solutions with a -root above both).\n");
	printf("hcp65index -classes <words> [-holds <shapes>] [-root <folder>] [-config <name>] [-libc65 <directory>] <solution.sln>...\n");
	printf("  Indexes the solutions as above and lists the classes defined in their files (not the system headers') that\n");
	printf("  might already be what is about to be written (CClassQuery): those whose name,\n");
	printf("  header comment, or fields' names and types have one of the words (\"pool,chunk,reuse\",\n");
	printf("  letters' case aside; - for any), and whose fields have each of -holds' shapes: pointer, count (an integer),\n");
	printf("  self (a pointer to its own class).  Each class a line, <file>:<line>: <key> (what matched), the file relative\n");
	printf("  to -root (as -analyse's), then its header comment, or \"(no comment)\".\n");
	printf("hcp65index -checks\n");
	printf("  Prints -analyse's checks by name, as the rows of the table in the IDE's analysis page: what each finds and\n");
	printf("  what to do (CAnalysis::PrintChecks; the site's tools/inspection_table.py writes them there).\n");
	printf("hcp65index -usages <members> [-root <folder>] [-config <name>] [-libc65 <directory>] [-threads <n>] [-progress] <solution.sln>...\n");
	printf("  Indexes the solutions as above and lists the uses of each member named (MemberUsages.h), commas between them,\n");
	printf("  each named as a page's reference names it (CBaseMap::Activate, CShape::Init(int)); a function without its\n");
	printf("  parameters is all its overloads, and the uses of the functions it overrides or that override it are with its\n");
	printf("  own.  A member a line, <name>: <n> uses, then each use a line, <file>:<line>: <function it is in> <how> <symbol>,\n");
	printf("  the file relative to -root (as -analyse's), the function \"-\" for a use in none, how one of call, read, write,\n");
	printf("  documentation (a page naming it) or use (nothing more known).  Read before describing a member (the\n");
	printf("  IDE's analysis.md).  A name that names nothing under -root is an error, and the exit code is 1.\n");
	printf("hcp65index -relations [-root <folder>] [-config <name>] [-libc65 <directory>] [-threads <n>] <solution.sln>...\n");
	printf("  Indexes the solutions as above and writes every link from one of their classes to another (CClassRelations,\n");
	printf("  for the class explorer's measurements, HCP65IDE's ClassExplorerPlan.txt 0a): each class a line, class TAB\n");
	printf("  <key> TAB <file> TAB <line> TAB <1 if a test's, else 0>, the file relative to -root (as -analyse's), then each\n");
	printf("  link a line, link TAB <from> TAB <to> TAB <kind> TAB <places>, the kind base, overrides, value, pointer, contains, uses or body.\n");
	printf("hcp65index -resolve <table> -files <list> <page.md>...\n");
	printf("  Resolves the pages' references to code ([`Name`]) against a written table and a list of files (one a line,\n");
	printf("  relative to the table's root), and prints each reference's link or error and each plain span's warning\n");
	printf("  (CReferenceResolver::PrintPageReferences).\n");
	printf("hcp65index -examples [-libc65 <directory>] <solution.sln>... -pages <page.md>...\n");
	printf("  Compiles each page's ```cpp blocks as a unit of the project the page is an item of, after the lines of its\n");
	printf("  hidden <!-- cpp ... --> comment, and prints each error as <page>:<line>:<column>: error: <message>\n");
	printf("  (CPageExamples).\n");
	printf("hcp65index -diagrams <folder> -fonts <folder> [-table <folder>] -pages <page.md>...\n");
	printf("  Draws each page's mermaid flowcharts for the website (CPageDiagrams): each laid out to the site's column and\n");
	printf("  written to the -diagrams folder as diagram-<hash>.svg, the hash of its text, only when it changes; the\n");
	printf("  folder's other diagram-*.svg files are deleted.  The text is measured with the fonts in the -fonts folder\n");
	printf("  (Inter and JetBrains Mono NL, the IDE's Resources).  A mermaid block it can't draw is printed as\n");
	printf("  <page>:<line>:1: error: <message>, and the exit code is 1.  With -table, the folder of the site's symbol\n");
	printf("  table (symbols.txt, files.txt and relations.txt, as -out ... -relations writes them), a class diagram's box\n");
	printf("  must name a class and its member lines' names its members, or each is an error; and a box the class\n");
	printf("  explorer wouldn't draw around the diagram's subject is drawn lighter.\n");
	printf("hcp65index -root <folder> -out <file> [-relations] -classpages <folder> -fonts <folder> [the options above] <solution.sln>... -pages <Header.md>...\n");
	printf("  Writes the symbol table as above and, from the same index, prints what the website's class pages are made from (CClassPages, the\n");
	printf("  site's DocsPlan.txt J): for each description (Header.md beside Header.h), the classes its header declares, which\n");
	printf("  are pages and which helpers, their header comments, design pages and members, one fact a line (page, helper,\n");
	printf("  comment, design, member, diagram), the files relative to -root.  Each page's two ring diagrams are written to the -classpages folder as <class>-out.svg and\n");
	printf("  <class>-in.svg, only when they change, measured with the -fonts folder's fonts.  A description whose header\n");
	printf("  declares no class is printed as <page>:1:1: error: <message>, and the exit code is 1.\n");
}


//////////////////////////////////////////////////////////////////////////
//
// What every command indexing solutions is given: the solutions, and the
// -root, -config, -libc65, -threads and -progress options (NULL, 0 or
// false if not given).
//
//////////////////////////////////////////////////////////////////////////
//What the symbol table's run writes besides the table (IndexSolutions).
struct STableOutputs
{
	const char*		szOut;			//The table.
	const char*		szDumps;		//-dumps' folder, or NULL.
	const char*		szDumpsFull;
	const char*		szClassPages;	//The class pages' diagrams' folder, or NULL for none.
	const char*		szFonts;		//The diagrams' fonts.
	CArrayChars*	paszPages;		//The class descriptions.
	bool			bProblems;		//Print what couldn't be included.
	bool			bRelations;		//Print the class links.
};


struct SIndexingOptions
{
	CArrayChars*	paszSolutions;
	const char*		szRoot;
	const char*		szConfiguration;
	const char*		szHostConfiguration;
	const char*		szLibc65;
	int				iThreads;
	bool			bProgress;
	const char*		szOrder;		//-order's file: the index in its own order (CIndexOrder), or NULL.
	bool			bTimes;			//-times: where the indexing's time went is printed (CIndexTimes).
	bool			bLazy;			//Header declarations a unit doesn't use are left unparsed (CWorkspaceIndex::SetLazyHeaders), unless -nolazy.
};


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


static void FindRootFolder(SIndexingOptions* psOptions, CChars* pszDest);


//////////////////////////////////////////////////////////////////////////
//
// The folder the files are named from (FindRootFolder) in pszRoot, Init
// here, and the solutions added to a new workspace (OpenSolutions).
//
//////////////////////////////////////////////////////////////////////////
static int OpenRootSolutions(CBuildWorkspace* pcWorkspace, SIndexingOptions* psOptions, CChars* pszRoot)
{
	FindRootFolder(psOptions, pszRoot);
	return OpenSolutions(pcWorkspace, psOptions->paszSolutions);
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace's index, read in the options' configuration (each
// solution's first if NULL, or szHostConfiguration if that isn't NULL and
// its first isn't a 65's), with this machine's compiler's headers and,
// for the solutions read with an HCP65 configuration that build no
// Libc65 project (CWorkspaceIndex::FindLibc65), Libc65's: the options'
// szLibc65 if it isn't NULL, else the one found above the first
// solution.
//
//////////////////////////////////////////////////////////////////////////
static void InitIndex(CWorkspaceIndex* pcIndex, CBuildWorkspace* pcWorkspace, SIndexingOptions* psOptions)
{
	CFileUtil	cFileUtil;
	CChars		szDirectory;
	CChars		szFound;

	pcIndex->Init(pcWorkspace);

	//Nothing parses a project's files once its jobs are done, as the IDE's edits do: its headers' output is freed.
	pcIndex->SetForgetFinishedProjects(true);
	if (psOptions->szConfiguration != NULL)
	{
		pcIndex->SetConfiguration(psOptions->szConfiguration);
	}
	if (psOptions->szHostConfiguration != NULL)
	{
		pcIndex->SetHostConfiguration(psOptions->szHostConfiguration);
	}
	pcIndex->SetTimes(psOptions->bTimes);
	pcIndex->SetLazyHeaders(psOptions->bLazy);
	pcIndex->AddDefaultSystemDirectories();
	if (psOptions->szLibc65 != NULL)
	{
		pcIndex->SetLibc65Directory(psOptions->szLibc65);
		return;
	}
	szDirectory.Init(psOptions->paszSolutions->GetText(0));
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
// Once the solutions are indexed: -order's file written and -times' lines
// printed, if they were asked for.  False if the file couldn't be written.
//
//////////////////////////////////////////////////////////////////////////
static bool WriteMeasurements(CWorkspaceIndex* pcIndex, SIndexingOptions* psOptions)
{
	CChars	szTimes;

	if (psOptions->bTimes)
	{
		szTimes.Init();
		pcIndex->PrintTimes(&szTimes);
		fwrite(szTimes.Text(), 1, szTimes.Length(), stdout);
		szTimes.Kill();
	}
	if ((psOptions->szOrder != NULL) && !CIndexOrder::Write(pcIndex->GetIndex(), psOptions->szOrder))
	{
		fprintf(stderr, "%s:1:1: error: hcp65index can't write the index's order.\n", psOptions->szOrder);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Text made for stdout written there.
//
//////////////////////////////////////////////////////////////////////////
static void WriteOutput(CChars* pszOutput)
{
	fwrite(pszOutput->Text(), 1, pszOutput->Length(), stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// Every link between the indexed classes printed (CClassRelations), the
// files relative to szRoot.
//
//////////////////////////////////////////////////////////////////////////
static void PrintRelations(CClassRelations* pcRelations, const char* szRoot)
{
	CChars	szOutput;

	szOutput.Init();
	pcRelations->Print(&szOutput, szRoot);
	WriteOutput(&szOutput);
	szOutput.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the website's class pages are made from printed, for the
// descriptions paszPages, and each page's two ring diagrams written to
// szFolder (CClassPages), the files relative to szRoot.  Failed if a
// description is wrong.
//
//////////////////////////////////////////////////////////////////////////
static int WriteClassPages(CClassRelations* pcRelations, CDiagramFonts* pcFonts, const char* szFolder, CArrayChars* paszPages, const char* szRoot)
{
	CClassPages	cPages;
	CArrayChars	aszWritten;
	CChars		szOutput;
	CChars		szErrors;
	size		uiDrawn;
	size		i;
	int			iResult;

	iResult = HCP65_INDEX_EXIT_OK;
	cPages.Init(pcRelations, pcFonts);
	szErrors.Init();
	cPages.Find(paszPages, &szErrors);
	szOutput.Init();
	cPages.Print(szRoot, &szOutput);
	aszWritten.Init();
	uiDrawn = cPages.Draw(szFolder, &aszWritten);
	for (i = 0; i < aszWritten.NumElements(); i++)
	{
		szOutput.Append("diagram\t");
		szOutput.Append(aszWritten.GetText(i));
		szOutput.Append(".svg\n");
	}
	WriteOutput(&szOutput);
	fputs(szErrors.Text(), stdout);
	printf("hcp65index: %d classes, %d diagrams, %d written.\n", (int)cPages.NumClasses(), (int)uiDrawn, (int)cPages.NumWritten());
	if (!szErrors.Empty())
	{
		iResult = HCP65_INDEX_EXIT_FAILED;
	}
	aszWritten.Kill();
	szOutput.Kill();
	szErrors.Kill();
	cPages.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions indexed into one symbol table for the website's
// references to code, and from the same index, with bRelations every
// link between their classes printed (as -relations alone prints them),
// and with szClassPages the class pages' facts printed and their
// diagrams written there for the descriptions paszPages, measured with
// szFonts' fonts.
//
//////////////////////////////////////////////////////////////////////////
static int IndexSolutions(SIndexingOptions* psOptions, STableOutputs* psOutputs)
{
	const char*			szClassPages;
	CBuildWorkspace		cWorkspace;
	CHCP65Index			cIndex;
	CSymbolTable		cTable;
	CClassRelations		cRelations;
	CDiagramFonts		cFonts;
	CFileUtil			cFileUtil;
	CArrayChars			aszProblems;
	CChars				szRoot;
	size				i;
	size				uiIndexed;
	size				uiToIndex;
	int					iResult;

	szClassPages = psOutputs->szClassPages;
	cFonts.Init();
	if (szClassPages != NULL)
	{
		if (!cFonts.LoadFolder(psOutputs->szFonts))
		{
			fprintf(stderr, "hcp65index: the diagrams' fonts aren't in %s.\n", psOutputs->szFonts);
			cFonts.Kill();
			return HCP65_INDEX_EXIT_FAILED;
		}
		cFileUtil.TouchDir(szClassPages);
		if (!cFileUtil.IsDirectory(szClassPages))
		{
			fprintf(stderr, "hcp65index: can't make %s.\n", szClassPages);
			cFonts.Kill();
			return HCP65_INDEX_EXIT_FAILED;
		}
	}
	iResult = OpenRootSolutions(&cWorkspace, psOptions, &szRoot);

	if (iResult == HCP65_INDEX_EXIT_OK)
	{
		InitIndex(&cIndex, &cWorkspace, psOptions);
		cIndex.SetProgress(psOptions->szRoot, psOptions->bProgress, psOutputs->bProblems);
		cIndex.SetDumps(psOutputs->szDumps, psOutputs->szDumpsFull);
		cIndex.SetThreads(psOptions->iThreads);
		if (cIndex.IsMissingSystemDirectories())
		{
			fprintf(stderr, "hcp65index: warning: some of the compiler's own headers aren't on this machine.\n");
		}
		cIndex.StartIndexing();
		cIndex.WaitForIndexing();
		cIndex.GetIndexingProgress(&uiIndexed, &uiToIndex);

		aszProblems.Init();
		cIndex.TakeIndexingProblems(&aszProblems);
		if (psOutputs->bProblems)
		{
			for (i = 0; i < aszProblems.NumElements(); i++)
			{
				printf("%s\n", aszProblems.GetText(i));
			}
		}

		cTable.Init(psOptions->szRoot);
		cTable.Gather(cIndex.GetIndex());
		if (!cTable.Write(psOutputs->szOut))
		{
			fprintf(stderr, "%s:1:1: error: hcp65index can't write the symbol table.\n", psOutputs->szOut);
			iResult = HCP65_INDEX_EXIT_FAILED;
		}
		else
		{
			printf("hcp65index: %d symbols from %d units in %d ms; %d units couldn't include everything.\n", (int)cTable.NumEntries(), (int)uiIndexed, (int)cIndex.GetIndexingMilliseconds(), (int)cIndex.NumIndexingProblemUnits());
		}
		cTable.Kill();
		aszProblems.Kill();
		if (!WriteMeasurements(&cIndex, psOptions))
		{
			iResult = HCP65_INDEX_EXIT_FAILED;
		}
		if ((psOutputs->bRelations || (szClassPages != NULL)) && (iResult == HCP65_INDEX_EXIT_OK))
		{
			cRelations.Init();
			cRelations.Run(&cIndex);
			if (psOutputs->bRelations)
			{
				PrintRelations(&cRelations, szRoot.Text());
			}
			if (szClassPages != NULL)
			{
				iResult = WriteClassPages(&cRelations, &cFonts, szClassPages, psOutputs->paszPages, szRoot.Text());
			}
			cRelations.Kill();
		}
		cIndex.Kill();
	}
	cWorkspace.Kill();
	szRoot.Kill();
	cFonts.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The folder the files are shown relative to: the options' szRoot, or if
// it is NULL
// the git repository the first solution is in, or its folder if it isn't
// in one; a full path, its separators the index's (CHCP65Index::Shown
// compares them as they are).
//
//////////////////////////////////////////////////////////////////////////
static void FindRootFolder(SIndexingOptions* psOptions, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szFound;

	pszDest->Init(psOptions->szRoot ? psOptions->szRoot : psOptions->paszSolutions->GetText(0));
	cFileUtil.FullPath(pszDest);
	if (psOptions->szRoot == NULL)
	{
		cFileUtil.RemoveLastFromPath(pszDest);
		szFound.Init();
		if (FindGitRoot(pszDest->Text(), &szFound))
		{
			pszDest->Kill();
			pszDest->Init(szFound);
			cFileUtil.FixSeparators(pszDest);
		}
		szFound.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions indexed and the classes CClassQuery finds by the words
// (separated by commas, "-" for none) and the shapes (NULL for none)
// listed, each with its header comment.
//
//////////////////////////////////////////////////////////////////////////
static int FindClasses(const char* szWords, const char* szShapes, SIndexingOptions* psOptions)
{
	CBuildWorkspace			cWorkspace;
	CHCP65Index				cIndex;
	CClassQuery				cQuery;
	CArrayClassQueryMatches	asMatches;
	SClassQueryMatch*		psMatch;
	CArrayChars				aszProblems;
	CChars					szFolder;
	CChars					szOutput;
	const char*				szLine;
	const char*				szEnd;
	size					i;
	int						iResult;

	cQuery.Init();
	if (StringCompare(szWords, "-") != 0)
	{
		cQuery.AddWords(szWords);
	}
	if (szShapes && !cQuery.AddShapes(szShapes))
	{
		fprintf(stderr, "hcp65index: -holds takes pointer, count and self, separated by commas: %s\n", szShapes);
		cQuery.Kill();
		return HCP65_INDEX_EXIT_USAGE;
	}
	if ((cQuery.NumWords() == 0) && (cQuery.GetShapes() == 0))
	{
		fprintf(stderr, "hcp65index: -classes needs words or -holds shapes, or it would list every class.\n");
		cQuery.Kill();
		return HCP65_INDEX_EXIT_USAGE;
	}

	iResult = OpenRootSolutions(&cWorkspace, psOptions, &szFolder);
	if (iResult == HCP65_INDEX_EXIT_OK)
	{
		InitIndex(&cIndex, &cWorkspace, psOptions);
		cIndex.SetProgress(szFolder.Text(), false);
		cIndex.SetDumps(NULL, NULL);
		cIndex.SetThreads(psOptions->iThreads);
		cIndex.StartIndexing();
		cIndex.WaitForIndexing();
		aszProblems.Init();
		cIndex.TakeIndexingProblems(&aszProblems);
		aszProblems.Kill();

		asMatches.Init();
		cQuery.Run(&cIndex, &asMatches);
		szOutput.Init();
		for (i = 0; i < asMatches.NumElements(); i++)
		{
			psMatch = asMatches.Get(i);
			szOutput.Append(cIndex.Shown(psMatch->szFile.Text()))->Append(':')->Append(psMatch->iLine + 1)->Append(": ")->Append(psMatch->szKey);
			szOutput.Append(" (")->Append(psMatch->szWhy)->Append(')')->AppendNewLine();
			if (psMatch->szComment.Empty())
			{
				szOutput.Append("    (no comment)")->AppendNewLine();
			}
			for (szLine = psMatch->szComment.Text(); *szLine != '\0'; szLine = (*szEnd == '\0') ? szEnd : szEnd + 1)
			{
				szEnd = strchr(szLine, '\n');
				szEnd = szEnd ? szEnd : szLine + strlen(szLine);
				szOutput.Append("    ")->AppendSubString(szLine, szEnd - szLine)->AppendNewLine();
			}
		}
		szOutput.Append((uint32)asMatches.NumElements())->Append((asMatches.NumElements() == 1) ? " class." : " classes.")->AppendNewLine();
		WriteOutput(&szOutput);
		szOutput.Kill();
		CClassQuery::KillMatches(&asMatches);
		cIndex.Kill();
	}
	cWorkspace.Kill();
	szFolder.Kill();
	cQuery.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// -usages: each member szNames names (as a page's references name them,
// commas between them) and its uses, a line each, "<file>:<line>:
// <function it is in> <call|read|write|...> <symbol>", the file relative
// to the root; "-" for a use in no function or class.  A name that
// names nothing is an error on stderr and the exit code is 1, but the
// others are still printed (the IDE's analysis page, "Finding what a
// member's description depends on").
//
//////////////////////////////////////////////////////////////////////////
static int FindUsages(const char* szNames, SIndexingOptions* psOptions)
{
	CBuildWorkspace		cWorkspace;
	CHCP65Index			cIndex;
	CSymbolTable		cTable;
	CReferenceResolver	cResolver;
	CArrayChars			aszNames;
	CArrayChars			aszFiles;
	CArrayChars			aszProblems;
	CArrayInt			aiSymbols;
	CArrayMemberUsages	asUsages;
	SMemberUsage*		psUsage;
	CChars				szFolder;
	CChars				szOutput;
	size				i;
	size				j;
	int					iResult;

	aszNames.Init();
	SplitMemberNames(szNames, &aszNames);
	if (aszNames.NumElements() == 0)
	{
		fprintf(stderr, "hcp65index: -usages needs the members' names, commas between them: CBaseMap::Activate,CBaseMap::mbActive\n");
		aszNames.Kill();
		return HCP65_INDEX_EXIT_USAGE;
	}

	iResult = OpenRootSolutions(&cWorkspace, psOptions, &szFolder);
	if (iResult == HCP65_INDEX_EXIT_OK)
	{
		InitIndex(&cIndex, &cWorkspace, psOptions);
		cIndex.SetProgress(szFolder.Text(), psOptions->bProgress);
		cIndex.SetDumps(NULL, NULL);
		cIndex.SetThreads(psOptions->iThreads);
		cIndex.StartIndexing();
		cIndex.WaitForIndexing();
		aszProblems.Init();
		cIndex.TakeIndexingProblems(&aszProblems);
		aszProblems.Kill();

		cTable.Init(szFolder.Text());
		cTable.Gather(cIndex.GetIndex());
		aszFiles.Init();
		cResolver.Init(&cTable, &aszFiles);
		szOutput.Init();
		for (i = 0; i < aszNames.NumElements(); i++)
		{
			aiSymbols.Init();
			if (FindMemberSymbols(cIndex.GetIndex(), &cResolver, aszNames.GetText(i), &aiSymbols) == 0)
			{
				fprintf(stderr, "hcp65index: %s names no symbol the solutions declare under %s.\n", aszNames.GetText(i), szFolder.Text());
				iResult = HCP65_INDEX_EXIT_FAILED;
			}
			else
			{
				asUsages.Init();
				FindMemberUsages(cIndex.GetIndex(), &aiSymbols, &asUsages);
				szOutput.Append(aszNames.GetText(i))->Append(": ")->Append((uint32)asUsages.NumElements())->Append((asUsages.NumElements() == 1) ? " use" : " uses")->AppendNewLine();
				for (j = 0; j < asUsages.NumElements(); j++)
				{
					psUsage = asUsages.Get(j);
					szOutput.Append(cIndex.Shown(psUsage->szFile.Text()))->Append(':')->Append(psUsage->iLine + 1)->Append(": ");
					szOutput.Append(psUsage->szContainer.Empty() ? "-" : psUsage->szContainer.Text())->Append(' ');
					szOutput.Append(GetMemberUsageName(psUsage->uiUsage))->Append(' ')->Append(psUsage->szSymbol)->AppendNewLine();
				}
				KillRecords(&asUsages);
			}
			aiSymbols.Kill();
		}
		WriteOutput(&szOutput);
		szOutput.Kill();
		cResolver.Kill();
		aszFiles.Kill();
		cTable.Kill();
		cIndex.Kill();
	}
	cWorkspace.Kill();
	szFolder.Kill();
	aszNames.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace's solutions indexed for CClassRelations, with progress
// shown relative to szRoot as -progress asks; what the units couldn't
// include is left out.
//
//////////////////////////////////////////////////////////////////////////
static void IndexForRelations(CHCP65Index* pcIndex, CBuildWorkspace* pcWorkspace, SIndexingOptions* psOptions, const char* szRoot)
{
	CArrayChars	aszProblems;

	InitIndex(pcIndex, pcWorkspace, psOptions);
	pcIndex->SetProgress(szRoot, psOptions->bProgress);
	pcIndex->SetDumps(NULL, NULL);
	pcIndex->SetThreads(psOptions->iThreads);
	pcIndex->StartIndexing();
	pcIndex->WaitForIndexing();
	aszProblems.Init();
	pcIndex->TakeIndexingProblems(&aszProblems);
	aszProblems.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions indexed and every link of their classes written
// (CClassRelations::Print).
//
//////////////////////////////////////////////////////////////////////////
static int RelateClasses(SIndexingOptions* psOptions)
{
	CBuildWorkspace		cWorkspace;
	CHCP65Index			cIndex;
	CClassRelations		cRelations;
	CChars				szFolder;
	int					iResult;

	iResult = OpenRootSolutions(&cWorkspace, psOptions, &szFolder);
	if (iResult == HCP65_INDEX_EXIT_OK)
	{
		IndexForRelations(&cIndex, &cWorkspace, psOptions, szFolder.Text());

		cRelations.Init();
		cRelations.Run(&cIndex);
		PrintRelations(&cRelations, szFolder.Text());
		cRelations.Kill();
		cIndex.Kill();
	}
	cWorkspace.Kill();
	szFolder.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The repositories pcAnalysis's files are in, whose recent commits it
// reads (CAnalysis::SetHistory, for CoChange).
//
//////////////////////////////////////////////////////////////////////////
static void SetHistory(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CGitRepositories	cGit;
	CArrayChars			aszRepositories;
	const char*			szFile;
	size				i;

	pcIndex = pcAnalysis->GetIndex();
	cGit.Init();
	for (i = 0; i < pcIndex->NumFiles(); i++)
	{
		szFile = pcIndex->GetFileName(i);
		if ((szFile != NULL) && pcAnalysis->IsAnalysed(szFile))
		{
			cGit.FindRepository(szFile);
		}
	}
	aszRepositories.Init();
	for (i = 0; i < cGit.NumRepositories(); i++)
	{
		aszRepositories.Add(cGit.GetRepository(i)->GetRoot());
	}
	pcAnalysis->SetHistory(RunGit, &aszRepositories);
	aszRepositories.Kill();
	cGit.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The lines the working tree's diff against szCommit touches, in the
// repository szRepositoryFolder is in (NULL for the first solution's),
// and the files git doesn't track there: false, said on stderr, if git
// can't give them.  A range, <a>..<b>, is the lines its commits touch,
// without the untracked files.  A change only of how much white space
// there is (a declaration realigned) isn't one.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadChangedLines(const char* szCommit, const char* szRepositoryFolder, CArrayChars* paszSolutions, CChangedLines* pcChanged)
{
	CFileUtil	cFileUtil;
	CChars		szFolder;
	CChars		szRepository;
	CArrayChars	aszArguments;
	CArrayChars	aszUntracked;
	CChars		szOutput;
	CChars		szErrors;
	bool		bResult;
	size		i;

	if (szRepositoryFolder != NULL)
	{
		szFolder.Init(szRepositoryFolder);
		cFileUtil.FullPath(&szFolder);
	}
	else
	{
		szFolder.Init(paszSolutions->GetText(0));
		cFileUtil.FullPath(&szFolder);
		cFileUtil.RemoveLastFromPath(&szFolder);
	}
	szRepository.Init();
	if (!FindGitRoot(szFolder.Text(), &szRepository))
	{
		fprintf(stderr, "hcp65index: error: -changed: %s isn't in a git repository.\n", szFolder.Text());
		szRepository.Kill();
		szFolder.Kill();
		return false;
	}

	aszArguments.Init();
	aszArguments.Add("diff");
	aszArguments.Add("-U0");
	aszArguments.Add("--ignore-space-change");
	aszArguments.Add("--no-color");
	aszArguments.Add("--no-ext-diff");
	aszArguments.Add(szCommit);
	aszArguments.Add("--");
	szOutput.Init();
	szErrors.Init();
	bResult = RunGit(szRepository.Text(), &aszArguments, &szOutput, &szErrors);
	if (bResult)
	{
		pcChanged->AddDiff(szRepository.Text(), szOutput.Text());
	}
	if (bResult && (strstr(szCommit, "..") == NULL))
	{
		aszArguments.ReInit();
		aszArguments.Add("ls-files");
		aszArguments.Add("--others");
		aszArguments.Add("--exclude-standard");
		szOutput.Clear();
		bResult = RunGit(szRepository.Text(), &aszArguments, &szOutput, &szErrors);
		if (bResult)
		{
			aszUntracked.Init();
			aszUntracked.Split(szOutput.Text(), '\n');
			for (i = 0; i < aszUntracked.NumElements(); i++)
			{
				if (aszUntracked.GetText(i)[0] != '\0')
				{
					pcChanged->AddWholeFile(szRepository.Text(), aszUntracked.GetText(i));
				}
			}
			aszUntracked.Kill();
		}
	}
	if (!bResult)
	{
		fprintf(stderr, "hcp65index: error: -changed %s: %s\n", szCommit, szErrors.Text());
	}
	szErrors.Kill();
	szOutput.Kill();
	aszArguments.Kill();
	szRepository.Kill();
	szFolder.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions indexed and the Analyse command's checks run over the
// files under the options' szRoot (NULL for the repository the first
// solution is in,
// or its folder if it isn't in one): the findings and the summary
// printed (CAnalysis::Print), the files relative to the root.  With
// szChanged only the findings on the lines changed since that commit
// are printed (ReadChangedLines), the diff read in the repository
// szRepository is in (NULL for the first solution's).
//
//////////////////////////////////////////////////////////////////////////
static int AnalyseSolutions(SIndexingOptions* psOptions, const char* szChanged, const char* szRepository)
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
	CChars				szOutput;
	CChars				szSolution;
	CChars				szCounts;
	CMapStringInt		cLastCounts;
	CChangedLines		cChanged;
	bool				bLast;
	size				i;
	int					iResult;

	cChanged.Init();
	if ((szChanged != NULL) && !ReadChangedLines(szChanged, szRepository, psOptions->paszSolutions, &cChanged))
	{
		cChanged.Kill();
		return HCP65_INDEX_EXIT_FAILED;
	}
	iResult = OpenRootSolutions(&cWorkspace, psOptions, &szFolder);
	if (iResult == HCP65_INDEX_EXIT_OK)
	{
		InitIndex(&cIndex, &cWorkspace, psOptions);
		cIndex.SetProgress(szFolder.Text(), psOptions->bProgress);
		cIndex.SetDumps(NULL, NULL);
		cIndex.SetThreads(psOptions->iThreads);
		cIndex.SetUnitChecks(GetUnitInspections());
		if (cIndex.IsMissingSystemDirectories())
		{
			fprintf(stderr, "hcp65index: warning: some of the compiler's own headers aren't on this machine.\n");
		}
		cIndex.StartIndexing();
		cIndex.WaitForIndexing();
		aszProblems.Init();
		cIndex.TakeIndexingProblems(&aszProblems);
		aszProblems.Kill();
		if (!WriteMeasurements(&cIndex, psOptions))
		{
			iResult = HCP65_INDEX_EXIT_FAILED;
		}

		cAnalysis.Init(cIndex.GetIndex(), szFolder.Text());
		cAnalysis.AddInspections();
		cAnalysis.SetWorkspace(&cIndex, &cTexts);
		SetHistory(&cAnalysis);
		if (szChanged != NULL)
		{
			cAnalysis.SetChanged(&cChanged);
		}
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
		szCounts.Init(psOptions->paszSolutions->GetText(0));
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
		//Which configuration each solution was read in: what one leaves out, another uses.
		for (i = 0; i < psOptions->paszSolutions->NumElements(); i++)
		{
			szSolution.Init();
			cFileUtil.GetFileName(&szSolution, psOptions->paszSolutions->GetText(i));
			szOutput.Append("Read ")->Append(szSolution)->Append(" in ")->Append(cIndex.GetSolutionConfiguration(i) ? cIndex.GetSolutionConfiguration(i) : "no configuration")->AppendNewLine();
			szSolution.Kill();
		}
		WriteOutput(&szOutput);
		szOutput.Kill();
		cAnalysis.Kill();
		cIndex.Kill();
	}
	cWorkspace.Kill();
	szFolder.Kill();
	cChanged.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The pages' references to code resolved against a written table, for the
// website's build: the same code the IDE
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
				cResolver.SetPage(paszPages->GetText(i));
				cResolver.ResolvePage(cPage.Text(), &asReferences);
				cResolver.SetPage(NULL);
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
// project the page is an item of: the
// solutions' projects are read, not indexed.
//
//////////////////////////////////////////////////////////////////////////
static int CheckExamples(SIndexingOptions* psOptions, CArrayChars* paszPages)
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

	iResult = OpenSolutions(&cWorkspace, psOptions->paszSolutions);

	if (iResult == HCP65_INDEX_EXIT_OK)
	{
		InitIndex(&cIndex, &cWorkspace, psOptions);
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
				KillRecords(&asProblems);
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
// hcp65index -diagrams: the pages' mermaid flowcharts drawn into
// szFolder, errors printed; the folder's other diagrams deleted.  With
// szTable, class diagrams checked and ranked against the symbol table.
//
//////////////////////////////////////////////////////////////////////////
static int DrawDiagrams(const char* szFolder, const char* szFonts, const char* szTable, CArrayChars* paszPages)
{
	CPageDiagrams	cDiagrams;
	CTextFile		cPage;
	CChars			szErrors;
	size			i;
	size			uiRemoved;
	int				iResult;

	if (!cDiagrams.Init(szFolder, szFonts))
	{
		fprintf(stderr, "hcp65index: the diagrams' fonts aren't in %s.\n", szFonts);
		cDiagrams.Kill();
		return HCP65_INDEX_EXIT_FAILED;
	}
	if (szTable != NULL)
	{
		cDiagrams.SetTable(szTable);
	}
	iResult = HCP65_INDEX_EXIT_OK;
	szErrors.Init();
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
			cDiagrams.DrawPage(paszPages->GetText(i), cPage.Text(), &szErrors);
		}
		cPage.Kill();
	}
	fputs(szErrors.Text(), stdout);
	szErrors.Kill();
	uiRemoved = (iResult == HCP65_INDEX_EXIT_OK) ? cDiagrams.RemoveOthers() : 0;
	printf("hcp65index: %d diagrams, %d written, %d removed, %d errors.\n", (int)cDiagrams.NumDiagrams(), (int)cDiagrams.NumWritten(), (int)uiRemoved, (int)cDiagrams.NumErrors());
	if (cDiagrams.NumErrors() > 0)
	{
		iResult = HCP65_INDEX_EXIT_FAILED;
	}
	cDiagrams.Kill();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// -checks: the checks -analyse makes, by name, as a table's rows.
//
//////////////////////////////////////////////////////////////////////////
static int ListChecks(void)
{
	CAnalysis	cAnalysis;
	CChars		szOutput;

	cAnalysis.Init(NULL, NULL);
	cAnalysis.AddInspections();
	cAnalysis.SortInspections();
	szOutput.Init();
	cAnalysis.PrintChecks(&szOutput);
	printf("%s", szOutput.Text());
	szOutput.Kill();
	cAnalysis.Kill();
	return HCP65_INDEX_EXIT_OK;
}


//////////////////////////////////////////////////////////////////////////
//
// hcp65index -root <folder> -out <file> [-problems] [-config <name>] [-libc65 <directory>] <solution.sln>...
// hcp65index -resolve <table> -files <list> <page.md>...
// hcp65index -examples [-libc65 <directory>] <solution.sln>... -pages <page.md>...
// hcp65index -diagrams <folder> -fonts <folder> [-table <folder>] -pages <page.md>...
// hcp65index -root <folder> -out <file> [-relations] -classpages <folder> -fonts <folder> [...] <solution.sln>... -pages <Header.md>...
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	CArrayChars			aszArguments;	//The solutions, or with -resolve the pages.
	SIndexingOptions	sOptions;
	STableOutputs		sOutputs;
	uint64				uiAvailable;
	CArrayChars			aszPages;		//With -examples, after -pages.
	bool				bExamples;
	bool				bPages;
	bool				bAnalyse;
	bool				bRelations;
	const char*			szOut;
	const char*			szTable;
	const char*			szTableFolder;
	const char*			szFiles;
	const char*			szDumps;
	const char*			szDumpsFull;
	const char*			szClasses;
	const char*			szUsages;
	const char*			szDiagrams;
	const char*			szClassPages;
	const char*			szFonts;
	const char*			szHolds;
	const char*			szChanged;
	const char*			szRepository;
	bool				bProblems;
	bool				bUsage;
	bool				bChecks;
	int					i;
	int					iResult;

	TypesInit();
	TypeConverterInit();
	MemoryInit();

	sOptions.szRoot = NULL;
	szOut = NULL;
	szTable = NULL;
	szTableFolder = NULL;
	szFiles = NULL;
	sOptions.szLibc65 = NULL;
	sOptions.szConfiguration = NULL;
	sOptions.szHostConfiguration = NULL;
	szDumps = NULL;
	szDumpsFull = NULL;
	szClasses = NULL;
	szUsages = NULL;
	szDiagrams = NULL;
	szClassPages = NULL;
	szFonts = NULL;
	szHolds = NULL;
	szChanged = NULL;
	szRepository = NULL;
	sOptions.iThreads = 0;
	sOptions.szOrder = NULL;
	sOptions.bTimes = false;
	sOptions.bLazy = true;
	bProblems = false;
	sOptions.bProgress = false;
	bUsage = false;
	bChecks = false;
	bExamples = false;
	bPages = false;
	bAnalyse = false;
	bRelations = false;
	aszArguments.Init();
	sOptions.paszSolutions = &aszArguments;
	aszPages.Init();
	for (i = 1; i < argc; i++)
	{
		if ((StringCompare(argv[i], "-root") == 0) && (i + 1 < argc))
		{
			sOptions.szRoot = argv[++i];
		}
		else if ((StringCompare(argv[i], "-out") == 0) && (i + 1 < argc))
		{
			szOut = argv[++i];
		}
		else if ((StringCompare(argv[i], "-resolve") == 0) && (i + 1 < argc))
		{
			szTable = argv[++i];
		}
		else if ((StringCompare(argv[i], "-table") == 0) && (i + 1 < argc))
		{
			szTableFolder = argv[++i];
		}
		else if ((StringCompare(argv[i], "-files") == 0) && (i + 1 < argc))
		{
			szFiles = argv[++i];
		}
		else if ((StringCompare(argv[i], "-libc65") == 0) && (i + 1 < argc))
		{
			sOptions.szLibc65 = argv[++i];
		}
		else if ((StringCompare(argv[i], "-config") == 0) && (i + 1 < argc))
		{
			sOptions.szConfiguration = argv[++i];
		}
		else if ((StringCompare(argv[i], "-hostconfig") == 0) && (i + 1 < argc))
		{
			sOptions.szHostConfiguration = argv[++i];
		}
		else if ((StringCompare(argv[i], "-dumps") == 0) && (i + 1 < argc))
		{
			szDumps = argv[++i];
			//The dumps are of whole trees, to be compared with another run's.
			sOptions.bLazy = false;
		}
		else if ((StringCompare(argv[i], "-threads") == 0) && (i + 1 < argc))
		{
			sOptions.iThreads = atoi(argv[++i]);
		}
		else if ((StringCompare(argv[i], "-dumpsfull") == 0) && (i + 1 < argc))
		{
			szDumpsFull = argv[++i];
		}
		else if ((StringCompare(argv[i], "-order") == 0) && (i + 1 < argc))
		{
			sOptions.szOrder = argv[++i];
		}
		else if (StringCompare(argv[i], "-nolazy") == 0)
		{
			sOptions.bLazy = false;
		}
		else if (StringCompare(argv[i], "-times") == 0)
		{
			sOptions.bTimes = true;
		}
		else if (StringCompare(argv[i], "-problems") == 0)
		{
			bProblems = true;
		}
		else if (StringCompare(argv[i], "-progress") == 0)
		{
			sOptions.bProgress = true;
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
		else if (StringCompare(argv[i], "-checks") == 0)
		{
			bChecks = true;
		}
		else if (StringCompare(argv[i], "-relations") == 0)
		{
			bRelations = true;
		}
		else if ((StringCompare(argv[i], "-classes") == 0) && (i + 1 < argc))
		{
			szClasses = argv[++i];
		}
		else if ((StringCompare(argv[i], "-usages") == 0) && (i + 1 < argc))
		{
			szUsages = argv[++i];
		}
		else if ((StringCompare(argv[i], "-classpages") == 0) && (i + 1 < argc))
		{
			szClassPages = argv[++i];
		}
		else if ((StringCompare(argv[i], "-diagrams") == 0) && (i + 1 < argc))
		{
			szDiagrams = argv[++i];
		}
		else if ((StringCompare(argv[i], "-fonts") == 0) && (i + 1 < argc))
		{
			szFonts = argv[++i];
		}
		else if ((StringCompare(argv[i], "-holds") == 0) && (i + 1 < argc))
		{
			szHolds = argv[++i];
		}
		else if ((StringCompare(argv[i], "-changed") == 0) && (i + 1 < argc))
		{
			szChanged = argv[++i];
		}
		else if ((StringCompare(argv[i], "-repository") == 0) && (i + 1 < argc))
		{
			szRepository = argv[++i];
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

	//-table is -diagrams' only.
	if ((szTableFolder != NULL) && (szDiagrams == NULL))
	{
		bUsage = true;
	}

	//Without -threads, as many as the memory available holds (12 needed more than a 7.4 GB machine had).
	if (sOptions.iThreads <= 0)
	{
		uiAvailable = SystemMemoryAvailable();
		sOptions.iThreads = CWorkspaceIndex::ThreadsForMemory(uiAvailable);
		if (sOptions.bProgress)
		{
			fprintf(stderr, "hcp65index: %d thread%s, for %.1f GB of memory available\n", sOptions.iThreads, (sOptions.iThreads == 1) ? "" : "s", (double)uiAvailable / (1024.0 * 1024.0 * 1024.0));
			fflush(stderr);
		}
	}

	sOutputs.szOut = szOut;
	sOutputs.szDumps = szDumps;
	sOutputs.szDumpsFull = szDumpsFull;
	sOutputs.szClassPages = NULL;
	sOutputs.szFonts = NULL;
	sOutputs.paszPages = NULL;
	sOutputs.bProblems = bProblems;
	sOutputs.bRelations = bRelations;
	if (bChecks)
	{
		if (argc == 2)
		{
			iResult = ListChecks();
		}
		else
		{
			PrintUsage();
			iResult = HCP65_INDEX_EXIT_USAGE;
		}
	}
	else if (szClassPages != NULL)
	{
		if (!bUsage && (szFonts != NULL) && bPages && (szOut != NULL) && (sOptions.szRoot != NULL) && (szDiagrams == NULL) && !bAnalyse && !bExamples && (szClasses == NULL) && (szHolds == NULL) && (szChanged == NULL) && (szRepository == NULL) && (szTable == NULL) && (szFiles == NULL) && (szDumps == NULL) && (aszArguments.NumElements() > 0))
		{
			sOutputs.szClassPages = szClassPages;
			sOutputs.szFonts = szFonts;
			sOutputs.paszPages = &aszPages;
			iResult = IndexSolutions(&sOptions, &sOutputs);
		}
		else
		{
			PrintUsage();
			iResult = HCP65_INDEX_EXIT_USAGE;
		}
	}
	else if ((szDiagrams != NULL) || (szFonts != NULL))
	{
		if (!bUsage && (szDiagrams != NULL) && (szFonts != NULL) && bPages && !bRelations && !bAnalyse && !bExamples && (szClasses == NULL) && (szHolds == NULL) && (szChanged == NULL) && (szRepository == NULL) && (szTable == NULL) && (szFiles == NULL) && (szOut == NULL) && (szDumps == NULL) && (sOptions.szRoot == NULL) && (aszArguments.NumElements() == 0))
		{
			iResult = DrawDiagrams(szDiagrams, szFonts, szTableFolder, &aszPages);
		}
		else
		{
			PrintUsage();
			iResult = HCP65_INDEX_EXIT_USAGE;
		}
	}
	else if (szUsages != NULL)
	{
		if (!bUsage && !bRelations && (szClasses == NULL) && (szHolds == NULL) && (szChanged == NULL) && (szRepository == NULL) && !bAnalyse && !bExamples && !bPages && (szTable == NULL) && (szFiles == NULL) && (szOut == NULL) && (szDumps == NULL) && (aszArguments.NumElements() > 0))
		{
			iResult = FindUsages(szUsages, &sOptions);
		}
		else
		{
			PrintUsage();
			iResult = HCP65_INDEX_EXIT_USAGE;
		}
	}
	else if (!bUsage && bRelations && (szClasses == NULL) && (szHolds == NULL) && (szChanged == NULL) && (szRepository == NULL) && !bAnalyse && !bExamples && !bPages && (szTable == NULL) && (szFiles == NULL) && (szOut == NULL) && (szDumps == NULL) && (aszArguments.NumElements() > 0))
	{
		iResult = RelateClasses(&sOptions);
	}
	else if (!bUsage && !bRelations && (szClasses != NULL) && (szChanged == NULL) && (szRepository == NULL) && !bAnalyse && !bExamples && !bPages && (szTable == NULL) && (szFiles == NULL) && (szOut == NULL) && (szDumps == NULL) && (aszArguments.NumElements() > 0))
	{
		iResult = FindClasses(szClasses, szHolds, &sOptions);
	}
	else if (!bUsage && !bRelations && (szClasses == NULL) && (szHolds == NULL) && bAnalyse && !bExamples && !bPages && (szTable == NULL) && (szFiles == NULL) && (szOut == NULL) && (szDumps == NULL) && (aszArguments.NumElements() > 0) && ((szRepository == NULL) || (szChanged != NULL)))
	{
		iResult = AnalyseSolutions(&sOptions, szChanged, szRepository);
	}
	else if (!bUsage && !bRelations && !bAnalyse && bExamples && bPages && (szTable == NULL) && (szFiles == NULL) && (sOptions.szRoot == NULL) && (szOut == NULL) && (aszArguments.NumElements() > 0))
	{
		iResult = CheckExamples(&sOptions, &aszPages);
	}
	else if (!bUsage && !bRelations && !bAnalyse && !bExamples && !bPages && (szTable != NULL) && (szFiles != NULL) && (sOptions.szRoot == NULL) && (szOut == NULL))
	{
		iResult = ResolvePages(szTable, szFiles, &aszArguments);
	}
	else if (!bUsage && !bAnalyse && !bExamples && !bPages && (szTable == NULL) && (szFiles == NULL) && (sOptions.szRoot != NULL) && (szOut != NULL) && (aszArguments.NumElements() > 0))
	{
		iResult = IndexSolutions(&sOptions, &sOutputs);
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

