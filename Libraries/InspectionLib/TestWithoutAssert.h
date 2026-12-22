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
#ifndef __TEST_WITHOUT_ASSERT_H__
#define __TEST_WITHOUT_ASSERT_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/HashMapString.h"
#include "BaseLib/HashSetString.h"
#include "BodyPattern.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A test (a function named Test..., taking no parameters, that a suite's runner calls between BeginTests and
//TestStatistics, in a test's file) that asserts nothing, itself or through anything it calls: it
//passes whatever the code does.  A call of a function of the tests that asserts counts, at any depth.  Tests only.
//Review.
class CTestWithoutAssert : public CBodyPattern
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	CHashSetString<>		mcAsserting;	//The tests' functions that assert, by name.
	CHashMapString<int32>	mcFunctions;	//Each function by its name (FindBodyFunctions).
	CHashSetString<>		mcTests;		//The functions a suite's runner calls (FindTests).
	
	bool			IsForTests(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;
	bool			IsAsserting(void);
	bool			IsWithoutParameters(void);
	void			FindTests(CArrayInt* paiBodies);
};


#endif // __TEST_WITHOUT_ASSERT_H__

