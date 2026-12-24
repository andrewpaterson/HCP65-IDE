/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InspectionLib

Codaphela InspectionLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InspectionLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InspectionLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "IndexLib/WorkspaceIncludes.h"
#include "InspectionProfile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SInspectionProfileFile::Init(const char* szFileName)
{
	szFile.Init(szFileName);
	asLines.Init();
	aiWrong.Init();
}
void SInspectionProfileFile::Kill(void)
{
	size	i;

	for (i = 0; i < asLines.NumElements(); i++)
	{
		asLines.Get(i)->szCheck.Kill();
	}
	aiWrong.Kill();
	asLines.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The next word of a line at *pszAt, and *pszAt moved after it: its length,
// 0 at the line's end or its comment.
//
//////////////////////////////////////////////////////////////////////////
static size ReadProfileWord(const char** pszAt, const char** pszWord)
{
	const char*	sz;

	sz = *pszAt;
	while ((*sz == ' ') || (*sz == '\t') || (*sz == '\r'))
	{
		sz++;
	}
	*pszWord = sz;
	while ((*sz != '\0') && (*sz != ' ') && (*sz != '\t') && (*sz != '\r') && (*sz != '\n') && (*sz != '#'))
	{
		sz++;
	}
	*pszAt = sz;
	return (size)(sz - *pszWord);
}


//////////////////////////////////////////////////////////////////////////
//
// The word a file's line has for a state.
//
//////////////////////////////////////////////////////////////////////////
const char* CInspectionProfile::GetStateName(EInspectionState eState)
{
	switch (eState)
	{
	case IPS_Off:
		return "off";
	case IPS_On:
		return "on";
	case IPS_Warning:
		return "warning";
	case IPS_Review:
		return "review";
	}
	return "";
}


//////////////////////////////////////////////////////////////////////////
//
// The tier of a check's findings where the profile says eState of it.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CInspectionProfile::GetTier(EInspectionState eState, EInspectionTier eOwn)
{
	switch (eState)
	{
	case IPS_Warning:
		return IT_Warning;
	case IPS_Review:
		return IT_Review;
	default:
		return eOwn;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the line at szAt names a check and says a state of it, and
// which.  *pbBlank is set if it says nothing (a comment, an empty line),
// and *pszState is where the state's word is.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadProfileLine(const char* szAt, CChars* pszCheck, const char** pszState, EInspectionState* peState, bool* pbBlank)
{
	const char*	szCheck;
	const char*	szMore;
	const char*	szName;
	size		uiCheck;
	size		uiState;
	int32		iState;

	uiCheck = ReadProfileWord(&szAt, &szCheck);
	*pbBlank = uiCheck == 0;
	uiState = ReadProfileWord(&szAt, pszState);
	if ((uiCheck == 0) || (ReadProfileWord(&szAt, &szMore) != 0))
	{
		return false;
	}
	for (iState = IPS_Off; iState <= IPS_Review; iState++)
	{
		szName = CInspectionProfile::GetStateName((EInspectionState)iState);
		if ((strlen(szName) == uiState) && (strncmp(*pszState, szName, uiState) == 0))
		{
			*peState = (EInspectionState)iState;
			pszCheck->Append(szCheck, uiCheck);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The start of the line after szAt's, NULL if it is the last.
//
//////////////////////////////////////////////////////////////////////////
static const char* FindNextLine(const char* szAt)
{
	szAt = strchr(szAt, '\n');
	return szAt ? szAt + 1 : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SInspectionProfileFile::Read(const char* szText)
{
	SInspectionProfileLine*	psLine;
	CChars					szCheck;
	const char*				szAt;
	const char*				szState;
	int32					iLine;
	EInspectionState		eState;
	bool					bBlank;

	iLine = 0;
	for (szAt = szText; szAt; szAt = FindNextLine(szAt))
	{
		szCheck.Init();
		if (ReadProfileLine(szAt, &szCheck, &szState, &eState, &bBlank))
		{
			psLine = asLines.Add();
			psLine->szCheck.Init(szCheck);
			psLine->iLine = iLine;
			psLine->eState = eState;
		}
		else if (!bBlank)
		{
			aiWrong.Add(iLine);
		}
		szCheck.Kill();
		iLine++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The line that decides a check, the last that names it; NULL for none.
//
//////////////////////////////////////////////////////////////////////////
SInspectionProfileLine* SInspectionProfileFile::Find(const char* szCheck)
{
	size	i;

	for (i = asLines.NumElements(); i > 0; i--)
	{
		if (asLines.Get(i - 1)->szCheck.Equals(szCheck))
		{
			return asLines.Get(i - 1);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInspectionProfile::Init(const char* szRoot, CWorkspaceFileTexts* pcTexts)
{
	mszRoot.Init(szRoot);
	mpcTexts = pcTexts;
	masFiles.Init();
	mcFolders.Init();
}
void CInspectionProfile::Kill(void)
{
	size	i;

	for (i = 0; i < masFiles.NumElements(); i++)
	{
		masFiles.Get(i)->Kill();
	}
	mcFolders.Kill();
	masFiles.Kill();
	mszRoot.Kill();
}
size CInspectionProfile::NumFiles(void) { return masFiles.NumElements(); }
SInspectionProfileFile* CInspectionProfile::GetFile(size uiIndex) { return masFiles.Get(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// The length of the folder over the first uiFolder characters of a file's
// name, its separator with it; 0 when that is above the root.
//
//////////////////////////////////////////////////////////////////////////
size CInspectionProfile::GetParentFolder(const char* szFileName, size uiFolder)
{
	if (uiFolder > 0)
	{
		uiFolder--;
	}
	while ((uiFolder > 0) && !IsPathSeparator(szFileName[uiFolder - 1]))
	{
		uiFolder--;
	}
	return (uiFolder >= mszRoot.Length()) ? uiFolder : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The .inspections file in the folder that is the first uiFolder characters
// of a file's name, read if it hasn't been; MAX_SIZE if it has none.  '/'
// and '\' are the same separator, so that a folder is one folder however
// its files are named (CAnalysis::IsAnalysed).
//
//////////////////////////////////////////////////////////////////////////
size CInspectionProfile::FindFolderFile(const char* szFileName, size uiFolder)
{
	SInspectionProfileFile*	psFile;
	CFileUtil				cFileUtil;
	CTextFile				cFile;
	CChars					szProfile;
	const char*				szText;
	size*					puiFile;
	size					uiLength;
	bool					bAdded;
	bool					bRead;

	szProfile.Init();
	szProfile.Append(szFileName, uiFolder);
	cFileUtil.FixSeparators(&szProfile);
	puiFile = mcFolders.FindOrAdd(szProfile.Text(), uiFolder, &bAdded);
	if (!bAdded)
	{
		szProfile.Kill();
		return *puiFile;
	}
	szProfile.Append(INSPECTION_PROFILE_FILE);
	cFile.Init();
	if (mpcTexts)
	{
		bRead = mpcTexts->GetFileText(szProfile.Text(), &cFile, &szText, &uiLength);
	}
	else
	{
		bRead = cFile.Read(szProfile.Text());
		szText = cFile.Text();
	}
	*puiFile = MAX_SIZE;
	if (bRead)
	{
		*puiFile = masFiles.NumElements();
		psFile = masFiles.Add();
		psFile->Init(szProfile.Text());
		psFile->Read(szText);
	}
	cFile.Kill();
	szProfile.Kill();
	return *puiFile;
}


//////////////////////////////////////////////////////////////////////////
//
// The .inspections files over a file read, for IsOnAnywhere.
//
//////////////////////////////////////////////////////////////////////////
void CInspectionProfile::AddFolders(const char* szFileName)
{
	size	uiFolder;

	for (uiFolder = GetParentFolder(szFileName, strlen(szFileName) + 1); uiFolder > 0; uiFolder = GetParentFolder(szFileName, uiFolder))
	{
		FindFolderFile(szFileName, uiFolder);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a check is for a file: the nearest .inspections file over it that
// names the check says.
//
//////////////////////////////////////////////////////////////////////////
EInspectionState CInspectionProfile::GetState(const char* szCheck, const char* szFileName)
{
	SInspectionProfileLine*	psLine;
	size					uiFolder;
	size					uiFile;

	for (uiFolder = GetParentFolder(szFileName, strlen(szFileName) + 1); uiFolder > 0; uiFolder = GetParentFolder(szFileName, uiFolder))
	{
		uiFile = FindFolderFile(szFileName, uiFolder);
		psLine = (uiFile != MAX_SIZE) ? masFiles.Get(uiFile)->Find(szCheck) : NULL;
		if (psLine)
		{
			return psLine->eState;
		}
	}
	return IPS_On;
}
bool CInspectionProfile::IsOn(const char* szCheck, const char* szFileName) { return GetState(szCheck, szFileName) != IPS_Off; }


//////////////////////////////////////////////////////////////////////////
//
// Whether a check is on for any file of the folders added (AddFolders):
// not if the root's file turns it off and no other turns it on.  A check
// it says is on may still be off for every file there is.
//
//////////////////////////////////////////////////////////////////////////
bool CInspectionProfile::IsOnAnywhere(const char* szCheck)
{
	SInspectionProfileFile*	psFile;
	SInspectionProfileLine*	psLine;
	size					i;
	bool					bOffAtRoot;

	bOffAtRoot = false;
	for (i = 0; i < masFiles.NumElements(); i++)
	{
		psFile = masFiles.Get(i);
		psLine = psFile->Find(szCheck);
		if (psLine && (psLine->eState != IPS_Off))
		{
			return true;
		}
		bOffAtRoot |= psLine && (psFile->szFile.Length() == mszRoot.Length() + sizeof(INSPECTION_PROFILE_FILE) - 1);
	}
	return !bOffAtRoot;
}


//////////////////////////////////////////////////////////////////////////
//
// A .inspections file's text with a check's state set, its comments and
// other lines kept: the line that decides it changed, or taken out if it
// is to be on, which is what a check no line names is; one added at the end
// for another state if there is none.  False if it said so already.
//
//////////////////////////////////////////////////////////////////////////
bool CInspectionProfile::SetLine(const char* szText, const char* szCheck, EInspectionState eState, CChars* pszDest)
{
	CChars				szLineCheck;
	const char*			szAt;
	const char*			szNext;
	const char*			szState;
	const char*			szAfter;
	size				uiLength;
	EInspectionState	eLine;
	bool				bBlank;
	bool				bNamed;
	bool				bChanged;

	bNamed = false;
	bChanged = false;
	for (szAt = szText; szAt && (*szAt != '\0'); szAt = szNext)
	{
		szNext = FindNextLine(szAt);
		uiLength = szNext ? (size)(szNext - szAt) : strlen(szAt);
		szLineCheck.Init();
		if (ReadProfileLine(szAt, &szLineCheck, &szState, &eLine, &bBlank) && szLineCheck.Equals(szCheck) && (eLine != eState))
		{
			bChanged = true;
			if (eState != IPS_On)
			{
				//Its word changed, and what follows it (a comment) kept.
				bNamed = true;
				szAfter = szState + strlen(GetStateName(eLine));
				pszDest->Append(szAt, (size)(szState - szAt))->Append(GetStateName(eState))->Append(szAfter, uiLength - (size)(szAfter - szAt));
			}
		}
		else
		{
			bNamed |= szLineCheck.Equals(szCheck);
			pszDest->Append(szAt, uiLength);
		}
		szLineCheck.Kill();
	}
	if ((eState != IPS_On) && !bNamed)
	{
		if (!pszDest->Empty() && !pszDest->EndsWith('\n'))
		{
			pszDest->Append('\n');
		}
		pszDest->Append(szCheck)->Append(' ')->Append(GetStateName(eState))->Append('\n');
		bChanged = true;
	}
	return bChanged;
}
