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
#include "BodyInspection.h"


class CAnalysis;


#define HOUSE_CALLS_UNKNOWN	-1
#define HOUSE_CALLS_FOLDER	"BaseLib"		//The folder the house's functions are in.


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
//in the house's own functions for them, nor in a file that reaches none of BaseLib's headers (a program or library of
//the HCP65's own, which has none of those functions).
class CHouseCalls : public CBodyInspection
{
protected:
	CArrayInt		maiReaches;		//Whether each of the index's files reaches BaseLib: HOUSE_CALLS_UNKNOWN until asked.

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	void			Start(void) override;
	void			Stop(void) override;
	void			InspectBody(void) override;
	int				MatchCall(int32 iToken);
	bool			IsAfterMember(int32 iToken);
	void			Report(int iCall, int32 iToken, int iCount);
	bool			IsHouseFunction(void);
	bool			ReachesHouse(uint32 uiFile);
	bool			IsHouseFile(const char* szFileName);
};


#endif // __HOUSE_CALLS_H__

