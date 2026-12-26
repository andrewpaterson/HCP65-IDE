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
#include "CppCompilerLib/CppTokeniser.h"
#include "StandardLib/ClassDefines.h"
#include "BaseLib/TextFile.h"
#include "IDEContent.h"
#include "IDEResultsPane.h"


#define IDE_RESULTS_NAVIGATE_ATTRIBUTE	"NavigateWithSingleClick"
#define IDE_RESULTS_AUTOSCROLL_ATTRIBUTE	"AutoscrollFromSource"
#define IDE_RESULTS_LINE_COLOURS		64		//The most coloured parts a result's line has.
#define IDE_RESULTS_PREVIEW_ATTRIBUTE	"Preview"
#define IDE_RESULTS_SHARE_ATTRIBUTE		"PreviewShare"
#define IDE_RESULTS_TREE_SHARE			450		//Of the pane, out of SPLIT_CONTAINER_WHOLE, until the sash is dragged.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEResultsSource::GetDeclarationLocation(CIDEResultsPane* pcPane, SIDELocation* psDest)
{
	return false;
}


bool CIDEResultsSource::RerunsResults(void) { return false; }
bool CIDEResultsSource::CanRerunResults(CIDEResultsPane* pcPane) { return false; }
void CIDEResultsWindow::AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange) {}
int64 CIDEResultsWindow::Poll(int64 iNow) { return -1; }
void CIDEResultsWindow::ReadSettings(CMarkupTag* pcSettings) {}
void CIDEResultsWindow::WriteSettings(CXMLWriter* pcWriter) {}
void CIDEResultsSource::RerunResults(CIDEResultsPane* pcPane) {}
void CIDEResultsSource::GetEmptyText(CIDEResultsPane* pcPane, CChars* pszDest) {}
bool CIDEResultsSource::ExcludesResults(void) { return false; }
void CIDEResultsSource::ShowResultsAgain(CIDEResultsPane* pcPane) {}
bool CIDEResultsSource::RemovesResults(void) { return true; }
void CIDEResultsSource::ExcludedResultsChanged(CIDEResultsPane* pcPane) {}
void CIDEResultsSource::ShowResultDetail(CIDEResultsPane* pcPane) {}
bool CIDEResultsSource::IsResultResolved(CIDEResultsPane* pcPane, int64 iData) { return false; }
bool CIDEResultsSource::IsResultChanged(CIDEResultsPane* pcPane, int64 iData) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// "Find usages of a symbol with Alt+F7": the keys as menus show them,
// from the keymap as it is now.
//
//////////////////////////////////////////////////////////////////////////
void AppendIDEEmptyText(CIDEContent* pcContent, const char* szText, const char** aszCommands, size uiCommands, CChars* pszDest)
{
	CArrayChars			aszKeys;
	CChars				szKeys;
	Ptr<CCommand>		pCommand;
	CComponentInput*	pcInput;
	size				i;

	pszDest->Append(szText);
	aszKeys.Init();
	pcInput = pcContent->GetWindow()->GetComponentInput();
	for (i = 0; i < uiCommands; i++)
	{
		pCommand = pcContent->GetCommands()->Find(aszCommands[i]);
		szKeys.Init();
		if (pCommand.IsNotNull() && pCommand->AppendKeysText(&szKeys, pcInput) && !szKeys.Empty())
		{
			aszKeys.Add(szKeys.Text());
		}
		szKeys.Kill();
	}
	for (i = 0; i < aszKeys.NumElements(); i++)
	{
		if (i == 0)
		{
			pszDest->Append(" with ");
		}
		else
		{
			pszDest->Append((i + 1 == aszKeys.NumElements()) ? " or " : ", ");
		}
		pszDest->Append(aszKeys.Get(i)->Text());
	}
	aszKeys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szNoun is what a result is called when there are none to step to
// ("usages", "matches").  With bSelectOnOpen a result opened from the tree
// has its text selected, as one stepped to always has.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::Init(CIDEContent* pcContent, CIDEResultsSource* pcSource, const char* szNoun, bool bSelectOnOpen)
{
	PreInit();
	mpcContent = pcContent;
	mpcSource = pcSource;
	mszNoun.Init(szNoun);
	mbSelectOnOpen = bSelectOnOpen;
	mbNavigateOnSelect = false;
	mbShowing = false;
	mbAutoscroll = false;
	mbEmptyShown = false;
	maiExcluded.Init();
	maiRemoved.Init();
	masRows.Init();
	maszRowFiles.Init();
	muiLastRowFile = MAX_SIZE;

	OTMallocHeld<CTreeContainer>(mpTree, mpcContent->GetWindow(), mpcContent->GetTheme());
	mpTree->SetAlignment(CSH_Stretch, CSV_Top);
	mpTree->GetShowingEvent()->Add(this, &CIDEResultsPane::NodeShowing);
	mpTree->GetActivationEvent()->Add(this, &CIDEResultsPane::ResultActivated);

	//As IntelliJ's: enter and double clicking go to a result (the list's own actions), Jump to Source (F4) goes to the
	//declaration, and escape goes back to the editor.  Space doesn't open a result as a list's does: it does
	//nothing here.
	mpTree->SetInputActionsEnabled(CIC_Space, false);
	mpTree->SetInputActionsEnabled(CIC_JumpToSource, false);
	mpEscapeAction = mpTree->AddInputAction(CIC_ClearSelection, this, &CIDEResultsPane::ReturnToEditor);
	mpJumpAction = mpTree->AddInputAction(CIC_JumpToSource, this, &CIDEResultsPane::JumpToSource);
	mpCopyAction = mpTree->AddInputAction(CIC_Copy, this, &CIDEResultsPane::CopySelectedRow);

	//Typing finds a row, as in every tree.  Asked for after the escape action above is added, so that one is called
	//first and can leave the keys here when escape only ends a find (ReturnToEditor).
	mpTree->SetTypeToFind(true);
	OTMallocHeld<CScrollPane>(mpScrollPane, mpcContent->GetWindow(), mpcContent->GetTheme());
	mpScrollPane->SetContent(mpTree);
	mpScrollPane->SetAlignment(CSH_Stretch, CSV_Stretch);

	//The selected result's code, right of the tree.
	OTMallocHeld<CCodePreview>(mpPreview, mpcContent->GetWindow(), mpcContent->GetTheme(), mpcContent->GetDimFont(), mpcContent->GetCodeFamily());
	OTMallocHeld<CIDELocationPreview>(mpLocationPreview, mpcContent, mpPreview);
	OTMallocHeld<CSplitContainer>(mpSplit, mpcContent->GetWindow(), mpcContent->GetTheme(), true);
	mpSplit->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpSplit->SetComponents(mpScrollPane, mpPreview);
	mpSplit->SetShare(IDE_RESULTS_TREE_SHARE);
	mpSplit->GetShareEvent()->Add(this, &CIDEResultsPane::ShareChanged);
	mpTree->GetSelectionEvent()->Add(this, &CIDEResultsPane::ResultSelected);

	//The toolbar, down the left.
	OTMallocHeld<CCommandSet>(mpCommands);
	OTMallocHeld<CToolbar>(mpToolbar, mpcContent->GetWindow(), mpcContent->GetTheme(), true);
	mpToolbar->SetAlignment(CSH_Left, CSV_Stretch);
	if (mpcSource->RerunsResults())
	{
		AddCommand("Results.Rerun", "Rerun", ITI_Rerun, &CIDEResultsPane::Rerun, &CIDEResultsPane::CanRerun, NULL);
	}
	AddCommand("Results.Previous", "Previous Occurrence", ITI_Previous, &CIDEResultsPane::StepPrevious, &CIDEResultsPane::CanStepPrevious, NULL);
	AddCommand("Results.Next", "Next Occurrence", ITI_Next, &CIDEResultsPane::StepNext, &CIDEResultsPane::CanStepNext, NULL);
	AddCommand("Results.ExpandAll", "Expand All", ITI_ExpandAll, &CIDEResultsPane::ExpandAll, &CIDEResultsPane::HasResults, NULL);
	AddCommand("Results.CollapseAll", "Collapse All", ITI_CollapseAll, &CIDEResultsPane::CollapseAll, &CIDEResultsPane::HasResults, NULL);

	//The tree's context menu.  Its keys are the tree's own actions above: the commands only show them.
	CreateMenu(mpMenu);
	mpMenu->AddItem(CreateCommand("Results.JumpToSource", "Jump to Source", "F4", ITI_Count, &CIDEResultsPane::JumpToSource, &CIDEResultsPane::HasSelectedRow, NULL));
	mpMenu->AddItem(CreateCommand("Results.Copy", "Copy", "Control+C", ITI_Count, &CIDEResultsPane::CopySelectedRow, &CIDEResultsPane::HasSelectedRow, NULL));
	if (mpcSource->ExcludesResults())
	{
		//IntelliJ's usage view's, on its keys: Delete, Insert (CIC_Include) and Control+X (the tree's Cut).
		mpExcludeCommand = CreateCommand("Results.Exclude", "Exclude", "Delete", ITI_Count, &CIDEResultsPane::ExcludeSelected, &CIDEResultsPane::CanExclude, NULL);
		mpIncludeCommand = CreateCommand("Results.Include", "Include", "Insert", ITI_Count, &CIDEResultsPane::IncludeSelected, &CIDEResultsPane::CanInclude, NULL);
		mpMenu->AddItem(mpExcludeCommand);
		mpMenu->AddItem(mpIncludeCommand);
		AddDeleteAction();
		mpIncludeAction = mpTree->AddInputAction(CIC_Include, this, &CIDEResultsPane::IncludeSelected);
		if (mpcSource->RemovesResults())
		{
			mpRemoveCommand = CreateCommand("Results.Remove", "Remove", "Control+X", ITI_Count, &CIDEResultsPane::RemoveSelected, &CIDEResultsPane::CanRemove, NULL);
			mpMenu->AddItem(mpRemoveCommand);
			mpRemoveAction = mpTree->AddInputAction(CIC_Cut, this, &CIDEResultsPane::RemoveSelected);
		}
	}
	mpMenu->AddSeparator();
	mpMenu->AddItem(mpCommands->Find("Results.ExpandAll"));
	mpMenu->AddItem(mpCommands->Find("Results.CollapseAll"));
	mpTree->SetContextMenu(mpMenu);

	OTMallocHeld<CGridContainer>(mpPanel, mpcContent->GetWindow());
	mpPanel->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpPanel->AddComponent(mpToolbar, 0, 0, 1, 1, 0, 1);
	mpPanel->AddComponent(mpSplit, 1, 0, 1, 1, 1, 1);
	UpdateEmpty();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::Class(void)
{
	CIDEFeature::Class();
	U_Pointer(mpcSource);
	M_Pointer(mpTree);
	M_Pointer(mpScrollPane);
	M_Pointer(mpEscapeAction);
	M_Pointer(mpJumpAction);
	M_Pointer(mpCopyAction);
	M_Pointer(mpDeleteAction);
	M_Pointer(mpDeleteCommand);
	M_Pointer(mpMenu);
	M_Pointer(mpPanel);
	M_Pointer(mpToolbar);
	M_Pointer(mpCommands);
	M_Pointer(mpSplit);
	M_Pointer(mpEmptyLabel);
	U_Bool(mbEmptyShown);
	M_Pointer(mpPreview);
	M_Pointer(mpLocationPreview);
	U_String(mszNoun);
	U_Bool(mbSelectOnOpen);
	U_Bool(mbNavigateOnSelect);
	U_Bool(mbShowing);
	U_Bool(mbAutoscroll);
	M_Pointer(mpExportDialog);
	M_Pointer(mpExportChooser);
	M_Pointer(mpExcludeCommand);
	M_Pointer(mpIncludeCommand);
	M_Pointer(mpRemoveCommand);
	M_Pointer(mpIncludeAction);
	M_Pointer(mpRemoveAction);
	U_Unknown(CArrayInt64, maiExcluded);
	U_Unknown(CArrayInt64, maiRemoved);
	U_Unknown(CArrayIDEResultRows, masRows);
	U_Unknown(CArrayChars, maszRowFiles);
	U_Size(muiLastRowFile);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::Free(void)
{
	//An export posted (Export's ShowQueuedExport) isn't made on a pane that's gone: one goes when its tab closes.
	if (mpcContent && mpcContent->GetWindow().IsNotNull())
	{
		mpcContent->GetWindow()->CancelPosted(this);
	}
	if (mpSplit.IsNotNull())
	{
		mpSplit->GetShareEvent()->Remove(this);
	}
	if (mpTree.IsNotNull())
	{
		mpTree->GetSelectionEvent()->Remove(this);
		mpTree->GetActivationEvent()->Remove(this);
		mpTree->GetShowingEvent()->Remove(this);
		if (mpEscapeAction.IsNotNull())
		{
			mpTree->RemoveInputAction(mpEscapeAction);
			mpTree->RemoveInputAction(mpJumpAction);
			mpTree->RemoveInputAction(mpCopyAction);
			if (mpDeleteAction.IsNotNull())
			{
				mpTree->RemoveInputAction(mpDeleteAction);
				mpDeleteAction = NULL;
			}
			if (mpIncludeAction.IsNotNull())
			{
				mpTree->RemoveInputAction(mpIncludeAction);
				mpIncludeAction = NULL;
			}
			if (mpRemoveAction.IsNotNull())
			{
				mpTree->RemoveInputAction(mpRemoveAction);
				mpRemoveAction = NULL;
			}
			mpEscapeAction = NULL;
			mpJumpAction = NULL;
			mpCopyAction = NULL;
		}
	}
	maszRowFiles.Kill();
	masRows.Kill();
	maiRemoved.Kill();
	maiExcluded.Kill();
	mszNoun.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The tree is emptied for its source to make its nodes again.  The
// selected result's data, for EndShow, if bKeepSelected and one is
// selected; else 0.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEResultsPane::BeginShow(bool bKeepSelected)
{
	int64	iSelectedData;

	iSelectedData = 0;
	if (bKeepSelected && (mpTree->GetSelectedNode() != TREE_NO_NODE))
	{
		iSelectedData = mpTree->GetNodeData(mpTree->GetSelectedNode());
	}
	mpTree->RemoveAllNodes();
	masRows.ReInit();
	maszRowFiles.ReInit();
	muiLastRowFile = MAX_SIZE;
	mpPreview->Clear();
	return iSelectedData;
}


//////////////////////////////////////////////////////////////////////////
//
// The nodes are made: the excluded struck through, and the result that
// was selected is selected again, or without one (or it has gone) the
// first result.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::EndShow(int64 iSelectedData)
{
	int32	iNode;

	iNode = (iSelectedData > 0) ? FindResultNode(iSelectedData) : TREE_NO_NODE;
	EndShowAt((iNode != TREE_NO_NODE) ? iNode : FindResultNode(0));
}


//////////////////////////////////////////////////////////////////////////
//
// The nodes are made, as EndShow, and iNode is selected, whether it is a
// result's or a group's.  Selecting a node opens the rows it is under.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::EndShowAt(int32 iNode)
{
	ShowMarks();
	mbShowing = true;
	mpTree->SelectNode(iNode);
	mbShowing = false;
	UpdateEmpty();
	ShowPreview();
	RefreshToolbar();
}


//////////////////////////////////////////////////////////////////////////
//
// The row whose data is iData selected and shown, as a show selects it:
// nothing is opened.  False if there is no such row.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEResultsPane::SelectResult(int64 iData)
{
	int32	iNode;

	iNode = FindResultNode(iData);
	if (iNode == TREE_NO_NODE)
	{
		return false;
	}
	mbShowing = true;
	mpTree->SelectNode(iNode);
	mbShowing = false;
	ShowPreview();
	RefreshToolbar();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::Clear(void)
{
	mpTree->RemoveAllNodes();
	masRows.ReInit();
	maszRowFiles.ReInit();
	muiLastRowFile = MAX_SIZE;
	mpPreview->Clear();
	UpdateEmpty();
	RefreshToolbar();
}


//////////////////////////////////////////////////////////////////////////
//
// A pane with no results yet whose source has an empty text shows it in
// the dim font, centred, where the tree and the preview go; the first
// results bring them back.  The text is asked for each time, so it has
// the keys the keymap has now.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEResultsPane::GetShownEmptyText(void)
{
	return mbEmptyShown ? mpEmptyLabel->GetText() : NULL;
}


void CIDEResultsPane::UpdateEmpty(void)
{
	CChars	szText;
	bool	bEmpty;

	szText.Init();
	mpcSource->GetEmptyText(this, &szText);
	bEmpty = !szText.Empty() && (mpTree->NumNodes() == 0);
	if (bEmpty)
	{
		if (mpEmptyLabel.IsNull())
		{
			OTMallocHeld<CLabel>(mpEmptyLabel, mpcContent->GetWindow(), mpcContent->GetDimFont(), szText.Text());
			mpEmptyLabel->SetAlignment(CSH_Center, CSV_Center);
		}
		else
		{
			mpEmptyLabel->SetText(szText.Text());
		}
		if (!mbEmptyShown)
		{
			mpPanel->RemoveComponent(mpSplit);
			mpPanel->AddComponent(mpEmptyLabel, 1, 0, 1, 1, 1, 1);
			mbEmptyShown = true;
		}
	}
	else if (mbEmptyShown)
	{
		mpPanel->RemoveComponent(mpEmptyLabel);
		mpPanel->AddComponent(mpSplit, 1, 0, 1, 1, 1, 1);
		mbEmptyShown = false;
	}
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The tree's title, its first row, opened (before, Bookmarks,
// Duplicates, Find in Files and Find Usages each wrote it out).
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEResultsPane::AddTitle(const char* szTitle)
{
	int32	iNode;

	iNode = mpTree->AddNode(TREE_NO_NODE, szTitle, NULL, 0);
	mpTree->SetExpanded(iNode, true);
	return iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// The title with how many results there are after it: "Bookmarks  3".
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEResultsPane::AddTitle(const char* szTitle, size uiCount)
{
	CChars	szText;
	int32	iNode;

	szText.Init(szTitle);
	szText.Append("  ")->Append((uint32)uiCount);
	iNode = AddTitle(szText.Text());
	szText.Kill();
	return iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// A file's group under iParent: its name, szDetail after it and the icon
// of its type (from szFileName); opened.  Each results window says its own
// detail (before, five wrote this out).
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEResultsPane::AddFileGroup(int32 iParent, const char* szFileName, const char* szDetail)
{
	int32	iNode;

	iNode = AddGroup(iParent, FindPathFileName(szFileName), szDetail, szFileName);
	mpTree->SetExpanded(iNode, true);
	return iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// A file's group whose detail is how many results are in it.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEResultsPane::AddFileGroup(int32 iParent, const char* szFileName, size uiCount)
{
	CChars	szDetail;
	int32	iNode;

	szDetail.Init("  ");
	szDetail.Append((uint32)uiCount);
	iNode = AddFileGroup(iParent, szFileName, szDetail.Text());
	szDetail.Kill();
	return iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// A node that groups results (a usage type, a project, a file): its name,
// then szDetail (how many are in it, its directory; with the spaces that
// part it from the name; NULL for none) dim.  With szFileName it is that
// file's node and has its file type's icon.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEResultsPane::AddGroup(int32 iParent, const char* szName, const char* szDetail, const char* szFileName)
{
	Ptr<CImageCel>	pIcon;
	CChars			szText;
	int32			iNode;

	if (szFileName)
	{
		pIcon = mpcContent->GetFileTypeIcon((size)FindSourceFileKind(szFileName));
	}
	szText.Init(szName);
	szText.Append(szDetail ? szDetail : "");
	iNode = mpTree->AddNode(iParent, szText.Text(), pIcon, 0);
	if (szText.Length() > strlen(szName))
	{
		mpTree->AddNodeRange(iNode, strlen(szName), szText.Length() - strlen(szName), mpcContent->GetDimFont());
	}
	szText.Kill();
	return iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// A result that is a symbol, not a line (a class in a hierarchy, a
// function that calls another): its name with its kind's icon, then
// szDetail (with the spaces that part it from the name; NULL for none)
// dim.  It can have results under it.  iData, above 0, is what its source
// knows it by.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEResultsPane::AddSymbol(int32 iParent, const char* szName, const char* szDetail, uint8 uiKind, int64 iData)
{
	Ptr<CImageCel>	pIcon;
	int				iType;

	iType = GetIDESymbolIconType(uiKind);
	if (iType >= 0)
	{
		pIcon = mpcContent->GetSymbolIcon((size)iType);
	}
	return AddMessage(iParent, szName, szDetail, pIcon, iData);
}


//////////////////////////////////////////////////////////////////////////
//
// A result that is a message (the Problems pane's): pIcon, its text, then
// szDetail dim (where it is).
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEResultsPane::AddMessage(int32 iParent, const char* szText, const char* szDetail, Ptr<CImageCel> pIcon, int64 iData)
{
	CChars	szRow;
	int32	iNode;

	szRow.Init(szText);
	szRow.Append(szDetail ? szDetail : "");
	iNode = mpTree->AddNode(iParent, szRow.Text(), pIcon, iData);
	if (szRow.Length() > strlen(szText))
	{
		mpTree->AddNodeRange(iNode, strlen(szText), szRow.Length() - strlen(szText), mpcContent->GetDimFont());
	}
	szRow.Kill();
	return iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// A result that is a message on a line (the Inspection Results tab's):
// pIcon, the line's number (iLine from 0, shown from 1) dim, its text, and
// szNote after it, dim, if it isn't empty.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEResultsPane::AddNumberedMessage(int32 iParent, int32 iLine, const char* szText, const char* szNote, Ptr<CImageCel> pIcon, int64 iData)
{
	CChars	szRow;
	size	uiNumber;
	size	uiNote;
	int32	iNode;

	szRow.Init();
	szRow.Append(iLine + 1);
	uiNumber = szRow.Length();
	szRow.Append("  ");
	szRow.Append(szText);
	uiNote = szRow.Length();
	if (szNote[0] != '\0')
	{
		szRow.Append("  ");
		szRow.Append(szNote);
	}
	iNode = mpTree->AddNode(iParent, szRow.Text(), pIcon, iData);
	mpTree->AddNodeRange(iNode, 0, uiNumber, mpcContent->GetDimFont());
	if (szRow.Length() > uiNote)
	{
		mpTree->AddNodeRange(iNode, uiNote, szRow.Length() - uiNote, mpcContent->GetDimFont());
	}
	szRow.Kill();
	return iNode;
}


//A part of a result's row in a font of its own.
struct SIDERowRange
{
	size		uiStart;
	size		uiLength;
	CFont*		pcFont;
};


//////////////////////////////////////////////////////////////////////////
//
// The parts of a line of C or C++ that its own text says the colour of:
// a directive at its start, comments, strings, characters, numbers and
// keywords, in order.  What a name is takes a parse of its file, and a
// line inside a comment that started on another doesn't know it is.  At
// most uiMaximum are found; how many.
//
//////////////////////////////////////////////////////////////////////////
size FindIDELineColours(const char* szLine, size uiLength, SIDELineColour* asDest, size uiMaximum)
{
	size			uiFound;
	size			i;
	size			j;
	ECPPHighlight	eKind;
	int				iSkipped;

	uiFound = 0;
	i = 0;
	while ((i < uiLength) && ((szLine[i] == ' ') || (szLine[i] == '\t')))
	{
		i++;
	}
	if ((i < uiLength) && (szLine[i] == '#'))
	{
		j = i + 1;
		while ((j < uiLength) && ((szLine[j] == ' ') || (szLine[j] == '\t')))
		{
			j++;
		}
		while ((j < uiLength) && IsAsciiNameCharacter(szLine[j]))
		{
			j++;
		}
		asDest[uiFound].uiStart = i;
		asDest[uiFound].uiLength = j - i;
		asDest[uiFound].eKind = CPPH_Directive;
		uiFound++;
		i = j;
	}
	while ((i < uiLength) && (uiFound < uiMaximum))
	{
		j = i;
		eKind = CPPH_Identifier;
		iSkipped = SkipSourceNonCode(szLine, uiLength, &j);
		if (iSkipped == SOURCE_SKIPPED_COMMENT)
		{
			eKind = CPPH_Comment;
		}
		else if (iSkipped == SOURCE_SKIPPED_LITERAL)
		{
			//A comment, a string, a raw string or a character, as every scanner steps over them (before, a
			//digit separator was taken for a character's quote, which ran to the line's end).
			eKind = (szLine[i] == '\'') ? CPPH_Character : CPPH_String;
		}
		else if ((szLine[i] >= '0') && (szLine[i] <= '9'))
		{
			while ((j < uiLength) && (IsAsciiNameCharacter(szLine[j]) || (szLine[j] == '.') || ((szLine[j] == '\'') && (j + 1 < uiLength) && IsAsciiNameCharacter(szLine[j + 1]))))
			{
				j++;
			}
			eKind = CPPH_Number;
		}
		else if (IsAsciiNameCharacter(szLine[i]))
		{
			while ((j < uiLength) && IsAsciiNameCharacter(szLine[j]))
			{
				j++;
			}
			if (IsCPPKeyword(&szLine[i], j - i, true))
			{
				eKind = CPPH_Keyword;
			}
		}
		else
		{
			j = i + 1;
		}
		if (eKind != CPPH_Identifier)
		{
			asDest[uiFound].uiStart = i;
			asDest[uiFound].uiLength = j - i;
			asDest[uiFound].eKind = eKind;
			uiFound++;
		}
		i = j;
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// A result's node: its line's number, dim, and the line as it is now
// (from pcLines, without the white space at its ends), the text found
// (iLength of the line from iColumn) in the match font and, in a C or C++
// file, the rest coloured as code where its own text says how
// (FindIDELineColours); then szNote (with the spaces that part it from
// the line; NULL for none) dim.  iData, above 0, is what its source knows
// it by.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEResultsPane::AddResult(int32 iParent, CIDEFileLines* pcLines, const char* szFileName, int32 iLine, int32 iColumn, int32 iLength, const char* szNote, int64 iData)
{
	SIDEResultRow*	psRow;
	CChars			szText;
	size			uiNumber;
	size			uiTrimmed;
	size			uiLineEnd;
	int32			iNode;

	szText.Init();
	szText.Append(iLine + 1);
	szText.Append(": ");
	uiNumber = szText.Length();
	pcLines->AppendLine(szFileName, iLine, &szText, &uiTrimmed);
	uiLineEnd = szText.Length();
	szText.Append(szNote ? szNote : "");
	iNode = mpTree->AddNode(iParent, szText.Text(), NULL, iData);

	//Its row is coloured by its own text now, and by what its names are when it is first shown (NodeShowing).  The
	//rows are kept in the order of their nodes; a tree emptied without BeginShow starts them again.
	if ((masRows.NumElements() > 0) && (masRows.Tail()->iNode >= iNode))
	{
		masRows.ReInit();
		maszRowFiles.ReInit();
		muiLastRowFile = MAX_SIZE;
	}
	psRow = masRows.Add();
	psRow->iNode = iNode;
	if ((muiLastRowFile < maszRowFiles.NumElements()) && maszRowFiles.Get(muiLastRowFile)->Equals(szFileName))
	{
		psRow->uiFile = muiLastRowFile;
	}
	else
	{
		muiLastRowFile = maszRowFiles.NumElements();
		maszRowFiles.Add(szFileName);
		psRow->uiFile = muiLastRowFile;
	}
	psRow->iLine = iLine;
	psRow->iColumn = iColumn;
	psRow->iLength = iLength;
	psRow->uiNumber = uiNumber;
	psRow->uiTrimmed = uiTrimmed;
	psRow->uiLineEnd = uiLineEnd;
	SetResultRanges(psRow, szText.Text(), szText.Length(), false);
	szText.Kill();
	return iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// A result's row's parts given their fonts: its line number dim, the
// text found in the match font, the line's code coloured as its own text
// says (FindIDELineColours), and its note dim.  With bNames, each name
// in the code the index knows at its place is coloured by what it is too,
// as the editor colours it, unless its file's editor has changed since
// it was indexed (the places would be wrong).
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::SetResultRanges(SIDEResultRow* psRow, const char* szText, size uiTextLength, bool bNames)
{
	SIDELineColour		asColours[IDE_RESULTS_LINE_COLOURS];
	SIDERowRange		asRanges[IDE_RESULTS_LINE_COLOURS * 3 + 1];
	SIDERowRange		sRange;
	Ptr<CIDEEditorTab>	pTab;
	ECPPSymbolKind		eKind;
	ECPPHighlight		eHighlight;
	const char*			szFileName;
	size				uiNumber;
	size				uiLineEnd;
	size				uiMatch;
	size				uiMatchEnd;
	size				uiColours;
	size				uiRanges;
	size				uiStart;
	size				uiEnd;
	size				uiColour;
	size				i;
	size				j;
	int32				iNode;

	iNode = psRow->iNode;
	szFileName = maszRowFiles.GetText(psRow->uiFile);
	uiNumber = psRow->uiNumber;
	uiLineEnd = psRow->uiLineEnd;
	mpTree->ClearNodeRanges(iNode);
	mpTree->AddNodeRange(iNode, 0, uiNumber, mpcContent->GetDimFont());

	//The text found.
	uiRanges = 0;
	uiMatch = uiLineEnd;
	uiMatchEnd = uiLineEnd;
	if ((psRow->iColumn >= 0) && ((size)psRow->iColumn >= psRow->uiTrimmed) && (psRow->iLength > 0))
	{
		uiMatch = uiNumber + (size)psRow->iColumn - psRow->uiTrimmed;
		if ((uiMatch < uiLineEnd) && ((size)psRow->iLength <= uiLineEnd - uiMatch))
		{
			uiMatchEnd = uiMatch + (size)psRow->iLength;
			asRanges[uiRanges].uiStart = uiMatch;
			asRanges[uiRanges].uiLength = (size)psRow->iLength;
			asRanges[uiRanges].pcFont = &mpcContent->GetMatchFont();
			uiRanges++;
		}
		else
		{
			uiMatch = uiLineEnd;
		}
	}

	//The line's colours, round the text found.
	uiColours = 0;
	if (FindSourceFileKind(szFileName) != SFK_Other)
	{
		uiColours = FindIDELineColours(&szText[uiNumber], uiLineEnd - uiNumber, asColours, IDE_RESULTS_LINE_COLOURS);
		for (i = 0; i < uiColours; i++)
		{
			uiStart = uiNumber + asColours[i].uiStart;
			uiEnd = uiStart + asColours[i].uiLength;
			sRange.pcFont = &mpcContent->GetFontColours()->GetFont(GetHighlightColour(asColours[i].eKind));
			if ((uiStart < uiMatch) && (uiRanges < IDE_RESULTS_LINE_COLOURS * 3))
			{
				sRange.uiStart = uiStart;
				sRange.uiLength = ((uiEnd < uiMatch) ? uiEnd : uiMatch) - uiStart;
				asRanges[uiRanges] = sRange;
				uiRanges++;
			}
			if ((uiEnd > uiMatchEnd) && (uiRanges < IDE_RESULTS_LINE_COLOURS * 3))
			{
				sRange.uiStart = (uiStart > uiMatchEnd) ? uiStart : uiMatchEnd;
				sRange.uiLength = uiEnd - sRange.uiStart;
				asRanges[uiRanges] = sRange;
				uiRanges++;
			}
		}

		//The names: each not in a coloured part (a keyword, a comment, a string) or the text found.
		pTab = bNames ? mpcContent->GetDocuments()->FindTab(szFileName) : Ptr<CIDEEditorTab>();
		if (bNames && (pTab.IsNull() || pTab->IsIndexCurrent()))
		{
			uiColour = 0;
			i = uiNumber;
			while (i < uiLineEnd)
			{
				if (!IsAsciiNameCharacter(szText[i]) || ((szText[i] >= '0') && (szText[i] <= '9')))
				{
					i++;
					continue;
				}
				for (j = i; (j < uiLineEnd) && IsAsciiNameCharacter(szText[j]); j++)
				{
				}
				while ((uiColour < uiColours) && (uiNumber + asColours[uiColour].uiStart + asColours[uiColour].uiLength <= i))
				{
					uiColour++;
				}
				if (((uiColour >= uiColours) || (uiNumber + asColours[uiColour].uiStart >= j)) && ((j <= uiMatch) || (i >= uiMatchEnd)) &&
					(uiRanges < IDE_RESULTS_LINE_COLOURS * 3) &&
					mpcContent->GetCodeModel()->FindSymbolKindAt(szFileName, psRow->iLine, (int)(i - uiNumber + psRow->uiTrimmed), &eKind))
				{
					eHighlight = CCPPHighlighter::GetSymbolHighlight(eKind);
					if (eHighlight != CPPH_Identifier)
					{
						asRanges[uiRanges].uiStart = i;
						asRanges[uiRanges].uiLength = j - i;
						asRanges[uiRanges].pcFont = &mpcContent->GetFontColours()->GetFont(GetHighlightColour(eHighlight));
						uiRanges++;
					}
				}
				i = j;
			}
		}
	}

	//In the order of the text, as a node's ranges must be.
	for (i = 1; i < uiRanges; i++)
	{
		for (j = i; (j > 0) && (asRanges[j].uiStart < asRanges[j - 1].uiStart); j--)
		{
			sRange = asRanges[j];
			asRanges[j] = asRanges[j - 1];
			asRanges[j - 1] = sRange;
		}
	}
	for (i = 0; i < uiRanges; i++)
	{
		mpTree->AddNodeRange(iNode, asRanges[i].uiStart, asRanges[i].uiLength, asRanges[i].pcFont);
	}
	if (uiTextLength > uiLineEnd)
	{
		mpTree->AddNodeRange(iNode, uiLineEnd, uiTextLength - uiLineEnd, mpcContent->GetDimFont());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A node's row is made for the first time: a result's line has its names
// coloured by what they are, now that it is seen (the lookups for a
// screenful of rows are cheap; for every result of a large search they
// wouldn't be).
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::NodeShowing(CTreeContainer* pcTree, int32 iNode)
{
	SIDEResultRow*	psRow;
	CChars			szText;
	size			uiLow;
	size			uiHigh;
	size			uiMiddle;

	uiLow = 0;
	uiHigh = masRows.NumElements();
	while (uiLow < uiHigh)
	{
		uiMiddle = (uiLow + uiHigh) / 2;
		if (masRows.Get(uiMiddle)->iNode < iNode)
		{
			uiLow = uiMiddle + 1;
		}
		else
		{
			uiHigh = uiMiddle;
		}
	}
	if ((uiLow >= masRows.NumElements()) || (masRows.Get(uiLow)->iNode != iNode))
	{
		return;
	}
	psRow = masRows.Get(uiLow);
	szText.Init();
	pcTree->GetNodeText(iNode, &szText);
	SetResultRanges(psRow, szText.Text(), szText.Length(), true);
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The tree's node for a result (its data), or with 0 its first result's:
// TREE_NO_NODE if there is none.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEResultsPane::FindResultNode(int64 iData)
{
	int32	iNode;
	int64	iNodeData;

	for (iNode = 0; iNode < mpTree->NumNodes(); iNode++)
	{
		iNodeData = mpTree->GetNodeData(iNode);
		if ((iNodeData > 0) && ((iData == 0) || (iNodeData == iData)))
		{
			return iNode;
		}
	}
	return TREE_NO_NODE;
}


//////////////////////////////////////////////////////////////////////////
//
// The data of the result a node is the line of, 0 if it is a group's
// node or none.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEResultsPane::GetResultData(int32 iNode)
{
	int64	iData;

	if ((iNode < 0) || (iNode >= mpTree->NumNodes()))
	{
		return 0;
	}
	iData = mpTree->GetNodeData(iNode);
	return (iData > 0) ? iData : 0;
}


bool CIDEResultsPane::HasResults(void) { return FindResultNode(0) != TREE_NO_NODE; }


//////////////////////////////////////////////////////////////////////////
//
// Whether the result (its data) is excluded, or removed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEResultsPane::IsResultExcluded(int64 iData)
{
	size	uiIndex;

	return maiExcluded.FindInSorted(&iData, ComparePrimitive<int64>, &uiIndex);
}


bool CIDEResultsPane::IsResultRemoved(int64 iData)
{
	size	uiIndex;

	return maiRemoved.FindInSorted(&iData, ComparePrimitive<int64>, &uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// A result's marks given by its source, when what it found was found
// again and it knows which results are the same (Find in Files' replace).
// They show when the tree is next made.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::SetResultExcluded(int64 iData, bool bExcluded)
{
	if (bExcluded)
	{
		maiExcluded.InsertIntoSorted(iData, true);
	}
	else
	{
		maiExcluded.RemoveFromSorted(iData);
	}
}


void CIDEResultsPane::SetResultRemoved(int64 iData)
{
	maiRemoved.InsertIntoSorted(iData, true);
}


//////////////////////////////////////////////////////////////////////////
//
// A new search: nothing is excluded or removed.  They show when the tree
// is next made.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::ClearMarks(void)
{
	maiExcluded.ReInit();
	maiRemoved.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The data of the results that are iNode or under it, in the tree's
// order.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::AddNodeResults(int32 iNode, CArrayInt64* paiDest)
{
	int32	iChild;
	int64	iData;

	iData = GetResultData(iNode);
	if (iData > 0)
	{
		paiDest->Add(iData);
	}
	for (iChild = mpTree->GetFirstChild(iNode); iChild != TREE_NO_NODE; iChild = mpTree->GetNextSibling(iChild))
	{
		AddNodeResults(iChild, paiDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a node is a result that has been dealt with, as its source
// says, or a group with only those under it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEResultsPane::IsNodeResolved(int32 iNode)
{
	int64	iData;
	int32	iChild;

	iData = GetResultData(iNode);
	if (iData > 0)
	{
		return mpcSource->IsResultResolved(this, iData);
	}
	iChild = mpTree->GetFirstChild(iNode);
	if (iChild == TREE_NO_NODE)
	{
		return false;
	}
	for (; iChild != TREE_NO_NODE; iChild = mpTree->GetNextSibling(iChild))
	{
		if (!IsNodeResolved(iChild))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each row struck through as it is marked: a result if it is excluded, a
// row grouping others once every row under it is struck.  A node's
// children come after it, so they are seen to first.
//
// A resolved result's row (CIDEResultsSource::IsResultResolved) is
// dim, and so is a group's with only those: a tree is made again for a
// result to be resolved, so no row is made undim.  A changed result's
// (CIDEResultsSource::IsResultChanged) is dim alone.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::ShowMarks(void)
{
	int32	iNode;
	int32	iChild;
	int64	iData;
	bool	bStruck;

	for (iNode = mpTree->NumNodes() - 1; iNode >= 0; iNode--)
	{
		iData = GetResultData(iNode);
		if (iData > 0)
		{
			bStruck = IsResultExcluded(iData);
		}
		else
		{
			bStruck = mpTree->HasChildren(iNode);
			for (iChild = mpTree->GetFirstChild(iNode); bStruck && (iChild != TREE_NO_NODE); iChild = mpTree->GetNextSibling(iChild))
			{
				bStruck = mpTree->IsNodeStruck(iChild);
			}
		}
		mpTree->SetNodeStruck(iNode, bStruck);
		if (IsNodeResolved(iNode) || ((iData > 0) && mpcSource->IsResultChanged(this, iData)))
		{
			mpTree->SetNodeFont(iNode, mpcContent->GetDimFont());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Exclude, as IntelliJ's: the selected row and every row under it struck
// through, and the groups every row of which is.  Include takes them back
// in.  False if nothing changed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEResultsPane::Exclude(void)
{
	CArrayInt64	aiResults;
	size		i;
	bool		bChanged;

	if (!HasSelectedRow() || mpExcludeCommand.IsNull())
	{
		return false;
	}
	aiResults.Init();
	AddNodeResults(mpTree->GetSelectedNode(), &aiResults);
	bChanged = false;
	for (i = 0; i < aiResults.NumElements(); i++)
	{
		if (!IsResultExcluded(aiResults.GetValue(i)))
		{
			maiExcluded.InsertIntoSorted(aiResults.GetValue(i), true);
			bChanged = true;
		}
	}
	aiResults.Kill();
	ShowMarks();
	RefreshToolbar();
	if (bChanged)
	{
		mpcSource->ExcludedResultsChanged(this);
	}
	return bChanged;
}


bool CIDEResultsPane::Include(void)
{
	CArrayInt64	aiResults;
	size		i;
	bool		bChanged;

	if (!HasSelectedRow() || mpIncludeCommand.IsNull())
	{
		return false;
	}
	aiResults.Init();
	AddNodeResults(mpTree->GetSelectedNode(), &aiResults);
	bChanged = false;
	for (i = 0; i < aiResults.NumElements(); i++)
	{
		bChanged = maiExcluded.RemoveFromSorted(aiResults.GetValue(i)) || bChanged;
	}
	aiResults.Kill();
	ShowMarks();
	RefreshToolbar();
	if (bChanged)
	{
		mpcSource->ExcludedResultsChanged(this);
	}
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// Remove, as IntelliJ's: the selected row and every row under it are
// taken out, and its source makes the tree again without them (and
// without a group left with nothing in it).  The result after them is
// selected, or the one before them if none is after.  False if nothing
// was removed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEResultsPane::Remove(void)
{
	CArrayInt64	aiResults;
	int32		iNode;
	int32		iEnd;
	int32		iNext;
	size		i;

	if (!HasSelectedRow() || mpRemoveCommand.IsNull())
	{
		return false;
	}
	iNode = mpTree->GetSelectedNode();
	aiResults.Init();
	AddNodeResults(iNode, &aiResults);
	if (aiResults.NumElements() == 0)
	{
		aiResults.Kill();
		return false;
	}
	for (i = 0; i < aiResults.NumElements(); i++)
	{
		maiRemoved.InsertIntoSorted(aiResults.GetValue(i), true);
	}
	aiResults.Kill();

	//The rows a node has under it come straight after it.
	iEnd = FindSubtreeEnd(iNode);
	for (iNext = iEnd; (iNext < mpTree->NumNodes()) && (GetResultData(iNext) == 0); iNext++)
	{
	}
	if (iNext >= mpTree->NumNodes())
	{
		for (iNext = iNode - 1; (iNext >= 0) && (GetResultData(iNext) == 0); iNext--)
		{
		}
	}
	mbShowing = true;
	mpTree->SelectNode((iNext >= 0) ? iNext : TREE_NO_NODE);
	mbShowing = false;
	mpcSource->ShowResultsAgain(this);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The node after iNode and the rows under it.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEResultsPane::FindSubtreeEnd(int32 iNode)
{
	int32	iDepth;
	int32	iEnd;

	iDepth = mpTree->GetNodeDepth(iNode);
	for (iEnd = iNode + 1; (iEnd < mpTree->NumNodes()) && (mpTree->GetNodeDepth(iEnd) > iDepth); iEnd++)
	{
	}
	return iEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// The menu's and the keys' Exclude, Include and Remove, each usable while
// the selected row has a result it would change.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::ExcludeSelected(void) { Exclude(); }
void CIDEResultsPane::IncludeSelected(void) { Include(); }
void CIDEResultsPane::RemoveSelected(void) { Remove(); }


bool CIDEResultsPane::CanExclude(void) { return SelectedHasResult(false); }
bool CIDEResultsPane::CanInclude(void) { return SelectedHasResult(true); }
bool CIDEResultsPane::CanRemove(void) { return SelectedHasResult(false) || SelectedHasResult(true); }


//////////////////////////////////////////////////////////////////////////
//
// Whether the selected row, or a row under it, is a result that is
// excluded (bExcluded) or isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEResultsPane::SelectedHasResult(bool bExcluded)
{
	CArrayInt64	aiResults;
	size		i;
	bool		bHas;

	if (!HasSelectedRow())
	{
		return false;
	}
	aiResults.Init();
	AddNodeResults(mpTree->GetSelectedNode(), &aiResults);
	bHas = false;
	for (i = 0; !bHas && (i < aiResults.NumElements()); i++)
	{
		bHas = IsResultExcluded(aiResults.GetValue(i)) == bExcluded;
	}
	aiResults.Kill();
	return bHas;
}


//////////////////////////////////////////////////////////////////////////
//
// A result's place is opened in its editor, which gets the keys; with
// bSelect its text is selected.  False if the node isn't a result's or
// its place can't be opened.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEResultsPane::OpenResult(int32 iNode, bool bSelect)
{
	SIDELocation	sLocation;
	int64			iData;
	bool			bResult;

	iData = GetResultData(iNode);
	if ((iData == 0) || !mpcSource->GetResultLocation(this, iData, &sLocation))
	{
		return false;
	}
	bResult = mpcContent->GetDocuments()->OpenLocation(&sLocation, bSelect);
	sLocation.szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A line's node, double clicked or with enter pressed on it, opens its
// place.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::ResultActivated(void)
{
	OpenResult(mpTree->GetSelectedNode(), mbSelectOnOpen);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether Next and Previous Occurrence stop at a node: a result neither
// excluded nor resolved.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEResultsPane::IsStepNode(int32 iNode)
{
	return (GetResultData(iNode) != 0) && !mpTree->IsNodeStruck(iNode) && !IsNodeResolved(iNode);
}


//////////////////////////////////////////////////////////////////////////
//
// Next or Previous Occurrence (CIDEOccurrences): the result below (or
// above) the selected one in the tree is selected and its place opened in
// its editor, which has the keys unless bKeepKeys (the tree was stepped
// in).  An excluded result is stepped over, as IntelliJ's.  Past the last
// (or first) nothing moves.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEResultsPane::Step(bool bNext, bool bKeepKeys)
{
	CChars	szStatus;
	int32	iNode;
	int32	iStep;

	iStep = bNext ? 1 : -1;
	iNode = mpTree->GetSelectedNode();
	if (iNode == TREE_NO_NODE)
	{
		iNode = bNext ? -1 : mpTree->NumNodes();
	}
	for (iNode += iStep; (iNode >= 0) && (iNode < mpTree->NumNodes()); iNode += iStep)
	{
		if (IsStepNode(iNode))
		{
			mbShowing = true;
			mpTree->SelectNode(iNode);
			mbShowing = false;
			mpTree->ShowRow(mpTree->FindNodeRow(iNode));
			OpenResult(iNode, true);
			if (bKeepKeys)
			{
				Focus();
			}
			return true;
		}
	}
	szStatus.Init("No ");
	szStatus.Append(mszNoun);
	szStatus.Append(bNext ? " after this one." : " before this one.");
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The selected row is scrolled into view.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::ShowSelected(void)
{
	if (mpTree->GetSelected() >= 0)
	{
		mpTree->ShowRow(mpTree->GetSelected());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The tree gets the keys.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::Focus(void)
{
	//With no results yet the tree isn't in the pane: there is nothing to give the keys to.
	if (mbEmptyShown)
	{
		return;
	}
	mpcContent->GetWindow()->GetFocus()->SetFocus(mpTree);
}


//////////////////////////////////////////////////////////////////////////
//
// Jump to Source (F4) in the tree, as IntelliJ's: where what the results
// are of is declared is opened, whichever row is selected.  Results of
// nothing declared (text found): the selected one is opened, as enter
// does.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::JumpToSource(void)
{
	SIDELocation	sLocation;

	if (mpcSource->GetDeclarationLocation(this, &sLocation))
	{
		mpcContent->GetDocuments()->OpenLocation(&sLocation, false);
		sLocation.szFileName.Kill();
	}
	else
	{
		OpenResult(mpTree->GetSelectedNode(), mbSelectOnOpen);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Another row of the tree is selected: its result is previewed and, with
// Navigate with Single Click, opened in its editor, the tree keeping the
// keys.  Not when the pane selected it itself (the tree made again, a
// step, which opens it anyway).
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::ResultSelected(void)
{
	ShowPreview();
	RefreshToolbar();
	if (mbNavigateOnSelect && !mbShowing && OpenResult(mpTree->GetSelectedNode(), true))
	{
		Focus();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The preview shows the selected result: its file's code (as its editor
// has it if it is open, else as it is on the disk), at its place, the
// text found coloured.  The code is only taken again when the file isn't
// the one shown or its editor has changed it since; it is then given to
// the edits thread to be coloured.  A group's row, or none, shows nothing.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::ShowPreview(void)
{
	SIDELocation	sLocation;
	int64			iData;

	if (!IsPreviewShown())
	{
		return;
	}
	mpcSource->ShowResultDetail(this);
	iData = GetResultData(mpTree->GetSelectedNode());
	if ((iData == 0) || !mpcSource->GetResultLocation(this, iData, &sLocation))
	{
		mpPreview->Clear();
		return;
	}
	mpLocationPreview->ShowLocation(&sLocation);
	sLocation.szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The preview is shown beside the tree, or the tree has the whole pane.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::SetPreviewShown(bool bShown)
{
	if (bShown != IsPreviewShown())
	{
		mpSplit->SetSecondShown(bShown);
		if (bShown)
		{
			ShowPreview();
		}
		else
		{
			mpPreview->Clear();
		}
		RefreshToolbar();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pHolder in the preview's place at the right, for a source that shows
// more there: the preview is then its to add to it (GetPreview).
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::SetPreviewHolder(Ptr<CComponent> pHolder)
{
	mpSplit->SetComponents(mpScrollPane, pHolder);
}


//////////////////////////////////////////////////////////////////////////
//
// Navigate with Single Click: a result is opened as it is selected.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::SetNavigateOnSelect(bool bNavigate)
{
	mbNavigateOnSelect = bNavigate;
	RefreshToolbar();
}


bool CIDEResultsPane::IsNavigateOnSelect(void) { return mbNavigateOnSelect; }


//////////////////////////////////////////////////////////////////////////
//
// The sash was dragged: the share is kept.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::ShareChanged(void)
{
	mpcContent->GetSettings()->WriteSettings();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a result is opened as it is selected, whether the preview is
// shown and the tree's share of the pane, from and to its owner's tag of
// the IDE's settings.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::ReadSettings(CMarkupTag* pcTag)
{
	char*	szValue;
	int32	iShare;

	mbNavigateOnSelect = ReadIDEBoolAttribute(pcTag, IDE_RESULTS_NAVIGATE_ATTRIBUTE, mbNavigateOnSelect);
	mbAutoscroll = ReadIDEBoolAttribute(pcTag, IDE_RESULTS_AUTOSCROLL_ATTRIBUTE, mbAutoscroll);
	szValue = pcTag->GetStringAttribute(IDE_RESULTS_PREVIEW_ATTRIBUTE);
	if (szValue)
	{
		SetPreviewShown(StringCompare(szValue, "true") == 0);
	}
	szValue = pcTag->GetStringAttribute(IDE_RESULTS_SHARE_ATTRIBUTE);
	if (szValue)
	{
		iShare = atoi(szValue);
		if ((iShare > 0) && (iShare < SPLIT_CONTAINER_WHOLE))
		{
			mpSplit->SetShare(iShare);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same settings as another pane has, as a new tab's pane starts with
// the last's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::CopySettings(Ptr<CIDEResultsPane> pSource)
{
	mbNavigateOnSelect = pSource->mbNavigateOnSelect;
	mbAutoscroll = pSource->mbAutoscroll;
	SetPreviewShown(pSource->IsPreviewShown());
	mpSplit->SetShare(pSource->mpSplit->GetShare());
	RefreshToolbar();
}


void CIDEResultsPane::WriteSettings(CXMLWriter* pcWriter)
{
	pcWriter->Attribute(IDE_RESULTS_NAVIGATE_ATTRIBUTE, mbNavigateOnSelect);
	if (mbAutoscroll)
	{
		pcWriter->Attribute(IDE_RESULTS_AUTOSCROLL_ATTRIBUTE, mbAutoscroll);
	}
	pcWriter->Attribute(IDE_RESULTS_PREVIEW_ATTRIBUTE, IsPreviewShown());
	pcWriter->Attribute(IDE_RESULTS_SHARE_ATTRIBUTE, mpSplit->GetShare());
}


//////////////////////////////////////////////////////////////////////////
//
// One of the pane's own commands: szKeys are shown beside it in a menu
// (the pane's commands aren't bound to keys), ITI_Count is no icon,
// and fEnabled and fChecked can be NULL.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCommand> CIDEResultsPane::CreateCommand(const char* szName, const char* szCaption, const char* szKeys, EIDEToolIcon eIcon, void(CIDEResultsPane::*fRun)(void), bool(CIDEResultsPane::*fEnabled)(void), bool(CIDEResultsPane::*fChecked)(void))
{
	Ptr<CCommand>	pCommand;

	pCommand = mpCommands->Add(szName, szCaption, szKeys, (eIcon != ITI_Count) ? mpcContent->GetToolIcon(eIcon) : Ptr<CImageCel>(), this, fRun);
	if (fEnabled)
	{
		pCommand->SetEnabledCheck(this, fEnabled);
	}
	if (fChecked)
	{
		pCommand->SetCheckedCheck(this, fChecked);
	}
	return pCommand;
}


//////////////////////////////////////////////////////////////////////////
//
// One of them with its button on the toolbar, its icon dim while it can't
// be used.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::AddCommand(const char* szName, const char* szCaption, EIDEToolIcon eIcon, void(CIDEResultsPane::*fRun)(void), bool(CIDEResultsPane::*fEnabled)(void), bool(CIDEResultsPane::*fChecked)(void))
{
	AddToolbarCommand(CreateCommand(szName, szCaption, "", eIcon, fRun, fEnabled, fChecked), eIcon);
}


//////////////////////////////////////////////////////////////////////////
//
// An item of the tree's context menu for a command of the pane's that its
// source made, after those there are.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::AddMenuCommand(Ptr<CCommand> pCommand) { mpMenu->AddItem(pCommand); }
void CIDEResultsPane::AddMenuSeparator(void) { mpMenu->AddSeparator(); }


//////////////////////////////////////////////////////////////////////////
//
// A command of the pane's that its source made for taking the selected
// row out (Bookmarks' Remove Bookmark): an item of the menu, and Delete
// in the tree runs it while it can be.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::SetDeleteCommand(Ptr<CCommand> pCommand)
{
	mpDeleteCommand = pCommand;
	mpMenu->AddSeparator();
	mpMenu->AddItem(pCommand);
	AddDeleteAction();
	if (mpExcludeCommand.IsNotNull())
	{
		//Exclude and Include have no keys there, as IntelliJ's Bookmarks window: Insert does nothing.
		mpExcludeCommand->ClearKeys();
		mpIncludeCommand->ClearKeys();
		mpTree->RemoveInputAction(mpIncludeAction);
		mpIncludeAction = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Delete in the tree: the source's command (SetDeleteCommand) if it has
// one, else Exclude if its results can be.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::AddDeleteAction(void)
{
	if (mpDeleteAction.IsNull())
	{
		mpDeleteAction = mpTree->AddInputAction(CIC_Delete, this, &CIDEResultsPane::DeleteSelectedRow);
	}
}


void CIDEResultsPane::DeleteSelectedRow(void)
{
	if (mpDeleteCommand.IsNotNull())
	{
		if (mpDeleteCommand->IsEnabled())
		{
			mpDeleteCommand->Run();
		}
	}
	else if (mpExcludeCommand.IsNotNull())
	{
		ExcludeSelected();
	}
}


Ptr<CMenuContainer> CIDEResultsPane::GetMenu(void) const { return mpMenu; }


//////////////////////////////////////////////////////////////////////////
//
// Copy, in the tree's menu and on Control+C: the selected row's text, as
// it is shown, goes to the clipboard.  The status line says if the
// clipboard can't be set (another program has it).
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::CopySelectedRow(void)
{
	CChars	szText;

	if (!HasSelectedRow())
	{
		return;
	}
	szText.Init();
	mpTree->GetNodeText(mpTree->GetSelectedNode(), &szText);
	if (!mpcContent->GetWindow()->GetClipboard()->SetText(szText.Text()))
	{
		mpcContent->ShowStatus("Couldn't copy the row to the clipboard.");
	}
	szText.Kill();
}


bool CIDEResultsPane::HasSelectedRow(void) { return mpTree->GetSelectedNode() != TREE_NO_NODE; }


//////////////////////////////////////////////////////////////////////////
//
// A button for a command of the pane's (GetCommands) that its source
// made, after those there are: its icon is eIcon's, dim while it can't
// be used.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::AddToolbarCommand(Ptr<CCommand> pCommand, EIDEToolIcon eIcon)
{
	mpToolbar->AddCommand(pCommand, mpcContent->GetToolIcon(eIcon, true));
}


void CIDEResultsPane::AddToolbarSeparator(void) { mpToolbar->AddSeparator(); }


//////////////////////////////////////////////////////////////////////////
//
// The toolbar's last buttons, after its source's: Preview and Navigate
// with Single Click.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::AddViewCommands(void)
{
	mpToolbar->AddSeparator();
	AddCommand("Results.Preview", "Preview", ITI_Preview, &CIDEResultsPane::TogglePreview, NULL, &CIDEResultsPane::IsPreviewShown);
	AddCommand("Results.NavigateWithSingleClick", "Navigate with Single Click", ITI_SingleClick, &CIDEResultsPane::ToggleNavigateOnSelect, NULL, &CIDEResultsPane::IsNavigateOnSelect);
	AddCommand("Results.AutoscrollFromSource", "Autoscroll from Source", ITI_Autoscroll, &CIDEResultsPane::ToggleAutoscroll, NULL, &CIDEResultsPane::IsAutoscrollFromSource);
	AddCommand("Results.Export", "Export...", ITI_Export, &CIDEResultsPane::Export, &CIDEResultsPane::CanExport, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Autoscroll from Source, as IntelliJ's: while it is on, the result
// nearest the active editor's caret in its file is the selected one.  The
// setting is its owner's to keep, as Navigate with Single Click is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::ToggleAutoscroll(void)
{
	Ptr<CIDEEditorTab>	pTab;
	int					iLine;
	int					iColumn;

	mbAutoscroll = !mbAutoscroll;
	RefreshToolbar();
	mpcContent->GetSettings()->WriteSettings();
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (mbAutoscroll && pTab.IsNotNull() && pTab->GetCaretPlace(&iLine, &iColumn))
	{
		AutoscrollFromSource(pTab->GetFileName(), iLine);
	}
}


bool CIDEResultsPane::IsAutoscrollFromSource(void) { return mbAutoscroll; }


//////////////////////////////////////////////////////////////////////////
//
// The caret of the editor of szFileName is on iLine: with Autoscroll from
// Source the result of that file nearest it is selected and shown (the
// last at or before the line; with none, the first after it), without
// being opened and without the keys.  False if nothing was selected: it
// is off, the file has no result here, or that one is selected already.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEResultsPane::AutoscrollFromSource(const char* szFileName, int32 iLine)
{
	SIDELocation	sLocation;
	int32			iNode;
	int32			iBefore;
	int32			iAfter;
	int32			iBeforeLine;
	int32			iAfterLine;
	int64			iData;

	if (!mbAutoscroll || mbShowing)
	{
		return false;
	}
	iBefore = TREE_NO_NODE;
	iAfter = TREE_NO_NODE;
	iBeforeLine = -1;
	iAfterLine = 0;
	for (iNode = 0; iNode < mpTree->NumNodes(); iNode++)
	{
		iData = mpTree->GetNodeData(iNode);
		if ((iData <= 0) || !mpcSource->GetResultLocation(this, iData, &sLocation))
		{
			continue;
		}
		if (StringCompare(sLocation.szFileName.Text(), szFileName) == 0)
		{
			if ((sLocation.iLine <= iLine) && (sLocation.iLine > iBeforeLine))
			{
				iBefore = iNode;
				iBeforeLine = sLocation.iLine;
			}
			else if ((sLocation.iLine > iLine) && ((iAfter == TREE_NO_NODE) || (sLocation.iLine < iAfterLine)))
			{
				iAfter = iNode;
				iAfterLine = sLocation.iLine;
			}
		}
		sLocation.szFileName.Kill();
	}
	iNode = (iBefore != TREE_NO_NODE) ? iBefore : iAfter;
	if ((iNode == TREE_NO_NODE) || (iNode == mpTree->GetSelectedNode()))
	{
		return false;
	}
	mbShowing = true;
	mpTree->SelectNode(iNode);
	mbShowing = false;
	mpcContent->GetWindow()->Layout();
	ShowSelected();
	ShowPreview();
	RefreshToolbar();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What goes before a row with a check box in Export's text and in a
// script's printing: "[x] " ticked, "[ ] " not; "" for a row without.
//
//////////////////////////////////////////////////////////////////////////
const char* GetIDEResultsCheckMark(CTreeContainer* pcTree, int32 iNode)
{
	if (!pcTree->IsNodeCheckable(iNode))
	{
		return "";
	}
	return pcTree->IsNodeChecked(iNode) ? IDE_RESULTS_CHECKED_MARK : IDE_RESULTS_UNCHECKED_MARK;
}


//////////////////////////////////////////////////////////////////////////
//
// The tree's rows as they are shown (the open nodes' and no others),
// appended as text: each on a line, two spaces in for each depth.  How
// many.
//
//////////////////////////////////////////////////////////////////////////
size CIDEResultsPane::AppendShownText(CChars* pszDest)
{
	CChars	szNode;
	int32	iRow;
	int32	iNode;
	int32	iDepth;

	mpTree->UpdateRows();
	for (iRow = 0; iRow < mpTree->NumRows(); iRow++)
	{
		iNode = mpTree->GetRowNode(iRow);
		for (iDepth = mpTree->GetNodeDepth(iNode); iDepth > 0; iDepth--)
		{
			pszDest->Append("  ");
		}
		if (mpTree->IsNodeStruck(iNode))
		{
			pszDest->Append(IDE_RESULTS_EXCLUDED_MARK);
		}
		if (IsNodeResolved(iNode))
		{
			pszDest->Append(IDE_RESULTS_RESOLVED_MARK);
		}
		pszDest->Append(GetIDEResultsCheckMark(&mpTree, iNode));
		szNode.Init();
		mpTree->GetNodeText(iNode, &szNode);
		pszDest->Append(szNode);
		szNode.Kill();
		pszDest->Append('\n');
	}
	return (size)mpTree->NumRows();
}


//////////////////////////////////////////////////////////////////////////
//
// Export, on the toolbar: its dialog is shown at the next tick, as a
// dialog must be.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::Export(void)
{
	mpcContent->GetWindow()->Post(this, &CIDEResultsPane::ShowQueuedExport);
}


void CIDEResultsPane::ShowQueuedExport(void) { ShowExport(); }
bool CIDEResultsPane::CanExport(void) { return mpTree->NumNodes() > 0; }


//////////////////////////////////////////////////////////////////////////
//
// Export, as IntelliJ's Export to Text File: a dialog asks whether the
// rows shown are to be saved to a file (a file chooser then asks which)
// or copied to the clipboard.  The status line says what was done.  False
// if nothing was.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEResultsPane::ShowExport(void)
{
	static SFileChooserType	asTypes[] =
	{
		{ "Text Files", "*.txt" },
		{ "All Files", NULL },
	};
	CTextFile	cFile;
	CChars		szText;
	CChars		szMessage;
	CChars		szClicked;
	CChars		szChosen;
	size		uiRows;
	bool		bSave;
	bool		bResult;

	szText.Init();
	uiRows = AppendShownText(&szText);
	if (uiRows == 0)
	{
		szText.Kill();
		return false;
	}

	szMessage.Init("Export the ");
	AppendIDECount(&szMessage, uiRows, " row shown, as text.", " rows shown, as text.");
	OTMallocHeld<CMessageDialog>(mpExportDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Export Results", szMessage.Text());
	mpExportDialog->GetDialog()->SetOKCaption("Save to File...");
	mpExportDialog->GetDialog()->AddExtraButton("Copy to Clipboard");
	bSave = mpExportDialog->Show();
	szClicked.Init(mpExportDialog->GetClicked());
	mpExportDialog = NULL;

	bResult = false;
	szMessage.Clear();
	if (szClicked.Equals("Copy to Clipboard"))
	{
		bResult = mpcContent->GetWindow()->GetClipboard()->SetText(szText.Text());
		szMessage.Append(bResult ? "Copied " : "Couldn't copy ");
		AppendIDECount(&szMessage, uiRows, " row to the clipboard.", " rows to the clipboard.");
	}
	else if (bSave)
	{
		szChosen.Init();
		OTMallocHeld<CFileChooser>(mpExportChooser, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Export to Text File", true, "", asTypes, sizeof(asTypes) / sizeof(SFileChooserType), mpcContent->GetFolderIcon(), mpcContent->GetFileIcon());
		if (mpExportChooser->Show())
		{
			szChosen.Append(mpExportChooser->GetChosen());
		}
		mpExportChooser = NULL;
		if (!szChosen.Empty())
		{
			cFile.Init(szText.Text());
			bResult = cFile.Write(szChosen.Text());
			cFile.Kill();
			szMessage.Append(bResult ? "Exported " : "Couldn't export ");
			AppendIDECount(&szMessage, uiRows, " row to ", " rows to ");
			szMessage.Append(szChosen);
			szMessage.Append('.');
		}
		szChosen.Kill();
	}
	if (!szMessage.Empty())
	{
		mpcContent->ShowStatus(szMessage.Text());
	}
	szClicked.Kill();
	szMessage.Kill();
	szText.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The toolbar's buttons are as their commands are now.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::RefreshToolbar(void)
{
	if (mpToolbar.IsNotNull())
	{
		mpToolbar->Refresh();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The toolbar's commands.  Rerun has the source look again.  Previous
// and Next Occurrence step as the application's do, the tree keeping the
// keys.  Preview and Navigate with Single Click are kept in the
// settings.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::Rerun(void) { mpcSource->RerunResults(this); }
bool CIDEResultsPane::CanRerun(void) { return mpcSource->CanRerunResults(this); }
void CIDEResultsPane::StepPrevious(void) { Step(false, true); }
void CIDEResultsPane::StepNext(void) { Step(true, true); }
bool CIDEResultsPane::CanStepPrevious(void) { return CanStep(false); }
bool CIDEResultsPane::CanStepNext(void) { return CanStep(true); }
void CIDEResultsPane::ExpandAll(void) { mpTree->ExpandAll(); }
void CIDEResultsPane::CollapseAll(void) { mpTree->CollapseAll(); }


void CIDEResultsPane::TogglePreview(void)
{
	SetPreviewShown(!IsPreviewShown());
	mpcContent->GetSettings()->WriteSettings();
}


void CIDEResultsPane::ToggleNavigateOnSelect(void)
{
	SetNavigateOnSelect(!mbNavigateOnSelect);
	mpcContent->GetSettings()->WriteSettings();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there is a result after (or before) the selected row to step
// to; with none selected, whether there is one at all.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEResultsPane::CanStep(bool bNext)
{
	int32	iNode;
	int32	iStep;

	iStep = bNext ? 1 : -1;
	iNode = mpTree->GetSelectedNode();
	if (iNode == TREE_NO_NODE)
	{
		iNode = bNext ? -1 : mpTree->NumNodes();
	}
	for (iNode += iStep; (iNode >= 0) && (iNode < mpTree->NumNodes()); iNode += iStep)
	{
		if (IsStepNode(iNode))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The pane is being let go of before the IDE closes: what it asked to be
// highlighted isn't given to it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::Detach(void)
{
	mpLocationPreview->Detach();
}


//////////////////////////////////////////////////////////////////////////
//
// Escape in the tree: the keys go back to the active editor, as
// IntelliJ's tool windows give them back.
//
//////////////////////////////////////////////////////////////////////////
void CIDEResultsPane::ReturnToEditor(void)
{
	if (mpTree->IsFinding())
	{
		//Escape ends finding a row by what was typed; the next one goes back to the editor.
		mpTree->StopFinding();
		return;
	}
	mpcContent->GetDocuments()->FocusActiveEditor();
}


Ptr<CTreeContainer> CIDEResultsPane::GetTree(void) const { return mpTree; }
Ptr<CComponent> CIDEResultsPane::GetComponent(void) const { return mpPanel; }
Ptr<CCommandSet> CIDEResultsPane::GetCommands(void) const { return mpCommands; }
Ptr<CToolbar> CIDEResultsPane::GetToolbar(void) const { return mpToolbar; }
Ptr<CCodePreview> CIDEResultsPane::GetPreview(void) const { return mpPreview; }
bool CIDEResultsPane::IsPreviewShown(void) { return mpSplit->IsSecondShown(); }

