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
#ifndef __CO_CHANGE_H__
#define __CO_CHANGE_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BodyInspection.h"


#define CO_CHANGE_FEWEST_TOGETHER	5	//The fewest commits changing both of two functions (Gall et al.'s threshold).
#define CO_CHANGE_MOST_LISTED		6	//The most functions a finding names; the rest are counted.


class CChangeHistory;
typedef CArrayTemplate<SCPPIndexBody*>	CArrayIndexBodyPtrs;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//Functions the recent commits changed together, CO_CHANGE_FEWEST_TOGETHER times or more and in half or more of the
//commits changing the one changed less, that don't name each other: what they share is written in each (a command's
//name in its menu, its script step and its editor items; an option in its parsing, its usage and its description).
//ROSE (Zimmermann et al., 2004) mined the history for such coupling.  Functions that start and end an object, or load
//and save it, are left out: a field added changes them all.  Each group of them reported once, at the function in the
//most of its pairs.  Nothing without the history (CAnalysis::SetHistory).  Review.
class CCoChange : public CBodyInspection
{
protected:
	CChangeHistory*			mpcHistory;
	CArrayIndexBodyPtrs		mapsBodies;		//By the history's function, its body; NULL if none is analysed.

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	void			Start(void) override;
	void			InspectBody(void) override;
	void			Stop(void) override;
	bool			IsCoupled(size uiFirst, size uiSecond);
	void			Report(CArrayInt* paiGroup, CArrayInt* paiPairs);
	static bool		Names(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, const char* szName);
	static const char*	GetLocalName(const char* szName);
};


#endif // __CO_CHANGE_H__

