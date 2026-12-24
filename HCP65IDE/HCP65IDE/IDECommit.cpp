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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/MarkupTag.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/XMLWriter.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "GitLib/GitCommit.h"
#include "IDEContent.h"
#include "IDEGit.h"
#include "IDECommit.h"


#define IDE_COMMIT_MESSAGES		20		//Kept, as IntelliJ IDEA's message history.
#define IDE_COMMIT_MESSAGE_TAG	"CommitMessage"
#define IDE_COMMIT_TREE_SHARE	(SPLIT_CONTAINER_WHOLE * 2 / 3)
#define IDE_COMMIT_ITEM_LENGTH	80		//Characters of a message's first line in the history's menu.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDECommitChanges::Init(CGitRepository* pcRepository)
{
	mpcRepository = pcRepository;
	mcChanges.Init();
	maiTicked.Init();
	meOperation = GOP_None;
}


void CIDECommitChanges::Kill(void)
{
	maiTicked.Kill();
	mcChanges.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The changes are those of the repository's status now, each ticked if it
// was, and one that wasn't there if everything in its group was.  While
// git would commit them all they are all ticked.  True if anything is
// different.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECommitChanges::Update(void)
{
	CGitChanges	cNow;
	CArrayInt	aiTicked;
	SGitChange*	psChange;
	size		uiWas;
	size		i;
	bool		bVersioned;
	bool		bUnversioned;
	bool		bChanged;

	cNow.Init();
	cNow.Read(mpcRepository->GetStatus());
	bChanged = !cNow.Equals(&mcChanges) || (meOperation != mpcRepository->GetOperation());
	if (bChanged)
	{
		meOperation = mpcRepository->GetOperation();
		bVersioned = IsGroupTicked(false);
		bUnversioned = IsGroupTicked(true);
		aiTicked.Init();
		for (i = 0; i < cNow.NumChanges(); i++)
		{
			psChange = cNow.GetChange(i);
			uiWas = mcChanges.FindChange(psChange->szPath.Text());
			if (IsConcluding() && !psChange->IsUnversioned())
			{
				aiTicked.Add(1);
			}
			else if (uiWas != MAX_SIZE)
			{
				aiTicked.Add(maiTicked.GetValue(uiWas));
			}
			else
			{
				aiTicked.Add((psChange->IsUnversioned() ? bUnversioned : bVersioned) ? 1 : 0);
			}
		}
		mcChanges.Copy(&cNow);
		maiTicked.ReInit();
		for (i = 0; i < aiTicked.NumElements(); i++)
		{
			maiTicked.Add(aiTicked.GetValue(i));
		}
		aiTicked.Kill();
	}
	cNow.Kill();
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there are changes, unversioned or not, and all of them ticked.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECommitChanges::IsGroupTicked(bool bUnversioned)
{
	size	uiStart;
	size	uiEnd;
	size	i;

	uiStart = bUnversioned ? mcChanges.NumVersioned() : 0;
	uiEnd = bUnversioned ? mcChanges.NumChanges() : mcChanges.NumVersioned();
	for (i = uiStart; i < uiEnd; i++)
	{
		if (maiTicked.GetValue(i) == 0)
		{
			return false;
		}
	}
	return uiEnd > uiStart;
}


//////////////////////////////////////////////////////////////////////////
//
// Every changed file ticked, and the unversioned ones too or as they are.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommitChanges::TickAll(bool bUnversioned)
{
	size	i;

	for (i = 0; i < mcChanges.NumChanges(); i++)
	{
		if (bUnversioned || !mcChanges.GetChange(i)->IsUnversioned())
		{
			maiTicked.SetValue(i, 1);
		}
	}
}


size CIDECommitChanges::NumTicked(void)
{
	size	i;
	size	uiTicked;

	uiTicked = 0;
	for (i = 0; i < maiTicked.NumElements(); i++)
	{
		uiTicked += (maiTicked.GetValue(i) != 0) ? 1 : 0;
	}
	return uiTicked;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether git would commit everything or nothing: the commit concludes
// what is under way.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECommitChanges::IsConcluding(void) const
{
	return (meOperation == GOP_Merge) || (meOperation == GOP_CherryPick) || (meOperation == GOP_Revert);
}


bool CIDECommitChanges::HasTickedConflict(void)
{
	size	i;

	for (i = 0; i < mcChanges.NumChanges(); i++)
	{
		if ((maiTicked.GetValue(i) != 0) && (mcChanges.GetChange(i)->eState == GFS_Conflicted))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mapcChanges.Init();
	masRows.Init();
	muiShownVersion = MAX_SIZE;
	maszMessages.Init();
	mszBeforeAmend.Init();
	mszAmended.Init();
	mapcWaiting.Init();
	maszCommitted.Init();
	muiCommittedFiles = 0;
	mbCommitting = false;
	PostInit();
}


void CIDECommit::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CArrayIDECommitChanges, mapcChanges);
	U_Unknown(CArrayIDECommitRows, masRows);
	U_Size(muiShownVersion);
	U_Unknown(CArrayChars, maszMessages);
	U_String(mszBeforeAmend);
	U_String(mszAmended);
	U_Unknown(CArrayTemplate<CGitTask*>, mapcWaiting);
	U_Unknown(CArrayChars, maszCommitted);
	U_Size(muiCommittedFiles);
	U_Bool(mbCommitting);
	M_Pointer(mpTool);
	M_Pointer(mpPanel);
	M_Pointer(mpSplit);
	M_Pointer(mpToolbar);
	M_Pointer(mpCommands);
	M_Pointer(mpTree);
	M_Pointer(mpTreePane);
	M_Pointer(mpMenu);
	M_Pointer(mpNote);
	M_Pointer(mpAmend);
	M_Pointer(mpHistory);
	M_Pointer(mpHistoryMenu);
	M_Pointer(mpMessage);
	M_Pointer(mpMessagePane);
	M_Pointer(mpCommit);
	M_Pointer(mpDialog);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::Free(void)
{
	if (mpTree.IsNotNull())
	{
		mpTree->GetCheckedEvent()->Remove(this);
		mpTree->GetActivationEvent()->Remove(this);
		mpTree->GetSelectionEvent()->Remove(this);
		mpMessage->GetChangeEvent()->Remove(this);
		mpAmend->GetChangeEvent()->Remove(this);
		mpHistory->GetClickEvent()->Remove(this);
		mpCommit->GetClickEvent()->Remove(this);
	}
	if (mpHistoryMenu.IsNotNull())
	{
		mpHistoryMenu->GetItemClickEvent()->Remove(this);
	}
	ForgetWaiting();
	mapcWaiting.Kill();
	maszCommitted.Kill();
	mszAmended.Kill();
	mszBeforeAmend.Kill();
	maszMessages.Kill();
	masRows.Kill();
	ForgetChanges();
	mapcChanges.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Git.Commit", "Commit...", "Control+Alt+Shift+K", Ptr<CImageCel>(), this, &CIDECommit::ShowCommit);
	pCommands->AddPosted("Git.Rollback", "Rollback...", "Control+Alt+Z", Ptr<CImageCel>(), this, &CIDECommit::Rollback)->SetEnabledCheck(this, &CIDECommit::CanRollback);
}


void CIDECommit::AddGitItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Git.Commit"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Git.Rollback"));
}


