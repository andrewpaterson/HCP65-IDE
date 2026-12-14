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
#ifndef __NOT_FOR_NEW_CODE_H__
#define __NOT_FOR_NEW_CODE_H__
#include "Inspection.h"


//A class BaseLib's Choosing a Container marks "not for new code", and what to use instead.
struct SNotForNewCodeClass
{
	const char*	szClass;
	const char*	szInstead;
};


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A class Choosing a Container (CommonLibraries' baselib/choosing.md) marks "not for new code" used on a changed line:
//CMapStringInt and the other sorted maps of texts where CHashMapString does it, CSetString where CHashSetString does
//(CommonLibraries' ExistingFacilitiesPlan.txt step 4a's sixth finding, the survey's c1).  The page says code that has
//one keeps it until it is changed for a reason, so the check reports only in a run with changed lines
//(CAnalysis::SetChanged, hcp65index -analyse -changed), and only the uses on them; not BaseLib's own.  Review.
class CNotForNewCode : public CInspection
{
public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;
};


#endif // __NOT_FOR_NEW_CODE_H__

