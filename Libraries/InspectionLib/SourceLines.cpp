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
#include "BaseLib/Chars.h"
#include "BaseLib/TextFile.h"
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
