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
#ifndef __CLASS_FIELDS_H__
#define __CLASS_FIELDS_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//Each class's fields, by symbol index, for the checks that look at a class's fields as a whole (MemberNotInitialised,
//ByValueParameter): the index keeps no list of a class's members.  The first by the class's key, the rest linked.
class CClassFields
{
protected:
	CMapStringInt	mcFirstFields;  //Each class's first field, by the class's key.
	CArrayInt		maiNextFields;  //By a field's symbol index, the next of its class's (-1 at the last).

public:
	void	Init(CCPPIndex* pcIndex);
	void	Kill(void);

	int		GetFirst(const char* szClass);
	int		GetNext(int iField);
	size	Count(const char* szClass);
};


#endif // __CLASS_FIELDS_H__

