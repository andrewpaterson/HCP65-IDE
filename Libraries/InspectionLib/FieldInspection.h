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
#ifndef __FIELD_INSPECTION_H__
#define __FIELD_INSPECTION_H__
#include "CppCompilerLib/CPPIndex.h"
#include "SourceLines.h"
#include "Inspection.h"


class CAnalysis;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A check of each field the index has, one at a time (InspectField), with the source lines to read their
//declarations from.
class CFieldInspection : public CInspection
{
protected:
	CAnalysis*		mpcAnalysis;
	CCPPIndex*		mpcIndex;
	CSourceLines	mcLines;

public:
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	virtual void	InspectField(CCPPIndexSymbol* pcField) = 0;
};


#endif // __FIELD_INSPECTION_H__

