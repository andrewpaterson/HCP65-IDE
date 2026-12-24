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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "GitLib/GitBlame.h"
#include "IDEContent.h"
#include "IDEGit.h"
#include "IDEGitCommitPane.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommitPane::Init(CIDEContent* pcContent)
{
	Ptr<CWindow>		pWindow;
	Ptr<CWindowTheme>	pTheme;

	PreInit();
	mpcContent = pcContent;
	mpcRepository = NULL;
	mcDetails.Init();
	pWindow = mpcContent->GetWindow();
	pTheme = mpcContent->GetTheme();

	OTMallocHeld<CTreeContainer>(mpFiles, pWindow, pTheme);
	mpFiles->SetAlignment(CSH_Stretch, CSV_Top);
	mpFiles->GetActivationEvent()->Add(this, &CIDEGitCommitPane::ShowDiff);
	mpFiles->SetInputActionsEnabled(CIC_JumpToSource, false);
	mpFiles->AddInputAction(CIC_JumpToSource, this, &CIDEGitCommitPane::JumpToSource);
	mpFiles->AddInputAction(CIC_Duplicate, this, &CIDEGitCommitPane::ShowDiff);
	OTMallocHeld<CScrollPane>(mpFilesPane, pWindow, pTheme);
	mpFilesPane->SetContent(mpFiles);
	mpFilesPane->SetAlignment(CSH_Stretch, CSV_Stretch);

	OTMallocHeld<CTextArea>(mpText, pWindow, pTheme, mpcContent->GetPreviewFamily(), "");
	mpText->SetEditable(false);
	mpText->SetWordWrap(true);
	mpText->SetColour(pTheme->GetColour(TC_Text));
	mpText->SetAlignment(CSH_Stretch, CSV_Stretch);
	OTMallocHeld<CScrollPane>(mpTextPane, pWindow, pTheme);
	mpTextPane->SetContent(mpText);
	mpTextPane->SetAlignment(CSH_Stretch, CSV_Stretch);

	OTMallocHeld<CCommandSet>(mpCommands);
	CreateMenu(mpMenu);
	mpMenu->AddItem(mpCommands->Add("Files.ShowDiff", "Show Diff", "Control+D", Ptr<CImageCel>(), this, &CIDEGitCommitPane::ShowDiff));
	mpCommands->Find("Files.ShowDiff")->SetEnabledCheck(this, &CIDEGitCommitPane::HasFile);
	mpMenu->AddItem(mpCommands->Add("Files.CompareWithLocal", "Compare with Local", "", Ptr<CImageCel>(), this, &CIDEGitCommitPane::CompareWithLocal));
	mpCommands->Find("Files.CompareWithLocal")->SetEnabledCheck(this, &CIDEGitCommitPane::HasLocalFile);
	mpMenu->AddItem(mpCommands->Add("Files.JumpToSource", "Jump to Source", "F4", Ptr<CImageCel>(), this, &CIDEGitCommitPane::JumpToSource));
	mpCommands->Find("Files.JumpToSource")->SetEnabledCheck(this, &CIDEGitCommitPane::HasLocalFile);
	mpFiles->SetContextMenu(mpMenu);

	OTMallocHeld<CSplitContainer>(mpSplit, pWindow, pTheme, false);
	mpSplit->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpSplit->SetComponents(mpFilesPane, mpTextPane);
	PostInit();
}


