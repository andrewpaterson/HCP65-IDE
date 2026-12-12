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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Timer.h"
#include "BaseLib/MarkupTag.h"
#include "BaseLib/XMLWriter.h"
#include "BaseLib/FileUtil.h"
#include "WindowLib/Label.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/TextField.h"
#include "IDEContent.h"
#include "IDEIcons.h"
#include "IDEDuplicates.h"


#define IDE_DUPLICATES_SETTINGS_TAG			"FindDuplicates"
#define IDE_DUPLICATES_SCOPE_ATTRIBUTE		"Scope"
#define IDE_DUPLICATES_DIRECTORY_ATTRIBUTE	"Directory"
#define IDE_DUPLICATES_LITERALS_ATTRIBUTE	"Literals"
#define IDE_DUPLICATES_STATEMENTS_ATTRIBUTE	"Statements"
#define IDE_DUPLICATES_TOKENS_ATTRIBUTE		"Tokens"
#define IDE_DUPLICATES_SLICE				30		//Milliseconds of searching at each window tick.
#define IDE_DUPLICATES_REFRESH				500		//Milliseconds after the last edit that moved a place until the tree shows it.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mpDialog = NULL;
	meScope = IS_Solution;
	mszDirectory.Init();
	mbLiteralsFree = false;
	muiMinimumStatements = IDE_DUPLICATES_MINIMUM_STATEMENTS;
	muiMinimumTokens = IDE_DUPLICATES_MINIMUM_TOKENS;
	mszWhatFile.Init();
	miWhatLine = 0;
	miWhatColumn = 0;
	miWhatEndLine = 0;
	miWhatEndColumn = 0;
	mbSearching = false;
	mcScope.Init();
	maszFiles.Init();
	masGroups.Init();
	masPlaces.Init();
	mcSearch.Init(pcContent, &maszFiles, &masGroups, &masPlaces);
	mszFoundTitle.Init();
	mbFound = false;
	mbMoved = false;
	miMoved = 0;
	mpPane = NULL;
	mpTool = NULL;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpDialog);
	U_Enum(meScope);
	U_String(mszDirectory);
	U_Bool(mbLiteralsFree);
	U_Size(muiMinimumStatements);
	U_Size(muiMinimumTokens);
	U_String(mszWhatFile);
	U_Int32(miWhatLine);
	U_Int32(miWhatColumn);
	U_Int32(miWhatEndLine);
	U_Int32(miWhatEndColumn);
	U_Bool(mbSearching);
	U_Unknown(CIDEScope, mcScope);
	U_Unknown(CIDEDuplicateSearch, mcSearch);
	U_Unknown(CArrayChars, maszFiles);
	U_Unknown(CArrayIDEDuplicateGroups, masGroups);
	U_Unknown(CArrayIDEDuplicatePlaces, masPlaces);
	U_String(mszFoundTitle);
	U_Bool(mbFound);
	U_Bool(mbMoved);
	U_Int64(miMoved);
	M_Pointer(mpPane);
	M_Pointer(mpTool);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::Free(void)
{
	StopSearch();
	mcSearch.Kill();
	mszFoundTitle.Kill();
	masPlaces.Kill();
	masGroups.Kill();
	maszFiles.Kill();
	mcScope.Kill();
	mszWhatFile.Kill();
	mszDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Find Duplicates (Control+Alt+Shift+D; IntelliJ IDEA's Locate Duplicates
// has no key) on the Edit menu, after Find in Files.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Edit.FindDuplicates", "Find Duplicates...", "Control+Alt+Shift+D", Ptr<CImageCel>(), this, &CIDEDuplicates::QueueFindDuplicates)->SetEnabledCheck(this, &CIDEDuplicates::CanFindDuplicates);
}


void CIDEDuplicates::AddEditItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Edit.FindDuplicates"));
}


