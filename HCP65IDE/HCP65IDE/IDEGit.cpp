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
#include "SupportLib/ColourARGB32.h"
#include "GitLib/GitBlame.h"
#include "IDEContent.h"
#include "IDEGit.h"


//IntelliJ IDEA's (dark theme) colours for files by what has happened to them since the last commit.  An unmodified
//file is in the theme's text colour (GetGitStateFont gives none for it).
#define IDE_GIT_MODIFIED	Set32BitColour((uint8)0x68, (uint8)0x97, (uint8)0xBB)
#define IDE_GIT_ADDED		Set32BitColour((uint8)0x62, (uint8)0x97, (uint8)0x55)
#define IDE_GIT_DELETED		Set32BitColour((uint8)0x6C, (uint8)0x6C, (uint8)0x6C)
#define IDE_GIT_UNTRACKED	Set32BitColour((uint8)0xD1, (uint8)0x67, (uint8)0x5A)
#define IDE_GIT_IGNORED		Set32BitColour((uint8)0x84, (uint8)0x85, (uint8)0x04)
#define IDE_GIT_CONFLICTED	Set32BitColour((uint8)0xD5, (uint8)0x75, (uint8)0x6C)


#define IDE_GIT_SUBJECT_WIDTH	400		//A list of commits' columns, but the subjects take what is left.
#define IDE_GIT_AUTHOR_WIDTH	150
#define IDE_GIT_DATE_WIDTH		130

//The names at a commit: the branch checked out, the other branches, the remotes' and the tags.
#define IDE_GIT_REF_CURRENT			Set32BitColour((uint8)0xF2, (uint8)0xC5, (uint8)0x5C)
#define IDE_GIT_REF_BRANCH			Set32BitColour((uint8)0x6A, (uint8)0xAB, (uint8)0x73)
#define IDE_GIT_REF_REMOTE			Set32BitColour((uint8)0xB3, (uint8)0x89, (uint8)0xC5)
#define IDE_GIT_REF_TAG				Set32BitColour((uint8)0x8A, (uint8)0x8E, (uint8)0x95)


