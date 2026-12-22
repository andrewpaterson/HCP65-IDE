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
#ifndef __SCRATCH_ARRAY_H__
#define __SCRATCH_ARRAY_H__
#include "MallocObject.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//An array allocated by hand and freed in the same function: "p = (T*)malloc(n * sizeof(T))" (or calloc(n,
//sizeof(T))) and free(p) in one body, p a local or a field, never returned nor copied into anything else, where a
//CArrayTemplate<T> local (Init, Resize, Kill) does it.  It reads the body's tokens as MallocObject does.  Review.
class CScratchArray : public CMallocObject
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;

protected:
	void			InspectBody(void) override;
	bool			IsCounted(int32 iOpen, int32 iClose, int32 iTypeFirst, int32 iTypeEnd);
	int32			MatchArrayAllocation(int32 iFirst, int32 iTypeFirst, int32 iTypeEnd);
	bool			IsFreedHere(int32 iName, int32 iAfter);
	bool			IsHandedOn(int32 iName, int32 iAssigned);
};


#endif // __SCRATCH_ARRAY_H__

