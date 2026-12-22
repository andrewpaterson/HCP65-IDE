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
#ifndef __INIT_KILL_MEMBERS_H__
#define __INIT_KILL_MEMBERS_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/MapStringInt.h"
#include "LifecycleInspection.h"


//What InitKillMembers has said of a field, in a class's table, so it says each once.
#define INIT_KILL_REPORTED_NOT_KILLED	0x01
#define INIT_KILL_REPORTED_TWICE		0x02

//Whether a class's Kill releases something (CInitKillMembers::IsReleasing), in mcKillBodies.
#define INIT_KILL_RELEASES	1
#define INIT_KILL_KEEPS		2


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The house's Init and Kill (CommonLibraries' CLAUDE.md; the plan's B1), for a class with both: a field Init'd in
//Init ("mcList.Init(...)") whose type has a Kill, which nothing Kill reaches names, so what it holds is leaked; a
//field Init'd twice in Init's own block, every time it runs (the first's is leaked, or the second is a slip for
//another field); and Kill killing a field before another whose Init was given its address ("mcB.Init(&mcA)").  A type's Kill
//counts only if it releases something: an empty one, or one only setting fields, needs no call.  Review.
class CInitKillMembers : public CLifecycleInspection
{
protected:
	CMapStringInt	mcKillBodies;  //Each class's Kill, INIT_KILL_RELEASES or INIT_KILL_KEEPS, by its name.

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	void			Start(void) override;
	void			Stop(void) override;
	void			InspectClass(void) override;
	void			InspectInit(SCPPIndexBody* psBody, CMapStringInt* pcKilled, CMapStringInt* pcReported, CArrayInt* paiOrder);
	bool			InspectOrder(SCPPIndexBody* psInit, CArrayInt* paiOrder);
	int32			FindKill(SCPPIndexBody* psKill, const char* szName);
	bool			IsReleasing(SCPPIndexBody* psBody);
	bool			HasKill(CCPPIndexSymbol* pcField);
	bool			IsReleasingClass(CCPPIndexSymbol* pcClass);
	static bool		IsKillClass(CCPPIndexSymbol* pcClass, const void* pvThis);
	static bool		IsReleasingKillClass(CCPPIndexSymbol* pcClass, const void* pvThis);
	void			Report(SCPPIndexBody* psBody, int32 iToken, const char* szMessage);
};


#endif // __INIT_KILL_MEMBERS_H__

