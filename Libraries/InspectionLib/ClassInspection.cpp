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
#include "Analysis.h"
#include "ClassInspection.h"


//////////////////////////////////////////////////////////////////////////
//
// Each class's bodies, given to InspectClass.
//
//////////////////////////////////////////////////////////////////////////
void CClassInspection::Inspect(CAnalysis* pcAnalysis)
{
	CClassBodies	cClasses;
	size			i;

	mpcAnalysis = pcAnalysis;
	mpcBodies = pcAnalysis->GetIndex()->GetBodies();
	Start();
	cClasses.Init(pcAnalysis);
	for (i = 0; i < cClasses.NumClasses(); i++)
	{
		InspectClass(cClasses.GetClass(i));
	}
	cClasses.Kill();
	Stop();
}


//////////////////////////////////////////////////////////////////////////
//
// Before the classes, for a check's own tables.
//
//////////////////////////////////////////////////////////////////////////
void CClassInspection::Start(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// After the classes.
//
//////////////////////////////////////////////////////////////////////////
void CClassInspection::Stop(void)
{
}

