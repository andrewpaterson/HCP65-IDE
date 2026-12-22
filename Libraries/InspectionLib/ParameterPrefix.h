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
#ifndef __PARAMETER_PREFIX_H__
#define __PARAMETER_PREFIX_H__
#include "MemberPrefix.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A parameter whose prefix doesn't follow its type as a member's does (MemberPrefix's forms, without the m): pc a
//pointer to a class, ps to a struct or a value class, psz to a CChars, sz text, i an int, ui an unsigned one, pv a
//void*, and a char* sz or pc (one char read or written through it).  A parameter whose name has no prefix (x, i, index) isn't looked at.  The table is NamingConvention's, confirmed
//by the user (2026-12-17); a Warning since its findings were renamed.
class CParameterPrefix : public CMemberPrefix
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

	static int32	FindParameterStart(const char* szLine, int32 iColumn);
	static void		AddOneCharForm(SMemberDeclaration* psDeclaration, CArrayChars* paszForms);

protected:
	bool			IsInspectedKind(ECPPSymbolKind eKind) override;
	void			InspectSymbol(CCPPIndexSymbol* pcSymbol) override;
	void			InspectParameter(CCPPIndexSymbol* pcParameter, SCPPIndexLocation* psPlace);
};


#endif // __PARAMETER_PREFIX_H__

