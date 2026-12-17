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
#ifndef __NAMING_CONVENTION_H__
#define __NAMING_CONVENTION_H__
#include "BaseLib/Chars.h"
#include "MemberPrefix.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The house's names beyond members (the plan's B1, Naturalize), its table read from the code: a class's name starts C,
//a struct's S and an enum's E, then a capital; a parameter's prefix follows its type as a member's does
//(MemberPrefix's forms, without the m): pc a pointer to a class, ps to a struct, sz text, i an int.  A parameter
//whose name has no prefix (x, i, index) isn't looked at.  Review until the user settles the table (the plan's S5,
//decision 8: mined rules are shown first).
class CNamingConvention : public CMemberPrefix
{
public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;

	static int32	FindParameterStart(const char* szLine, int32 iColumn);
	static char		GetTypeLetter(ECPPSymbolKind eKind, const char* szClassKey);
	static bool		IsTypeLetter(char c);

protected:
	bool			IsInspectedKind(ECPPSymbolKind eKind) override;
	void			InspectSymbol(CCPPIndexSymbol* pcSymbol) override;
	void			InspectType(CCPPIndexSymbol* pcType, SCPPIndexLocation* psPlace);
	void			InspectParameter(CCPPIndexSymbol* pcParameter, SCPPIndexLocation* psPlace);
};


#endif // __NAMING_CONVENTION_H__

