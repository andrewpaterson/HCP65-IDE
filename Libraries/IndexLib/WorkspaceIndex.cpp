/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/Timer.h"
#include "CppCompilerLib/CppParser.h"
#include "CppCompilerLib/CPPSemanticPass.h"
#include "CppCompilerLib/CPPTargetHost.h"
#include "BuildLib/Build.h"
#include "SystemHeaders.h"
#include "WorkspaceIndex.h"


//Each thread indexing has a whole parsed unit, and a workspace its memory is kept in (TakeUnitWorkspace).  Measured
//2026-12-13 on nine solutions (2,322 files), 8 cores: 8 threads 302 s, 12 threads 235 s, 16 threads 231 s and more
//memory, so 12.
#define WORKSPACE_INDEX_THREADS	12
#define WORKSPACE_INDEX_DELAY_STEP	20		//Milliseconds between a delayed unit's looks at whether the indexing was stopped.

//What indexing needs besides its threads (the index, the projects, the header cache of the projects being indexed), and
//what each thread needs more (a unit's tokens and tree: up to 280 MB for one that includes MinGW's or the C++
//library's headers), for ThreadsForMemory.  Measured on the website's five solutions with their headers left unparsed
//(2026-12-25): 2.7 GB on two threads, 6.0 GB on twelve, so 2.0 GB and 0.33 GB a thread; the thread's rounded up.
#define WORKSPACE_INDEX_BASE_MEMORY		((uint64)2048 * 1024 * 1024)
#define WORKSPACE_INDEX_THREAD_MEMORY	((uint64)512 * 1024 * 1024)


