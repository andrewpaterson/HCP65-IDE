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
#ifndef __CLASS_INSPECTION_H__
#define __CLASS_INSPECTION_H__
#include "CppCompilerLib/CPPIndexBodies.h"
#include "ClassBodies.h"
#include "Inspection.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//Each class with member functions defined in the analysed code (CClassBodies), for the checks of a class's functions
//as a whole (LargeClass, ClassCohesion, FeatureEnvy): its walk, the analysis and its bodies set up around it.
class CClassInspection : public CInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CCPPIndexBodies*	mpcBodies;

public:
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	virtual void	Start(void);
	virtual void	Stop(void);
	virtual void	InspectClass(SClassBodies* psClass) = 0;
};


#endif // __CLASS_INSPECTION_H__

