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
#ifndef __VIRTUAL_NEAR_MISS_H__
#define __VIRTUAL_NEAR_MISS_H__
#include "BaseLib/ArrayInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


#define VIRTUAL_NEAR_MISS_SHORTEST	5	//Names shorter than this are near too many others (Get and Set, Fill and Kill).


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//clang-tidy's bugprone-virtual-near-miss: a member function that overrides nothing, named a letter from a virtual of a
//base class (one added, dropped, changed or two swapped) or only in its letters' case, with the same parameters, where
//the class doesn't override that virtual: a misspelt override, which the compiler's missing-override warning can't
//see.  Review.
class CVirtualNearMiss : public CInspection
{
protected:
	CAnalysis*	mpcAnalysis;
	CCPPIndex*	mpcIndex;
	CArrayInt	maiMembers;		//Function symbols, grouped by their class.
	CArrayInt	maiClassFirst;	//Each class symbol's first member in maiMembers, -1 for none.
	CArrayInt	maiClassCount;	//And how many.

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			GroupMembers(void);
	int32			FindClass(CCPPIndexSymbol* pcFunction);
	void			InspectMember(int32 iClass, int32 iFunction);
	bool			HasMember(CCPPIndexSymbol* pcClass, const char* szNameAndParameters);
};


bool AreVirtualNamesNear(const char* szLeft, size uiLeft, const char* szRight, size uiRight);


#endif // __VIRTUAL_NEAR_MISS_H__
