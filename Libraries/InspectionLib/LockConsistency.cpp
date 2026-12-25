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


//Classes whose functions any thread may call, with no lock field to show it.
static const char* gaszLockConsistencySafe[] =
{
	"CConditionVariable",
};


//The starts of the names of member functions that make or end their object, its own lock with it.
static const char* gaszLockConsistencyRemakes[] =
{
	"Init",
	"Kill",
	"ReInit",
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

#define LOCK_CONSISTENCY_CALLED			1	//FindEntries: a call that isn't a test's.
#define LOCK_CONSISTENCY_GUARD_DEPTH	3	//How many calls a guard's destructor may be from the Unlock.
#define LOCK_CONSISTENCY_MAX_LOCKS		62	//The locks a set has a bit for.
#define LOCK_CONSISTENCY_HANDED			(-2)	//maiGuards: a guard of whichever lock it is given.
#define LOCK_CONSISTENCY_QUIET			(-1)	//Every bit: made only from an Init or a Kill.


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
		"places; only a field of a class that has a lock field, or that is used under a lock somewhere.  A lock "
		"is held too by a class's own Lock that takes its lock field, by a guard whose destructor lets a lock "
		"go (to the end of its block, a guard a macro writes too), by a macro named ..._LOCK that comes to "
		"nothing, by a macro named ..._INSIDE that says the thread has it, and in a function every caller of "
		"which holds it.  Calling an object that has a lock field of "
		"its own isn't writing it, as it locks itself.  Not "
		"when one of the two is made where the other thread is quiet: before it is started, or after it is "
		"waited for and before it is given work again, as in a pause.  A field used on one thread, under a lock "
		"in three places or more and without it in a third as many or fewer, is reported too.  Not in Init, "
		"Kill, Class, constructors or destructors.  Also a wait for a thread made while holding a lock a job on that "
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
	cModel.Init(pcIndex, pcAnalysis);
	cModel.Build();
	maiLocks.Init();
	maiLocking.Init();
	masAccesses.Init();
	masHeldCalls.Init();
	masLockSites.Init();
	maiReachWaits.Init();
	maiWrapped.Init();
	maiGuards.Init();
	masGuards.Init();
	maiHeldLocks.Init();
	maiEntry.Init();
	FindLocks(pcIndex);
	FindWrappers(pcIndex, &cModel);
	FindGuards(pcIndex, &cModel);
	FindGuardPlaces(pcIndex, &cModel);
	GatherAccesses(pcIndex, &cModel);
	FindEntries(pcIndex, &cModel);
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
	maiEntry.Kill();
	maiHeldLocks.Kill();
	masGuards.Kill();
	maiGuards.Kill();
	maiWrapped.Kill();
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
	size						i;
	int32						iClass;

	maiLocks.Resize(pcIndex->NumSymbols());
	maiLocks.SetArrayValues(0);
	maiLocking.Resize(pcIndex->NumSymbols());
	maiLocking.SetArrayValues(0);
	for (i = 0; i < sizeof(gaszLockConsistencyClasses) / sizeof(gaszLockConsistencyClasses[0]); i++)
	{
		AddLockClass(pcIndex, pcIndex->FindSymbolIndex(gaszLockConsistencyClasses[i]));
	}
	while (AddLockTypedefs(pcIndex))
	{
	}

	cLines.Init();
	AddLockLines(pcIndex, CPPUT_Field, &cLines);
	AddLockLines(pcIndex, CPPUT_Global, &cLines);
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (((pcSymbol->meKind == CPPSK_Field) || (pcSymbol->meKind == CPPSK_Variable)) && IsDeclaredOnLockLine(pcSymbol, &cLines))
		{
			maiLocks.SetValue(i, LOCK_CONSISTENCY_FIELD);
			iClass = FindFieldClass(pcIndex, pcSymbol);
			if (iClass >= 0)
			{
				maiLocking.SetValue(iClass, 1);
			}
		}
	}
	cLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The typedefs of a lock class, which are lock classes too
// (CRecursiveSpinLock, a CRecursiveLock<CSpinLock>).  Whether one was
// added: a typedef of it is found the next time.
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::AddLockTypedefs(CCPPIndex* pcIndex)
{
	CHashMapLongTemplate<int32>	cLines;
	CCPPIndexSymbol*			pcSymbol;
	size						i;
	bool						bAdded;

	bAdded = false;
	cLines.Init();
	AddLockLines(pcIndex, CPPUT_Alias, &cLines);
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if ((pcSymbol->meKind == CPPSK_Typedef) && (maiLocks.GetValue(i) != LOCK_CONSISTENCY_CLASS) && IsDeclaredOnLockLine(pcSymbol, &cLines))
		{
			maiLocks.SetValue(i, LOCK_CONSISTENCY_CLASS);
			bAdded = true;
		}
	}
	cLines.Kill();
	return bAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// Puts the lines that name a lock class in a declaration of kind eUsage