//////////////////////////////////////////////////////////////////////////
//
// The Commit tool window, put at psPlace and hidden until it is shown:
// its toolbar over the tree, and under a sash the message's part.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::CreatePane(SDockPlace* psPlace)
{
	Ptr<CWindow>		pWindow;
	Ptr<CWindowTheme>	pTheme;
	Ptr<CGridContainer>	pLower;
	Ptr<CGridContainer>	pOptions;
	Ptr<CGridContainer>	pButtons;
	Ptr<CCommand>		pDiff;
	Ptr<CCommand>		pRefresh;
	Ptr<CCommand>		pRollback;

	pWindow = mpcContent->GetWindow();
	pTheme = mpcContent->GetTheme();
	OTMallocHeld<CCommandSet>(mpCommands);
	mpCommands->SetPostWindow(pWindow);
	pRefresh = mpCommands->Add("Commit.Refresh", "Refresh", "", mpcContent->GetToolIcon(ITI_Rerun), this, &CIDECommit::Refresh);
	pRollback = mpCommands->AddPosted("Commit.Rollback", "Rollback...", "Control+Alt+Z", mpcContent->GetToolIcon(ITI_Rollback), this, &CIDECommit::RollbackSelected);
	pRollback->SetEnabledCheck(this, &CIDECommit::HasSelectedVersioned);
	pDiff = mpCommands->Add("Commit.ShowDiff", "Show Diff", "Control+D", mpcContent->GetToolIcon(ITI_ShowDiff), this, &CIDECommit::ShowDiff);
	pDiff->SetEnabledCheck(this, &CIDECommit::HasSelectedChange);

	OTMallocHeld<CTreeContainer>(mpTree, pWindow, pTheme);
	mpTree->SetAlignment(CSH_Stretch, CSV_Top);
	mpTree->SetChecksNested(true);
	mpTree->SetTypeToFind(true);
	mpTree->GetCheckedEvent()->Add(this, &CIDECommit::NodeChecked);
	mpTree->GetActivationEvent()->Add(this, &CIDECommit::NodeActivated);
	mpTree->GetSelectionEvent()->Add(this, &CIDECommit::SelectionChanged);
	mpTree->SetInputActionsEnabled(CIC_JumpToSource, false);
	mpTree->AddInputAction(CIC_JumpToSource, this, &CIDECommit::JumpToSource);
	mpTree->AddInputAction(CIC_Duplicate, this, &CIDECommit::ShowDiff);
	mpTree->AddInputAction(CIC_ClearSelection, this, &CIDECommit::ReturnToEditor);
	OTMallocHeld<CScrollPane>(mpTreePane, pWindow, pTheme);
	mpTreePane->SetContent(mpTree);
	mpTreePane->SetAlignment(CSH_Stretch, CSV_Stretch);

	CreateMenu(mpMenu);
	mpMenu->AddItem(pDiff);
	mpMenu->AddItem(mpCommands->Add("Commit.JumpToSource", "Jump to Source", "F4", Ptr<CImageCel>(), this, &CIDECommit::JumpToSource));
	mpCommands->Find("Commit.JumpToSource")->SetEnabledCheck(this, &CIDECommit::HasSelectedFile);
	mpMenu->AddItem(pRollback);
	mpMenu->AddSeparator();
	mpMenu->AddItem(mpCommands->Add("Commit.AddToGit", "Add to Git", "", Ptr<CImageCel>(), this, &CIDECommit::AddToGit));
	mpCommands->Find("Commit.AddToGit")->SetEnabledCheck(this, &CIDECommit::HasSelectedUnversioned);
	mpMenu->AddItem(mpCommands->AddPosted("Commit.Delete", "Delete...", "", Ptr<CImageCel>(), this, &CIDECommit::DeleteFile));
	mpCommands->Find("Commit.Delete")->SetEnabledCheck(this, &CIDECommit::HasSelectedUnversioned);
	mpMenu->AddSeparator();
	mpMenu->AddItem(pRefresh);
	mpTree->SetContextMenu(mpMenu);

	OTMallocHeld<CToolbar>(mpToolbar, pWindow, pTheme, false);
	mpToolbar->SetAlignment(CSH_Stretch, CSV_Top);
	mpToolbar->AddCommand(pRefresh);
	mpToolbar->AddCommand(pRollback, mpcContent->GetToolIcon(ITI_Rollback, true));
	mpToolbar->AddCommand(pDiff, mpcContent->GetToolIcon(ITI_ShowDiff, true));

	OTMallocHeld<CLabel>(mpNote, pWindow, mpcContent->GetDimFont(), "");
	mpNote->SetAlignment(CSH_Stretch, CSV_Center);
	mpNote->SetShortens(true);
	OTMallocHeld<CCheckBox>(mpAmend, pWindow, pTheme, "Amend");
	mpAmend->SetAlignment(CSH_Left, CSV_Center);
	mpAmend->GetChangeEvent()->Add(this, &CIDECommit::AmendChanged);
	OTMallocHeld<CButton>(mpHistory, pWindow, pTheme, BL_Small, Ptr<CImageCel>(), "Messages");
	mpHistory->SetToolTip("The messages committed last");
	mpHistory->SetAlignment(CSH_Right, CSV_Center);
	mpHistory->GetClickEvent()->Add(this, &CIDECommit::HistoryClicked);
	pOptions = OTMalloc<CGridContainer>(pWindow);
	pOptions->SetAlignment(CSH_Stretch, CSV_Center);
	pOptions->AddComponent(mpAmend, 0, 0, 1, 1, 1, 0);
	pOptions->AddComponent(mpHistory, 1, 0, 1, 1, 0, 0);

	OTMallocHeld<CTextArea>(mpMessage, pWindow, pTheme, mpcContent->GetCodeFamily(), "");
	mpMessage->SetWordWrap(true);
	mpMessage->SetColour(pTheme->GetColour(TC_Text));
	mpMessage->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpMessage->GetChangeEvent()->Add(this, &CIDECommit::MessageChanged);
	OTMallocHeld<CScrollPane>(mpMessagePane, pWindow, pTheme);
	mpMessagePane->SetContent(mpMessage);
	mpMessagePane->SetAlignment(CSH_Stretch, CSV_Stretch);

	OTMallocHeld<CButton>(mpCommit, pWindow, pTheme, "Commit");
	mpCommit->SetAlignment(CSH_Left, CSV_Center);
	mpCommit->GetClickEvent()->Add(this, &CIDECommit::CommitClicked);
	pButtons = OTMalloc<CGridContainer>(pWindow);
	pButtons->SetAlignment(CSH_Stretch, CSV_Center);
	pButtons->AddComponent(mpCommit, 0, 0, 1, 1, 1, 0);

	//The message is the colour of what is round it: a line over it and one under show where it is.
	pLower = OTMalloc<CGridContainer>(pWindow);
	pLower->SetAlignment(CSH_Stretch, CSV_Stretch);
	pLower->AddComponent(pOptions, 0, 0, 1, 1, 1, 0);
	pLower->AddComponent(mpNote, 0, 1, 1, 1, 1, 0);
	pLower->AddComponent(CreateLine(), 0, 2, 1, 1, 1, 0);
	pLower->AddComponent(mpMessagePane, 0, 3, 1, 1, 1, 1);
	pLower->AddComponent(CreateLine(), 0, 4, 1, 1, 1, 0);
	pLower->AddComponent(pButtons, 0, 5, 1, 1, 1, 0);

	OTMallocHeld<CSplitContainer>(mpSplit, pWindow, pTheme, false);
	mpSplit->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpSplit->SetComponents(mpTreePane, pLower);
	mpSplit->SetShare(IDE_COMMIT_TREE_SHARE);

	OTMallocHeld<CGridContainer>(mpPanel, pWindow, CSH_Stretch, CSV_Stretch);
	mpPanel->AddComponent(mpToolbar, 0, 0, 1, 1, 1, 0);
	mpPanel->AddComponent(mpSplit, 0, 1, 1, 1, 1, 1);
	mpTool = mpcContent->GetDock()->AddPane(IDE_COMMIT_ID, "Commit", NULL, mpPanel, DPK_Tool, psPlace, false);
	UpdateState();
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick: while the window can be seen, the changes are the last
// statuses'.  It never waits for a time: a status read is at a tick.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDECommit::PollCommit(void)
{
	if (mpTool.IsNull() || !mpcContent->GetDock()->IsPaneVisible(mpTool))
	{
		return -1;
	}
	if (mpcContent->GetGitStatus()->GetGit()->GetStatusVersion() != muiShownVersion)
	{
		if (Update())
		{
			ShowTree();
		}
		UpdateState();
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The repositories are going: their changes are forgotten, and what is
// left to commit.  The message stays.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::Clear(void)
{
	ForgetWaiting();
	mbCommitting = false;
	ForgetChanges();
	muiShownVersion = MAX_SIZE;
	if (mpTree.IsNotNull())
	{
		mpTree->RemoveAllNodes();
		masRows.ReInit();
		UpdateState();
	}
}


void CIDECommit::ForgetChanges(void)
{
	size				i;
	CIDECommitChanges*	pcChanges;

	for (i = 0; i < mapcChanges.NumElements(); i++)
	{
		pcChanges = mapcChanges.GetPtr(i);
		SafeKill(pcChanges);
	}
	mapcChanges.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The changes of every repository are its status's now.  True if any are
// different.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECommit::Update(void)
{
	CGitRepositories*	pcGit;
	CIDECommitChanges*	pcChanges;
	size				i;
	bool				bChanged;

	pcGit = mpcContent->GetGitStatus()->GetGit();
	muiShownVersion = pcGit->GetStatusVersion();
	bChanged = false;
	for (i = 0; i < pcGit->NumRepositories(); i++)
	{
		if (i >= mapcChanges.NumElements())
		{
			pcChanges = NewMalloc<CIDECommitChanges>();
			pcChanges->Init(pcGit->GetRepository(i));
			mapcChanges.Add(pcChanges);
		}
		bChanged |= mapcChanges.GetPtr(i)->Update();
	}
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// The tree made from the changes: under each repository's name when there
// is more than one with any, its Changes and its Unversioned Files, open,
// with how many are in each.  The file selected stays so.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::ShowTree(void)
{
	CIDECommitChanges*	pcChanges;
	SIDECommitRow*		psRow;
	CChars				szSelected;
	CChars				szText;
	CChars				szName;
	size				i;
	size				uiListed;
	size				uiSelected;
	int32				iParent;
	int32				iNode;

	szSelected.Init();
	psRow = GetSelectedRow();
	uiSelected = MAX_SIZE;
	if (psRow)
	{
		uiSelected = psRow->uiRepository;
		mpTree->GetNodeText(mpTree->GetSelectedNode(), &szSelected);
	}
	mpTree->RemoveAllNodes();
	masRows.ReInit();

	uiListed = 0;
	for (i = 0; i < mapcChanges.NumElements(); i++)
	{
		uiListed += (mapcChanges.GetPtr(i)->mcChanges.NumChanges() > 0) ? 1 : 0;
	}
	for (i = 0; i < mapcChanges.NumElements(); i++)
	{
		pcChanges = mapcChanges.GetPtr(i);
		if (pcChanges->mcChanges.NumChanges() == 0)
		{
			continue;
		}
		iParent = TREE_NO_NODE;
		if (uiListed > 1)
		{
			szName.Init();
			AppendRepositoryName(pcChanges->mpcRepository, &szName);
			iParent = mpTree->AddNode(TREE_NO_NODE, szName.Text(), mpcContent->GetFolderIcon());
			szName.Kill();
		}
		AddGroup(iParent, i, false);
		AddGroup(iParent, i, true);
	}
	TickTree();
	mpTree->ExpandAll();

	for (iNode = 0; (uiSelected != MAX_SIZE) && (iNode < mpTree->NumNodes()); iNode++)
	{
		if ((mpTree->GetNodeData(iNode) > 0) && (masRows.Get((size)mpTree->GetNodeData(iNode) - 1)->uiRepository == uiSelected))
		{
			szText.Init();
			mpTree->GetNodeText(iNode, &szText);
			if (szText.Equals(szSelected))
			{
				mpTree->SelectNode(iNode);
				uiSelected = MAX_SIZE;
			}
			szText.Kill();
		}
	}
	szSelected.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A repository's changed files, or its unversioned ones, under iParent;
// nothing if it has none.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDECommit::AddGroup(int32 iParent, size uiRepository, bool bUnversioned)
{
	CGitChanges*	pcChanges;
	CChars			szText;
	const char*		szName;
	size			uiStart;
	size			uiEnd;
	size			i;
	int32			iNode;

	pcChanges = &mapcChanges.GetPtr(uiRepository)->mcChanges;
	uiStart = bUnversioned ? pcChanges->NumVersioned() : 0;
	uiEnd = bUnversioned ? pcChanges->NumChanges() : pcChanges->NumVersioned();
	if (uiStart == uiEnd)
	{
		return TREE_NO_NODE;
	}
	szName = bUnversioned ? "Unversioned Files" : "Changes";
	szText.Init(szName);
	szText.Append("  ");
	szText.Append((uint32)(uiEnd - uiStart));
	szText.Append((uiEnd - uiStart == 1) ? " file" : " files");
	iNode = mpTree->AddNode(iParent, szText.Text());
	mpTree->AddNodeRange(iNode, strlen(szName), szText.Length() - strlen(szName), mpcContent->GetDimFont());
	szText.Kill();
	for (i = uiStart; i < uiEnd; i++)
	{
		AddChange(iNode, uiRepository, i);
	}
	return iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// A file's row: its name in its state's colour, then its folder, and
// where a renamed one was, dim.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::AddChange(int32 iParent, size uiRepository, size uiChange)
{
	SGitChange*		psChange;
	SIDECommitRow*	psRow;
	Ptr<CFont>		pFont;
	CChars			szText;
	const char*		szName;
	size			uiFolder;
	int32			iNode;

	psChange = mapcChanges.GetPtr(uiRepository)->mcChanges.GetChange(uiChange);
	psRow = masRows.Add();
	psRow->uiRepository = uiRepository;
	psRow->uiChange = uiChange;

	szName = FindPathFileName(psChange->szPath.Text());
	szText.Init(szName);
	uiFolder = (size)(szName - psChange->szPath.Text());
	if (uiFolder > 0)
	{
		szText.Append("  ");
		szText.Append(psChange->szPath.Text(), uiFolder - 1);
	}
	if (!psChange->szOriginalPath.Empty())
	{
		szText.Append("  renamed from ")->Append(psChange->szOriginalPath);
	}
	iNode = mpTree->AddNode(iParent, szText.Text(), mpcContent->GetFileTypeIcon((size)FindSourceFileKind(szName)), (int64)masRows.NumElements());
	pFont = GetGitStateFont(mpcContent->GetFontColours(), psChange->eState);
	if (pFont.IsNotNull())
	{
		mpTree->SetNodeFont(iNode, pFont);
	}
	if (szText.Length() > strlen(szName))
	{
		mpTree->AddNodeRange(iNode, strlen(szName), szText.Length() - strlen(szName), mpcContent->GetDimFont());
	}
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The rows' boxes are ticked as the changes are, and those over them
// follow.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::TickTree(void)
{
	SIDECommitRow*	psRow;
	int32			iNode;
	int64			iData;

	for (iNode = 0; iNode < mpTree->NumNodes(); iNode++)
	{
		iData = mpTree->GetNodeData(iNode);
		if (iData > 0)
		{
			psRow = masRows.Get((size)iData - 1);
			mpTree->SetNodeChecked(iNode, mapcChanges.GetPtr(psRow->uiRepository)->maiTicked.GetValue(psRow->uiChange) != 0);
		}
	}
	mpTree->UpdateNestedChecks();
}


//////////////////////////////////////////////////////////////////////////
//
// A box was ticked or cleared, and those under it with it: the changes
// are as the boxes are.  What is under way commits everything, so its
// repository's changed files stay ticked.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::NodeChecked(CTreeContainer* pcTree, int32)
{
	SIDECommitRow*		psRow;
	CIDECommitChanges*	pcChanges;
	int32				iNode;
	int64				iData;
	bool				bPutBack;

	bPutBack = false;
	for (iNode = 0; iNode < pcTree->NumNodes(); iNode++)
	{
		iData = pcTree->GetNodeData(iNode);
		if (iData > 0)
		{
			psRow = masRows.Get((size)iData - 1);
			pcChanges = mapcChanges.GetPtr(psRow->uiRepository);
			if (pcChanges->IsConcluding() && !pcChanges->mcChanges.GetChange(psRow->uiChange)->IsUnversioned())
			{
				bPutBack |= !pcTree->IsNodeChecked(iNode);
			}
			else
			{
				pcChanges->maiTicked.SetValue(psRow->uiChange, pcTree->IsNodeChecked(iNode) ? 1 : 0);
			}
		}
	}
	if (bPutBack)
	{
		TickTree();
	}
	UpdateState();
}


//////////////////////////////////////////////////////////////////////////
//
// The repository Amend would change the last commit of: that of the
// ticked files, or with none ticked the one the toolbar's branch is of.
// MAX_SIZE if there isn't one: files of several are ticked, it has no
// commit, or something is under way in it.
//
//////////////////////////////////////////////////////////////////////////
size CIDECommit::FindAmended(void)
{
	CGitRepository*	pcCurrent;
	size			i;
	size			uiFound;

	uiFound = MAX_SIZE;
	for (i = 0; i < mapcChanges.NumElements(); i++)
	{
		if (mapcChanges.GetPtr(i)->NumTicked() > 0)
		{
			if (uiFound != MAX_SIZE)
			{
				return MAX_SIZE;
			}
			uiFound = i;
		}
	}
	if (uiFound == MAX_SIZE)
	{
		pcCurrent = mpcContent->GetGitStatus()->FindCurrentRepository();
		for (i = 0; (i < mapcChanges.NumElements()) && (uiFound == MAX_SIZE); i++)
		{
			uiFound = (mapcChanges.GetPtr(i)->mpcRepository == pcCurrent) ? i : MAX_SIZE;
		}
	}
	if ((uiFound != MAX_SIZE) && ((mapcChanges.GetPtr(uiFound)->meOperation != GOP_None) || (mapcChanges.GetPtr(uiFound)->mpcRepository->GetStatus()->GetHead()[0] == '\0')))
	{
		return MAX_SIZE;
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// What can be done, and the line saying why something can't be or what
// will be, as the boxes, the message and the repositories are now.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::UpdateState(void)
{
	CIDECommitChanges*	pcChanges;
	CGitStatus*			pcStatus;
	CChars				szNote;
	CChars				szMessage;
	size				i;
	size				uiTicked;
	size				uiAmended;
	bool				bCan;

	uiAmended = FindAmended();
	if (mpAmend->IsTicked() && (uiAmended == MAX_SIZE))
	{
		mpAmend->SetTicked(false);
		mpMessage->SetText(mszBeforeAmend.Text());
	}
	mpAmend->SetEnabled((uiAmended != MAX_SIZE) && !mbCommitting);

	szNote.Init();
	uiTicked = 0;
	bCan = !mbCommitting;
	for (i = 0; i < mapcChanges.NumElements(); i++)
	{
		pcChanges = mapcChanges.GetPtr(i);
		uiTicked += pcChanges->NumTicked();
		if (pcChanges->NumTicked() == 0)
		{
			continue;
		}
		if (pcChanges->HasTickedConflict())
		{
			bCan = false;
			szNote.Set("Resolve the files in conflict to commit.");
		}
		else if (pcChanges->meOperation == GOP_Rebase)
		{
			bCan = false;
			szNote.Set("Rebasing: Git, Continue commits what is resolved.");
		}
		else if (pcChanges->IsConcluding() && szNote.Empty())
		{
			szNote.Set(GetGitOperationName(pcChanges->meOperation));
			szNote.Append(": git commits every change.");
		}
	}
	if (mpAmend->IsTicked())
	{
		pcStatus = mapcChanges.GetPtr(uiAmended)->mpcRepository->GetStatus();
		if ((pcStatus->GetUpstream()[0] != '\0') && (pcStatus->GetAhead() == 0))
		{
			szNote.Set("The last commit is already on ");
			szNote.Append(pcStatus->GetUpstream());
			szNote.Append(": amended, it needs a forced push.");
		}
	}
	SetNote(szNote.Text());
	szNote.Kill();

	szMessage.Init(mpMessage->GetText());
	szMessage.StripWhitespace(true);
	bCan &= !szMessage.Empty() && ((uiTicked > 0) || mpAmend->IsTicked());
	szMessage.Kill();
	mpCommit->SetEnabled(bCan);
	mpHistory->SetEnabled(maszMessages.NumElements() > 0);
	mpToolbar->Refresh();
}


void CIDECommit::SetNote(const char* szNote)
{
	if (StringCompare(mpNote->GetText(), szNote) != 0)
	{
		mpNote->SetText(szNote);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Git, Commit...: the window with the changes as they are now, every
// changed file ticked, and the keys in the message.  A merge's own
// message is put there if nothing has been typed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECommit::ShowCommit(void)
{
	CIDECommitChanges*	pcChanges;
	CTextFile			cFile;
	CFileUtil			cFileUtil;
	CArrayChars			aszLines;
	CChars				szFileName;
	CChars				szMessage;
	size				i;
	size				j;

	mpcContent->GetDocuments()->SaveAllFiles();
	mpcContent->GetGitStatus()->ReadGitStatus();
	Update();
	for (i = 0; i < mapcChanges.NumElements(); i++)
	{
		mapcChanges.GetPtr(i)->TickAll(false);
	}
	ShowTree();

	for (i = 0; (i < mapcChanges.NumElements()) && (mpMessage->GetText()[0] == '\0'); i++)
	{
		pcChanges = mapcChanges.GetPtr(i);
		szFileName.Init();
		if (pcChanges->IsConcluding() && FindGitFolder(pcChanges->mpcRepository->GetRoot(), &szFileName))
		{
			szFileName.Append("/MERGE_MSG");
			cFile.Init();
			if (cFileUtil.Exists(szFileName.Text()) && cFile.Read(szFileName.Text()))
			{
				//Its lines that start with a '#' are git's notes to whoever edits it.
				aszLines.Init();
				aszLines.Split(cFile.Text(), '\n');
				szMessage.Init();
				for (j = 0; j < aszLines.NumElements(); j++)
				{
					if (aszLines.GetText(j)[0] != '#')
					{
						szMessage.Append(aszLines.GetText(j))->Append('\n');
					}
				}
				szMessage.StripWhitespace(true);
				mpMessage->SetText(szMessage.Text());
				szMessage.Kill();
				aszLines.Kill();
			}
			cFile.Kill();
		}
		szFileName.Kill();
	}

	mpcContent->GetDock()->Activate(mpTool);
	mpcContent->GetWindow()->Layout();
	mpcContent->GetWindow()->GetFocus()->SetFocus(mpMessage);
	UpdateState();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The ticked files committed, a commit for each repository they are in,
// one after another.  False if nothing was started.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECommit::Commit(void)
{
	CIDECommitChanges*	pcChanges;
	CGitCommitTask*		pcTask;
	CChars				szMessage;
	size				uiAmended;
	size				i;
	size				j;

	UpdateState();
	if (!mpCommit->IsEnabled())
	{
		return false;
	}

	szMessage.Init(mpMessage->GetText());
	szMessage.StripWhitespace(true);
	uiAmended = mpAmend->IsTicked() ? FindAmended() : MAX_SIZE;
	maszCommitted.ReInit();
	muiCommittedFiles = 0;
	for (i = 0; i < mapcChanges.NumElements(); i++)
	{
		pcChanges = mapcChanges.GetPtr(i);
		if ((pcChanges->NumTicked() == 0) && (i != uiAmended))
		{
			continue;
		}
		pcTask = NewMalloc<CGitCommitTask>();
		pcTask->Init(pcChanges->mpcRepository, szMessage.Text(), i == uiAmended);
		for (j = 0; j < pcChanges->mcChanges.NumChanges(); j++)
		{
			if (pcChanges->maiTicked.GetValue(j) != 0)
			{
				pcTask->AddChange(pcChanges->mcChanges.GetChange(j));
				muiCommittedFiles++;
			}
		}
		mapcWaiting.Add((CGitTask**)&pcTask);
	}
	szMessage.Kill();

	mbCommitting = true;
	pcTask = (CGitCommitTask*)*mapcWaiting.Get(0);
	mapcWaiting.RemoveAt(0);
	if (!mpcContent->GetGitCommands()->Run(pcTask, this, true))
	{
		ForgetWaiting();
		mbCommitting = false;
	}
	UpdateState();
	return mbCommitting;
}


//////////////////////////////////////////////////////////////////////////
//
// A commit has ended: the next repository's is made, or if it was the
// last the message is cleared and kept among the last ones.  If it failed
// the others aren't made, and the status line says which were.  A
// rollback has nothing more to do.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::GitTaskEnded(CGitTask* pcTask)
{
	CGitTask*	pcNext;
	CChars		szName;
	CChars		szStatus;
	CChars		szCommitted;

	if (!mbCommitting)
	{
		if (!pcTask->Succeeded())
		{
			mpcContent->GetGitCommands()->ShowFailure(pcTask);
		}
		return;
	}

	szName.Init();
	AppendRepositoryName(pcTask->GetRepository(), &szName);
	if (!pcTask->Succeeded())
	{
		mpcContent->GetGitCommands()->ShowFailure(pcTask);
		if (maszCommitted.NumElements() > 0)
		{
			szCommitted.Init();
			maszCommitted.Join(&szCommitted, ", ", " and ");
			szStatus.Init(mpcContent->GetStatus());
			szStatus.Append("  Committed only in ")->Append(szCommitted)->Append('.');
			mpcContent->ShowStatus(szStatus.Text());
			szStatus.Kill();
			szCommitted.Kill();
		}
		ForgetWaiting();
		mbCommitting = false;
	}
	else
	{
		maszCommitted.Add(szName.Text());
		if (mapcWaiting.NumElements() > 0)
		{
			pcNext = *mapcWaiting.Get(0);
			mapcWaiting.RemoveAt(0);
			mbCommitting = mpcContent->GetGitCommands()->Run(pcNext, this, true);
		}
		else
		{
			mbCommitting = false;
			ShowCommitted();
		}
	}
	szName.Kill();
	UpdateState();
}


//////////////////////////////////////////////////////////////////////////
//
// Every commit was made: the status line says what of, and the message's
// box is ready for the next.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::ShowCommitted(void)
{
	CChars	szMessage;
	CChars	szStatus;

	szMessage.Init(mpMessage->GetText());
	szMessage.StripWhitespace(true);
	szStatus.Init(mpAmend->IsTicked() ? "Amended with " : "Committed ");
	szStatus.Append((uint32)muiCommittedFiles)->Append((muiCommittedFiles == 1) ? " file" : " files");
	if (maszCommitted.NumElements() > 1)
	{
		szStatus.Append(" in ");
		maszCommitted.Join(&szStatus, ", ", " and ");
	}
	szStatus.Append(": ");
	szStatus.Append(szMessage.Text(), strcspn(szMessage.Text(), "\n"));
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
	RememberMessage(szMessage.Text());
	szMessage.Kill();
	mpAmend->SetTicked(false);
	mpMessage->SetText("");
}


void CIDECommit::ForgetWaiting(void)
{
	CGitTask*	pcTask;
	size		i;

	for (i = 0; i < mapcWaiting.NumElements(); i++)
	{
		pcTask = *mapcWaiting.Get(i);
		SafeKill(pcTask);
	}
	mapcWaiting.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Amend was ticked: the last commit's message is in the box, unless
// something else was typed.  Cleared: what was there before is back, if
// the message wasn't changed since.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::AmendChanged(void)
{
	size	uiAmended;

	uiAmended = FindAmended();
	if (mpAmend->IsTicked() && (uiAmended != MAX_SIZE))
	{
		mszBeforeAmend.Set(mpMessage->GetText());
		mapcChanges.GetPtr(uiAmended)->mpcRepository->ReadLastMessage(&mszAmended);
		mpMessage->SetText(mszAmended.Text());
	}
	else if (mszAmended.Equals(mpMessage->GetText()))
	{
		mpMessage->SetText(mszBeforeAmend.Text());
	}
	UpdateState();
}


//////////////////////////////////////////////////////////////////////////
//
// The message's box has szMessage in it, in place of what was there.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::SetMessage(const char* szMessage)
{
	mpMessage->SetText(szMessage);
	UpdateState();
}


void CIDECommit::MessageChanged(void) { UpdateState(); }
void CIDECommit::SelectionChanged(void) { mpToolbar->Refresh(); }
void CIDECommit::CommitClicked(void) { Commit(); }


//////////////////////////////////////////////////////////////////////////
//
// The messages committed last, in a menu under their button: the one
// chosen is put in the box.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::HistoryClicked(void)
{
	SInt32Vec2	sPosition;
	CChars		szItem;
	const char*	szMessage;
	size		i;
	size		uiLength;

	if (mpHistoryMenu.IsNull())
	{
		CreateMenu(mpHistoryMenu);
		mpHistoryMenu->GetItemClickEvent()->Add(this, &CIDECommit::HistoryChosen);
	}
	mpHistoryMenu->RemoveAllItems();
	for (i = maszMessages.NumElements(); i > 0; i--)
	{
		szMessage = maszMessages.GetText(i - 1);
		uiLength = strcspn(szMessage, "\n");
		szItem.Init();
		szItem.Append(szMessage, (uiLength > IDE_COMMIT_ITEM_LENGTH) ? IDE_COMMIT_ITEM_LENGTH : uiLength);
		if ((uiLength > IDE_COMMIT_ITEM_LENGTH) || (szMessage[uiLength] != '\0'))
		{
			szItem.Append(" ...");
		}
		mpHistoryMenu->AddItem(szItem.Text())->SetTag((int32)(i - 1));
		szItem.Kill();
	}
	sPosition = mpHistory->GetPosition();
	sPosition.y += mpHistory->GetActualSize().y;
	mpHistoryMenu->Open(sPosition, mpHistory, true);
}


void CIDECommit::HistoryChosen(CMenuItem* pcItem)
{
	if ((pcItem->GetTag() >= 0) && ((size)pcItem->GetTag() < maszMessages.NumElements()))
	{
		mpcContent->GetWindow()->GetFocus()->SetFocus(mpMessage);
		SetMessage(maszMessages.GetText((size)pcItem->GetTag()));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szMessage was committed: it is the latest of those kept.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::RememberMessage(const char* szMessage)
{
	if (maszMessages.Contains(szMessage))
	{
		maszMessages.Remove(szMessage);
	}
	maszMessages.Add(szMessage);
	while (maszMessages.NumElements() > IDE_COMMIT_MESSAGES)
	{
		maszMessages.Remove((size)0);
	}
	mpcContent->GetUserFile()->Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// The last messages in the workspace's user's file, <CommitMessage
// Text="Shapes: ..."/>, the last committed at the end.  A line end is written
// "\n" and a backslash "\\", as an attribute's line ends are read as
// spaces.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::WriteUser(CXMLWriter* pcWriter)
{
	CChars	szText;
	size	i;

	for (i = 0; i < maszMessages.NumElements(); i++)
	{
		szText.Init(maszMessages.GetText(i));
		szText.Replace("\\", "\\\\");
		szText.Replace("\n", "\\n");
		pcWriter->Begin(IDE_COMMIT_MESSAGE_TAG);
		pcWriter->Attribute("Text", szText.Text());
		pcWriter->End();
		szText.Kill();
	}
}


void CIDECommit::ReadUser(CMarkupTag* pcRoot)
{
	CMarkupTag*		pcTag;
	STagIterator	sIterator;
	const char*		szText;
	CChars			szMessage;

	maszMessages.ReInit();
	for (pcTag = pcRoot ? pcRoot->GetTag(IDE_COMMIT_MESSAGE_TAG, &sIterator) : NULL; pcTag; pcTag = pcRoot->GetNextTag(&sIterator))
	{
		szText = pcTag->GetStringAttribute("Text");
		if ((szText == NULL) || (maszMessages.NumElements() >= IDE_COMMIT_MESSAGES))
		{
			continue;
		}
		szMessage.Init();
		for (; *szText != '\0'; szText++)
		{
			if ((*szText == '\\') && (szText[1] != '\0'))
			{
				szText++;
				szMessage.Append((*szText == 'n') ? '\n' : *szText);
			}
			else
			{
				szMessage.Append(*szText);
			}
		}
		maszMessages.Add(szMessage.Text());
		szMessage.Kill();
	}
	if (mpTree.IsNotNull())
	{
		UpdateState();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The selected row's change, NULL for a group's row or none.
//
//////////////////////////////////////////////////////////////////////////
SIDECommitRow* CIDECommit::GetSelectedRow(void)
{
	int64	iData;

	if (mpTree.IsNull() || (mpTree->GetSelectedNode() == TREE_NO_NODE))
	{
		return NULL;
	}
	iData = mpTree->GetNodeData(mpTree->GetSelectedNode());
	return (iData > 0) ? masRows.Get((size)iData - 1) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the rows of the node, if it is a change's, and of those under it.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::GetNodeRows(int32 iNode, CArrayInt* paiDest)
{
	int32	iChild;

	if (iNode == TREE_NO_NODE)
	{
		return;
	}
	if (mpTree->GetNodeData(iNode) > 0)
	{
		paiDest->Add((int)mpTree->GetNodeData(iNode) - 1);
	}
	for (iChild = mpTree->GetFirstChild(iNode); iChild != TREE_NO_NODE; iChild = mpTree->GetNextSibling(iChild))
	{
		GetNodeRows(iChild, paiDest);
	}
}


bool CIDECommit::HasSelectedChange(void) { return GetSelectedRow() != NULL; }


bool CIDECommit::HasSelectedFile(void)
{
	SIDECommitRow*	psRow;

	psRow = GetSelectedRow();
	return psRow && (mapcChanges.GetPtr(psRow->uiRepository)->mcChanges.GetChange(psRow->uiChange)->eState != GFS_Deleted);
}


bool CIDECommit::HasSelectedUnversioned(void)
{
	SIDECommitRow*	psRow;

	psRow = GetSelectedRow();
	return psRow && mapcChanges.GetPtr(psRow->uiRepository)->mcChanges.GetChange(psRow->uiChange)->IsUnversioned();
}


void CIDECommit::GetFullPath(CGitRepository* pcRepository, const char* szPath, CChars* pszDest)
{
	pszDest->Set(pcRepository->GetRoot());
	pszDest->Append('/')->Append(szPath);
}


//////////////////////////////////////////////////////////////////////////
//
// The repository as a row and a message name it: its folder.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::AppendRepositoryName(CGitRepository* pcRepository, CChars* pszDest)
{
	pszDest->Append(FindPathFileName(pcRepository->GetRoot()));
}


//////////////////////////////////////////////////////////////////////////
//
// Enter or a double click on a file opens its diff; a group's row is
// opened and closed by the tree.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::NodeActivated(void) { ShowDiff(); }


//////////////////////////////////////////////////////////////////////////
//
// The selected file's diff: as it was in the last commit, by the path it
// had there, against as it is.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::ShowDiff(void)
{
	SIDECommitRow*	psRow;
	CGitRepository*	pcRepository;
	SGitChange*		psChange;
	CChars			szPath;
	CChars			szOriginal;

	psRow = GetSelectedRow();
	if (psRow == NULL)
	{
		return;
	}
	pcRepository = mapcChanges.GetPtr(psRow->uiRepository)->mpcRepository;
	psChange = mapcChanges.GetPtr(psRow->uiRepository)->mcChanges.GetChange(psRow->uiChange);
	szPath.Init();
	szOriginal.Init();
	GetFullPath(pcRepository, psChange->szPath.Text(), &szPath);
	GetFullPath(pcRepository, psChange->szOriginalPath.Empty() ? psChange->szPath.Text() : psChange->szOriginalPath.Text(), &szOriginal);
	mpcContent->GetDiffs()->OpenChangeDiff(szOriginal.Text(), szPath.Text(), psChange->eState == GFS_Deleted);
	szOriginal.Kill();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// F4: the selected file opened.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::JumpToSource(void)
{
	SIDECommitRow*	psRow;
	CChars			szPath;

	if (!HasSelectedFile())
	{
		return;
	}
	psRow = GetSelectedRow();
	szPath.Init();
	GetFullPath(mapcChanges.GetPtr(psRow->uiRepository)->mpcRepository, mapcChanges.GetPtr(psRow->uiRepository)->mcChanges.GetChange(psRow->uiChange)->szPath.Text(), &szPath);
	mpcContent->GetDocuments()->OpenFile(szPath.Text());
	szPath.Kill();
}


void CIDECommit::ReturnToEditor(void)
{
	if (mpTree->IsFinding())
	{
		mpTree->StopFinding();
		return;
	}
	mpcContent->GetDocuments()->FocusActiveEditor();
}


//////////////////////////////////////////////////////////////////////////
//
// The statuses read again now.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::Refresh(void)
{
	mpcContent->GetGitStatus()->ReadGitStatus();
	PollCommit();
}


//////////////////////////////////////////////////////////////////////////
//
// Add to Git: the selected unversioned file is tracked from now.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::AddToGit(void)
{
	SIDECommitRow*	psRow;
	CGitRepository*	pcRepository;
	CChars			szPath;

	if (!HasSelectedUnversioned())
	{
		return;
	}
	psRow = GetSelectedRow();
	pcRepository = mapcChanges.GetPtr(psRow->uiRepository)->mpcRepository;
	szPath.Init();
	GetFullPath(pcRepository, mapcChanges.GetPtr(psRow->uiRepository)->mcChanges.GetChange(psRow->uiChange)->szPath.Text(), &szPath);
	if (!pcRepository->Add(szPath.Text()))
	{
		mpcContent->ShowCannot("add", FindPathFileName(szPath.Text()), pcRepository->GetErrors());
	}
	szPath.Kill();
	Refresh();
}


//////////////////////////////////////////////////////////////////////////
//
// Asks szMessage over the files it is about.  True if szButton was
// clicked, not Cancel.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECommit::Ask(const char* szTitle, const char* szMessage, CArrayChars* paszItems, const char* szButton)
{
	size	i;
	bool	bResult;

	OTMallocHeld<CMessageDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), szTitle, szMessage);
	for (i = 0; i < paszItems->NumElements(); i++)
	{
		mpDialog->AddItem(paszItems->GetText(i));
	}
	mpDialog->GetDialog()->SetOKCaption(szButton);
	bResult = mpDialog->Show();
	mpDialog = NULL;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Delete...: the selected unversioned file, which git can't bring back,
// deleted once it has been asked about.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::DeleteFile(void)
{
	SIDECommitRow*	psRow;
	CGitRepository*	pcRepository;
	CArrayChars		aszItems;
	CFileUtil		cFileUtil;
	CChars			szPath;

	if (!HasSelectedUnversioned())
	{
		return;
	}
	psRow = GetSelectedRow();
	pcRepository = mapcChanges.GetPtr(psRow->uiRepository)->mpcRepository;
	aszItems.Init();
	aszItems.Add(mapcChanges.GetPtr(psRow->uiRepository)->mcChanges.GetChange(psRow->uiChange)->szPath.Text());
	szPath.Init();
	GetFullPath(pcRepository, aszItems.GetText(0), &szPath);
	if (Ask("Delete", "Delete this file?  It isn't in git, so it can't be brought back.", &aszItems, "Delete"))
	{
		if (!cFileUtil.Delete(szPath.Text()))
		{
			mpcContent->ShowCannot("delete", FindPathFileName(szPath.Text()), "it couldn't be deleted from the disk");
		}
		Refresh();
	}
	szPath.Kill();
	aszItems.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Rollback... is for the Commit window's selected files while its tree
// has the keys, else for the active editor's file: whether there is a
// change to roll back.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECommit::CanRollback(void)
{
	Ptr<CIDEEditorTab>	pTab;

	if (mpTree.IsNotNull() && mpTree->IsFocussed())
	{
		return HasSelectedVersioned();
	}
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	return pTab.IsNotNull() && (pTab->GetGitState() != GFS_Unmodified) && (pTab->GetGitState() != GFS_Untracked) && (pTab->GetGitState() != GFS_Ignored);
}


bool CIDECommit::HasSelectedVersioned(void)
{
	CArrayInt		aiRows;
	SIDECommitRow*	psRow;
	size			i;
	bool			bFound;

	aiRows.Init();
	GetNodeRows(mpTree->GetSelectedNode(), &aiRows);
	bFound = false;
	for (i = 0; i < aiRows.NumElements(); i++)
	{
		psRow = masRows.Get((size)aiRows.GetValue(i));
		bFound |= !mapcChanges.GetPtr(psRow->uiRepository)->mcChanges.GetChange(psRow->uiChange)->IsUnversioned();
	}
	aiRows.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The files put back as they were in the last commit, once they have been
// asked about.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECommit::Rollback(void)
{
	Ptr<CIDEEditorTab>	pTab;
	CGitRepository*		pcRepository;
	SIDECommitRow*		psRow;
	CArrayInt			aiRows;
	CChars				szPath;
	size				i;
	bool				bResult;

	if (mpTree->IsFocussed())
	{
		return RollbackSelected();
	}
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull())
	{
		return false;
	}
	mpcContent->GetDocuments()->SaveAllFiles();
	mpcContent->GetGitStatus()->ReadGitStatus();
	Update();
	ShowTree();
	aiRows.Init();
	szPath.Init();
	pcRepository = mpcContent->GetGitStatus()->GetGit()->FindRepository(pTab->GetFileName());
	if (pcRepository && pcRepository->GetRelativePath(pTab->GetFileName(), &szPath))
	{
		for (i = 0; i < masRows.NumElements(); i++)
		{
			psRow = masRows.Get(i);
			if ((mapcChanges.GetPtr(psRow->uiRepository)->mpcRepository == pcRepository) && mapcChanges.GetPtr(psRow->uiRepository)->mcChanges.GetChange(psRow->uiChange)->szPath.Equals(szPath))
			{
				aiRows.Add((int)i);
			}
		}
	}
	szPath.Kill();
	bResult = RollbackRows(&aiRows);
	aiRows.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The files of the Commit window's selected row, or of the group it is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDECommit::RollbackSelected(void)
{
	CArrayInt	aiRows;
	bool		bResult;

	mpcContent->GetDocuments()->SaveAllFiles();
	aiRows.Init();
	GetNodeRows(mpTree->GetSelectedNode(), &aiRows);
	bResult = RollbackRows(&aiRows);
	aiRows.Kill();
	return bResult;
}


bool CIDECommit::RollbackRows(CArrayInt* paiRows)
{
	CArrayTemplate<CGitTask*>	apcTasks;
	CIDECommitChanges*			pcChanges;
	CGitRollbackTask*			pcTask;
	SIDECommitRow*				psRow;
	SGitChange*					psChange;
	CArrayChars					aszItems;
	CChars						szMessage;
	size						i;
	size						j;
	size						uiAdded;
	bool						bResult;

	aszItems.Init();
	uiAdded = 0;
	for (i = 0; i < paiRows->NumElements(); i++)
	{
		psRow = masRows.Get((size)paiRows->GetValue(i));
		psChange = mapcChanges.GetPtr(psRow->uiRepository)->mcChanges.GetChange(psRow->uiChange);
		if (!psChange->IsUnversioned())
		{
			aszItems.Add(psChange->szPath.Text());
			uiAdded += (psChange->eState == GFS_Added) ? 1 : 0;
		}
	}
	if (aszItems.NumElements() == 0)
	{
		aszItems.Kill();
		mpcContent->ShowStatus("There is nothing to roll back.");
		return false;
	}

	szMessage.Init((aszItems.NumElements() == 1) ? "Put this file back as it was in the last commit?" : "Put these files back as they were in the last commit?");
	szMessage.Append((uiAdded == aszItems.NumElements()) ? "  Added files are only taken out of git." : "  Their changes since are lost.");
	bResult = Ask("Rollback Changes", szMessage.Text(), &aszItems, "Rollback");
	szMessage.Kill();
	aszItems.Kill();
	if (!bResult)
	{
		return false;
	}

	//One for each repository.
	apcTasks.Init();
	for (j = 0; j < mapcChanges.NumElements(); j++)
	{
		pcChanges = mapcChanges.GetPtr(j);
		pcTask = NULL;
		for (i = 0; i < paiRows->NumElements(); i++)
		{
			psRow = masRows.Get((size)paiRows->GetValue(i));
			if (psRow->uiRepository == j)
			{
				if (pcTask == NULL)
				{
					pcTask = NewMalloc<CGitRollbackTask>();
					pcTask->Init(pcChanges->mpcRepository);
				}
				pcTask->AddChange(pcChanges->mcChanges.GetChange(psRow->uiChange));
			}
		}
		if (pcTask)
		{
			apcTasks.Add((CGitTask**)&pcTask);
		}
	}
	for (i = 0; i < apcTasks.NumElements(); i++)
	{
		bResult &= mpcContent->GetGitCommands()->Run(*apcTasks.Get(i), this, true);
	}
	apcTasks.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The node whose name is szName, a file's or a group's (the start of its
// text, before the dim part), TREE_NO_NODE if none is: for scripted runs.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDECommit::FindNode(const char* szName)
{
	CChars	szText;
	int32	iNode;
	size	uiLength;
	bool	bFound;

	uiLength = strlen(szName);
	for (iNode = 0; iNode < mpTree->NumNodes(); iNode++)
	{
		szText.Init();
		mpTree->GetNodeText(iNode, &szText);
		bFound = szText.StartsWith(szName) && ((szText.Length() == uiLength) || (szText.GetChar(uiLength) == ' '));
		szText.Kill();
		if (bFound)
		{
			return iNode;
		}
	}
	return TREE_NO_NODE;
}


//////////////////////////////////////////////////////////////////////////
//
// The window as text, for scripted runs: a line for each row, indented,
// with its box ("[x]", "[-]" partly, "[ ]"), then the message and what can
// be done.
//
//////////////////////////////////////////////////////////////////////////
void CIDECommit::Print(CChars* pszDest)
{
	CChars	szText;
	int32	iNode;

	for (iNode = 0; iNode < mpTree->NumNodes(); iNode++)
	{
		pszDest->Append(' ', (size)mpTree->GetNodeDepth(iNode) * 2);
		pszDest->Append(mpTree->IsNodeChecked(iNode) ? "[x] " : (mpTree->IsNodePartlyChecked(iNode) ? "[-] " : "[ ] "));
		szText.Init();
		pszDest->Append(mpTree->GetNodeText(iNode, &szText));
		szText.Kill();
		pszDest->Append('\n');
	}
	szText.Init(mpMessage->GetText());
	szText.Replace("\n", " / ");
	pszDest->Append("Message [")->Append(szText)->Append("]");
	szText.Kill();
	pszDest->Append(mpAmend->IsTicked() ? ", amend" : (mpAmend->IsEnabled() ? "" : ", amend disabled"));
	pszDest->Append(mpCommit->IsEnabled() ? ", commit enabled" : ", commit disabled");
	if (mpNote->GetText()[0] != '\0')
	{
		pszDest->Append(", note: ")->Append(mpNote->GetText());
	}
	pszDest->Append('\n');
}


Ptr<CDockPane> CIDECommit::GetTool(void) const { return mpTool; }
Ptr<CTreeContainer> CIDECommit::GetTree(void) const { return mpTree; }
Ptr<CTextArea> CIDECommit::GetMessageArea(void) const { return mpMessage; }
Ptr<CCheckBox> CIDECommit::GetAmend(void) const { return mpAmend; }
Ptr<CCommandSet> CIDECommit::GetCommands(void) const { return mpCommands; }

