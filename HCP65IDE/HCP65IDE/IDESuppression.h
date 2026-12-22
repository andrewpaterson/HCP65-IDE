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
#ifndef __IDE_SUPPRESSION_H__
#define __IDE_SUPPRESSION_H__
#include "BaseLib/Chars.h"
#include "IDERefactorUnit.h"


class CIDEContent;


//Suppress on a finding (CIDEInspectionResults), as IntelliJ's "Suppress for statement": a "//noinspection Check" comment
//written where it keeps the finding out of the next run.  The comment covers the declaration or statement whose first
//token is the next after it, the outermost that starts there (CCPPIndex::FindAppliedTo, which reads them), so it goes on
//a line of its own above the nearest line, at the finding or above it, that starts one holding the finding's place.  A
//noinspection comment already on the line above has the check added to its names, before its reason if it gives one.
//Design page: Docs/ide/design/analysis.md
class CIDESuppression
{
protected:
	CIDEContent*		mpcContent;  //Not held.
	CIDERefactorUnits	mcUnits;

public:
	void			Init(CIDEContent* pcContent);
	void			Kill(void);

	bool			Suppress(const char* szFileName, int32 iLine, int32 iColumn, const char* szCheck, CChars* pszWhyNot);
	static bool		IsDirective(const char* szText, int32 iLine);

protected:
	int32			FindCoveringLine(CIDERefactorUnit* pcUnit, int32 iLine, int32 iColumn);
	static bool		IsCovered(CCPPSyntax* pcNode);
	void			AddComment(CIDEFileEdits* pcEdits, const char* szFileName, int32 iLine, const char* szCheck);
};


#endif // __IDE_SUPPRESSION_H__

