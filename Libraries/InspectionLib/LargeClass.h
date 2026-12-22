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
#ifndef __LARGE_CLASS_H__
#define __LARGE_CLASS_H__
#include "BaseLib/ArrayInt.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "ClassInspection.h"


#define LARGE_CLASS_FEWEST_MEMBERS		80	//The fewest member functions defined that a class reported has.
#define LARGE_CLASS_FEWEST_FORWARDS		5	//The fewest members forwarding to one field that the finding names.
#define LARGE_CLASS_NAMED_FORWARDS		6	//The most of them it names.


class CAnalysis;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A class of LARGE_CLASS_FEWEST_MEMBERS member functions or more defined in the analysed code: a class of many jobs,
//each harder to find and to change alone.  The finding says too how many of them only forward to one field (their
//whole body calls a member of it), when LARGE_CLASS_FEWEST_FORWARDS or more do: a job the class could hand out
//whole.  Review.
class CLargeClass : public CClassInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	void			InspectClass(SClassBodies* psClass) override;
	void			AppendForwards(SClassBodies* psClass, CChars* pszDest);
	int32			FindForwardedField(SCPPIndexBody* psBody);
};


#endif // __LARGE_CLASS_H__

