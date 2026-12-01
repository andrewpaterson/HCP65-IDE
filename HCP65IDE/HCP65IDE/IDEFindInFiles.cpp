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
#include "BaseLib/DebugOutput.h"
#include "StandardLib/ClassDefines.h"
#include "WindowLib/ScrollPane.h"
#include "IDEContent.h"
#include "IDEFindInFiles.h"


#define IDE_FIND_STEP_MILLISECONDS		8		//How long a step of the dialog's search goes on for.
#define IDE_FIND_LINE_LENGTH			200		//The most of a line a result shows.
#define IDE_FIND_LINE_BEFORE			60		//Of a long line, how much is shown before the text found.
#define IDE_FIND_RESULTS_MAXIMUM		10000	//The most results the Find tool window lists.
#define IDE_FIND_SETTINGS_TAG			"FindInFiles"
#define IDE_FIND_SCOPE_ATTRIBUTE			"Scope"
#define IDE_FIND_DIRECTORY_ATTRIBUTE		"Directory"
#define IDE_FIND_MATCH_CASE_ATTRIBUTE	"MatchCase"
#define IDE_FIND_WORDS_ATTRIBUTE			"Words"
#define IDE_FIND_REGEX_ATTRIBUTE			"Regex"
#define IDE_FIND_FILE_MASK_ATTRIBUTE		"FileMask"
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
// Nothing looked for yet: no text, as it is, every file.
//
//////////////////////////////////////////////////////////////////////////
void SIDEFindQuery::Init(void)
{
	szText.Init();
	bMatchCase = false;
	bWholeWords = false;
	bRegex = false;
	szFileMask.Init();
}


