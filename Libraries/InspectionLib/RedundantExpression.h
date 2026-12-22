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
#ifndef __REDUNDANT_EXPRESSION_H__
#define __REDUNDANT_EXPRESSION_H__
#include "BodyPattern.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A binary operator whose two operands are the same (a == a, x && x, a - a): always one value, or a slip where
//another name was meant.  Not operands that call (each call may give another), nor literals alone, nor one a
//tighter operator beside it takes (x * a == a), nor x != x and x == x, the test for a NaN.  Review.
class CRedundantExpression : public CBodyPattern
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	void			InspectToken(int32 iToken) override;
};


#endif // __REDUNDANT_EXPRESSION_H__

