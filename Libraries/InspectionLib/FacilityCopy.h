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
#ifndef __FACILITY_COPY_H__
#define __FACILITY_COPY_H__
#include "BaseLib/HashSetString.h"
#include "Inspection.h"
#include "NearDuplicates.h"


class CAnalysis;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A function body nearly one of a facility's (CNearDuplicates::SetAgainst), its names as written: a facility written
//again.  The facilities are what the Existing Facilities page and Choosing a Collection name (their references to
//code, places of usage CPPUT_Documentation): a class's bodies, or a function's.  A body in the facility's own
//folder (library) or class is its sibling, not a copy.  A finding at the body, naming the facility's most like it.
//Review.
class CFacilityCopy : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

	static bool		IsFacilityPage(const char* szFileName);
	static void		GetPlainName(const char* szName, CChars* pszDest);
	static bool		IsSibling(CCPPIndex* pcIndex, SCPPIndexBody* psBody, SCPPIndexBody* psFacility);
	static bool		IsSameFolder(const char* szFirst, const char* szSecond);
	static size		GetFolderLength(const char* szFileName);
	static const char*	FindLastScope(const char* szName);

protected:
	void			FindFacilities(CCPPIndex* pcIndex, CHashSetString<>* pcDest);
	bool			IsFacilityBody(SCPPIndexBody* psBody, CHashSetString<>* pcFacilities);
};


#endif // __FACILITY_COPY_H__