void SIDEFindQuery::Kill(void)
{
	szFileMask.Kill();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// psOther's, or the dialog's (its scope, directory and replacement are
// kept apart).
//
//////////////////////////////////////////////////////////////////////////
void SIDEFindQuery::Set(SIDEFindQuery* psOther)
{
	szText.Set(psOther->szText);
	bMatchCase = psOther->bMatchCase;
	bWholeWords = psOther->bWholeWords;
	bRegex = psOther->bRegex;
	szFileMask.Set(psOther->szFileMask);
}


void SIDEFindQuery::Set(SFindInFilesQuery* psQuery)
{
	szText.Set(psQuery->szText ? psQuery->szText : "");
	bMatchCase = psQuery->bMatchCase;
	bWholeWords = psQuery->bWholeWords;
	bRegex = psQuery->bRegex;
	szFileMask.Set(psQuery->szFileMask ? psQuery->szFileMask : "");
}


//////////////////////////////////////////////////////////////////////////
//
// The search for it: pcSearch is made (Kill it).
//
//////////////////////////////////////////////////////////////////////////
void SIDEFindQuery::InitSearch(CTextSearch* pcSearch)
{
	pcSearch->Init(szText.Text(), bMatchCase, bWholeWords, bRegex);
}



//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mpDialog = NULL;
	msQuery.Init();
	mszDirectory.Init();
	meScope = IS_Solution;
	mbSearch = false;
	mcScope.Init();
	muiDialogScopes = 0;
	maszFiles.Init();
	maszDirectories.Init();
	muiNextFile = 0;
	masPlaces.Init();
	mpTabs = NULL;
	mpSearch = NULL;
	mpTool = NULL;
	mszReplace.Init();
	mszSearchMask.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpDialog);
	U_Unknown(SIDEFindQuery, msQuery);
	U_String(mszDirectory);
	U_Enum(meScope);
	U_Unknown(CTextSearch, mcSearch);
	U_Bool(mbSearch);
	U_Unknown(CIDEScope, mcScope);
	U_Data(EIDEScope[IS_Count], maeDialogScopes);
	U_Size(muiDialogScopes);
	U_Unknown(CArrayChars, maszFiles);
	U_Unknown(CArrayChars, maszDirectories);
	U_Size(muiNextFile);
	U_Unknown(CArrayIDEFindPlaces, masPlaces);
	M_Pointer(mpTabs);
	M_Pointer(mpSearch);
	M_Pointer(mpTool);
	U_String(mszReplace);
	U_String(mszSearchMask);
	M_Pointer(mpReplaceDialog);
	M_Pointer(mpDirectoryChooser);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::Free(void)
{
	if (mbSearch)
	{
		mcSearch.Kill();
	}
	mszSearchMask.Kill();
	mszReplace.Kill();
	masPlaces.Kill();
	maszDirectories.Kill();
	maszFiles.Kill();
	mcScope.Kill();
	mszDirectory.Kill();
	msQuery.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Find in Files (Control+Shift+F, as IntelliJ IDEA's).
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Edit.FindInFiles", "Find in Files...", "Control+Shift+F", Ptr<CImageCel>(), this, &CIDEFindInFiles::FindInFiles);
	pCommands->Add("Edit.ReplaceInFiles", "Replace in Files...", "Control+Shift+R", Ptr<CImageCel>(), this, &CIDEFindInFiles::ReplaceInFiles);
}


//////////////////////////////////////////////////////////////////////////
//
// The Edit menu's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::AddEditItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddSeparator();
	pMenu->AddItem(mpcContent->GetCommands()->Find("Edit.FindInFiles"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Edit.ReplaceInFiles"));
}


//////////////////////////////////////////////////////////////////////////
//
// The Find tool window: the tree of what Open in Find Window listed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::CreatePane(SDockPlace* psPlace)
{
	mpTabs = OMalloc<CIDEResultsTabs>(mpcContent, this, "Find");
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
Ptr<CIDEResultsSearch> CIDEFindInFiles::CreateResultsSearch(void)
{
	Ptr<CIDEResultsPane>	pPane;
	Ptr<CCommand>			pCommand;

	pPane = OMalloc<CIDEResultsPane>(mpcContent, this, "matches", true);
	pPane->AddToolbarSeparator();
	pCommand = pPane->GetCommands()->Add("Find.ReplaceAll", "Replace All", "", mpcContent->GetToolIcon(ITI_ReplaceAll), this, &CIDEFindInFiles::ReplaceAllClicked);
	pCommand->SetEnabledCheck(this, &CIDEFindInFiles::CanReplaceFound);
	pPane->AddToolbarCommand(pCommand, ITI_ReplaceAll);
	pPane->AddMenuSeparator();
	pPane->AddMenuCommand(pCommand);
	pCommand = pPane->GetCommands()->Add("Find.ReplaceSelected", "Replace Selected", "", mpcContent->GetToolIcon(ITI_Replace), this, &CIDEFindInFiles::ReplaceSelectedClicked);
	pCommand->SetEnabledCheck(this, &CIDEFindInFiles::CanReplaceFound);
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
void CIDEFindInFiles::ResultsSearchChosen(Ptr<CIDEResultsSearch> pSearch)
{
	mpSearch = AsIDEFindSearch(pSearch);
	if (mpSearch.IsNotNull() && mpSearch->mbMoved)
	{
		mpSearch->mbMoved = false;
		ShowResults(true);
	}
}


Ptr<CIDEResultsTabs> CIDEFindInFiles::GetTabs(void) const { return mpTabs; }


//////////////////////////////////////////////////////////////////////////
//
// The dialog is shown at the next tick: ShowModal can't be called from
// the input (a key or a menu click) that asks for it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::FindInFiles(void)
{
	if (mpDialog.IsNull())
	{
		mpcContent->GetWindow()->Post(this, &CIDEFindInFiles::ShowQueuedFind);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::ShowQueuedFind(void)
{
	ShowFind(false);
}


//////////////////////////////////////////////////////////////////////////
//
// Replace in Files (Control+Shift+R): the dialog with what to replace
// with, shown at the next tick as Find in Files' is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::ReplaceInFiles(void)
{
	if (mpDialog.IsNull())
	{
		mpcContent->GetWindow()->Post(this, &CIDEFindInFiles::ShowQueuedReplace);
	}
}


void CIDEFindInFiles::ShowQueuedReplace(void)
{
	ShowFind(true);
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog shown, and what it was closed for done: the result chosen
// is opened, or every result is listed in the Find tool window.  What was
// typed is kept.  With bReplace it is Replace in Files': listed, the
// results show what each becomes, and its Replace All replaces them all.
// False if nothing came of it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindInFiles::ShowFind(bool bReplace)
{
	EFindInFilesResult	eResult;
	bool				bResult;

	if (!CreateFind(bReplace))
	{
		return false;
	}
	mpDialog->GetDialog()->SetTicker(this, &CIDEFindInFiles::DialogTick);  //A check's script, watching the dialog, replaces it with its own, which calls DialogTick.
	eResult = mpDialog->Show();
	mpDialog->GetDialog()->ClearTicker();
	mpcContent->GetEditedFiles()->ForgetPreviewAsker(this);

	msQuery.szText.Set(mpDialog->GetText());
	mszDirectory.Set(mpDialog->GetDirectory());
	meScope = (mpDialog->GetScope() < muiDialogScopes) ? maeDialogScopes[mpDialog->GetScope()] : IS_Solution;
	msQuery.bMatchCase = mpDialog->IsMatchCase();
	msQuery.bWholeWords = mpDialog->IsWholeWords();
	msQuery.bRegex = mpDialog->IsRegex();
	msQuery.szFileMask.Set(mpDialog->GetFileMask());
	if (bReplace)
	{
		mszReplace.Set(mpDialog->GetReplaceText());
	}
	mpcContent->GetSettings()->WriteSettings();

	bResult = false;
	if (eResult == FIFR_Chosen)
	{
		bResult = OpenFindChoice();
	}
	mpDialog = NULL;
	if (eResult == FIFR_FindWindow)
	{
		bResult = OpenInFindWindow(false, bReplace) > 0;
	}
	else if (eResult == FIFR_ReplaceAll)
	{
		bResult = (OpenInFindWindow(false, true) > 0) && (ReplaceAllFound(true) > 0);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog, started on the scope and text of the last time (or the
// text selected in the editor), not shown.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindInFiles::CreateFind(bool bReplace)
{
	static const char*	aszTabs[] = { "In Solution", "In Startup Solution", "In Project", "Current File", "Open Files", "Directory" };
	CIDEScope			cScope;
	CChars				szText;
	CChars				szDirectory;
	CChars				szDescription;
	size				i;

	szText.Init();
	szDirectory.Init();
	GetInitialText(&szText);
	GetInitialDirectory(&szDirectory);

	//A tab for each scope there is to choose, saying what it would look in now.
	mpDialog = OMalloc<CFindInFilesDialog>(mpcContent->GetWindow(), mpcContent->GetDialogLook(), bReplace ? "Replace in Files" : "Find in Files", this, mpcContent->GetMatchFont(), mpcContent->GetCodeFamily());
	muiDialogScopes = CIDEScope::ListOffered(mpcContent, maeDialogScopes);
	cScope.Init();
	for (i = 0; i < muiDialogScopes; i++)
	{
		if (maeDialogScopes[i] == IS_Directory)
		{
			mpDialog->AddDirectoryScope(aszTabs[maeDialogScopes[i]], szDirectory.Text());
		}
		else
		{
			cScope.Capture(mpcContent, maeDialogScopes[i], "");
			szDescription.Init();
			cScope.AppendDescription(mpcContent, &szDescription);
			mpDialog->AddScope(aszTabs[maeDialogScopes[i]], szDescription.Text());
			szDescription.Kill();
		}
	}
	cScope.Kill();
	mpDialog->SetOptions(msQuery.bMatchCase, msQuery.bWholeWords, msQuery.bRegex);
	mpDialog->SetFileMask(msQuery.szFileMask.Text());
	if (bReplace)
	{
		mpDialog->SetReplacing(mszReplace.Text());
	}
	mpDialog->Start(FindDialogScope(meScope), szText.Text());

	szDirectory.Kill();
	szText.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What the dialog starts with: the text selected in the active editor,
// if it is on one line, else what was typed the last time.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::GetInitialText(CChars* pszDest)
{
	Ptr<CTextArea>	pEditor;
	size			uiStart;
	size			uiEnd;

	pEditor = mpcContent->GetDocuments()->GetEditor();
	if (pEditor.IsNotNull() && pEditor->GetSelection(&uiStart, &uiEnd) && (uiEnd > uiStart) && (pEditor->FindLine(uiStart) == pEditor->FindLine(uiEnd)))
	{
		pszDest->AppendSubString(pEditor->GetText(), uiStart, uiEnd);
		return;
	}
	pszDest->Append(msQuery.szText);
}


//////////////////////////////////////////////////////////////////////////
//
// The directory the dialog starts with: the one typed the last time, or
// the active file's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::GetInitialDirectory(CChars* pszDest)
{
	Ptr<CIDEEditorTab>	pTab;
	CFileUtil			cFileUtil;

	if (!mszDirectory.Empty())
	{
		pszDest->Append(mszDirectory);
		return;
	}
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNotNull())
	{
		pszDest->Append(pTab->GetFileName());
		cFileUtil.RemoveLastFromPath(pszDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The place of a result, as a location to open: its file name is made,
// for the caller to kill, if it answers true.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindInFiles::GetPlaceLocation(CArrayChars* paszFiles, SIDEFindPlace* psPlace, SIDELocation* psDest)
{
	if (psPlace->uiFile >= paszFiles->NumElements())
	{
		return false;
	}
	psDest->Init(paszFiles->GetText(psPlace->uiFile));
	psDest->iLine = psPlace->iLine;
	psDest->iColumn = psPlace->iColumn;
	psDest->iLength = psPlace->iLength;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The results pane's source: the place of the result a line's node is of
// (its index in what was found, and one).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindInFiles::GetResultLocation(CIDEResultsPane* pcPane, int64 iData, SIDELocation* psDest)
{
	Ptr<CIDEFindSearch>	pSearch;

	pSearch = AsIDEFindSearch(mpTabs->FindSearch(pcPane));
	if (pSearch.IsNull() || (iData <= 0) || ((size)iData > pSearch->masFound.NumElements()))
	{
		return false;
	}
	return GetPlaceLocation(&pSearch->maszFoundFiles, pSearch->masFound.Get((size)iData - 1), psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Opens what the dialog chose, the text found selected.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindInFiles::OpenFindChoice(void)
{
	SFindInFilesItem*	psItem;
	SIDELocation		sLocation;
	bool				bResult;

	psItem = mpDialog->GetChosen();
	if ((psItem == NULL) || (psItem->uiData >= masPlaces.NumElements()))
	{
		return false;
	}
	if (!GetPlaceLocation(&maszFiles, masPlaces.Get(psItem->uiData), &sLocation))
	{
		return false;
	}
	bResult = mpcContent->GetDocuments()->OpenLocation(&sLocation, true);
	sLocation.szFileName.Kill();
	return bResult;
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
size CIDEFindInFiles::OpenInFindWindow(bool bRerun, bool bReplace)
{
	SIDEFindPlace*	psPlace;
	SIDEFindPlace*	psFound;
	size			uiFile;
	size			uiFiles;
	size			i;
	bool			bMore;

	if (mpTabs.IsNull() || (bRerun ? (mpSearch.IsNull() || mpSearch->msFoundQuery.szText.Empty()) : msQuery.szText.Empty()))
	{
		return 0;
	}
	if (!bRerun)
	{
		//A new find: what it is found with is kept with its tab, for Rerun and for what each is replaced with.
		mpSearch = AsIDEFindSearch(mpTabs->GetSearchForNew());
		mpSearch->mcFoundScope.Capture(mpcContent, meScope, mszDirectory.Text());
		mpSearch->msFoundQuery.Set(&msQuery);
		mpSearch->mbFoundReplacing = bReplace;
		mpSearch->mszFoundReplace.Set(bReplace ? mszReplace.Text() : "");
		mpTabs->SetName(mpSearch, msQuery.szText.Text());
	}
	mcScope.Copy(&mpSearch->mcFoundScope);
	StartSearch(&mpSearch->msFoundQuery);

	if (mpSearch->mbFoundSearch)
	{
		mpSearch->mcFoundSearch.Kill();
	}
	mpSearch->msFoundQuery.InitSearch(&mpSearch->mcFoundSearch);
	mpSearch->mbFoundSearch = true;
	bMore = true;
	while (bMore && (masPlaces.NumElements() < IDE_FIND_RESULTS_MAXIMUM))
	{
		bMore = SearchSome(NULL);
	}

	//The tree's files are those something was found in.
	mpSearch->maszFoundFiles.ReInit();
	mpSearch->masFound.ReInit();
	uiFile = MAX_SIZE;
	uiFiles = 0;
	for (i = 0; (i < masPlaces.NumElements()) && (i < IDE_FIND_RESULTS_MAXIMUM); i++)
	{
		psPlace = masPlaces.Get(i);
		if (psPlace->uiFile != uiFile)
		{
			uiFile = psPlace->uiFile;
			mpSearch->maszFoundFiles.Add(maszFiles.GetText(uiFile));
			uiFiles++;
		}
		psFound = mpSearch->masFound.Add();
		memcpy(psFound, psPlace, sizeof(SIDEFindPlace));
		psFound->uiFile = uiFiles - 1;
	}

	mpSearch->mszFoundTitle.Set(mpSearch->mbFoundReplacing ? "Replace '" : "Occurrences of '");
	mpSearch->mszFoundTitle.Append(mpSearch->msFoundQuery.szText);
	if (mpSearch->mbFoundReplacing)
	{
		mpSearch->mszFoundTitle.Append("' with '");
		mpSearch->mszFoundTitle.Append(mpSearch->mszFoundReplace);
	}
	mpSearch->mszFoundTitle.Append("' ");
	mcScope.AppendName(mpcContent, &mpSearch->mszFoundTitle);
	mpSearch->mszFoundTitle.Append("  ");
	AppendIDECount(&mpSearch->mszFoundTitle, mpSearch->masFound.NumElements(), " match in ", " matches in ");
	AppendIDECount(&mpSearch->mszFoundTitle, uiFiles, " file", " files");
	if (bMore || (masPlaces.NumElements() > IDE_FIND_RESULTS_MAXIMUM))
	{
		mpSearch->mszFoundTitle.Append(", only the first are listed");
	}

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
bool CIDEFindInFiles::CanRerunResults(CIDEResultsPane* pcPane)
{
	Ptr<CIDEFindSearch>	pSearch;

	pSearch = AsIDEFindSearch(mpTabs->FindSearch(pcPane));
	return pSearch.IsNotNull() && pSearch->mbFound && !pSearch->msFoundQuery.szText.Empty() && mpDialog.IsNull();
}


void CIDEFindInFiles::RerunResults(CIDEResultsPane* pcPane)
{
	if (CanRerunResults(pcPane))
	{
		mpSearch = AsIDEFindSearch(mpTabs->FindSearch(pcPane));
		OpenInFindWindow(true, mpSearch->mbFoundReplacing);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog's searcher: a new search.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::FindStart(SFindInFilesQuery* psQuery)
{
	SIDEFindQuery	sQuery;

	mcScope.Capture(mpcContent, (psQuery->uiScope < muiDialogScopes) ? maeDialogScopes[psQuery->uiScope] : IS_Solution, psQuery->szDirectory);
	sQuery.Init();
	sQuery.Set(psQuery);
	StartSearch(&sQuery);
	sQuery.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog's searcher: the button beside the directory.  A chooser of
// folders, from the directory typed, over the dialog.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindInFiles::FindChooseDirectory(const char* szDirectory, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szStart;
	bool		bChosen;

	if (mpDialog.IsNull())
	{
		return false;
	}

	//The chooser starts in the folder of the file it is given.
	szStart.Init(szDirectory);
	cFileUtil.AppendToPath(&szStart, "x");
	mpDirectoryChooser = OMalloc<CFileChooser>(mpDialog->GetDialog()->GetWindow(), mpcContent->GetDialogLook(), "Choose Directory", false, szStart.Text(), (SFileChooserType*)NULL, 0, mpcContent->GetFolderIcon(), mpcContent->GetFileIcon());
	szStart.Kill();
	mpDirectoryChooser->SetChoosesFolder();
	bChosen = mpDirectoryChooser->Show();
	if (bChosen)
	{
		pszDest->Append(mpDirectoryChooser->GetChosen());
	}
	mpDirectoryChooser = NULL;
	return bChosen;
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog's searcher: what is wrong with what is being looked for.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindInFiles::FindProblem(CChars* pszDest)
{
	if (!mbSearch || mcSearch.IsValid())
	{
		return false;
	}
	pszDest->Append("Not a regular expression: ");
	pszDest->Append(mcSearch.GetError());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog's searcher: files are searched until the time is up, or
// there are more results than the dialog lists.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindInFiles::FindStep(CFindInFilesItems* pcDest)
{
	int64	iStart;
	bool	bMore;

	iStart = GetDebugTickCount();
	bMore = true;
	while (bMore && (pcDest->NumItems() <= FIND_IN_FILES_DIALOG_ROWS) && (GetDebugTickCount() - iStart < IDE_FIND_STEP_MILLISECONDS))
	{
		bMore = SearchSome(pcDest);
	}
	return bMore;
}


//////////////////////////////////////////////////////////////////////////
//
// The scope's files (mcScope's), or for a directory the directory to
// list, and nothing found yet.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::StartSearch(SIDEFindQuery* psQuery)
{
	if (mbSearch)
	{
		mcSearch.Kill();
	}
	psQuery->InitSearch(&mcSearch);
	mbSearch = true;
	mszSearchMask.Set(psQuery->szFileMask);
	maszFiles.ReInit();
	maszDirectories.ReInit();
	masPlaces.ReInit();
	muiNextFile = 0;
	if (!mcSearch.IsEmpty() && mcSearch.IsValid())
	{
		mcScope.ListFiles(mpcContent, &maszFiles, &maszDirectories);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog's tab for a scope, its first if it has none for it.
//
//////////////////////////////////////////////////////////////////////////
size CIDEFindInFiles::FindDialogScope(EIDEScope eScope)
{
	size	i;

	for (i = 0; i < muiDialogScopes; i++)
	{
		if (maeDialogScopes[i] == eScope)
		{
			return i;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A little of the search: the next file is searched or, with none left,
// the next directory's files and directories are listed.  False once
// there is nothing left to search.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindInFiles::SearchSome(CFindInFilesItems* pcDest)
{
	CChars	szDirectory;

	if (muiNextFile < maszFiles.NumElements())
	{
		SearchFile(muiNextFile, pcDest);
		muiNextFile++;
	}
	else if (maszDirectories.NumElements() > 0)
	{
		szDirectory.Init(maszDirectories.Tail()->Text());
		maszDirectories.RemoveTail();
		ListDirectory(szDirectory.Text());
		szDirectory.Kill();
	}
	return (muiNextFile < maszFiles.NumElements()) || (maszDirectories.NumElements() > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The directory's files are added to those to search, and its
// directories to those to list, the first of them next.  Hidden ones
// (.git) aren't.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::ListDirectory(const char* szDirectory)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszDirectories;
	size		i;

	cFileUtil.FindAllFiles(szDirectory, &maszFiles, false, false);
	aszDirectories.Init();
	cFileUtil.FindAllDirectories(szDirectory, &aszDirectories, false);
	for (i = aszDirectories.NumElements(); i > 0; i--)
	{
		maszDirectories.Add(aszDirectories.GetText(i - 1));
	}
	aszDirectories.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every place the text is in the file, added to the places found and,
// for the dialog, to pcDest (NULL for none) with its line.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::SearchFile(size uiFile, CFindInFilesItems* pcDest)
{
	CTextFile		cFile;
	SIDEFindPlace*	psPlace;
	const char*		szText;
	const char*		szNewLine;
	const char*		szLineEnd;
	size			uiLength;
	size			uiPosition;
	size			uiLineStart;
	int32			iLine;

	//Only the files the mask lets through.
	if (!IsIDEFileMaskMatch(mszSearchMask.Text(), GetIDEFileNamePart(maszFiles.GetText(uiFile))))
	{
		return;
	}

	cFile.Init();
	if (!mpcContent->GetDocuments()->GetFileText(maszFiles.GetText(uiFile), &cFile, &szText, &uiLength))
	{
		cFile.Kill();
		return;
	}

	uiLineStart = 0;
	iLine = 0;
	uiPosition = mcSearch.Find(szText, uiLength, 0);
	while (uiPosition != TEXT_SEARCH_NOT_FOUND)
	{
		//The line it is on: the lines between the last one found and it are counted.
		for (;;)
		{
			szNewLine = (const char*)memchr(&szText[uiLineStart], '\n', uiPosition - uiLineStart);
			if (szNewLine == NULL)
			{
				break;
			}
			uiLineStart = (size)(szNewLine - szText) + 1;
			iLine++;
		}

		psPlace = masPlaces.Add();
		psPlace->uiFile = uiFile;
		psPlace->uiPosition = uiPosition;
		psPlace->iLine = iLine;
		psPlace->iColumn = (int32)(uiPosition - uiLineStart);
		psPlace->iLength = (int32)mcSearch.GetFoundLength();
		if (pcDest)
		{
			szLineEnd = (const char*)memchr(&szText[uiPosition], '\n', uiLength - uiPosition);
			AddItem(pcDest, uiFile, psPlace, &szText[uiLineStart], szLineEnd ? szLineEnd : &szText[uiLength], masPlaces.NumElements() - 1);
		}
		uiPosition = mcSearch.Find(szText, uiLength, uiPosition + mcSearch.GetFoundLength());
	}
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A result for the dialog: its line without the white space at its
// ends, its tabs as spaces, and a long line only around the text found;
// and its file's name and line.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::AddItem(CFindInFilesItems* pcDest, size uiFile, SIDEFindPlace* psPlace, const char* szLine, const char* szLineEnd, size uiPlace)
{
	CChars		szShown;
	CChars		szLocation;
	const char*	szMatch;
	const char*	szStart;
	size		uiMatchStart;
	size		i;

	szMatch = szLine + psPlace->iColumn;
	szStart = szLine;
	while ((szStart < szMatch) && ((*szStart == ' ') || (*szStart == '\t')))
	{
		szStart++;
	}
	while ((szLineEnd > szMatch + psPlace->iLength) && ((szLineEnd[-1] == ' ') || (szLineEnd[-1] == '\t') || (szLineEnd[-1] == '\r')))
	{
		szLineEnd--;
	}

	szShown.Init();
	if (((size)(szLineEnd - szStart) > IDE_FIND_LINE_LENGTH) && ((size)(szMatch - szStart) > IDE_FIND_LINE_BEFORE))
	{
		szStart = szMatch - IDE_FIND_LINE_BEFORE;
		szShown.Append("...");
	}
	uiMatchStart = szShown.Length() + (size)(szMatch - szStart);
	if ((size)(szLineEnd - szStart) > IDE_FIND_LINE_LENGTH)
	{
		szLineEnd = szStart + IDE_FIND_LINE_LENGTH;
		if (szLineEnd < szMatch + psPlace->iLength)
		{
			szLineEnd = szMatch + psPlace->iLength;
		}
	}
	szShown.AppendSubString(szStart, szLineEnd);
	for (i = 0; i < szShown.Length(); i++)
	{
		if ((szShown.Text()[i] == '\t') || (szShown.Text()[i] == '\r') || (szShown.Text()[i] == '\n'))
		{
			szShown.Text()[i] = ' ';
		}
	}

	szLocation.Init(GetIDEFileNamePart(maszFiles.GetText(uiFile)));
	szLocation.Append(' ');
	szLocation.Append(psPlace->iLine + 1);
	pcDest->Add(szShown.Text(), uiMatchStart, (size)psPlace->iLength, szLocation.Text(), uiFile, uiPlace);
	szLocation.Kill();
	szShown.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog's searcher: where a result is in its file.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindInFiles::FindPreviewPlace(SFindInFilesItem* psItem, CChars* pszTitle, size* puiStart, size* puiLength)
{
	SIDEFindPlace*	psPlace;

	if (psItem->uiData >= masPlaces.NumElements())
	{
		return false;
	}
	psPlace = masPlaces.Get(psItem->uiData);
	pszTitle->Append(maszFiles.GetText(psPlace->uiFile));
	*puiStart = psPlace->uiPosition;
	*puiLength = (size)psPlace->iLength;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog's searcher: a result's file's text.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindInFiles::FindPreviewText(SFindInFilesItem* psItem, CChars* pszText)
{
	CTextFile	cFile;
	const char*	szText;
	size		uiLength;
	bool		bResult;

	if (psItem->uiData >= masPlaces.NumElements())
	{
		return false;
	}
	cFile.Init();
	bResult = mpcContent->GetDocuments()->GetFileText(maszFiles.GetText(masPlaces.Get(psItem->uiData)->uiFile), &cFile, &szText, &uiLength);
	if (bResult)
	{
		pszText->Append(szText, uiLength);
	}
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog's searcher: the preview shows a result.  A file newly shown
// is given to be highlighted.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::FindPreviewShown(SFindInFilesItem* psItem, Ptr<CTextArea> pPreview, bool bNewText)
{
	if (bNewText && (psItem->uiData < masPlaces.NumElements()) && mpDialog.IsNotNull())
	{
		mpcContent->GetEditedFiles()->HighlightPreview(this, maszFiles.GetText(masPlaces.Get(psItem->uiData)->uiFile), pPreview->GetText());
		mpDialog->GetDialog()->GetWindow()->RequestTick(0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The edits thread highlighted a file for the preview: if the preview
// still shows it, it is coloured as its editor would be.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::PreviewHighlighted(const char* szFileName, CArrayHighlights* pacHighlights)
{
	if (mpDialog.IsNotNull() && (strcmp(mpDialog->GetPreviewTitle(), szFileName) == 0))
	{
		ApplyIDEHighlights(mpDialog->GetPreview()->GetTextArea(), pacHighlights);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick of the dialog: while its preview is being highlighted the
// edits thread is asked for what it made, as the main window's ticks ask
// while the dialog isn't shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::DialogTick(void)
{
	if (mpDialog.IsNotNull() && mpcContent->GetEditedFiles()->IsHighlightingPreview())
	{
		mpcContent->GetEditedFiles()->UpdateEditedTabs(GetDebugTickCount());
		if (mpcContent->GetEditedFiles()->IsHighlightingPreview())
		{
			mpDialog->GetDialog()->GetWindow()->RequestTick(20);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much of the found files' paths they all start with, up to and
// with a separator: the tree shows the rest of each file's directory.
//
//////////////////////////////////////////////////////////////////////////
size CIDEFindInFiles::GetCommonDirectoryLength(void)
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
// differ), and under it each result's line, as it is now.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::ShowResults(bool bKeepSelected)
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

	iRoot = mpSearch->mpPane->AddTitle(mpSearch->mszFoundTitle.Text());

	//Every file starts open, however many results there are: the tree only has components for the rows in view.
	uiCommon = GetCommonDirectoryLength();
	cLines.Init(&mpcContent->GetDocuments());
	for (i = 0; i < mpSearch->masFound.NumElements(); i += uiCount)
	{
		psPlace = mpSearch->masFound.Get(i);
		for (uiCount = 1; (i + uiCount < mpSearch->masFound.NumElements()) && (mpSearch->masFound.Get(i + uiCount)->uiFile == psPlace->uiFile); uiCount++)
		{
		}
		szFile = mpSearch->maszFoundFiles.GetText(psPlace->uiFile);
		szName = GetIDEFileNamePart(szFile);
		szText.Init("  ");
		AppendIDECount(&szText, uiCount, " match", " matches");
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
bool CIDEFindInFiles::Step(bool bNext, bool bKeepKeys)
{
	return mpSearch->mpPane->Step(bNext, bKeepKeys);
}


Ptr<CDockPane> CIDEFindInFiles::GetSteppablePane(void) const { return mpTool; }
const char* CIDEFindInFiles::GetSteppableName(void) { return "Find"; }
bool CIDEFindInFiles::HasSteps(void) { return mpSearch.IsNotNull() && mpSearch->mbFound && (mpSearch->masFound.NumElements() > 0); }


//////////////////////////////////////////////////////////////////////////
//
// An edit of the open file szFile (CIDEDocumentAnchors::DocumentChanged): the
// tree's results in it move with their text.  The tree's lines say where
// they were until Poll shows them again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange)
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
int64 CIDEFindInFiles::Poll(int64 iNow)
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
void CIDEFindInFiles::Clear(void)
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
// What is kept of Find in Files in the IDE's settings: the scope and
// directory it last looked in and how it had to match, and the Find tool
// window's preview and its share (the results pane's).
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;
	char*		szValue;

	pcTag = pcSettings->GetTag(IDE_FIND_SETTINGS_TAG);
	if (pcTag == NULL)
	{
		return;
	}
	CIDEScope::FindScope(pcTag->GetStringAttribute(IDE_FIND_SCOPE_ATTRIBUTE), &meScope);
	szValue = pcTag->GetStringAttribute(IDE_FIND_DIRECTORY_ATTRIBUTE);
	if (szValue)
	{
		mszDirectory.Set(szValue);
	}
	msQuery.bMatchCase = ReadIDEBoolAttribute(pcTag, IDE_FIND_MATCH_CASE_ATTRIBUTE, false);
	msQuery.bWholeWords = ReadIDEBoolAttribute(pcTag, IDE_FIND_WORDS_ATTRIBUTE, false);
	msQuery.bRegex = ReadIDEBoolAttribute(pcTag, IDE_FIND_REGEX_ATTRIBUTE, false);
	szValue = pcTag->GetStringAttribute(IDE_FIND_FILE_MASK_ATTRIBUTE);
	if (szValue)
	{
		msQuery.szFileMask.Set(szValue);
	}
	if (mpSearch.IsNotNull())
	{
		mpSearch->mpPane->ReadSettings(pcTag);
	}
}


void CIDEFindInFiles::WriteSettings(CXMLWriter* pcWriter)
{
	pcWriter->Begin(IDE_FIND_SETTINGS_TAG);
	pcWriter->Attribute(IDE_FIND_SCOPE_ATTRIBUTE, CIDEScope::GetScopeName(meScope));
	pcWriter->Attribute(IDE_FIND_DIRECTORY_ATTRIBUTE, mszDirectory.Text());
	pcWriter->Attribute(IDE_FIND_MATCH_CASE_ATTRIBUTE, msQuery.bMatchCase);
	pcWriter->Attribute(IDE_FIND_WORDS_ATTRIBUTE, msQuery.bWholeWords);
	pcWriter->Attribute(IDE_FIND_REGEX_ATTRIBUTE, msQuery.bRegex);
	pcWriter->Attribute(IDE_FIND_FILE_MASK_ATTRIBUTE, msQuery.szFileMask.Text());
	if (mpSearch.IsNotNull())
	{
		mpSearch->mpPane->WriteSettings(pcWriter);
	}
	pcWriter->End();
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
bool CIDEFindInFiles::GetReplacement(const char* szText, size uiLength, SIDEFindPlace* psPlace, CChars* pszDest)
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
bool CIDEFindInFiles::CanReplaceFound(void)
{
	return mpSearch.IsNotNull() && mpSearch->mbFound && mpSearch->mbFoundReplacing && (mpSearch->masFound.NumElements() > 0) && mpDialog.IsNull();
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
size CIDEFindInFiles::ReplaceFound(CArrayInt* paiResults)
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

	//What is left to replace, if anything, is found again.
	OpenInFindWindow(true, true);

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
// Every result replaced.  With bAsk the user is asked first, how many
// there are in how many files said: the dialog's Replace All, which
// hasn't shown them.
//
//////////////////////////////////////////////////////////////////////////
size CIDEFindInFiles::ReplaceAllFound(bool bAsk)
{
	CChars	szQuestion;
	bool	bReplace;

	if (!CanReplaceFound())
	{
		return 0;
	}
	if (bAsk)
	{
		szQuestion.Init("Replace ");
		AppendIDECount(&szQuestion, mpSearch->masFound.NumElements(), " occurrence of '", " occurrences of '");
		szQuestion.Append(msQuery.szText);
		szQuestion.Append("' with '");
		szQuestion.Append(mpSearch->mszFoundReplace);
		szQuestion.Append("' in ");
		AppendIDECount(&szQuestion, mpSearch->maszFoundFiles.NumElements(), " file?", " files?");
		mpReplaceDialog = OMalloc<CMessageDialog>(mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Replace in Files", szQuestion.Text());
		szQuestion.Kill();
		mpReplaceDialog->GetDialog()->SetOKCaption("Replace");
		bReplace = mpReplaceDialog->Show();
		mpReplaceDialog = NULL;
		if (!bReplace)
		{
			return 0;
		}
	}
	return ReplaceFound(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The results of the tree's selected row replaced: the result it is, or
// every result under it (a file's, or all of them from the first row).
//
//////////////////////////////////////////////////////////////////////////
size CIDEFindInFiles::ReplaceSelectedFound(void)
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
	aiResults.Kill();
	return uiReplaced;
}


//////////////////////////////////////////////////////////////////////////
//
// The results that are a node or under it, in the tree's order, which is
// the order they were found in.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::AddNodeResults(int32 iNode, CArrayInt* paiResults)
{
	Ptr<CTreeContainer>	pTree;
	int64				iData;
	int32				iChild;

	pTree = mpSearch->mpPane->GetTree();
	iData = mpSearch->mpPane->GetResultData(iNode);
	if ((iData > 0) && ((size)iData <= mpSearch->masFound.NumElements()))
	{
		paiResults->Add((int)(iData - 1));
	}
	for (iChild = pTree->GetFirstChild(iNode); iChild != TREE_NO_NODE; iChild = pTree->GetNextSibling(iChild))
	{
		AddNodeResults(iChild, paiResults);
	}
}


void CIDEFindInFiles::ReplaceAllClicked(void) { ReplaceAllFound(false); }
void CIDEFindInFiles::ReplaceSelectedClicked(void) { ReplaceSelectedFound(); }


//////////////////////////////////////////////////////////////////////////
//
// A name against one piece of a mask: * is any characters and ? any one,
// letters whatever their case.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDEMaskPieceMatch(const char* szPiece, size uiPiece, const char* szName)
{
	size	uiStar;
	size	uiStarName;
	size	i;
	size	j;

	uiStar = MAX_SIZE;
	uiStarName = 0;
	i = 0;
	j = 0;
	while (szName[j] != '\0')
	{
		if ((i < uiPiece) && ((szPiece[i] == '?') || (ToLower(szPiece[i]) == ToLower(szName[j]))))
		{
			i++;
			j++;
		}
		else if ((i < uiPiece) && (szPiece[i] == '*'))
		{
			uiStar = i;
			uiStarName = j;
			i++;
		}
		else if (uiStar != MAX_SIZE)
		{
			i = uiStar + 1;
			uiStarName++;
			j = uiStarName;
		}
		else
		{
			return false;
		}
	}
	while ((i < uiPiece) && (szPiece[i] == '*'))
	{
		i++;
	}
	return i == uiPiece;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file's name is one a file mask lets through: the mask is
// names with * and ?, parted by commas or semicolons ("*.cpp, *.h"); the
// name must be one of them, unless there are none, and none of those
// with a ! before them ("*.h, !Test*").  An empty mask lets every file
// through.
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEFileMaskMatch(const char* szMask, const char* szFileName)
{
	const char*	szPiece;
	const char*	szEnd;
	bool		bAny;
	bool		bMatched;
	bool		bNot;

	bAny = false;
	bMatched = false;
	for (szPiece = szMask; *szPiece != '\0'; szPiece = (*szEnd == '\0') ? szEnd : szEnd + 1)
	{
		while ((*szPiece == ' ') || (*szPiece == '\t'))
		{
			szPiece++;
		}
		for (szEnd = szPiece; (*szEnd != '\0') && (*szEnd != ',') && (*szEnd != ';'); szEnd++)
		{
		}
		bNot = (*szPiece == '!');
		if (bNot)
		{
			szPiece++;
		}
		while ((szEnd > szPiece) && ((szEnd[-1] == ' ') || (szEnd[-1] == '\t')))
		{
			szEnd--;
		}
		if (szEnd > szPiece)
		{
			if (bNot)
			{
				if (IsIDEMaskPieceMatch(szPiece, (size)(szEnd - szPiece), szFileName))
				{
					return false;
				}
			}
			else
			{
				bAny = true;
				bMatched = bMatched || IsIDEMaskPieceMatch(szPiece, (size)(szEnd - szPiece), szFileName);
			}
		}
		while ((*szEnd == ' ') || (*szEnd == '\t'))
		{
			szEnd++;
		}
	}
	return !bAny || bMatched;
}


Ptr<CFindInFilesDialog> CIDEFindInFiles::GetFind(void) const { return mpDialog; }
Ptr<CTreeContainer> CIDEFindInFiles::GetFindTree(void) { return mpSearch.IsNotNull() ? mpSearch->mpPane->GetTree() : Ptr<CTreeContainer>(); }
Ptr<CIDEResultsPane> CIDEFindInFiles::GetResultsPane(void) { return mpSearch.IsNotNull() ? mpSearch->mpPane : Ptr<CIDEResultsPane>(); }
Ptr<CDockPane> CIDEFindInFiles::GetTool(void) const { return mpTool; }


//////////////////////////////////////////////////////////////////////////
//
// A renamed file's results, in every tab, by its new name: shown again as
// after edits.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::FileRenamed(const char* szFrom, const char* szTo)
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


//////////////////////////////////////////////////////////////////////////
//
// The IDE is closing: its previews let go of the documents (CleanupPlan3
// H5).
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::Detach(void)
{
	mpcContent->GetEditedFiles()->ForgetPreviewAsker(this);
	if (mpTabs.IsNotNull())
	{
		mpTabs->Detach();
	}
}


const char* CIDEFindInFiles::GetResultsWindowName(void) { return "find"; }


bool CIDEFindInFiles::RerunsResults(void) { return true; }
