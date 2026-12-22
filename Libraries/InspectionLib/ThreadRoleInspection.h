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
#ifndef __THREAD_ROLE_INSPECTION_H__
#define __THREAD_ROLE_INSPECTION_H__
#include "BaseLib/Chars.h"
#include "Inspection.h"
#include "ThreadModel.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A job that waits for its own thread's jobs, itself among them, so never finishes (as a completion job once waited
//for the edits thread).  The threads are CThreadModel's: a path of calls from a function started on a thread to a
//wait for that thread is reported once a start, shortest first, at the call into the first function of the path the
//thread doesn't have to itself (where the job leaves its own code), with the path written out.  Also a
//BaseLib/ThreadRole.h mark that marks nothing (in a function's body, or before no declaration), and a function whose
//THREAD_ON marks leave out a thread it runs on.
class CThreadRoleInspection : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			ReportWaits(CAnalysis* pcAnalysis, CThreadModel* pcModel);
	void			ReportWait(CAnalysis* pcAnalysis, CThreadModel* pcModel, int32 iFunction, int32 iThread);
	void			ReportMarks(CAnalysis* pcAnalysis);
	void			ReportOn(CAnalysis* pcAnalysis, CThreadModel* pcModel);
	void			ReportOn(CAnalysis* pcAnalysis, CThreadModel* pcModel, int32 iFunction, int32 iThread);
};


#endif // __THREAD_ROLE_INSPECTION_H__

