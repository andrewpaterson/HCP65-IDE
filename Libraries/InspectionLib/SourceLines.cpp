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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Chars.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/TextNavigation.h"
#include "SourceLines.h"


#define SOURCE_LINES_FILES	4096	//The most files whose lines are kept at once.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSourceLines::Init(void)
{
	mcFiles.Init();
	maaszLines = (CArrayChars*)malloc(sizeof(CArrayChars) * SOURCE_LINES_FILES);
	muiFiles = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSourceLines::Kill(void)
{
	size	i;

	for (i = 0; i < muiFiles; i++)
	{
		maaszLines[i].Kill();
	}
	free(maaszLines);
	mcFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szFileName's lines, each file read once; NULL if it can't be read or
// too many are kept.
//
//////////////////////////////////////////////////////////////////////////
CArrayChars* CSourceLines::Get(const char* szFileName)
{
	int32	iFile;

	iFile = mcFiles.Get(szFileName, -1);
	if (iFile >= 0)
	{
		return &maaszLines[iFile];
	}
	if (muiFiles >= SOURCE_LINES_FILES)
	{
		return NULL;
	}
	maaszLines[muiFiles].Init();
	if (!Read(szFileName, &maaszLines[muiFiles]))
	{
		maaszLines[muiFiles].Kill();
		return NULL;
	}
	mcFiles.Put(szFileName, (int32)muiFiles);
	muiFiles++;
	return &maaszLines[muiFiles - 1];
}


//////////////////////////////////////////////////////////////////////////
//
// szFileName's lines added to paszDest (initialised); false if it can't
// be read.
//
//////////////////////////////////////////////////////////////////////////
bool CSourceLines::Read(const char* szFileName, CArrayChars* paszDest)
{
	CTextFile	cFile;
	CChars		szText;

	cFile.Init();
	if (!cFile.Read(szFileName))
	{
		cFile.Kill();
		return false;
	}
	szText.Init();
	szText.Append(cFile.Text(), (size)cFile.Length());
	cFile.Kill();
	szText.SplitLines(paszDest);
	szText.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The line iLine (from 0) of szFileName, NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
const char* CSourceLines::GetLine(const char* szFileName, int32 iLine)
{
	CArrayChars*	paszLines;

	paszLines = Get(szFileName);
	if ((paszLines == NULL) || (iLine < 0) || ((size)iLine >= paszLines->NumElements()))
	{
		return NULL;
	}
	return paszLines->GetText((size)iLine);
}


//////////////////////////////////////////////////////////////////////////
//
// The line a place of the index is on, or NULL (for no place too).
//
//////////////////////////////////////////////////////////////////////////
const char* CSourceLines::GetPlaceLine(CCPPIndex* pcIndex, SCPPIndexLocation* psPlace)
{
	if (psPlace == NULL)
	{
		return NULL;
	}
	return GetLine(pcIndex->GetFileName(psPlace->uiFile), psPlace->iLine);
}


//////////////////////////////////////////////////////////////////////////
//
// The type a declaration on szLine gives the name at iColumn: the word
// before it ("uint8* CFoo::Get(" gives uint8), past the name's scopes and
// its * and & (*pbIndirect says if there were any).  False if there is no
// word there (a template's type, Ptr<CFoo>, has none).
//
//////////////////////////////////////////////////////////////////////////
bool CSourceLines::ReadTypeBefore(const char* szLine, int32 iColumn, CChars* pszType, bool* pbIndirect)
{
	const char*		szEnd;
	const char*		szStart;

	*pbIndirect = false;
	if ((iColumn < 0) || ((size)iColumn > strlen(szLine)))
	{
		return false;
	}
	szEnd = szLine + iColumn;
	while ((szEnd - szLine >= 2) && (szEnd[-1] == ':') && (szEnd[-2] == ':'))
	{
		szEnd -= 2;
		while ((szEnd > szLine) && (CTextNavigation::IsWordChar(szEnd[-1]) || (szEnd[-1] == '>') || (szEnd[-1] == '<')))
		{
			szEnd--;
		}
	}
	while ((szEnd > szLine) && (CTextNavigation::IsSpaceOrTab(szEnd[-1]) || (szEnd[-1] == '*') || (szEnd[-1] == '&')))
	{
		*pbIndirect |= (szEnd[-1] == '*') || (szEnd[-1] == '&');
		szEnd--;
	}
	szStart = szEnd;
	while ((szStart > szLine) && CTextNavigation::IsWordChar(szStart[-1]))
	{
		szStart--;
	}
	if (szStart == szEnd)
	{
		return false;
	}
	pszType->Init(szStart, 0, (size)(szEnd - szStart));
	return true;
}