//What g++ defines itself for 64-bit Linux, those code and the system's headers ask about (AddGCCDefines).  The last six
//are what GCC's <limits.h> takes its values from: without them an #if finds INT_MAX to be 0.
static const char* gaszGCCDefines[] = { "__GNUC__=13", "__GNUC_MINOR__=3", "__GNUG__=13", "__linux__=1", "__linux=1", "__gnu_linux__=1", "__unix__=1", "__unix=1", "__ELF__=1", "__x86_64__=1", "__x86_64=1", "__amd64__=1", "__amd64=1", "__LP64__=1", "_LP64=1", "_GNU_SOURCE=1",
	"__CHAR_BIT__=8", "__SCHAR_MAX__=0x7f", "__SHRT_MAX__=0x7fff", "__INT_MAX__=0x7fffffff", "__LONG_MAX__=0x7fffffffffffffffL", "__LONG_LONG_MAX__=0x7fffffffffffffffLL", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection MemberNotInitialised: CWorkspaceIndex makes mcTree as it parses the unit and sets mbTree, which whatever reads it asks for first.
void CParsedUnit::Init(CCPP65UnitWorkspace* pcWorkspace)
{
	mpcUnit = NULL;
	mpcWorkspace = pcWorkspace;
	mcTokeniser.Init(pcWorkspace ? pcWorkspace->GetCPPTokensMallocator() : NULL);
	mbTree = false;
	mpcHeaderIndex = NULL;
	mbAddsHeaders = false;
	mbReadsHeaders = false;
	maszWholeHeaders.Init();
	mbContents = false;
	mcOptions = *GetDefaultCPPCompileOptions();
	mpcTarget = GetCPPHostTarget();
	masHeaderTexts.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// The parsed unit checked by pcPass (Init'd), with the options its
// project compiles it with, for its target or pcTarget (NULL for its
// own); bKeep keeps what the check made, for a refactoring to
// look at.  Whether it checked (before, four writers each did this
// themselves): not if it has no tree, its file never having been parsed.
//
//////////////////////////////////////////////////////////////////////////
bool CParsedUnit::Check(CCPPSemanticPass* pcPass, bool bKeep, CCPPTarget* pcTarget)
{
	if (!mbTree)
	{
		return false;
	}
	pcPass->SetOptions(&mcOptions);
	return pcPass->Check(&mcTree, pcTarget ? pcTarget : mpcTarget, bKeep);
}


//////////////////////////////////////////////////////////////////////////
//
// The problems a build of szFileName (the unit or a file it includes, a
// full path) would give, from the unit as parsed: its preprocessor's
// messages (szMessages, "file (line, column): message" a line, as
// ParseUnit gives them), the parser's errors, and a check's errors, and
// with bWarnings its warnings, in that order, only those in the file
// (the IDE's Problems pane's, and a page's examples').  Without a tree
// there are only the messages.
//
//////////////////////////////////////////////////////////////////////////
void CParsedUnit::FindProblems(const char* szMessages, const char* szFileName, bool bWarnings, CArrayUnitProblems* pasDest)
{
	CCPPSemanticPass	cPass;

	AddMessageProblems(szMessages, szFileName, pasDest);
	if (!mbTree)
	{
		return;
	}
	AddErrorProblems(mcTree.GetErrors(), szFileName, false, pasDest);
	cPass.Init();
	Check(&cPass, false);
	AddErrorProblems(cPass.GetErrors(), szFileName, false, pasDest);
	if (bWarnings)
	{
		AddErrorProblems(cPass.GetWarnings(), szFileName, true, pasDest);
	}
	cPass.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szMessages' lines ("<file> (<line>, <column>): <message>") that are in
// szFileName.  One that starts as a warning does ("Warning: ", "#warning"
// ...) is a warning.
//
//////////////////////////////////////////////////////////////////////////
void CParsedUnit::AddMessageProblems(const char* szMessages, const char* szFileName, CArrayUnitProblems* pasDest)
{
	CArrayChars		aszLines;
	CChars			szFile;
	SUnitProblem*	psProblem;
	const char*		szLine;
	const char*		szClose;
	const char*		szOpen;
	const char*		szMessage;
	size			i;

	aszLines.Init();
	aszLines.Split(szMessages, '\n');
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		szLine = aszLines.GetText(i);
		szClose = strstr(szLine, "): ");
		if (szClose == NULL)
		{
			continue;
		}
		for (szOpen = szClose; (szOpen > szLine) && (*szOpen != '('); szOpen--)
		{
		}
		if ((szOpen <= szLine) || (szOpen[-1] != ' '))
		{
			continue;
		}
		szFile.Init();
		szFile.AppendSubString(szLine, szOpen - 1);
		if (IsSameWorkspaceFile(szFile.Text(), szFileName))
		{
			szMessage = szClose + 3;
			psProblem = pasDest->Add();
			psProblem->iLine = atoi(szOpen + 1) - 1;
			szOpen = strchr(szOpen, ',');
			psProblem->iColumn = ((szOpen != NULL) && (szOpen < szClose)) ? atoi(szOpen + 1) - 1 : 0;
			if (psProblem->iLine < 0)
			{
				psProblem->iLine = 0;
			}
			if (psProblem->iColumn < 0)
			{
				psProblem->iColumn = 0;
			}
			psProblem->bWarning = (strncmp(szMessage, "Warning: ", 9) == 0) || (strncmp(szMessage, "warning: ", 9) == 0) || (strncmp(szMessage, "#warning", 8) == 0);
			psProblem->szMessage.Init(szMessage);
		}
		szFile.Kill();
	}
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pcErrors' errors in szFileName (each names its file by its full path:
// the index's are made so, CProject::SetFullPathErrors), as warnings if
// bWarning, without the compiler's "Warning: ".  One with no place is at
// the file's start.
//
//////////////////////////////////////////////////////////////////////////
void CParsedUnit::AddErrorProblems(CCPPErrors* pcErrors, const char* szFileName, bool bWarning, CArrayUnitProblems* pasDest)
{
	SUnitProblem*	psProblem;
	size			i;
	const char*		szText;
	const char*		szMessage;
	char*			szFile;

	for (i = 0; i < pcErrors->NumErrors(); i++)
	{
		szFile = pcErrors->GetFile(i);
		if ((szFile == NULL) || !IsSameWorkspaceFile(szFile, szFileName))
		{
			continue;
		}
		szText = pcErrors->Get(i);
		szMessage = strstr(szText, "): ");
		if (szMessage)
		{
			szMessage += 3;
		}
		else
		{
			szMessage = strstr(szText, ": ");
			szMessage = szMessage ? szMessage + 2 : szText;
		}
		if (bWarning && (strncmp(szMessage, "Warning: ", 9) == 0))
		{
			szMessage += 9;  //It is a warning.
		}
		psProblem = pasDest->Add();
		psProblem->iLine = (pcErrors->GetLine(i) >= 0) ? pcErrors->GetLine(i) : 0;
		psProblem->iColumn = (pcErrors->GetColumn(i) >= 0) ? pcErrors->GetColumn(i) : 0;
		psProblem->bWarning = bWarning;
		psProblem->szMessage.Init(szMessage);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The unit's preprocessed tokens and its contents are freed too (a unit
// keeps its tokens otherwise); it can be processed again.
//
//////////////////////////////////////////////////////////////////////////
void CParsedUnit::Kill(void)
{
	if (mbTree)
	{
		mcParser.Kill();
		mcTree.Kill();
		mbTree = false;
	}
	mcTokeniser.Kill();
	if (mpcUnit)
	{
		mpcUnit->GetTokens()->Clear();
		if (mbContents)
		{
			mpcUnit->ClearContents();
			mbContents = false;
		}
		mpcUnit->Unload();
		mpcUnit = NULL;
	}
	//After the tokens, which point into them.
	KillHeaderTexts();
	masHeaderTexts.Kill();
	maszWholeHeaders.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The headers given texts of their own for a parse: each is a file of
// the unit's alone, freed with it.
//
//////////////////////////////////////////////////////////////////////////
void CParsedUnit::KillHeaderTexts(void)
{
	size	i;

	for (i = 0; i < masHeaderTexts.NumElements(); i++)
	{
		masHeaderTexts.Get(i)->pcOverride->Kill();
		free(masHeaderTexts.Get(i)->pcOverride);
	}
	masHeaderTexts.ReInit();
}


void CParsedUnit::AddHeaderText(CHeaderFile* pcHeader, const char* szText)
{
	SHeaderOverride*	psOverride;
	size				i;

	//The first text given for a header is the one it has.
	for (i = 0; i < masHeaderTexts.NumElements(); i++)
	{
		if (masHeaderTexts.Get(i)->pcOverridden == pcHeader)
		{
			return;
		}
	}
	psOverride = masHeaderTexts.Add();
	psOverride->pcOverridden = pcHeader;
	psOverride->pcOverride = NewMalloc<CHeaderFile>();
	psOverride->pcOverride->Init(pcHeader->FullName(), pcHeader->IsSystemFile());
	psOverride->pcOverride->SetContents(szText);
}


//////////////////////////////////////////////////////////////////////////
//
// The header szFileName (a full path) is parsed whole by the unit, which is
// parsed for it: none of its declarations is left unparsed, whatever the
// project has records of.  Called before the unit is parsed (ParseUnit).
//
//////////////////////////////////////////////////////////////////////////
void CParsedUnit::AddWholeHeader(const char* szFileName)
{
	maszWholeHeaders.Add(szFileName);
}


static const char* gaszIndexedSourceExtensions[] = {".cpp", ".cc", ".cxx", ".c", NULL};
static const char* gaszIndexedHeaderExtensions[] = {".h", ".hpp", ".hxx", ".hh", NULL};


//////////////////////////////////////////////////////////////////////////
//
// Whether a file's name ends with one of aszExtensions, which ends with a
// NULL, whatever its case.
//
//////////////////////////////////////////////////////////////////////////
static bool HasExtensionOf(const char* szFileName, const char* const* aszExtensions)
{
	CChars	szName;
	size	i;

	szName.Fake(szFileName);
	for (i = 0; aszExtensions[i] != NULL; i++)
	{
		if (szName.EndsWithIgnoreCase(aszExtensions[i]))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file is C or C++ to be indexed, by its extension whatever its
// case: a project's .asm files are compiled too, its headers come in
// through the units that include them (or as units of their own when
// none does: IsIndexedHeaderFile).
//
//////////////////////////////////////////////////////////////////////////
bool IsIndexedSourceFile(const char* szFileName)
{
	return HasExtensionOf(szFileName, gaszIndexedSourceExtensions);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file is a header to be indexed as a unit of its own when no
// unit includes it, by its extension whatever its case.
//
//////////////////////////////////////////////////////////////////////////
bool IsIndexedHeaderFile(const char* szFileName)
{
	return HasExtensionOf(szFileName, gaszIndexedHeaderExtensions);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two file names are one file: their separators and case aside,
// as the IDE names files on Windows and Linux (the Problems list and the
// page examples each had this once).
//
//////////////////////////////////////////////////////////////////////////
bool IsSameWorkspaceFile(const char* szFileName, const char* szOther)
{
	size	i;
	char	c1;
	char	c2;

	for (i = 0; ; i++)
	{
		c1 = szFileName[i];
		c2 = szOther[i];
		c1 = (c1 == '\\') ? '/' : (((c1 >= 'A') && (c1 <= 'Z')) ? (char)(c1 - 'A' + 'a') : c1);
		c2 = (c2 == '\\') ? '/' : (((c2 >= 'A') && (c2 <= 'Z')) ? (char)(c2 - 'A' + 'a') : c2);
		if (c1 != c2)
		{
			return false;
		}
		if (c1 == '\0')
		{
			return true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szFileName ends with szEnd (a separator and a name, say), as
// IsSameWorkspaceFile compares them.
//
//////////////////////////////////////////////////////////////////////////
bool EndsWithWorkspaceFile(const char* szFileName, const char* szEnd)
{
	size	uiLength;
	size	uiEnd;

	uiLength = strlen(szFileName);
	uiEnd = strlen(szEnd);
	if (uiLength < uiEnd)
	{
		return false;
	}
	return IsSameWorkspaceFile(&szFileName[uiLength - uiEnd], szEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// A worker thread indexing one file: the first ready.
//
//////////////////////////////////////////////////////////////////////////
static void WorkspaceIndexJob(void* pvData)
{
	CWorkspaceIndex*	pcIndex;

	pcIndex = (CWorkspaceIndex*)pvData;
	pcIndex->IndexUnit(pcIndex->TakeJob());
}


//////////////////////////////////////////////////////////////////////////
//
// Until a configuration is chosen each solution's first is used, as
// Visual Studio does with a solution it hasn't opened before.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::Init(CBuildWorkspace* pcWorkspace)
{
	mpcWorkspace = pcWorkspace;
	mszConfiguration.Init();
	mszHostConfiguration.Init();
	maszSystemDirectories.Init();
	maszGCCDirectories.Init();
	mbGCCDirectoriesFound = false;
	mbSystemDirectoriesMissing = false;
	mszLibc65.Init();
	mpcUnitChecks = NULL;

	mapcProjects.Init();
	mcHeaderCache.Init();
	mcProjectsMutex.Init();

	mcIndex.Init();
	mcIndexMutex.Init();
	mbJobs = false;
	miThreads = WORKSPACE_INDEX_THREADS;
	miIndexingDelay = 0;
	mapsJobs.Init();
	mbHeadersQueued = false;
	mapcUnitWorkspaces.Init();
	mcUnitWorkspacesMutex.Init();
	muiIndexings = 0;
	mcIncluders.Init();
	muiMerged = 0;
	muiGathered = 0;
	muiIndexChanges = 0;
	maszUnparsed.Init();
	mcUnparsedMutex.Init();

	mcCountsMutex.Init();
	muiIndexed = 0;
	muiToIndex = 0;
	mbCancelled = false;
	maiProjectJobs.Init();
	mbForgetFinishedProjects = false;
	maszProblems.Init();
	mcProblems.Init();
	muiProblemUnits = 0;
	miIndexStart = 0;
	miIndexEnd = -1;
	mbPagesIndexed = true;

	mapsPages.Init();
	mcSiteTable.Init(NULL);
	maszSiteFiles.Init();
	mszSiteRoot.Init();
	mbSiteSymbols = false;
	mszDocsSite.Init();
	mcDocsSite.Init();

	mcProjectFiles.Init();
	mbProjectFiles = false;
	mbTimes = false;
	mcTimes.Init();
	muiFirstReady = 0;
	mbLazyHeaders = false;
	mapcHeaderIndices.Init();
	maiHeadersRecorded.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for the indexing to finish first.  A subclass stops its own users
// of the projects first (KillJobs).
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::Kill(void)
{
	StopJobs();
	KillJobRecords();
	KillUnitWorkspaces();
	mapcUnitWorkspaces.Kill();
	mcUnitWorkspacesMutex.Kill();
	mcTimes.Kill();
	KillHeaderIndices();
	maiHeadersRecorded.Kill();
	mapcHeaderIndices.Kill();
	mcProjectFiles.Kill();
	KillPages();
	mapsPages.Kill();
	mcDocsSite.Kill();
	mszDocsSite.Kill();
	mszSiteRoot.Kill();
	maszSiteFiles.Kill();
	mcSiteTable.Kill();
	mcUnparsedMutex.Kill();
	maszUnparsed.Kill();
	mcProblems.Kill();
	maszProblems.Kill();
	maiProjectJobs.Kill();
	mcCountsMutex.Kill();
	mcIncluders.Kill();
	mcIndexMutex.Kill();
	mcIndex.Kill();

	KillProjects();
	mcProjectsMutex.Kill();
	mcHeaderCache.Kill();
	mapcProjects.Kill();

	mszLibc65.Kill();
	maszGCCDirectories.Kill();
	maszSystemDirectories.Kill();
	mszHostConfiguration.Kill();
	mszConfiguration.Kill();
	mpcWorkspace = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::KillProjects(void)
{
	size		i;
	CProject*	pcProject;

	for (i = 0; i < mapcProjects.NumElements(); i++)
	{
		pcProject = mapcProjects.GetPtr(i);
		SafeKill(pcProject);
	}
	mapcProjects.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Other threads that use the projects (the HCP65 IDE's edits thread) are
// waited for, and with bForget what they made is forgotten: it is of the
// projects and the index as they were.  Nothing else uses them here.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::WaitForProjectUsers(bool bForget)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The jobs, and the projects' other users (WaitForProjectUsers), stopped.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::KillJobs(void)
{
	WaitForProjectUsers(true);
	StopJobs();
}


//////////////////////////////////////////////////////////////////////////
//
// The jobs that haven't started find they are cancelled, so only those
// being parsed are waited for.  What they gathered is freed; which unit and
// project each was of is kept, as long as the index they made, for
// mcIncluders names them (KillJobRecords).
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::StopJobs(void)
{
	size				i;
	SWorkspaceIndexJob*	psJob;

	if (mbJobs)
	{
		mcCountsMutex.Lock();
		mbCancelled = true;
		mcCountsMutex.Unlock();
		mcJobs.Wait();
		mcJobs.Kill();
		mbJobs = false;
		KillUnitWorkspaces();
	}
	mcCountsMutex.Lock();
	mbCancelled = false;
	muiToIndex = 0;
	mcCountsMutex.Unlock();
	for (i = 0; i < mapsJobs.NumElements(); i++)
	{
		psJob = mapsJobs.GetPtr(i);
		if (psJob->pcGathered)
		{
			psJob->pcGathered->Kill();
			SafeFree(psJob->pcGathered);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The stopped jobs freed, and with them which job gave the index each file
// (mcIncluders), which names them by their places in mapsJobs, and what the
// projects' first units recorded of their headers: the next index reads
// none of it.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::KillJobRecords(void)
{
	size				i;
	SWorkspaceIndexJob*	psJob;

	for (i = 0; i < mapsJobs.NumElements(); i++)
	{
		psJob = mapsJobs.GetPtr(i);
		psJob->szFileName.Kill();
		free(psJob);
	}
	mapsJobs.ReInit();
	mcIncluders.ReInit();
	muiMerged = 0;
	muiGathered = 0;
	muiFirstReady = 0;
	KillHeaderIndices();
}


//////////////////////////////////////////////////////////////////////////
//
// The compiler's own headers on this machine (FindSystemHeaderDirectories),
// those that exist; those that don't are logged, as without them almost
// nothing can be parsed (see IsMissingSystemDirectories).  A project has
// them after its own include directories, unless its solution is being
// read with an HCP65 configuration (see SetLibc65Directory) or a GCC one,
// which has Linux's (FindGCCDirectories: they are looked for again, as
// WSL may have been mended since).
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::AddDefaultSystemDirectories(void)
{
	mcProjectsMutex.Lock();
	if (!FindSystemHeaderDirectories(&maszSystemDirectories))
	{
		mbSystemDirectoriesMissing = true;
	}
	maszGCCDirectories.ReInit();
	mbGCCDirectoriesFound = false;
	mcProjectsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// A GCC configuration's system headers, Linux's (FindGCCHeaderDirectories),
// looked for the first time a project is read with one, as on Windows that
// can take seconds (a WSL distribution's are read through \\wsl$) and an
// MSVC or HCP65 configuration doesn't need them.  With mcProjectsMutex.
//
//////////////////////////////////////////////////////////////////////////
CArrayChars* CWorkspaceIndex::FindGCCDirectories(void)
{
	if (!mbGCCDirectoriesFound)
	{
		FindGCCHeaderDirectories(&maszGCCDirectories);
		mbGCCDirectoriesFound = true;
	}
	return &maszGCCDirectories;
}


//////////////////////////////////////////////////////////////////////////
//
// A GCC configuration's project was read and none of Linux's headers were
// found for it: its <...> includes aren't found, and the index says so
// once (IndexJob) in place of each of them.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::IsMissingGCCDirectories(void)
{
	bool	bMissing;

	mcProjectsMutex.Lock();
	bMissing = mbGCCDirectoriesFound && (maszGCCDirectories.NumElements() == 0);
	mcProjectsMutex.Unlock();
	return bMissing;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the HCP65 compiler's own headers are: Libc65 (<stdint.h>).  A
// project whose solution is read with an HCP65 configuration (a W65C816's
// or a 65C64's) is indexed as hcp65build compiles it: these are its
// system headers, not this machine's, and it has the target's defines,
// not MSVC's (AddTargetDefines).  So the code in #ifdef __W65C816__ is
// what is indexed, the #ifdef _WIN32 beside it isn't, and a header the
// 65 hasn't isn't found on the host.  Said before anything is indexed.
//
// It is what a solution that builds no Libc65 is read with: one whose
// configuration's rows build the project called Libc65 has that project's
// directory, as its build has (FindLibc65).
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::SetLibc65Directory(const char* szDirectory)
{
	CFileUtil	cFileUtil;

	mcProjectsMutex.Lock();
	mszLibc65.Set(szDirectory);
	if (!mszLibc65.Empty())
	{
		cFileUtil.FullPath(&mszLibc65);
	}
	mcProjectsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The file (or szContents as it, if they aren't NULL) preprocessed with
// its project's include directories and defines, and parsed into pcDest,
// with the compile options its build configuration has (CBuildConfiguration
// ::SetCompileOptions), its project's own in place of them where it has
// any (SetOwnOptions), and its target (an int is 16 bits to the W65C816)
// for checking it.  With szHeaderFile, the header of that name is
// preprocessed from szHeaderText wherever the unit includes it, in this
// parse alone (pcDest keeps the text): an editor's text of a header, which
// the index and other parses don't see.  paszHeaderFiles and
// paszHeaderTexts give more headers their own texts the same way, one of
// each for each: a change to several headers tried in one parse (Optimise
// #includes gives the files that lose a name their own #include).  One
// that isn't a header of the project is passed over.  False if the
// project isn't loaded.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::ParseUnit(size uiProject, const char* szFileName, const char* szContents, CParsedUnit* pcDest, CChars* pszErrors, const char* szHeaderFile, const char* szHeaderText, CArrayChars* paszHeaderFiles, CArrayChars* paszHeaderTexts)
{
	CProject*				pcProject;
	CBuildConfiguration*	pcConfiguration;
	CHeaderFile*			pcHeader;
	size					i;
	int64					iStart;

	pcDest->mpcUnit = AddUnit(uiProject, szFileName);
	if (pcDest->mpcUnit == NULL)
	{
		return false;
	}
	if (szContents)
	{
		pcDest->mpcUnit->SetContents(szContents);
		pcDest->mbContents = true;
	}

	mcProjectsMutex.Lock();
	pcProject = GetProject(uiProject);
	pcConfiguration = FindBuildConfiguration(mpcWorkspace->GetProject(uiProject)->uiSolution);
	if (pcConfiguration != NULL)
	{
		pcConfiguration->SetCompileOptions(&pcDest->mcOptions);
		pcDest->mpcTarget = pcConfiguration->GetTarget();
		if (pcConfiguration->IsHCP65())
		{
			SetOwnOptions(uiProject, &pcDest->mcOptions);
		}
	}
	pcDest->KillHeaderTexts();
	pcHeader = (szHeaderFile && szHeaderText) ? pcProject->GetIncludeFile((char*)szHeaderFile) : NULL;
	if (pcHeader)
	{
		pcDest->AddHeaderText(pcHeader, szHeaderText);
		pcDest->AddWholeHeader(szHeaderFile);
	}
	for (i = 0; paszHeaderFiles && paszHeaderTexts && (i < paszHeaderFiles->NumElements()); i++)
	{
		pcHeader = pcProject->GetIncludeFile(paszHeaderFiles->GetText(i));
		if (pcHeader)
		{
			pcDest->AddHeaderText(pcHeader, paszHeaderTexts->GetText(i));
			pcDest->AddWholeHeader(paszHeaderFiles->GetText(i));
		}
	}
	for (i = 0; i < pcDest->maszWholeHeaders.NumElements(); i++)
	{
		//As the project spells it, which is what the parser compares.
		pcHeader = pcProject->GetIncludeFile(pcDest->maszWholeHeaders.GetText(i));
		if (pcHeader)
		{
			pcDest->maszWholeHeaders.Get(i)->Set(pcHeader->FullName());
		}
	}
	mcProjectsMutex.Unlock();
	iStart = StartTime();
	pcProject->ProcessUnit(pcDest->mpcUnit, mszConfiguration.Text(), pszErrors, NULL, &pcDest->masHeaderTexts);
	AddTime(IP_Preprocess, iStart);

	iStart = StartTime();
	pcDest->mcTokeniser.Tokenise(pcDest->mpcUnit->GetTokens());
	AddTime(IP_Tokenise, iStart);
	pcDest->mcTree.Init(&pcDest->mcTokeniser, pcDest->mpcWorkspace ? pcDest->mpcWorkspace->GetSyntaxTreeMallocators() : NULL);
	iStart = StartTime();
	pcDest->mcParser.Init(&pcDest->mcTokeniser, &pcDest->mcTree);
	pcDest->mbTree = true;
	if (pcDest->mpcHeaderIndex)
	{
		pcDest->mcParser.SetHeaderIndex(pcDest->mpcHeaderIndex, pcDest->mbReadsHeaders, pcDest->mbAddsHeaders);
		pcDest->mcParser.SetWholeHeaders(&pcDest->maszWholeHeaders);
	}
	pcDest->mcParser.Parse();
	if (pcDest->mpcHeaderIndex && pcDest->mbAddsHeaders)
	{
		SetHeadersRecorded(uiProject);
	}
	AddTime(IP_Parse, iStart);
	NoteParse(szFileName, pcDest->mcTree.NumErrors() > 0);
	UnitParsed(szFileName, pcDest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the unit's last parse had errors, for GetUnparsedUnits.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::NoteParse(const char* szFileName, bool bErrors)
{
	size	i;

	mcUnparsedMutex.Lock();
	for (i = 0; i < maszUnparsed.NumElements(); i++)
	{
		if (StringCompare(maszUnparsed.GetText(i), szFileName) == 0)
		{
			break;
		}
	}
	if (bErrors && (i == maszUnparsed.NumElements()))
	{
		maszUnparsed.Add(szFileName);
	}
	else if (!bErrors && (i < maszUnparsed.NumElements()))
	{
		maszUnparsed.Remove(i);
	}
	mcUnparsedMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The first indexed unit whose names were in szFileName, NULL if none
// has been indexed yet.  A unit is its own includer.
//
//////////////////////////////////////////////////////////////////////////
SWorkspaceIndexJob* CWorkspaceIndex::FindIncluder(const char* szFileName)
{
	SWorkspaceIndexJob*	psJob;

	mcIndexMutex.LockShared();
	psJob = FindIncluderHeld(szFileName);
	mcIndexMutex.UnlockShared();
	return psJob;
}


//////////////////////////////////////////////////////////////////////////
//
// FindIncluder, called with the index's mutex held (the Analyse command's
// checks run with it held: the mutex isn't re-entrant, so FindIncluder
// there waited on its own thread for ever).
//
//////////////////////////////////////////////////////////////////////////
SWorkspaceIndexJob* CWorkspaceIndex::FindIncluderHeld(const char* szFileName)
{
	int32*	piJob;

	piJob = mcIncluders.Get(szFileName);
	return ((piJob != NULL) && (*piJob >= 0)) ? mapsJobs.GetPtr((size)*piJob) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The unit szUnit is no longer the workspace's: the files it gave the
// index have no includer (FindIncluder), until the workspace is indexed
// again.  Called with the index's mutex held.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::ForgetIncluder(const char* szUnit)
{
	SWorkspaceIndexJob*	psJob;
	int32*				piJob;
	size				i;

	for (i = 0; i < mcIncluders.NumElements(); i++)
	{
		piJob = mcIncluders.GetValue(i);
		psJob = (*piJob >= 0) ? mapsJobs.GetPtr((size)*piJob) : NULL;
		if ((psJob != NULL) && (StringInsensitiveCompare(psJob->szFileName.Text(), szUnit) == 0))
		{
			*piJob = -1;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The translation unit for szFileName in its project's library for the
// file's directory, which is made with the project's configuration the
// first time.  NULL if the project isn't loaded.
//
//////////////////////////////////////////////////////////////////////////
CTranslationUnit* CWorkspaceIndex::AddUnit(size uiProject, const char* szFileName)
{
	CVcxSolutionProject*	pcSolutionProject;
	CVcxProject*			pcVcxProject;
	CVcxConfiguration*		pcConfiguration;
	CProject*				pcProject;
	CLibrary*				pcLibrary;
	CConfig*				pcConfig;
	CTranslationUnit*		pcUnit;
	CArrayChars				aszDefines;
	CFileUtil				cFileUtil;
	CChars					szName;
	CChars					szDirectory;
	size					i;

	pcSolutionProject = mpcWorkspace->GetSolutionProject(uiProject);
	if (pcSolutionProject == NULL)
	{
		return NULL;
	}
	pcVcxProject = pcSolutionProject->GetProject();
	if (pcVcxProject == NULL)
	{
		return NULL;
	}

	szName.Init();
	szDirectory.Init();
	cFileUtil.SplitPath(szFileName, &szName, &szDirectory);

	mcProjectsMutex.Lock();
	pcProject = GetProject(uiProject);
	pcLibrary = pcProject->GetLibrary(szDirectory.Text());
	if (pcLibrary == NULL)
	{
		//Quoted includes look in the file's own directory first, and in the folders in it for one named with its folder
		//("Sub/Header.h").
		pcLibrary = pcProject->AddLibrary(szDirectory.Text(), szDirectory.Text(), true);
		pcConfig = pcLibrary->AddConfiguration(mszConfiguration.Text());
		pcConfig->mbHostDefines = false;
		pcConfiguration = GetProjectConfiguration(uiProject);
		AddTargetDefines(uiProject, pcConfiguration, pcConfig);
		aszDefines.Init();
		if (pcConfiguration != NULL)
		{
			pcVcxProject->GetPreprocessorDefinitions(pcConfiguration, mpcWorkspace->GetProjectSolution(uiProject)->GetDirectory(), &aszDefines);
		}
		for (i = 0; i < aszDefines.NumElements(); i++)
		{
			pcConfig->AddDefine(aszDefines.GetText(i));
		}
		aszDefines.Kill();
	}
	pcUnit = pcLibrary->AddTranslationUnit(szName.Text());
	mcProjectsMutex.Unlock();

	szDirectory.Kill();
	szName.Kill();
	return pcUnit;
}


//////////////////////////////////////////////////////////////////////////
//
// The CppCompilerLib project for the workspace's project uiProject, made
// the first time: the project's include directories, then the
// compiler's: Libc65 for a project read with an HCP65 configuration,
// Linux's for one read with a GCC configuration, else this machine's
// stand-ins for MSVC's.  Call it with the projects' mutex held.
//
//////////////////////////////////////////////////////////////////////////
CProject* CWorkspaceIndex::GetProject(size uiProject)
{
	CProject*				pcProject;
	CVcxSolutionProject*	pcSolutionProject;
	CVcxConfiguration*		pcConfiguration;
	CArrayChars				aszDirectories;
	CFileUtil				cFileUtil;
	size					i;
	bool					bHCP65;

	while (mapcProjects.NumElements() <= uiProject)
	{
		mapcProjects.Add(NULL);
	}
	pcProject = mapcProjects.GetPtr(uiProject);
	if (pcProject)
	{
		return pcProject;
	}

	pcProject = NewMalloc<CProject>();
	pcProject->Init();
	pcProject->SetHeaderCache(&mcHeaderCache);

	//A header that can't be found (as the compiler's own often can't) costs only what it would have added.
	pcProject->SetSkipFailedDirectives(true);
	pcProject->SetFullPathErrors(true);  //The IDE's Indexing tab opens the header a problem is in, of those with its name.
	pcSolutionProject = mpcWorkspace->GetSolutionProject(uiProject);
	pcConfiguration = GetProjectConfiguration(uiProject);
	aszDirectories.Init();
	if (pcConfiguration != NULL)
	{
		pcSolutionProject->GetProject()->GetIncludeDirectories(pcConfiguration, mpcWorkspace->GetProjectSolution(uiProject)->GetDirectory(), &aszDirectories);
	}
	for (i = 0; i < aszDirectories.NumElements(); i++)
	{
		if (cFileUtil.IsDirectory(aszDirectories.GetText(i)))
		{
			pcProject->AddIncludeDirectory(aszDirectories.GetText(i), true, false);
		}
	}
	aszDirectories.Kill();
	aszDirectories.Init();
	bHCP65 = FindSystemDirectories(uiProject, &aszDirectories);
	for (i = 0; i < aszDirectories.NumElements(); i++)
	{
		//Of an HCP65 configuration's only Libc65 itself is the compiler's own.
		pcProject->AddIncludeDirectory(aszDirectories.GetText(i), !bHCP65, !bHCP65 || (i == 0));
	}
	aszDirectories.Kill();
	mapcProjects.SetPtr(uiProject, pcProject);
	return pcProject;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the compiler's own headers are for a project, as its solution is
// read: Libc65 for an HCP65 configuration (true), Linux's for a GCC one,
// else this machine's stand-ins for MSVC's.  What indexes the project and
// what finds the file an #include names both have them from here.  Call it
// with the projects' mutex held.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::FindSystemDirectories(size uiProject, CArrayChars* paszDest)
{
	CBuildConfiguration*	pcBuild;
	CArrayChars*			paszSystem;
	size					i;

	pcBuild = (uiProject < mpcWorkspace->NumProjects()) ? FindProjectBuildConfiguration(uiProject) : NULL;
	if ((pcBuild != NULL) && pcBuild->IsHCP65())
	{
		if (!FindLibc65(uiProject, pcBuild, paszDest) && !mszLibc65.Empty())
		{
			paszDest->Add(mszLibc65.Text());
		}
		return true;
	}
	paszSystem = ((pcBuild != NULL) && pcBuild->IsGCC()) ? FindGCCDirectories() : &maszSystemDirectories;
	for (i = 0; i < paszSystem->NumElements(); i++)
	{
		paszDest->Add(paszSystem->GetText(i));
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The system headers of a project read with an HCP65 configuration, as its
// build finds them (CHCP65Build::FindLibc65): the directory of the project
// called Libc65 that the solution's configuration builds, and that
// project's own include directories, which the build gives every unit too.
// False if the configuration's rows build none: the directory the index
// was handed is used then.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::FindLibc65(size uiProject, CBuildConfiguration* pcBuild, CArrayChars* paszDest)
{
	CVcxSolution*						pcSolution;
	CVcxSolutionProject*				pcSolutionProject;
	CVcxSolutionProjectConfiguration*	pcRow;
	CVcxConfiguration*					pcConfiguration;
	CArrayChars							aszDirectories;
	CFileUtil							cFileUtil;
	size								i;
	size								j;

	pcSolution = mpcWorkspace->GetProjectSolution(uiProject);
	for (i = 0; (pcSolution != NULL) && (i < pcSolution->NumProjects()); i++)
	{
		pcSolutionProject = pcSolution->GetProject(i);
		if (!pcSolutionProject->IsVcxProject() || !pcSolutionProject->IsLoaded() || (StringCompare(pcSolutionProject->GetProject()->GetName(), HCP65_BUILD_LIBC65) != 0))
		{
			continue;
		}
		pcRow = pcSolutionProject->FindConfiguration(pcBuild->GetSolutionConfiguration());
		if ((pcRow == NULL) || !pcRow->IsBuild())
		{
			continue;
		}
		paszDest->Add(pcSolutionProject->GetProject()->GetDirectory());
		pcConfiguration = pcBuild->FindProjectConfiguration(pcSolutionProject->GetProject(), pcRow->GetProjectConfiguration());
		aszDirectories.Init();
		if (pcConfiguration != NULL)
		{
			pcSolutionProject->GetProject()->GetIncludeDirectories(pcConfiguration, pcSolution->GetDirectory(), &aszDirectories);
		}
		for (j = 0; j < aszDirectories.NumElements(); j++)
		{
			if (cFileUtil.IsDirectory(aszDirectories.GetText(j)) && (StringCompare(aszDirectories.GetText(j), pcSolutionProject->GetProject()->GetDirectory()) != 0))
			{
				paszDest->Add(aszDirectories.GetText(j));
			}
		}
		aszDirectories.Kill();
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A project's own compile options in place of its build configuration's,
// as its build compiles it (CHCP65Build::SetOwnOptions): the options a
// project may have that differ from the program's, which are the startup
// project's.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::SetOwnOptions(size uiProject, CCPPCompileOptions* pcOptions)
{
	CVcxConfiguration*	pcConfiguration;
	CArrayChars			aszOptions;
	bool				bUnoptimised;
	size				i;

	pcConfiguration = GetProjectConfiguration(uiProject);
	if (pcConfiguration == NULL)
	{
		return;
	}
	aszOptions.Init();
	CBuildConfiguration::ReadOwnOptions(pcConfiguration, &aszOptions);
	bUnoptimised = false;
	for (i = 0; i < aszOptions.NumElements(); i++)
	{
		CBuildConfiguration::SetOwnOption(aszOptions.GetText(i), pcOptions, &bUnoptimised);
	}
	aszOptions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every .cpp and .c of every loaded project is indexed on worker threads,
// then (on the thread that indexed the last) the references in the
// projects' pages (IndexPages).  The index can be asked while it is being
// built; it is what has been added so far.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::StartIndexing(void)
{
	size				i;
	size				j;
	CVcxProject*		pcProject;
	CVcxItem*			pcItem;
	SWorkspaceIndexJob*	psJob;
	CChars				szMkdocsFile;
	size				uiJobs;

	KillJobs();
	mcIndexMutex.Lock();
	mcIndex.Kill();
	mcIndex.Init();
	KillJobRecords();
	muiIndexChanges++;
	mcIndexMutex.Unlock();
	mcUnparsedMutex.Lock();
	maszUnparsed.ReInit();
	mcUnparsedMutex.Unlock();
	muiIndexings++;
	mcTimes.Clear();
	mcCountsMutex.Lock();
	maszProblems.Kill();
	maszProblems.Init();
	mcProblems.ReInit();
	muiProblemUnits = 0;
	miIndexStart = GetDebugTickCount();
	miIndexEnd = -1;
	muiIndexed = 0;
	muiToIndex = 0;
	mbPagesIndexed = false;
	maiProjectJobs.ReInit();
	maiProjectJobs.AddNum(mpcWorkspace->NumProjects());
	maiProjectJobs.SetArrayValues(0);
	mcCountsMutex.Unlock();
	szMkdocsFile.Init();
	if (FindDocsSite(&szMkdocsFile))
	{
		SetDocsSite(szMkdocsFile.Text());
	}
	szMkdocsFile.Kill();
	AddPages();

	for (i = 0; i < mpcWorkspace->NumProjects(); i++)
	{
		pcProject = mpcWorkspace->GetSolutionProject(i)->GetProject();
		if (pcProject == NULL)
		{
			continue;
		}
		for (j = 0; j < pcProject->NumItems(); j++)
		{
			pcItem = pcProject->GetItem(j);
			if (pcItem->GetType() != VIT_ClCompile)
			{
				continue;
			}
			psJob = NewMalloc<SWorkspaceIndexJob>();
			psJob->szFileName.Init();
			pcProject->GetFullPath(pcItem, &psJob->szFileName);

			//Only C and C++ are indexed: an HCP65 project compiles its .asm files too.
			if (!IsIndexedSourceFile(psJob->szFileName.Text()))
			{
				psJob->szFileName.Kill();
				SafeFree(psJob);
				continue;
			}
			psJob->pcIndex = this;
			psJob->uiIndex = mapsJobs.NumElements();
			psJob->uiProject = i;
			psJob->bHeader = false;
			psJob->uiUnit = ((mapsJobs.NumElements() == 0) || (mapsJobs.GetPtr(mapsJobs.NumElements() - 1)->uiProject != i)) ? 0 : (mapsJobs.GetPtr(mapsJobs.NumElements() - 1)->uiUnit + 1);
			psJob->bRecords = mbLazyHeaders && (psJob->uiUnit < WORKSPACE_INDEX_RECORDING_UNITS);
			psJob->bReady = false;
			psJob->pcGathered = NULL;
			mapsJobs.Add(psJob);
			CountProjectJob(i);
		}
	}

	//With no unit nothing includes the projects' headers: they are the units.  Otherwise the last unit indexed adds the
	//headers none included (AddUnincludedHeaders).
	mbHeadersQueued = false;
	if (mapsJobs.NumElements() == 0)
	{
		AddHeaderJobs();
		mbHeadersQueued = true;
	}

	//With no C++ to index only the pages are.
	if (mapsJobs.NumElements() == 0)
	{
		IndexPages();
		mcCountsMutex.Lock();
		mbPagesIndexed = true;
		miIndexEnd = GetDebugTickCount();
		mcCountsMutex.Unlock();
	}

	//The jobs made here: the last of them to finish may add the headers' to mapsJobs, and runs those itself.
	uiJobs = mapsJobs.NumElements();
	mcCountsMutex.Lock();
	muiToIndex = uiJobs;
	mcCountsMutex.Unlock();
	mcJobs.Init(miThreads);
	mbJobs = true;
	RunJobs(uiJobs);
}


//////////////////////////////////////////////////////////////////////////
//
// The first uiJobs jobs run, in their order.  With lazy headers only each
// project's first: its first units record their headers' declarations one
// after another, for the units after them to leave unparsed what they don't
// use, so those wait for them (RunProjectJobs).  What a unit parses then
// depends on the recording units before it, and on nothing the threads do.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::RunJobs(size uiJobs)
{
	SWorkspaceIndexJob*	psJob;
	CCPPHeaderIndex*	pcIndex;
	size				i;

	for (i = 0; mbLazyHeaders && (i < mpcWorkspace->NumProjects()); i++)
	{
		pcIndex = NewMalloc<CCPPHeaderIndex>();
		pcIndex->Init();
		mapcHeaderIndices.Add(pcIndex);
		mcCountsMutex.Lock();
		maiHeadersRecorded.Add(0);
		mcCountsMutex.Unlock();
	}
	for (i = 0; i < uiJobs; i++)
	{
		psJob = mapsJobs.GetPtr(i);
		if (!mbLazyHeaders || (psJob->uiUnit == 0) || psJob->bHeader)
		{
			RunJob(psJob);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A thread is given one more job to do.  Which it does is decided when it
// comes to it (TakeJob).
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::RunJob(SWorkspaceIndexJob* psJob)
{
	mcCountsMutex.Lock();
	psJob->bReady = true;
	if (psJob->uiIndex < muiFirstReady)
	{
		muiFirstReady = psJob->uiIndex;
	}
	mcCountsMutex.Unlock();
	mcJobs.Run(&WorkspaceIndexJob, this);
}


//////////////////////////////////////////////////////////////////////////
//
// The first job, in their order, that is ready to be done.  A gathered unit
// waits in memory for those before it to be merged, so a unit that has just
// become ready goes before one of a later project that has been so longer.
//
//////////////////////////////////////////////////////////////////////////
SWorkspaceIndexJob* CWorkspaceIndex::TakeJob(void)
{
	SWorkspaceIndexJob*	psJob;

	mcCountsMutex.Lock();
	psJob = mapsJobs.GetPtr(muiFirstReady);
	while (!psJob->bReady)
	{
		muiFirstReady++;
		psJob = mapsJobs.GetPtr(muiFirstReady);
	}
	psJob->bReady = false;
	muiFirstReady++;
	mcCountsMutex.Unlock();
	return psJob;
}


//////////////////////////////////////////////////////////////////////////
//
// On the thread that parsed psRecorded, a unit that recorded its headers'
// declarations: the project's next unit is run if it records too, else all
// the project's others, in their order.  They are all after it in mapsJobs
// until the headers' jobs are added, which wait for these.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::RunProjectJobs(SWorkspaceIndexJob* psRecorded)
{
	SWorkspaceIndexJob*	psJob;
	size				i;

	for (i = psRecorded->uiIndex + 1; i < mapsJobs.NumElements(); i++)
	{
		psJob = mapsJobs.GetPtr(i);
		if ((psJob->uiProject != psRecorded->uiProject) || psJob->bHeader)
		{
			return;
		}
		RunJob(psJob);
		if (psJob->bRecords)
		{
			//The rest wait for it in turn.
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The projects' header declarations freed: no unit is being indexed.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::KillHeaderIndices(void)
{
	size	i;

	for (i = 0; i < mapcHeaderIndices.NumElements(); i++)
	{
		mapcHeaderIndices.GetPtr(i)->Kill();
		free(mapcHeaderIndices.GetPtr(i));
	}
	mapcHeaderIndices.ReInit();
	mcCountsMutex.Lock();
	maiHeadersRecorded.ReInit();
	mcCountsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a job for each header a project lists (its ClInclude items) that
// no indexed unit included, to mapsJobs; how many.  Call it with
// mcIndexMutex held alone, or before any job runs.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::AddHeaderJobs(void)
{
	size				i;
	size				j;
	size				uiAdded;
	CVcxProject*		pcProject;
	CVcxItem*			pcItem;
	SWorkspaceIndexJob*	psJob;
	bool				bAdded;

	uiAdded = 0;
	for (i = 0; i < mpcWorkspace->NumProjects(); i++)
	{
		pcProject = mpcWorkspace->GetSolutionProject(i)->GetProject();
		if (pcProject == NULL)
		{
			continue;
		}
		for (j = 0; j < pcProject->NumItems(); j++)
		{
			pcItem = pcProject->GetItem(j);
			if (pcItem->GetType() != VIT_ClInclude)
			{
				continue;
			}
			psJob = NewMalloc<SWorkspaceIndexJob>();
			psJob->szFileName.Init();
			pcProject->GetFullPath(pcItem, &psJob->szFileName);

			//Included by a unit (its names are in the index), or listed by two projects: the first's job is the one.
			if (!IsIndexedHeaderFile(psJob->szFileName.Text()) || (mcIncluders.Get(psJob->szFileName.Text()) != NULL))
			{
				psJob->szFileName.Kill();
				SafeFree(psJob);
				continue;
			}
			psJob->pcIndex = this;
			psJob->uiIndex = mapsJobs.NumElements();
			psJob->uiProject = i;
			psJob->bHeader = true;
			psJob->uiUnit = 0;
			psJob->bRecords = false;
			psJob->bReady = false;
			psJob->pcGathered = NULL;
			mapsJobs.Add(psJob);
			CountProjectJob(i);
			*mcIncluders.FindOrAdd(psJob->szFileName.Text(), psJob->szFileName.Length(), &bAdded) = (int32)psJob->uiIndex;
			uiAdded++;
		}
	}
	return uiAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// On the last unit's thread, once every unit is indexed: the headers no
// unit included are added as units of their own and run (the last of
// them resolves the pages).  False if there are none, or they were added
// already: then the pages are this thread's to resolve.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::AddUnincludedHeaders(void)
{
	size	uiFirst;
	size	uiAdded;
	size	i;

	if (mbHeadersQueued)
	{
		return false;
	}
	mbHeadersQueued = true;

	mcIndexMutex.Lock();
	uiFirst = mapsJobs.NumElements();
	uiAdded = AddHeaderJobs();
	mcIndexMutex.Unlock();
	if (uiAdded == 0)
	{
		return false;
	}

	mcCountsMutex.Lock();
	muiToIndex += uiAdded;
	mcCountsMutex.Unlock();
	for (i = uiFirst; i < uiFirst + uiAdded; i++)
	{
		RunJob(mapsJobs.GetPtr(i));
	}
	return true;
}


//The files other units indexed (in mcIncluders) while a unit is indexed: their names are skipped (CCPPIndex::Gather).
//Asked once per file and unit.
class CWorkspaceIndexedFiles : public CCPPIndexedFiles
{
public:
	CWorkspaceIndex*						mpcIndex;
	size									muiJob;
	CHashMapTemplate<CSourceFile*, bool>	mcAsked;

	void	Init(CWorkspaceIndex* pcIndex, size uiJob)
	{
		mpcIndex = pcIndex;
		muiJob = uiJob;
		mcAsked.Init();
	}

	void	Kill(void)
	{
		mcAsked.Kill();
	}

	bool	IsIndexed(CSourceFile* pcFile) override
	{
		bool*	pbAsked;
		bool	bIndexed;

		pbAsked = mcAsked.Get(&pcFile);
		if (pbAsked)
		{
			return *pbAsked;
		}
		bIndexed = mpcIndex->IsIndexedByAnother(pcFile->FullName(), muiJob);
		*mcAsked.Put(&pcFile) = bIndexed;
		return bIndexed;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Whether a unit other than job uiJob has indexed szFileName.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::IsIndexedByAnother(const char* szFileName, size uiJob)
{
	int32*	piJob;
	int32	iJob;

	mcIndexMutex.LockShared();
	piJob = mcIncluders.Get(szFileName);
	iJob = piJob ? *piJob : -1;
	mcIndexMutex.UnlockShared();
	return (iJob >= 0) && ((size)iJob != uiJob);
}


//////////////////////////////////////////////////////////////////////////
//
// A workspace for an index thread to parse a unit with
// (CCPP65UnitWorkspace, as CCPPUnitSchedule::TakeWorkspace): one another
// unit has finished with, its memory kept, or a new one.  There are as
// many as there are threads indexing at once.
//
//////////////////////////////////////////////////////////////////////////
CCPP65UnitWorkspace* CWorkspaceIndex::TakeUnitWorkspace(void)
{
	CCPP65UnitWorkspace*	pcWorkspace;

	mcUnitWorkspacesMutex.Lock();
	pcWorkspace = mapcUnitWorkspaces.IsNotEmpty() ? mapcUnitWorkspaces.Pop() : NULL;
	mcUnitWorkspacesMutex.Unlock();

	if (!pcWorkspace)
	{
		pcWorkspace = NewMalloc<CCPP65UnitWorkspace>();
		pcWorkspace->Init();
	}
	pcWorkspace->Begin();
	return pcWorkspace;
}


//////////////////////////////////////////////////////////////////////////
//
// The unit parsed with pcWorkspace has been killed.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::GiveBackUnitWorkspace(CCPP65UnitWorkspace* pcWorkspace)
{
	mcUnitWorkspacesMutex.Lock();
	mapcUnitWorkspaces.Push(pcWorkspace);
	mcUnitWorkspacesMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The workspaces no thread has are freed, with the memory they kept.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::KillUnitWorkspaces(void)
{
	size					i;
	CCPP65UnitWorkspace*	pcWorkspace;

	mcUnitWorkspacesMutex.Lock();
	for (i = 0; i < mapcUnitWorkspaces.NumElements(); i++)
	{
		pcWorkspace = *mapcUnitWorkspaces.Get(i);
		pcWorkspace->Kill();
		free(pcWorkspace);
	}
	mapcUnitWorkspaces.ReInit();
	mcUnitWorkspacesMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// How many workspaces are kept, no thread parsing with them.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::NumUnitWorkspaces(void)
{
	size	uiWorkspaces;

	mcUnitWorkspacesMutex.Lock();
	uiWorkspaces = mapcUnitWorkspaces.NumElements();
	mcUnitWorkspacesMutex.Unlock();
	return uiWorkspaces;
}


//////////////////////////////////////////////////////////////////////////
//
// A unit's wait before it is merged (SetIndexingDelay), cut short when the
// indexing is stopped.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::WaitIndexingDelay(void)
{
	int		iWaited;
	int		iDelay;
	bool	bCancelled;

	iWaited = 0;
	do
	{
		mcCountsMutex.Lock();
		iDelay = miIndexingDelay;
		bCancelled = mbCancelled;
		mcCountsMutex.Unlock();
		if ((iWaited < iDelay) && !bCancelled)
		{
			ThreadSleep(WORKSPACE_INDEX_DELAY_STEP);
			iWaited += WORKSPACE_INDEX_DELAY_STEP;
		}
	}
	while ((iWaited < iDelay) && !bCancelled);
}


//////////////////////////////////////////////////////////////////////////
//
// On a worker thread: one file parsed, its expressions typed (so names
// like pc->Init are resolved) and added to the index.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::IndexUnit(SWorkspaceIndexJob* psJob)
{
	CParsedUnit				cUnit;
	CCPPIndexUnit*			pcGathered;
	CWorkspaceIndexedFiles	cIndexed;
	CChars					szErrors;
	CArrayChars				aszErrors;
	bool					bCancelled;
	bool					bParsed;
	size					uiRecords;
	size					uiRecordBytes;
	size					i;
	bool					bAdded;
	bool					bLast;
	size					uiIndexed;
	size					uiToIndex;
	bool					bNoGCCHeaders;
	CChars					szNoGCCHeaders;
	CCPP65UnitWorkspace*	pcWorkspace;
	bool					bProjectDone;
	CBuildConfiguration*	pcBuild;
	SIndexUnitTokens		sTokens;

	mcCountsMutex.Lock();
	bCancelled = mbCancelled;
	mcCountsMutex.Unlock();
	if (bCancelled)
	{
		return;
	}

	//Parsed and gathered on this thread; only the merge waits for the other threads.  The unit's tokens and tree are
	//allocated from a workspace this thread has to itself and the next unit uses again: a tree's memory taken from
	//the heap chunk by chunk, and given back, for every unit had the threads waiting for the heap's lock more than
	//they parsed.
	szErrors.Init();
	pcWorkspace = TakeUnitWorkspace();
	cUnit.Init(pcWorkspace);
	pcGathered = NewMalloc<CCPPIndexUnit>();
	pcGathered->Init();
	if (mbLazyHeaders && !psJob->bHeader)
	{
		cUnit.mpcHeaderIndex = mapcHeaderIndices.GetPtr(psJob->uiProject);
		cUnit.mbAddsHeaders = psJob->bRecords;
		cUnit.mbReadsHeaders = psJob->uiUnit > 0;
	}
	uiRecords = 0;
	uiRecordBytes = 0;
	if (psJob->bRecords)
	{
		//No other unit of the project is being parsed.
		uiRecords = cUnit.mpcHeaderIndex->NumDeclarations();
		uiRecordBytes = cUnit.mpcHeaderIndex->NumBytes();
	}
	bParsed = ParseUnit(psJob->uiProject, psJob->szFileName.Text(), NULL, &cUnit, &szErrors);
	if (psJob->bRecords)
	{
		if (mbTimes)
		{
			mcTimes.AddRecords(cUnit.mpcHeaderIndex->NumDeclarations() - uiRecords, cUnit.mpcHeaderIndex->NumBytes() - uiRecordBytes);
		}
		RunProjectJobs(psJob);
	}
	if (bParsed)
	{
		//A header another unit indexed first isn't gathered again.
		cIndexed.Init(this, psJob->uiIndex);
		GatherUnit(&cUnit, pcGathered, &cIndexed);
		cIndexed.Kill();

		if (mbTimes)
		{
			memset(&sTokens, 0, sizeof(SIndexUnitTokens));
			sTokens.uiJob = psJob->uiIndex;
			sTokens.uiProject = psJob->uiProject;
			sTokens.bHeader = psJob->bHeader;
			sTokens.bLazy = cUnit.mpcHeaderIndex && cUnit.mbReadsHeaders;
			sTokens.iSkipped = (int64)cUnit.mcParser.NumLazySkipped();
			sTokens.iLoaded = (int64)cUnit.mcParser.NumLazyLoaded();
			sTokens.iRead = (int64)cUnit.mcParser.NumLazyRead();
			mcTimes.AddUnit(&sTokens, &cUnit.mcTokeniser);
		}
	}
	cUnit.Kill();
	GiveBackUnitWorkspace(pcWorkspace);
	WaitIndexingDelay();

	//The project's last job: no other project's unit can replay its headers, and its own are done with them.
	mcCountsMutex.Lock();
	bProjectDone = false;
	if (psJob->uiProject < maiProjectJobs.NumElements())
	{
		(*maiProjectJobs.Get(psJob->uiProject))--;
		bProjectDone = mbForgetFinishedProjects && (maiProjectJobs.GetValue(psJob->uiProject) == 0);
	}
	mcCountsMutex.Unlock();
	if (bProjectDone)
	{
		ForgetProjectHeaders(psJob->uiProject);
		if (psJob->uiProject < mapcHeaderIndices.NumElements())
		{
			//A header's own unit, which could come after this, records and reads none.
			mapcHeaderIndices.GetPtr(psJob->uiProject)->Kill();
			mapcHeaderIndices.GetPtr(psJob->uiProject)->Init();
		}
	}

	aszErrors.Init();
	aszErrors.Split(szErrors.Text(), '\n');

	//A GCC configuration's project read without Linux's headers (as on Windows without WSL): one line says why, in
	//place of each <...> include that wasn't found.
	pcBuild = FindProjectBuildConfiguration(psJob->uiProject);
	bNoGCCHeaders = (pcBuild != NULL) && pcBuild->IsGCC() && IsMissingGCCDirectories();
	szNoGCCHeaders.Init();
	if (bNoGCCHeaders)
	{
		szNoGCCHeaders.Append(mszConfiguration);
		szNoGCCHeaders.Append(" is read with Linux's own headers, as g++ on Linux compiles it, and ");
#ifdef _WIN32
		szNoGCCHeaders.Append("no WSL distribution (read through \\\\wsl$) has them");
#else
		szNoGCCHeaders.Append("this machine hasn't them");
#endif
		szNoGCCHeaders.Append(": its #include <...> lines are skipped.");
	}

	//Merged in the jobs' order, whichever thread finished first, so the index is the same each run: a header is the
	//first unit's that included it, as on one thread (MergeJobs).
	mcIndexMutex.Lock();
	psJob->pcGathered = pcGathered;
	muiGathered++;
	MergeJobs();
	if (mbTimes)
	{
		mcTimes.AddWaiting(muiGathered - muiMerged);
	}
	mcIndexMutex.Unlock();

	//What it couldn't include (a header's problem is the same in every unit that includes it, so it is kept once).
	mcCountsMutex.Lock();
	if (!szErrors.Empty())
	{
		muiProblemUnits++;
	}
	for (i = 0; i < aszErrors.NumElements(); i++)
	{
		if (bNoGCCHeaders && (strstr(aszErrors.GetText(i), "): Could not include file <") != NULL))
		{
			aszErrors.Get(i)->Set(szNoGCCHeaders);
		}
		if (aszErrors.GetText(i)[0] != '\0')
		{
			mcProblems.FindOrAddIndex(aszErrors.GetText(i), &bAdded);
			if (bAdded)
			{
				maszProblems.Add(aszErrors.GetText(i));
			}
		}
	}
	muiIndexed++;
	uiIndexed = muiIndexed;
	uiToIndex = muiToIndex;
	bLast = uiIndexed == uiToIndex;
	mcCountsMutex.Unlock();
	szNoGCCHeaders.Kill();

	UnitIndexed(psJob->szFileName.Text(), uiIndexed, uiToIndex);

	//The last unit's thread resolves the pages' references, with all the C++ indexed.  Every thread has given its
	//workspace back by now (before it counted its unit), and their memory isn't kept while nothing is indexed.
	//The last unit's thread first adds the headers no unit included; then the last of those resolves the pages.
	if (bLast && !AddUnincludedHeaders())
	{
		KillUnitWorkspaces();
		IndexPages();
		mcCountsMutex.Lock();
		mbPagesIndexed = true;
		miIndexEnd = GetDebugTickCount();
		mcCountsMutex.Unlock();
	}

	aszErrors.Kill();
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One more job of the workspace's project uiProject to be done.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::CountProjectJob(size uiProject)
{
	mcCountsMutex.Lock();
	if (uiProject < maiProjectJobs.NumElements())
	{
		(*maiProjectJobs.Get(uiProject))++;
	}
	mcCountsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace's project uiProject has no job left: the headers' output
// the cache kept for its units is freed and its headers unloaded
// (CProject::ForgetCachedHeaders).  Only another job of its own could
// replay them, and the next one (a header job, AddUnincludedHeaders)
// preprocesses them again.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::ForgetProjectHeaders(size uiProject)
{
	CProject*	pcProject;

	mcProjectsMutex.Lock();
	pcProject = (uiProject < mapcProjects.NumElements()) ? mapcProjects.GetPtr(uiProject) : NULL;
	if (pcProject)
	{
		pcProject->ForgetCachedHeaders();
	}
	mcProjectsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The jobs gathered, merged into the index in their order from the first
// not merged yet: those after one still being gathered wait for it.
// Each skips what it gathered in a file a job before it gave the index
// (it began before that job was merged), so a header is the first
// unit's that included it whichever threads ran which units when, and
// the index's symbols, files and bodies are in the same order each run.
// Call it with mcIndexMutex held alone.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::MergeJobs(void)
{
	SWorkspaceIndexJob*	psJob;
	int64				iStart;

	while (muiMerged < mapsJobs.NumElements())
	{
		psJob = mapsJobs.GetPtr(muiMerged);
		if (psJob->pcGathered == NULL)
		{
			return;
		}
		iStart = StartTime();
		MergeJob(psJob);
		AddTime(IP_Merge, iStart);
		psJob->pcGathered->Kill();
		SafeFree(psJob->pcGathered);
		muiMerged++;
		muiIndexChanges++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A job's gathered names merged into the index, but those in a file
// another job gave it (in mcIncluders); the files it gave are its own.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::MergeJob(SWorkspaceIndexJob* psJob)
{
	CCPPIndexUnit*	pcGathered;
	CArrayInt		aiSkipped;
	size			i;
	int32*			piJob;
	bool			bAdded;

	pcGathered = psJob->pcGathered;
	aiSkipped.Init();
	for (i = 0; i < pcGathered->mcFiles.NumElements(); i++)
	{
		piJob = mcIncluders.Get(pcGathered->mcFiles.GetKey(i));
		aiSkipped.Add(((piJob != NULL) && (*piJob >= 0) && ((size)*piJob != psJob->uiIndex)) ? 1 : 0);
	}
	mcIndex.Merge(pcGathered, &aiSkipped);
	for (i = 0; i < pcGathered->mcFiles.NumElements(); i++)
	{
		piJob = mcIncluders.FindOrAdd(pcGathered->mcFiles.GetKey(i), pcGathered->mcFiles.GetKeyLength(i), &bAdded);
		if (bAdded)
		{
			*piJob = (int32)psJob->uiIndex;
		}
	}
	aiSkipped.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A unit is preprocessed and parsed into pcUnit (ParseUnit), on the
// thread that parsed it.  Nothing is done with it here; a program can
// look at what was made (hcp65index -dumps).
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::UnitParsed(const char* szFileName, CParsedUnit* pcUnit)
{
}


//////////////////////////////////////////////////////////////////////////
//
// A unit is indexed, uiIndexed of the uiToIndex being: called on its
// worker thread, after the index's mutex is released.  Nothing is done
// with it here; a program can say what is being indexed (hcp65index
// -progress).
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::UnitIndexed(const char* szFileName, size uiIndexed, size uiToIndex)
{
}


//The unit checks, timed: what CCPPIndex::Gather is given in their place while the indexing is timed (SetTimes).
class CTimedIndexUnitChecks : public CCPPIndexUnitChecks
{
public:
	CCPPIndexUnitChecks*	mpcChecks;
	int64					miMicroseconds;

	void	Init(CCPPIndexUnitChecks* pcChecks)
	{
		mpcChecks = pcChecks;
		miMicroseconds = 0;
	}

	void	CheckUnit(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CCPPSemanticPass* pcPass, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed) override
	{
		int64	iStart;

		iStart = GetDebugMicroseconds();
		mpcChecks->CheckUnit(pcTokeniser, pcTree, pcPass, pcDest, pcIndexed);
		miMicroseconds += GetDebugMicroseconds() - iStart;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A parsed unit's expressions typed (so names like pc->Init are
// resolved) and its names gathered into pcDest, but for those in the
// files pcIndexed says are indexed already (NULL: all of them), with
// what the unit checks find (SetUnitChecks).
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::GatherUnit(CParsedUnit* pcUnit, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed)
{
	CCPPSemanticPass		cPass;
	CTimedIndexUnitChecks	cTimedChecks;
	int64					iStart;

	cPass.Init();
	cPass.SetTemplatesAsThemselves(true);
	iStart = StartTime();
	pcUnit->Check(&cPass, false);
	AddTime(IP_Check, iStart);
	if (!mbTimes)
	{
		CCPPIndex::Gather(&pcUnit->mcTokeniser, &pcUnit->mcTree, pcDest, &cPass, pcIndexed, mpcUnitChecks);
	}
	else
	{
		//The unit checks run inside the gathering: their time is taken out of it.
		cTimedChecks.Init(mpcUnitChecks);
		iStart = GetDebugMicroseconds();
		CCPPIndex::Gather(&pcUnit->mcTokeniser, &pcUnit->mcTree, pcDest, &cPass, pcIndexed, mpcUnitChecks ? &cTimedChecks : NULL);
		mcTimes.Add(IP_Gather, GetDebugMicroseconds() - iStart - cTimedChecks.miMicroseconds);
		mcTimes.Add(IP_UnitChecks, cTimedChecks.miMicroseconds);
	}
	cPass.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With bTimes the indexing's phases are timed and each unit's tokens
// counted by the file they came from (CIndexTimes), for PrintTimes.  Set
// before the indexing is started.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::SetTimes(bool bTimes)
{
	mbTimes = bTimes;
}


//////////////////////////////////////////////////////////////////////////
//
// With bLazyHeaders each project's units but its first leave a header
// declaration unparsed until they use one of its names, if one of the
// project's first units (WORKSPACE_INDEX_RECORDING_UNITS) before it parsed
// the same declaration (CCPPParser::SetHeaderIndex).  Set before the
// indexing is started.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::SetLazyHeaders(bool bLazyHeaders)
{
	mbLazyHeaders = bLazyHeaders;
}


//////////////////////////////////////////////////////////////////////////
//
// What SetTimes had timed and counted, appended to pszDest
// (CIndexTimes::Print).  Call it when the indexing has finished.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::PrintTimes(CChars* pszDest)
{
	CArrayChars	aszProjects;
	size		i;

	aszProjects.Init();
	for (i = 0; i < mpcWorkspace->NumProjects(); i++)
	{
		aszProjects.Add(GetProjectName(i));
	}
	mcTimes.Print(&aszProjects, GetIndexingMilliseconds(), miThreads, pszDest);
	aszProjects.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Now, for AddTime, if the indexing is timed (SetTimes); else 0.
//
//////////////////////////////////////////////////////////////////////////
int64 CWorkspaceIndex::StartTime(void)
{
	return mbTimes ? GetDebugMicroseconds() : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The time since iStart (StartTime's) went on ePhase, if the indexing is
// timed.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::AddTime(EIndexPhase ePhase, int64 iStart)
{
	if (mbTimes)
	{
		mcTimes.Add(ePhase, GetDebugMicroseconds() - iStart);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The header szFileName is preprocessed from szText (its editor's text)
// from now on, or from the file again if szText is NULL.  The headers'
// output kept for all the units that depends on it is forgotten first:
// it points into the header's old text.  So is what every project's units
// recorded of their headers (DropHeaderRecords).  The units being indexed
// read the header's tokens with no lock, so it waits for the indexing.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::SetHeaderText(const char* szFileName, const char* szText)
{
	size				i;
	CProject*			pcProject;
	CHeaderFile*		pcHeader;
	CSourceFile*		pcFile;
	CArrayPPHeaderFiles	apcHeaders;

	//Another user of the projects (the IDE's edits thread) may be preprocessing the header.
	WaitForIndexing();
	WaitForProjectUsers(false);
	mcProjectsMutex.Lock();
	apcHeaders.Init();
	for (i = 0; i < mapcProjects.NumElements(); i++)
	{
		pcProject = mapcProjects.GetPtr(i);
		pcHeader = pcProject ? pcProject->GetIncludeFile((char*)szFileName) : NULL;
		if (pcHeader)
		{
			pcFile = pcHeader;
			apcHeaders.Add(&pcFile);
		}
	}
	mcHeaderCache.Forget(&apcHeaders);
	for (i = 0; i < apcHeaders.NumElements(); i++)
	{
		pcFile = *apcHeaders.Get(i);
		pcFile->Unload();
		if (szText)
		{
			pcFile->SetContents(szText);
		}
		else
		{
			pcFile->ClearContents();
		}
	}
	apcHeaders.Kill();
	mcProjectsMutex.Unlock();
	DropHeaderRecords();
}


//////////////////////////////////////////////////////////////////////////
//
// Every project's records of its headers' declarations are freed: a header
// has changed, and what another header's declaration means can change with
// it.  No unit parsed with them may still be in use.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::DropHeaderRecords(void)
{
	size	i;

	for (i = 0; i < mapcHeaderIndices.NumElements(); i++)
	{
		mapcHeaderIndices.GetPtr(i)->Kill();
		mapcHeaderIndices.GetPtr(i)->Init();
	}
	mcCountsMutex.Lock();
	maiHeadersRecorded.SetArrayValues(0);
	mcCountsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// How pcUnit, a unit of the workspace's project uiProject about to be
// parsed (ParseUnit), uses the project's records of its headers'
// declarations.  It leaves unparsed what they have, until it uses it.  If
// they have been dropped, it parses everything; with bRecord it also makes
// them again.  Only the parse that indexes an edited file asks to, and the
// first of a project's is waited for before its others are parsed, so what
// is recorded depends on the edits and their order alone.  Until the
// indexing is done it parses everything, as the records may be half made.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::UseHeaderRecords(CParsedUnit* pcUnit, size uiProject, bool bRecord)
{
	bool	bHas;

	if (!mbLazyHeaders || (uiProject >= mapcHeaderIndices.NumElements()) || IsIndexing())
	{
		return;
	}
	bHas = HasHeaderRecords(uiProject);
	if (bHas || bRecord)
	{
		pcUnit->mpcHeaderIndex = mapcHeaderIndices.GetPtr(uiProject);
		pcUnit->mbReadsHeaders = bHas;
		pcUnit->mbAddsHeaders = !bHas;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a unit of the project has recorded its headers' declarations
// since they were last dropped.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::HasHeaderRecords(size uiProject)
{
	bool	bHas;

	mcCountsMutex.Lock();
	bHas = (uiProject < maiHeadersRecorded.NumElements()) && (maiHeadersRecorded.GetValue(uiProject) != 0);
	mcCountsMutex.Unlock();
	return bHas;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::SetHeadersRecorded(size uiProject)
{
	mcCountsMutex.Lock();
	if (uiProject < maiHeadersRecorded.NumElements())
	{
		maiHeadersRecorded.SetValue(uiProject, 1);
	}
	mcCountsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// How many header declarations all the projects have records of.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::NumHeaderRecords(void)
{
	size	uiRecords;
	size	i;

	uiRecords = 0;
	for (i = 0; i < mapcHeaderIndices.NumElements(); i++)
	{
		uiRecords += mapcHeaderIndices.GetPtr(i)->NumDeclarations();
	}
	return uiRecords;
}


//////////////////////////////////////////////////////////////////////////
//
// The project and file of the first unit indexed that included the
// header szFileName (or is szFileName).  False if none has.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::GetIncluder(const char* szFileName, size* puiProject, CChars* pszUnit)
{
	SWorkspaceIndexJob*	psJob;

	psJob = FindIncluder(szFileName);
	if (psJob == NULL)
	{
		return false;
	}
	*puiProject = psJob->uiProject;
	pszUnit->Set(psJob->szFileName);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Everything indexed again, a header having changed: its projects are
// made again (so their files are read again) and the headers'
// preprocessed output, kept for all the units, is forgotten (Reset).
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::ReindexAll(void)
{
	Reset();
	StartIndexing();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the index is still being built (StartIndexing): its units, then
// its pages.
//
//////////////////////////////////////////////////////////////////////////
bool CWorkspaceIndex::IsIndexing(void)
{
	bool	bIndexing;

	mcCountsMutex.Lock();
	bIndexing = (muiIndexed < muiToIndex) || !mbPagesIndexed;
	mcCountsMutex.Unlock();
	return bIndexing;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::WaitForIndexing(void)
{
	if (mbJobs)
	{
		mcJobs.Wait();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the solution's files have been indexed, and how many are
// being.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::GetIndexingProgress(size* puiIndexed, size* puiToIndex)
{
	mcCountsMutex.Lock();
	*puiIndexed = muiIndexed;
	*puiToIndex = muiToIndex;
	mcCountsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// What the units indexed since the last call couldn't include (or other
// preprocessor errors), each once in an indexing, added to paszDest.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::TakeIndexingProblems(CArrayChars* paszDest)
{
	size	i;

	mcCountsMutex.Lock();
	for (i = 0; i < maszProblems.NumElements(); i++)
	{
		paszDest->Add(maszProblems.GetText(i));
	}
	maszProblems.Kill();
	maszProblems.Init();
	mcCountsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the units indexed so far had problems.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::NumIndexingProblemUnits(void)
{
	size	uiUnits;

	mcCountsMutex.Lock();
	uiUnits = muiProblemUnits;
	mcCountsMutex.Unlock();
	return uiUnits;
}


//////////////////////////////////////////////////////////////////////////
//
// The units whose last parse had errors (the parser skips what it can't
// read, so no check sees it), in order of name, added to paszDest.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::GetUnparsedUnits(CArrayChars* paszDest)
{
	CArrayChars	aszUnits;
	size		i;

	aszUnits.Init();
	mcUnparsedMutex.Lock();
	for (i = 0; i < maszUnparsed.NumElements(); i++)
	{
		aszUnits.Add(maszUnparsed.GetText(i));
	}
	mcUnparsedMutex.Unlock();
	aszUnits.QuickSort();
	for (i = 0; i < aszUnits.NumElements(); i++)
	{
		paszDest->Add(aszUnits.GetText(i));
	}
	aszUnits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The C and C++ files (units and headers) the workspace's programs list,
// full paths added to paszDest: those of its projects that aren't static
// libraries (CBuildWorkspaceSolution::IsApplication).  A library's
// function no program of the workspace calls may be another's to call.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::GetProgramFiles(CArrayChars* paszDest)
{
	SBuildWorkspaceProject*	psProject;
	CVcxProject*			pcProject;
	CVcxItem*				pcItem;
	CChars					szFileName;
	size					i;
	size					j;

	for (i = 0; i < mpcWorkspace->NumProjects(); i++)
	{
		psProject = mpcWorkspace->GetProject(i);
		pcProject = mpcWorkspace->GetSolutionProject(i)->GetProject();
		if ((pcProject == NULL) || !mpcWorkspace->GetSolution(psProject->uiSolution)->IsApplication(psProject->uiProject))
		{
			continue;
		}
		for (j = 0; j < pcProject->NumItems(); j++)
		{
			pcItem = pcProject->GetItem(j);
			if ((pcItem->GetType() != VIT_ClCompile) && (pcItem->GetType() != VIT_ClInclude))
			{
				continue;
			}
			szFileName.Init();
			pcProject->GetFullPath(pcItem, &szFileName);
			paszDest->Add(szFileName.Text());
			szFileName.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How long the index took to build, -1 while it is being.
//
//////////////////////////////////////////////////////////////////////////
int64 CWorkspaceIndex::GetIndexingMilliseconds(void)
{
	int64	iMilliseconds;

	mcCountsMutex.Lock();
	iMilliseconds = (miIndexEnd >= 0) ? (miIndexEnd - miIndexStart) : -1;
	mcCountsMutex.Unlock();
	return iMilliseconds;
}


//////////////////////////////////////////////////////////////////////////
//
// The project configuration its solution's configuration builds, or the
// project's first if the solution doesn't say.
//
//////////////////////////////////////////////////////////////////////////
CVcxConfiguration* CWorkspaceIndex::GetProjectConfiguration(size uiProject)
{
	CVcxSolutionProjectConfiguration*	pcSolutionConfiguration;
	CVcxConfiguration*					pcConfiguration;
	CVcxSolutionProject*				pcProject;
	CVcxProject*						pcVcxProject;
	CBuildConfiguration*				pcBuild;
	const char*							szSolutionConfiguration;

	pcProject = mpcWorkspace->GetSolutionProject(uiProject);
	pcVcxProject = pcProject->GetProject();
	szSolutionConfiguration = GetSolutionConfiguration(mpcWorkspace->GetProject(uiProject)->uiSolution);
	pcSolutionConfiguration = (szSolutionConfiguration != NULL) ? pcProject->FindConfiguration(szSolutionConfiguration) : NULL;
	if (pcSolutionConfiguration != NULL)
	{
		//As the build finds it: a toolchain's own configuration of the project (Release|GCC-x64) if it has one.
		pcBuild = FindProjectBuildConfiguration(uiProject);
		pcConfiguration = (pcBuild != NULL) ? pcBuild->FindProjectConfiguration(pcVcxProject, pcSolutionConfiguration->GetProjectConfiguration())
											: pcVcxProject->FindConfiguration(pcSolutionConfiguration->GetProjectConfiguration());
		if (pcConfiguration != NULL)
		{
			return pcConfiguration;
		}
	}
	if (pcVcxProject->NumConfigurations() > 0)
	{
		return pcVcxProject->GetConfiguration(0);
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The solution configuration ("Release|Win32") a solution builds for the
// build configuration: that of the build configuration it is read with
// (FindBuildConfiguration), or the solution's own first.  NULL if it has
// none.
//
//////////////////////////////////////////////////////////////////////////
const char* CWorkspaceIndex::GetSolutionConfiguration(size uiSolution)
{
	CBuildWorkspaceSolution*	pcSolution;
	CBuildConfiguration*		pcConfiguration;

	pcSolution = mpcWorkspace->GetSolution(uiSolution);
	pcConfiguration = FindBuildConfiguration(uiSolution);
	if (pcConfiguration != NULL)
	{
		return pcConfiguration->GetSolutionConfiguration();
	}
	return (pcSolution->mcSolution.NumConfigurations() > 0) ? pcSolution->mcSolution.GetConfiguration(0) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The build configuration a solution is read with: its build configuration
// of the index's configuration's name.  If it hasn't one, the host
// configuration (SetHostConfiguration), if it has that and its first isn't
// a 65's, or else its first.  NULL if it has none.
//
//////////////////////////////////////////////////////////////////////////
CBuildConfiguration* CWorkspaceIndex::FindBuildConfiguration(size uiSolution)
{
	CBuildWorkspaceSolution*	pcSolution;
	CBuildConfiguration*		pcConfiguration;
	CBuildConfiguration*		pcHost;

	pcSolution = mpcWorkspace->GetSolution(uiSolution);
	pcConfiguration = mpcWorkspace->FindConfiguration(uiSolution, mszConfiguration.Text());
	if ((pcConfiguration == NULL) && (pcSolution->mcConfigurations.NumConfigurations() > 0))
	{
		pcConfiguration = pcSolution->mcConfigurations.GetConfiguration(0);
		pcHost = mpcWorkspace->FindConfiguration(uiSolution, mszHostConfiguration.Text());
		if ((pcHost != NULL) && !pcConfiguration->IsHCP65())
		{
			pcConfiguration = pcHost;
		}
	}
	return pcConfiguration;
}


//////////////////////////////////////////////////////////////////////////
//
// The build configuration the project's solution is read with; NULL if it
// has none.
//
//////////////////////////////////////////////////////////////////////////
CBuildConfiguration* CWorkspaceIndex::FindProjectBuildConfiguration(size uiProject)
{
	return FindBuildConfiguration(mpcWorkspace->GetProject(uiProject)->uiSolution);
}


//////////////////////////////////////////////////////////////////////////
//
// What the compiler that builds the project defines itself: the target's
// own for an HCP65 configuration, from the code the build uses
// (CCPPTarget::AddDefines, with the configuration's compile options), so
// the two can't differ, and its platform's machine's (__SFT65__,
// CBuildConfiguration::GetMachineDefine, which hcp65build gives every
// unit too); GCC's for a GCC configuration; MSVC's for any
// other.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::AddTargetDefines(size uiProject, CVcxConfiguration* pcConfiguration, CConfig* pcConfig)
{
	CBuildConfiguration*	pcBuild;
	CCPPCompileOptions		cOptions;

	pcBuild = FindProjectBuildConfiguration(uiProject);
	if ((pcBuild != NULL) && pcBuild->IsGCC())
	{
		AddGCCDefines(pcConfig);
		return;
	}
	if ((pcBuild == NULL) || !pcBuild->IsHCP65())
	{
		AddCompilerDefines(pcConfiguration, pcConfig);
		return;
	}
	cOptions = *GetDefaultCPPCompileOptions();
	pcBuild->SetCompileOptions(&cOptions);
	pcBuild->GetTarget()->AddDefines(pcConfig, &cOptions);
	if (pcBuild->GetMachineDefine() != NULL)
	{
		pcConfig->AddDefine(pcBuild->GetMachineDefine());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What MSVC defines itself for the configuration's platform, whatever
// machine it runs on; on Linux, where MinGW's headers stand in for the
// Windows SDK's, GCC's name for the target too.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::AddCompilerDefines(CVcxConfiguration* pcConfiguration, CConfig* pcConfig)
{
	pcConfig->AddDefine("_MSC_VER=1929");
	pcConfig->AddDefine("_MSC_FULL_VER=192930153");
	pcConfig->AddDefine("_WIN32=1");
	pcConfig->AddDefine("_INTEGRAL_MAX_BITS=64");
	pcConfig->AddDefine("_MT=1");
	pcConfig->AddDefine("_CPPRTTI=1");
	pcConfig->AddDefine("_CPPUNWIND=1");
	pcConfig->AddDefine("_NATIVE_WCHAR_T_DEFINED=1");
	pcConfig->AddDefine("_WCHAR_T_DEFINED=1");
	if ((pcConfiguration != NULL) && (StringInsensitiveCompare(pcConfiguration->GetPlatform(), "x64") == 0))
	{
		pcConfig->AddDefine("_WIN64=1");
		pcConfig->AddDefine("_M_X64=100");
		pcConfig->AddDefine("_M_AMD64=100");
#ifdef LINUX_GNU
		//MinGW's headers, standing in for the Windows SDK's, know the target by GCC's names for it (winnt.h stops with
		//"#error No supported target architecture" without them).
		pcConfig->AddDefine("__x86_64__=1");
		pcConfig->AddDefine("__amd64__=1");
#endif
	}
	else
	{
		pcConfig->AddDefine("_M_IX86=600");
#ifdef LINUX_GNU
		pcConfig->AddDefine("__i386__=1");
#endif
	}
	if ((pcConfiguration != NULL) && (StringInsensitiveCompare(pcConfiguration->GetConfiguration(), "Debug") == 0))
	{
		pcConfig->AddDefine("_DEBUG=1");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What g++ defines itself for 64-bit Linux, those code asks about: the
// compiler, the system, the processor and the types' limits.  The
// configuration's own (LINUX_GNU, NDEBUG) are the project's.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::AddGCCDefines(CConfig* pcConfig)
{
	size	i;

	for (i = 0; gaszGCCDefines[i] != NULL; i++)
	{
		pcConfig->AddDefine(gaszGCCDefines[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each unit indexed from now on waits this long between being parsed and
// being in the index, for a check of what goes on meanwhile.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::SetIndexingDelay(int iMilliseconds)
{
	mcCountsMutex.Lock();
	miIndexingDelay = iMilliseconds;
	mcCountsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The worker threads the units are indexed on (WORKSPACE_INDEX_THREADS
// unless set).  One indexes them in their order, so the header cache is
// filled in the same order every time (hcp65index -threads 1, for a
// dump that must be the same from run to run).  Set it before
// StartIndexing.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::SetThreads(int iThreads)
{
	miThreads = (iThreads > 0) ? iThreads : WORKSPACE_INDEX_THREADS;
}


int CWorkspaceIndex::GetThreads(void) const { return miThreads; }


//////////////////////////////////////////////////////////////////////////
//
// How many threads to index with in uiAvailable bytes of memory
// (SystemMemoryAvailable): as many as fit beside what indexing needs
// besides them, from one to WORKSPACE_INDEX_THREADS; that many if
// uiAvailable is 0 (not known).  On 7.4 GB, twelve threads needed more
// than there was (hcp65index over the website's solutions).
//
//////////////////////////////////////////////////////////////////////////
int CWorkspaceIndex::ThreadsForMemory(uint64 uiAvailable)
{
	uint64	uiThreads;

	if (uiAvailable == 0)
	{
		return WORKSPACE_INDEX_THREADS;
	}
	if (uiAvailable <= WORKSPACE_INDEX_BASE_MEMORY + WORKSPACE_INDEX_THREAD_MEMORY)
	{
		return 1;
	}
	uiThreads = (uiAvailable - WORKSPACE_INDEX_BASE_MEMORY) / WORKSPACE_INDEX_THREAD_MEMORY;
	return (uiThreads >= WORKSPACE_INDEX_THREADS) ? WORKSPACE_INDEX_THREADS : (int)uiThreads;
}


//////////////////////////////////////////////////////////////////////////
//
// With bForget, the headers' output the cache keeps for a project's units
// is freed once its jobs are done, and its headers are unloaded: no other
// project's unit can replay them (they are keyed by the project's own
// header files), and kept to the end they were most of hcp65index's
// memory over the website's five solutions, more than 4 GB of it.  Not
// for the IDE's code model: it parses a project's files again as they
// are edited, on another thread, and the cache makes that quick.  Set it
// before StartIndexing.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::SetForgetFinishedProjects(bool bForget)
{
	mbForgetFinishedProjects = bForget;
}


//////////////////////////////////////////////////////////////////////////
//
// Checks each unit is given as it is gathered, while its syntax tree and
// its check are there (CCPPIndexUnitChecks: InspectionLib's, for the
// Analyse command), NULL for none.  Set it before StartIndexing.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::SetUnitChecks(CCPPIndexUnitChecks* pcChecks)
{
	mpcUnitChecks = pcChecks;
}


//////////////////////////////////////////////////////////////////////////
//
// The configuration can only change while nothing is being indexed: the
// projects are made again with it.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::SetConfiguration(const char* szConfiguration)
{
	Reset();
	mszConfiguration.Set(szConfiguration);
}


//////////////////////////////////////////////////////////////////////////
//
// The configuration for the solutions that haven't the chosen one, but
// those whose first is the W65C816's or the 65C64's: they are still read
// in that.  So solutions of both kinds are read together, each as what it
// is for, and the others in a configuration other than their first (on
// Windows MSVC's, which has the code only Windows compiles).  As
// SetConfiguration, only while nothing is being indexed.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::SetHostConfiguration(const char* szConfiguration)
{
	Reset();
	mszHostConfiguration.Set(szConfiguration);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing is being indexed and the projects will be made again: before
// the workspace's solutions change, as the jobs use them.  StartIndexing
// indexes them again.  The headers' preprocessed output is forgotten with
// the projects: it is kept by their files (CSourceFile) and header maps,
// so kept past them a new project's file at a freed one's address would
// find what was preprocessed from freed text (and a new configuration's
// defines differ anyway).  A subclass forgets what it found of the
// projects too.
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::Reset(void)
{
	KillJobs();
	KillHeaderIndices();
	mcProjectsMutex.Lock();
	KillProjects();
	mcHeaderCache.Kill();
	mcHeaderCache.Init();
	mcProjectsMutex.Unlock();
	mcIndexMutex.Lock();
	KillPages();
	muiIndexChanges++;
	mcIndexMutex.Unlock();
	mcCountsMutex.Lock();
	mbPagesIndexed = true;
	mcCountsMutex.Unlock();
	mbProjectFiles = false;
}


//////////////////////////////////////////////////////////////////////////
//
// What indexing takes from project uiProject, appended to pszDest a line
// each: the project configuration and the build configuration it is read
// with, its include directories, its defines and its compile options.  A
// project read again (changed outside the IDE) whose settings are the
// same as before needs only its added and removed items indexed, not the
// workspace (the IDE's design page ide/design/external-changes.md).
//
//////////////////////////////////////////////////////////////////////////
void CWorkspaceIndex::DescribeProjectSettings(size uiProject, CChars* pszDest)
{
	CVcxProject*			pcVcxProject;
	CVcxConfiguration*		pcConfiguration;
	CBuildConfiguration*	pcBuild;
	CArrayChars				aszValues;
	const char*				szDirectory;
	size					i;

	pcVcxProject = mpcWorkspace->GetSolutionProject(uiProject)->GetProject();
	if (pcVcxProject == NULL)
	{
		pszDest->Append("(not read)\n");
		return;
	}
	pcConfiguration = GetProjectConfiguration(uiProject);
	pcBuild = FindProjectBuildConfiguration(uiProject);
	pszDest->Append("Configuration ")->Append((pcConfiguration != NULL) ? pcConfiguration->GetName() : "(none)");
	pszDest->Append(" built as ")->Append((pcBuild != NULL) ? pcBuild->GetName() : "(none)")->Append('\n');
	if (pcConfiguration == NULL)
	{
		return;
	}

	szDirectory = mpcWorkspace->GetProjectSolution(uiProject)->GetDirectory();
	aszValues.Init();
	pcVcxProject->GetIncludeDirectories(pcConfiguration, szDirectory, &aszValues);
	pcVcxProject->GetPreprocessorDefinitions(pcConfiguration, szDirectory, &aszValues);
	pcVcxProject->GetAdditionalOptions("ClCompile", pcConfiguration, szDirectory, &aszValues);
	for (i = 0; i < aszValues.NumElements(); i++)
	{
		pszDest->Append(aszValues.GetText(i))->Append('\n');
	}
	aszValues.Kill();
}


const char* CWorkspaceIndex::GetConfiguration(void) const { return mszConfiguration.Text(); }
size CWorkspaceIndex::NumIndexings(void) const { return muiIndexings; }
size CWorkspaceIndex::NumCachedHeaders(void) const { return mcHeaderCache.NumHeaders(); }
CArrayChars* CWorkspaceIndex::GetSystemDirectories(void) { return &maszSystemDirectories; }
bool CWorkspaceIndex::IsMissingSystemDirectories(void) const { return mbSystemDirectoriesMissing; }
CCPPIndex* CWorkspaceIndex::GetIndex(void) { return &mcIndex; }


//////////////////////////////////////////////////////////////////////////
//
// How many times the index has changed since it was made: anything worked
// out from it (CIDECodeModel's class links) is out of date once this
// moves on.  Ask it with mcIndexMutex held, shared or alone.
//
//////////////////////////////////////////////////////////////////////////
size CWorkspaceIndex::GetIndexChanges(void) { return muiIndexChanges; }