//////////////////////////////////////////////////////////////////////////
//
// The colour a file's name is shown in, by its state.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetGitStateColour(EGitFileState eState)
{
	switch (eState)
	{
	case GFS_Modified:
	case GFS_Renamed:
		return IDE_GIT_MODIFIED;
	case GFS_Added:
		return IDE_GIT_ADDED;
	case GFS_Deleted:
		return IDE_GIT_DELETED;
	case GFS_Untracked:
		return IDE_GIT_UNTRACKED;
	case GFS_Ignored:
		return IDE_GIT_IGNORED;
	case GFS_Conflicted:
		return IDE_GIT_CONFLICTED;
	default:
		return 0;  //Unmodified files aren't coloured: they are in the text's colour.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The font a file's name is shown in, by its state: NULL (the theme's) if
// it is unmodified.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CFont> GetGitStateFont(Ptr<CFontColours> pColours, EGitFileState eState)
{
	if (eState == GFS_Unmodified)
	{
		return NULL;
	}
	return pColours->GetFont(GetGitStateColour(eState));
}


//////////////////////////////////////////////////////////////////////////
//
// A changed file's row under iParent, wherever changes are listed: its
// name in its state's colour, then its folder, and where a renamed one
// was, dim.
//
//////////////////////////////////////////////////////////////////////////
int32 AddIDEChangeNode(CIDEContent* pcContent, Ptr<CTreeContainer> pTree, int32 iParent, SGitChange* psChange, int64 iData)
{
	Ptr<CFont>	pFont;
	CChars		szText;
	const char*	szName;
	size		uiFolder;
	int32		iNode;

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
	iNode = pTree->AddNode(iParent, szText.Text(), pcContent->GetFileTypeIcon((size)FindSourceFileKind(szName)), iData);
	pFont = GetGitStateFont(pcContent->GetFontColours(), psChange->eState);
	if (pFont.IsNotNull())
	{
		pTree->SetNodeFont(iNode, pFont);
	}
	if (szText.Length() > strlen(szName))
	{
		pTree->AddNodeRange(iNode, strlen(szName), szText.Length() - strlen(szName), pcContent->GetDimFont());
	}
	szText.Kill();
	return iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces pszDest with the full path of the repository's file szPath,
// with the system's separators as an editor's file has: git's are '/'s.
//
//////////////////////////////////////////////////////////////////////////
void GetIDEChangePath(CGitRepository* pcRepository, const char* szPath, CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Set(pcRepository->GetRoot());
	pszDest->Append('/')->Append(szPath);
	cFileUtil.FixSeparators(pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// A list of commits, the log's or a file's history: Subject, Author and
// Date.
//
//////////////////////////////////////////////////////////////////////////
void SetUpIDECommitTable(Ptr<CTreeTable> pTable)
{
	pTable->SetAlignment(CSH_Stretch, CSV_Stretch);
	pTable->AddColumn("Subject", IDE_GIT_SUBJECT_WIDTH);
	pTable->AddColumn("Author", IDE_GIT_AUTHOR_WIDTH);
	pTable->AddColumn("Date", IDE_GIT_DATE_WIDTH);
	pTable->SetNamesStretch(true);
}


//////////////////////////////////////////////////////////////////////////
//
// A list of commits beside the selected one's details, iShare of the width the
// list's.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSplitContainer> CreateIDECommitSplit(CIDEContent* pcContent, Ptr<CTreeTable> pTable, Ptr<CComponent> pDetails, int32 iShare)
{
	Ptr<CSplitContainer>	pSplit;

	pSplit = OTMalloc<CSplitContainer>(pcContent->GetWindow(), pcContent->GetTheme(), true);
	pSplit->SetAlignment(CSH_Stretch, CSV_Stretch);
	pSplit->SetComponents(pTable, pDetails);
	pSplit->SetShare(iShare);
	return pSplit;
}


//////////////////////////////////////////////////////////////////////////
//
// "[main] [origin/main] Subject", each name in its kind's colour, the
// author and the date.
//
//////////////////////////////////////////////////////////////////////////
void AddIDECommitRow(CIDEContent* pcContent, Ptr<CTreeTable> pTable, SGitLogCommit* psCommit, int64 iData)
{
	Ptr<CTreeContainer>	pTree;
	SGitRef*			psRef;
	CArrayGitRefs		asRefs;
	CArraySize			auiEnds;
	CChars				szText;
	ARGB32				sColour;
	size				uiStart;
	size				i;
	int32				iNode;

	pTree = pTable->GetTree();
	asRefs.Init();
	ReadGitRefs(psCommit->szRefs.Text(), &asRefs);
	auiEnds.Init();
	szText.Init();
	for (i = 0; i < asRefs.NumElements(); i++)
	{
		szText.Append('[')->Append(asRefs.Get(i)->szName)->Append(']');
		auiEnds.Add(szText.Length());
		szText.Append(' ');
	}
	szText.Append(psCommit->szSubject);
	iNode = pTree->AddNode(TREE_NO_NODE, szText.Text(), NULL, iData);
	uiStart = 0;
	for (i = 0; i < asRefs.NumElements(); i++)
	{
		psRef = asRefs.Get(i);
		sColour = psRef->bCurrent ? IDE_GIT_REF_CURRENT : ((psRef->eKind == GRK_Remote) ? IDE_GIT_REF_REMOTE : ((psRef->eKind == GRK_Tag) ? IDE_GIT_REF_TAG : IDE_GIT_REF_BRANCH));
		pTree->AddNodeRange(iNode, uiStart, auiEnds.GetValue(i) - uiStart, pcContent->GetFontColours()->GetFont(sColour));
		uiStart = auiEnds.GetValue(i) + 1;
	}
	szText.Kill();
	auiEnds.Kill();
	KillRecords(&asRefs);

	pTable->SetCellText(iNode, 1, psCommit->szAuthor.Text());
	szText.Init();
	FormatGitDate(psCommit->iTime, psCommit->iZone, true, &szText);
	pTable->SetCellText(iNode, 2, szText.Text());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The diff of what a commit did to a file against the first of its
// parents, "" for none, where the file was szPreviousPath, "" for no
// file.  Each hash is shown by its first digits.
//
//////////////////////////////////////////////////////////////////////////
void OpenIDECommitDiff(CIDEContent* pcContent, CGitRepository* pcRepository, const char* szHash, const char* szParents, const char* szPreviousPath, const char* szPath, bool bDeleted)
{
	CChars	szFile;
	CChars	szPreviousFile;
	CChars	szShortHash;
	CChars	szParent;

	szFile.Init();
	GetIDEChangePath(pcRepository, szPath, &szFile);
	szPreviousFile.Init();
	if (szPreviousPath[0] != '\0')
	{
		GetIDEChangePath(pcRepository, szPreviousPath, &szPreviousFile);
	}
	szShortHash.Init();
	szShortHash.Append(szHash, IDE_GIT_SHORT_HASH);
	szParent.Init();
	if (szParents[0] != '\0')
	{
		szParent.Append(szParents, IDE_GIT_SHORT_HASH);
	}
	pcContent->GetDiffs()->OpenCommitDiff(szPreviousFile.Text(), szParent.Text(), szFile.Text(), szShortHash.Text(), bDeleted);
	szParent.Kill();
	szShortHash.Kill();
	szPreviousFile.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The rows, "> " before the selected one, for scripted runs.
//
//////////////////////////////////////////////////////////////////////////
void PrintIDECommitRows(Ptr<CTreeTable> pTable, CChars* pszDest)
{
	Ptr<CTreeContainer>	pTree;
	int32				iNode;

	pTree = pTable->GetTree();
	for (iNode = 0; iNode < pTree->NumNodes(); iNode++)
	{
		pszDest->Append((iNode == pTree->GetSelectedNode()) ? "> " : "  ");
		pTree->GetNodeText(iNode, pszDest);
		pszDest->Append(" | ")->Append(pTable->GetCellText(iNode, 1))->Append(" | ")->Append(pTable->GetCellText(iNode, 2))->Append('\n');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "Fetched A, B and C." after what the status line says so far: nothing
// if there are no names.
//
//////////////////////////////////////////////////////////////////////////
void AppendIDEGitNames(CChars* pszDest, const char* szSays, CArrayChars* paszNames)
{
	if (paszNames->NumElements() > 0)
	{
		pszDest->Append(pszDest->Empty() ? "" : "  ")->Append(szSays);
		paszNames->Join(pszDest, ", ", " and ");
		pszDest->Append('.');
	}
}

