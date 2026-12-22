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
#ifndef __TAUTOLOGICAL_ASSERT_H__
#define __TAUTOLOGICAL_ASSERT_H__
#include "BodyPattern.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A test's assert that can't fail: its expected and actual the same tokens (AssertInt(i, i), AssertInt(3, 3),
//AssertTrue(true)).  AssertTrue(false) always fails, a test's "not reached", and isn't reported.  TestLib's asserts only, as the Assert macros expand to them (PrivateAssert...):
//a test's own Assert helper computes its actual from what it is given.  Tests only.  Review.
class CTautologicalAssert : public CBodyPattern
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	bool			IsForTests(void) override;
	void			InspectToken(int32 iToken) override;
};


#endif // __TAUTOLOGICAL_ASSERT_H__

