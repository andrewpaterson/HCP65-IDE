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
#ifndef __LIST_BY_HAND_H__
#define __LIST_BY_HAND_H__
#include "BaseLib/ArrayTemplate.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"


class CAnalysis;


//A loop walking a list by hand: the field it steps along, where it is and how many walks the field has.
struct SListByHandWalk
{
	int32		iField;		//The field's token (its text interned).
	size		uiBody;
	size		uiStatement;
	size		uiWalks;
};

typedef CArrayTemplate<SListByHandWalk> CArrayListByHandWalks;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A linked list by hand: a for or while loop stepping a pointer along a field of the thing it points at (p = p->psNext),
//where a CArrayTemplatePtr does it if the list is only added to and a CLinkedListTemplate if elements leave its middle
//(CommonLibraries' ExistingFacilitiesPlan.txt step 4a, the survey's a1).  The field's name says it is the next or
//previous element (Next or Prev in it): one that climbs to a parent, an owner or an outer scope is a tree's, not a
//list's.  One finding a field name, at its first walk in the files' order, with the number of walks; not BaseLib's
//own containers.  Review.
class CListByHand : public CInspection
{
protected:
	CAnalysis*				mpcAnalysis;
	CCPPIndexBodies*		mpcBodies;
	CArrayListByHandWalks	masWalks;

public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			InspectBody(size uiBody);
	void			AddWalk(int32 iField, size uiBody, size uiStatement);
	size			FindLoop(SCPPIndexBody* psBody, int32 iToken);
	bool			IsEarlier(size uiBody, size uiStatement, SListByHandWalk* psWalk);
	bool			Is(SCPPIndexBody* psBody, int32 iToken, const char* szText);
	bool			IsSiblingField(const char* szField);
};


#endif // __LIST_BY_HAND_H__

