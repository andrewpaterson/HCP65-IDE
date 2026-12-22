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
#include "MemberPrefix.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The house's type names (the plan's B1, Naturalize), its table read from the code and confirmed by the user
//(2026-12-17): a class's name starts C, a struct's S and an enum's E, then a capital or a digit; a value class may be
//named S (IsValueClass).  A Warning.  Parameters' prefixes are ParameterPrefix's.
class CNamingConvention : public CMemberPrefix
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

	static char		GetTypeLetter(ECPPSymbolKind eKind, const char* szClassKey);
	static bool		IsTypeLetter(char c);

protected:
	bool			IsInspectedKind(ECPPSymbolKind eKind) override;
	void			InspectSymbol(CCPPIndexSymbol* pcSymbol) override;
	void			InspectType(CCPPIndexSymbol* pcType, SCPPIndexLocation* psPlace);
};


#endif // __NAMING_CONVENTION_H__

