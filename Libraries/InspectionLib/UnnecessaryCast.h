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
#ifndef __UNNECESSARY_CAST_H__
#define __UNNECESSARY_CAST_H__
#include "BodyPattern.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A cast that does nothing: one to the type a cast straight before it gave ((T)(T)x), or to bool of a comparison or a
//logical expression ((bool)(a == b)).  Review.
class CUnnecessaryCast : public CBodyPattern
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	void			InspectToken(int32 iToken) override;
	bool			IsBoolExpression(int32 iOpen);
};


#endif // __UNNECESSARY_CAST_H__

