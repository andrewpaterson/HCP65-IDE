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
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "LockConsistency.h"


//The lock classes by name.
static const char* gaszLockConsistencyClasses[] =
{
	"CMutex",
	"CSharedMutex",
	"CSpinLock",
	"CRecursiveLock",
};


//The starts of the names of member functions taken to leave their object as it is.
static const char* gaszLockConsistencyReads[] =
{
	"Get",
	"Num",
	"Is",
	"Has",
	"Find",
	"Contains",
	"Text",
	"Length",
	"Count",
	"Equals",
	"Compare",
	"StartsWith",
	"EndsWith",
	"Print",
	"Dump",
};


#define LOCK_CONSISTENCY_FIELD	1	//maiLocks: a lock field or variable.
#define LOCK_CONSISTENCY_CLASS	2	//maiLocks: a lock class.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareLockConsistencyAccesses(const void* pvLeft, const void* pvRight)
{
	SLockConsistencyAccess*	psLeft;
	SLockConsistencyAccess*	psRight;

	psLeft = (SLockConsistencyAccess*)pvLeft;
	psRight = (SLockConsistencyAccess*)pvRight;
	if (psLeft->iField != psRight->iField)
	{
		return (psLeft->iField < psRight->iField) ? -1 : 1;
	}
	return CAnalysis::CompareStructPlaces(psLeft, psRight);
}


