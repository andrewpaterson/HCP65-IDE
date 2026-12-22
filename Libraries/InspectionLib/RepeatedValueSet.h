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
#ifndef __REPEATED_VALUE_SET_H__
#define __REPEATED_VALUE_SET_H__
#include "BaseLib/ArrayInt.h"
#include "Inspection.h"
#include "ValueTests.h"


#define REPEATED_VALUE_SET_MINIMUM_VALUES	3	//The fewest values in a set reported.
#define REPEATED_VALUE_SET_HELPER_TOKENS	16	//The most tokens a helper's body has besides its test.


class CAnalysis;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The same set of three or more values tested in several places: a case group whose statement says true or false, or
//a chain of == (or !=) over one expression.  A set in two places, or in
//three when all are in one file.  A function whose body is little more than the test is the helper to call; without
//one, one is to be written.  Character sets are only compared within one folder, but a helper other files can
//call is named to all.
class CRepeatedValueSet : public CInspection
{
protected:
	CValueTests		mcTests;
	CAnalysis*		mpcAnalysis;

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			FindSets(CArrayInt* paiCandidates);
	void			SplitByFolder(CArrayInt* paiGroup);
	void			ReportGroup(CArrayInt* paiGroup, SValueTest* psShared);
	bool			IsHelper(SValueTest* psTest);
	bool			IsShared(SValueTest* psTest);
	bool			IsCharacterSet(SValueTest* psTest);
	uint64			HashValues(SValueTest* psTest);
	void			AppendValues(SValueTest* psTest, CChars* pszDest);
	void			AppendPlace(SValueTest* psTest, CChars* pszDest);
	void			GetFolder(SValueTest* psTest, CChars* pszDest);
	const char*		GetFileName(SValueTest* psTest);
	void			SortTests(CArrayInt* paiTests);
	int				CompareTests(SValueTest* psLeft, SValueTest* psRight);
};


#endif // __REPEATED_VALUE_SET_H__
