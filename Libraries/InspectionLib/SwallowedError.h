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
#ifndef __SWALLOWED_ERROR_H__
#define __SWALLOWED_ERROR_H__
#include "CallOutcomes.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//An error swallowed (GitClear's error masking): a failed call, if (!F(...)), whose branch returns true where most of
//F's failures elsewhere in the index return false (a rule mined from F's callers, N of M, as IgnoredResult's).  Its
//caller is told it worked.  A question's false (IsDirty, ClipToCanvas) isn't a failure, and its callers' branches
//don't pass it on as false, so no rule is mined for it.  Review: a mined rule is the agents' habit until confirmed.
class CSwallowedError : public CCallOutcomeInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;

protected:
	ECallOutcome	GetBreaking(void) override;
	bool			IsRule(SCallOutcomeCounts* psCounts, int32* piRule, int32* piOf) override;
	void			AppendMessage(const char* szName, int32 iRule, int32 iOf, CChars* pszDest) override;
};


#endif // __SWALLOWED_ERROR_H__
