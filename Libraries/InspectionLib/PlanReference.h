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
#ifndef __PLAN_REFERENCE_H__
#define __PLAN_REFERENCE_H__
#include "BaseLib/Chars.h"
#include "BaseLib/HashSetString.h"
#include "CommentInspection.h"


class CAnalysis;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A comment citing a plan (<Name>Plan.txt B8): the plan is a record of how the code came to be, read by
//whoever wrote it, and a reader of the code without it can't follow the comment, nor can one who comes after the
//plan is finished and gone.  Any <Name>Plan.txt or <Name>Plan<digits>.txt, with a step or not (ruled 2026-12-17:
//all of them), and a plan of the projects' named without ".txt" and followed by a step, question or item (13g's g3:
//ThreadsPlan T4).  One finding a comment's line, at the first.  A test's too (g3), not a page's (a design page's
//decisions cite their plans as their record).  A Warning (ruled 2026-12-18): the code cites none now.
class CPlanReference : public CCommentInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CHashSetString<>	mcPlans;		//The projects' plans' names, without ".txt" (FindPlans).

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

	static bool		FindPlanName(const char* szText, size uiLength, size* puiStart, CChars* pszName);
	static bool		FindPlanCitation(const char* szText, size uiLength, CHashSetString<>* pcPlans, size* puiStart, CChars* pszName);
	static bool		IsItemAfter(const char* szText, size uiLength, size uiAfter);
	static bool		FindNextWord(const char* szText, size uiLength, size uiFrom, size* puiStart, size* puiEnd);
	static void		FindPlans(CAnalysis* pcAnalysis, CHashSetString<>* pcDest);

protected:
	void			InspectComment(const char* szFileName, int32 iLine, int32 iColumn, const char* szComment, size uiLength) override;
};


#endif // __PLAN_REFERENCE_H__

