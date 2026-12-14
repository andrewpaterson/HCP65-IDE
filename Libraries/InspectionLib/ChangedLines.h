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
#ifndef __CHANGED_LINES_H__
#define __CHANGED_LINES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"


//Lines of a file changed, from 0, iFirst to iLast.
struct SChangedRange
{
	int32	iFirst;
	int32	iLast;
};

typedef CArrayTemplate<SChangedRange> CArrayChangedRanges;


//A file's changed lines: all of it if bWhole (a file git doesn't track yet).
struct SChangedFile
{
	CChars				szFile;		//Absolute, the platform's separators.
	CArrayChangedRanges	asRanges;
	bool				bWhole;
};

typedef CArrayTemplate<SChangedFile> CArrayChangedFiles;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The lines a change touches, read from "git diff -U0" (the new side's lines of each hunk, and the line above a hunk
//that only removes) and from the files git doesn't track, which are changed whole: the Analyse command's findings on
//them are the ones a commit must answer (hcp65index -analyse -changed; CommonLibraries' ExistingFacilitiesPlan.txt
//step 5).  Paths are compared with either separator, and on Windows letters' case aside.
class CChangedLines
{
protected:
	CArrayChangedFiles	masFiles;

public:
	void			Init(void);
	void			Kill(void);

	void			AddDiff(const char* szRepository, const char* szDiff);
	void			AddWholeFile(const char* szRepository, const char* szFile);

	bool			IsChanged(const char* szFile, int32 iLine);
	size			NumFiles(void);
	SChangedFile*	GetFile(size uiIndex);

protected:
	SChangedFile*	AddFile(const char* szRepository, const char* szFile, size uiLength);
	SChangedFile*	FindFile(const char* szFile);
	void			AddHunk(SChangedFile* psFile, const char* szHunk);
};


#endif // __CHANGED_LINES_H__