void CIDEGitCommitPane::Class(void)
{
	CIDEFeature::Class();
	U_Pointer(mpcRepository);
	U_Unknown(CGitCommitDetails, mcDetails);
	M_Pointer(mpCommands);
	M_Pointer(mpMenu);
	M_Pointer(mpFiles);
	M_Pointer(mpFilesPane);
	M_Pointer(mpText);
	M_Pointer(mpTextPane);
	M_Pointer(mpSplit);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommitPane::Free(void)
{
	if (mpFiles.IsNotNull())
	{
		mpFiles->GetActivationEvent()->Remove(this);
	}
	mcDetails.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The commit szHash of the repository is shown, its first file selected.
// False, with none shown, if there is no such commit.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitCommitPane::ShowCommit(CGitRepository* pcRepository, const char* szHash)
{
	CChars	szText;
	size	i;

	if ((pcRepository == mpcRepository) && mcDetails.mszHash.Equals(szHash))
	{
		return true;
	}
	Clear();
	if (!mcDetails.Read(pcRepository->GetRoot(), szHash))
	{
		return false;
	}
	mpcRepository = pcRepository;
	for (i = 0; i < mcDetails.mcChanges.NumChanges(); i++)
	{
		AddIDEChangeNode(mpcContent, mpFiles, TREE_NO_NODE, mcDetails.mcChanges.GetChange(i), (int64)i + 1);
	}
	szText.Init();
	AppendText(&szText);
	mpText->SetText(szText.Text());
	szText.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The message, then a line for who wrote it, another for who committed it
// if that was someone else or another time, and its branches.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommitPane::AppendText(CChars* pszDest)
{
	pszDest->Append(mcDetails.mszMessage)->Append("\n\n");
	pszDest->Append(mcDetails.mszHash.Text(), IDE_GIT_SHORT_HASH);
	AppendWho(pszDest, "  ", &mcDetails.mszAuthor, &mcDetails.mszAuthorMail, mcDetails.miAuthorTime, mcDetails.miAuthorZone);
	if (!mcDetails.mszCommitter.Equals(mcDetails.mszAuthor) || (mcDetails.miCommitTime != mcDetails.miAuthorTime))
	{
		AppendWho(pszDest, "\ncommitted by ", &mcDetails.mszCommitter, &mcDetails.mszCommitterMail, mcDetails.miCommitTime, mcDetails.miCommitZone);
	}
	if (mcDetails.maszBranches.NumElements() > 0)
	{
		pszDest->Append("\nIn ")->Append((uint32)mcDetails.maszBranches.NumElements());
		pszDest->Append((mcDetails.maszBranches.NumElements() == 1) ? " branch: " : " branches: ");
		mcDetails.maszBranches.Join(pszDest, ", ");
	}
}


void CIDEGitCommitPane::AppendWho(CChars* pszDest, const char* szDid, CChars* pszName, CChars* pszMail, int64 iTime, int32 iZone)
{
	pszDest->Append(szDid)->Append(*pszName)->Append(" <")->Append(*pszMail)->Append("> on ");
	FormatGitDate(iTime, iZone, true, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// No commit is shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommitPane::Clear(void)
{
	mpcRepository = NULL;
	mcDetails.Clear();
	mpFiles->RemoveAllNodes();
	mpText->SetText("");
}


SGitChange* CIDEGitCommitPane::GetSelectedChange(void)
{
	int64	iData;

	if ((mpcRepository == NULL) || (mpFiles->GetSelectedNode() == TREE_NO_NODE))
	{
		return NULL;
	}
	iData = mpFiles->GetNodeData(mpFiles->GetSelectedNode());
	return (iData > 0) ? mcDetails.mcChanges.GetChange((size)iData - 1) : NULL;
}


bool CIDEGitCommitPane::HasFile(void) { return GetSelectedChange() != NULL; }


//////////////////////////////////////////////////////////////////////////
//
// Whether the selected file is on the disk now, at the path it had.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEGitCommitPane::HasLocalFile(void)
{
	CFileUtil	cFileUtil;
	SGitChange*	psChange;
	CChars		szPath;
	bool		bResult;

	psChange = GetSelectedChange();
	if (psChange == NULL)
	{
		return false;
	}
	szPath.Init();
	GetIDEChangePath(mpcRepository, psChange->szPath.Text(), &szPath);
	bResult = cFileUtil.Exists(szPath.Text());
	szPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What the commit did to the selected file, against its first parent.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommitPane::ShowDiff(void)
{
	SGitChange*	psChange;
	CChars		szPath;
	CChars		szPrevious;
	CChars		szParent;
	CChars		szHash;

	psChange = GetSelectedChange();
	if (psChange == NULL)
	{
		return;
	}
	szPath.Init();
	szPrevious.Init();
	GetIDEChangePath(mpcRepository, psChange->szPath.Text(), &szPath);
	if (psChange->eState != GFS_Added)
	{
		GetIDEChangePath(mpcRepository, psChange->szOriginalPath.Empty() ? psChange->szPath.Text() : psChange->szOriginalPath.Text(), &szPrevious);
	}
	szParent.Init();
	mcDetails.GetFirstParent(&szParent);
	if (szParent.Length() > IDE_GIT_SHORT_HASH)
	{
		szParent.SetLength(IDE_GIT_SHORT_HASH);
	}
	szHash.Init();
	szHash.Append(mcDetails.mszHash.Text(), IDE_GIT_SHORT_HASH);
	mpcContent->GetDiffs()->OpenCommitDiff(szPrevious.Text(), szParent.Text(), szPath.Text(), szHash.Text(), psChange->eState == GFS_Deleted);
	szHash.Kill();
	szParent.Kill();
	szPrevious.Kill();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The selected file as it was in the commit, or before it if the commit
// deleted it, against as it is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommitPane::CompareWithLocal(void)
{
	SGitChange*	psChange;
	CChars		szPath;
	CChars		szRevision;

	if (!HasLocalFile())
	{
		return;
	}
	psChange = GetSelectedChange();
	szPath.Init();
	GetIDEChangePath(mpcRepository, psChange->szPath.Text(), &szPath);
	szRevision.Init();
	szRevision.Append(mcDetails.mszHash.Text(), IDE_GIT_SHORT_HASH);
	szRevision.Append((psChange->eState == GFS_Deleted) ? "^" : "");
	mpcContent->GetDiffs()->OpenDiff(szPath.Text(), szRevision.Text(), szPath.Text(), "");
	szRevision.Kill();
	szPath.Kill();
}


void CIDEGitCommitPane::JumpToSource(void)
{
	CChars	szPath;

	if (HasLocalFile())
	{
		szPath.Init();
		GetIDEChangePath(mpcRepository, GetSelectedChange()->szPath.Text(), &szPath);
		mpcContent->GetDocuments()->OpenFile(szPath.Text());
		szPath.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The files, a line each, then the text, for scripted runs.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitCommitPane::Print(CChars* pszDest)
{
	int32	iNode;

	for (iNode = 0; iNode < mpFiles->NumNodes(); iNode++)
	{
		pszDest->Append(GetGitFileStateName(mcDetails.mcChanges.GetChange((size)iNode)->eState))->Append(' ');
		mpFiles->GetNodeText(iNode, pszDest);
		pszDest->Append('\n');
	}
	pszDest->Append(mpText->GetText())->Append('\n');
}


const char* CIDEGitCommitPane::GetHash(void) const { return mcDetails.mszHash.Text(); }
CGitCommitDetails* CIDEGitCommitPane::GetDetails(void) { return &mcDetails; }
Ptr<CComponent> CIDEGitCommitPane::GetComponent(void) const { return mpSplit; }
Ptr<CTreeContainer> CIDEGitCommitPane::GetFiles(void) const { return mpFiles; }
Ptr<CCommandSet> CIDEGitCommitPane::GetCommands(void) const { return mpCommands; }

