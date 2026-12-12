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
#include "BaseLib/FileUtil.h"
#include "BaseLib/MarkupTag.h"
#include "BaseLib/XMLWriter.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEFindWindow.h"


#define IDE_FIND_RESULTS_MAXIMUM		10000	//The most results the Find tool window lists.
#define IDE_FIND_SETTINGS_TAG			"FindInFiles"
#define IDE_FIND_REFRESH				500		//Milliseconds after the last edit that moved a result until the tree shows it.


//////////////////////////////////////////////////////////////////////////
//
// A tab's search as the CIDEFindSearch it is: the one cast of the tabs'
// searches (CleanupPlan3 G1: each use cast it).
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CIDEFindSearch> AsIDEFindSearch(Ptr<CIDEResultsSearch> pSearch)
{
	return Ptr<CIDEFindSearch>((CIDEFindSearch*)&pSearch);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindSearch::Init(Ptr<CIDEResultsPane> pPane)
{
	PreInit();
	InitSearch(pPane);
	maszFoundFiles.Init();
	masFound.Init();
	mszFoundTitle.Init();
	mbFound = false;
	mbMoved = false;
	miMoved = 0;
	mbFoundSearch = false;
	mbFoundReplacing = false;
	mbFoundMore = false;
	mszFoundReplace.Init();
	msFoundQuery.Init();
	mcFoundScope.Init();
	PostInit();
}


void CIDEFindSearch::Class(void)
{
	CIDEResultsSearch::Class();
	U_Unknown(CArrayChars, maszFoundFiles);
	U_Unknown(CArrayIDEFindPlaces, masFound);
	U_String(mszFoundTitle);
	U_Bool(mbFound);
	U_Bool(mbMoved);
	U_Int64(miMoved);
	U_Unknown(CTextSearch, mcFoundSearch);
	U_Bool(mbFoundSearch);
	U_Bool(mbFoundReplacing);
	U_Bool(mbFoundMore);
	U_String(mszFoundReplace);
	U_Unknown(SIDEFindQuery, msFoundQuery);
	U_Unknown(CIDEScope, mcFoundScope);
}


void CIDEFindSearch::Free(void)
{
	if (mbFoundSearch)
	{
		mcFoundSearch.Kill();
	}
	mcFoundScope.Kill();
	msFoundQuery.Kill();
	mszFoundReplace.Kill();
	mszFoundTitle.Kill();
	masFound.Kill();
	maszFoundFiles.Kill();
	CIDEResultsSearch::Free();
}


bool CIDEFindSearch::Save(CObjectWriter* pcFile) { return false; }
bool CIDEFindSearch::Load(CObjectReader* pcFile) { return false; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcEngine.Init(pcContent);
	mpTabs = NULL;
	mpSearch = NULL;
	mpTool = NULL;
	mpReplaceDialog = NULL;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CIDEFindEngine, mcEngine);
	M_Pointer(mpTabs);
	M_Pointer(mpSearch);
	M_Pointer(mpTool);
	M_Pointer(mpReplaceDialog);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::Free(void)
{
	mcEngine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The Find tool window: the tree of what Open in Find Window listed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::CreatePane(SDockPlace* psPlace)
{
	OMallocHeld<CIDEResultsTabs>(mpTabs, mpcContent, this, "Find");
	mpSearch = AsIDEFindSearch(mpTabs->AddSearch());
	mpTool = mpcContent->GetDock()->AddPane(IDE_FIND_ID, "Find", NULL, mpTabs->GetComponent(), DPK_Tool, psPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// The tabs' owner: a new, empty search with its results pane.  Its
// toolbar has, after the pane's own, Replace All and Replace Selected
// (for Replace in Files' results), the pane's view commands and Pin Tab;
// its tree's menu has the two Replaces too.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEResultsSearch> CIDEFindWindow::CreateResultsSearch(void)
{
	Ptr<CIDEResultsPane>	pPane;
	Ptr<CCommand>			pCommand;

	pPane = OMalloc<CIDEResultsPane>(mpcContent, this, "matches", true);
	pPane->AddToolbarSeparator();
	pCommand = pPane->GetCommands()->Add("Find.ReplaceAll", "Replace All", "", mpcContent->GetToolIcon(ITI_ReplaceAll), this, &CIDEFindWindow::ReplaceAllClicked);
	pCommand->SetEnabledCheck(this, &CIDEFindWindow::CanReplaceFound);
	pPane->AddToolbarCommand(pCommand, ITI_ReplaceAll);
	pPane->AddMenuSeparator();
	pPane->AddMenuCommand(pCommand);
	pCommand = pPane->GetCommands()->Add("Find.ReplaceSelected", "Replace Selected", "", mpcContent->GetToolIcon(ITI_Replace), this, &CIDEFindWindow::ReplaceSelectedClicked);
	pCommand->SetEnabledCheck(this, &CIDEFindWindow::CanReplaceFound);
	pPane->AddToolbarCommand(pCommand, ITI_Replace);
	pPane->AddMenuCommand(pCommand);
	pPane->AddToolbarSeparator();
	pPane->AddViewCommands();
	mpTabs->AddPinCommand(pPane);
	return OMalloc<CIDEFindSearch>(pPane);
}


//////////////////////////////////////////////////////////////////////////
//
// The tabs' owner: another tab is the chosen one.  Its search is what the
// tool window shows, its tree made again if edits moved its results while
// it wasn't.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::ResultsSearchChosen(Ptr<CIDEResultsSearch> pSearch)
{
	mpSearch = AsIDEFindSearch(pSearch);
	if (mpSearch.IsNotNull() && mpSearch->mbMoved)
	{
		mpSearch->mbMoved = false;
		ShowResults(true);
	}
}


Ptr<CIDEResultsTabs> CIDEFindWindow::GetTabs(void) const { return mpTabs; }


//////////////////////////////////////////////////////////////////////////
//
// The results pane's source: the place of the result a line's node is of
// (its index in what was found, and one).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindWindow::GetResultLocation(CIDEResultsPane* pcPane, int64 iData, SIDELocation* psDest)
{
	Ptr<CIDEFindSearch>	pSearch;

	pSearch = AsIDEFindSearch(mpTabs->FindSearch(pcPane));
	if (pSearch.IsNull() || (iData <= 0) || ((size)iData > pSearch->masFound.NumElements()))
	{
		return false;
	}
	return GetIDEFindPlaceLocation(&pSearch->maszFoundFiles, pSearch->masFound.Get((size)iData - 1), psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Open in Find Window: everything what was last typed finds (up to
// IDE_FIND_RESULTS_MAXIMUM) is listed in the Find tool window, which is
// shown with the keys: in its chosen tab, or a new one if that is pinned.
// It is looked for in the scope as the IDE is now.  With bRerun what the
// chosen tab was found with is looked for again, in its own scope.  How
// many were found.
//
//////////////////////////////////////////////////////////////////////////
size CIDEFindWindow::Open(SIDEFindQuery* psQuery, EIDEScope eScope, const char* szDirectory, bool bReplace, const char* szReplace)
{
	if (mpTabs.IsNull() || psQuery->szText.Empty())
	{
		return 0;
	}

	//A new find: what it is found with is kept with its tab, for Rerun and for what each is replaced with.
	mpSearch = AsIDEFindSearch(mpTabs->GetSearchForNew());
	mpSearch->mcFoundScope.Capture(mpcContent, eScope, szDirectory);
	mpSearch->msFoundQuery.Set(psQuery);
	mpSearch->mbFoundReplacing = bReplace;
	mpSearch->mszFoundReplace.Set(bReplace ? szReplace : "");
	mpTabs->SetName(mpSearch, psQuery->szText.Text());
	return Search();
}


//////////////////////////////////////////////////////////////////////////
//
// The chosen tab's query is looked for again, in its scope as it was
// when the tab was made, and its tree shows what is found: a new search,
// nothing of it excluded or removed.  How many.
//
//////////////////////////////////////////////////////////////////////////
size CIDEFindWindow::Search(void)
{
	return SearchAgain(false);
}


//////////////////////////////////////////////////////////////////////////
//
// The same, but with bKeepMarks (what a replace left, found again) a
// result found where an excluded or removed one was (its file, line and
// column, which the replace's edits moved) is excluded or removed still.
//
//////////////////////////////////////////////////////////////////////////
size CIDEFindWindow::SearchAgain(bool bKeepMarks)
{
	SIDEFindPlace*		psPlace;
	SIDEFindPlace*		psFound;
	SIDEFindPlace*		psMarked;
	CArrayIDEFindPlaces	asMarked;
	CArrayChars			aszMarkedFiles;
	CArrayInt			aiMarks;
	size				uiFile;
	size				uiFiles;
	size				i;
	size				j;
	bool				bMore;

	if (mpTabs.IsNull() || mpSearch.IsNull() || mpSearch->msFoundQuery.szText.Empty())
	{
		return 0;
	}
	mcEngine.Start(&mpSearch->msFoundQuery, &mpSearch->mcFoundScope);

	if (mpSearch->mbFoundSearch)
	{
		mpSearch->mcFoundSearch.Kill();
	}
	mpSearch->msFoundQuery.InitSearch(&mpSearch->mcFoundSearch);
	mpSearch->mbFoundSearch = true;
	bMore = true;
	while (bMore && (mcEngine.NumPlaces() < IDE_FIND_RESULTS_MAXIMUM))
	{
		bMore = mcEngine.SearchSome(NULL);
	}

	//The places excluded and removed, by their file's name, as the replace's edits left them.
	asMarked.Init();
	aszMarkedFiles.Init();
	aiMarks.Init();
	for (i = 0; bKeepMarks && (i < mpSearch->masFound.NumElements()); i++)
	{
		if (mpSearch->mpPane->IsResultRemoved((int64)i + 1) || mpSearch->mpPane->IsResultExcluded((int64)i + 1))
		{
			psPlace = mpSearch->masFound.Get(i);
			memcpy(asMarked.Add(), psPlace, sizeof(SIDEFindPlace));
			aszMarkedFiles.Add(mpSearch->maszFoundFiles.GetText(psPlace->uiFile));
			aiMarks.Add(mpSearch->mpPane->IsResultRemoved((int64)i + 1) ? 1 : 0);
		}
	}
	mpSearch->mpPane->ClearMarks();

	//The tree's files are those something was found in.
	mpSearch->maszFoundFiles.ReInit();
	mpSearch->masFound.ReInit();
	uiFile = MAX_SIZE;
	uiFiles = 0;
	for (i = 0; (i < mcEngine.NumPlaces()) && (i < IDE_FIND_RESULTS_MAXIMUM); i++)
	{
		psPlace = mcEngine.GetPlace(i);
		if (psPlace->uiFile != uiFile)
		{
			uiFile = psPlace->uiFile;
			mpSearch->maszFoundFiles.Add(mcEngine.GetFileName(uiFile));
			uiFiles++;
		}
		psFound = mpSearch->masFound.Add();
		memcpy(psFound, psPlace, sizeof(SIDEFindPlace));
		psFound->uiFile = uiFiles - 1;
		for (j = 0; j < asMarked.NumElements(); j++)
		{
			psMarked = asMarked.Get(j);
			if ((psMarked->iLine == psFound->iLine) && (psMarked->iColumn == psFound->iColumn) && (StringCompare(aszMarkedFiles.GetText(j), mcEngine.GetFileName(uiFile)) == 0))
			{
				if (aiMarks.GetValue(j) != 0)
				{
					mpSearch->mpPane->SetResultRemoved((int64)mpSearch->masFound.NumElements());
				}
				else
				{
					mpSearch->mpPane->SetResultExcluded((int64)mpSearch->masFound.NumElements(), true);
				}
				break;
			}
		}
	}
	aiMarks.Kill();
	aszMarkedFiles.Kill();
	asMarked.Kill();

	mpSearch->mszFoundTitle.Set(mpSearch->mbFoundReplacing ? "Replace '" : "Occurrences of '");
	mpSearch->mszFoundTitle.Append(mpSearch->msFoundQuery.szText);
	if (mpSearch->mbFoundReplacing)
	{
		mpSearch->mszFoundTitle.Append("' with '");
		mpSearch->mszFoundTitle.Append(mpSearch->mszFoundReplace);
	}
	mpSearch->mszFoundTitle.Append("' ");
	mcEngine.GetScope()->AppendName(mpcContent, &mpSearch->mszFoundTitle);
	mpSearch->mbFoundMore = bMore || (mcEngine.NumPlaces() > IDE_FIND_RESULTS_MAXIMUM);

	mpSearch->mbFound = true;
	mpSearch->mbMoved = false;
	ShowResults(false);
	if (mpTool.IsNotNull())
	{
		mpcContent->GetDock()->Show(mpTool);
		mpSearch->mpPane->Focus();
	}
	return mpSearch->masFound.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The results pane's Rerun: what was last looked for is found again, in
// the scope as it was then.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindWindow::CanRerunResults(CIDEResultsPane* pcPane)
{
	Ptr<CIDEFindSearch>	pSearch;

	pSearch = AsIDEFindSearch(mpTabs->FindSearch(pcPane));
	return pSearch.IsNotNull() && pSearch->mbFound && !pSearch->msFoundQuery.szText.Empty();
}


void CIDEFindWindow::RerunResults(CIDEResultsPane* pcPane)
{
	if (CanRerunResults(pcPane))
	{
		mpSearch = AsIDEFindSearch(mpTabs->FindSearch(pcPane));
		Search();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much of the found files' paths they all start with, up to and
// with a separator: the tree shows the rest of each file's directory.
//
//////////////////////////////////////////////////////////////////////////
size CIDEFindWindow::GetCommonDirectoryLength(void)
{
	const char*	szFirst;
	const char*	szFile;
	size		uiCommon;
	size		i;
	size		j;

	if (mpSearch->maszFoundFiles.NumElements() == 0)
	{
		return 0;
	}
	szFirst = mpSearch->maszFoundFiles.GetText(0);
	uiCommon = (size)(GetIDEFileNamePart(szFirst) - szFirst);
	for (i = 1; i < mpSearch->maszFoundFiles.NumElements(); i++)
	{
		szFile = mpSearch->maszFoundFiles.GetText(i);
		for (j = 0; (j < uiCommon) && (szFile[j] == szFirst[j]); j++)
		{
		}
		uiCommon = j;
	}
	while ((uiCommon > 0) && (szFirst[uiCommon - 1] != '/') && (szFirst[uiCommon - 1] != '\\'))
	{
		uiCommon--;
	}
	return uiCommon;
}


//////////////////////////////////////////////////////////////////////////
//
// The tree of what was found: under what was looked for, each file with
// how many are in it (and its directory, from where the files' paths
// differ), and under it each result's line, as it is now.  Results
// removed aren't shown, nor a file with none left.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::ShowResults(bool bKeepSelected)
{
	Ptr<CTreeContainer>	pTree;
	CIDEFileLines		cLines;
	CTextFile			cFile;
	SIDEFindPlace*		psPlace;
	CChars				szText;
	CChars				szNote;
	const char*			szFileText;
	size				uiFileLength;
	bool				bFileText;
	const char*			szFile;
	const char*			szName;
	size				uiCommon;
	size				uiCount;
	size				uiShown;
	size				uiFiles;
	size				uiFile;
	size				i;
	size				j;
	int64				iSelectedData;
	int32				iRoot;
	int32				iFile;

	if (mpSearch.IsNull())
	{
		return;
	}
	pTree = mpSearch->mpPane->GetTree();
	iSelectedData = mpSearch->mpPane->BeginShow(bKeepSelected);
	if (!mpSearch->mbFound)
	{
		//Its toolbar and preview as for an empty tree (CleanupPlan3 W14: the show wasn't ended).
		mpSearch->mpPane->EndShow(iSelectedData);
		return;
	}

	//How many are shown, in how many files: those removed aren't.
	uiShown = 0;
	uiFiles = 0;
	uiFile = MAX_SIZE;
	for (i = 0; i < mpSearch->masFound.NumElements(); i++)
	{
		if (!mpSearch->mpPane->IsResultRemoved((int64)i + 1))
		{
			uiShown++;
			if (mpSearch->masFound.Get(i)->uiFile != uiFile)
			{
				uiFile = mpSearch->masFound.Get(i)->uiFile;
				uiFiles++;
			}
		}
	}
	szText.Init(mpSearch->mszFoundTitle);
	szText.Append("  ");
	AppendIDECount(&szText, uiShown, " match in ", " matches in ");
	AppendIDECount(&szText, uiFiles, " file", " files");
	if (mpSearch->mbFoundMore)
	{
		szText.Append(", only the first are listed");
	}
	iRoot = mpSearch->mpPane->AddTitle(szText.Text());
	szText.Kill();

	//Every file starts open, however many results there are: the tree only has components for the rows in view.
	uiCommon = GetCommonDirectoryLength();
	cLines.Init(&mpcContent->GetDocuments());
	for (i = 0; i < mpSearch->masFound.NumElements(); i += uiCount)
	{
		//A file's results, those removed left out: a file with none left isn't shown.
		psPlace = mpSearch->masFound.Get(i);
		for (uiCount = 1; (i + uiCount < mpSearch->masFound.NumElements()) && (mpSearch->masFound.Get(i + uiCount)->uiFile == psPlace->uiFile); uiCount++)
		{
		}
		uiShown = 0;
		for (j = i; j < i + uiCount; j++)
		{
			uiShown += mpSearch->mpPane->IsResultRemoved((int64)j + 1) ? 0 : 1;
		}
		if (uiShown == 0)
		{
			continue;
		}
		szFile = mpSearch->maszFoundFiles.GetText(psPlace->uiFile);
		szName = GetIDEFileNamePart(szFile);
		szText.Init("  ");
		AppendIDECount(&szText, uiShown, " match", " matches");
		if ((size)(szName - szFile) > uiCommon + 1)
		{
			szText.Append("  ");
			szText.AppendSubString(&szFile[uiCommon], szName - 1);
		}
		iFile = mpSearch->mpPane->AddFileGroup(iRoot, szFile, szText.Text());
		szText.Kill();

		//Replace in Files' results say what each becomes, from the file's text as it is.
		cFile.Init();
		szFileText = NULL;
		bFileText = mpSearch->mbFoundReplacing && mpcContent->GetDocuments()->GetFileText(szFile, &cFile, &szFileText, &uiFileLength);
		for (j = i; j < i + uiCount; j++)
		{
			if (mpSearch->mpPane->IsResultRemoved((int64)j + 1))
			{
				continue;
			}
			psPlace = mpSearch->masFound.Get(j);
			szNote.Init();
			if (bFileText)
			{
				szNote.Append("  ->  ");
				if (!GetReplacement(szFileText, uiFileLength, psPlace, &szNote))
				{
					szNote.Set("  (changed since it was found)");
				}
			}
			mpSearch->mpPane->AddResult(iFile, &cLines, szFile, psPlace->iLine, psPlace->iColumn, psPlace->iLength, szNote.Empty() ? NULL : szNote.Text(), (int64)j + 1);
			szNote.Kill();
		}
		cFile.Kill();
	}
	cLines.Kill();

	mpSearch->mpPane->EndShow(iSelectedData);
}


//////////////////////////////////////////////////////////////////////////
//
// Next or Previous Occurrence (CIDEOccurrences) steps through the tree's
// results (CIDEResultsPane::Step).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindWindow::Step(bool bNext, bool bKeepKeys)
{
	return mpSearch->mpPane->Step(bNext, bKeepKeys);
}


Ptr<CDockPane> CIDEFindWindow::GetSteppablePane(void) const { return mpTool; }


const char* CIDEFindWindow::GetSteppableName(void) { return "Find"; }


bool CIDEFindWindow::HasSteps(void) { return mpSearch.IsNotNull() && mpSearch->mbFound && (mpSearch->masFound.NumElements() > 0); }


//////////////////////////////////////////////////////////////////////////
//
// An edit of the open file szFile (CIDEDocumentAnchors::DocumentChanged): the
// tree's results in it move with their text.  The tree's lines say where
// they were until Poll shows them again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange)
{
	Ptr<CIDEFindSearch>	pSearch;
	SIDEFindPlace*		psPlace;
	size				uiSearch;
	size				uiFile;
	size				i;

	//Every tab's results, shown or not: one not shown is made again when its tab is chosen.
	for (uiSearch = 0; mpTabs.IsNotNull() && (uiSearch < mpTabs->NumSearches()); uiSearch++)
	{
		pSearch = AsIDEFindSearch(mpTabs->GetSearch(uiSearch));
		if (!pSearch->mbFound)
		{
			continue;
		}
		for (uiFile = 0; uiFile < pSearch->maszFoundFiles.NumElements(); uiFile++)
		{
			if (pSearch->maszFoundFiles.Get(uiFile)->Equals(szFile))
			{
				break;
			}
		}
		if (uiFile == pSearch->maszFoundFiles.NumElements())
		{
			continue;
		}
		for (i = 0; i < pSearch->masFound.NumElements(); i++)
		{
			psPlace = pSearch->masFound.Get(i);
			if ((psPlace->uiFile == uiFile) && AdjustIDEPlace(&psPlace->iLine, &psPlace->iColumn, psChange))
			{
				pSearch->mbMoved = true;
				pSearch->miMoved = GetDebugTickCount();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each window tick: once the edits that moved the tree's results have
// stopped for IDE_FIND_REFRESH, the tree is shown again with the lines as
// they are now, the selected result still selected and in view.
// Milliseconds until it should be looked at again, -1 if not until
// something changes.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEFindWindow::Poll(int64 iNow)
{
	if (mpSearch.IsNull() || !mpSearch->mbMoved)
	{
		return -1;
	}
	if (iNow - mpSearch->miMoved < IDE_FIND_REFRESH)
	{
		return IDE_FIND_REFRESH - (iNow - mpSearch->miMoved);
	}
	mpSearch->mbMoved = false;
	ShowResults(true);
	if (mpSearch.IsNotNull())
	{
		mpSearch->mpPane->ShowSelected();
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions have gone: so have the places found in them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::Clear(void)
{
	Ptr<CIDEFindSearch>	pSearch;
	size				i;

	for (i = 0; mpTabs.IsNotNull() && (i < mpTabs->NumSearches()); i++)
	{
		pSearch = AsIDEFindSearch(mpTabs->GetSearch(i));
		pSearch->maszFoundFiles.ReInit();
		pSearch->masFound.ReInit();
		pSearch->mbFound = false;
		pSearch->mbMoved = false;
		pSearch->mpPane->Clear();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a result is replaced with, appended to pszDest: the replacement
// as it is, or what a regular expression's groups make of it there.  The
// result is found again where it says it is, in szText (its file's text
// now): false if it isn't there any more, or the replacement names a
// group the expression hasn't.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindWindow::GetReplacement(const char* szText, size uiLength, SIDEFindPlace* psPlace, CChars* pszDest)
{
	size	uiPosition;

	if (!mpSearch->mbFoundSearch || !mpSearch->mcFoundSearch.CheckReplacement(mpSearch->mszFoundReplace.Text()))
	{
		return false;
	}
	uiPosition = FindIDETextOffset(szText, psPlace->iLine, psPlace->iColumn);
	if ((uiPosition + (size)psPlace->iLength > uiLength) || (mpSearch->mcFoundSearch.Find(szText, uiPosition + (size)psPlace->iLength, uiPosition) != uiPosition) || (mpSearch->mcFoundSearch.GetFoundLength() != (size)psPlace->iLength))
	{
		return false;
	}
	mpSearch->mcFoundSearch.AppendReplacement(szText, mpSearch->mszFoundReplace.Text(), pszDest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the Find tool window's results can be replaced: they are
// Replace in Files', and there are some.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindWindow::CanReplaceFound(void)
{
	return mpSearch.IsNotNull() && mpSearch->mbFound && mpSearch->mbFoundReplacing && (mpSearch->masFound.NumElements() > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The results given (their indices in what was found, in order; NULL for
// all of them) are replaced: each file is opened and its results changed
// in its editor as one edit, and every file's are one undo.  A result
// that isn't where it was found any more is left.  The files are left
// changed, for Save All.  The status line says how many were replaced in
// how many files, and what is left is found again.  How many were
// replaced.
//
//////////////////////////////////////////////////////////////////////////
size CIDEFindWindow::ReplaceFound(CArrayInt* paiResults)
{
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CTextArea>		pEditor;
	CArrayTextRange		asRanges;
	CArrayChars			aszTexts;
	SIDEFindPlace*		psPlace;
	STextRange*			psRange;
	CChars				szReplacement;
	CChars				szStatus;
	const char*			szFile;
	const char*			szText;
	size				uiLength;
	size				uiNumResults;
	size				uiResult;
	size				uiFile;
	size				uiReplaced;
	size				uiFiles;
	size				uiLeft;
	size				i;
	size				j;

	if (!CanReplaceFound())
	{
		return 0;
	}
	if (!mpSearch->mcFoundSearch.CheckReplacement(mpSearch->mszFoundReplace.Text()))
	{
		szStatus.Init("Nothing was replaced: ");
		szStatus.Append(mpSearch->mcFoundSearch.GetError());
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
		return 0;
	}

	uiNumResults = paiResults ? paiResults->NumElements() : mpSearch->masFound.NumElements();
	uiReplaced = 0;
	uiFiles = 0;
	uiLeft = 0;
	mpcContent->GetEdit()->BeginUndoGroup();
	for (i = 0; i < uiNumResults; i = j)
	{
		//A file's results are together, in the order they are in it.
		uiResult = paiResults ? (size)paiResults->GetValue(i) : i;
		uiFile = mpSearch->masFound.Get(uiResult)->uiFile;
		for (j = i + 1; (j < uiNumResults) && (mpSearch->masFound.Get(paiResults ? (size)paiResults->GetValue(j) : j)->uiFile == uiFile); j++)
		{
		}
		szFile = mpSearch->maszFoundFiles.GetText(uiFile);
		pTab = mpcContent->GetDocuments()->FindTab(szFile);
		if (pTab.IsNull() && mpcContent->GetDocuments()->OpenFile(szFile, mpcContent->GetCodeModel()->FindProjectOfFile(szFile)))
		{
			pTab = mpcContent->GetDocuments()->FindTab(szFile);
		}
		if (pTab.IsNull())
		{
			uiLeft += j - i;
			continue;
		}

		pEditor = pTab->GetEditor();
		szText = pEditor->GetText();
		uiLength = strlen(szText);
		asRanges.Init();
		aszTexts.Init();
		for (; i < j; i++)
		{
			psPlace = mpSearch->masFound.Get(paiResults ? (size)paiResults->GetValue(i) : i);
			szReplacement.Init();
			if (GetReplacement(szText, uiLength, psPlace, &szReplacement))
			{
				psRange = asRanges.Add();
				psRange->uiStart = FindIDETextOffset(szText, psPlace->iLine, psPlace->iColumn);
				psRange->uiEnd = psRange->uiStart + (size)psPlace->iLength;
				aszTexts.Add(szReplacement.Text());
			}
			else
			{
				uiLeft++;
			}
			szReplacement.Kill();
		}
		if ((asRanges.NumElements() > 0) && pEditor->ReplaceRanges(asRanges.Get(0), asRanges.NumElements(), &aszTexts))
		{
			uiReplaced += asRanges.NumElements();
			uiFiles++;
		}
		else
		{
			uiLeft += asRanges.NumElements();
		}
		aszTexts.Kill();
		asRanges.Kill();
	}
	mpcContent->GetEdit()->EndUndoGroup();

	//What is left to replace, if anything, is found again, what was excluded or removed still so.
	SearchAgain(true);

	szStatus.Init("Replaced ");
	AppendIDECount(&szStatus, uiReplaced, " occurrence in ", " occurrences in ");
	AppendIDECount(&szStatus, uiFiles, " file.", " files.");
	if (uiLeft > 0)
	{
		szStatus.Append("  ");
		AppendIDECount(&szStatus, uiLeft, " was left: its text has changed, or its file can't be edited.", " were left: their text has changed, or their files can't be edited.");
	}
	if (uiReplaced > 0)
	{
		szStatus.Append("  Save All keeps them.");
	}
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
	return uiReplaced;
}


//////////////////////////////////////////////////////////////////////////
//
// What Replace All asks: "Replace 3 occurrences of 'Area' with 'Size' in
// 2 files?".
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::AppendReplaceQuestion(CChars* pszDest)
{
	CArrayInt	aiResults;
	size		uiFiles;

	aiResults.Init();
	AddReplacedResults(&aiResults, &uiFiles);
	pszDest->Append("Replace ");
	AppendIDECount(pszDest, aiResults.NumElements(), " occurrence of '", " occurrences of '");
	pszDest->Append(mpSearch->msFoundQuery.szText);
	pszDest->Append("' with '");
	pszDest->Append(mpSearch->mszFoundReplace);
	pszDest->Append("' in ");
	AppendIDECount(pszDest, uiFiles, " file?", " files?");
	aiResults.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every result replaced but those excluded or removed.  With bAsk it is
// asked first, how many there are in how many files said: the dialog's
// Replace All, which hasn't shown them.
//
//////////////////////////////////////////////////////////////////////////
size CIDEFindWindow::ReplaceAllFound(bool bAsk)
{
	CChars		szQuestion;
	CArrayInt	aiResults;
	size		uiReplaced;
	bool		bReplace;

	if (!CanReplaceFound())
	{
		return 0;
	}
	if (bAsk)
	{
		szQuestion.Init();
		AppendReplaceQuestion(&szQuestion);
		OMallocHeld<CMessageDialog>(mpReplaceDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Replace in Files", szQuestion.Text());
		szQuestion.Kill();
		mpReplaceDialog->GetDialog()->SetOKCaption("Replace");
		bReplace = mpReplaceDialog->Show();
		mpReplaceDialog = NULL;
		if (!bReplace)
		{
			return 0;
		}
	}
	aiResults.Init();
	AddReplacedResults(&aiResults, NULL);
	uiReplaced = (aiResults.NumElements() > 0) ? ReplaceFound(&aiResults) : 0;
	if (aiResults.NumElements() == 0)
	{
		mpcContent->ShowStatus("Nothing was replaced: every result is excluded.");
	}
	aiResults.Kill();
	return uiReplaced;
}


//////////////////////////////////////////////////////////////////////////
//
// The results Replace All replaces, in order: every one not excluded or
// removed, as IntelliJ's.  How many files they are in, if puiFiles.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::AddReplacedResults(CArrayInt* paiResults, size* puiFiles)
{
	size	uiFiles;
	size	uiFile;
	size	i;

	uiFiles = 0;
	uiFile = MAX_SIZE;
	for (i = 0; i < mpSearch->masFound.NumElements(); i++)
	{
		if (!mpSearch->mpPane->IsResultExcluded((int64)i + 1) && !mpSearch->mpPane->IsResultRemoved((int64)i + 1))
		{
			paiResults->Add((int)i);
			if (mpSearch->masFound.Get(i)->uiFile != uiFile)
			{
				uiFile = mpSearch->masFound.Get(i)->uiFile;
				uiFiles++;
			}
		}
	}
	if (puiFiles)
	{
		*puiFiles = uiFiles;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The results of the tree's selected row replaced: the result it is, or
// every result under it (a file's, or all of them from the first row),
// but those excluded.
//
//////////////////////////////////////////////////////////////////////////
size CIDEFindWindow::ReplaceSelectedFound(void)
{
	CArrayInt	aiResults;
	size		uiReplaced;
	int32		iNode;

	if (!CanReplaceFound())
	{
		return 0;
	}
	iNode = mpSearch->mpPane->GetTree()->GetSelectedNode();
	if (iNode == TREE_NO_NODE)
	{
		mpcContent->ShowStatus("Select the result to replace, or a file to replace every result in it.");
		return 0;
	}
	aiResults.Init();
	AddNodeResults(iNode, &aiResults);
	uiReplaced = (aiResults.NumElements() > 0) ? ReplaceFound(&aiResults) : 0;
	if ((aiResults.NumElements() == 0) && (mpSearch->mpPane->GetResultData(iNode) != 0))
	{
		mpcContent->ShowStatus("Nothing was replaced: the selected result is excluded.  Include (Insert) it to replace it.");
	}
	else if (aiResults.NumElements() == 0)
	{
		mpcContent->ShowStatus("Nothing was replaced: every result under the selected row is excluded.");
	}
	aiResults.Kill();
	return uiReplaced;
}


//////////////////////////////////////////////////////////////////////////
//
// The results that are a node or under it, in the tree's order, which is
// the order they were found in, but those excluded.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::AddNodeResults(int32 iNode, CArrayInt* paiResults)
{
	Ptr<CTreeContainer>	pTree;
	int64				iData;
	int32				iChild;

	pTree = mpSearch->mpPane->GetTree();
	iData = mpSearch->mpPane->GetResultData(iNode);
	if ((iData > 0) && ((size)iData <= mpSearch->masFound.NumElements()) && !mpSearch->mpPane->IsResultExcluded(iData))
	{
		paiResults->Add((int)(iData - 1));
	}
	for (iChild = pTree->GetFirstChild(iNode); iChild != TREE_NO_NODE; iChild = pTree->GetNextSibling(iChild))
	{
		AddNodeResults(iChild, paiResults);
	}
}


void CIDEFindWindow::ReplaceAllClicked(void) { ReplaceAllFound(false); }


void CIDEFindWindow::ReplaceSelectedClicked(void) { ReplaceSelectedFound(); }


Ptr<CTreeContainer> CIDEFindWindow::GetFindTree(void) { return mpSearch.IsNotNull() ? mpSearch->mpPane->GetTree() : Ptr<CTreeContainer>(); }


Ptr<CIDEResultsPane> CIDEFindWindow::GetResultsPane(void) { return mpSearch.IsNotNull() ? mpSearch->mpPane : Ptr<CIDEResultsPane>(); }


Ptr<CDockPane> CIDEFindWindow::GetTool(void) const { return mpTool; }


//////////////////////////////////////////////////////////////////////////
//
// A renamed file's results, in every tab, by its new name: shown again as
// after edits.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::FileRenamed(const char* szFrom, const char* szTo)
{
	Ptr<CIDEFindSearch>	pSearch;
	size				uiSearch;
	size				uiFile;

	for (uiSearch = 0; mpTabs.IsNotNull() && (uiSearch < mpTabs->NumSearches()); uiSearch++)
	{
		pSearch = AsIDEFindSearch(mpTabs->GetSearch(uiSearch));
		for (uiFile = 0; uiFile < pSearch->maszFoundFiles.NumElements(); uiFile++)
		{
			if (RenameIDEFileName(pSearch->maszFoundFiles.Get(uiFile), szFrom, szTo))
			{
				pSearch->mbMoved = true;
				pSearch->miMoved = GetDebugTickCount();
			}
		}
	}
}


const char* CIDEFindWindow::GetResultsWindowName(void) { return "find"; }


bool CIDEFindWindow::RerunsResults(void) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// Results can be excluded (Replace All and Replace Selected leave them),
// included and removed, as IntelliJ's.  Rows removed: the tab they were
// in is made again without them.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindWindow::ExcludesResults(void) { return true; }


void CIDEFindWindow::ShowResultsAgain(CIDEResultsPane* pcPane)
{
	Ptr<CIDEFindSearch>	pSearch;

	pSearch = AsIDEFindSearch(mpTabs->FindSearch(pcPane));
	if (pSearch.IsNotNull())
	{
		mpSearch = pSearch;
		ShowResults(true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The Find tool window's tag in the IDE's settings: its preview and its
// share (the results pane's), and Find in Files' last query as its
// attributes (CIDEFindInFiles::ReadQuerySettings).
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;

	pcTag = pcSettings->GetTag(IDE_FIND_SETTINGS_TAG);
	if (pcTag == NULL)
	{
		return;
	}
	mpcContent->GetFindInFiles()->ReadQuerySettings(pcTag);
	if (mpSearch.IsNotNull())
	{
		mpSearch->mpPane->ReadSettings(pcTag);
	}
}


void CIDEFindWindow::WriteSettings(CXMLWriter* pcWriter)
{
	pcWriter->Begin(IDE_FIND_SETTINGS_TAG);
	mpcContent->GetFindInFiles()->WriteQuerySettings(pcWriter);
	if (mpSearch.IsNotNull())
	{
		mpSearch->mpPane->WriteSettings(pcWriter);
	}
	pcWriter->End();
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE is closing: the tabs let go of what they listen to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::Detach(void)
{
	if (mpTabs.IsNotNull())
	{
		mpTabs->Detach();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Before its first results the pane says how to fill it, the keys of Find in Files
// as the keymap has them now (CIDEResultsPane::UpdateEmpty shows it only
// while the tree is empty: a search always adds its title).
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindWindow::GetEmptyText(CIDEResultsPane* pcPane, CChars* pszDest)
{
	const char*	aszCommands[] = { "Edit.FindInFiles" };

	AppendIDEEmptyText(mpcContent, "Find in files", aszCommands, 1, pszDest);
}
