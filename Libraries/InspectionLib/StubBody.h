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
#ifndef __STUB_BODY_H__
#define __STUB_BODY_H__
#include "BaseLib/HashMapString.h"
#include "BodyPattern.h"


class CCPPIndexSymbol;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A function whose body is empty, or only returns a constant: a placeholder left (Tambon's incomplete generation).
//Not a virtual function or an override (an interface's default), a constructor, a destructor, an operator, an Init
//or a Kill (the house writes them for every class), a function whose address is taken (a callback), an overloaded
//name, nor one returning a string (a name).  Review.
class CStubBody : public CBodyPattern
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	CHashMapString<int32>	mcFunctions;	//Each function by its name (FindBodyFunctions).

	void			Inspect(CAnalysis* pcAnalysis) override;
	void			InspectBody(void) override;
	bool			IsSpecial(void);
};


#endif // __STUB_BODY_H__

