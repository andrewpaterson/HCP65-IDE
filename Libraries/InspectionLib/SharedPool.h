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
#ifndef __SHARED_POOL_H__
#define __SHARED_POOL_H__
#include "BaseLib/Chars.h"
#include "Inspection.h"
#include "ThreadModel.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A pool waited for from two threads: a Wait waits for every job the pool has, so each thread waits for the other's
//jobs too (Sculpt's gcSculptJobs, given to the page and the baker).  Reported at the pool's THREAD_ROLE
//declaration with a path to a wait from each of two of the threads (CThreadModel's).  A pool whose waits never
//overlap is a finding to suppress with the reason.
class CSharedPool : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			Report(CAnalysis* pcAnalysis, CThreadModel* pcModel, int32 iPool, int64 iWaiting);
	void			AppendWaiter(CThreadModel* pcModel, int32 iPool, int32 iThread, CChars* pszDest);
};


#endif // __SHARED_POOL_H__

