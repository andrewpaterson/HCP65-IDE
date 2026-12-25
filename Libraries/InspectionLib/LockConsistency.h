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
#include "BaseLib/HashMapString.h"
#include "BaseLib/HashMapPrimitiveTemplate.h"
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
	int64	iHeldSet;		//A bit for each lock held there, those held on entry to the function too (HeldSet).
	int32	iHeld;
	int32	aiHeld[LOCK_CONSISTENCY_MAX_HELD];
};


//A call made while locks are held, for the waits under a lock (step 28).
struct SLockConsistencyHeldCall
{
	int32	iFunction;
	uint32	uiFile;
	int32	iLine;
	int32	iColumn;
	int32	iHeld;
	int32	aiHeld[LOCK_CONSISTENCY_MAX_HELD];
};


//A Lock of a lock field: the function and its place.
struct SLockConsistencyLockSite
{
	int32	iLock;
	int32	iFunction;
	uint32	uiFile;
	int32	iLine;
};


//A guard declared in a function: the lock it holds, from its declaration to the end of its block.
struct SLockConsistencyGuard
{
	int32	iFunction;
	uint32	uiFile;
	int32	iLine;
	int32	iColumn;
	int32	iLastLine;		//Its declaration's last token's, which what it is handed is before (FindHandedLock).
	int32	iLastColumn;
	int32	iEndLine;		//Its block's last statement's last token's.
	int32	iEndColumn;
	int32	iLock;			//LOCK_CONSISTENCY_HANDED until the lock it is handed is found, -1 if none is.
};


