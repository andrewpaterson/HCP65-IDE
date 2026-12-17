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
#ifndef __BODY_INSPECTION_H__
#define __BODY_INSPECTION_H__
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"
#include "SourceLines.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//Each analysed function body, tests' left out (CAnalysis::IsAnalysedBody), for the checks of one body at a time
//(HouseCalls, ByValueParameter): its walk, and the index, its bodies and the source's lines set up around it.
class CBodyInspection : public CInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CCPPIndex*			mpcIndex;
	CCPPIndexBodies*	mpcBodies;
	CSourceLines		mcLines;
	SCPPIndexBody*		mpsBody;

public:
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	virtual void	Start(void);
	virtual void	Stop(void);
	virtual void	InspectBody(void) = 0;
};


#endif // __BODY_INSPECTION_H__

