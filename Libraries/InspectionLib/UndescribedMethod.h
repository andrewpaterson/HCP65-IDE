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
#ifndef __UNDESCRIBED_METHOD_H__
#define __UNDESCRIBED_METHOD_H__
#include "BaseLib/Chars.h"
#include "Inspection.h"


class CAnalysis;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A call that gives a public method of a described class (one with a description, Name.md beside its Name.h, with a
//## [`Class`] section) its first caller from another class, while the description has no ### [`Class::Method`]
//section for it.  Methods other classes call are the ones a reader of the class's page looks for (the website's
//class pages, decided 2026-12-19).  An override counts the calls of what it overrides; the house's methods (Init,
//Kill, Free, Class, Save, Load, constructors) are left out.  Only on changed lines, and only when every other class's
//call is on them: nothing without changed lines.  Review.
class CUndescribedMethod : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

	static bool		FindDescription(CCPPIndex* pcIndex, int32 iClass, CChars* pszHeader, CChars* pszDescription);
	static bool		HasHeading(CCPPIndex* pcIndex, int32 iSymbol, const char* szDescription, const char* szHeading);
	static bool		IsMethodDescribed(CCPPIndex* pcIndex, int32 iFunction, const char* szDescription);

protected:
	bool			IsUndescribedPublic(CCPPIndex* pcIndex, int32 iFunction, int32 iClass, CChars* pszDescription);
};


#endif // __UNDESCRIBED_METHOD_H__

