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
#ifndef __HOUSE_CALLS_H__
#define __HOUSE_CALLS_H__
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"


class CAnalysis;


//A call the house writes another way, and what it calls instead.
struct SHouseCall
{
	const char*	szCall;		//A C function, or new or delete.
	const char*	szHouse;	//What the house calls.
	const char*	szWhy;		//What it does that the call doesn't, after ", which".
};


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A house rule (CommonLibraries' CLAUDE.md): StringCompare, not strcmp (and StringInsensitiveCompare, not stricmp or
//strcasecmp); heap objects through NewMalloc<T>() and SafeKill, not new and delete.  Read from each analysed body's
//tokens: a C function's name followed by (, not a member's (after . or ->); new not given a place (new (pv) T runs a
//constructor where NewMalloc put it) and delete, neither after operator.  Once a body and call, at the first.  Not
//in the house's own functions for them.  Review.
class CHouseCalls : public CInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CCPPIndexBodies*	mpcBodies;
	SCPPIndexBody*		mpsBody;

public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			InspectBody(void);
	int				MatchCall(int32 iToken);
	bool			IsAfterMember(int32 iToken);
	void			Report(int iCall, int32 iToken, int iCount);
	bool			IsHouseFunction(void);
};


#endif // __HOUSE_CALLS_H__

