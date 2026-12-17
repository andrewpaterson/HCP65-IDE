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
#ifndef __LIFECYCLE_INSPECTION_H__
#define __LIFECYCLE_INSPECTION_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "ClassBodies.h"
#include "Inspection.h"
#include "SourceLines.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A walk over the classes with an Init defined in the analysed code, for the checks of the house's Init and Kill
//(InitKillMembers, MemberNotInitialised): each class's Init and Kill bodies (every overload), the bodies of its own
//member functions they reach by calling them, and the class's fields named in a body.
class CLifecycleInspection : public CInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CCPPIndex*			mpcIndex;
	CCPPIndexBodies*	mpcBodies;
	CSourceLines		mcLines;
	SClassBodies*		mpsClass;
	CArrayInt			maiInits;  //mpsClass's Init bodies, as SClassBodies::GetBody numbers them.
	CArrayInt			maiKills;  //And its Kill bodies.

public:
	void				Inspect(CAnalysis* pcAnalysis) override;

protected:
	virtual void		Start(void);
	virtual void		Stop(void);
	virtual void		InspectClass(void) = 0;

	void				FindReached(CArrayInt* paiStarts, CArrayInt* paiDest);
	void				AddNames(CArrayInt* paiBodies, CMapStringInt* pcDest);
	CCPPIndexSymbol*	FindField(const char* szName);
	CCPPIndexSymbol*	FindFieldCall(SCPPIndexBody* psBody, int32 iToken, const char* szCall);
	bool				IsTopStatement(SCPPIndexBody* psBody, int32 iToken);
	SCPPIndexBody*		GetListedBody(CArrayInt* paiBodies, size uiIndex);
	const char*			GetClassName(void);
};


#endif // __LIFECYCLE_INSPECTION_H__