//////////////////////////////////////////////////////////////////////////
//
// The name (from szKey's uiName to uiOpen) starts with one of the names.
//
//////////////////////////////////////////////////////////////////////////
static bool StartsWithLockConsistencyName(const char* szKey, size uiName, size uiOpen, const char** paszNames, size uiNames)
{
	size	i;
	size	uiLength;

	for (i = 0; i < uiNames; i++)
	{
		uiLength = strlen(paszNames[i]);
		if ((uiOpen - uiName >= uiLength) && (strncmp(&szKey[uiName], paszNames[i], uiLength) == 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLockConsistency::GetName(void)
{
	return "LockConsistency";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLockConsistency::GetFinds(void)
{
	return "A field used on two threads, written on at least one, with no lock (a [`CMutex`], [`CSharedMutex`], "
		"[`CSpinLock`] or [`CRecursiveLock`] field, between its Lock and Unlock) held at both, naming both "
		"places; only a field of a class that has a lock field, or that is used under a lock somewhere.  Not "
		"when one of the two is made where the other thread is quiet: before it is started, or after it is "
		"waited for and before it is given work again, as in a pause.  A field used on one thread, under a lock "
		"in three places or more and without it in a third as many or fewer, is reported too.  Not in Init, "
		"Kill, constructors or destructors.  Also a wait for a thread made while holding a lock a job on that "
		"thread takes, with the path to the wait: if the job is waiting for the lock, neither ever ends.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLockConsistency::GetDo(void)
{
	return "Hold one lock over both, or release the lock before the wait.  If an order the check doesn't see keeps "
		"them apart, keep the finding out, saying why.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CLockConsistency::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The locks found, every field's accesses gathered with the locks held,
// and each field's accesses inspected; then the calls made under a lock
// for a wait (step 28).
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*		pcIndex;
	CThreadModel	cModel;
	size			uiFirst;
	size			uiEnd;

	pcIndex = pcAnalysis->GetIndex();
	cModel.Init(pcIndex);
	cModel.Build();
	maiLocks.Init();
	maiLocking.Init();
	masAccesses.Init();
	masHeldCalls.Init();
	masLockSites.Init();
	maiReachWaits.Init();
	FindLocks(pcIndex);
	GatherAccesses(pcIndex, &cModel);
	masAccesses.QuickSort(CompareLockConsistencyAccesses);
	for (uiFirst = 0; uiFirst < masAccesses.NumElements(); uiFirst = uiEnd)
	{
		for (uiEnd = uiFirst + 1; (uiEnd < masAccesses.NumElements()) && (masAccesses.Get(uiEnd)->iField == masAccesses.Get(uiFirst)->iField); uiEnd++)
		{
		}
		InspectField(pcAnalysis, &cModel, uiFirst, uiEnd);
	}
	FindReachWaits(pcIndex, &cModel);
	InspectHeldCalls(pcAnalysis, &cModel);
	maiReachWaits.Kill();
	masLockSites.Kill();
	masHeldCalls.Kill();
	masAccesses.Kill();
	maiLocking.Kill();
	maiLocks.Kill();
	cModel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The lock classes, and the fields and variables declared on a line that
// names one as their type.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::FindLocks(CCPPIndex* pcIndex)
{
	CHashMapLongTemplate<int32>	cLines;
	CCPPIndexSymbol*			pcSymbol;
	SCPPIndexLocation*			psLocation;
	size						i;
	size						j;
	int32						iOne;
	int64						iKey;
	int32						iClass;

	maiLocks.Resize(pcIndex->NumSymbols());
	maiLocks.SetArrayValues(0);
	maiLocking.Resize(pcIndex->NumSymbols());
	maiLocking.SetArrayValues(0);
	for (i = 0; i < sizeof(gaszLockConsistencyClasses) / sizeof(gaszLockConsistencyClasses[0]); i++)
	{
		AddLockClass(pcIndex, pcIndex->FindSymbolIndex(gaszLockConsistencyClasses[i]));
	}

	cLines.Init();
	iOne = 1;
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		if (maiLocks.GetValue(i) != LOCK_CONSISTENCY_CLASS)
		{
			continue;
		}
		pcSymbol = pcIndex->GetSymbol(i);
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole == CPPIR_Reference) && ((psLocation->uiUsage == CPPUT_Field) || (psLocation->uiUsage == CPPUT_Global)))
			{
				iKey = (((int64)psLocation->uiFile) << 32) | (uint32)psLocation->iLine;
				cLines.Put(iKey, &iOne);
			}
		}
	}
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if ((pcSymbol->meKind != CPPSK_Field) && (pcSymbol->meKind != CPPSK_Variable))
		{
			continue;
		}
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			iKey = (((int64)psLocation->uiFile) << 32) | (uint32)psLocation->iLine;
			if (((psLocation->uiRole == CPPIR_Declaration) || (psLocation->uiRole == CPPIR_Definition)) && (cLines.Get(iKey) != NULL))
			{
				maiLocks.SetValue(i, LOCK_CONSISTENCY_FIELD);
				iClass = FindFieldClass(pcIndex, pcSymbol);
				if (iClass >= 0)
				{
					maiLocking.SetValue(iClass, 1);
				}
				break;
			}
		}
	}
	cLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::AddLockClass(CCPPIndex* pcIndex, int32 iClass)
{
	CCPPIndexSymbol*	pcClass;
	size				i;

	if ((iClass < 0) || (maiLocks.GetValue(iClass) == LOCK_CONSISTENCY_CLASS))
	{
		return;
	}
	pcClass = pcIndex->GetSymbol(iClass);
	if (!IsCPPClassKind(pcClass->meKind))
	{
		return;
	}
	maiLocks.SetValue(iClass, LOCK_CONSISTENCY_CLASS);
	for (i = 0; i < pcClass->maiDerived.NumElements(); i++)
	{
		AddLockClass(pcIndex, pcClass->maiDerived.GetValue(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each function's references in order: a lock's Lock adds it to those
// held (and is kept as a place the lock is taken), its Unlock takes it
// away, and each field read or written, and each other call, is kept with
// the locks held there.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::GatherAccesses(CCPPIndex* pcIndex, CThreadModel* pcModel)
{
	SThreadModelReference*		psReference;
	SLockConsistencyAccess*		psAccess;
	SLockConsistencyHeldCall*	psCall;
	SLockConsistencyLockSite*	psSite;
	CCPPIndexSymbol*			pcSymbol;
	CArrayInt					aiHeld;
	size					i;
	size					j;
	int32					iContainer;
	int						iLock;
	int32					iObject;

	aiHeld.Init();
	iContainer = -1;
	for (i = 0; i < pcModel->NumReferences(); i++)
	{
		psReference = pcModel->GetReference(i);
		if (psReference->iContainer != iContainer)
		{
			iContainer = psReference->iContainer;
			aiHeld.ReInit();
		}
		pcSymbol = pcIndex->GetSymbol(psReference->iSymbol);
		if ((psReference->uiUsage == CPPUT_Call) && IsCPPFunctionKind(pcSymbol->meKind))
		{
			iLock = FindLockCall(pcIndex, pcModel, psReference->iSymbol);
			if (iLock != 0)
			{
				iObject = pcModel->FindObjectBefore(i);
				if ((iObject >= 0) && (maiLocks.GetValue(iObject) == LOCK_CONSISTENCY_FIELD))
				{
					if (iLock > 0)
					{
						aiHeld.AddIfUnique(iObject);
						psSite = masLockSites.Add();
						psSite->iLock = iObject;
						psSite->iFunction = iContainer;
						psSite->uiFile = psReference->uiFile;
						psSite->iLine = psReference->iLine;
					}
					else if ((aiHeld.Find(iObject) != ARRAY_ELEMENT_NOT_FOUND) && !IsEarlyUnlock(pcIndex, pcModel, i, iObject))
					{
						aiHeld.RemoveAt(aiHeld.Find(iObject));
					}
				}
			}
			else if (aiHeld.NumElements() > 0)
			{
				psCall = masHeldCalls.Add();
				psCall->iFunction = iContainer;
				psCall->uiFile = psReference->uiFile;
				psCall->iLine = psReference->iLine;
				psCall->iColumn = psReference->iColumn;
				psCall->iHeld = 0;
				for (j = 0; (j < aiHeld.NumElements()) && (j < LOCK_CONSISTENCY_MAX_HELD); j++)
				{
					psCall->aiHeld[j] = aiHeld.GetValue(j);
					psCall->iHeld++;
				}
			}
			continue;
		}
		if (((psReference->uiUsage != CPPUT_Read) && (psReference->uiUsage != CPPUT_Write)) || !IsAccessed(pcIndex, pcModel, pcSymbol, psReference->iSymbol, iContainer))
		{
			continue;
		}
		psAccess = masAccesses.Add();
		psAccess->iField = psReference->iSymbol;
		psAccess->iFunction = iContainer;
		psAccess->uiFile = psReference->uiFile;
		psAccess->iLine = psReference->iLine;
		psAccess->iColumn = psReference->iColumn;
		psAccess->bWrite = IsWrite(pcIndex, pcModel, i);
		psAccess->iHeld = 0;
		for (j = 0; (j < aiHeld.NumElements()) && (j < LOCK_CONSISTENCY_MAX_HELD); j++)
		{
			psAccess->aiHeld[j] = aiHeld.GetValue(j);
			psAccess->iHeld++;
		}
	}
	aiHeld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An Unlock the function's next Lock or Unlock of the same lock is an
// Unlock again: one leaving early (unlock, then return) in a branch, so
// the code after the branch is still under the lock.
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::IsEarlyUnlock(CCPPIndex* pcIndex, CThreadModel* pcModel, size uiReference, int32 iObject)
{
	SThreadModelReference*	psUnlock;
	SThreadModelReference*	psReference;
	size					i;
	int						iLock;

	psUnlock = pcModel->GetReference(uiReference);
	for (i = uiReference + 1; i < pcModel->NumReferences(); i++)
	{
		psReference = pcModel->GetReference(i);
		if (psReference->iContainer != psUnlock->iContainer)
		{
			return false;
		}
		if ((psReference->uiUsage != CPPUT_Call) || !IsCPPFunctionKind(pcIndex->GetSymbol(psReference->iSymbol)->meKind))
		{
			continue;
		}
		iLock = FindLockCall(pcIndex, pcModel, psReference->iSymbol);
		if ((iLock != 0) && (pcModel->FindObjectBefore(i) == iObject))
		{
			return iLock < 0;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// 1 for a lock class's Lock or LockShared, -1 for its Unlock or
// UnlockShared, 0 for anything else.
//
//////////////////////////////////////////////////////////////////////////
int CLockConsistency::FindLockCall(CCPPIndex* pcIndex, CThreadModel* pcModel, int32 iCalled)
{
	CCPPIndexSymbol*	pcCalled;
	const char*			szKey;
	size				uiName;
	size				uiOpen;
	int32				iClass;
	int					iLock;

	pcCalled = pcIndex->GetSymbol(iCalled);
	szKey = pcCalled->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	if (((uiOpen - uiName == 4) && (strncmp(&szKey[uiName], "Lock", 4) == 0)) || ((uiOpen - uiName == 10) && (strncmp(&szKey[uiName], "LockShared", 10) == 0)))
	{
		iLock = 1;
	}
	else if (((uiOpen - uiName == 6) && (strncmp(&szKey[uiName], "Unlock", 6) == 0)) || ((uiOpen - uiName == 12) && (strncmp(&szKey[uiName], "UnlockShared", 12) == 0)))
	{
		iLock = -1;
	}
	else
	{
		return 0;
	}
	iClass = pcModel->FindClassOf(pcCalled);
	return ((iClass >= 0) && (maiLocks.GetValue(iClass) == LOCK_CONSISTENCY_CLASS)) ? iLock : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A field's use counts unless the field is a lock or a thread object or
// pool pointer (their own functions are safe), or the function is an Init,
// a Kill, a constructor or a destructor (no thread runs yet).
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::IsAccessed(CCPPIndex* pcIndex, CThreadModel* pcModel, CCPPIndexSymbol* pcField, int32 iField, int32 iFunction)
{
	const char*	szKey;
	size		uiName;
	size		uiOpen;
	size		uiClass;

	if ((pcField->meKind != CPPSK_Field) || (maiLocks.GetValue(iField) != 0) || pcModel->IsSlot(iField))
	{
		return false;
	}
	szKey = pcIndex->GetSymbol(iFunction)->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	if (((uiOpen - uiName >= 4) && ((strncmp(&szKey[uiName], "Init", 4) == 0) || (strncmp(&szKey[uiName], "Kill", 4) == 0))) || (szKey[uiName] == '~'))
	{
		return false;
	}
	if (uiName >= 2)
	{
		//A constructor: the name is the class's own, the last part of the key before ::.
		for (uiClass = uiName - 2; (uiClass > 0) && (szKey[uiClass - 1] != ':'); uiClass--)
		{
		}
		if ((uiName - 2 - uiClass == uiOpen - uiName) && (strncmp(&szKey[uiClass], &szKey[uiName], uiOpen - uiName) == 0))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The field is assigned, or is the object of a call (. right after it)
// whose name doesn't start as a getter's.  A call through a pointer (->)
// changes what it points to, not the field.
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::IsWrite(CCPPIndex* pcIndex, CThreadModel* pcModel, size uiReference)
{
	SThreadModelReference*	psField;
	SThreadModelReference*	psCall;
	CCPPIndexSymbol*		pcCalled;
	const char*				szKey;
	size					uiName;
	size					uiOpen;
	int32					iEnd;

	psField = pcModel->GetReference(uiReference);
	if (psField->uiUsage == CPPUT_Write)
	{
		return true;
	}
	if (uiReference + 1 >= pcModel->NumReferences())
	{
		return false;
	}
	psCall = pcModel->GetReference(uiReference + 1);
	iEnd = psField->iColumn + psField->iLength;
	if ((psCall->iContainer != psField->iContainer) || (psCall->uiFile != psField->uiFile) || (psCall->iLine != psField->iLine) || (psCall->uiUsage != CPPUT_Call) || (psCall->iColumn != iEnd + 1))
	{
		return false;
	}
	pcCalled = pcIndex->GetSymbol(psCall->iSymbol);
	szKey = pcCalled->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	return !StartsWithLockConsistencyName(szKey, uiName, uiOpen, gaszLockConsistencyReads, sizeof(gaszLockConsistencyReads) / sizeof(gaszLockConsistencyReads[0]));
}


//////////////////////////////////////////////////////////////////////////
//
// A write on one thread and a use on another with no lock held at both,
// neither made where the other's thread is quiet, is reported, the first
// such pair; else, a field whose uses are all on one thread may be
// reported for a lock left out (N of M).
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::InspectField(CAnalysis* pcAnalysis, CThreadModel* pcModel, size uiFirst, size uiEnd)
{
	SLockConsistencyAccess*	psWrite;
	SLockConsistencyAccess*	psOther;
	size					i;
	size					j;
	int64					iWriteThreads;
	int64					iOtherThreads;
	int64					iAll;
	int32					iWriteThread;
	int32					iOtherThread;
	int32					iThreads;

	iAll = 0;
	for (i = uiFirst; i < uiEnd; i++)
	{
		iAll |= pcModel->GetThreads(masAccesses.Get(i)->iFunction);
	}
	iThreads = 0;
	for (iWriteThread = 0; iWriteThread < (int32)pcModel->NumThreads(); iWriteThread++)
	{
		if (iAll & CThreadModel::ThreadBit(iWriteThread))
		{
			iThreads++;
		}
	}
	if (iThreads <= 1)
	{
		ReportUnlocked(pcAnalysis, pcModel, uiFirst, uiEnd);
		return;
	}
	if (!IsLocked(pcAnalysis->GetIndex(), uiFirst, uiEnd))
	{
		return;
	}

	for (i = uiFirst; i < uiEnd; i++)
	{
		psWrite = masAccesses.Get(i);
		if (!psWrite->bWrite)
		{
			continue;
		}
		iWriteThreads = pcModel->GetThreads(psWrite->iFunction);
		for (j = uiFirst; j < uiEnd; j++)
		{
			psOther = masAccesses.Get(j);
			if (ShareLock(psWrite, psOther))
			{
				continue;
			}
			iOtherThreads = pcModel->GetThreads(psOther->iFunction);
			for (iWriteThread = 0; iWriteThread < (int32)pcModel->NumThreads(); iWriteThread++)
			{
				if (!(iWriteThreads & CThreadModel::ThreadBit(iWriteThread)))
				{
					continue;
				}
				for (iOtherThread = 0; iOtherThread < (int32)pcModel->NumThreads(); iOtherThread++)
				{
					if ((iOtherThread != iWriteThread) && (iOtherThreads & CThreadModel::ThreadBit(iOtherThread)) && !IsOrdered(pcModel, psWrite, iWriteThread, psOther, iOtherThread))
					{
						ReportRace(pcAnalysis, pcModel, psWrite, iWriteThread, psOther, iOtherThread);
						return;
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One access is made where the other's thread is quiet (not started, or
// waited for and not given work since: CThreadModel's order), so they
// can't meet.
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::IsOrdered(CThreadModel* pcModel, SLockConsistencyAccess* psLeft, int32 iLeftThread, SLockConsistencyAccess* psRight, int32 iRightThread)
{
	if (pcModel->GetQuietAt(psLeft->iFunction, iLeftThread, psLeft->uiFile, psLeft->iLine, psLeft->iColumn) & CThreadModel::ThreadBit(iRightThread))
	{
		return true;
	}
	return (pcModel->GetQuietAt(psRight->iFunction, iRightThread, psRight->uiFile, psRight->iLine, psRight->iColumn) & CThreadModel::ThreadBit(iLeftThread)) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the field's class means to be used by threads, as RacerD asks:
// it, or a class it derives from, has a lock field, or one of the
// field's uses is under a lock.  A global is.  A class without one (a
// question handed to a job, a parse each thread makes its own) isn't
// reported.
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::IsLocked(CCPPIndex* pcIndex, size uiFirst, size uiEnd)
{
	size	i;
	int32	iClass;

	for (i = uiFirst; i < uiEnd; i++)
	{
		if (masAccesses.Get(i)->iHeld > 0)
		{
			return true;
		}
	}
	iClass = FindFieldClass(pcIndex, pcIndex->GetSymbol(masAccesses.Get(uiFirst)->iField));
	return (iClass < 0) || IsLockingClass(pcIndex, iClass);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::IsLockingClass(CCPPIndex* pcIndex, int32 iClass)
{
	CCPPIndexSymbol*	pcClass;
	size				i;

	if (maiLocking.GetValue(iClass) != 0)
	{
		return true;
	}
	pcClass = pcIndex->GetSymbol(iClass);
	for (i = 0; i < pcClass->maiBases.NumElements(); i++)
	{
		if (IsLockingClass(pcIndex, pcClass->maiBases.GetValue(i)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A field's class, from its key (CModel::mcFiles); -1 for a variable.
//
//////////////////////////////////////////////////////////////////////////
int32 CLockConsistency::FindFieldClass(CCPPIndex* pcIndex, CCPPIndexSymbol* pcField)
{
	const char*	szKey;
	const char*	szLast;
	const char*	sz;
	CChars		szClass;
	int32		iClass;

	if (pcField->meKind != CPPSK_Field)
	{
		return -1;
	}
	szKey = pcField->mszKey.Text();
	szLast = NULL;
	for (sz = szKey; *sz != '\0'; sz++)
	{
		if ((sz[0] == ':') && (sz[1] == ':'))
		{
			szLast = sz;
		}
	}
	if (szLast == NULL)
	{
		return -1;
	}
	szClass.Init(szKey, 0, (size)(szLast - szKey));
	iClass = pcIndex->FindSymbolIndex(szClass.Text());
	szClass.Kill();
	if ((iClass >= 0) && !IsCPPClassKind(pcIndex->GetSymbol(iClass)->meKind))
	{
		return -1;
	}
	return iClass;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::ShareLock(SLockConsistencyAccess* psLeft, SLockConsistencyAccess* psRight)
{
	int32	i;
	int32	j;

	for (i = 0; i < psLeft->iHeld; i++)
	{
		for (j = 0; j < psRight->iHeld; j++)
		{
			if (psLeft->aiHeld[i] == psRight->aiHeld[j])
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// "CModel::mcFiles is written on Window, in CModel::Find() (Model.cpp:20),
// and read on Edits, in CModel::Get() (Model.cpp:30), with no lock held
// at both."
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::ReportRace(CAnalysis* pcAnalysis, CThreadModel* pcModel, SLockConsistencyAccess* psWrite, int32 iWriteThread, SLockConsistencyAccess* psOther, int32 iOtherThread)
{
	CCPPIndex*	pcIndex;
	CChars		szMessage;

	pcIndex = pcAnalysis->GetIndex();
	szMessage.Init();
	szMessage.Append(pcIndex->GetSymbol(psWrite->iField)->mszKey);
	szMessage.Append(" is written on ");
	szMessage.Append(pcModel->GetThreadName(iWriteThread));
	szMessage.Append(", in ");
	AppendAccess(pcIndex, psWrite, &szMessage);
	szMessage.Append(", and ");
	szMessage.Append(psOther->bWrite ? "written" : "read");
	szMessage.Append(" on ");
	szMessage.Append(pcModel->GetThreadName(iOtherThread));
	szMessage.Append(", in ");
	AppendAccess(pcIndex, psOther, &szMessage);
	szMessage.Append(", with no lock held at both.  Hold one lock over both, or, if an order the check doesn't see keeps them apart, suppress this saying why.");
	Report(pcAnalysis, psWrite->iField, &szMessage);
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A field used under a lock in N places and without one in M (Engler's N
// of M): reported if N is 3 or more and M a third of it or less, naming
// the lock held most and the first place without it.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::ReportUnlocked(CAnalysis* pcAnalysis, CThreadModel* pcModel, size uiFirst, size uiEnd)
{
	SLockConsistencyAccess*	psAccess;
	SLockConsistencyAccess*	psUnlocked;
	CCPPIndex*				pcIndex;
	size					i;
	size					j;
	int32					iLocked;
	int32					iUnlocked;
	int32					iLock;
	int32					iCount;
	int32					iMost;
	int32					iMostCount;
	CChars					szMessage;

	iLocked = 0;
	iUnlocked = 0;
	psUnlocked = NULL;
	for (i = uiFirst; i < uiEnd; i++)
	{
		psAccess = masAccesses.Get(i);
		if (psAccess->iHeld > 0)
		{
			iLocked++;
		}
		else
		{
			iUnlocked++;
			if (psUnlocked == NULL)
			{
				psUnlocked = psAccess;
			}
		}
	}
	if ((iLocked < 3) || (iUnlocked == 0) || (iUnlocked * 3 > iLocked))
	{
		return;
	}

	iMost = -1;
	iMostCount = 0;
	for (i = uiFirst; i < uiEnd; i++)
	{
		psAccess = masAccesses.Get(i);
		if (psAccess->iHeld == 0)
		{
			continue;
		}
		iLock = psAccess->aiHeld[0];
		iCount = 0;
		for (j = uiFirst; j < uiEnd; j++)
		{
			if ((masAccesses.Get(j)->iHeld > 0) && (masAccesses.Get(j)->aiHeld[0] == iLock))
			{
				iCount++;
			}
		}
		if (iCount > iMostCount)
		{
			iMost = iLock;
			iMostCount = iCount;
		}
	}

	pcIndex = pcAnalysis->GetIndex();
	szMessage.Init();
	szMessage.Append(pcIndex->GetSymbol(masAccesses.Get(uiFirst)->iField)->mszKey);
	szMessage.Append(" is used under ");
	szMessage.Append(pcIndex->GetSymbol(iMost)->mszKey);
	szMessage.Append(" in ");
	szMessage.Append(iLocked);
	szMessage.Append(" places and without a lock in ");
	szMessage.Append(iUnlocked);
	szMessage.Append(": ");
	AppendAccess(pcIndex, psUnlocked, &szMessage);
	if (iUnlocked > 1)
	{
		CAnalysis::AppendOtherPlaces((size)iUnlocked - 1, &szMessage);
	}
	szMessage.Append(".  Take the lock there too, or suppress this saying why it needn't be.");
	Report(pcAnalysis, masAccesses.Get(uiFirst)->iField, &szMessage);
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// "CModel::Find() (Model.cpp:20)": the function at the access's line.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::AppendAccess(CCPPIndex* pcIndex, SLockConsistencyAccess* psAccess, CChars* pszDest)
{
	CAnalysis::AppendPlace(pcIndex->GetSymbol(psAccess->iFunction)->mszKey.Text(), pcIndex->GetFileName(psAccess->uiFile), psAccess->iLine, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// At the field's declaration, if it is in a file analysed.
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::Report(CAnalysis* pcAnalysis, int32 iField, CChars* pszMessage)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcField;
	SCPPIndexLocation*	psPlace;
	const char*			szFileName;

	pcIndex = pcAnalysis->GetIndex();
	pcField = pcIndex->GetSymbol(iField);
	psPlace = CAnalysis::GetFirstPlace(pcField);
	if (psPlace == NULL)
	{
		return false;
	}
	szFileName = pcIndex->GetFileName(psPlace->uiFile);
	if (!pcAnalysis->IsAnalysed(szFileName))
	{
		return false;
	}
	pcAnalysis->AddFinding(this, szFileName, psPlace->iLine, psPlace->iColumn, pszMessage->Text());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The threads each function waits for: its own waits, and those of every
// function it calls, until nothing changes.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::FindReachWaits(CCPPIndex* pcIndex, CThreadModel* pcModel)
{
	SThreadModelCall*	psCall;
	size				i;
	int64				iCaller;
	int64				iCalled;
	bool				bChanged;

	maiReachWaits.Resize(pcIndex->NumSymbols());
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		maiReachWaits.SetValue(i, IsCPPFunctionKind(pcIndex->GetSymbol(i)->meKind) ? pcModel->GetWaitThreads((int32)i) : 0);
	}
	do
	{
		bChanged = false;
		for (i = 0; i < pcModel->NumCalls(); i++)
		{
			psCall = pcModel->GetCall(i);
			iCaller = maiReachWaits.GetValue(psCall->iCaller);
			iCalled = maiReachWaits.GetValue(psCall->iCalled);
			if ((iCaller | iCalled) != iCaller)
			{
				maiReachWaits.SetValue(psCall->iCaller, iCaller | iCalled);
				bChanged = true;
			}
		}
	}
	while (bChanged);
}


//////////////////////////////////////////////////////////////////////////
//
// The threads a call waits for: iOwnWaits, those of the waits at its
// place (Wait, Join, a THREAD_WAITS function), and those its functions (a
// virtual's overrides too) wait for.
//
//////////////////////////////////////////////////////////////////////////
int64 CLockConsistency::FindCallWaits(CThreadModel* pcModel, SLockConsistencyHeldCall* psCall, int64 iOwnWaits)
{
	SThreadModelCall*	psModelCall;
	size				i;
	size				uiEnd;
	int64				iWaits;

	iWaits = iOwnWaits;
	uiEnd = pcModel->EndCall(psCall->iFunction);
	for (i = pcModel->FirstCall(psCall->iFunction); i < uiEnd; i++)
	{
		psModelCall = pcModel->GetCall(i);
		if ((psModelCall->uiFile == psCall->uiFile) && (psModelCall->iLine == psCall->iLine) && (psModelCall->iColumn == psCall->iColumn))
		{
			iWaits |= maiReachWaits.GetValue(psModelCall->iCalled);
		}
	}
	return iWaits;
}


//////////////////////////////////////////////////////////////////////////
//
// Each call made under a lock that waits for a thread a function on
// which takes the lock: reported once, for its first such lock and
// thread.  Not a wait for the only thread the function runs on, which
// ThreadRole reports.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::InspectHeldCalls(CAnalysis* pcAnalysis, CThreadModel* pcModel)
{
	SLockConsistencyHeldCall*	psCall;
	SLockConsistencyLockSite*	psSite;
	SThreadModelPlace*			psWait;
	size						i;
	size						k;
	int32						j;
	int32						iThread;
	int64						iOwnWaits;
	int64						iWaits;
	bool						bReported;

	for (i = 0; i < masHeldCalls.NumElements(); i++)
	{
		psCall = masHeldCalls.Get(i);
		iOwnWaits = 0;
		for (k = 0; k < pcModel->NumWaits(); k++)
		{
			psWait = pcModel->GetWait(k);
			if ((psWait->iContainer == psCall->iFunction) && (psWait->uiFile == psCall->uiFile) && (psWait->iLine == psCall->iLine) && (psWait->iColumn == psCall->iColumn))
			{
				iOwnWaits |= CThreadModel::ThreadBit(psWait->iThread);
			}
		}
		iWaits = FindCallWaits(pcModel, psCall, iOwnWaits);
		if (iWaits == 0)
		{
			continue;
		}
		bReported = false;
		for (j = 0; (j < psCall->iHeld) && !bReported; j++)
		{
			for (iThread = 0; (iThread < (int32)pcModel->NumThreads()) && !bReported; iThread++)
			{
				if (!(iWaits & CThreadModel::ThreadBit(iThread)) || (pcModel->GetThreads(psCall->iFunction) == CThreadModel::ThreadBit(iThread)))
				{
					continue;
				}
				for (k = 0; k < masLockSites.NumElements(); k++)
				{
					psSite = masLockSites.Get(k);
					if ((psSite->iLock == psCall->aiHeld[j]) && (pcModel->GetThreads(psSite->iFunction) & CThreadModel::ThreadBit(iThread)))
					{
						ReportHeldWait(pcAnalysis, pcModel, psCall, psCall->aiHeld[j], iThread, psSite);
						bReported = true;
						break;
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "CModel::Save() holds CModel::mcMutex while it waits for Edits:
// CModel::Save() (Model.cpp:30) -> CModel::WaitForEdits() (Model.cpp:20),
// which waits for Edits (Model.cpp:20).  Edits takes CModel::mcMutex in
// CModel::Parse() (Model.cpp:25), ..."  At the call.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::ReportHeldWait(CAnalysis* pcAnalysis, CThreadModel* pcModel, SLockConsistencyHeldCall* psCall, int32 iLock, int32 iThread, SLockConsistencyLockSite* psSite)
{
	CCPPIndex*			pcIndex;
	CChars				szMessage;
	const char*			szFileName;
	const char*			szThread;
	const char*			szLock;
	SThreadModelCall*	psModelCall;
	SThreadModelPlace*	psWait;
	CArrayInt			aiFrom;
	CArrayInt			aiCalls;
	size				i;
	size				uiEnd;
	int32				iCalled;
	int64				iBit;

	pcIndex = pcAnalysis->GetIndex();
	szFileName = pcIndex->GetFileName(psCall->uiFile);
	if (!pcAnalysis->IsAnalysed(szFileName))
	{
		return;
	}
	szThread = pcModel->GetThreadName(iThread);
	szLock = pcIndex->GetSymbol(iLock)->mszKey.Text();
	iBit = CThreadModel::ThreadBit(iThread);

	szMessage.Init();
	szMessage.Append(pcIndex->GetSymbol(psCall->iFunction)->mszKey);
	szMessage.Append(" holds ");
	szMessage.Append(szLock);
	szMessage.Append(" while it waits for ");
	szMessage.Append(szThread);
	szMessage.Append(": ");
	CAnalysis::AppendPlace(pcIndex->GetSymbol(psCall->iFunction)->mszKey.Text(), szFileName, psCall->iLine, &szMessage);

	iCalled = -1;
	for (i = 0; i < pcModel->NumWaits(); i++)
	{
		psWait = pcModel->GetWait(i);
		if ((psWait->iContainer == psCall->iFunction) && (psWait->iThread == iThread) && (psWait->uiFile == psCall->uiFile) && (psWait->iLine == psCall->iLine) && (psWait->iColumn == psCall->iColumn))
		{
			break;
		}
	}
	if (i < pcModel->NumWaits())
	{
		szMessage.Append(", which waits for ");
		szMessage.Append(szThread);
	}
	else
	{
		uiEnd = pcModel->EndCall(psCall->iFunction);
		for (i = pcModel->FirstCall(psCall->iFunction); i < uiEnd; i++)
		{
			psModelCall = pcModel->GetCall(i);
			if ((psModelCall->uiFile == psCall->uiFile) && (psModelCall->iLine == psCall->iLine) && (psModelCall->iColumn == psCall->iColumn) && (maiReachWaits.GetValue(psModelCall->iCalled) & iBit))
			{
				iCalled = psModelCall->iCalled;
				break;
			}
		}
		aiFrom.Init();
		aiCalls.Init();
		if (iCalled >= 0)
		{
			aiFrom.Add(iCalled);
			pcModel->FindPath(&aiFrom, -1, iBit, &aiCalls);
			szMessage.Append(" -> ");
			pcModel->AppendPath(iCalled, &aiCalls, iBit, &szMessage);
		}
		aiCalls.Kill();
		aiFrom.Kill();
	}

	szMessage.Append(".  ");
	szMessage.Append(szThread);
	szMessage.Append(" takes ");
	szMessage.Append(szLock);
	szMessage.Append(" in ");
	CAnalysis::AppendPlace(pcIndex->GetSymbol(psSite->iFunction)->mszKey.Text(), pcIndex->GetFileName(psSite->uiFile), psSite->iLine, &szMessage);
	szMessage.Append(", so if a job there is waiting for the lock, neither it nor the wait ever ends.  Release the lock before the wait, or, if no job on ");
	szMessage.Append(szThread);
	szMessage.Append(" can be waiting for it then, suppress this saying why.");
	pcAnalysis->AddFinding(this, szFileName, psCall->iLine, psCall->iColumn, szMessage.Text());
	szMessage.Kill();
}
