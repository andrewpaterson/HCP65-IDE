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
#ifndef __CHECK_AFTER_USE_H__
#define __CHECK_AFTER_USE_H__
#include "BodyPattern.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A local pointer tested for NULL after a statement before it in its block dereferenced it unconditionally: the test
//is too late, or isn't needed (Engler's MUST belief contradicted).  Straight-line code only: the dereference and the
//test in one block, nothing between assigning the pointer or taking its address, no case between.  Not a test whose
//branch sets the pointer to NULL: SafeKill's and SafeFree's expansion frees what is set.  Review.
class CCheckAfterUse : public CBodyPattern
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	void			InspectBody(void) override;
	bool			IsUnconditional(SCPPIndexStatement* psStatement);
	int32			FindLaterTest(SCPPIndexStatement* psStatement, int32 iPointer);
	bool			IsChanged(int32 iFirst, int32 iLast, const char* szPointer);
	bool			IsNullTest(int32 iFirst, int32 iLast, const char* szPointer);
	bool			IsNull(int32 iToken);
	bool			IsSetNull(int32 iFirst, int32 iLast, const char* szPointer);
};


#endif // __CHECK_AFTER_USE_H__

