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
#ifndef __LOCK_CONSISTENCY_H__
#define __LOCK_CONSISTENCY_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "Inspection.h"
#include "ThreadModel.h"


#define LOCK_CONSISTENCY_MAX_HELD	4		//The locks an access is known to be under; more are left out.


//A read or write of a field in a function: its place, the function's threads, and the locks held there.
struct SLockConsistencyAccess
{
	int32	iField;
	int32	iFunction;
	uint32	uiFile;
	int32	iLine;
	int32	iColumn;
	bool	bWrite;
	int32	iHeld;
	int32	aiHeld[LOCK_CONSISTENCY_MAX_HELD];
};


typedef CArrayTemplate<SLockConsistencyAccess>	CArrayLockConsistencyAccesses;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A field used on two threads, written on at least one, with no lock held at both (RacerD's rule; CommonLibraries'
//ThreadSafetyPlan.txt step 26, the IDE's F6: CIDECodeModel::mcProjectFiles filled on the window's thread and read on
//the edits thread), if its class means to be used by threads (RacerD's too): it or a base has a lock field, or a use is
//under a lock.  Not if one of them is made where the other's thread is quiet (CThreadModel's order, step 27): before it
//is started, or after it is waited for and before it is given work again.  The threads are CThreadModel's; the locks a CMutex's, CSpinLock's or CRecursiveLock's field between its
//Lock (or LockShared) and its Unlock in the same function (an Unlock leaving early, another after it, doesn't end it).
//A field whose uses are all on one thread is reported, Engler's N of M, if it is used under a lock in 3 places or more
//and without one in a third as many or fewer.  A field is written where it is assigned, or is the object of a call
//through . (not ->, which changes what it points to) whose name doesn't start as a getter's (Get, Num, Is...): the
//index can't tell a member function that changes its object.  Init, Kill, constructors and destructors are left out (no
//thread runs yet), as are the locks and the thread objects themselves.  Reported at the field's declaration, so a field
//kept safe in a way the check doesn't see (an object handed over, a loop) is suppressed there, saying why.
class CLockConsistency : public CInspection
{
protected:
	CArrayLockConsistencyAccesses	masAccesses;	//In order of field.
	CArrayInt						maiLocks;		//Each symbol: 1 for a lock field or a lock class.
	CArrayInt						maiLocking;		//Each class: 1 if it has a lock field.

public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			FindLocks(CCPPIndex* pcIndex);
	void			AddLockClass(CCPPIndex* pcIndex, int32 iClass);
	void			GatherAccesses(CCPPIndex* pcIndex, CThreadModel* pcModel);
	int				FindLockCall(CCPPIndex* pcIndex, CThreadModel* pcModel, int32 iCalled);
	bool			IsEarlyUnlock(CCPPIndex* pcIndex, CThreadModel* pcModel, size uiReference, int32 iObject);
	bool			IsAccessed(CCPPIndex* pcIndex, CThreadModel* pcModel, CCPPIndexSymbol* pcField, int32 iField, int32 iFunction);
	bool			IsWrite(CCPPIndex* pcIndex, CThreadModel* pcModel, size uiReference);
	void			InspectField(CAnalysis* pcAnalysis, CThreadModel* pcModel, size uiFirst, size uiEnd);
	bool			IsLocked(CCPPIndex* pcIndex, size uiFirst, size uiEnd);
	bool			IsLockingClass(CCPPIndex* pcIndex, int32 iClass);
	int32			FindFieldClass(CCPPIndex* pcIndex, CCPPIndexSymbol* pcField);
	bool			ShareLock(SLockConsistencyAccess* psLeft, SLockConsistencyAccess* psRight);
	bool			IsOrdered(CThreadModel* pcModel, SLockConsistencyAccess* psLeft, int32 iLeftThread, SLockConsistencyAccess* psRight, int32 iRightThread);
	void			ReportRace(CAnalysis* pcAnalysis, CThreadModel* pcModel, SLockConsistencyAccess* psWrite, int32 iWriteThread, SLockConsistencyAccess* psOther, int32 iOtherThread);
	void			ReportUnlocked(CAnalysis* pcAnalysis, CThreadModel* pcModel, size uiFirst, size uiEnd);
	void			AppendAccess(CCPPIndex* pcIndex, SLockConsistencyAccess* psAccess, CChars* pszDest);
	bool			Report(CAnalysis* pcAnalysis, int32 iField, CChars* pszMessage);
};


#endif // __LOCK_CONSISTENCY_H__