//////////////////////////////////////////////////////////////////////////
//
// The Duplicates tool window: the tree of what was found.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::CreatePane(SDockPlace* psPlace)
{
	OMallocHeld<CIDEResultsPane>(mpPane, mpcContent, this, "duplicates", true);
	mpPane->AddViewCommands();
	mpTool = mpcContent->GetDock()->AddPane(IDE_DUPLICATES_ID, "Duplicates", NULL, mpPane->GetComponent(), DPK_Tool, psPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the active editor is of a C or C++ file, which Find Duplicates
// can look in.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicates::CanFindDuplicates(void)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	return pTab.IsNotNull() && (FindSourceFileKind(pTab->GetFileName()) != SFK_Other) && mpDialog.IsNull();
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog is shown at the next tick: ShowModal can't be called from
// the input (a key or a menu click) that asks for it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::QueueFindDuplicates(void)
{
	if (CanFindDuplicates())
	{
		mpcContent->GetWindow()->Post(this, &CIDEDuplicates::ShowQueuedDialog);
	}
}


void CIDEDuplicates::ShowQueuedDialog(void) { ShowDialog(); }


//////////////////////////////////////////////////////////////////////////
//
// What is looked for is what the active editor has selected, or the
// function its caret is in (TakeWhat); the dialog says which, and asks
// for the scope, as IntelliJ's asks for the analysis scope, and whether
// literals may be others.  Find starts the search.  False if nothing can
// be looked for there (the status line says why) or it was cancelled.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicates::ShowDialog(void)
{
	Ptr<CComboBox>		pScope;
	Ptr<CTextField>		pDirectory;
	Ptr<CCheckBox>		pLiterals;
	Ptr<CLabel>			pWhat;
	const char*			aszScopes[IS_Count];
	EIDEScope			aeScopes[IS_Count];
	CFileUtil			cFileUtil;
	CChars				szDirectory;
	CChars				szWhyNot;
	CChars				szOldFile;
	int32				iOldLine;
	int32				iOldColumn;
	int32				iOldEndLine;
	int32				iOldEndColumn;
	size				uiScopes;
	size				i;
	int					iSelected;
	bool				bResult;

	//Where the last search looked, which Rerun looks at again unless this one is started (CleanupPlan3 W8: a
	//cancelled one's was kept).
	szOldFile.Init(mszWhatFile);
	iOldLine = miWhatLine;
	iOldColumn = miWhatColumn;
	iOldEndLine = miWhatEndLine;
	iOldEndColumn = miWhatEndColumn;
	if (!TakeWhat())
	{
		szOldFile.Kill();
		return false;
	}
	StopSearch();
	szWhyNot.Init();
	if (!mcSearch.Parse(mszWhatFile.Text(), miWhatLine, miWhatColumn, miWhatEndLine, miWhatEndColumn, mbLiteralsFree, &szWhyNot))
	{
		szWhyNot.Insert(0, "Find Duplicates: ");
		mpcContent->ShowStatus(szWhyNot.Text());
		szWhyNot.Kill();
		StopSearch();
		PutWhatBack(szOldFile.Text(), iOldLine, iOldColumn, iOldEndLine, iOldEndColumn);
		szOldFile.Kill();
		return false;
	}
	szWhyNot.Kill();

	uiScopes = CIDEScope::ListOffered(mpcContent, aeScopes, aszScopes);
	iSelected = 0;
	for (i = 0; i < uiScopes; i++)
	{
		if (aeScopes[i] == meScope)
		{
			iSelected = (int)i;
		}
	}
	szDirectory.Init(mszDirectory);
	if (szDirectory.Empty())
	{
		szDirectory.Set(mszWhatFile);
		cFileUtil.RemoveLastFromPath(&szDirectory);
	}

	OMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Find Duplicates");
	pWhat = mpDialog->GetForm()->CreateLabel(mcSearch.GetWhat(), true);  //The dialog's: one of the main window's isn't drawn in it.
	mpDialog->AddEditor("Of:", pWhat);
	pScope = mpDialog->AddComboBox("Scope:", aszScopes, uiScopes, iSelected);
	pDirectory = mpDialog->AddTextField("Directory:", szDirectory.Text());
	pLiterals = mpDialog->AddCheckBox("Literals may differ", mbLiteralsFree);
	mpDialog->SetOKCaption("Find");
	szDirectory.Kill();

	bResult = false;
	if (mpDialog->Show(520))
	{
		iSelected = pScope->GetSelected();
		SetSettings(((iSelected >= 0) && ((size)iSelected < uiScopes)) ? aeScopes[iSelected] : IS_Solution, pDirectory->GetText(), pLiterals->IsTicked());
		bResult = Start(false, false);
	}
	else
	{
		StopSearch();
		PutWhatBack(szOldFile.Text(), iOldLine, iOldColumn, iOldEndLine, iOldEndColumn);
	}
	szOldFile.Kill();
	mpDialog = NULL;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Where what is looked for is, as it was before TakeWhat: what was
// parsed for the other has been let go of (StopSearch), so Rerun parses
// this again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::PutWhatBack(const char* szFile, int32 iLine, int32 iColumn, int32 iEndLine, int32 iEndColumn)
{
	mszWhatFile.Set(szFile);
	miWhatLine = iLine;
	miWhatColumn = iColumn;
	miWhatEndLine = iEndLine;
	miWhatEndColumn = iEndColumn;
}


//////////////////////////////////////////////////////////////////////////
//
// Where what is looked for is, from the active editor: its selection, or
// its caret.  False if there is no editor.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicates::TakeWhat(void)
{
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CTextArea>		pEditor;
	size				uiStart;
	size				uiEnd;
	size				uiLine;
	size				uiEndLine;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull())
	{
		return false;
	}
	pEditor = pTab->GetEditor();
	if (!pEditor->GetSelection(&uiStart, &uiEnd))
	{
		uiStart = pEditor->GetCaretPosition();
		uiEnd = uiStart;
	}
	uiLine = pEditor->FindLine(uiStart);
	uiEndLine = pEditor->FindLine(uiEnd);
	mszWhatFile.Set(pTab->GetFileName());
	miWhatLine = (int32)uiLine;
	miWhatColumn = (int32)(uiStart - pEditor->GetLineStart(uiLine));
	miWhatEndLine = (int32)uiEndLine;
	miWhatEndColumn = (int32)(uiEnd - pEditor->GetLineStart(uiEndLine));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The search starts: in the scope as the IDE is now, or with bRerun in
// the one it last looked in, and for what TakeWhat last took (Parse,
// unless the dialog found it already).  The tool window shows how far it
// has got, then what was found.  With bWait it is searched to the end
// now; otherwise a little at each window tick (Poll).  False if there is
// nothing to look for.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicates::Start(bool bRerun, bool bWait)
{
	CChars	szWhyNot;

	if (mbSearching)
	{
		StopSearch();
	}
	if (!mcSearch.IsParsed())
	{
		szWhyNot.Init();
		if (!mcSearch.Parse(mszWhatFile.Text(), miWhatLine, miWhatColumn, miWhatEndLine, miWhatEndColumn, mbLiteralsFree, &szWhyNot))
		{
			szWhyNot.Insert(0, "Find Duplicates: ");
			mpcContent->ShowStatus(szWhyNot.Text());
			szWhyNot.Kill();
			StopSearch();
			return false;
		}
		szWhyNot.Kill();
	}
	if (!bRerun)
	{
		mcScope.Capture(mpcContent, meScope, mszDirectory.Text());
	}
	mcSearch.Begin(&mcScope, mbLiteralsFree, muiMinimumStatements, muiMinimumTokens);
	maszFiles.ReInit();
	masGroups.ReInit();
	masPlaces.ReInit();
	if (mpPane.IsNotNull())
	{
		mpPane->ClearMarks();
	}
	mbFound = false;
	mbMoved = false;
	mbSearching = true;

	ShowResults(false);
	if (mpTool.IsNotNull())
	{
		mpcContent->GetDock()->Show(mpTool);
	}
	if (bWait)
	{
		WaitForSearch();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The search under way goes to its end now.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::WaitForSearch(void)
{
	while (mbSearching && SearchSome(MAX_INT64))
	{
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was being looked for is let go of, and what was parsed for it.
// What was found stays.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::StopSearch(void)
{
	mcSearch.Stop();
	mbSearching = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The next of the scope's files are searched, until the time is
// iUntil (at least one is).  Whether there are more.  After the last,
// the tree shows what was found.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicates::SearchSome(int64 iUntil)
{
	if (mcSearch.SearchSome(iUntil))
	{
		return true;
	}
	FinishSearch();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The search has got to its end: what was found is put in order, and
// shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::FinishSearch(void)
{
	CChars	szStatus;

	mcSearch.Finish();

	mszFoundTitle.Set("Duplicates of ");
	mszFoundTitle.Append(mcSearch.GetWhat());
	mszFoundTitle.Append(' ');
	mcScope.AppendName(mpcContent, &mszFoundTitle);

	StopSearch();
	mbFound = true;
	ShowResults(false);
	szStatus.Init("Find Duplicates: ");
	if (masPlaces.NumElements() == 0)
	{
		szStatus.Append("no duplicates found.");
	}
	else
	{
		AppendIDECount(&szStatus, masPlaces.NumElements(), " place", " places")->Append(" found.");
	}
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
}


//The order of the groups: the whole first, then the biggest, then as they are in the function.
//The order of the places: by group, then file, then where in it.
//////////////////////////////////////////////////////////////////////////
//
// What a group is, as its tree row says: "Lines 12 to 15, 4 statements,
// 37 tokens".
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::AppendGroupName(SIDEDuplicateGroup* psGroup, CChars* pszDest)
{
	if (psGroup->bWhole && (mcSearch.GetKind() == IDK_Function))
	{
		pszDest->Append("The whole body");
	}
	else if (psGroup->iEndLine > psGroup->iLine)
	{
		pszDest->Append("Lines ")->Append(psGroup->iLine + 1)->Append(" to ")->Append(psGroup->iEndLine + 1);
	}
	else
	{
		pszDest->Append("Line ")->Append(psGroup->iLine + 1);
	}
	if (psGroup->uiStatements > 0)
	{
		AppendIDECount(pszDest->Append(", "), psGroup->uiStatements, " statement", " statements");
	}
	AppendIDECount(pszDest->Append(", "), psGroup->uiTokens, " token", " tokens");
}


//////////////////////////////////////////////////////////////////////////
//
// The tree: under what was looked for (with how far the search has got,
// while it goes on), each part of it written again (a function's, not
// for a selection, which is the one part), under it each file, and under
// each file each place's first line, as it is now.  Places removed aren't
// shown, nor a part or a file with none left, and the counts are of what
// is shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::ShowResults(bool bKeepSelected)
{
	Ptr<CTreeContainer>	pTree;
	CIDEFileLines		cLines;
	SIDEDuplicatePlace*	psPlace;
	SIDEDuplicateGroup*	psGroup;
	CChars				szText;
	CChars				szTitle;
	const char*			szFile;
	size				uiCount;
	size				uiEnd;
	size				uiFileEnd;
	size				uiShown;
	size				uiParts;
	size				i;
	size				j;
	size				k;
	int64				iSelectedData;
	int32				iRoot;
	int32				iGroup;
	int32				iFile;

	if (mpPane.IsNull())
	{
		return;
	}
	pTree = mpPane->GetTree();
	iSelectedData = mpPane->BeginShow(bKeepSelected);
	if (mbSearching)
	{
		szTitle.Init("Duplicates of ");
		szTitle.Append(mcSearch.GetWhat());
		szTitle.Append(": searching, ")->Append((uint32)mcSearch.NumSearched())->Append(" of ")->Append((uint32)mcSearch.NumToSearch())->Append(" files");
		pTree->AddNode(TREE_NO_NODE, szTitle.Text(), NULL, 0);
		szTitle.Kill();
		mpPane->EndShow(iSelectedData);
		return;
	}
	if (!mbFound)
	{
		mpPane->EndShow(iSelectedData);
		return;
	}

	//How many places are shown, and in how many parts: those removed aren't, nor a part with none left.
	uiShown = 0;
	uiParts = 0;
	for (i = 0; i < masPlaces.NumElements(); i = uiEnd)
	{
		uiEnd = FindGroupEnd(i);
		uiCount = CountShown(i, uiEnd);
		uiShown += uiCount;
		uiParts += (uiCount > 0) ? 1 : 0;
	}
	szTitle.Init(mszFoundTitle);
	szTitle.Append("  ");
	AppendIDECount(&szTitle, uiShown, " place", " places");
	if (mcSearch.GetKind() == IDK_Function)
	{
		AppendIDECount(szTitle.Append(", "), uiParts, " part", " parts");
	}
	iRoot = mpPane->AddTitle(szTitle.Text());
	szTitle.Kill();

	cLines.Init(&mpcContent->GetDocuments());
	for (i = 0; i < masPlaces.NumElements(); i = uiEnd)
	{
		psGroup = masGroups.Get(masPlaces.Get(i)->uiGroup);
		uiEnd = FindGroupEnd(i);
		uiCount = CountShown(i, uiEnd);
		if (uiCount == 0)
		{
			continue;
		}
		iGroup = iRoot;
		if (mcSearch.GetKind() == IDK_Function)
		{
			szTitle.Init();
			AppendGroupName(psGroup, &szTitle);
			szText.Init("  ");
			AppendIDECount(&szText, uiCount, " place", " places");
			iGroup = mpPane->AddGroup(iRoot, szTitle.Text(), szText.Text());
			pTree->SetExpanded(iGroup, true);
			szText.Kill();
			szTitle.Kill();
		}
		for (j = i; j < uiEnd; j = uiFileEnd)
		{
			//A file's places in the part, together.
			psPlace = masPlaces.Get(j);
			for (uiFileEnd = j + 1; (uiFileEnd < uiEnd) && (masPlaces.Get(uiFileEnd)->uiFile == psPlace->uiFile); uiFileEnd++)
			{
			}
			uiCount = CountShown(j, uiFileEnd);
			if (uiCount == 0)
			{
				continue;
			}
			szFile = maszFiles.GetText(psPlace->uiFile);
			szText.Init("  ");
			AppendIDECount(&szText, uiCount, " place", " places");
			iFile = mpPane->AddFileGroup(iGroup, szFile, szText.Text());
			szText.Kill();
			for (k = j; k < uiFileEnd; k++)
			{
				if (!mpPane->IsResultRemoved((int64)k + 1))
				{
					psPlace = masPlaces.Get(k);
					mpPane->AddResult(iFile, &cLines, szFile, psPlace->iLine, psPlace->iColumn, -1, NULL, (int64)k + 1);
				}
			}
		}
	}
	cLines.Kill();
	mpPane->EndShow(iSelectedData);
}


//////////////////////////////////////////////////////////////////////////
//
// The place after the last of the part uiFirst's place is in (the places
// are by part, then by file).
//
//////////////////////////////////////////////////////////////////////////
size CIDEDuplicates::FindGroupEnd(size uiFirst)
{
	size	uiEnd;

	for (uiEnd = uiFirst + 1; (uiEnd < masPlaces.NumElements()) && (masPlaces.Get(uiEnd)->uiGroup == masPlaces.Get(uiFirst)->uiGroup); uiEnd++)
	{
	}
	return uiEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the places from uiFirst to before uiEnd aren't removed.
//
//////////////////////////////////////////////////////////////////////////
size CIDEDuplicates::CountShown(size uiFirst, size uiEnd)
{
	size	uiCount;
	size	i;

	uiCount = 0;
	for (i = uiFirst; i < uiEnd; i++)
	{
		uiCount += mpPane->IsResultRemoved((int64)i + 1) ? 0 : 1;
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// Places can be excluded, included and removed, as IntelliJ's.  Places
// removed: the tree is made again without them.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicates::ExcludesResults(void) { return true; }
void CIDEDuplicates::ShowResultsAgain(CIDEResultsPane* pcPane) { ShowResults(true); }


//////////////////////////////////////////////////////////////////////////
//
// The results pane's source: the place a node's data is of (its index in
// masPlaces, and one), all of it selected.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicates::GetResultLocation(CIDEResultsPane* pcPane, int64 iData, SIDELocation* psDest)
{
	SIDEDuplicatePlace*	psPlace;

	if ((iData <= 0) || ((size)iData > masPlaces.NumElements()))
	{
		return false;
	}
	psPlace = masPlaces.Get((size)iData - 1);
	psDest->Init(maszFiles.GetText(psPlace->uiFile));
	psDest->iLine = psPlace->iLine;
	psDest->iColumn = psPlace->iColumn;
	psDest->iLength = (psPlace->iEndLine == psPlace->iLine) ? (psPlace->iEndColumn - psPlace->iColumn) : 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The results pane's Rerun: what was last looked for is looked for again,
// where it was, in the scope as it was then.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicates::CanRerunResults(CIDEResultsPane* pcPane)
{
	return mbFound && !mszWhatFile.Empty() && mpDialog.IsNull() && !mbSearching;
}


void CIDEDuplicates::RerunResults(CIDEResultsPane* pcPane)
{
	if (CanRerunResults(pcPane))
	{
		Start(true, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Next or Previous Occurrence (CIDEOccurrences) steps through the tree's
// places (CIDEResultsPane::Step).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicates::Step(bool bNext, bool bKeepKeys)
{
	return mpPane->Step(bNext, bKeepKeys);
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog's settings, kept for next time: where it looks and whether
// literals may be others.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::SetSettings(EIDEScope eScope, const char* szDirectory, bool bLiteralsFree)
{
	meScope = eScope;
	mszDirectory.Set(szDirectory ? szDirectory : "");
	mbLiteralsFree = bLiteralsFree;
	mpcContent->GetSettings()->WriteSettings();
}


//////////////////////////////////////////////////////////////////////////
//
// The Settings page's: the smallest run of a function's statements that
// is listed (at least one statement and one token).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::SetMinimums(size uiStatements, size uiTokens)
{
	muiMinimumStatements = (uiStatements > 0) ? uiStatements : 1;
	muiMinimumTokens = (uiTokens > 0) ? uiTokens : 1;
	mpcContent->GetSettings()->WriteSettings();
}


//////////////////////////////////////////////////////////////////////////
//
// An edit of the open file szFile (CIDEDocumentAnchors::DocumentChanged): the
// places in it, found so far, move with their text.  The tree's lines say where they
// were until Poll shows them again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange)
{
	SIDEDuplicatePlace*	psPlace;
	size				uiFile;
	size				i;
	bool				bStart;
	bool				bEnd;

	//The places found so far, during a search too (CleanupPlan3 W8: only a finished search's moved); Start empties them.
	uiFile = maszFiles.GetIndex(szFile);
	if (uiFile == ARRAY_ELEMENT_NOT_FOUND)
	{
		return;
	}
	for (i = 0; i < masPlaces.NumElements(); i++)
	{
		psPlace = masPlaces.Get(i);
		if (psPlace->uiFile != uiFile)
		{
			continue;
		}
		bStart = AdjustIDEPlace(&psPlace->iLine, &psPlace->iColumn, psChange);
		bEnd = AdjustIDEPlace(&psPlace->iEndLine, &psPlace->iEndColumn, psChange);
		if (bStart || bEnd)
		{
			mbMoved = true;
			miMoved = GetDebugTickCount();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each window tick: the search goes on for a while (the tree saying how
// far it has got); or, once the edits that moved places have stopped for
// IDE_DUPLICATES_REFRESH, the tree is shown again with the lines as they
// are now.  Milliseconds until it should be looked at again, -1 if not
// until something changes.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEDuplicates::Poll(int64 iNow)
{
	if (mbSearching)
	{
		if (SearchSome(iNow + IDE_DUPLICATES_SLICE))
		{
			ShowResults(false);
			return 0;
		}
		return -1;
	}
	if (!mbMoved)
	{
		return -1;
	}
	if (iNow - miMoved < IDE_DUPLICATES_REFRESH)
	{
		return IDE_DUPLICATES_REFRESH - (iNow - miMoved);
	}
	mbMoved = false;
	ShowResults(true);
	if (mpPane.IsNotNull())
	{
		mpPane->ShowSelected();
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions have gone: so has what was found in them, and a search
// under way stops.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::Clear(void)
{
	StopSearch();
	maszFiles.ReInit();
	masGroups.ReInit();
	masPlaces.ReInit();
	mbFound = false;
	mbMoved = false;
	if (mpPane.IsNotNull())
	{
		mpPane->Clear();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What is kept of Find Duplicates in the IDE's settings: the dialog's
// scope, directory and tick, the Settings page's minimums, and the tool
// window's preview and share (the results pane's).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;
	char*		szValue;

	pcTag = pcSettings->GetTag(IDE_DUPLICATES_SETTINGS_TAG);
	if (pcTag == NULL)
	{
		return;
	}
	CIDEScope::FindScope(pcTag->GetStringAttribute(IDE_DUPLICATES_SCOPE_ATTRIBUTE), &meScope);
	szValue = pcTag->GetStringAttribute(IDE_DUPLICATES_DIRECTORY_ATTRIBUTE);
	if (szValue)
	{
		mszDirectory.Set(szValue);
	}
	mbLiteralsFree = ReadIDEBoolAttribute(pcTag, IDE_DUPLICATES_LITERALS_ATTRIBUTE, false);
	szValue = pcTag->GetStringAttribute(IDE_DUPLICATES_STATEMENTS_ATTRIBUTE);
	if (szValue && (atoi(szValue) > 0))
	{
		muiMinimumStatements = (size)atoi(szValue);
	}
	szValue = pcTag->GetStringAttribute(IDE_DUPLICATES_TOKENS_ATTRIBUTE);
	if (szValue && (atoi(szValue) > 0))
	{
		muiMinimumTokens = (size)atoi(szValue);
	}
	if (mpPane.IsNotNull())
	{
		mpPane->ReadSettings(pcTag);
	}
}


void CIDEDuplicates::WriteSettings(CXMLWriter* pcWriter)
{
	pcWriter->Begin(IDE_DUPLICATES_SETTINGS_TAG);
	pcWriter->Attribute(IDE_DUPLICATES_SCOPE_ATTRIBUTE, CIDEScope::GetScopeName(meScope));
	pcWriter->Attribute(IDE_DUPLICATES_DIRECTORY_ATTRIBUTE, mszDirectory.Text());
	pcWriter->Attribute(IDE_DUPLICATES_LITERALS_ATTRIBUTE, mbLiteralsFree);
	pcWriter->Attribute(IDE_DUPLICATES_STATEMENTS_ATTRIBUTE, (int32)muiMinimumStatements);
	pcWriter->Attribute(IDE_DUPLICATES_TOKENS_ATTRIBUTE, (int32)muiMinimumTokens);
	if (mpPane.IsNotNull())
	{
		mpPane->WriteSettings(pcWriter);
	}
	pcWriter->End();
}


EIDEScope CIDEDuplicates::GetScope(void) const { return meScope; }
char* CIDEDuplicates::GetDirectory(void) { return mszDirectory.Text(); }
bool CIDEDuplicates::IsLiteralsFree(void) const { return mbLiteralsFree; }
bool CIDEDuplicates::IsSearching(void) const { return mbSearching; }  //A search is under way, a little at each tick.
size CIDEDuplicates::GetMinimumStatements(void) const { return muiMinimumStatements; }
size CIDEDuplicates::GetMinimumTokens(void) const { return muiMinimumTokens; }
Ptr<CTreeContainer> CIDEDuplicates::GetTree(void) { return mpPane.IsNotNull() ? mpPane->GetTree() : Ptr<CTreeContainer>(); }
Ptr<CIDEResultsPane> CIDEDuplicates::GetResultsPane(void) { return mpPane; }
Ptr<CDockPane> CIDEDuplicates::GetTool(void) const { return mpTool; }
Ptr<CDockPane> CIDEDuplicates::GetSteppablePane(void) const { return mpTool; }
const char* CIDEDuplicates::GetSteppableName(void) { return "Duplicates"; }
bool CIDEDuplicates::HasSteps(void) { return mbFound && (masPlaces.NumElements() > 0) && mpPane.IsNotNull(); }


//////////////////////////////////////////////////////////////////////////
//
// A renamed file's duplicates by its new name: shown again as after
// edits.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::FileRenamed(const char* szFrom, const char* szTo)
{
	size	i;

	for (i = 0; i < maszFiles.NumElements(); i++)
	{
		if (RenameIDEFileName(maszFiles.Get(i), szFrom, szTo) && mbFound)
		{
			mbMoved = true;
			miMoved = GetDebugTickCount();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE is closing: its previews let go of the documents (CleanupPlan3
// H5).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::Detach(void)
{
	if (mpPane.IsNotNull())
	{
		mpPane->Detach();
	}
}


const char* CIDEDuplicates::GetResultsWindowName(void) { return "duplicates"; }


bool CIDEDuplicates::RerunsResults(void) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// Before its first results the pane says how to fill it, the keys of Find Duplicates
// as the keymap has them now (CIDEResultsPane::UpdateEmpty shows it only
// while the tree is empty: a search always adds its title).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicates::GetEmptyText(CIDEResultsPane* pcPane, CChars* pszDest)
{
	const char*	aszCommands[] = { "Edit.FindDuplicates" };

	AppendIDEEmptyText(mpcContent, "Find duplicates", aszCommands, 1, pszDest);
}
