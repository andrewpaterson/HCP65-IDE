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
#ifndef __SHADOWED_NAME_H__
#define __SHADOWED_NAME_H__
#include "BaseLib/HashMapString.h"
#include "BaseLib/HashSetString.h"
#include "BodyPattern.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A local declared again inside the scope of another of its name, or named as one of its function's parameters: a use
//in the inner scope means the inner one, which is easy to misread (GCC's -Wshadow).  Review.
class CShadowedName : public CBodyPattern
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	CHashMapString<int32>	mcFunctions;	//Each function by its name (FindBodyFunctions).
	CHashSetString<>		mcParameters;	//Each function's parameters' names: "<function>:<name>".
	
	void			Inspect(CAnalysis* pcAnalysis) override;
	void			InspectBody(void) override;
	void			FindParameters(void);
	bool			IsDeclaration(int32 iToken);
	bool			IsTypeEnd(int32 iToken);
	int32			FindTypeStart(int32 iLast);
	bool			IsTypeStart(int32 iToken);
	int32			FindScopeEnd(int32 iToken);
	bool			IsParameter(int32 iToken);
};


#endif // __SHADOWED_NAME_H__

