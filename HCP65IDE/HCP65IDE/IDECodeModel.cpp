/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/Timer.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/NameMatcher.h"
#include "BaseLib/MapIntInt.h"
#include "BaseLib/ArrayRecords.h"
#include "BaseLib/SystemMemory.h"
#include "CppCompilerLib/CppParser.h"
#include "WindowLib/NameRow.h"
#include "InspectionLib/Analysis.h"
#include "InspectionLib/DuplicatedCode.h"
#include "InspectionLib/UnitInspections.h"
#include "InspectionLib/VariableTypes.h"
#include "IDETemplateVariables.h"
#include "IDECodeModel.h"
#include "IDEText.h"
#include "IDEIcons.h"
#include "IDERenameAssembly.h"


//////////////////////////////////////////////////////////////////////////
//
// A place in szFileName at its start: nothing else known of it, in no
// class or function (it was memset, then the name, then
// iContainer = -1, written out 20 times).
//
//////////////////////////////////////////////////////////////////////////
void SIDELocation::Init(const char* szFileName)
{
	memset(this, 0, sizeof(SIDELocation));
	this->szFileName.Init(szFileName);
	iContainer = -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of psSource, with a name of its own.
//
//////////////////////////////////////////////////////////////////////////
void SIDELocation::Init(SIDELocation* psSource)
{
	memcpy(this, psSource, sizeof(SIDELocation));
	szFileName.Init(psSource->szFileName);
}


void SIDELocation::Kill(void) { szFileName.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillIDELocations(CArrayIDELocations* pasLocations)
{
	KillRecords(pasLocations);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareIDELocations(const void* pvLeft, const void* pvRight)
{
	SIDELocation*	psLeft;
	SIDELocation*	psRight;
	int				iCompare;

	psLeft = (SIDELocation*)pvLeft;
	psRight = (SIDELocation*)pvRight;
	iCompare = StringCompare(psLeft->szFileName.Text(), psRight->szFileName.Text());
	if (iCompare != 0)
	{
		return iCompare;
	}
	if (psLeft->iLine != psRight->iLine)
	{
		return (psLeft->iLine < psRight->iLine) ? -1 : 1;
	}
	if (psLeft->iColumn != psRight->iColumn)
	{
		return (psLeft->iColumn < psRight->iColumn) ? -1 : 1;
	}
	return (int)psLeft->uiRole - (int)psRight->uiRole;
}


//////////////////////////////////////////////////////////////////////////
//
// Places put in the order of their files' names, and in a file of where
// they are.  The index has a symbol's places in the order its units were
// indexed, which is whichever worker thread finished first: what is shown
// to the user from them, one after another, is sorted first, so that it
// is the same each time.
//
//////////////////////////////////////////////////////////////////////////
void SortIDELocations(CArrayIDELocations* pasLocations)
{
	pasLocations->QuickSort(&CompareIDELocations);
}


//////////////////////////////////////////////////////////////////////////
//
// psSource's place given to psDest with its file's name, which psSource
// is left without: it is still to be killed, as it would have been.
//
//////////////////////////////////////////////////////////////////////////
void MoveIDELocation(SIDELocation* psDest, SIDELocation* psSource)
{
	memcpy(psDest, psSource, sizeof(SIDELocation));
	psSource->szFileName.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// Why a refactoring can't be done, kept in *pszProblem unless it has one
// already (the first found is said), with where if a file is given.
// Always false (Convert Member's and Convert Pointer's Refuse were this).
//
//////////////////////////////////////////////////////////////////////////
bool KeepIDERefusal(CChars* pszProblem, const char* szWhyNot, const char* szFileName, int32 iLine)
{
	if (pszProblem->Empty())
	{
		pszProblem->Set(szWhyNot);
		if (szFileName)
		{
			pszProblem->Append(" (")->Append(FindPathFileName(szFileName))->Append(" line ")->Append((int32)(iLine + 1))->Append(")");
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace's index (CWorkspaceIndex), and what the IDE adds to it:
// the projects' files, and the edits thread.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::Init(CBuildWorkspace* pcWorkspace)
{
	CWorkspaceIndex::Init(pcWorkspace);
	SetUnitChecks(GetUnitInspections());	//For the Analyse command, which reads the index.
	SetLazyHeaders(true);

	muiIndexingThreads = 0;
	mbEdits = false;
	mapsEdited.Init();
	mcEditsMutex.Init();
	mbEditsBusy = false;
	mfEditsJob = NULL;
	mpvEditsJobData = NULL;
	muiEditsJobs = 0;
	muiEditsJobsDone = 0;
	miEditsDelay = 0;
	muiEditsOnWorkers = IDE_EDITS_ON_WORKERS;
	mbEditsWorkers = false;
	mcEditsWorkMutex.Init();
	mcEditsWorkDone.Init();

	mbAnalysisThread = false;
	mpcAnalysis = NULL;
	mcAnalysisMutex.Init();
	mcAnalysisEnded.Init();
	mbAnalysing = false;
	miAnalysisDelay = 0;
	miAnalysisRunDelay = 0;

	mbClassRelations = false;
	muiClassChanges = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for the indexing and the edits thread to finish first.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::Kill(void)
{
	CancelAnalysis();
	KillJobs();
	if (mbAnalysisThread)
	{
		mcAnalysisThread.Kill();
		mbAnalysisThread = false;
	}
	mcAnalysisEnded.Kill();
	mcAnalysisMutex.Kill();
	if (mbEdits)
	{
		mcEdits.Kill();
		mbEdits = false;
	}
	if (mbEditsWorkers)
	{
		mcEditsWorkers.Kill();
		mbEditsWorkers = false;
	}
	mcEditsWorkDone.Kill();
	mcEditsWorkMutex.Kill();
	mapsEdited.Kill();
	mcEditsMutex.Kill();
	if (mbClassRelations)
	{
		mcClassRings.Kill();
		mcClassRelations.Kill();
		mbClassRelations = false;
	}
	CWorkspaceIndex::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The edits thread uses the projects and the jobs (GetIncluder) too: it is
// waited for, and with bForget what it made is forgotten, as it is of the
// projects and the index as they were.  An analysis reads them, and the
// index, and is cancelled first: the edits thread may be waiting for it.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::WaitForProjectUsers(bool bForget)
{
	CancelAnalysis();
	WaitForEditedFiles();
	if (bForget)
	{
		KillIDEEditedFiles(&mapsEdited);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szFileName (a full path) preprocessed and parsed as a file of the
// solution's project uiProject, and its highlights put in pacDest.  A
// header is highlighted from a unit that includes it, if one has been
// indexed.  The
// preprocessor's errors are appended to pszErrors.  False if the project
// isn't loaded; a file with errors is still highlighted as far as it
// could be parsed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::Highlight(size uiProject, const char* szFileName, const char* szContents, CArrayHighlights* pacDest, CChars* pszErrors)
{
	CParsedUnit			cUnit;
	SWorkspaceIndexJob*	psIncluder;
	CSourceFile*		pcFile;

	//A header is parsed as part of a unit that includes it, with what comes before it there.  Until a unit that
	//includes it has been indexed, or while it is being edited (szContents, the editor's text), it is parsed on its
	//own.
	cUnit.Init();
	pcFile = NULL;
	psIncluder = szContents ? NULL : FindIncluder(szFileName);
	if (psIncluder && ParseUnit(psIncluder->uiProject, psIncluder->szFileName.Text(), NULL, &cUnit, pszErrors))
	{
		pcFile = FindFileInUnit(&cUnit, szFileName);
		if (pcFile == NULL)
		{
			cUnit.Kill();
			cUnit.Init();
		}
	}
	if (pcFile == NULL)
	{
		if (!ParseUnit(uiProject, szFileName, szContents, &cUnit, pszErrors))
		{
			cUnit.Kill();
			return false;
		}
		pcFile = cUnit.mpcUnit;
	}

	HighlightFile(&cUnit, pcFile, pacDest, NULL);
	cUnit.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The highlights of pcFile (the unit's own file or a header it included)
// added to pacDest, and its syntax ranges to pasRanges unless it is NULL.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::HighlightFile(CParsedUnit* pcUnit, CSourceFile* pcFile, CArrayHighlights* pacDest, CArrayCPPSyntaxRanges* pasRanges)
{
	CCPPHighlighter	cHighlighter;
	size			i;

	cHighlighter.Init();
	cHighlighter.Highlight(pcFile, pcUnit->mpcUnit->GetTokens(), &pcUnit->mcTokeniser, &pcUnit->mcTree);
	for (i = 0; i < cHighlighter.NumHighlights(); i++)
	{
		pacDest->Add(cHighlighter.Get(i));
	}
	if (pasRanges)
	{
		cHighlighter.FindSyntaxRanges(pcFile, &pcUnit->mcTokeniser, &pcUnit->mcTree, pasRanges);
	}
	cHighlighter.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The file a parsed unit's tokens came from that is named szFileName,
// NULL if none of its tokens did.
//
//////////////////////////////////////////////////////////////////////////
CSourceFile* CIDECodeModel::FindFileInUnit(CParsedUnit* pcUnit, const char* szFileName)
{
	size				i;
	SPreprocessedToken*	psSource;
	CSourceFile*		pcLast;

	pcLast = NULL;
	for (i = 0; i < pcUnit->mcTokeniser.NumTokens(); i++)
	{
		psSource = pcUnit->mcTokeniser.GetSource(pcUnit->mcTokeniser.Get(i));
		if (psSource->pcFile && (psSource->pcFile != pcLast))
		{
			pcLast = psSource->pcFile;
			if (StringCompare(pcLast->FullName(), szFileName) == 0)
			{
				return pcLast;
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a symbol is defined, or declared if no file indexed so far
// defines it.  NULL if it is only used.
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexLocation* GetIDESymbolPlace(CCPPIndexSymbol* pcSymbol)
{
	SCPPIndexLocation*	psLocation;

	psLocation = pcSymbol->GetDefinition();
	return psLocation ? psLocation : pcSymbol->GetDeclaration();
}


//////////////////////////////////////////////////////////////////////////
//
// Where what is named at a place (0 based) is defined, or declared if
// no file indexed so far defines it.  False if nothing indexed is named
// there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::FindDefinition(const char* szFileName, int iLine, int iColumn, SIDELocation* psDest)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;

	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbolAt(szFileName, iLine, iColumn);
	psLocation = pcSymbol ? GetIDESymbolPlace(pcSymbol) : NULL;
	if (psLocation)
	{
		CopyLocation(psLocation, psDest);
	}
	mcIndexMutex.UnlockShared();
	return psLocation != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the symbol szKey is defined (its first definition), or with
// bOrDeclaration its first declaration if nothing indexed defines it, given
// to psDest (not initialised: Kill it after a true).  False if there is no
// such place.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::FindDefinition(const char* szKey, SIDELocation* psDest, bool bOrDeclaration)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;

	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbol(szKey);
	psLocation = NULL;
	if (pcSymbol)
	{
		psLocation = bOrDeclaration ? GetIDESymbolPlace(pcSymbol) : pcSymbol->GetDefinition();
	}
	if (psLocation)
	{
		CopyLocation(psLocation, psDest);
	}
	mcIndexMutex.UnlockShared();
	return psLocation != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The kind of what the index has named at a place (0 based): false if
// nothing is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::FindSymbolKindAt(const char* szFileName, int iLine, int iColumn, ECPPSymbolKind* peKind)
{
	CCPPIndexSymbol*	pcSymbol;

	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbolAt(szFileName, iLine, iColumn);
	if (pcSymbol)
	{
		*peKind = pcSymbol->meKind;
	}
	mcIndexMutex.UnlockShared();
	return pcSymbol != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Every place what is named at a place is declared, defined and used,
// added to pasDest, and its key to pszKey.  False if nothing indexed is
// named there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::FindReferences(const char* szFileName, int iLine, int iColumn, CArrayIDELocations* pasDest, CChars* pszKey)
{
	CCPPIndexSymbol*	pcSymbol;

	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbolAt(szFileName, iLine, iColumn);
	if (pcSymbol)
	{
		pszKey->Append(pcSymbol->mszKey);
		CopyLocations(pcSymbol, pasDest);
	}
	mcIndexMutex.UnlockShared();
	return pcSymbol != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The places in szFileName that name what is named at a place in it (0
// based), as FindReferences finds them but only that file's: for an
// editor to show the usages of the symbol at its caret.  False if nothing
// indexed is named there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::FindFileReferences(const char* szFileName, int iLine, int iColumn, CArrayIDELocations* pasDest)
{
	CCPPIndexSymbol*	pcSymbol;

	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbolAt(szFileName, iLine, iColumn);
	if (pcSymbol)
	{
		CopyLocationsInFile(pcSymbol, szFileName, pasDest);
	}
	mcIndexMutex.UnlockShared();
	return pcSymbol != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How what is named at a place (0 based) is named there: declared,
// defined or used (ECPPIndexRole).  False if nothing indexed is named
// there.  Nothing is copied, so it can be asked whenever a command wants
// to know if it has a symbol to work on.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::FindRoleAt(const char* szFileName, int iLine, int iColumn, uint8* puiRole)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				i;
	bool				bFound;

	bFound = false;
	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbolAt(szFileName, iLine, iColumn);
	if (pcSymbol)
	{
		for (i = 0; (i < pcSymbol->NumLocations()) && !bFound; i++)
		{
			psLocation = pcSymbol->GetLocation(i);
			if ((psLocation->iLine == iLine) && (psLocation->iColumn <= iColumn) && (iColumn < psLocation->iColumn + psLocation->iLength) &&
				(StringInsensitiveCompare(mcIndex.GetFileName(psLocation->uiFile), szFileName) == 0))
			{
				*puiRole = psLocation->uiRole;
				bFound = true;
			}
		}
	}
	mcIndexMutex.UnlockShared();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Call it with the index's mutex held.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::CopyLocation(SCPPIndexLocation* psLocation, SIDELocation* psDest)
{
	psDest->szFileName.Init(mcIndex.GetFileName(psLocation->uiFile));
	psDest->iLine = psLocation->iLine;
	psDest->iColumn = psLocation->iColumn;
	psDest->iLength = psLocation->iLength;
	psDest->uiRole = psLocation->uiRole;
	psDest->uiFlags = psLocation->uiFlags;
	psDest->uiUsage = psLocation->uiUsage;
	psDest->iContainer = psLocation->iContainer;
}


//////////////////////////////////////////////////////////////////////////
//
// Every place a symbol is named added to pasDest.  Call it with the
// index's mutex held.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::CopyLocations(CCPPIndexSymbol* pcSymbol, CArrayIDELocations* pasDest)
{
	size	i;

	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		CopyLocation(pcSymbol->GetLocation(i), pasDest->Add());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol's places in szFileName, added to pasDest.  Locations are by
// the index's file number: the name is compared once for each run of them
// in a file.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::CopyLocationsInFile(CCPPIndexSymbol* pcSymbol, const char* szFileName, CArrayIDELocations* pasDest)
{
	SCPPIndexLocation*	psLocation;
	size				i;
	size				uiFile;
	bool				bInFile;

	uiFile = MAX_SIZE;
	bInFile = false;
	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		if (psLocation->uiFile != uiFile)
		{
			uiFile = psLocation->uiFile;
			bInFile = StringInsensitiveCompare(mcIndex.GetFileName(uiFile), szFileName) == 0;
		}
		if (bInFile)
		{
			CopyLocation(psLocation, pasDest->Add());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The index's symbols of the member functions that override, or are
// overridden by, the virtual member function pcSymbol (not its own) added
// to paiDest: none if it isn't one or has none.  Call it with the index's
// mutex held.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::FindOverrides(CCPPIndexSymbol* pcSymbol, CArrayInt* paiDest)
{
	CArrayInt	aiHierarchy;
	size		i;

	aiHierarchy.Init();
	if ((pcSymbol->meKind == CPPSK_Function) && mcIndex.FindOverrides(pcSymbol, &aiHierarchy))
	{
		for (i = 0; i < aiHierarchy.NumElements(); i++)
		{
			if (mcIndex.GetSymbol((size)aiHierarchy.GetValue(i)) != pcSymbol)
			{
				paiDest->Add(aiHierarchy.GetValue(i));
			}
		}
	}
	aiHierarchy.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The full paths of the files called szName (a file name, whatever its
// case) that the projects have as items, then those the index has (headers
// they include), each once, appended to paszDest.  How many there are.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindFilesNamed(const char* szName, CArrayChars* paszDest)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	CChars		szWanted;
	size		uiFound;
	size		i;
	bool		bPath;
	bool		bFound;
	const char*	szPath;

	//A name with some of its path ("Sub/User.h", or all of it) is the files whose paths end with it.
	bPath = (strchr(szName, '/') != NULL) || (strchr(szName, '\\') != NULL);
	szWanted.Init(szName);
	szWanted.Replace('\\', '/');
	FindProjectFiles();
	uiFound = 0;
	mcIndexMutex.LockShared();
	for (i = 0; i < mcProjectFiles.NumElements() + mcIndex.NumFiles(); i++)
	{
		szPath = (i < mcProjectFiles.NumElements()) ? mcProjectFiles.GetKey(i) : mcIndex.GetFileName(i - mcProjectFiles.NumElements());
		szFile.Init();
		if (bPath)
		{
			szFile.Set(szPath);
			szFile.Replace('\\', '/');
			bFound = szFile.EqualsIgnoreCase(szWanted.Text()) || ((szFile.Length() > szWanted.Length()) && (szFile.Text()[szFile.Length() - szWanted.Length() - 1] == '/') &&
																  (StringInsensitiveCompare(&szFile.Text()[szFile.Length() - szWanted.Length()], szWanted.Text()) == 0));
		}
		else
		{
			cFileUtil.GetFileName(&szFile, szPath);
			bFound = szFile.EqualsIgnoreCase(szName);
		}
		if (bFound)
		{
			if (paszDest->GetIndexIgnoreCase(szPath, paszDest->NumElements() - uiFound) == ARRAY_ELEMENT_NOT_FOUND)
			{
				paszDest->Add(szPath);
				uiFound++;
			}
		}
		szFile.Kill();
	}
	mcIndexMutex.UnlockShared();
	szWanted.Kill();
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The projects' items are found again the next time they are wanted: the
// workspace's solutions, or a project's items, have changed.  The edits
// thread, which reads them (a completion job's parse), finishes what it
// has first, so they aren't found again under it (before, Set
// as Startup Project forgot them without waiting).
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::ForgetProjectFiles(void)
{
	CancelAnalysis();
	WaitForEditedFiles();
	CWorkspaceIndex::ForgetProjectFiles();
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing is being indexed and the projects will be made again
// (CWorkspaceIndex::Reset), and their items found again: before the
// workspace's solutions change, as the jobs use them.  StartIndexing
// indexes them again.  An analysis running reads them and holds the
// index: it is cancelled first.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::Reset(void)
{
	CancelAnalysis();
	CWorkspaceIndex::Reset();
	ForgetProjectFiles();
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace indexed again: an analysis running holds the index, so
// it is cancelled first (the jobs write into it).  On the threads the
// settings say, or as many as the memory available now holds.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::StartIndexing(void)
{
	CancelAnalysis();
	SetThreads((muiIndexingThreads != 0) ? (int)muiIndexingThreads : ThreadsForMemory(SystemMemoryAvailable()));
	CWorkspaceIndex::StartIndexing();
}


//////////////////////////////////////////////////////////////////////////
//
// The threads the next StartIndexing runs, 0 for as many as the memory
// holds.  One running keeps those it started with.  CIDEIndexing has the
// setting, and gives it to the code model made for each workspace.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::SetIndexingThreads(uint32 uiThreads) { muiIndexingThreads = uiThreads; }


//////////////////////////////////////////////////////////////////////////
//
// The website the workspace's pages are part of: an mkdocs.yml item of a
// project (CWorkspaceIndex::FindDocsSite), else the first a project's
// properties name (Properties... in Solution Explorer) that is there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::FindDocsSite(CChars* pszMkdocsFile)
{
	size			i;
	CVcxProject*	pcProject;
	CFileUtil		cFileUtil;
	SProjectProperties	sProperties;
	bool			bFound;

	if (CWorkspaceIndex::FindDocsSite(pszMkdocsFile))
	{
		return true;
	}
	bFound = false;
	sProperties.Init();
	for (i = 0; (i < mpcWorkspace->NumProjects()) && !bFound; i++)
	{
		pcProject = mpcWorkspace->GetSolutionProject(i)->GetProject();
		if ((pcProject != NULL) && sProperties.Read(pcProject->GetFileName()) && !sProperties.szDocsSite.Empty())
		{
			pszMkdocsFile->Set(pcProject->GetDirectory());
			cFileUtil.AppendToPath(pszMkdocsFile, sProperties.szDocsSite.Text());
			cFileUtil.FixSeparators(pszMkdocsFile);
			cFileUtil.FullPath(pszMkdocsFile);
			bFound = cFileUtil.Exists(pszMkdocsFile->Text());
		}
	}
	sProperties.Kill();
	if (!bFound)
	{
		pszMkdocsFile->Clear();
	}
	return bFound;
}


void CIDECodeModel::SetEditsDelay(int iMilliseconds) { miEditsDelay = iMilliseconds; }
void CIDECodeModel::SetEditsOnWorkers(size uiFiles) { muiEditsOnWorkers = uiFiles; }  //More edited files than this are parsed side by side; 0 for any, to check that path.


//////////////////////////////////////////////////////////////////////////
//
// The kind of icon a symbol of eKind has, IST_Count for one Go to Symbol
// doesn't list (parameters, labels ...).
//
//////////////////////////////////////////////////////////////////////////
static EIDESymbolType GetIDESymbolType(ECPPSymbolKind eKind)
{
	switch (eKind)
	{
	case CPPSK_Class:
	case CPPSK_ClassTemplate:
		return IST_Class;
	case CPPSK_Enum:
		return IST_Enum;
	case CPPSK_Typedef:
	case CPPSK_AliasTemplate:
		return IST_Typedef;
	case CPPSK_Namespace:
		return IST_Namespace;
	case CPPSK_Function:
	case CPPSK_FunctionTemplate:
		return IST_Function;
	case CPPSK_Variable:
	case CPPSK_Field:
	case CPPSK_Enumerator:
		return IST_Variable;
	case CPPSK_Macro:
		return IST_Macro;
	default:
		return IST_Count;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The EIDESymbolType of the icon a symbol of kind uiKind (ECPPSymbolKind)
// has, -1 for a kind without one.
//
//////////////////////////////////////////////////////////////////////////
int GetIDESymbolIconType(uint8 uiKind)
{
	EIDESymbolType	eType;

	eType = GetIDESymbolType((ECPPSymbolKind)uiKind);
	return (eType == IST_Count) ? -1 : (int)eType;
}


//////////////////////////////////////////////////////////////////////////
//
// Splits a symbol's key, "CChars::Append(char const*)", into where it is
// declared ("CChars", "" at file scope), its name ("Append") and its
// parameters ("(char const*)", "" if it isn't a function).  A macro's
// key, "#MAX_PATH", is its name alone.
//
//////////////////////////////////////////////////////////////////////////
void SplitIDESymbolKey(const char* szKey, CChars* pszScope, CChars* pszName, CChars* pszParameters)
{
	size	uiLength;
	size	uiClose;
	size	uiEnd;
	size	uiStart;
	int		iDepth;

	if (szKey[0] == '#')
	{
		pszScope->Init();
		pszName->Init(&szKey[1]);
		pszParameters->Init();
		return;
	}
	uiLength = strlen(szKey);
	uiEnd = uiLength;

	//The parameters are the brackets the key ends with, and what a member function has after them (" const").
	for (uiClose = uiLength; (uiClose > 0) && ((szKey[uiClose - 1] == ' ') || ((szKey[uiClose - 1] >= 'a') && (szKey[uiClose - 1] <= 'z'))); uiClose--)
	{
	}
	if ((uiClose == 0) || (szKey[uiClose - 1] != ')'))
	{
		uiClose = uiLength;
	}
	if ((uiClose > 0) && (szKey[uiClose - 1] == ')'))
	{
		iDepth = 0;
		for (uiEnd = uiClose; uiEnd > 0; uiEnd--)
		{
			if (szKey[uiEnd - 1] == ')')
			{
				iDepth++;
			}
			else if (szKey[uiEnd - 1] == '(')
			{
				iDepth--;
				if (iDepth == 0)
				{
					uiEnd--;
					break;
				}
			}
		}
	}
	pszParameters->Init();
	pszParameters->AppendSubString(szKey, uiEnd, uiLength);

	//The name is after the last "::" outside a template's angle brackets.
	iDepth = 0;
	for (uiStart = uiEnd; uiStart > 0; uiStart--)
	{
		if (szKey[uiStart - 1] == '>')
		{
			iDepth++;
		}
		else if ((szKey[uiStart - 1] == '<') && (iDepth > 0))
		{
			iDepth--;
		}
		else if ((iDepth == 0) && (uiStart >= 2) && (szKey[uiStart - 1] == ':') && (szKey[uiStart - 2] == ':'))
		{
			break;
		}
	}
	pszName->Init();
	pszName->AppendSubString(szKey, uiStart, uiEnd);
	pszScope->Init();
	if (uiStart >= 2)
	{
		pszScope->AppendSubString(szKey, 0, uiStart - 2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where Go to Symbol goes for a symbol, or with bClasses Go to Class: its
// definition or declaration in one of the projects' files.  NULL for one
// they don't list.  With the projects' files found and the index's mutex.
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexLocation* CIDECodeModel::GetGoToPlace(CCPPIndexSymbol* pcSymbol, bool bClasses)
{
	SCPPIndexLocation*	psLocation;
	EIDESymbolType		eType;

	eType = GetIDESymbolType(pcSymbol->meKind);
	if ((eType == IST_Count) || (bClasses && (eType != IST_Class) && (eType != IST_Enum)) || pcSymbol->mszKey.Contains('@'))
	{
		return NULL;
	}
	psLocation = GetIDESymbolPlace(pcSymbol);
	return (psLocation && mcProjectFiles.HasKey(mcIndex.GetFileName(psLocation->uiFile))) ? psLocation : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Go to Class's results (classes and enums) or, without bClasses, Go to
// Symbol's (every named thing but parameters, labels and locals): those
// whose name the pattern matches, declared in one of the projects' files.
// Each is shown as its name with its parameters,
// where it's declared and its file; its data is its symbol's index.
// aiIcons are the dialog's icons by EIDESymbolType.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::FindGoToSymbols(CNameMatcher* pcMatcher, bool bClasses, int32* aiIcons, CGoToItems* pcDest)
{
	size				i;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	EIDESymbolType		eType;
	CChars				szScope;
	CChars				szName;
	CChars				szParameters;
	CChars				szLocation;
	SNameMatch			sMatch;
	const char*			szFile;

	FindProjectFiles();
	mcIndexMutex.LockShared();
	for (i = 0; i < mcIndex.NumSymbols(); i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		psLocation = GetGoToPlace(pcSymbol, bClasses);
		if (psLocation == NULL)
		{
			continue;
		}
		eType = GetIDESymbolType(pcSymbol->meKind);
		szFile = mcIndex.GetFileName(psLocation->uiFile);

		SplitIDESymbolKey(pcSymbol->mszKey.Text(), &szScope, &szName, &szParameters);
		if (!szName.Empty() && pcMatcher->Match(szName.Text(), szName.Length(), pcMatcher->GetPattern(), StrLen(pcMatcher->GetPattern()), &sMatch))
		{
			szName.Append(szParameters);
			szLocation.Init(szScope);
			if (!szLocation.Empty())
			{
				szLocation.Append("  ");
			}
			szLocation.Append(FindPathFileName(szFile));
			szLocation.Append(":");
			szLocation.Append(psLocation->iLine + 1);
			pcDest->Add(szName.Text(), szLocation.Text(), aiIcons[eType], i, &sMatch);
			szLocation.Kill();
		}
		szParameters.Kill();
		szName.Kill();
		szScope.Kill();
	}
	mcIndexMutex.UnlockShared();
}


//////////////////////////////////////////////////////////////////////////
//
// Where symbol uiSymbol (of FindGoToSymbols) is defined, or declared.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::GetSymbolLocation(size uiSymbol, SIDELocation* psDest)
{
	SCPPIndexLocation*	psLocation;

	mcIndexMutex.LockShared();
	psLocation = (uiSymbol < mcIndex.NumSymbols()) ? GetIDESymbolPlace(mcIndex.GetSymbol(uiSymbol)) : NULL;
	if (psLocation)
	{
		CopyLocation(psLocation, psDest);
	}
	mcIndexMutex.UnlockShared();
	return psLocation != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDERenameTarget::Init(void)
{
	szKey.Init();
	szName.Init();
	asLocations.Init();
	bRenamable = false;
	szWhyNot.Init();
	uiOverrides = 0;
	uiFamily = 0;
	szFamily.Init();
	szFamilyWhere.Init();
	apsWith.Init();
	bType = false;
	uiAssembly = IAR_None;
	szScope.Init();
	bCLinkage = false;
	bOverloaded = false;
	aszOverloads.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDERenameTarget::Kill(void)
{
	size	i;

	for (i = 0; i < apsWith.NumElements(); i++)
	{
		apsWith.GetPtr(i)->Kill();
		free(apsWith.GetPtr(i));
	}
	apsWith.Kill();
	szFamilyWhere.Kill();
	szFamily.Kill();
	aszOverloads.Kill();
	szScope.Kill();
	szWhyNot.Kill();
	KillIDELocations(&asLocations);
	szName.Kill();
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A symbol's name as written, appended to pszDest as GetIDEScopedName
// and GetIDESymbolScope append: a local's is after its key's last colon
// ("@A.cpp:6:12:iCount"), anything else's is after its scope (before,
// it Init'ed pszDest, losing what its caller had written).
//
//////////////////////////////////////////////////////////////////////////
void GetIDESymbolName(const char* szKey, CChars* pszDest)
{
	CChars		szScope;
	CChars		szName;
	CChars		szParameters;
	const char*	szColon;

	if (szKey[0] == '@')
	{
		szColon = strrchr(szKey, ':');
		pszDest->Append(szColon ? szColon + 1 : szKey);
		return;
	}
	SplitIDESymbolKey(szKey, &szScope, &szName, &szParameters);
	pszDest->Append(szName);
	szName.Kill();
	szParameters.Kill();
	szScope.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Why Rename can't change pcSymbol's places, NULL if it can: each must be
// in one of pcFiles (the solution's, what can be edited), written as the
// name (not made by a macro: for a macro, by ## pasting) and not a call
// that could be to another overload.  A macro must be #defined in a file.
//
//////////////////////////////////////////////////////////////////////////
static const char* GetIDERenameProblem(CCPPIndex* pcIndex, CCPPIndexSymbol* pcSymbol, CWorkspaceProjectFiles* pcFiles)
{
	size				i;
	SCPPIndexLocation*	psLocation;

	if ((pcSymbol->meKind == CPPSK_Macro) && (pcSymbol->GetDefinition() == NULL))
	{
		return "it is defined by the configuration or the compiler, not by a #define";
	}
	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		if (!pcFiles->HasKey(pcIndex->GetFileName(psLocation->uiFile)))
		{
			return "it is declared or used in a file that isn't in the solution";
		}
		if (psLocation->uiFlags & CPPIF_MACRO)
		{
			return (pcSymbol->meKind == CPPSK_Macro) ? "a use of it is made by ## pasting" : "its name is made by a macro";
		}
		if (psLocation->uiFlags & CPPIF_AMBIGUOUS)
		{
			return "a call to it can't be told from a call to another overload";
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// If a declaration of pcSymbol is inside extern "C" (CPPIF_C_LINKAGE).
//
//////////////////////////////////////////////////////////////////////////
static bool HasIDECLinkage(CCPPIndexSymbol* pcSymbol)
{
	size	i;

	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		if (pcSymbol->GetLocation(i)->uiFlags & CPPIF_C_LINKAGE)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A symbol's name with its scopes and without its parameters, appended:
// "CFoo::Init" for the key "CFoo::Init(int)".
//
//////////////////////////////////////////////////////////////////////////
void GetIDEScopedName(const char* szKey, CChars* pszDest)
{
	CChars	szScope;
	CChars	szName;
	CChars	szParameters;

	SplitIDESymbolKey(szKey, &szScope, &szName, &szParameters);
	if (!szScope.Empty())
	{
		pszDest->Append(szScope);
		pszDest->Append("::");
	}
	pszDest->Append(szName);
	szParameters.Kill();
	szName.Kill();
	szScope.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The scope a symbol is in, appended: "NS::CFoo" for the key
// "NS::CFoo::Init(int)", nothing for one in no scope.
//
//////////////////////////////////////////////////////////////////////////
void GetIDESymbolScope(const char* szKey, CChars* pszDest)
{
	CChars	szScope;
	CChars	szName;
	CChars	szParameters;

	SplitIDESymbolKey(szKey, &szScope, &szName, &szParameters);
	pszDest->Append(szScope);
	szParameters.Kill();
	szName.Kill();
	szScope.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How hand written assembly's labels name pcSymbol (EIDEAssemblyRename,
// RenameFile.txt's assembly step), its scope as its key has it, and
// whether it is a function overloaded in its scope (whose labels can't be
// told from its overloads' without their parameters' types).  Call it with
// the index's mutex held.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::FindAssemblyRename(CCPPIndexSymbol* pcSymbol, SIDERenameTarget* psDest)
{
	const char*			szKey;
	const char*			szParameters;
	const char*			szSeparator;
	const char*			szLast;
	CCPPIndexSymbol*	pcScope;
	CCPPIndexSymbol*	pcOther;
	CChars				szPrefix;
	bool				bClassScope;
	size				i;

	szKey = pcSymbol->mszKey.Text();
	psDest->uiAssembly = IAR_None;
	if (szKey[0] == '@')
	{
		return;
	}
	szParameters = strchr(szKey, '(');
	szLast = NULL;
	for (szSeparator = strstr(szKey, "::"); szSeparator && (!szParameters || (szSeparator < szParameters)); szSeparator = strstr(szSeparator + 2, "::"))
	{
		szLast = szSeparator;
	}
	if (szLast)
	{
		psDest->szScope.Set(szKey);
		psDest->szScope.SetLength((size)(szLast - szKey));
	}
	pcScope = psDest->szScope.Empty() ? NULL : mcIndex.FindSymbol(psDest->szScope.Text());
	bClassScope = pcScope && (IsCPPClassKind(pcScope->meKind));

	if ((pcSymbol->meKind == CPPSK_Class) || (pcSymbol->meKind == CPPSK_Enum) || (pcSymbol->meKind == CPPSK_ClassTemplate))
	{
		psDest->uiAssembly = IAR_Type;
	}
	else if (pcSymbol->meKind == CPPSK_Namespace)
	{
		psDest->uiAssembly = IAR_Namespace;
	}
	else if ((pcSymbol->meKind == CPPSK_Field) && bClassScope)
	{
		psDest->uiAssembly = IAR_Field;
	}
	else if (((pcSymbol->meKind == CPPSK_Function) || (pcSymbol->meKind == CPPSK_Variable)) && !bClassScope && HasIDECLinkage(pcSymbol))
	{
		//Declared inside extern "C": its label is its name alone, without its namespace or parameters ("_Read").
		psDest->uiAssembly = IAR_Function;
		psDest->szScope.Clear();
		psDest->bCLinkage = true;
	}
	else if ((pcSymbol->meKind == CPPSK_Function) || (pcSymbol->meKind == CPPSK_Variable))
	{
		psDest->uiAssembly = bClassScope ? IAR_Member : IAR_Function;
		if ((pcSymbol->meKind == CPPSK_Function) && szParameters)
		{
			szPrefix.Init();
			szPrefix.AppendSubString(szKey, szParameters + 1);
			for (i = 0; i < mcIndex.NumSymbols(); i++)
			{
				pcOther = mcIndex.GetSymbol(i);
				//(One with no declaration left is a function an edit took out or gave other parameters: the index keeps
				//its symbol, and it is no overload.)
				if ((pcOther->meKind == CPPSK_Function) && pcOther->mszKey.StartsWith(szPrefix.Text()) && ((pcOther == pcSymbol) || pcOther->GetDeclaration() || pcOther->GetDefinition()))
				{
					psDest->aszOverloads.Add(pcOther->mszKey.Text());
					psDest->bOverloaded |= (pcOther != pcSymbol);
				}
			}
			if (!psDest->bOverloaded)
			{
				psDest->aszOverloads.ReInit();
			}
			szPrefix.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Rename's target at iLine, iColumn (0 based) of szFileName: the symbol
// named there and every place its name is written.  A class's
// constructors and destructors are renamed with it; a virtual member
// function's overrides are; and so is a member's family, the members of
// other classes that a template's body names with it by one name
// (CCPPIndex::FindFamily), whose overrides and families are too.  It
// can't be renamed
// (bRenamable false, szWhyNot says why) if it is an operator, a
// destructor or a compiler type, or if a place can't be changed (see
// GetIDERenameProblem: it must be in one of the projects' files).  False
// if no symbol is named there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::FindRenameTarget(const char* szFileName, int iLine, int iColumn, SIDERenameTarget* psDest)
{
	CCPPIndexSymbol*	pcSymbol;
	CCPPIndexSymbol*	pcMember;
	const char*			szProblem;
	CChars				szConstructor;
	CChars				szDestructor;
	size				i;
	size				j;
	size				uiNext;
	CArrayInt			aiWith;
	CArrayInt			aiFound;
	CCPPIndexSymbol*	pcFrom;
	SCPPIndexLocation	sWhere;
	SIDERenameTarget*	psWith;
	bool				bFamily;

	FindProjectFiles();
	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbolAt(szFileName, iLine, iColumn);
	if (pcSymbol == NULL)
	{
		mcIndexMutex.UnlockShared();
		return false;
	}

	psDest->szKey.Set(pcSymbol->mszKey);
	psDest->szName.Clear();
	GetIDESymbolName(pcSymbol->mszKey.Text(), &psDest->szName);
	psDest->bType = (pcSymbol->meKind == CPPSK_Namespace) || (pcSymbol->meKind == CPPSK_Class) || (pcSymbol->meKind == CPPSK_Enum) ||
					(pcSymbol->meKind == CPPSK_Typedef) || (pcSymbol->meKind == CPPSK_ClassTemplate) || (pcSymbol->meKind == CPPSK_AliasTemplate);
	FindAssemblyRename(pcSymbol, psDest);
	szProblem = NULL;
	if ((pcSymbol->meKind == CPPSK_BuiltinType) || psDest->szName.Empty())
	{
		szProblem = "it is the compiler's";
	}
	else if (StartsWithWholeWord(psDest->szName.Text(), "operator"))
	{
		szProblem = "it is an operator";
	}
	else if (psDest->szName.Text()[0] == '~')
	{
		szProblem = "a destructor is renamed with its class";
	}
	if (szProblem == NULL)
	{
		szProblem = GetIDERenameProblem(&mcIndex, pcSymbol, &mcProjectFiles);
	}
	CopyLocations(pcSymbol, &psDest->asLocations);

	//A class's constructors and destructor are named for it.
	if ((szProblem == NULL) && (IsCPPClassKind(pcSymbol->meKind)))
	{
		szConstructor.Init(pcSymbol->mszKey);
		szConstructor.Append("::");
		szConstructor.Append(psDest->szName);
		szConstructor.Append('(');
		szDestructor.Init(pcSymbol->mszKey);
		szDestructor.Append("::~");
		szDestructor.Append(psDest->szName);
		szDestructor.Append('(');
		for (i = 0; (i < mcIndex.NumSymbols()) && (szProblem == NULL); i++)
		{
			pcMember = mcIndex.GetSymbol(i);
			if (pcMember->mszKey.StartsWith(szConstructor.Text()) || pcMember->mszKey.StartsWith(szDestructor.Text()))
			{
				szProblem = GetIDERenameProblem(&mcIndex, pcMember, &mcProjectFiles);
				CopyLocations(pcMember, &psDest->asLocations);
			}
		}
		szDestructor.Kill();
		szConstructor.Kill();
	}

	//A virtual member function is renamed with what overrides it and what it overrides.  A member a template's body
	//names is renamed with its family, the members the same name is in the template's other instances: the template is
	//written once for them all.  What is found is looked at the same way, until nothing new is.
	if (szProblem == NULL)
	{
		aiWith.Init();
		pcFrom = pcSymbol;
		uiNext = 0;
		for (;;)
		{
			for (j = 0; j < 2; j++)
			{
				bFamily = (j == 1);
				aiFound.Init();
				if (bFamily)
				{
					mcIndex.FindFamily(pcFrom, &aiFound, &sWhere);
				}
				else
				{
					FindOverrides(pcFrom, &aiFound);
				}
				for (i = 0; i < aiFound.NumElements(); i++)
				{
					pcMember = mcIndex.GetSymbol((size)aiFound.GetValue(i));
					if ((pcMember == pcSymbol) || (aiWith.Find(aiFound.GetValue(i)) != ARRAY_ELEMENT_NOT_FOUND))
					{
						continue;
					}
					aiWith.Add(aiFound.GetValue(i));
					if (!bFamily)
					{
						psDest->uiOverrides++;
						continue;
					}
					if ((psDest->uiFamily == 0) && (sWhere.iContainer >= 0))
					{
						GetIDEScopedName(mcIndex.GetSymbol((size)sWhere.iContainer)->mszKey.Text(), &psDest->szFamilyWhere);
					}
					psDest->szFamily.Append((psDest->uiFamily > 0) ? ", " : "");
					GetIDEScopedName(pcMember->mszKey.Text(), &psDest->szFamily);
					psDest->uiFamily++;
				}
				aiFound.Kill();
			}
			if (uiNext == aiWith.NumElements())
			{
				break;
			}
			pcFrom = mcIndex.GetSymbol((size)aiWith.GetValue(uiNext));
			uiNext++;
		}

		for (i = 0; i < aiWith.NumElements(); i++)
		{
			pcMember = mcIndex.GetSymbol((size)aiWith.GetValue(i));
			if (szProblem == NULL)
			{
				szProblem = GetIDERenameProblem(&mcIndex, pcMember, &mcProjectFiles);
			}
			CopyLocations(pcMember, &psDest->asLocations);

			psWith = NewMalloc<SIDERenameTarget>();
			psWith->Init();
			psWith->szKey.Set(pcMember->mszKey);
			GetIDESymbolName(pcMember->mszKey.Text(), &psWith->szName);
			FindAssemblyRename(pcMember, psWith);
			psDest->apsWith.Add(psWith);
		}
		aiWith.Kill();
	}
	mcIndexMutex.UnlockShared();

	psDest->bRenamable = (szProblem == NULL);
	if (szProblem)
	{
		psDest->szWhyNot.Set(szProblem);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The places of the member functions that override, or are overridden
// by, the virtual member function szKey (not its own) added to pasDest.
// How many functions they are, 0 if szKey isn't a virtual function or
// has no overrides.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindOverrideLocations(const char* szKey, CArrayIDELocations* pasDest)
{
	CCPPIndexSymbol*	pcSymbol;
	CArrayInt			aiOverrides;
	size				i;
	size				uiOverrides;

	aiOverrides.Init();
	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbol(szKey);
	if (pcSymbol)
	{
		FindOverrides(pcSymbol, &aiOverrides);
		for (i = 0; i < aiOverrides.NumElements(); i++)
		{
			CopyLocations(mcIndex.GetSymbol((size)aiOverrides.GetValue(i)), pasDest);
		}
	}
	mcIndexMutex.UnlockShared();
	uiOverrides = aiOverrides.NumElements();
	aiOverrides.Kill();
	return uiOverrides;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEFileRange::Init(const char* szFile, int32 iStartLine, int32 iStartColumn, int32 iLastLine, int32 iLastColumn)
{
	szFileName.Init(szFile);
	iLine = iStartLine;
	iColumn = iStartColumn;
	iEndLine = iLastLine;
	iEndColumn = iLastColumn;
	uiStart = 0;
	uiEnd = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEFileRange::Kill(void)
{
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place in szFile is in the range.
//
//////////////////////////////////////////////////////////////////////////
bool SIDEFileRange::Has(const char* szFile, int32 iAtLine, int32 iAtColumn)
{
	if (ComesBeforeIDEPlace(iAtLine, iAtColumn, iLine, iColumn))
	{
		return false;
	}
	if (!ComesBeforeIDEPlace(iAtLine, iAtColumn, iEndLine, iEndColumn))
	{
		return false;
	}
	return StringInsensitiveCompare(szFileName.Text(), szFile) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillIDEFileRanges(CArrayIDEFileRanges* pasRanges)
{
	KillRecords(pasRanges);
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol named at a place (0 based) of szFileName: its key and its
// kind (ECPPSymbolKind).  False if none is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::GetSymbolAt(const char* szFileName, int iLine, int iColumn, CChars* pszKey, uint8* puiKind)
{
	CCPPIndexSymbol*	pcSymbol;

	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbolAt(szFileName, iLine, iColumn);
	if (pcSymbol)
	{
		pszKey->Set(pcSymbol->mszKey);
		*puiKind = (uint8)pcSymbol->meKind;
	}
	mcIndexMutex.UnlockShared();
	return pcSymbol != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Every place the symbol szKey is named, added to pasDest, and its kind.
// False if the index has no such symbol.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::GetSymbolLocations(const char* szKey, CArrayIDELocations* pasDest, uint8* puiKind)
{
	CCPPIndexSymbol*	pcSymbol;

	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbol(szKey);
	if (pcSymbol)
	{
		CopyLocations(pcSymbol, pasDest);
		*puiKind = (uint8)pcSymbol->meKind;
	}
	mcIndexMutex.UnlockShared();
	return pcSymbol != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The places the symbol szKey is declared or defined at (not those that
// only name it, which a much used one has thousands of), added to pasDest,
// and its kind.  False if the index has no such symbol.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::GetSymbolDeclarations(const char* szKey, CArrayIDELocations* pasDest, uint8* puiKind)
{
	CCPPIndexSymbol*	pcSymbol;
	size				i;

	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbol(szKey);
	if (pcSymbol)
	{
		for (i = 0; i < pcSymbol->NumLocations(); i++)
		{
			if (pcSymbol->GetLocation(i)->uiRole != CPPIR_Reference)
			{
				CopyLocation(pcSymbol->GetLocation(i), pasDest->Add());
			}
		}
		*puiKind = (uint8)pcSymbol->meKind;
	}
	mcIndexMutex.UnlockShared();
	return pcSymbol != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The kind (ECPPSymbolKind) of the symbol szKey, given to puiKind; false,
// and puiKind not changed, if the index has no symbol of that key.  Not its
// locations: GetSymbolLocations for those.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::GetSymbolKind(const char* szKey, uint8* puiKind)
{
	CCPPIndexSymbol*	pcSymbol;

	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbol(szKey);
	if (pcSymbol)
	{
		*puiKind = (uint8)pcSymbol->meKind;
	}
	mcIndexMutex.UnlockShared();
	return pcSymbol != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols with a declaration or a definition in one of the ranges,
// what is taken out with them: a class's members, an enum's enumerators,
// a function's parameters and locals.  Their keys are added to paszKeys,
// those not there already; the number added.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindSymbolsDeclaredIn(CArrayIDEFileRanges* pasRanges, CArrayChars* paszKeys)
{
	return FindSymbolsIn(pasRanges, paszKeys, false);
}


//////////////////////////////////////////////////////////////////////////
//
// The members of the class szClassKey declared in the ranges (its
// definition's, usually): of what FindSymbolsDeclaredIn finds there, those
// whose scope is the class itself, not a member's parameters and locals or
// a nested class's members.  Their keys are added to paszKeys, those not
// there already, in the index's order; the number added.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindMembersOf(const char* szClassKey, CArrayIDEFileRanges* pasRanges, CArrayChars* paszKeys)
{
	CArrayChars	aszFound;
	CChars		szScope;
	size		uiAdded;
	size		i;

	aszFound.Init();
	FindSymbolsIn(pasRanges, &aszFound, false);
	uiAdded = 0;
	szScope.Init();
	for (i = 0; i < aszFound.NumElements(); i++)
	{
		szScope.Clear();
		GetIDESymbolScope(aszFound.GetText(i), &szScope);
		if (szScope.Equals(szClassKey) && (paszKeys->GetIndex(aszFound.GetText(i)) == ARRAY_ELEMENT_NOT_FOUND))
		{
			paszKeys->Add(aszFound.GetText(i));
			uiAdded++;
		}
	}
	szScope.Kill();
	aszFound.Kill();
	return uiAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols named in one of the ranges without being declared there:
// what the text in them needs.  Their keys are added to paszKeys, those
// not there already; the number added.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindSymbolsUsedIn(CArrayIDEFileRanges* pasRanges, CArrayChars* paszKeys)
{
	return FindSymbolsIn(pasRanges, paszKeys, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The macros named in one of the ranges (their keys are "#" and the name),
// as FindSymbolsUsedIn has the rest.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindMacrosUsedIn(CArrayIDEFileRanges* pasRanges, CArrayChars* paszKeys)
{
	return FindSymbolsIn(pasRanges, paszKeys, true, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class szClass is szOf, or derives from it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::IsClassOrDerived(const char* szClass, const char* szOf)
{
	CArrayChars	aszBases;
	bool		bResult;

	if (StringCompare(szClass, szOf) == 0)
	{
		return true;
	}
	aszBases.Init();
	FindClassBases(szClass, true, &aszBases);
	bResult = aszBases.Contains(szOf);
	aszBases.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A class's base classes (all of them, however far up, or only those it
// names itself), their keys added to paszKeys nearest first; the number.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindClassBases(const char* szKey, bool bAll, CArrayChars* paszKeys)
{
	return FindClassRelatives(szKey, bAll, true, paszKeys);
}


//////////////////////////////////////////////////////////////////////////
//
// The classes that have a class as a base (all of them, however far
// down, or only those that name it), their keys added to paszKeys; the
// number.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindClassDerived(const char* szKey, bool bAll, CArrayChars* paszKeys)
{
	return FindClassRelatives(szKey, bAll, false, paszKeys);
}


//////////////////////////////////////////////////////////////////////////
//
// A class's bases (bBases) or the classes derived from it, all of them or
// only the nearest, their keys added to paszKeys (unless it has them)
// nearest first; the number (FindClassBases and
// FindClassDerived were this with a word changed).
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindClassRelatives(const char* szKey, bool bAll, bool bBases, CArrayChars* paszKeys)
{
	CCPPIndexSymbol*	pcSymbol;
	CArrayInt*			paiRelatives;
	size				uiFirst;
	size				uiNext;
	size				i;

	uiFirst = paszKeys->NumElements();
	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbol(szKey);
	uiNext = uiFirst;
	while (pcSymbol)
	{
		paiRelatives = bBases ? &pcSymbol->maiBases : &pcSymbol->maiDerived;
		for (i = 0; i < paiRelatives->NumElements(); i++)
		{
			paszKeys->AddIfUnique(mcIndex.GetSymbol((size)paiRelatives->GetValue(i))->mszKey.Text());
		}
		pcSymbol = (bAll && (uiNext < paszKeys->NumElements())) ? mcIndex.FindSymbol(paszKeys->GetText(uiNext)) : NULL;
		uiNext++;
	}
	mcIndexMutex.UnlockShared();
	return paszKeys->NumElements() - uiFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// The key and kind of the index's symbol iSymbol (a location's
// iContainer, say).  False if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::GetSymbolKey(int32 iSymbol, CChars* pszKey, uint8* puiKind)
{
	CCPPIndexSymbol*	pcSymbol;
	bool				bFound;

	mcIndexMutex.LockShared();
	bFound = (iSymbol >= 0) && ((size)iSymbol < mcIndex.NumSymbols());
	if (bFound)
	{
		pcSymbol = mcIndex.GetSymbol((size)iSymbol);
		pszKey->Set(pcSymbol->mszKey);
		*puiKind = (uint8)pcSymbol->meKind;
	}
	mcIndexMutex.UnlockShared();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The index's number for the symbol szKey (what GetSymbolLocation and a
// Go to item's data take), -1 if it hasn't it.  It is the symbol's for as
// long as the index isn't changed.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDECodeModel::FindSymbolIndex(const char* szKey)
{
	int32				iSymbol;

	//By the index's hash of its keys (before, each symbol was looked at in turn).
	mcIndexMutex.LockShared();
	iSymbol = mcIndex.FindSymbolIndex(szKey);
	mcIndexMutex.UnlockShared();
	return iSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// The solution's named namespaces' keys ("Geometry::Detail"), each once.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::FindNamespaces(CArrayChars* paszDest)
{
	CCPPIndexSymbol*	pcSymbol;
	size				i;

	mcIndexMutex.LockShared();
	for (i = 0; i < mcIndex.NumSymbols(); i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		if ((pcSymbol->meKind == CPPSK_Namespace) && !pcSymbol->mszKey.Contains('@'))
		{
			paszDest->AddIfUnique(pcSymbol->mszKey.Text());
		}
	}
	mcIndexMutex.UnlockShared();
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols declared or defined (or, bUsed, only named) in one of the
// ranges: the macros (bMacros), or all but those, which most of the
// refactorings that ask read from the text (CIDEConvertMacro).
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindSymbolsIn(CArrayIDEFileRanges* pasRanges, CArrayChars* paszKeys, bool bUsed, bool bMacros)
{
	CHashSetString<>	cKeys;
	CArrayInt			aiRangeFiles;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	SIDEFileRange*		psRange;
	size				i;
	size				j;
	size				k;
	size				uiAdded;
	bool				bIn;
	bool				bAdded;

	cKeys.Init();
	for (i = 0; i < paszKeys->NumElements(); i++)
	{
		cKeys.FindOrAddIndex(paszKeys->GetText(i));
	}

	mcIndexMutex.LockShared();
	//Each range's file as the index numbers it, -1 if the index hasn't the file.
	aiRangeFiles.Init();
	for (i = 0; i < pasRanges->NumElements(); i++)
	{
		aiRangeFiles.Add(mcIndex.FindFileIndex(pasRanges->Get(i)->szFileName.Text()));
	}

	uiAdded = 0;
	for (i = 0; i < mcIndex.NumSymbols(); i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		if ((pcSymbol->meKind == CPPSK_Macro) != bMacros)
		{
			continue;
		}
		bIn = false;
		for (j = 0; (j < pcSymbol->NumLocations()) && !bIn; j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole == CPPIR_Reference) != bUsed)
			{
				continue;
			}
			for (k = 0; (k < pasRanges->NumElements()) && !bIn; k++)
			{
				psRange = pasRanges->Get(k);
				if ((int)psLocation->uiFile != aiRangeFiles.GetValue(k))
				{
					continue;
				}
				bIn = !(ComesBeforeIDEPlace(psLocation->iLine, psLocation->iColumn, psRange->iLine, psRange->iColumn) ||
						!ComesBeforeIDEPlace(psLocation->iLine, psLocation->iColumn, psRange->iEndLine, psRange->iEndColumn));
			}
		}
		if (bIn)
		{
			cKeys.FindOrAddIndex(pcSymbol->mszKey.Text(), (size)pcSymbol->mszKey.Length(), &bAdded);
			if (bAdded)
			{
				paszKeys->Add(pcSymbol->mszKey.Text());
				uiAdded++;
			}
		}
	}
	aiRangeFiles.Kill();
	mcIndexMutex.UnlockShared();
	cKeys.Kill();
	return uiAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of the symbols paszKeys, named alone, is another in a
// function of the class szFrom: that class, or one it derives from,
// declares a member of the name.  For a class's member, only a class on
// the way to its own from szFrom does, and not by a function that
// overrides it.  The first found (pszKey), and the class (pszClass).
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::FindHiding(CArrayChars* paszKeys, const char* szFrom, CChars* pszKey, CChars* pszClass)
{
	CCPPIndexSymbol*	pcSymbol;
	CArrayInt			aiOverrides;
	CArrayChars			aszClasses;
	CArrayChars			aszBases;
	CArrayChars			aszScopes;
	CArrayChars			aszNames;
	CChars				szText;
	CChars				szOwn;
	const char*			szClass;
	const char*			szMember;
	size				uiLength;
	size				uiName;
	size				i;
	size				j;
	size				k;
	bool				bHidden;

	aszScopes.Init();
	aszNames.Init();
	for (i = 0; i < paszKeys->NumElements(); i++)
	{
		szText.Init();
		GetIDESymbolScope(paszKeys->GetText(i), &szText);
		aszScopes.Add(szText.Text());
		szText.Clear();
		GetIDESymbolName(paszKeys->GetText(i), &szText);
		aszNames.Add(szText.Text());
		szText.Kill();
	}
	aszClasses.Init();
	aszClasses.Add(szFrom);
	FindClassBases(szFrom, true, &aszClasses);
	bHidden = false;
	for (i = 0; (i < aszClasses.NumElements()) && !bHidden; i++)
	{
		szClass = aszClasses.GetText(i);
		uiLength = strlen(szClass);
		szOwn.Init();
		GetIDESymbolName(szClass, &szOwn);
		aszBases.Init();
		FindClassBases(szClass, true, &aszBases);
		mcIndexMutex.LockShared();
		for (j = 0; (j < mcIndex.NumSymbols()) && !bHidden; j++)
		{
			pcSymbol = mcIndex.GetSymbol(j);
			if ((pcSymbol->NumLocations() == 0) || (strncmp(pcSymbol->mszKey.Text(), szClass, uiLength) != 0) || (strncmp(&pcSymbol->mszKey.Text()[uiLength], "::", 2) != 0))
			{
				continue;
			}
			//The member's own name: nothing in it, or in one of its functions.
			szMember = &pcSymbol->mszKey.Text()[uiLength + 2];
			uiName = strcspn(szMember, "(:");
			if ((szMember[uiName] == ':') || strstr(&szMember[uiName], ")::"))
			{
				continue;
			}
			for (k = 0; (k < aszNames.NumElements()) && !bHidden; k++)
			{
				if (((size)aszNames.Get(k)->Length() != uiName) || (strncmp(szMember, aszNames.GetText(k), uiName) != 0) || (!aszScopes.Get(k)->Empty() && !aszBases.Contains(aszScopes.GetText(k))) ||
					aszNames.Get(k)->Equals(szOwn.Text()))
				{
					//Another name, one the class doesn't have from where it is declared, or the class's own (a constructor).
					continue;
				}
				aiOverrides.Init();
				if (mcIndex.FindSymbol(paszKeys->GetText(k)))
				{
					FindOverrides(mcIndex.FindSymbol(paszKeys->GetText(k)), &aiOverrides);
				}
				bHidden = (aiOverrides.Find((int)j) == ARRAY_ELEMENT_NOT_FOUND);
				aiOverrides.Kill();
				if (bHidden)
				{
					pszKey->Set(paszKeys->GetText(k));
					pszClass->Set(szClass);
				}
			}
		}
		mcIndexMutex.UnlockShared();
		aszBases.Kill();
		szOwn.Kill();
	}
	aszClasses.Kill();
	aszNames.Kill();
	aszScopes.Kill();
	return bHidden;
}


//////////////////////////////////////////////////////////////////////////
//
// The declarations and definitions of the member functions that override
// the virtual member function szKey in the classes derived from its
// class, added to pasDest: what is left overriding nothing if it is taken
// out.  The number of functions; 0 if it isn't virtual or nothing
// overrides it.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindOverriders(const char* szKey, CArrayIDELocations* pasDest)
{
	CCPPIndexSymbol*	pcSymbol;
	CCPPIndexSymbol*	pcClass;
	CCPPIndexSymbol*	pcOther;
	CCPPIndexSymbol*	pcOtherClass;
	CArrayInt			aiOverrides;
	CChars				szScope;
	CChars				szName;
	CChars				szParameters;
	size				i;
	size				j;
	size				uiOverriders;

	uiOverriders = 0;
	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbol(szKey);
	SplitIDESymbolKey(szKey, &szScope, &szName, &szParameters);
	pcClass = (pcSymbol && !szScope.Empty()) ? mcIndex.FindSymbol(szScope.Text()) : NULL;
	szParameters.Kill();
	szName.Kill();
	szScope.Kill();
	if (pcClass)
	{
		aiOverrides.Init();
		FindOverrides(pcSymbol, &aiOverrides);
		for (i = 0; i < aiOverrides.NumElements(); i++)
		{
			pcOther = mcIndex.GetSymbol((size)aiOverrides.GetValue(i));
			SplitIDESymbolKey(pcOther->mszKey.Text(), &szScope, &szName, &szParameters);
			pcOtherClass = szScope.Empty() ? NULL : mcIndex.FindSymbol(szScope.Text());
			szParameters.Kill();
			szName.Kill();
			szScope.Kill();
			if (pcOtherClass && (pcOtherClass != pcClass) && mcIndex.IsDerivedFrom(pcOtherClass, pcClass))
			{
				uiOverriders++;
				for (j = 0; j < pcOther->NumLocations(); j++)
				{
					if (pcOther->GetLocation(j)->uiRole != CPPIR_Reference)
					{
						CopyLocation(pcOther->GetLocation(j), pasDest->Add());
					}
				}
			}
		}
		aiOverrides.Kill();
	}
	mcIndexMutex.UnlockShared();
	return uiOverriders;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillIDETargets(CArrayIDETargets* pasTargets)
{
	size	i;

	for (i = 0; i < pasTargets->NumElements(); i++)
	{
		pasTargets->Get(i)->szKey.Kill();
		pasTargets->Get(i)->sLocation.szFileName.Kill();
	}
	pasTargets->Kill();
}


void KillIDECallRelations(CArrayIDECallRelations* pasRelations)
{
	SIDECallRelation*	psRelation;
	size				i;

	for (i = 0; i < pasRelations->NumElements(); i++)
	{
		psRelation = pasRelations->Get(i);
		KillIDELocations(&psRelation->asCalls);
		psRelation->sPlace.szFileName.Kill();
		psRelation->szKey.Kill();
	}
	pasRelations->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A call (psCall) noted against the function iFunction, the index's, in
// pasDest: the function is added, with where it is, the first time, and its
// place in pasDest kept in pcRelations.  Called with the index locked.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::AddCall(int iFunction, SCPPIndexLocation* psCall, CMapIntInt* pcRelations, CArrayIDECallRelations* pasDest)
{
	CCPPIndexSymbol*	pcFunction;
	SIDECallRelation*	psRelation;
	SCPPIndexLocation*	psPlace;
	int*				piRelation;

	piRelation = pcRelations->Get(iFunction);
	if (piRelation)
	{
		psRelation = pasDest->Get((size)*piRelation);
	}
	else
	{
		pcFunction = mcIndex.GetSymbol((size)iFunction);
		pcRelations->Put(iFunction, (int)pasDest->NumElements());
		psRelation = pasDest->Add();
		psRelation->szKey.Init(pcFunction->mszKey);
		psRelation->uiKind = (uint8)pcFunction->meKind;
		psRelation->asCalls.Init();
		psPlace = GetIDESymbolPlace(pcFunction);
		if (psPlace)
		{
			CopyLocation(psPlace, &psRelation->sPlace);
		}
		else
		{
			psRelation->sPlace.Init();
		}
	}
	CopyLocation(psCall, psRelation->asCalls.Add());
}


static void IDEAnalysisJob(void* pvData)
{
	((CIDECodeModel*)pvData)->RunAnalysisThread();
}


//////////////////////////////////////////////////////////////////////////
//
// On the UI thread: the Analyse command's checks started on their own
// thread (RunAnalysisThread) over the index (pcAnalysis made on
// GetIndex), told the units under its root whose last parse had errors
// and the programs' files.  pcAnalysis is the caller's, and is left alone
// until the run has ended (IsAnalysing); its texts are copies, as nothing
// of the UI's may be read from the run's thread.  The project items' map
// is made here, so the run only reads it.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::StartAnalysis(CAnalysis* pcAnalysis)
{
	CArrayChars	aszUnparsed;
	CArrayChars	aszPrograms;
	size		i;

	aszUnparsed.Init();
	GetUnparsedUnits(&aszUnparsed);
	for (i = 0; i < aszUnparsed.NumElements(); i++)
	{
		if (pcAnalysis->IsAnalysed(aszUnparsed.GetText(i)))
		{
			pcAnalysis->AddUnparsed(aszUnparsed.GetText(i));
		}
	}
	aszUnparsed.Kill();
	aszPrograms.Init();
	GetProgramFiles(&aszPrograms);
	for (i = 0; i < aszPrograms.NumElements(); i++)
	{
		pcAnalysis->AddProgramFile(aszPrograms.GetText(i));
	}
	aszPrograms.Kill();
	FindProjectFiles();

	if (!mbAnalysisThread)
	{
		mcAnalysisThread.Init(1);
		mbAnalysisThread = true;
	}
	mcAnalysisMutex.Lock();
	mpcAnalysis = pcAnalysis;
	miAnalysisRunDelay = miAnalysisDelay;
	mbAnalysing = true;
	mcAnalysisMutex.Unlock();
	miAnalysisDelay = 0;
	mcAnalysisThread.Run(&IDEAnalysisJob, this);
}


//////////////////////////////////////////////////////////////////////////
//
// On the analysis thread: the run, the index held shared, so the UI's
// queries go on beside it and a write into the index (the edits thread's
// merge) waits for it to end.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::RunAnalysisThread(void)
{
	int64		iStart;
	CAnalysis*	pcAnalysis;
	int			iDelay;

	mcAnalysisMutex.Lock();
	pcAnalysis = mpcAnalysis;
	iDelay = miAnalysisRunDelay;
	mcAnalysisMutex.Unlock();

	mcIndexMutex.LockShared();
	if (iDelay > 0)
	{
		iStart = GetDebugTickCount();
		while (!pcAnalysis->IsCancelled() && (GetDebugTickCount() - iStart < iDelay))
		{
			ThreadSleep(10);
		}
	}
	pcAnalysis->Run();
	mcIndexMutex.UnlockShared();

	mcAnalysisMutex.Lock();
	mbAnalysing = false;
	mcAnalysisEnded.WakeAll();
	mcAnalysisMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an analysis started is still running: its findings are the
// caller's to take once it isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::IsAnalysing(void)
{
	bool	bAnalysing;

	mcAnalysisMutex.Lock();
	bAnalysing = mbAnalysing;
	mcAnalysisMutex.Unlock();
	return bAnalysing;
}


//////////////////////////////////////////////////////////////////////////
//
// On the UI thread: a running analysis stops at its next check, or inside
// a long one, and is waited for.  Its findings are partial: don't print
// them.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::CancelAnalysis(void)
{
	mcAnalysisMutex.Lock();
	if (mbAnalysing)
	{
		mpcAnalysis->Cancel();
	}
	mcAnalysisMutex.Unlock();
	WaitForAnalysis();
}


//////////////////////////////////////////////////////////////////////////
//
// On the UI thread: returns once the analysis thread has finished.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::WaitForAnalysis(void)
{
	if (mbAnalysisThread)
	{
		mcAnalysisThread.Wait();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// On the edits thread, before it writes into the index: returns once no
// analysis runs.  No edit is given to be indexed while one runs
// (CIDEEditedFiles::GiveEditedTabs), so this waits only for one given just
// before.  Waiting for the index's mutex instead would hold up the UI's
// queries too, as a writer waiting keeps later readers out.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::WaitForAnalysisEnd(void)
{
	mcAnalysisMutex.Lock();
	while (mbAnalysing)
	{
		mcAnalysisEnded.Wait(&mcAnalysisMutex);
	}
	mcAnalysisMutex.Unlock();
}


void CIDECodeModel::SetAnalysisDelay(int iMilliseconds) { miAnalysisDelay = iMilliseconds; }  //The next run's, for checking.


//////////////////////////////////////////////////////////////////////////
//
// The functions that call the function szKey, added to pasDest: see below.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindCallers(const char* szKey, CArrayIDECallRelations* pasDest)
{
	CArrayChars	aszKeys;
	size		uiCallers;

	aszKeys.Init();
	aszKeys.Add(szKey);
	uiCallers = FindCallers(&aszKeys, pasDest);
	aszKeys.Kill();
	return uiCallers;
}


//////////////////////////////////////////////////////////////////////////
//
// The functions that call one of the functions with the keys, added to
// pasDest in the order the index has their calls, each once with its calls
// of them: the functions' places that are calls, by the function each is
// in.  A call outside any function (a variable's initialiser) has no
// caller.  The number added.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindCallers(CArrayChars* paszKeys, CArrayIDECallRelations* pasDest)
{
	CMapIntInt			cRelations;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				uiBefore;
	size				i;
	size				j;

	uiBefore = pasDest->NumElements();
	cRelations.Init();
	mcIndexMutex.LockShared();
	for (i = 0; i < paszKeys->NumElements(); i++)
	{
		pcSymbol = mcIndex.FindSymbol(paszKeys->GetText(i));
		for (j = 0; pcSymbol && (j < pcSymbol->NumLocations()); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage == CPPUT_Call) && (psLocation->iContainer >= 0) && ((size)psLocation->iContainer < mcIndex.NumSymbols()) &&
				IsCPPFunctionKind(mcIndex.GetSymbol((size)psLocation->iContainer)->meKind))
			{
				AddCall(psLocation->iContainer, psLocation, &cRelations, pasDest);
			}
		}
	}
	mcIndexMutex.UnlockShared();
	cRelations.Kill();
	return pasDest->NumElements() - uiBefore;
}


//////////////////////////////////////////////////////////////////////////
//
// The functions the function szKey calls, added to pasDest: see below.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindCallees(const char* szKey, CArrayIDECallRelations* pasDest)
{
	CArrayChars	aszKeys;
	size		uiCallees;

	aszKeys.Init();
	aszKeys.Add(szKey);
	uiCallees = FindCallees(&aszKeys, pasDest);
	aszKeys.Kill();
	return uiCallees;
}


//////////////////////////////////////////////////////////////////////////
//
// The functions the functions with the keys call, added to pasDest, each
// once with its calls from them: every function's places that are calls
// inside one of them.  The index keeps places by symbol, not by where they
// are, so every function's places are looked through, once for all the keys.
// The number added.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindCallees(CArrayChars* paszKeys, CArrayIDECallRelations* pasDest)
{
	CMapIntInt			cRelations;
	CArrayInt			aiFunctions;
	CCPPIndexSymbol*	pcCallee;
	SCPPIndexLocation*	psLocation;
	size				uiBefore;
	size				i;
	size				j;
	int					iFunction;

	uiBefore = pasDest->NumElements();
	cRelations.Init();
	aiFunctions.Init();
	mcIndexMutex.LockShared();
	for (i = 0; i < paszKeys->NumElements(); i++)
	{
		iFunction = mcIndex.FindSymbolIndex(paszKeys->GetText(i));
		if (iFunction >= 0)
		{
			aiFunctions.Add(iFunction);
		}
	}
	for (i = 0; (aiFunctions.NumElements() > 0) && (i < mcIndex.NumSymbols()); i++)
	{
		pcCallee = mcIndex.GetSymbol(i);
		if (!IsCPPFunctionKind(pcCallee->meKind))
		{
			continue;
		}
		for (j = 0; j < pcCallee->NumLocations(); j++)
		{
			psLocation = pcCallee->GetLocation(j);
			if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage == CPPUT_Call) && (aiFunctions.Find(psLocation->iContainer) != ARRAY_ELEMENT_NOT_FOUND))
			{
				AddCall((int)i, psLocation, &cRelations, pasDest);
			}
		}
	}
	mcIndexMutex.UnlockShared();
	aiFunctions.Kill();
	cRelations.Kill();
	return pasDest->NumElements() - uiBefore;
}


//////////////////////////////////////////////////////////////////////////
//
// pcSymbol added to pasDest with the place a "go to" goes to (its
// definition, or else its declaration).  False, and it isn't added, if it
// is only used.  Called with the index locked.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::AddTarget(CCPPIndexSymbol* pcSymbol, CArrayIDETargets* pasDest)
{
	SCPPIndexLocation*	psLocation;
	SIDETarget*			psTarget;

	psLocation = GetIDESymbolPlace(pcSymbol);
	if (psLocation == NULL)
	{
		return false;
	}
	psTarget = pasDest->Add();
	psTarget->szKey.Init(pcSymbol->mszKey);
	psTarget->uiKind = (uint8)pcSymbol->meKind;
	CopyLocation(psLocation, &psTarget->sLocation);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The class a member's key is scoped by (CVat of CVat::Fill(int)), NULL
// if it has no scope or its scope isn't a class the index has.  Called
// with the index locked.
//
//////////////////////////////////////////////////////////////////////////
CCPPIndexSymbol* CIDECodeModel::FindScopeClass(const char* szKey)
{
	CCPPIndexSymbol*	pcClass;
	CChars				szScope;
	CChars				szName;
	CChars				szParameters;

	SplitIDESymbolKey(szKey, &szScope, &szName, &szParameters);
	pcClass = szScope.Empty() ? NULL : mcIndex.FindSymbol(szScope.Text());
	szParameters.Kill();
	szName.Kill();
	szScope.Kill();
	if (pcClass && !IsCPPClassKind(pcClass->meKind))
	{
		pcClass = NULL;
	}
	return pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol szKey added to pasDest as somewhere to go: its definition,
// or else its declaration.  False if the index hasn't it, or only its
// uses.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::FindTarget(const char* szKey, CArrayIDETargets* pasDest)
{
	CCPPIndexSymbol*	pcSymbol;
	bool				bFound;

	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbol(szKey);
	bFound = pcSymbol && AddTarget(pcSymbol, pasDest);
	mcIndexMutex.UnlockShared();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// One side of the ring diagram of the class szKey (CClassRings::Build,
// without its key) in pcDest, not laid out: what the class explorer's
// popup shows.  The class links are made again first if the index has
// changed since they were.  False if szKey is no class of the
// solutions' own files.  Asked on the UI thread only.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::BuildClassDiagram(const char* szKey, EClassRingSide eSide, CDiagramFonts* pcFonts, CDiagram* pcDest)
{
	int32	iClass;
	bool	bBuilt;

	mcIndexMutex.LockShared();
	if (!mbClassRelations || (muiClassChanges != GetIndexChanges()))
	{
		if (mbClassRelations)
		{
			mcClassRings.Kill();
			mcClassRelations.Kill();
		}
		mcClassRelations.Init();
		mcClassRelations.Run(this);
		mcClassRings.Init(&mcClassRelations);
		mbClassRelations = true;
		muiClassChanges = GetIndexChanges();
	}
	iClass = mcClassRelations.FindClass(szKey);
	bBuilt = false;
	if (iClass >= 0)
	{
		bBuilt = mcClassRings.Build(iClass, eSide, false, pcFonts, pcDest);
	}
	mcIndexMutex.UnlockShared();
	return bBuilt;
}


//////////////////////////////////////////////////////////////////////////
//
// The classes over pcClass (bBases) or under it, however far, a level at
// a time, nearest first, by index into paiDest (not pcClass itself, or
// any twice).  NULL has none.  Call it with the index's mutex held.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::FindClassClosure(CCPPIndexSymbol* pcClass, bool bBases, CArrayInt* paiDest)
{
	CArrayInt*	paiNext;
	size		uiNext;
	size		i;
	int			iClass;

	uiNext = 0;
	while (pcClass)
	{
		paiNext = bBases ? &pcClass->maiBases : &pcClass->maiDerived;
		for (i = 0; i < paiNext->NumElements(); i++)
		{
			iClass = paiNext->GetValue(i);
			if (paiDest->Find(iClass) == ARRAY_ELEMENT_NOT_FOUND)
			{
				paiDest->Add(iClass);
			}
		}
		pcClass = (uiNext < paiDest->NumElements()) ? mcIndex.GetSymbol((size)paiDest->GetValue(uiNext)) : NULL;
		uiNext++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The functions of paiOverrides (pcFunction's family) in each class of
// paiClasses, in its order, added to pasDest (not pcFunction).  Call it
// with the index's mutex held (Go to Implementation and
// Super Method each had this and the walk above).
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::AddOverridesIn(CCPPIndexSymbol* pcFunction, CArrayInt* paiOverrides, CArrayInt* paiClasses, CArrayIDETargets* pasDest)
{
	CCPPIndexSymbol*	pcClass;
	CCPPIndexSymbol*	pcOther;
	size				i;
	size				j;

	for (i = 0; i < paiClasses->NumElements(); i++)
	{
		pcClass = mcIndex.GetSymbol((size)paiClasses->GetValue(i));
		for (j = 0; j < paiOverrides->NumElements(); j++)
		{
			pcOther = mcIndex.GetSymbol((size)paiOverrides->GetValue(j));
			if ((pcOther != pcFunction) && (FindScopeClass(pcOther->mszKey.Text()) == pcClass))
			{
				AddTarget(pcOther, pasDest);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What IntelliJ's Go to Implementation goes to from szKey, added to
// pasDest; how many.  For a virtual member function, the functions that
// override it in the classes derived from its class, the nearest classes
// first.  For a class, the classes derived from it, however far down,
// nearest first.  For a function nothing overrides, its own definition
// (its implementation, seen from its declaration).
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindImplementations(const char* szKey, CArrayIDETargets* pasDest)
{
	CCPPIndexSymbol*	pcSymbol;
	CCPPIndexSymbol*	pcClass;
	CArrayInt			aiOverrides;
	CArrayInt			aiClasses;
	size				uiFirst;
	size				i;

	uiFirst = pasDest->NumElements();
	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbol(szKey);
	if (pcSymbol && (IsCPPClassKind(pcSymbol->meKind) || (pcSymbol->meKind == CPPSK_Function)))
	{
		//The classes under the symbol's class (or under it, if it is one), a level at a time.
		pcClass = (pcSymbol->meKind == CPPSK_Function) ? FindScopeClass(szKey) : pcSymbol;
		aiClasses.Init();
		FindClassClosure(pcClass, false, &aiClasses);
		if (pcSymbol->meKind == CPPSK_Function)
		{
			aiOverrides.Init();
			FindOverrides(pcSymbol, &aiOverrides);
			AddOverridesIn(pcSymbol, &aiOverrides, &aiClasses, pasDest);
			aiOverrides.Kill();
		}
		else
		{
			for (i = 0; i < aiClasses.NumElements(); i++)
			{
				AddTarget(mcIndex.GetSymbol((size)aiClasses.GetValue(i)), pasDest);
			}
		}
		aiClasses.Kill();

		if ((pasDest->NumElements() == uiFirst) && (pcSymbol->meKind == CPPSK_Function) && pcSymbol->GetDefinition())
		{
			AddTarget(pcSymbol, pasDest);
		}
	}
	mcIndexMutex.UnlockShared();
	return pasDest->NumElements() - uiFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// What IntelliJ's Go to Super Method goes to from szKey, added to
// pasDest; how many.  For a member function, the functions it overrides
// in its class's base classes, the nearest classes first.  For a class,
// the base classes it names.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindSuperMethods(const char* szKey, CArrayIDETargets* pasDest)
{
	CCPPIndexSymbol*	pcSymbol;
	CArrayInt			aiOverrides;
	CArrayInt			aiClasses;
	size				uiFirst;
	size				i;

	uiFirst = pasDest->NumElements();
	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbol(szKey);
	if (pcSymbol && (IsCPPClassKind(pcSymbol->meKind)))
	{
		for (i = 0; i < pcSymbol->maiBases.NumElements(); i++)
		{
			AddTarget(mcIndex.GetSymbol((size)pcSymbol->maiBases.GetValue(i)), pasDest);
		}
	}
	else if (pcSymbol && (pcSymbol->meKind == CPPSK_Function))
	{
		//The classes over the function's class, a level at a time.
		aiClasses.Init();
		FindClassClosure(FindScopeClass(szKey), true, &aiClasses);
		aiOverrides.Init();
		FindOverrides(pcSymbol, &aiOverrides);
		AddOverridesIn(pcSymbol, &aiOverrides, &aiClasses, pasDest);
		aiOverrides.Kill();
		aiClasses.Kill();
	}
	mcIndexMutex.UnlockShared();
	return pasDest->NumElements() - uiFirst;
}


//A function FindSiblingFunctions gives: where the file declares it and where it is defined.
struct SIDESiblingFunction
{
	SIDELocation	sDeclared;
	//noinspection LockConsistency: an array of these is a local of one call.
	SIDELocation	sDefined;
};
typedef CArrayTemplate<SIDESiblingFunction>	CArrayIDESiblingFunctions;


//A function FindUsingFunctions gives: the symbol and its first declaration.
struct SIDEUsingFunction
{
	SCPPIndexLocation*	psFirst;
	int32				iSymbol;
};
typedef CArrayTemplate<SIDEUsingFunction>	CArrayIDEUsingFunctions;


//////////////////////////////////////////////////////////////////////////
//
// Two sibling functions by where the file declares them.
//
//////////////////////////////////////////////////////////////////////////
static int CompareIDESiblingFunctions(const void* pvLeft, const void* pvRight)
{
	SIDELocation*	psLeft;
	SIDELocation*	psRight;

	psLeft = &((SIDESiblingFunction*)pvLeft)->sDeclared;
	psRight = &((SIDESiblingFunction*)pvRight)->sDeclared;
	if (ComesBeforeIDEPlace(psLeft->iLine, psLeft->iColumn, psRight->iLine, psRight->iColumn))
	{
		return -1;
	}
	return ComesBeforeIDEPlace(psRight->iLine, psRight->iColumn, psLeft->iLine, psLeft->iColumn) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Two functions by where they are first declared: by file (the index's
// order), then place.
//
//////////////////////////////////////////////////////////////////////////
static int CompareIDEUsingFunctions(const void* pvLeft, const void* pvRight)
{
	SCPPIndexLocation*	psLeft;
	SCPPIndexLocation*	psRight;

	psLeft = ((SIDEUsingFunction*)pvLeft)->psFirst;
	psRight = ((SIDEUsingFunction*)pvRight)->psFirst;
	if (psLeft->uiFile != psRight->uiFile)
	{
		return (psLeft->uiFile < psRight->uiFile) ? -1 : 1;
	}
	if (ComesBeforeIDEPlace(psLeft->iLine, psLeft->iColumn, psRight->iLine, psRight->iColumn))
	{
		return -1;
	}
	return ComesBeforeIDEPlace(psRight->iLine, psRight->iColumn, psLeft->iLine, psLeft->iColumn) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The functions declared beside the function szKey in szFileName: those
// of its scope (its class's members; with no scope, the functions outside
// any) that the file declares, in the order it declares them.  Each one's
// place there is added to pasDeclared and, to pasDefined, where it is
// defined outside its class (a line of -1 if it isn't: it is defined in
// the class, or nowhere).  A function that isn't a class's and is defined
// where the file declares it is defined there.  The number of them.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindSiblingFunctions(const char* szKey, const char* szFileName, CArrayIDELocations* pasDeclared, CArrayIDELocations* pasDefined)
{
	CCPPIndexSymbol*	pcSymbol;
	CCPPIndexSymbol*	pcScope;
	SCPPIndexLocation*	psLocation;
	SCPPIndexLocation*	psDeclared;
	SCPPIndexLocation*	psDefined;
	CArrayIDESiblingFunctions	asFound;
	SIDESiblingFunction*		psFound;
	CChars				szScope;
	CChars				szName;
	CChars				szParameters;
	CChars				szOtherScope;
	size				i;
	size				j;
	size				uiFile;
	size				uiFirst;
	int					iFile;
	bool				bSame;
	bool				bInClass;

	SplitIDESymbolKey(szKey, &szScope, &szName, &szParameters);
	szName.Kill();
	szParameters.Kill();
	uiFirst = pasDeclared->NumElements();
	asFound.Init();

	mcIndexMutex.LockShared();
	pcScope = szScope.Empty() ? NULL : mcIndex.FindSymbol(szScope.Text());
	bInClass = pcScope && (IsCPPClassKind(pcScope->meKind));
	iFile = mcIndex.FindFileIndex(szFileName);
	uiFile = (iFile < 0) ? MAX_SIZE : (size)iFile;
	for (i = 0; (uiFile != MAX_SIZE) && (i < mcIndex.NumSymbols()); i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind))
		{
			continue;
		}
		psDeclared = NULL;
		psDefined = NULL;
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if (psLocation->uiRole == CPPIR_Reference)
			{
				continue;
			}
			if ((psLocation->uiFile == uiFile) && !psDeclared)
			{
				psDeclared = psLocation;
			}
			else if ((psLocation->uiRole == CPPIR_Definition) && !psDefined)
			{
				psDefined = psLocation;
			}
		}
		if (!psDeclared)
		{
			continue;
		}
		if (!psDefined && !bInClass && (psDeclared->uiRole == CPPIR_Definition))
		{
			psDefined = psDeclared;
		}
		SplitIDESymbolKey(pcSymbol->mszKey.Text(), &szOtherScope, &szName, &szParameters);
		bSame = szOtherScope.Equals(szScope.Text());
		szParameters.Kill();
		szName.Kill();
		szOtherScope.Kill();
		if (!bSame)
		{
			continue;
		}

		psFound = asFound.Add();
		CopyLocation(psDeclared, &psFound->sDeclared);
		if (psDefined)
		{
			CopyLocation(psDefined, &psFound->sDefined);
		}
		else
		{
			psFound->sDefined = psFound->sDeclared;
			psFound->sDefined.szFileName.Init();
			psFound->sDefined.iLine = -1;
		}
	}
	mcIndexMutex.UnlockShared();
	//In the file's order; those at one place in the order found.  Each one's locations are moved to the two arrays.
	asFound.TimSort(&CompareIDESiblingFunctions);
	for (i = 0; i < asFound.NumElements(); i++)
	{
		pasDeclared->Add(&asFound.Get(i)->sDeclared);
		pasDefined->Add(&asFound.Get(i)->sDefined);
	}
	asFound.Kill();
	szScope.Kill();
	return pasDeclared->NumElements() - uiFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// The functions a using-declaration in the class of the function szKey
// brings in with szKey's name ("using CBase::Set;" in CDerived for
// CDerived::Set(float) gives every CBase::Set): their keys added to
// paszDest, each base's in the order it declares them.  The number of
// them.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindUsingFunctions(const char* szKey, CArrayChars* paszDest)
{
	CCPPIndexSymbol*		pcSymbol;
	CCPPIndexSymbol*		pcOther;
	SCPPIndexLocation*		psLocation;
	SCPPIndexLocation*		psFirst;
	CArrayChars				aszScopes;
	CArrayIDEUsingFunctions	asFunctions;
	SIDEUsingFunction*		psFunction;
	CChars					szScope;
	CChars					szName;
	CChars					szParameters;
	CChars					szOtherScope;
	CChars					szOtherName;
	int32					iClass;
	size					i;
	size					j;
	size					uiFirst;
	bool					bUsed;

	SplitIDESymbolKey(szKey, &szScope, &szName, &szParameters);
	szParameters.Kill();
	uiFirst = paszDest->NumElements();
	aszScopes.Init();

	mcIndexMutex.LockShared();
	iClass = szScope.Empty() ? -1 : mcIndex.FindSymbolIndex(szScope.Text());
	if ((iClass >= 0) && !IsCPPClassKind(mcIndex.GetSymbol(iClass)->meKind))
	{
		iClass = -1;
	}

	//The scopes the class's using-declarations of the name name.
	for (i = 0; (iClass >= 0) && (i < mcIndex.NumSymbols()); i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind))
		{
			continue;
		}
		bUsed = false;
		for (j = 0; (j < pcSymbol->NumLocations()) && !bUsed; j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			bUsed = (psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage == CPPUT_Alias) && (psLocation->iContainer == iClass);
		}
		if (!bUsed)
		{
			continue;
		}
		SplitIDESymbolKey(pcSymbol->mszKey.Text(), &szOtherScope, &szOtherName, &szParameters);
		if (szOtherName.Equals(szName) && !szOtherScope.Equals(szScope) && !aszScopes.Contains(szOtherScope.Text()))
		{
			aszScopes.Add(szOtherScope.Text());
		}
		szParameters.Kill();
		szOtherName.Kill();
		szOtherScope.Kill();
	}

	//Every function of the name in those scopes, in the order they are declared.
	asFunctions.Init();
	for (i = 0; (aszScopes.NumElements() > 0) && (i < mcIndex.NumSymbols()); i++)
	{
		pcOther = mcIndex.GetSymbol(i);
		if (!IsCPPFunctionKind(pcOther->meKind))
		{
			continue;
		}
		SplitIDESymbolKey(pcOther->mszKey.Text(), &szOtherScope, &szOtherName, &szParameters);
		bUsed = szOtherName.Equals(szName) && aszScopes.Contains(szOtherScope.Text());
		szParameters.Kill();
		szOtherName.Kill();
		szOtherScope.Kill();
		if (!bUsed)
		{
			continue;
		}
		psFirst = NULL;
		for (j = 0; (j < pcOther->NumLocations()) && !psFirst; j++)
		{
			psLocation = pcOther->GetLocation(j);
			if (psLocation->uiRole != CPPIR_Reference)
			{
				psFirst = psLocation;
			}
		}
		if (!psFirst)
		{
			continue;
		}
		psFunction = asFunctions.Add();
		psFunction->psFirst = psFirst;
		psFunction->iSymbol = (int32)i;
	}
	//Those declared at one place in the index's order.
	asFunctions.TimSort(&CompareIDEUsingFunctions);
	for (i = 0; i < asFunctions.NumElements(); i++)
	{
		paszDest->Add(mcIndex.GetSymbol(asFunctions.Get(i)->iSymbol)->mszKey.Text());
	}
	mcIndexMutex.UnlockShared();

	asFunctions.Kill();
	aszScopes.Kill();
	szName.Kill();
	szScope.Kill();
	return paszDest->NumElements() - uiFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szKey is a class's key (a struct's or a union's too).
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::IsClassKey(const char* szKey)
{
	CCPPIndexSymbol*	pcSymbol;
	bool				bClass;

	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbol(szKey);
	bClass = pcSymbol && IsCPPClassKind(pcSymbol->meKind);
	mcIndexMutex.UnlockShared();
	return bClass;
}


//////////////////////////////////////////////////////////////////////////
//
// The files the class szClass is declared or defined in, and its members
// and the classes in it: each added to paszDest once, in the index's
// order of files.  The number added.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindClassFiles(const char* szClass, CArrayChars* paszDest)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	CArrayInt			aiFiles;
	CChars				szInside;
	size				uiFirst;
	size				i;
	size				j;

	uiFirst = paszDest->NumElements();
	szInside.Init(szClass);
	szInside.Append("::");
	aiFiles.Init();
	mcIndexMutex.LockShared();
	for (i = 0; i < mcIndex.NumSymbols(); i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		if (!pcSymbol->mszKey.Equals(szClass) && !pcSymbol->mszKey.StartsWith(szInside.Text()))
		{
			continue;
		}
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole != CPPIR_Reference) && (aiFiles.Find((int)psLocation->uiFile) == ARRAY_ELEMENT_NOT_FOUND))
			{
				aiFiles.Add((int)psLocation->uiFile);
			}
		}
	}
	aiFiles.QuickSort();
	for (i = 0; i < aiFiles.NumElements(); i++)
	{
		paszDest->Add(mcIndex.GetFileName((size)aiFiles.GetValue(i)));
	}
	mcIndexMutex.UnlockShared();
	aiFiles.Kill();
	szInside.Kill();
	return paszDest->NumElements() - uiFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// How hand written assembly's labels name the symbol szKey, in psDest
// (its key, name, scope, assembly kind and overloads: what
// FindIDEAssemblyEdits is asked with).  False if there is no such symbol.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::FindAssemblyTarget(const char* szKey, SIDERenameTarget* psDest)
{
	CCPPIndexSymbol*	pcSymbol;

	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbol(szKey);
	if (pcSymbol)
	{
		psDest->szKey.Set(pcSymbol->mszKey);
		psDest->szName.Clear();
		GetIDESymbolName(pcSymbol->mszKey.Text(), &psDest->szName);
		FindAssemblyRename(pcSymbol, psDest);
	}
	mcIndexMutex.UnlockShared();
	return pcSymbol != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The functions whose bodies are the same as a function's but for their
// locals' names, its own key first (CDuplicatedCode::FindSameBodies): none
// if no other's is.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindSameBodies(const char* szKey, CArrayChars* paszKeys)
{
	mcIndexMutex.LockShared();
	CDuplicatedCode::FindSameBodies(&mcIndex, szKey, paszKeys);
	mcIndexMutex.UnlockShared();
	return paszKeys->NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Where each of a DuplicatedCode finding's runs of statements is now
// (CDuplicatedCode::FindFixRuns): a range each, of no file (empty) for one
// that isn't there any more.  How many are.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindFixRuns(CArrayChars* paszKeys, CArrayChars* paszStatements, CArrayIDEFileRanges* pasDest)
{
	CArrayDuplicateRuns	asRuns;
	SDuplicateRun*		psRun;
	size				uiFound;
	size				i;

	asRuns.Init();
	mcIndexMutex.LockShared();
	uiFound = CDuplicatedCode::FindFixRuns(&mcIndex, paszKeys, paszStatements, &asRuns);
	for (i = 0; i < asRuns.NumElements(); i++)
	{
		psRun = asRuns.Get(i);
		if (psRun->iFile == -1)
		{
			pasDest->Add()->Init("", 0, 0, 0, 0);
		}
		else
		{
			pasDest->Add()->Init(mcIndex.GetFileName((size)psRun->iFile), psRun->iLine, psRun->iColumn, psRun->iEndLine, psRun->iEndColumn);
		}
	}
	mcIndexMutex.UnlockShared();
	asRuns.Kill();
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the index has a symbol with szKey, a rename's new name say.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::HasSymbol(const char* szKey)
{
	bool				bFound;
	CCPPIndexSymbol*	pcSymbol;

	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbol(szKey);
	bFound = (pcSymbol != NULL) && (pcSymbol->NumLocations() > 0);
	mcIndexMutex.UnlockShared();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class szClassKey declares a constructor.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::HasConstructor(const char* szClassKey)
{
	CCPPIndexSymbol*	pcSymbol;
	CChars				szStart;
	CChars				szName;
	size				i;
	bool				bFound;

	szName.Init();
	GetIDESymbolName(szClassKey, &szName);
	szStart.Init(szClassKey);
	szStart.Append("::")->Append(szName)->Append('(');
	bFound = false;
	mcIndexMutex.LockShared();
	for (i = 0; (i < mcIndex.NumSymbols()) && !bFound; i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		bFound = IsCPPFunctionKind(pcSymbol->meKind) && (pcSymbol->NumLocations() > 0) && pcSymbol->mszKey.StartsWith(szStart.Text());
	}
	mcIndexMutex.UnlockShared();
	szStart.Kill();
	szName.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class szClassKey has a destructor, its own or a base's.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: a question asked of the index with it locked, as HasSymbol asks its own.
bool CIDECodeModel::HasDestructor(const char* szClassKey)
{
	CCPPIndexSymbol*	pcSymbol;
	bool				bFound;

	mcIndexMutex.LockShared();
	pcSymbol = mcIndex.FindSymbol(szClassKey);
	bFound = (pcSymbol != NULL) && CVariableTypes::HasDestructor(&mcIndex, pcSymbol);
	mcIndexMutex.UnlockShared();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The local variables named szName that the function szFunctionKey declares
// in szFileName, their keys (each its place, "@file:line:column:name") added
// to paszKeys: more than one where blocks of it each have their own.  How
// many.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindLocals(const char* szFunctionKey, const char* szFileName, const char* szName, CArrayChars* paszKeys)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	CChars				szEnd;
	int					iFunction;
	int					iFile;
	size				i;
	size				uiAdded;

	szEnd.Init(":");
	szEnd.Append(szName);
	uiAdded = 0;
	mcIndexMutex.LockShared();
	iFunction = mcIndex.FindSymbolIndex(szFunctionKey);
	iFile = mcIndex.FindFileIndex(szFileName);
	for (i = 0; (i < mcIndex.NumSymbols()) && (iFunction >= 0) && (iFile >= 0); i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		if ((pcSymbol->meKind != CPPSK_Variable) || (pcSymbol->mszKey.Text()[0] != '@') || !pcSymbol->mszKey.EndsWith(szEnd.Text()))
		{
			continue;
		}
		psLocation = pcSymbol->GetDeclarationOrDefinition();
		if (psLocation && (psLocation->iContainer == iFunction) && ((int)psLocation->uiFile == iFile))
		{
			paszKeys->Add(pcSymbol->mszKey.Text());
			uiAdded++;
		}
	}
	mcIndexMutex.UnlockShared();
	szEnd.Kill();
	return uiAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a label is declared: its labelled statement, its one place that
// isn't a goto.
//
//////////////////////////////////////////////////////////////////////////
static SCPPIndexLocation* GetIDELabelPlace(CCPPIndexSymbol* pcLabel)
{
	size	i;

	for (i = 0; i < pcLabel->NumLocations(); i++)
	{
		if (pcLabel->GetLocation(i)->uiRole != CPPIR_Reference)
		{
			return pcLabel->GetLocation(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szKey is a goto label and another label of its function is
// called szName, which renaming it to szName would make two of
// ([stmt.label] 1).  Labels are compared by the function definition their
// declarations are in, so a lambda's are its function's.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECodeModel::HasOtherLabel(const char* szKey, const char* szName)
{
	CCPPIndexSymbol*	pcLabel;
	CCPPIndexSymbol*	pcOther;
	SCPPIndexLocation*	psLabel;
	SCPPIndexLocation*	psOther;
	CChars				szEnd;
	size				i;
	bool				bFound;

	bFound = false;
	szEnd.Init(":");
	szEnd.Append(szName);
	mcIndexMutex.LockShared();
	pcLabel = mcIndex.FindSymbol(szKey);
	psLabel = (pcLabel && (pcLabel->meKind == CPPSK_Label)) ? GetIDELabelPlace(pcLabel) : NULL;
	for (i = 0; psLabel && !bFound && (i < mcIndex.NumSymbols()); i++)
	{
		pcOther = mcIndex.GetSymbol(i);
		if ((pcOther == pcLabel) || (pcOther->meKind != CPPSK_Label) || !pcOther->mszKey.EndsWith(szEnd.Text()))
		{
			continue;
		}
		psOther = GetIDELabelPlace(pcOther);
		bFound = psOther && (psOther->uiFile == psLabel->uiFile) && (psOther->iContainer == psLabel->iContainer);
	}
	mcIndexMutex.UnlockShared();
	szEnd.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Where Find Usages puts a usage: the project of its file (the first that
// has it, "Other files" if none does) and the class it is in: the class
// it is written in, or the class of the member function it is in, or
// empty for a free function or anything outside a definition.
//
//////////////////////////////////////////////////////////////////////////
void CIDECodeModel::GetUsageGroup(SIDELocation* psLocation, CChars* pszProject, CChars* pszClass)
{
	size				uiProject;
	CVcxProject*		pcProject;
	CCPPIndexSymbol*	pcContainer;
	CChars				szScope;
	CChars				szName;
	CChars				szParameters;

	uiProject = FindProjectOfFile(psLocation->szFileName.Text());
	pcProject = (uiProject != WORKSPACE_NO_PROJECT) ? mpcWorkspace->GetSolutionProject(uiProject)->GetProject() : NULL;
	pszProject->Init(pcProject ? pcProject->GetName() : "Other files");

	pszClass->Init();
	mcIndexMutex.LockShared();
	if ((psLocation->iContainer >= 0) && ((size)psLocation->iContainer < mcIndex.NumSymbols()))
	{
		pcContainer = mcIndex.GetSymbol((size)psLocation->iContainer);
		if (IsCPPClassKind(pcContainer->meKind))
		{
			pszClass->Append(pcContainer->mszKey);
		}
		else
		{
			//A member function's class is its scope.
			SplitIDESymbolKey(pcContainer->mszKey.Text(), &szScope, &szName, &szParameters);
			pszClass->Append(szScope);
			szParameters.Kill();
			szName.Kill();
			szScope.Kill();
		}
	}
	mcIndexMutex.UnlockShared();
}


//////////////////////////////////////////////////////////////////////////
//
// Every #include, in the projects' C and C++ files, that finds
// szFileName (a full path) as the compiler would (see FindIncludeFile),
// added to pasDest: the includer, the line, and the column and length of
// the file's name in the #include (its last part, after any directories),
// which is what renaming the file changes.  An #include an #if leaves out
// is found too; one in a comment isn't.  The file must still be where
// szFileName says: an #include is found by looking for its file.  The
// number found.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindIncludesOf(const char* szFileName, CWorkspaceFileTexts* pcTexts, CArrayIDELocations* pasDest)
{
	CFileUtil					cFileUtil;
	CChars						szTargetName;
	CChars						szTargetDirectory;
	CChars						szName;
	CChars						szFound;
	CTextFile					cFile;
	CArrayIncludeDirectives		asDirectives;
	SIncludeDirective*			psDirective;
	SIDELocation*				psLocation;
	ESourceFileKind				eType;
	const char*					szIncluder;
	const char*					szText;
	size						uiLength;
	size						uiProject;
	size						uiNamePart;
	size						uiFound;
	size						i;
	size						j;

	FindProjectFiles();
	szTargetName.Init();
	szTargetDirectory.Init();
	cFileUtil.SplitPath(szFileName, &szTargetName, &szTargetDirectory);
	uiFound = 0;
	for (i = 0; i < mcProjectFiles.NumElements(); i++)
	{
		szIncluder = mcProjectFiles.GetKey(i);
		eType = FindSourceFileKind(szIncluder);
		if (eType == SFK_Other)
		{
			continue;
		}
		cFile.Init();
		if (!pcTexts->GetFileText(szIncluder, &cFile, &szText, &uiLength))
		{
			cFile.Kill();
			continue;
		}

		asDirectives.Init();
		FindIncludeDirectives(szText, uiLength, &asDirectives);
		uiProject = WORKSPACE_NO_PROJECT;
		for (j = 0; j < asDirectives.NumElements(); j++)
		{
			psDirective = asDirectives.Get(j);

			//Only an #include whose last part is the file's name can find it.
			for (uiNamePart = psDirective->uiNameEnd; (uiNamePart > psDirective->uiNameStart) && (szText[uiNamePart - 1] != '/') && (szText[uiNamePart - 1] != '\\'); uiNamePart--)
			{
			}
			if ((psDirective->uiNameEnd - uiNamePart != szTargetName.Length()) || (MemICmp(&szText[uiNamePart], szTargetName.Text(), szTargetName.Length()) != 0))
			{
				continue;
			}

			if (uiProject == WORKSPACE_NO_PROJECT)
			{
				uiProject = FindProjectOfFile(szIncluder);
			}
			szName.Init();
			szName.AppendSubString(szText, psDirective->uiNameStart, psDirective->uiNameEnd);
			szName.Replace('\\', '/');
			szFound.Init();
			if (FindIncludeFile(uiProject, szIncluder, szName.Text(), psDirective->bSystem, &szFound, psDirective->bNext) && (StringInsensitiveCompare(szFound.Text(), szFileName) == 0))
			{
				psLocation = pasDest->Add();
				psLocation->szFileName.Init(szIncluder);
				psLocation->iLine = psDirective->iLine;
				psLocation->iColumn = (int32)(uiNamePart - psDirective->uiLineStart);
				psLocation->iLength = (int32)(psDirective->uiNameEnd - uiNamePart);
				psLocation->uiRole = 0;
				psLocation->uiFlags = 0;
				psLocation->uiUsage = 0;
				psLocation->iContainer = -1;
				uiFound++;
			}
			szFound.Kill();
			szName.Kill();
		}
		asDirectives.Kill();
		cFile.Kill();
	}
	szTargetDirectory.Kill();
	szTargetName.Kill();
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The headers that declare something named szName outside any class or
// namespace (a class, a function whatever its parameters, a typedef, a
// variable), each once.  The number added.
//
//////////////////////////////////////////////////////////////////////////
size CIDECodeModel::FindHeadersDeclaring(const char* szName, CArrayChars* paszDest)
{
	CCPPIndexSymbol*	pcSymbol;
	const char*			szKey;
	const char*			szFile;
	size				uiLength;
	size				uiAdded;
	size				i;
	int					iDeclared;

	uiLength = strlen(szName);
	uiAdded = 0;
	mcIndexMutex.LockShared();
	for (i = 0; i < mcIndex.NumSymbols(); i++)
	{
		pcSymbol = mcIndex.GetSymbol(i);
		szKey = pcSymbol->mszKey.Text();
		if ((strncmp(szKey, szName, uiLength) != 0) || ((szKey[uiLength] != '\0') && (szKey[uiLength] != '(')))
		{
			continue;
		}
		iDeclared = FindDeclaringFile(pcSymbol);
		szFile = (iDeclared != -1) ? mcIndex.GetFileName((size)iDeclared) : NULL;
		if (!szFile || (FindSourceFileKind(szFile) != SFK_Header))
		{
			continue;
		}
		if (!paszDest->ContainsIgnoreCase(szFile))
		{
			paszDest->Add(szFile);
			uiAdded++;
		}
	}
	mcIndexMutex.UnlockShared();
	return uiAdded;
}
