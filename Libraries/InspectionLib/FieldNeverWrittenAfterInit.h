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
#ifndef __FIELD_NEVER_WRITTEN_AFTER_INIT_H__
#define __FIELD_NEVER_WRITTEN_AFTER_INIT_H__
#include "DeadOption.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A field that is read, but is only ever set where its object starts (its initialiser, a constructor, an Init, Clear,
//Reset or Zero member), always to the same constant: a constant kept in each object (Cotroneo's ImmutableField; the
//house's Init and Kill can't make a field const, so one set from Init's parameters isn't reported).  A bool's or an
//enum's is DeadOption's; the writes are read as DeadOption reads them, with its rules.
class CFieldNeverWrittenAfterInit : public CDeadOption
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;

protected:
	bool			IsOptionType(CChars* pszType) override;
	bool			IsOnlyInInit(void) override;
	void			AppendMessage(CCPPIndexSymbol* pcField, CChars* pszValue, size uiWrites, CChars* pszDest) override;
};


#endif // __FIELD_NEVER_WRITTEN_AFTER_INIT_H__

