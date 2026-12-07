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
#include "GitLib/GitRepository.h"
#include "IDEContent.h"
#include "IDEPaths.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEPaths::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcShownFrom.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEPaths::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CMapStringString, mcShownFrom);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEPaths::Free(void)
{
	mcShownFrom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Appends szPath, a file's or a folder's, as the IDE shows it: from the
// folder above its git repository, else from the open solution's folder
// it is in, else as it is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEPaths::AppendShown(CChars* pszDest, const char* szPath)
{
	CChars	szFullPath;

	if ((szPath == NULL) || (szPath[0] == '\0'))
	{
		return;
	}
	szFullPath.Init(szPath);
	MakeFullGitPath(&szFullPath);
	if (!AppendFromRepository(pszDest, szFullPath.Text()) && !AppendFromSolution(pszDest, szFullPath.Text()))
	{
		pszDest->Append(szPath);
	}
	szFullPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions are going: a repository made or removed since is found
// for the next ones.
//
//////////////////////////////////////////////////////////////////////////
void CIDEPaths::Forget(void)
{
	mcShownFrom.Kill();
	mcShownFrom.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// Appends szFullPath (made full, '/' between folders) from the folder
// above its git repository, if it is in one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEPaths::AppendFromRepository(CChars* pszDest, const char* szFullPath)
{
	char*	szFrom;
	CChars	szRoot;
	CChars	szAbove;
	size	uiSlash;
	size	uiLength;

	szFrom = mcShownFrom.Get(szFullPath);
	if (szFrom == NULL)
	{
		szRoot.Init();
		szAbove.Init();
		if (FindGitRoot(szFullPath, &szRoot))
		{
			MakeFullGitPath(&szRoot);
			uiSlash = szRoot.FindFromEnd('/');
			if (uiSlash != ARRAY_ELEMENT_NOT_FOUND)
			{
				szAbove.Append(szRoot.Text(), uiSlash + 1);
			}
		}
		mcShownFrom.Put(szFullPath, szAbove.Text());
		szAbove.Kill();
		szRoot.Kill();
		szFrom = mcShownFrom.Get(szFullPath);
	}

	uiLength = strlen(szFrom);
	if ((uiLength == 0) || (strlen(szFullPath) <= uiLength) || !IsGitPathIn(szFullPath, szFrom))
	{
		return false;
	}
	AppendShownRest(pszDest, &szFullPath[uiLength]);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Appends szFullPath (made full, '/' between folders) from the folder of
// the open solution it is in, if it is in one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEPaths::AppendFromSolution(CChars* pszDest, const char* szFullPath)
{
	CBuildWorkspace*	pcWorkspace;
	CChars				szFolder;
	size				i;
	bool				bIn;

	pcWorkspace = mpcContent->GetWorkspace();
	for (i = 0; i < pcWorkspace->NumSolutions(); i++)
	{
		szFolder.Init(pcWorkspace->GetSolution(i)->mcSolution.GetDirectory());
		MakeFullGitPath(&szFolder);
		if (!szFolder.EndsWith('/'))
		{
			szFolder.Append('/');
		}
		bIn = (strlen(szFullPath) > szFolder.Length()) && IsGitPathIn(szFullPath, szFolder.Text());
		if (bIn)
		{
			AppendShownRest(pszDest, &szFullPath[szFolder.Length()]);
		}
		szFolder.Kill();
		if (bIn)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Appends szRest, a path from a folder with '/' between folders, with the
// platform's separators.
//
//////////////////////////////////////////////////////////////////////////
void CIDEPaths::AppendShownRest(CChars* pszDest, const char* szRest)
{
	CFileUtil	cFileUtil;
	CChars		szShown;

	szShown.Init(szRest);
	cFileUtil.FixSeparators(&szShown);
	pszDest->Append(szShown);
	szShown.Kill();
}
