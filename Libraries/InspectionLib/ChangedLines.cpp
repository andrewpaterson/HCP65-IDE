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
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "ChangedLines.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChangedLines::Init(void)
{
	masFiles.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChangedLines::Kill(void)
{
	size			i;
	SChangedFile*	psFile;

	for (i = 0; i < masFiles.NumElements(); i++)
	{
		psFile = masFiles.Get(i);
		psFile->asRanges.Kill();
		psFile->szFile.Kill();
	}
	masFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The changes of "git diff -U0" run in szRepository (its paths are
// relative to it): each file's "+++ b/<path>" and its "@@ -a,b +c,d @@"
// hunks.  A deleted file (+++ /dev/null) has no lines.
//
//////////////////////////////////////////////////////////////////////////
void CChangedLines::AddDiff(const char* szRepository, const char* szDiff)
{
	const char*		szLine;
	const char*		szEnd;
	const char*		szPath;
	SChangedFile*	psFile;

	psFile = NULL;
	szLine = szDiff;
	while (*szLine != '\0')
	{
		szEnd = FindChar(szLine, '\n');
		if (szEnd == NULL)
		{
			szEnd = szLine + StrLen(szLine);
		}
		if (strncmp(szLine, "+++ ", 4) == 0)
		{
			psFile = NULL;
			szPath = szLine + 4;
			if (*szPath == '"')
			{
				szPath++;
			}
			if (strncmp(szPath, "b/", 2) == 0)
			{
				szPath += 2;
				psFile = AddFile(szRepository, szPath, (size)(szEnd - szPath) - ((szEnd[-1] == '"') ? 1 : 0) - ((szEnd[-1] == '\r') ? 1 : 0));
			}
		}
		else if ((strncmp(szLine, "@@ ", 3) == 0) && (psFile != NULL))
		{
			AddHunk(psFile, szLine);
		}
		szLine = (*szEnd == '\n') ? szEnd + 1 : szEnd;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A file git doesn't track (szFile relative to szRepository): changed
// whole.
//
//////////////////////////////////////////////////////////////////////////
void CChangedLines::AddWholeFile(const char* szRepository, const char* szFile)
{
	SChangedFile*	psFile;

	psFile = AddFile(szRepository, szFile, StrLen(szFile));
	psFile->bWhole = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The file szFile (its first uiLength characters, relative to
// szRepository) to add changes to: found, or added.
//
//////////////////////////////////////////////////////////////////////////
SChangedFile* CChangedLines::AddFile(const char* szRepository, const char* szFile, size uiLength)
{
	CChars			szPath;
	CFileUtil		cFileUtil;
	SChangedFile*	psFile;

	szPath.Init(szRepository);
	szPath.Append('/');
	szPath.Append(szFile, uiLength);
	cFileUtil.FixSeparators(&szPath);
	cFileUtil.FullPath(&szPath);
	psFile = FindFile(szPath.Text());
	if (psFile != NULL)
	{
		szPath.Kill();
		return psFile;
	}
	psFile = masFiles.Add();
	psFile->szFile.Init(szPath.Text());
	psFile->asRanges.Init();
	psFile->bWhole = false;
	szPath.Kill();
	return psFile;
}


//////////////////////////////////////////////////////////////////////////
//
// The file named szFile (absolute, the platform's separators), or NULL:
// on Windows letters' case aside.
//
//////////////////////////////////////////////////////////////////////////
SChangedFile* CChangedLines::FindFile(const char* szFile)
{
	size			i;
	SChangedFile*	psFile;
	int				iCompare;

	for (i = 0; i < masFiles.NumElements(); i++)
	{
		psFile = masFiles.Get(i);
#ifdef LINUX_GNU
		iCompare = StringCompare(psFile->szFile.Text(), szFile);
#else
		iCompare = CompareFileNamesNTFS(psFile->szFile.Text(), szFile);
#endif // LINUX_GNU
		if (iCompare == 0)
		{
			return psFile;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A hunk's "@@ -a[,b] +c[,d] @@": the new side's lines c to c + d - 1
// (from 1), or line c, the one above, if d is 0 and the hunk only
// removes.
//
//////////////////////////////////////////////////////////////////////////
void CChangedLines::AddHunk(SChangedFile* psFile, const char* szHunk)
{
	const char*		szPlus;
	size			uiStart;
	size			uiCount;
	SChangedRange*	psRange;

	szPlus = FindChar(szHunk + 3, '+');
	if (szPlus == NULL)
	{
		return;
	}
	szPlus = ReadDecimal(szPlus + 1, &uiStart);
	uiCount = 1;
	if (*szPlus == ',')
	{
		ReadDecimal(szPlus + 1, &uiCount);
	}
	psRange = psFile->asRanges.Add();
	if (uiCount == 0)
	{
		psRange->iFirst = (uiStart > 0) ? (int32)uiStart - 1 : 0;
		psRange->iLast = psRange->iFirst;
	}
	else
	{
		psRange->iFirst = (int32)uiStart - 1;
		psRange->iLast = (int32)(uiStart + uiCount) - 2;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether line iLine (from 0) of szFile is changed: szFile with either
// separator, relative to the current folder if it isn't absolute.
//
//////////////////////////////////////////////////////////////////////////
bool CChangedLines::IsChanged(const char* szFile, int32 iLine)
{
	CChars			szPath;
	CFileUtil		cFileUtil;
	SChangedFile*	psFile;
	SChangedRange*	psRange;
	size			i;

	szPath.Init(szFile);
	cFileUtil.FixSeparators(&szPath);
	cFileUtil.FullPath(&szPath);
	psFile = FindFile(szPath.Text());
	szPath.Kill();
	if (psFile == NULL)
	{
		return false;
	}
	if (psFile->bWhole)
	{
		return true;
	}
	for (i = 0; i < psFile->asRanges.NumElements(); i++)
	{
		psRange = psFile->asRanges.Get(i);
		if ((iLine >= psRange->iFirst) && (iLine <= psRange->iLast))
		{
			return true;
		}
	}
	return false;
}


size CChangedLines::NumFiles(void) { return masFiles.NumElements(); }
SChangedFile* CChangedLines::GetFile(size uiIndex) { return masFiles.Get(uiIndex); }

