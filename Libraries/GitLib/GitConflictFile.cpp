/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela GitLib

Codaphela GitLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela GitLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela GitLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/DiskFile.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/FileUtil.h"
#include "GitConflictFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SGitConflictVersion::Init(EGitConflictSide eSide)
{
	this->eSide = eSide;
	bExists = false;
	szText.Init();
	eSource = GCO_Current;
	szBranch.Init();
	szHash.Init();
	szSubject.Init();
}


void SGitConflictVersion::Kill(void)
{
	szSubject.Kill();
	szHash.Kill();
	szBranch.Kill();
	szText.Kill();
}


void SGitConflictVersion::Clear(void)
{
	bExists = false;
	szText.Clear();
	eSource = GCO_Current;
	szBranch.Clear();
	szHash.Clear();
	szSubject.Clear();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitConflictFile::Init(CGitRepository* pcRepository)
{
	mpcRepository = pcRepository;
	mcConflicts.Init(pcRepository);
	mszFullPath.Init();
	meKind = GCK_Text;
	mszBase.Init();
	msOurs.Init(GCS_Ours);
	msTheirs.Init(GCS_Theirs);
	mbTheirsLeft = false;
}


void CGitConflictFile::Kill(void)
{
	msTheirs.Kill();
	msOurs.Kill();
	mszBase.Kill();
	mszFullPath.Kill();
	mcConflicts.Kill();
}


void CGitConflictFile::Clear(void)
{
	mszFullPath.Clear();
	meKind = GCK_Text;
	mszBase.Clear();
	msOurs.Clear();
	msTheirs.Clear();
	mbTheirsLeft = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads szFullPath's versions from the index.  False, with nothing read,
// if it isn't a file of the repository in conflict or git couldn't give a
// version.  The versions of a link, of a submodule and of a file renamed
// apart aren't read: there is nothing in them to merge.
//
//////////////////////////////////////////////////////////////////////////
bool CGitConflictFile::Read(const char* szFullPath)
{
	CChars	szPath;
	bool	bResult;

	Clear();
	szPath.Init();
	bResult = mpcRepository->GetRelativePath(szFullPath, &szPath) && mcConflicts.Read(szPath.Text()) && IsRead();
	szPath.Kill();
	if (bResult)
	{
		mszFullPath.Set(szFullPath);
		MakeFullGitPath(&mszFullPath);
		mbTheirsLeft = mcConflicts.IsTheirsYours();
		ReadSources();
		bResult = ReadTexts();
	}
	if (!bResult)
	{
		mcConflicts.Kill();
		mcConflicts.Init(mpcRepository);
		Clear();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What the file is, and its versions if they are a file's contents.  A
// version with a zero byte in it isn't text, as git has it.
//
//////////////////////////////////////////////////////////////////////////
bool CGitConflictFile::ReadTexts(void)
{
	SGitConflict*	psConflict;

	psConflict = GetConflict();
	msOurs.bExists = psConflict->eOurs != GSC_Deleted;
	msTheirs.bExists = psConflict->eTheirs != GSC_Deleted;
	if (psConflict->NumVersions() == 1)
	{
		meKind = GCK_RenamedApart;
		return true;
	}
	if (psConflict->bLink || psConflict->bSubmodule)
	{
		meKind = psConflict->bLink ? GCK_Link : GCK_NotText;
		return true;
	}
	if (psConflict->bBase && !mpcRepository->ReadRevisionText(mszFullPath.Text(), ":1", &mszBase))
	{
		return false;
	}
	if (!ReadText(&msOurs) || !ReadText(&msTheirs))
	{
		return false;
	}
	if (HasZeroByte(&mszBase) || HasZeroByte(&msOurs.szText) || HasZeroByte(&msTheirs.szText))
	{
		meKind = GCK_NotText;
	}
	return true;
}


bool CGitConflictFile::HasZeroByte(CChars* pszText)
{
	return memchr(pszText->Text(), '\0', pszText->Length()) != NULL;
}


bool CGitConflictFile::ReadText(SGitConflictVersion* psVersion)
{
	return !psVersion->bExists || mpcRepository->ReadRevisionText(mszFullPath.Text(), (psVersion->eSide == GCS_Ours) ? ":2" : ":3", &psVersion->szText);
}


//////////////////////////////////////////////////////////////////////////
//
// What each side is, by what is under way, from the files git keeps in
// its folder meanwhile.  In a rebase ours is the commits made again so
// far, and theirs the commit being made again.  With nothing under way
// the conflicts are an unstash's: ours is what was checked out, theirs
// what was stashed.
//
//////////////////////////////////////////////////////////////////////////
void CGitConflictFile::ReadSources(void)
{
	CGitSavedStash	cStash;
	CChars			szHash;
	EGitOperation	eOperation;

	szHash.Init();
	eOperation = mpcRepository->GetOperation();
	if (eOperation == GOP_Rebase)
	{
		ReadFolderLine("rebase-merge/onto", "rebase-apply/onto", &szHash);
		SetBranchAt(&msOurs, GCO_RebasedOnto, szHash.Text());
		SetCommit(&msTheirs, GCO_Rebased, "REBASE_HEAD");
		msTheirs.szBranch.Set(mpcRepository->GetOperationBranch());
	}
	else
	{
		SetCurrent(&msOurs);
		if (eOperation == GOP_Merge)
		{
			ReadFolderLine("MERGE_HEAD", NULL, &szHash);
			SetBranchAt(&msTheirs, GCO_Merged, szHash.Text());
		}
		else if (eOperation == GOP_CherryPick)
		{
			SetCommit(&msTheirs, GCO_Picked, "CHERRY_PICK_HEAD");
		}
		else if (eOperation == GOP_Revert)
		{
			SetCommit(&msTheirs, GCO_Reverted, "REVERT_HEAD");
		}
		else
		{
			msTheirs.eSource = GCO_Stashed;
			cStash.Init(mpcRepository);
			if (cStash.Read() && cStash.IsAppliedHere())
			{
				cStash.GetHash(&msTheirs.szHash);
			}
			cStash.Kill();
		}
	}
	szHash.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The side is what is checked out, as the last status read it.
//
//////////////////////////////////////////////////////////////////////////
void CGitConflictFile::SetCurrent(SGitConflictVersion* psVersion)
{
	psVersion->eSource = GCO_Current;
	psVersion->szBranch.Set(mpcRepository->GetStatus()->GetBranch());
	psVersion->szHash.Set(mpcRepository->GetStatus()->GetHead());
}


//////////////////////////////////////////////////////////////////////////
//
// The side is of the commit szRevision names: its hash and its message's
// first line.
//
//////////////////////////////////////////////////////////////////////////
void CGitConflictFile::SetCommit(SGitConflictVersion* psVersion, EGitConflictSource eSource, const char* szRevision)
{
	CChars	szCommit;
	CChars	szOutput;
	size	uiEnd;

	psVersion->eSource = eSource;
	szCommit.Init(szRevision);
	szCommit.Append("^{commit}");
	szOutput.Init();
	if (AskGit(mpcRepository->GetRoot(), "log -1 --format=%H%n%s", szCommit.Text(), &szOutput))
	{
		szOutput.StripWhitespace(true);
		uiEnd = strcspn(szOutput.Text(), "\n");
		psVersion->szHash.Set("");
		psVersion->szHash.Append(szOutput.Text(), uiEnd);
		psVersion->szSubject.Set((uiEnd < szOutput.Length()) ? szOutput.Text(uiEnd + 1) : "");
	}
	szOutput.Kill();
	szCommit.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The side is at the commit szHash, and a branch that is at it too names
// it: a local one before a remote's, but not the one checked out, which
// isn't what is brought in.
//
//////////////////////////////////////////////////////////////////////////
void CGitConflictFile::SetBranchAt(SGitConflictVersion* psVersion, EGitConflictSource eSource, const char* szHash)
{
	CArrayChars	aszArguments;
	CArrayChars	aszBranches;
	CChars		szOutput;
	CChars*		pszBranch;
	size		i;

	psVersion->eSource = eSource;
	psVersion->szHash.Set(szHash);
	if (szHash[0] == '\0')
	{
		return;
	}
	aszArguments.Init();
	aszArguments.Add("for-each-ref");
	aszArguments.Add("--points-at");
	aszArguments.Add(szHash);
	aszArguments.Add("--format=%(refname:short)");
	aszArguments.Add("refs/heads");
	aszArguments.Add("refs/remotes");
	szOutput.Init();
	aszBranches.Init();
	if (RunGit(mpcRepository->GetRoot(), &aszArguments, &szOutput, NULL))
	{
		szOutput.StripWhitespace(true);
		aszBranches.Split(szOutput.Text(), '\n');
	}
	for (i = 0; (i < aszBranches.NumElements()) && psVersion->szBranch.Empty(); i++)
	{
		//A remote's HEAD is another name for one of its branches.
		pszBranch = aszBranches.Get(i);
		if (!pszBranch->Empty() && !pszBranch->Equals(mpcRepository->GetStatus()->GetBranch()) && !pszBranch->EndsWith("/HEAD"))
		{
			psVersion->szBranch.Set(pszBranch->Text());
		}
	}
	aszBranches.Kill();
	szOutput.Kill();
	aszArguments.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first line of the file szName1 in git's folder, or of szName2 (NULL
// for none) if that isn't there; nothing if neither is.
//
//////////////////////////////////////////////////////////////////////////
void CGitConflictFile::ReadFolderLine(const char* szName1, const char* szName2, CChars* pszDest)
{
	CChars	szFolder;

	szFolder.Init();
	if (FindGitFolder(mpcRepository->GetRoot(), &szFolder) && !ReadGitFolderLine(szFolder.Text(), szName1, pszDest) && szName2)
	{
		ReadGitFolderLine(szFolder.Text(), szName2, pszDest);
	}
	szFolder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// uiLength bytes of szText written as the file, in its folder made again
// if what left the conflict took it away.  It is still in conflict until
// it is marked resolved (a CGitResolveTask for GCS_File).
//
//////////////////////////////////////////////////////////////////////////
bool CGitConflictFile::WriteResult(const char* szText, size uiLength)
{
	CFileBasic	cFile;
	CFileUtil	cFileUtil;
	bool		bResult;

	if (!IsRead())
	{
		return false;
	}
	cFileUtil.TouchDir(mszFullPath.Text(), true);
	cFile.Init(DiskFile(mszFullPath.Text()));
	bResult = cFile.Open(EFM_Write_Replace);
	if (bResult)
	{
		bResult = (uiLength == 0) || cFile.WriteData(szText, uiLength);
		cFile.Close();
	}
	cFile.Kill();
	return bResult;
}


bool CGitConflictFile::IsRead(void) { return mcConflicts.NumConflicts() == 1; }
const char* CGitConflictFile::GetFullPath(void) const { return mszFullPath.Text(); }
SGitConflict* CGitConflictFile::GetConflict(void) { return mcConflicts.GetConflict(0); }
EGitConflictKind CGitConflictFile::GetKind(void) const { return meKind; }
bool CGitConflictFile::HasBase(void) { return IsRead() && GetConflict()->bBase; }
CChars* CGitConflictFile::GetBase(void) { return &mszBase; }
SGitConflictVersion* CGitConflictFile::GetLeft(void) { return mbTheirsLeft ? &msTheirs : &msOurs; }
SGitConflictVersion* CGitConflictFile::GetRight(void) { return mbTheirsLeft ? &msOurs : &msTheirs; }

