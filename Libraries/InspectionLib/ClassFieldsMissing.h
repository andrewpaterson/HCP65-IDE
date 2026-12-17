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
#ifndef __CLASS_FIELDS_MISSING_H__
#define __CLASS_FIELDS_MISSING_H__
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPIndex.h"
#include "SourceLines.h"
#include "Inspection.h"


class CAnalysis;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A house rule (StandardLib's objects): a Ptr or Weak field of a class with a Class() that its Class() doesn't name.
//Class() declares an object's pointers (M_Pointer, W_Pointer), so the object system records a heap from (or a weak
//from) on what each points at, walks it and saves it; one left out is a pointer it can't see.  Managed fields only
//(ruled 2026-12-17): a field whose declaration starts Ptr< or Weak<.  Named means the field is referred to in
//Class()'s body, as a macro's argument is.  Review.
class CClassFieldsMissing : public CInspection
{
protected:
	CAnalysis*		mpcAnalysis;
	CCPPIndex*		mpcIndex;
	CSourceLines	mcLines;

public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

	static bool		ReadManagedType(const char* szLine, int32 iColumn, bool* pbWeak);

protected:
	void			InspectField(CCPPIndexSymbol* pcField);
	bool			IsNamedIn(CCPPIndexSymbol* pcField, int iFunction);
};


#endif // __CLASS_FIELDS_MISSING_H__

