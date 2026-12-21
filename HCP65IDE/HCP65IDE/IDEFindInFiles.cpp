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
#include "BaseLib/StringHelper.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/DebugOutput.h"
#include "StandardLib/ClassDefines.h"
#include "WindowLib/ScrollPane.h"
#include "IDEContent.h"
#include "IDEFindInFiles.h"


#define IDE_FIND_STEP_MILLISECONDS		8		//How long a step of the dialog's search goes on for.
#define IDE_FIND_SCOPE_ATTRIBUTE			"Scope"
#define IDE_FIND_DIRECTORY_ATTRIBUTE		"Directory"
#define IDE_FIND_MATCH_CASE_ATTRIBUTE	"MatchCase"
#define IDE_FIND_WORDS_ATTRIBUTE			"Words"
#define IDE_FIND_REGEX_ATTRIBUTE			"Regex"
#define IDE_FIND_FILE_MASK_ATTRIBUTE		"FileMask"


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
	mcEngine.Init(pcContent);
	muiDialogScopes = 0;
	mszReplace.Init();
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
	U_Unknown(CIDEFindEngine, mcEngine);
	U_Data(EIDEScope[IS_Count], maeDialogScopes);
	U_Size(muiDialogScopes);
	U_String(mszReplace);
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
	mcEngine.Kill();
	mszReplace.Kill();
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
		bResult = OpenInFindWindow(bReplace) > 0;
	}
	else if (eResult == FIFR_ReplaceAll)
	{
		bResult = (OpenInFindWindow(true) > 0) && (mpcContent->GetFindWindow()->ReplaceAllFound(true) > 0);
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
	static const char*	aszTabs[] = { "In Solution", "In Startup Solution", "In Project", "Current File", "Open Files", "Directory", "This Class" };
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
	OTMallocHeld<CFindInFilesDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), bReplace ? "Replace in Files" : "Find in Files", this, mpcContent->GetMatchFont(), mpcContent->GetCodeFamily());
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
// Opens what the dialog chose, the text found selected.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindInFiles::OpenFindChoice(void)
{
	SFindInFilesItem*	psItem;
	SIDELocation		sLocation;
	bool				bResult;

	psItem = mpDialog->GetChosen();
	if ((psItem == NULL) || (psItem->uiData >= mcEngine.NumPlaces()))
	{
		return false;
	}
	if (!GetIDEFindPlaceLocation(mcEngine.GetFiles(), mcEngine.GetPlace(psItem->uiData), &sLocation))
	{
		return false;
	}
	bResult = mpcContent->GetDocuments()->OpenLocation(&sLocation, true);
	sLocation.szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog's searcher: a new search.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::FindStart(SFindInFilesQuery* psQuery)
{
	SIDEFindQuery	sQuery;
	CIDEScope		cScope;

	cScope.Init();
	cScope.Capture(mpcContent, (psQuery->uiScope < muiDialogScopes) ? maeDialogScopes[psQuery->uiScope] : IS_Solution, psQuery->szDirectory);
	sQuery.Init();
	sQuery.Set(psQuery);
	mcEngine.Start(&sQuery, &cScope);
	sQuery.Kill();
	cScope.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The preview's title, a file's full path, shown as the IDE shows paths
// (CIDEPaths).
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::FindPreviewShownTitle(const char* szTitle, CChars* pszDest)
{
	mpcContent->GetPaths()->AppendShown(pszDest, szTitle);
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
	OTMallocHeld<CFileChooser>(mpDirectoryChooser, mpDialog->GetDialog()->GetWindow(), mpcContent->GetDialogLook(), "Choose Directory", false, szStart.Text(), (SFileChooserType*)NULL, 0, mpcContent->GetFolderIcon(), mpcContent->GetFileIcon());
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
	return mcEngine.GetProblem(pszDest);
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
		bMore = mcEngine.SearchSome(pcDest);
	}
	return bMore;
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
// The dialog's searcher: where a result is in its file.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindInFiles::FindPreviewPlace(SFindInFilesItem* psItem, CChars* pszTitle, size* puiStart, size* puiLength)
{
	SIDEFindPlace*	psPlace;

	if (psItem->uiData >= mcEngine.NumPlaces())
	{
		return false;
	}
	psPlace = mcEngine.GetPlace(psItem->uiData);
	pszTitle->Append(mcEngine.GetFileName(psPlace->uiFile));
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

	if (psItem->uiData >= mcEngine.NumPlaces())
	{
		return false;
	}
	cFile.Init();
	bResult = mpcContent->GetDocuments()->GetFileText(mcEngine.GetFileName(mcEngine.GetPlace(psItem->uiData)->uiFile), &cFile, &szText, &uiLength);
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
	if (bNewText && (psItem->uiData < mcEngine.NumPlaces()) && mpDialog.IsNotNull())
	{
		mpcContent->GetEditedFiles()->HighlightPreview(this, mcEngine.GetFileName(mcEngine.GetPlace(psItem->uiData)->uiFile), pPreview->GetText());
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
	if (mpDialog.IsNotNull() && (StringCompare(mpDialog->GetPreviewTitle(), szFileName) == 0))
	{
		ApplyIDEHighlights(mpDialog->GetPreview()->GetTextArea(), pacHighlights, &mpcContent->GetTodo());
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


Ptr<CFindInFilesDialog> CIDEFindInFiles::GetFind(void) const { return mpDialog; }
//////////////////////////////////////////////////////////////////////////
//
// The IDE is closing: its previews let go of the documents (CleanupPlan3
// H5).
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::Detach(void)
{
	mpcContent->GetEditedFiles()->ForgetPreviewAsker(this);
}


//////////////////////////////////////////////////////////////////////////
//
// What is kept of Find in Files in the IDE's settings, as attributes of
// the Find tool window's tag (CIDEFindWindow's Read and WriteSettings):
// the scope and directory it last looked in and how it had to match.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindInFiles::ReadQuerySettings(CMarkupTag* pcTag)
{
	char*	szValue;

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
}


void CIDEFindInFiles::WriteQuerySettings(CXMLWriter* pcWriter)
{
	pcWriter->Attribute(IDE_FIND_SCOPE_ATTRIBUTE, CIDEScope::GetScopeName(meScope));
	pcWriter->Attribute(IDE_FIND_DIRECTORY_ATTRIBUTE, mszDirectory.Text());
	pcWriter->Attribute(IDE_FIND_MATCH_CASE_ATTRIBUTE, msQuery.bMatchCase);
	pcWriter->Attribute(IDE_FIND_WORDS_ATTRIBUTE, msQuery.bWholeWords);
	pcWriter->Attribute(IDE_FIND_REGEX_ATTRIBUTE, msQuery.bRegex);
	pcWriter->Attribute(IDE_FIND_FILE_MASK_ATTRIBUTE, msQuery.szFileMask.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// The last typed is listed in the Find tool window (CIDEFindWindow::Open):
// as Replace in Files' with bReplace.  How many were found.
//
//////////////////////////////////////////////////////////////////////////
size CIDEFindInFiles::OpenInFindWindow(bool bReplace)
{
	return mpcContent->GetFindWindow()->Open(&msQuery, meScope, mszDirectory.Text(), bReplace, mszReplace.Text());
}


SIDEFindQuery* CIDEFindInFiles::GetQuery(void) { return &msQuery; }