// in pcDest.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::AddLockLines(CCPPIndex* pcIndex, ECPPUsageType eUsage, CHashMapLongTemplate<int32>* pcDest)
{
	size	i;

	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		if (maiLocks.GetValue(i) == LOCK_CONSISTENCY_CLASS)
		{
			AddUsageLines(pcIndex, (int32)i, eUsage, pcDest);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Puts the lines (the file and the line) that use the symbol iSymbol as
// eUsage in pcDest, each to it.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::AddUsageLines(CCPPIndex* pcIndex, int32 iSymbol, ECPPUsageType eUsage, CHashMapLongTemplate<int32>* pcDest)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				i;

	pcSymbol = pcIndex->GetSymbol(iSymbol);
	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage == eUsage))
		{
			pcDest->Put((((int64)psLocation->uiFile) << 32) | (uint32)psLocation->iLine, &iSymbol);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcSymbol is declared or defined on one of pcLines.
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::IsDeclaredOnLockLine(CCPPIndexSymbol* pcSymbol, CHashMapLongTemplate<int32>* pcLines)
{
	SCPPIndexLocation*	psLocation;
	size				i;

	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		if (((psLocation->uiRole == CPPIR_Declaration) || (psLocation->uiRole == CPPIR_Definition)) && (pcLines->Get((((int64)psLocation->uiFile) << 32) | (uint32)psLocation->iLine) != NULL))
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
// A class's own Lock, LockShared, Unlock or UnlockShared that calls its
// lock field's (CPPHeaderCache::Lock): a call of it is the field's.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::FindWrappers(CCPPIndex* pcIndex, CThreadModel* pcModel)
{
	SThreadModelReference*	psReference;
	size					i;
	int32					iObject;

	maiWrapped.Resize(pcIndex->NumSymbols());
	maiWrapped.SetArrayValues(-1);
	for (i = 0; i < pcModel->NumReferences(); i++)
	{
		psReference = pcModel->GetReference(i);
		if ((psReference->iContainer < 0) || (psReference->uiUsage != CPPUT_Call) || (FindLockName(pcIndex, psReference->iContainer) == 0))
		{
			continue;
		}
		if (FindLockCall(pcIndex, pcModel, i, &iObject) != 0)
		{
			maiWrapped.SetValue(psReference->iContainer, iObject);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each class whose destructor lets a lock go, itself or in what it calls
// (CObjectsGuard's calls ObjectsLeave, which calls ObjectsUnlock): the
// lock, which one of it declared in a function holds from there
// (FindGuardPlaces).
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::FindGuards(CCPPIndex* pcIndex, CThreadModel* pcModel)
{
	CArrayInt				aiReleases;
	CHashMapString<int32>	cReleasers;
	SThreadModelCall*		psCall;
	CChars					szName;
	size					i;
	int32					iObject;
	int						iDepth;

	maiGuards.Resize(pcIndex->NumSymbols());
	maiGuards.SetArrayValues(-1);

	//The lock each function lets go of: its own Unlock's, then what it calls'.
	aiReleases.Init();
	aiReleases.Resize(pcIndex->NumSymbols());
	aiReleases.SetArrayValues(-1);
	for (i = 0; i < pcModel->NumReferences(); i++)
	{
		if ((pcModel->GetReference(i)->iContainer >= 0) && (FindLockCall(pcIndex, pcModel, i, &iObject) < 0))
		{
			aiReleases.SetValue(pcModel->GetReference(i)->iContainer, iObject);
		}
	}
	for (iDepth = 0; iDepth < LOCK_CONSISTENCY_GUARD_DEPTH; iDepth++)
	{
		for (i = 0; i < pcModel->NumCalls(); i++)
		{
			psCall = pcModel->GetCall(i);
			if ((aiReleases.GetValue(psCall->iCaller) < 0) && (aiReleases.GetValue(psCall->iCalled) >= 0) && IsReleaser(pcIndex, psCall->iCaller))
			{
				aiReleases.SetValue(psCall->iCaller, aiReleases.GetValue(psCall->iCalled));
			}
		}
	}

	//By their names: a destructor isn't a symbol of the index, so what it calls is read from its body.
	cReleasers.Init();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		if ((aiReleases.GetValue(i) >= 0) && IsReleaser(pcIndex, (int32)i))
		{
			CAnalysis::InitFunctionName(&szName, pcIndex->GetSymbol(i)->mszKey.Text());
			iObject = aiReleases.GetValue(i);
			cReleasers.Put(szName.Text(), &iObject);
			szName.Kill();
		}
	}
	for (i = 0; i < pcIndex->GetBodies()->NumBodies(); i++)
	{
		FindGuardBody(pcIndex, pcIndex->GetBodies()->GetBody(i), &cReleasers);
	}
	cReleasers.Kill();
	aiReleases.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// If psBody is a destructor's that calls one of pcReleasers (a function's
// name, and the lock it lets go), its class is a guard of that lock; one
// that calls a lock's Unlock itself is of the lock FindReleased says.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::FindGuardBody(CCPPIndex* pcIndex, SCPPIndexBody* psBody, CHashMapString<int32>* pcReleasers)
{
	const char*	szName;
	const char*	szBefore;
	size		uiName;
	size		uiOpen;
	int32		i;
	int32		iClass;
	int32		iObject;
	CChars		szClass;

	szName = psBody->szName.Text();
	uiName = CAnalysis::FindFunctionName(szName, &uiOpen);
	if ((uiName < 2) || (szName[uiName] != '~'))
	{
		return;
	}
	szClass.Init(szName, 0, uiName - 2);
	iClass = pcIndex->FindSymbolIndex(szClass.Text());
	szClass.Kill();
	if (iClass < 0)
	{
		return;
	}
	for (i = 1; i + 1 < (int32)psBody->maiTokens.NumElements(); i++)
	{
		iObject = CAnalysis::GetInt(pcReleasers, pcIndex->GetBodies()->GetTokenText(psBody, i), -1);
		szBefore = pcIndex->GetBodies()->GetTokenText(psBody, i - 1);
		if ((iObject >= 0) && (StringCompare(pcIndex->GetBodies()->GetTokenText(psBody, i + 1), "(") == 0) && (StringCompare(szBefore, ".") != 0) && (StringCompare(szBefore, "->") != 0))
		{
			maiGuards.SetValue(iClass, iObject);
			return;
		}
		iObject = FindReleased(pcIndex, psBody, iClass, i);
		if (iObject != -1)
		{
			maiGuards.SetValue(iClass, iObject);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lock the Unlock at iToken of a guard's destructor lets go: a global's
// (gcLock.Unlock()), or LOCK_CONSISTENCY_HANDED if it is what a member of
// iClass, the guard's, points to (mpcLock->Unlock()).  -1 if it is neither.
//
//////////////////////////////////////////////////////////////////////////
int32 CLockConsistency::FindReleased(CCPPIndex* pcIndex, SCPPIndexBody* psBody, int32 iClass, int32 iToken)
{
	CCPPIndexBodies*	pcBodies;
	const char*			szName;
	const char*			szBefore;
	CChars				szField;
	int32				iField;

	pcBodies = pcIndex->GetBodies();
	szName = pcBodies->GetTokenText(psBody, iToken);
	if ((StringCompare(szName, "Unlock") != 0) && (StringCompare(szName, "UnlockShared") != 0))
	{
		return -1;
	}
	szBefore = pcBodies->GetTokenText(psBody, iToken - 1);
	if (StringCompare(szBefore, ".") == 0)
	{
		iField = pcIndex->FindSymbolIndex(pcBodies->GetTokenText(psBody, iToken - 2));
		return ((iField >= 0) && (maiLocks.GetValue(iField) == LOCK_CONSISTENCY_FIELD)) ? iField : -1;
	}
	if (StringCompare(szBefore, "->") != 0)
	{
		return -1;
	}
	szField.Init(pcIndex->GetSymbol(iClass)->mszKey);
	szField.Append("::");
	szField.Append(pcBodies->GetTokenText(psBody, iToken - 2));
	iField = pcIndex->FindSymbolIndex(szField.Text());
	szField.Kill();
	return ((iField >= 0) && (maiLocks.GetValue(iField) == LOCK_CONSISTENCY_FIELD)) ? LOCK_CONSISTENCY_HANDED : -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareLockConsistencyGuards(const void* pvLeft, const void* pvRight)
{
	SLockConsistencyGuard*	psLeft;
	SLockConsistencyGuard*	psRight;

	psLeft = (SLockConsistencyGuard*)pvLeft;
	psRight = (SLockConsistencyGuard*)pvRight;
	if (psLeft->iFunction != psRight->iFunction)
	{
		return (psLeft->iFunction < psRight->iFunction) ? -1 : 1;
	}
	return CAnalysis::CompareStructPlaces(psLeft, psRight);
}


//////////////////////////////////////////////////////////////////////////
//
// Every guard declared in a function.  They are read from the bodies, not
// the references: a name in a macro's text is a reference where the macro
// is defined, but a body has its statements expanded, at the macro's name
// (OBJECTS_WRITE's CObjectsGuard).
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::FindGuardPlaces(CCPPIndex* pcIndex, CThreadModel* pcModel)
{
	CHashMapString<int32>		cClasses;
	CHashMapString<int32>		cAskers;
	CHashMapLongTemplate<int32>	cMacros;
	CHashMapLongTemplate<int32>	cInside;
	CArrayFunctionPlaces		asPlaces;
	CCPPIndexSymbol*			pcSymbol;
	SCPPIndexBody*				psBody;
	size						i;
	size						j;
	int32						iSymbol;
	int32						iLock;

	cClasses.Init();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		if (maiGuards.GetValue(i) != -1)
		{
			iSymbol = (int32)i;
			cClasses.Put(CAnalysis::GetLocalName(pcIndex->GetSymbol(i)), &iSymbol);
		}
	}
	cMacros.Init();
	FindMacroLines(pcIndex, "_LOCK", &cMacros);
	cInside.Init();
	FindMacroLines(pcIndex, "_INSIDE", &cInside);
	cAskers.Init();
	FindAskers(pcIndex, pcModel, &cAskers);

	asPlaces.Init();
	CAnalysis::FindFunctionPlaces(pcIndex, &asPlaces);
	for (i = 0; i < pcIndex->GetBodies()->NumBodies(); i++)
	{
		psBody = pcIndex->GetBodies()->GetBody(i);
		for (j = 0; j < psBody->masStatements.NumElements(); j++)
		{
			iLock = FindGuardDeclared(pcIndex, psBody, psBody->masStatements.Get(j), &cClasses, &cMacros);
			if (iLock == -1)
			{
				iLock = FindLockStated(pcIndex, psBody, psBody->masStatements.Get(j), &cAskers, &cInside);
			}
			if (iLock == -1)
			{
				continue;
			}
			pcSymbol = CAnalysis::FindBodyFunction(pcIndex, &asPlaces, psBody);
			if (pcSymbol != NULL)
			{
				AddGuard(psBody, psBody->masStatements.Get(j), pcIndex->FindSymbolIndex(pcSymbol->mszKey.Text()), iLock);
			}
		}
	}
	asPlaces.Kill();
	cAskers.Kill();
	cInside.Kill();
	cMacros.Kill();
	cClasses.Kill();
	masGuards.QuickSort(CompareLockConsistencyGuards);
}


//////////////////////////////////////////////////////////////////////////
//
// The functions that ask a lock whether this thread holds it
// (ObjectsIsInside), by name, each to the lock.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::FindAskers(CCPPIndex* pcIndex, CThreadModel* pcModel, CHashMapString<int32>* pcDest)
{
	SThreadModelReference*	psReference;
	CChars					szName;
	size					i;
	int32					iClass;
	int32					iObject;
	bool					bAsks;

	for (i = 0; i < pcModel->NumReferences(); i++)
	{
		psReference = pcModel->GetReference(i);
		if ((psReference->uiUsage != CPPUT_Call) || (psReference->iContainer < 0) || !IsCPPFunctionKind(pcIndex->GetSymbol(psReference->iSymbol)->meKind))
		{
			continue;
		}
		CAnalysis::InitFunctionName(&szName, pcIndex->GetSymbol(psReference->iSymbol)->mszKey.Text());
		bAsks = szName.Equals("IsLockedByThisThread");
		szName.Kill();
		iClass = pcModel->FindClassOf(pcIndex->GetSymbol(psReference->iSymbol));
		if (!bAsks || (iClass < 0) || (maiLocks.GetValue(iClass) != LOCK_CONSISTENCY_CLASS))
		{
			continue;
		}
		iObject = pcModel->FindObjectBefore(i);
		if ((iObject >= 0) && (maiLocks.GetValue(iObject) == LOCK_CONSISTENCY_FIELD))
		{
			CAnalysis::InitFunctionName(&szName, pcIndex->GetSymbol(psReference->iContainer)->mszKey.Text());
			pcDest->Put(szName.Text(), &iObject);
			szName.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lock psStatement states its function is called with: a macro of
// pcInside's (named ..._INSIDE) that complains if one of pcAskers says it
// isn't held (OBJECTS_INSIDE).  -1 if it states none.
//
//////////////////////////////////////////////////////////////////////////
int32 CLockConsistency::FindLockStated(CCPPIndex* pcIndex, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, CHashMapString<int32>* pcAskers, CHashMapLongTemplate<int32>* pcInside)
{
	CCPPIndexBodies*	pcBodies;
	int32				i;
	int32				iLock;

	pcBodies = pcIndex->GetBodies();
	if (pcInside->Get((((int64)psBody->uiFile) << 32) | (uint32)psStatement->iLine) == NULL)
	{
		return -1;
	}
	for (i = psStatement->iFirst; i < psStatement->iLast; i++)
	{
		if (pcBodies->IsFixedToken(psBody, i, "!"))
		{
			iLock = CAnalysis::GetInt(pcAskers, pcBodies->GetTokenText(psBody, i + 1), -1);
			if (iLock >= 0)
			{
				return iLock;
			}
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The lines a macro whose name ends szEnd is used on, each to the
// macro's symbol.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::FindMacroLines(CCPPIndex* pcIndex, const char* szEnd, CHashMapLongTemplate<int32>* pcDest)
{
	CCPPIndexSymbol*	pcSymbol;
	size				i;

	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if ((pcSymbol->meKind == CPPSK_Macro) && pcSymbol->mszKey.EndsWith(szEnd))
		{
			AddUsageLines(pcIndex, (int32)i, CPPUT_MacroUse, pcDest);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The lock psStatement takes for the rest of its block: a guard's (one of
// pcClasses, declared), LOCK_CONSISTENCY_HANDED if the guard is handed
// its lock; or a macro of pcMacros itself, if it comes to nothing there
// and leaves only its ; (LIBC65_LOCK, read without threads).  -1 if it
// takes none.
//
//////////////////////////////////////////////////////////////////////////
int32 CLockConsistency::FindGuardDeclared(CCPPIndex* pcIndex, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, CHashMapString<int32>* pcClasses, CHashMapLongTemplate<int32>* pcMacros)
{
	CCPPIndexBodies*	pcBodies;
	int32*				piMacro;
	int32				iClass;

	pcBodies = pcIndex->GetBodies();
	if (psStatement->iFirst == psStatement->iLast)
	{
		piMacro = pcMacros->Get((((int64)psBody->uiFile) << 32) | (uint32)psStatement->iLine);
		return ((piMacro != NULL) && pcBodies->IsFixedToken(psBody, psStatement->iFirst, ";")) ? *piMacro : -1;
	}
	if ((psBody->maiTokens.GetValue((size)psStatement->iFirst + 1) & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Local)
	{
		return -1;
	}
	iClass = CAnalysis::GetInt(pcClasses, pcBodies->GetTokenText(psBody, psStatement->iFirst), -1);
	return (iClass >= 0) ? maiGuards.GetValue(iClass) : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The guard psStatement declares holds its lock to the end of the last
// statement of its block.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::AddGuard(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, int32 iFunction, int32 iLock)
{
	SLockConsistencyGuard*	psGuard;
	SCPPIndexStatement*		psOther;
	size					i;

	psGuard = masGuards.Add();
	psGuard->iFunction = iFunction;
	psGuard->uiFile = psBody->uiFile;
	psGuard->iLine = psStatement->iLine;
	psGuard->iColumn = psStatement->iColumn;
	psGuard->iLastLine = psStatement->iLastLine;
	psGuard->iLastColumn = psStatement->iLastColumn;
	psGuard->iEndLine = psStatement->iLastLine;
	psGuard->iEndColumn = psStatement->iLastColumn;
	psGuard->iLock = iLock;
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psOther = psBody->masStatements.Get(i);
		if ((psOther->iBlock == psStatement->iBlock) && (CAnalysis::CompareFilePlaces(0, psOther->iLastLine, psOther->iLastColumn, 0, psGuard->iEndLine, psGuard->iEndColumn) > 0))
		{
			psGuard->iEndLine = psOther->iLastLine;
			psGuard->iEndColumn = psOther->iLastColumn;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the reference is after the place iFirstLine, iFirstColumn and
// not after iEndLine, iEndColumn, in the guard's file.
//
//////////////////////////////////////////////////////////////////////////
static bool IsLockConsistencyBetween(SThreadModelReference* psReference, SLockConsistencyGuard* psGuard, int32 iFirstLine, int32 iFirstColumn, int32 iEndLine, int32 iEndColumn)
{
	return (CAnalysis::CompareFilePlaces(psReference->uiFile, psReference->iLine, psReference->iColumn, psGuard->uiFile, iFirstLine, iFirstColumn) > 0) &&
		(CAnalysis::CompareFilePlaces(psReference->uiFile, psReference->iLine, psReference->iColumn, psGuard->uiFile, iEndLine, iEndColumn) <= 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The lock psGuard is handed: the first lock field named in its
// declaration, of its function's references, which start at uiReference.
// -1 if none is.
//
//////////////////////////////////////////////////////////////////////////
int32 CLockConsistency::FindHandedLock(CThreadModel* pcModel, size uiReference, SLockConsistencyGuard* psGuard)
{
	SThreadModelReference*	psReference;
	size					i;

	for (i = uiReference; i < pcModel->NumReferences(); i++)
	{
		psReference = pcModel->GetReference(i);
		if (psReference->iContainer != psGuard->iFunction)
		{
			break;
		}
		if ((maiLocks.GetValue(psReference->iSymbol) == LOCK_CONSISTENCY_FIELD) && IsLockConsistencyBetween(psReference, psGuard, psGuard->iLine, psGuard->iColumn, psGuard->iLastLine, psGuard->iLastColumn))
		{
			return psReference->iSymbol;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The locks held at psReference, put in paiDest (LOCK_CONSISTENCY_MAX_HELD
// at most): paiHeld, those taken before it, and those of its function's
// guards, uiFirstGuard to uiEndGuard, whose blocks it is in.  How many
// they are.
//
//////////////////////////////////////////////////////////////////////////
int32 CLockConsistency::CopyHeld(CArrayInt* paiHeld, SThreadModelReference* psReference, size uiFirstGuard, size uiEndGuard, int32* paiDest)
{
	SLockConsistencyGuard*	psGuard;
	size					i;
	int32					iHeld;

	iHeld = 0;
	for (i = 0; (i < paiHeld->NumElements()) && (iHeld < LOCK_CONSISTENCY_MAX_HELD); i++)
	{
		paiDest[iHeld] = paiHeld->GetValue(i);
		iHeld++;
	}
	for (i = uiFirstGuard; (i < uiEndGuard) && (iHeld < LOCK_CONSISTENCY_MAX_HELD); i++)
	{
		psGuard = masGuards.Get(i);
		if ((psGuard->iLock >= 0) && IsLockConsistencyBetween(psReference, psGuard, psGuard->iLastLine, psGuard->iLastColumn, psGuard->iEndLine, psGuard->iEndColumn))
		{
			paiDest[iHeld] = psGuard->iLock;
			iHeld++;
		}
	}
	return iHeld;
}


//////////////////////////////////////////////////////////////////////////
//
// A function that may let its caller's lock go, being named for it
// (ObjectsUnlock, ObjectsLeave).  Another that takes a lock and lets it go
// again leaves the caller nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::IsReleaser(CCPPIndex* pcIndex, int32 iFunction)
{
	CChars		szName;
	bool		bReleaser;

	CAnalysis::InitFunctionName(&szName, pcIndex->GetSymbol(iFunction)->mszKey.Text());
	bReleaser = szName.Contains("Unlock") || szName.Contains("Leave");
	szName.Kill();
	return bReleaser;
}


//////////////////////////////////////////////////////////////////////////
//
// The locks held on entry to each function, a bit each (HeldBit): those
// every call of it is made under, the caller's own entry's with them,
// until nothing changes.  Calls from Init and Kill (no thread runs) and
// from the tests' files don't count; a function only the first call is
// QUIET, as they are.  One a thread starts at, or nothing calls, holds
// none.
//
//////////////////////////////////////////////////////////////////////////
void CLockConsistency::FindEntries(CCPPIndex* pcIndex, CThreadModel* pcModel)
{
	SThreadModelCall*	psCall;
	CArrayInt64			aiCallHeld;
	CArrayInt			aiCounts;
	size				i;
	size				j;
	int64				iHeld;
	bool				bChanged;

	maiEntry.Resize(pcIndex->NumSymbols());
	maiEntry.SetArrayValues(0);
	aiCounts.Init();
	aiCounts.Resize(pcIndex->NumSymbols());
	aiCounts.SetArrayValues(0);
	aiCallHeld.Init();
	aiCallHeld.Resize(pcModel->NumCalls());

	//The held calls and the model's are both in order of function and place.
	j = 0;
	for (i = 0; i < pcModel->NumCalls(); i++)
	{
		psCall = pcModel->GetCall(i);
		while ((j < masHeldCalls.NumElements()) && (CompareCallPlaces(masHeldCalls.Get(j), psCall) < 0))
		{
			j++;
		}
		iHeld = 0;
		if ((j < masHeldCalls.NumElements()) && (CompareCallPlaces(masHeldCalls.Get(j), psCall) == 0))
		{
			iHeld = HeldSet(masHeldCalls.Get(j)->aiHeld, masHeldCalls.Get(j)->iHeld);
		}
		if (IsBeforeThreads(pcIndex, psCall->iCaller))
		{
			iHeld = LOCK_CONSISTENCY_QUIET;
			aiCounts.SetValue(psCall->iCalled, aiCounts.GetValue(psCall->iCalled) | LOCK_CONSISTENCY_CALLED);
		}
		else if (CAnalysis::IsTestFile(pcIndex->GetFileName(psCall->uiFile)))
		{
			iHeld = LOCK_CONSISTENCY_QUIET;
		}
		else
		{
			aiCounts.SetValue(psCall->iCalled, aiCounts.GetValue(psCall->iCalled) | LOCK_CONSISTENCY_CALLED);
		}
		aiCallHeld.SetValue(i, iHeld);
	}

	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		if ((aiCounts.GetValue(i) != 0) && (pcModel->GetStartThreads((int32)i) == 0))
		{
			maiEntry.SetValue(i, LOCK_CONSISTENCY_QUIET);
		}
	}
	do
	{
		bChanged = false;
		for (i = 0; i < pcModel->NumCalls(); i++)
		{
			psCall = pcModel->GetCall(i);
			iHeld = maiEntry.GetValue(psCall->iCalled) & (maiEntry.GetValue(psCall->iCaller) | aiCallHeld.GetValue(i));
			if (iHeld != maiEntry.GetValue(psCall->iCalled))
			{
				maiEntry.SetValue(psCall->iCalled, iHeld);
				bChanged = true;
			}
		}
	}
	while (bChanged);
	aiCallHeld.Kill();
	aiCounts.Kill();

	for (i = 0; i < masAccesses.NumElements(); i++)
	{
		masAccesses.Get(i)->iHeldSet = HeldSet(masAccesses.Get(i)->aiHeld, masAccesses.Get(i)->iHeld) | maiEntry.GetValue(masAccesses.Get(i)->iFunction);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A held call's place against a model's call's, in the order both are in.
//
//////////////////////////////////////////////////////////////////////////
int CLockConsistency::CompareCallPlaces(SLockConsistencyHeldCall* psHeld, SThreadModelCall* psCall)
{
	if (psHeld->iFunction != psCall->iCaller)
	{
		return (psHeld->iFunction < psCall->iCaller) ? -1 : 1;
	}
	return CAnalysis::CompareFilePlaces(psHeld->uiFile, psHeld->iLine, psHeld->iColumn, psCall->uiFile, psCall->iLine, psCall->iColumn);
}


//////////////////////////////////////////////////////////////////////////
//
// Locks as a set of bits, one for each lock taken anywhere in the order
// first seen; one past the 62nd isn't in it.
//
//////////////////////////////////////////////////////////////////////////
int64 CLockConsistency::HeldSet(int32* paiHeld, int32 iHeld)
{
	size	uiLock;
	int32	i;
	int64	iSet;

	iSet = 0;
	for (i = 0; i < iHeld; i++)
	{
		maiHeldLocks.AddIfUnique(paiHeld[i]);
		uiLock = maiHeldLocks.Find(paiHeld[i]);
		if (uiLock < LOCK_CONSISTENCY_MAX_LOCKS)
		{
			iSet |= ((int64)1) << uiLock;
		}
	}
	return iSet;
}


//////////////////////////////////////////////////////////////////////////
//
// Each function's references in order: a lock's Lock adds it to those
// held (and is kept as a place the lock is taken), its Unlock takes it
// away, and each field read or written, and each other call, is kept with
// the locks held there, the function's guards' with them (CopyHeld).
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
	size					uiFirstGuard;
	size					uiEndGuard;
	int32					iContainer;
	int						iLock;
	int32					iObject;

	aiHeld.Init();
	iContainer = -1;
	uiFirstGuard = 0;
	uiEndGuard = 0;
	for (i = 0; i < pcModel->NumReferences(); i++)
	{
		psReference = pcModel->GetReference(i);
		if (psReference->iContainer != iContainer)
		{
			iContainer = psReference->iContainer;
			aiHeld.ReInit();

			//The function's guards, which are in order of function as the references are.
			for (uiFirstGuard = uiEndGuard; (uiFirstGuard < masGuards.NumElements()) && (masGuards.Get(uiFirstGuard)->iFunction < iContainer); uiFirstGuard++)
			{
			}
			for (uiEndGuard = uiFirstGuard; (uiEndGuard < masGuards.NumElements()) && (masGuards.Get(uiEndGuard)->iFunction == iContainer); uiEndGuard++)
			{
				if (masGuards.Get(uiEndGuard)->iLock == LOCK_CONSISTENCY_HANDED)
				{
					masGuards.Get(uiEndGuard)->iLock = FindHandedLock(pcModel, i, masGuards.Get(uiEndGuard));
				}
			}
		}
		pcSymbol = pcIndex->GetSymbol(psReference->iSymbol);
		if ((psReference->uiUsage == CPPUT_Call) && IsCPPFunctionKind(pcSymbol->meKind))
		{
			iLock = FindLockCall(pcIndex, pcModel, i, &iObject);
			if (iLock != 0)
			{
				if (iObject >= 0)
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
			else if ((aiHeld.NumElements() > 0) || (uiFirstGuard < uiEndGuard))
			{
				psCall = masHeldCalls.Add();
				psCall->iFunction = iContainer;
				psCall->uiFile = psReference->uiFile;
				psCall->iLine = psReference->iLine;
				psCall->iColumn = psReference->iColumn;
				psCall->iHeld = CopyHeld(&aiHeld, psReference, uiFirstGuard, uiEndGuard, psCall->aiHeld);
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
		psAccess->iHeldSet = 0;
		psAccess->iHeld = CopyHeld(&aiHeld, psReference, uiFirstGuard, uiEndGuard, psAccess->aiHeld);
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
	int32					iTaken;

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
		iLock = FindLockCall(pcIndex, pcModel, i, &iTaken);
		if ((iLock != 0) && (iTaken == iObject))
		{
			return iLock < 0;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// 1 for a call of a lock field's Lock or LockShared, -1 for its Unlock or
// UnlockShared, 0 for anything else; *piObject is the field, a class's
// own Lock's the one it takes (FindWrappers).
//
//////////////////////////////////////////////////////////////////////////
int CLockConsistency::FindLockCall(CCPPIndex* pcIndex, CThreadModel* pcModel, size uiReference, int32* piObject)
{
	SThreadModelReference*	psReference;
	int32					iClass;
	int						iLock;

	*piObject = -1;
	psReference = pcModel->GetReference(uiReference);
	if ((psReference->uiUsage != CPPUT_Call) || !IsCPPFunctionKind(pcIndex->GetSymbol(psReference->iSymbol)->meKind))
	{
		return 0;
	}
	iLock = FindLockName(pcIndex, psReference->iSymbol);
	if (iLock == 0)
	{
		return 0;
	}
	if (maiWrapped.GetValue(psReference->iSymbol) >= 0)
	{
		*piObject = maiWrapped.GetValue(psReference->iSymbol);
		return iLock;
	}
	iClass = pcModel->FindClassOf(pcIndex->GetSymbol(psReference->iSymbol));
	if ((iClass < 0) || (maiLocks.GetValue(iClass) != LOCK_CONSISTENCY_CLASS))
	{
		return 0;
	}
	*piObject = pcModel->FindObjectBefore(uiReference);
	if ((*piObject < 0) || (maiLocks.GetValue(*piObject) != LOCK_CONSISTENCY_FIELD))
	{
		*piObject = -1;
		return 0;
	}
	return iLock;
}


//////////////////////////////////////////////////////////////////////////
//
// 1 for a function named Lock or LockShared, -1 for one named Unlock or
// UnlockShared, 0 for another.
//
//////////////////////////////////////////////////////////////////////////
int CLockConsistency::FindLockName(CCPPIndex* pcIndex, int32 iFunction)
{
	const char*	szKey;
	size		uiName;
	size		uiOpen;

	szKey = pcIndex->GetSymbol(iFunction)->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	if (((uiOpen - uiName == 4) && (strncmp(&szKey[uiName], "Lock", 4) == 0)) || ((uiOpen - uiName == 10) && (strncmp(&szKey[uiName], "LockShared", 10) == 0)))
	{
		return 1;
	}
	if (((uiOpen - uiName == 6) && (strncmp(&szKey[uiName], "Unlock", 6) == 0)) || ((uiOpen - uiName == 12) && (strncmp(&szKey[uiName], "UnlockShared", 12) == 0)))
	{
		return -1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A field's use counts unless the field is a lock or a thread object or
// pool pointer (their own functions are safe), or the function is one run
// before any thread uses its object (IsBeforeThreads).
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::IsAccessed(CCPPIndex* pcIndex, CThreadModel* pcModel, CCPPIndexSymbol* pcField, int32 iField, int32 iFunction)
{
	if ((pcField->meKind != CPPSK_Field) || (maiLocks.GetValue(iField) != 0) || pcModel->IsSlot(iField))
	{
		return false;
	}
	return !IsBeforeThreads(pcIndex, iFunction);
}


//////////////////////////////////////////////////////////////////////////
//
// An Init, a Kill, a constructor, a destructor or an object's Class
// (which names its fields as it is made): no thread uses the object yet,
// or any more.
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::IsBeforeThreads(CCPPIndex* pcIndex, int32 iFunction)
{
	const char*	szKey;
	size		uiName;
	size		uiOpen;
	size		uiClass;

	szKey = pcIndex->GetSymbol(iFunction)->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	if (((uiOpen - uiName >= 4) && ((strncmp(&szKey[uiName], "Init", 4) == 0) || (strncmp(&szKey[uiName], "Kill", 4) == 0))) || (szKey[uiName] == '~'))
	{
		return true;
	}
	if ((uiOpen - uiName == 5) && (strncmp(&szKey[uiName], "Class", 5) == 0))
	{
		return true;
	}
	if (uiName >= 2)
	{
		//A constructor: the name is the class's own, the last part of the key before ::.
		for (uiClass = uiName - 2; (uiClass > 0) && (szKey[uiClass - 1] != ':'); uiClass--)
		{
		}
		if ((uiName - 2 - uiClass == uiOpen - uiName) && (strncmp(&szKey[uiClass], &szKey[uiName], uiOpen - uiName) == 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The field is assigned, or is the object of a call (. right after it)
// that may change it: not a getter by its name, nor one of a class that
// locks itself (LocksItself).  A call through a pointer (->) changes what
// it points to, not the field.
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
	if (StartsWithLockConsistencyName(szKey, uiName, uiOpen, gaszLockConsistencyRemakes, sizeof(gaszLockConsistencyRemakes) / sizeof(gaszLockConsistencyRemakes[0])))
	{
		return true;
	}
	return !StartsWithLockConsistencyName(szKey, uiName, uiOpen, gaszLockConsistencyReads, sizeof(gaszLockConsistencyReads) / sizeof(gaszLockConsistencyReads[0])) && !LocksItself(pcIndex, pcModel, pcCalled);
}


//////////////////////////////////////////////////////////////////////////
//
// The called function's class is made to be called by any thread: it has
// a lock field (its own fields are looked at as its own), or is one of
// gaszLockConsistencySafe.
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::LocksItself(CCPPIndex* pcIndex, CThreadModel* pcModel, CCPPIndexSymbol* pcCalled)
{
	int32	iClass;
	size	i;

	iClass = pcModel->FindClassOf(pcCalled);
	if (iClass < 0)
	{
		return false;
	}
	for (i = 0; i < sizeof(gaszLockConsistencySafe) / sizeof(gaszLockConsistencySafe[0]); i++)
	{
		if (pcIndex->GetSymbol(iClass)->mszKey.Equals(gaszLockConsistencySafe[i]))
		{
			return true;
		}
	}
	return IsLockingClass(pcIndex, iClass);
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
// A lock held at both, or one of them made only from an Init or a Kill.
//
//////////////////////////////////////////////////////////////////////////
bool CLockConsistency::ShareLock(SLockConsistencyAccess* psLeft, SLockConsistencyAccess* psRight)
{
	return (psLeft->iHeldSet == LOCK_CONSISTENCY_QUIET) || (psRight->iHeldSet == LOCK_CONSISTENCY_QUIET) || ((psLeft->iHeldSet & psRight->iHeldSet) != 0);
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
// the lock held most and the first place without it.  A place on no thread
// (a test's, CThreadModel::FindOffWindow) isn't counted.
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
		if (pcModel->GetThreads(psAccess->iFunction) == 0)
		{
			continue;
		}
		if (psAccess->iHeld > 0)
		{
			iLocked++;
		}
		else if (psAccess->iHeldSet == 0)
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
		if ((psAccess->iHeld == 0) || (pcModel->GetThreads(psAccess->iFunction) == 0))
		{
			continue;
		}
		iLock = psAccess->aiHeld[0];
		iCount = 0;
		for (j = uiFirst; j < uiEnd; j++)
		{
			if ((masAccesses.Get(j)->iHeld > 0) && (masAccesses.Get(j)->aiHeld[0] == iLock) && (pcModel->GetThreads(masAccesses.Get(j)->iFunction) != 0))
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
