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
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "GitChanges.h"


//////////////////////////////////////////////////////////////////////////
//
// szOriginalPath is NULL for a file that wasn't renamed.
//
//////////////////////////////////////////////////////////////////////////
void SGitChange::Init(EGitFileState eFileState, const char* szFilePath, const char* szFileOriginalPath)
{
	eState = eFileState;
	szPath.Init(szFilePath);
	szOriginalPath.Init(szFileOriginalPath ? szFileOriginalPath : "");
}


void SGitChange::Kill(void)
{
	szOriginalPath.Kill();
	szPath.Kill();
}


bool SGitChange::IsUnversioned(void) const { return eState == GFS_Untracked; }


//////////////////////////////////////////////////////////////////////////
//
// The unversioned after the others, each part by the files' names, then
// by their paths.
//
//////////////////////////////////////////////////////////////////////////
static int CompareGitChanges(const void* pvLeft, const void* pvRight)
{
	SGitChange*	psLeft;
	SGitChange*	psRight;
	int			iCompare;

	psLeft = (SGitChange*)pvLeft;
	psRight = (SGitChange*)pvRight;
	if (psLeft->IsUnversioned() != psRight->IsUnversioned())
	{
		return psLeft->IsUnversioned() ? 1 : -1;
	}
	iCompare = StringInsensitiveCompare(FindPathFileName(psLeft->szPath.Text()), FindPathFileName(psRight->szPath.Text()));
	return (iCompare != 0) ? iCompare : StringCompare(psLeft->szPath.Text(), psRight->szPath.Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitChanges::Init(void)
{
	masChanges.Init();
	muiVersioned = 0;
}


void CGitChanges::Kill(void) { KillRecords(&masChanges); }


//////////////////////////////////////////////////////////////////////////
//
// Replaces the changes with those of a status.
//
//////////////////////////////////////////////////////////////////////////
void CGitChanges::Read(CGitStatus* pcStatus)
{
	SGitFileStatus*	psFile;
	size			i;

	ClearRecords(&masChanges);
	muiVersioned = 0;
	for (i = 0; i < pcStatus->NumFiles(); i++)
	{
		psFile = pcStatus->GetFile(i);
		if (psFile->eState != GFS_Ignored)
		{
			masChanges.Add()->Init(psFile->eState, pcStatus->GetPath(psFile), pcStatus->GetOriginalPath(psFile));
			if (psFile->eState != GFS_Untracked)
			{
				muiVersioned++;
			}
		}
	}
	masChanges.TimSort(&CompareGitChanges);
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces the changes with those in uiLength bytes of git's
// --name-status -z output: each a letter, then its path, or a renamed or
// copied file's two, each ended by a '\0'.
//
//////////////////////////////////////////////////////////////////////////
void CGitChanges::ReadNameStatus(const char* szOutput, size uiLength)
{
	const char*		szEnd;
	const char*		szPath;
	const char*		szOriginal;
	EGitFileState	eState;
	char			cKind;

	ClearRecords(&masChanges);
	szEnd = szOutput + uiLength;
	while (szOutput < szEnd)
	{
		cKind = szOutput[0];
		szPath = szOutput + strlen(szOutput) + 1;
		if (szPath >= szEnd)
		{
			break;
		}
		szOriginal = NULL;
		if ((cKind == 'R') || (cKind == 'C'))
		{
			szOriginal = szPath;
			szPath += strlen(szPath) + 1;
			if (szPath >= szEnd)
			{
				break;
			}
		}
		eState = (cKind == 'D') ? GFS_Deleted : GetGitChangedState('1', cKind, '.');
		masChanges.Add()->Init(eState, szPath, (cKind == 'R') ? szOriginal : NULL);
		szOutput = szPath + strlen(szPath) + 1;
	}
	muiVersioned = masChanges.NumElements();
	masChanges.TimSort(&CompareGitChanges);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGitChanges::Equals(CGitChanges* pcOther)
{
	SGitChange*	psLeft;
	SGitChange*	psRight;
	size		i;

	if (masChanges.NumElements() != pcOther->masChanges.NumElements())
	{
		return false;
	}
	for (i = 0; i < masChanges.NumElements(); i++)
	{
		psLeft = masChanges.Get(i);
		psRight = pcOther->masChanges.Get(i);
		if ((psLeft->eState != psRight->eState) || !psLeft->szPath.Equals(psRight->szPath) || !psLeft->szOriginalPath.Equals(psRight->szOriginalPath))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces the changes with pcOther's.
//
//////////////////////////////////////////////////////////////////////////
void CGitChanges::Copy(CGitChanges* pcOther)
{
	SGitChange*	psChange;
	size		i;

	ClearRecords(&masChanges);
	for (i = 0; i < pcOther->masChanges.NumElements(); i++)
	{
		psChange = pcOther->masChanges.Get(i);
		masChanges.Add()->Init(psChange->eState, psChange->szPath.Text(), psChange->szOriginalPath.Text());
	}
	muiVersioned = pcOther->muiVersioned;
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the file now at szPath, MAX_SIZE if it isn't a change.
//
//////////////////////////////////////////////////////////////////////////
size CGitChanges::FindChange(const char* szPath)
{
	size	i;

	for (i = 0; i < masChanges.NumElements(); i++)
	{
		if (masChanges.Get(i)->szPath.Equals(szPath))
		{
			return i;
		}
	}
	return MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file is in conflict: nothing can be committed until it is
// resolved.
//
//////////////////////////////////////////////////////////////////////////
bool CGitChanges::HasConflicts(void)
{
	size	i;

	for (i = 0; i < masChanges.NumElements(); i++)
	{
		if (masChanges.Get(i)->eState == GFS_Conflicted)
		{
			return true;
		}
	}
	return false;
}


size CGitChanges::NumChanges(void) const { return masChanges.NumElements(); }
size CGitChanges::NumVersioned(void) const { return muiVersioned; }
SGitChange* CGitChanges::GetChange(size uiIndex) { return masChanges.SafeGet(uiIndex); }