typedef CArrayTemplate<SLockConsistencyAccess>		CArrayLockConsistencyAccesses;
typedef CArrayTemplate<SLockConsistencyHeldCall>	CArrayLockConsistencyHeldCalls;
typedef CArrayTemplate<SLockConsistencyLockSite>	CArrayLockConsistencyLockSites;
typedef CArrayTemplate<SLockConsistencyGuard>		CArrayLockConsistencyGuards;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A field used on two threads, written on at least one, with no lock held at both (RacerD's rule;
//CIDECodeModel::mcProjectFiles was one, filled on the window's thread and read on the edits thread), if its class means
//to be used by threads (RacerD's too): it or a base has a lock field, or a use is under a lock.  Not if one of them is
//made where the other's thread is quiet (CThreadModel's order): before it is started, or after it is waited for and
//before it is given work again.  The threads are CThreadModel's; the locks a CMutex's, CSpinLock's or CRecursiveLock's
//field (or a typedef's of one, AddLockTypedefs) between its Lock (or LockShared) and its Unlock in the same function (an Unlock leaving early, another after
//it, doesn't end it).  A class's own Lock that takes its lock field is the field's (FindWrappers); an object whose
//destructor lets a lock go holds it from where it is declared to the end of its block, written by a macro or not
//(FindGuards: CObjectsGuard, OBJECTS_WRITE's), and one that lets go of the lock a member points to holds the one it is
//handed (CUnknownsGuard); a macro named ..._LOCK that comes to nothing as the index reads it is a lock of its own
//(LIBC65_LOCK, without threads); one named ..._INSIDE that complains if the thread hasn't the lock says it has it
//(FindLockStated, OBJECTS_INSIDE); and a function is under the locks every call of it is made under (FindEntries), as
//RacerD's are, the tests' calls aside.
//A field whose uses are all on one thread is reported, Engler's N of M, if it is used under a lock in 3 places or more
//and without one in a third as many or fewer.  A field is written where it is assigned, or is the object of a call
//through . (not ->, which changes what it points to) whose name doesn't start as a getter's (Get, Num, Is...): the
//index can't tell a member function that changes its object.  A call of a class with a lock field of its own, or of a
//condition variable, isn't one, unless it is its Init or Kill: it locks itself, and its fields are looked at as its
//own (LocksItself).  Init, Kill, Class, constructors and destructors are left
//out (no thread runs yet), and what only they call, as are the locks and the thread objects themselves.  Reported at
//the field's declaration, so a field kept safe in a way the check doesn't see (an object handed over, a loop) is
//suppressed there, saying why.
//Also a wait for a thread made while holding a lock a function on that thread takes (step 28): the job blocks on the
//lock and the wait never ends.  The wait is a call made under the lock that waits, or calls a function that does
//(Wait, Join, a THREAD_WAITS function); reported at the call, with the path to the wait and where the thread takes the
//lock.  A lock is its field, so two objects of a class are one lock; a condition variable's Wait releases its lock.
class CLockConsistency : public CInspection
{
protected:
	CArrayLockConsistencyAccesses	masAccesses;	//In order of field.
	CArrayInt						maiLocks;		//Each symbol: 1 for a lock field or a lock class.
	CArrayInt						maiLocking;		//Each class: 1 if it has a lock field.
	CArrayLockConsistencyHeldCalls	masHeldCalls;	//The calls made under a lock, in order of function and place.
	CArrayLockConsistencyLockSites	masLockSites;	//Each Lock of a lock field.
	CArrayInt64						maiReachWaits;	//The threads each function waits for, itself or in a function it calls.
	CArrayInt						maiWrapped;		//Each function: the lock field its class's own Lock or Unlock is of, else -1.
	CArrayInt						maiGuards;		//Each class: the lock its destructor lets go, or LOCK_CONSISTENCY_HANDED, else -1.
	CArrayLockConsistencyGuards		masGuards;		//The guards declared, in order of function and place.
	CArrayInt						maiHeldLocks;	//The locks held anywhere, each one's place its bit in a set.
	CArrayInt64						maiEntry;		//Each function: the set of locks every call of it is made under.

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			FindLocks(CCPPIndex* pcIndex);
	void			AddLockClass(CCPPIndex* pcIndex, int32 iClass);
	bool			AddLockTypedefs(CCPPIndex* pcIndex);
	void			AddLockLines(CCPPIndex* pcIndex, ECPPUsageType eUsage, CHashMapLongTemplate<int32>* pcDest);
	void			AddUsageLines(CCPPIndex* pcIndex, int32 iSymbol, ECPPUsageType eUsage, CHashMapLongTemplate<int32>* pcDest);
	bool			IsDeclaredOnLockLine(CCPPIndexSymbol* pcSymbol, CHashMapLongTemplate<int32>* pcLines);
	void			GatherAccesses(CCPPIndex* pcIndex, CThreadModel* pcModel);
	void			FindWrappers(CCPPIndex* pcIndex, CThreadModel* pcModel);
	void			FindGuards(CCPPIndex* pcIndex, CThreadModel* pcModel);
	void			FindGuardBody(CCPPIndex* pcIndex, SCPPIndexBody* psBody, CHashMapString<int32>* pcReleasers);
	int32			FindReleased(CCPPIndex* pcIndex, SCPPIndexBody* psBody, int32 iClass, int32 iToken);
	void			FindGuardPlaces(CCPPIndex* pcIndex, CThreadModel* pcModel);
	void			FindAskers(CCPPIndex* pcIndex, CThreadModel* pcModel, CHashMapString<int32>* pcDest);
	int32			FindLockStated(CCPPIndex* pcIndex, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, CHashMapString<int32>* pcAskers, CHashMapLongTemplate<int32>* pcInside);
	void			FindMacroLines(CCPPIndex* pcIndex, const char* szEnd, CHashMapLongTemplate<int32>* pcDest);
	int32			FindGuardDeclared(CCPPIndex* pcIndex, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, CHashMapString<int32>* pcClasses, CHashMapLongTemplate<int32>* pcMacros);
	void			AddGuard(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, int32 iFunction, int32 iLock);
	int32			FindHandedLock(CThreadModel* pcModel, size uiReference, SLockConsistencyGuard* psGuard);
	int32			CopyHeld(CArrayInt* paiHeld, SThreadModelReference* psReference, size uiFirstGuard, size uiEndGuard, int32* paiDest);
	bool			LocksItself(CCPPIndex* pcIndex, CThreadModel* pcModel, CCPPIndexSymbol* pcCalled);
	bool			IsReleaser(CCPPIndex* pcIndex, int32 iFunction);
	void			FindEntries(CCPPIndex* pcIndex, CThreadModel* pcModel);
	int				CompareCallPlaces(SLockConsistencyHeldCall* psHeld, SThreadModelCall* psCall);
	int64			HeldSet(int32* paiHeld, int32 iHeld);
	int				FindLockCall(CCPPIndex* pcIndex, CThreadModel* pcModel, size uiReference, int32* piObject);
	int				FindLockName(CCPPIndex* pcIndex, int32 iFunction);
	bool			IsBeforeThreads(CCPPIndex* pcIndex, int32 iFunction);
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
	void			FindReachWaits(CCPPIndex* pcIndex, CThreadModel* pcModel);
	int64			FindCallWaits(CThreadModel* pcModel, SLockConsistencyHeldCall* psCall, int64 iOwnWaits);
	void			InspectHeldCalls(CAnalysis* pcAnalysis, CThreadModel* pcModel);
	void			ReportHeldWait(CAnalysis* pcAnalysis, CThreadModel* pcModel, SLockConsistencyHeldCall* psCall, int32 iLock, int32 iThread, SLockConsistencyLockSite* psSite);
};


#endif // __LOCK_CONSISTENCY_H__

