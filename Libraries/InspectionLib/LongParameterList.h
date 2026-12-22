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
#ifndef __LONG_PARAMETER_LIST_H__
#define __LONG_PARAMETER_LIST_H__
#include "BaseLib/ArrayTemplate.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


#define LONG_PARAMETER_LIST_MINIMUM		8	//The fewest parameters reported.


class CAnalysis;


//A function found with a long list, and what its parameters' names and types say.
struct SLongParameterList
{
	int32	iFunction;
	int32	iNamed;
	bool	bIndexed;
};


typedef CArrayTemplate<SLongParameterList>	CArrayLongParameterLists;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A function taking LONG_PARAMETER_LIST_MINIMUM parameters or more (Fowler's Long Parameter List).  A virtual
//family is reported once, at its base.  Not one whose parameters are all of one type, each name ending in a digit
//(a matrix's elements, f11 to f33, a1 to c3): they are one value written out.  Review.
class CLongParameterList : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	bool			IsCandidate(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction, SCPPIndexLocation** ppsPlace);
	bool			IsOverride(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction);
	int32			FindClass(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction);
	void			FindNames(CCPPIndex* pcIndex, CArrayLongParameterLists* pasFound);
	bool			IsOneType(const char* szKey);
	size			CountType(const char* szKey, const char* szType);
};


#endif // __LONG_PARAMETER_LIST_H__

