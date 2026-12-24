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
#ifndef __MEMBER_NOT_INITIALISED_H__
#define __MEMBER_NOT_INITIALISED_H__
#include "BaseLib/ArrayInt.h"
#include "ClassFields.h"
#include "LifecycleInspection.h"


//How many fields a finding names before "and N more".
#define MEMBER_NOT_INITIALISED_MOST_NAMED	8


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A field an Init never names, nor any of its class's member functions it calls (the plan's B1, in InitKillMembers):
//NewMalloc zeroes a heap object, but an object on the stack, embedded in one that isn't, or inited again after Kill
//keeps what its memory held.  Not a static field, a reference, a const or one with its own initialiser, nor an array
//(a buffer its counts guard) or a Ptr (its constructor sets it); not an Init that clears the object with
//memset(this, ...); nor an object another function of the class inits later, unless Kill kills it whether that ran or
//not.  One finding an Init, naming its fields.  Review.
class CMemberNotInitialised : public CLifecycleInspection
{
protected:
	CClassFields	mcFields;

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	void			Start(void) override;
	void			Stop(void) override;
	void			InspectClass(void) override;
	void			InspectInit(int iInit, int iFirstField);
	bool			IsClearedWhole(CArrayInt* paiBodies);
	bool			IsSettable(CCPPIndexSymbol* pcField);
	bool			IsInitedLater(CCPPIndexSymbol* pcField);
	bool			IsKillBody(size uiBody);
	void			Report(SCPPIndexBody* psBody, CArrayInt* paiFields);
};


#endif // __MEMBER_NOT_INITIALISED_H__

