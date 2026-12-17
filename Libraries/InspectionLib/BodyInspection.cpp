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
#include "BodyInspection.h"


//////////////////////////////////////////////////////////////////////////
//
// Each analysed body, given to InspectBody in mpsBody.
//
//////////////////////////////////////////////////////////////////////////
void CBodyInspection::Inspect(CAnalysis* pcAnalysis)
{
	size	i;

	mpcAnalysis = pcAnalysis;
	//noinspection RepeatedExpression: the index and its bodies, as each walk over the bodies starts; this is the walk the others can move onto.
	mpcIndex = pcAnalysis->GetIndex();
	mpcBodies = mpcIndex->GetBodies();
	mcLines.Init();
	Start();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		mpsBody = mpcBodies->GetBody(i);
		if (pcAnalysis->IsAnalysedBody(mpsBody))
		{
			InspectBody();
		}
	}
	Stop();
	mcLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Before the bodies, for a check's own tables.
//
//////////////////////////////////////////////////////////////////////////
void CBodyInspection::Start(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// After the bodies.
//
//////////////////////////////////////////////////////////////////////////
void CBodyInspection::Stop(void)
{
}

