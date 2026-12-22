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
#ifndef __WORD_IN_LIST_H__
#define __WORD_IN_LIST_H__
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"
#include "StatementTokens.h"


class CAnalysis;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A for loop looking for a text in a list of texts by hand: its body one if comparing the list's text at the loop's
//index with something else (StringCompare, strcmp or one ignoring letters' case), which returns or breaks.  BaseLib's
//FindStringInList and its family do it.
//Review.
class CWordInList : public CInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CCPPIndexBodies*	mpcBodies;
	CStatementTokens	mcTokens;	//The loop's, its grouping parentheses and braces left out.

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			InspectStatement(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement);
	const char*		MatchLoop(void);
	size			MatchCompare(size uiFirst, size uiEnd, int32 iIndex, bool* pbIgnoreCase, bool* pbField);
	bool			IsIndexed(size uiFirst, size uiEnd, int32 iIndex, bool* pbField);
	size			MatchLeave(size uiFirst);
};


#endif // __WORD_IN_LIST_H__

