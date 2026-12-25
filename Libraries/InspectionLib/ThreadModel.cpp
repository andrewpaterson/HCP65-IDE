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
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "BaseLib/HashMapString.h"
#include "BaseLib/StringHelper.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "ThreadModel.h"


//The pool classes by name: CWorkerThreadJobs and CSerialJobs are CJobs' derived classes.
static const char* gaszThreadModelPoolClasses[] =
{
	"CJobs",
	"CNativeThread",
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareThreadModelReferences(const void* pvLeft, const void* pvRight)
{
	SThreadModelReference*	psLeft;
	SThreadModelReference*	psRight;
	int						iCompare;

	psLeft = (SThreadModelReference*)pvLeft;
	psRight = (SThreadModelReference*)pvRight;
	iCompare = CAnalysis::CompareInts(psLeft->iContainer, psRight->iContainer);
	if (iCompare == 0)
	{
		iCompare = CAnalysis::CompareStructPlaces(psLeft, psRight);
	}
	if (iCompare == 0)
	{
		iCompare = CAnalysis::CompareInts(psLeft->iSymbol, psRight->iSymbol);
	}
	return iCompare;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareThreadModelCalls(const void* pvLeft, const void* pvRight)
{
	SThreadModelCall*	psLeft;
	SThreadModelCall*	psRight;
	int					iCompare;

	psLeft = (SThreadModelCall*)pvLeft;
	psRight = (SThreadModelCall*)pvRight;
	iCompare = CAnalysis::CompareInts(psLeft->iCaller, psRight->iCaller);
	if (iCompare == 0)
	{
		iCompare = CAnalysis::CompareStructPlaces(psLeft, psRight);
	}
	if (iCompare == 0)
	{
		iCompare = CAnalysis::CompareInts(psLeft->iCalled, psRight->iCalled);
	}
	return iCompare;
}


//////////////////////////////////////////////////////////////////////////
//
// By function, then place.
//
//////////////////////////////////////////////////////////////////////////
static int CompareThreadModelEvents(const void* pvLeft, const void* pvRight)
{
	SThreadModelEvent*	psLeft;
	SThreadModelEvent*	psRight;
	int					iCompare;

	psLeft = (SThreadModelEvent*)pvLeft;
	psRight = (SThreadModelEvent*)pvRight;
	iCompare = CAnalysis::CompareInts(psLeft->iContainer, psRight->iContainer);
	if (iCompare == 0)
	{
		iCompare = CAnalysis::CompareStructPlaces(psLeft, psRight);
	}
	if (iCompare == 0)
	{
		iCompare = CAnalysis::CompareInts(psLeft->iCalled, psRight->iCalled);
	}
	return iCompare;
}


//////////////////////////////////////////////////////////////////////////
//
// By the function started or waiting, then the thread and the place.
//
//////////////////////////////////////////////////////////////////////////
static int CompareThreadModelPlaces(const void* pvLeft, const void* pvRight)
{
	SThreadModelPlace*	psLeft;
	SThreadModelPlace*	psRight;
	int32				iLeft;
	int32				iRight;

	psLeft = (SThreadModelPlace*)pvLeft;
	psRight = (SThreadModelPlace*)pvRight;
	iLeft = (psLeft->iFunction >= 0) ? psLeft->iFunction : psLeft->iContainer;
	iRight = (psRight->iFunction >= 0) ? psRight->iFunction : psRight->iContainer;
	if (iLeft != iRight)
	{
		return (iLeft < iRight) ? -1 : 1;
	}
	if (psLeft->iThread != psRight->iThread)
	{
		return (psLeft->iThread < psRight->iThread) ? -1 : 1;
	}
	return CAnalysis::CompareStructPlaces(psLeft, psRight);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::Init(CCPPIndex* pcIndex, CAnalysis* pcAnalysis)
{
	mpcIndex = pcIndex;
	mpcAnalysis = pcAnalysis;
	maszThreads.Init();
	maiFlags.Init();
	maiHeld.Init();
	maiRuns.Init();
	maiWaits.Init();
	maiResumes.Init();
	maiOn.Init();
	maiThreads.Init();
	maiStarts.Init();
	maiWaitedFor.Init();
	maiOverrideStart.Init();
	maiOverrides.Init();
	maiInits.Init();
	maiFirstInits.Init();
	masReferences.Init();
	masCalls.Init();
	maiFirstCalls.Init();
	masOperations.Init();
	masFlows.Init();
	masStartPlaces.Init();
	masWaitPlaces.Init();
	masEvents.Init();
	maiFirstEvents.Init();
	maiQuietAfter.Init();
	maiRunningAfter.Init();
	maiQuietEntry.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::Kill(void)
{
	maiQuietEntry.Kill();
	maiRunningAfter.Kill();
	maiQuietAfter.Kill();
	maiFirstEvents.Kill();
	masEvents.Kill();
	masWaitPlaces.Kill();
	masStartPlaces.Kill();
	masFlows.Kill();
	masOperations.Kill();
	maiFirstCalls.Kill();
	masCalls.Kill();
	masReferences.Kill();
	maiFirstInits.Kill();
	maiInits.Kill();
	maiOverrides.Kill();
	maiOverrideStart.Kill();
	maiWaitedFor.Kill();
	maiStarts.Kill();
	maiThreads.Kill();
	maiOn.Kill();
	maiResumes.Kill();
	maiWaits.Kill();
	maiRuns.Kill();
	maiHeld.Kill();
	maiFlags.Kill();
	maszThreads.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The marks read, the pools' declarations found, each function's calls,
// starts and waits read from its references, the pools handed on
// followed, each function's threads worked out, and the order.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::Build(void)
{
	size	uiSymbols;

	uiSymbols = mpcIndex->NumSymbols();
	maiFlags.Resize(uiSymbols);
	maiFlags.SetArrayValues(0);
	maiHeld.Resize(uiSymbols);
	maiHeld.SetArrayValues(0);
	maiRuns.Resize(uiSymbols);
	maiRuns.SetArrayValues(-1);
	maiWaits.Resize(uiSymbols);
	maiWaits.SetArrayValues(0);
	maiResumes.Resize(uiSymbols);
	maiResumes.SetArrayValues(0);
	maiOn.Resize(uiSymbols);
	maiOn.SetArrayValues(0);
	maiThreads.Resize(uiSymbols);
	maiThreads.SetArrayValues(0);
	maiStarts.Resize(uiSymbols);
	maiStarts.SetArrayValues(0);
	maiWaitedFor.Resize(uiSymbols);
	maiWaitedFor.SetArrayValues(0);
	maiOverrideStart.Resize(uiSymbols);
	maiOverrideStart.SetArrayValues(-1);

	AddThread("Window");
	ReadMarks();
	FindPoolClasses();
	FindPoolDeclarations();
	FindInits();
	GatherReferences();
	ReadCalls();
	Flow();
	PlaceOperations();
	IndexCalls();
	Infer();
	Order();
}


//////////////////////////////////////////////////////////////////////////
//
// The thread's index, added if it is new; -1 if there are too many.
//
//////////////////////////////////////////////////////////////////////////
int32 CThreadModel::AddThread(const char* szName)
{
	int32	iThread;

	iThread = FindThread(szName);
	if (iThread >= 0)
	{
		return iThread;
	}
	if (maszThreads.NumElements() >= THREAD_MODEL_MAX_THREADS)
	{
		return -1;
	}
	maszThreads.Add(szName);
	return (int32)maszThreads.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Each mark of a declaration: a thread object holds its thread, a
// THREAD_RUNS function hands on to its thread, a THREAD_WAITS function
// waits for its, a THREAD_RESUMES function lets it go on, THREAD_ON says
// where a function runs.  A mark in a body,
// or of nothing, is the check's to report.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::ReadMarks(void)
{
	SCPPIndexThreadMark*	psMark;
	size					i;
	int32					iThread;
	int32					iSymbol;

	for (i = 0; i < mpcIndex->NumThreadMarks(); i++)
	{
		psMark = mpcIndex->GetThreadMark(i);
		iThread = AddThread(psMark->szThread.Text());
		iSymbol = psMark->iSymbol;
		if ((iThread < 0) || psMark->bInBody || (iSymbol < 0))
		{
			continue;
		}
		if (psMark->uiKind == CPPTM_Role)
		{
			maiFlags.SetValue(iSymbol, maiFlags.GetValue(iSymbol) | THREAD_MODEL_SLOT);
			maiHeld.SetValue(iSymbol, maiHeld.GetValue(iSymbol) | ThreadBit(iThread));
		}
		else if (psMark->uiKind == CPPTM_Runs)
		{
			maiRuns.SetValue(iSymbol, iThread);
		}
		else if (psMark->uiKind == CPPTM_Waits)
		{
			maiWaits.SetValue(iSymbol, maiWaits.GetValue(iSymbol) | ThreadBit(iThread));
		}
		else if (psMark->uiKind == CPPTM_On)
		{
			maiOn.SetValue(iSymbol, maiOn.GetValue(iSymbol) | ThreadBit(iThread));
		}
		else if (psMark->uiKind == CPPTM_Resumes)
		{
			maiResumes.SetValue(iSymbol, maiResumes.GetValue(iSymbol) | ThreadBit(iThread));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// CJobs and CNativeThread, and every class derived from them.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::FindPoolClasses(void)
{
	size	i;

	for (i = 0; i < sizeof(gaszThreadModelPoolClasses) / sizeof(gaszThreadModelPoolClasses[0]); i++)
	{
		AddPoolClass(mpcIndex->FindSymbolIndex(gaszThreadModelPoolClasses[i]));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::AddPoolClass(int32 iClass)
{
	CCPPIndexSymbol*	pcClass;
	size				i;

	if ((iClass < 0) || (maiFlags.GetValue(iClass) & THREAD_MODEL_POOL_CLASS))
	{
		return;
	}
	pcClass = mpcIndex->GetSymbol(iClass);
	if (!IsCPPClassKind(pcClass->meKind))
	{
		return;
	}
	maiFlags.SetValue(iClass, maiFlags.GetValue(iClass) | THREAD_MODEL_POOL_CLASS);
	for (i = 0; i < pcClass->maiDerived.NumElements(); i++)
	{
		AddPoolClass(pcClass->maiDerived.GetValue(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The fields and variables declared on a line whose type is a pool class
// (a CJobs* or a CWorkerThreadJobs) are slots; a function whose
// parameters name a pool class has a pool parameter.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::FindPoolDeclarations(void)
{
	CHashMapLongTemplate<int32>	cLines;
	CCPPIndexSymbol*			pcSymbol;
	SCPPIndexLocation*			psLocation;
	size						i;
	size						j;
	int32						iOne;
	CArrayChars					aszClasses;
	const char*					szKey;
	size						uiOpen;

	cLines.Init();
	aszClasses.Init();
	iOne = 1;
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		if (!(maiFlags.GetValue(i) & THREAD_MODEL_POOL_CLASS))
		{
			continue;
		}
		pcSymbol = mpcIndex->GetSymbol(i);
		aszClasses.Add(pcSymbol->mszKey.Text());
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole == CPPIR_Reference) && ((psLocation->uiUsage == CPPUT_Field) || (psLocation->uiUsage == CPPUT_Global)))
			{
				cLines.Put(GetLineKey(psLocation->uiFile, psLocation->iLine), &iOne);
			}
		}
	}

	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if ((pcSymbol->meKind == CPPSK_Field) || (pcSymbol->meKind == CPPSK_Variable))
		{
			for (j = 0; j < pcSymbol->NumLocations(); j++)
			{
				psLocation = pcSymbol->GetLocation(j);
				if (((psLocation->uiRole == CPPIR_Declaration) || (psLocation->uiRole == CPPIR_Definition)) && (cLines.Get(GetLineKey(psLocation->uiFile, psLocation->iLine)) != NULL))
				{
					maiFlags.SetValue(i, maiFlags.GetValue(i) | THREAD_MODEL_SLOT);
					break;
				}
			}
		}
		else if (IsCPPFunctionKind(pcSymbol->meKind))
		{
			szKey = pcSymbol->mszKey.Text();
			CAnalysis::FindFunctionName(szKey, &uiOpen);
			for (j = 0; j < aszClasses.NumElements(); j++)
			{
				if (ContainsWholeWord(&szKey[uiOpen], aszClasses.Get(j)->Text()))
				{
					maiFlags.SetValue(i, maiFlags.GetValue(i) | THREAD_MODEL_PARAMETER);
					break;
				}
			}
		}
	}
	aszClasses.Kill();
	cLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every name a function's body refers to, in order of place.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::GatherReferences(void)
{
	CCPPIndexSymbol*		pcSymbol;
	SCPPIndexLocation*		psLocation;
	SThreadModelReference*	psReference;
	size					i;
	size					j;

	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole != CPPIR_Reference) || (psLocation->uiUsage == CPPUT_Documentation) || (psLocation->iContainer < 0))
			{
				continue;
			}
			if (!IsCPPFunctionKind(mpcIndex->GetSymbol(psLocation->iContainer)->meKind))
			{
				continue;
			}
			psReference = masReferences.Add();
			psReference->iContainer = psLocation->iContainer;
			psReference->uiFile = psLocation->uiFile;
			psReference->iLine = psLocation->iLine;
			psReference->iColumn = psLocation->iColumn;
			psReference->iLength = psLocation->iLength;
			psReference->iSymbol = (int32)i;
			psReference->uiUsage = psLocation->uiUsage;
		}
	}
	masReferences.QuickSort(CompareThreadModelReferences);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::ReadCalls(void)
{
	SThreadModelReference*	psReference;
	size					i;
	CCPPIndexSymbol*		pcSymbol;

	for (i = 0; i < masReferences.NumElements(); i++)
	{
		psReference = masReferences.Get(i);
		pcSymbol = mpcIndex->GetSymbol(psReference->iSymbol);
		if ((psReference->uiUsage == CPPUT_Call) && IsCPPFunctionKind(pcSymbol->meKind))
		{
			if (!IsDependentCall(i))
			{
				ReadCall(i, psReference);
			}
		}
		else if ((psReference->uiUsage == CPPUT_Write) && (maiFlags.GetValue(psReference->iSymbol) & THREAD_MODEL_SLOT))
		{
			ReadWrite(i, psReference);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each class's Init functions (Class::Init, every overload), for the
// calls an object allocator makes (IsObjectMalloc).
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::FindInits(void)
{
	CCPPIndexSymbol*	pcSymbol;
	CArrayInt64			aiPairs;	//Each Init: its class in the top half, itself in the bottom.
	size				i;
	int32				iClass;
	int32				iLast;
	size				uiName;
	size				uiOpen;
	const char*			szKey;

	aiPairs.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind))
		{
			continue;
		}
		szKey = pcSymbol->mszKey.Text();
		uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
		if ((uiName < 2) || (uiOpen - uiName != 4) || (strncmp(&szKey[uiName], "Init", 4) != 0))
		{
			continue;
		}
		iClass = FindClassOf(pcSymbol);
		if (iClass >= 0)
		{
			aiPairs.Add((((int64)iClass) << 32) | (uint32)i);
		}
	}
	aiPairs.QuickSort();

	maiFirstInits.Resize(mpcIndex->NumSymbols());
	maiFirstInits.SetArrayValues(-1);
	iLast = -1;
	for (i = 0; i < aiPairs.NumElements(); i++)
	{
		iClass = (int32)(aiPairs.GetValue(i) >> 32);
		if (iClass != iLast)
		{
			if (iLast >= 0)
			{
				maiInits.Add(-1);
			}
			maiFirstInits.SetValue(iClass, (int32)maiInits.NumElements());
			iLast = iClass;
		}
		maiInits.Add((int32)(aiPairs.GetValue(i) & 0xFFFFFFFF));
	}
	if (iLast >= 0)
	{
		maiInits.Add(-1);
	}
	aiPairs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One of StandardLib's object allocators, a free function template that
// makes an object and calls its Init, known by its name: O, then P, T or L
// (persistent, transient, or the lifetime given), then N or nothing (named),
// then Malloc and anything after it (OPMalloc, OTNMalloc, OLMallocHeldIn),
// but not a name ending NoI, which makes an object without calling Init.
//
//////////////////////////////////////////////////////////////////////////
bool CThreadModel::IsObjectMalloc(CCPPIndexSymbol* pcFunction)
{
	const char*	szKey;
	size		uiName;
	size		uiOpen;
	size		uiMalloc;

	szKey = pcFunction->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	if ((uiName != 0) || (szKey[0] != 'O') || (strchr("PTL", szKey[1]) == NULL) || (szKey[1] == '\0'))
	{
		return false;
	}
	uiMalloc = (szKey[2] == 'N') ? 3 : 2;
	if ((uiOpen < uiMalloc + 6) || (strncmp(&szKey[uiMalloc], "Malloc", 6) != 0))
	{
		return false;
	}
	return (uiOpen < uiMalloc + 9) || (strncmp(&szKey[uiOpen - 3], "NoI", 3) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The class named right after a call's <, past the namespaces and classes
// qualifying it: OPMalloc<CApp>(), OTMalloc<NS::CApp>().  -1 if there is
// none.
//
//////////////////////////////////////////////////////////////////////////
int32 CThreadModel::FindTemplateArgument(size uiReference)
{
	SThreadModelReference*	psCall;
	SThreadModelReference*	psArgument;
	CCPPIndexSymbol*		pcSymbol;
	size					i;
	int32					iEnd;
	int32					iGap;
	int32					iClass;

	psCall = masReferences.Get(uiReference);
	iEnd = psCall->iColumn + psCall->iLength;
	iGap = 1;
	iClass = -1;
	for (i = uiReference + 1; i < masReferences.NumElements(); i++)
	{
		psArgument = masReferences.Get(i);
		if ((psArgument->iContainer != psCall->iContainer) || (psArgument->uiFile != psCall->uiFile) || (psArgument->iLine != psCall->iLine))
		{
			break;
		}
		if (psArgument->iColumn < iEnd + iGap)
		{
			continue;
		}
		if (psArgument->iColumn > iEnd + iGap)
		{
			break;
		}
		pcSymbol = mpcIndex->GetSymbol(psArgument->iSymbol);
		if (pcSymbol->meKind == CPPSK_Namespace)
		{
			iEnd = psArgument->iColumn + psArgument->iLength;
			iGap = 2;
			continue;
		}
		if (!IsCPPClassKind(pcSymbol->meKind))
		{
			break;
		}
		iClass = psArgument->iSymbol;
		iEnd = psArgument->iColumn + psArgument->iLength;
		iGap = 2;
	}
	return iClass;
}


//////////////////////////////////////////////////////////////////////////
//
// iCaller calls the class's Init functions at the place, or those of the
// nearest base that has one, as an object allocator does.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::AddInitCalls(int32 iCaller, int32 iClass, SThreadModelReference* psPlace)
{
	CCPPIndexSymbol*	pcClass;
	size				i;
	int32				iFirst;

	if (iClass < 0)
	{
		return;
	}
	iFirst = maiFirstInits.GetValue(iClass);
	if (iFirst >= 0)
	{
		for (i = (size)iFirst; maiInits.GetValue(i) >= 0; i++)
		{
			AddCall(iCaller, maiInits.GetValue(i), psPlace);
		}
		return;
	}
	pcClass = mpcIndex->GetSymbol(iClass);
	for (i = 0; i < pcClass->maiBases.NumElements(); i++)
	{
		AddInitCalls(iCaller, pcClass->maiBases.GetValue(i), psPlace);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A call in a template's body that calls another function at the same
// place: the index joins a template's instantiations, so a call that
// depends on its parameters (pObject->Init in OLMalloc) calls every
// class's function there.  Which one runs isn't known: it isn't read.
//
//////////////////////////////////////////////////////////////////////////
bool CThreadModel::IsDependentCall(size uiReference)
{
	SThreadModelReference*	psCall;
	SThreadModelReference*	psOther;
	size					i;

	psCall = masReferences.Get(uiReference);
	for (i = uiReference - 1; i <= uiReference + 1; i += 2)
	{
		if (i >= masReferences.NumElements())
		{
			continue;
		}
		psOther = masReferences.Get(i);
		if ((psOther->iContainer == psCall->iContainer) && (psOther->uiFile == psCall->uiFile) && (psOther->iLine == psCall->iLine) && (psOther->iColumn == psCall->iColumn) &&
			(psOther->iSymbol != psCall->iSymbol) && (psOther->uiUsage == CPPUT_Call))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A call: an edge of the call graph (and one to each override of a
// virtual called), and maybe a start, a wait or a pool handed on.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::ReadCall(size uiReference, SThreadModelReference* psCall)
{
	CCPPIndexSymbol*	pcCalled;
	int32				iCalled;
	int32				iContainer;
	bool				bStart;
	int32				iObject;
	int32				iFunction;
	int32				iArgument;
	int64				iWaits;
	int32				iThread;
	EThreadModelSource	eSource;
	int32				iSource;

	iCalled = psCall->iSymbol;
	iContainer = psCall->iContainer;
	pcCalled = mpcIndex->GetSymbol(iCalled);
	AddCall(iContainer, iCalled, psCall);
	if (IsObjectMalloc(pcCalled))
	{
		AddInitCalls(iContainer, FindTemplateArgument(uiReference), psCall);
	}

	if (IsPoolOperation(pcCalled, &bStart))
	{
		iObject = FindObject(uiReference);
		if (iObject >= 0)
		{
			eSource = TMS_Slot;
			iSource = iObject;
		}
		else if (maiFlags.GetValue(iContainer) & THREAD_MODEL_PARAMETER)
		{
			eSource = TMS_Parameter;
			iSource = iContainer;
		}
		else
		{
			eSource = TMS_None;
			iSource = -1;
		}
		if (bStart)
		{
			iFunction = FindArgument(uiReference, true);
			if (iFunction >= 0)
			{
				AddOperation(true, psCall, iFunction, eSource, iSource);
			}
		}
		else
		{
			AddOperation(false, psCall, -1, eSource, iSource);
		}
	}

	if (maiRuns.GetValue(iCalled) >= 0)
	{
		iFunction = FindArgument(uiReference, true);
		if (iFunction >= 0)
		{
			AddOperation(true, psCall, iFunction, TMS_Thread, maiRuns.GetValue(iCalled));
		}
	}

	iWaits = maiWaits.GetValue(iCalled);
	for (iThread = 0; iWaits != 0; iThread++)
	{
		if (iWaits & ThreadBit(iThread))
		{
			AddOperation(false, psCall, -1, TMS_Thread, iThread);
			iWaits &= ~ThreadBit(iThread);
		}
	}

	if (maiFlags.GetValue(iCalled) & THREAD_MODEL_PARAMETER)
	{
		iArgument = FindArgument(uiReference, false);
		if (iArgument >= 0)
		{
			AddFlow(TMS_Slot, iArgument, TMS_Parameter, iCalled);
		}
		else if (maiFlags.GetValue(iContainer) & THREAD_MODEL_PARAMETER)
		{
			AddFlow(TMS_Parameter, iContainer, TMS_Parameter, iCalled);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A slot assigned: it holds what it is given, another slot, or else the
// function's pool parameter (mpcJobs = pcJobs).
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::ReadWrite(size uiReference, SThreadModelReference* psWrite)
{
	int32	iFrom;

	iFrom = FindArgument(uiReference, false);
	if (iFrom >= 0)
	{
		AddFlow(TMS_Slot, iFrom, TMS_Slot, psWrite->iSymbol);
	}
	else if (maiFlags.GetValue(psWrite->iContainer) & THREAD_MODEL_PARAMETER)
	{
		AddFlow(TMS_Parameter, psWrite->iContainer, TMS_Slot, psWrite->iSymbol);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// iCaller calls iCalled, and each override of it in its class's derived
// classes, unless there are more than THREAD_MODEL_MAX_OVERRIDES.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::AddCall(int32 iCaller, int32 iCalled, SThreadModelReference* psPlace)
{
	SThreadModelCall*	psCall;
	CCPPIndexSymbol*	pcCalled;
	CArrayInt			aiFamily;
	int32				iStart;
	int32				iCount;
	int32				iClass;
	int32				iOverride;
	size				i;

	pcCalled = mpcIndex->GetSymbol(iCalled);
	iStart = maiOverrideStart.GetValue(iCalled);
	if (iStart < 0)
	{
		iStart = (int32)maiOverrides.NumElements();
		maiOverrideStart.SetValue(iCalled, iStart);
		maiOverrides.Add(0);
		iClass = FindClassOf(pcCalled);
		if (iClass >= 0)
		{
			aiFamily.Init();
			mpcIndex->FindOverrides(pcCalled, &aiFamily);
			for (i = 0; i < aiFamily.NumElements(); i++)
			{
				iOverride = aiFamily.GetValue(i);
				if ((iOverride != iCalled) && IsDescendant(FindClassOf(mpcIndex->GetSymbol(iOverride)), iClass))
				{
					maiOverrides.Add(iOverride);
				}
			}
			aiFamily.Kill();
			if ((int32)maiOverrides.NumElements() - iStart - 1 > THREAD_MODEL_MAX_OVERRIDES)
			{
				maiOverrides.Resize(iStart + 1);
			}
			maiOverrides.SetValue(iStart, (int32)maiOverrides.NumElements() - iStart - 1);
		}
	}

	iCount = maiOverrides.GetValue(iStart);
	for (i = 0; i <= (size)iCount; i++)
	{
		psCall = masCalls.Add();
		psCall->iCaller = iCaller;
		psCall->iCalled = (i == 0) ? iCalled : maiOverrides.GetValue(iStart + i);
		psCall->uiFile = psPlace->uiFile;
		psCall->iLine = psPlace->iLine;
		psCall->iColumn = psPlace->iColumn;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::AddOperation(bool bStart, SThreadModelReference* psCall, int32 iFunction, EThreadModelSource eSource, int32 iSource)
{
	SThreadModelOperation*	psOperation;

	psOperation = masOperations.Add();
	psOperation->bStart = bStart;
	psOperation->iContainer = psCall->iContainer;
	psOperation->iCalled = psCall->iSymbol;
	psOperation->iFunction = iFunction;
	psOperation->eSource = eSource;
	psOperation->iSource = iSource;
	psOperation->uiFile = psCall->uiFile;
	psOperation->iLine = psCall->iLine;
	psOperation->iColumn = psCall->iColumn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::AddFlow(EThreadModelSource eFrom, int32 iFrom, EThreadModelSource eTo, int32 iTo)
{
	SThreadModelFlow*	psFlow;

	psFlow = masFlows.Add();
	psFlow->eFrom = eFrom;
	psFlow->iFrom = iFrom;
	psFlow->eTo = eTo;
	psFlow->iTo = iTo;
}


//////////////////////////////////////////////////////////////////////////
//
// A pool class's Run or Start (a start), or its Wait or Join (a wait).
//
//////////////////////////////////////////////////////////////////////////
bool CThreadModel::IsPoolOperation(CCPPIndexSymbol* pcFunction, bool* pbStart)
{
	const char*	szKey;
	size		uiName;
	size		uiOpen;
	int32		iClass;
	CChars		szName;

	szKey = pcFunction->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	if (uiName == 0)
	{
		return false;
	}
	szName.Init(szKey, uiName, uiOpen);
	if (szName.Equals("Run") || szName.Equals("Start"))
	{
		*pbStart = true;
	}
	else if (szName.Equals("Wait") || szName.Equals("Join"))
	{
		*pbStart = false;
	}
	else
	{
		szName.Kill();
		return false;
	}
	szName.Kill();
	iClass = FindClassOf(pcFunction);
	return (iClass >= 0) && (maiFlags.GetValue(iClass) & THREAD_MODEL_POOL_CLASS);
}


//////////////////////////////////////////////////////////////////////////
//
// iClass is iAncestor or derives from it.
//
//////////////////////////////////////////////////////////////////////////
bool CThreadModel::IsDescendant(int32 iClass, int32 iAncestor)
{
	CCPPIndexSymbol*	pcClass;
	size				i;

	if (iClass < 0)
	{
		return false;
	}
	if (iClass == iAncestor)
	{
		return true;
	}
	pcClass = mpcIndex->GetSymbol(iClass);
	for (i = 0; i < pcClass->maiBases.NumElements(); i++)
	{
		if (IsDescendant(pcClass->maiBases.GetValue(i), iAncestor))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A member function's class, -1 for a free function.
//
//////////////////////////////////////////////////////////////////////////
int32 CThreadModel::FindClassOf(CCPPIndexSymbol* pcFunction)
{
	const char*	szKey;
	size		uiName;
	size		uiOpen;
	CChars		szClass;
	int32		iClass;

	szKey = pcFunction->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	if (uiName < 2)
	{
		return -1;
	}
	szClass.Init(szKey, 0, uiName - 2);
	iClass = mpcIndex->FindSymbolIndex(szClass.Text());
	szClass.Kill();
	if ((iClass >= 0) && !IsCPPClassKind(mpcIndex->GetSymbol(iClass)->meKind))
	{
		return -1;
	}
	return iClass;
}


//////////////////////////////////////////////////////////////////////////
//
// The slot a call's object is (mcJobs.Run, mpcJobs->Wait), -1 if it isn't
// one.
//
//////////////////////////////////////////////////////////////////////////
int32 CThreadModel::FindObject(size uiReference)
{
	int32	iObject;

	iObject = FindObjectBefore(uiReference);
	if ((iObject >= 0) && (maiFlags.GetValue(iObject) & THREAD_MODEL_SLOT))
	{
		return iObject;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// What a reference is a member of: the name right before it, then . or
// -> (mcLock.Lock, pcModel->mcFiles).  -1 if there is none, or it isn't
// indexed (a parameter or a local).
//
//////////////////////////////////////////////////////////////////////////
int32 CThreadModel::FindObjectBefore(size uiReference)
{
	SThreadModelReference*	psCall;
	SThreadModelReference*	psObject;
	size					i;
	int32					iEnd;

	psCall = masReferences.Get(uiReference);
	for (i = uiReference; i > 0; i--)
	{
		psObject = masReferences.Get(i - 1);
		if ((psObject->iContainer != psCall->iContainer) || (psObject->uiFile != psCall->uiFile) || (psObject->iLine != psCall->iLine))
		{
			return -1;
		}
		if (psObject->iColumn >= psCall->iColumn)
		{
			continue;
		}
		iEnd = psObject->iColumn + psObject->iLength;
		if ((iEnd + 1 == psCall->iColumn) || (iEnd + 2 == psCall->iColumn))
		{
			return psObject->iSymbol;
		}
		return -1;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A call's first argument, the name right after its ( or (&, past the
// classes and namespaces qualifying it (::): a function given (bFunction:
// named, not called) or a slot.  -1 if it isn't one.  Also what a slot
// written is assigned, the name after its = or = & (mpcJobs = &mcJobs).
//
//////////////////////////////////////////////////////////////////////////
int32 CThreadModel::FindArgument(size uiReference, bool bFunction)
{
	SThreadModelReference*	psCall;
	SThreadModelReference*	psArgument;
	CCPPIndexSymbol*		pcSymbol;
	size					i;
	int32					iEnd;
	int32					iGap;

	psCall = masReferences.Get(uiReference);
	iEnd = psCall->iColumn + psCall->iLength;
	iGap = (psCall->uiUsage == CPPUT_Write) ? 3 : 1;
	for (i = uiReference + 1; i < masReferences.NumElements(); i++)
	{
		psArgument = masReferences.Get(i);
		if ((psArgument->iContainer != psCall->iContainer) || (psArgument->uiFile != psCall->uiFile) || (psArgument->iLine != psCall->iLine))
		{
			return -1;
		}
		if (psArgument->iColumn < iEnd + iGap)
		{
			continue;
		}
		if (psArgument->iColumn > iEnd + iGap + 1)
		{
			return -1;
		}
		pcSymbol = mpcIndex->GetSymbol(psArgument->iSymbol);
		if ((pcSymbol->meKind == CPPSK_Namespace) || IsCPPClassKind(pcSymbol->meKind))
		{
			iEnd = psArgument->iColumn + psArgument->iLength;
			iGap = 2;
			continue;
		}
		if (bFunction)
		{
			return (IsCPPFunctionKind(pcSymbol->meKind) && (psArgument->uiUsage != CPPUT_Call)) ? psArgument->iSymbol : -1;
		}
		return (maiFlags.GetValue(psArgument->iSymbol) & THREAD_MODEL_SLOT) ? psArgument->iSymbol : -1;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Each slot and pool parameter takes the threads of what flows into it,
// until nothing changes.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::Flow(void)
{
	SThreadModelFlow*	psFlow;
	bool				bChanged;
	size				i;
	int64				iFrom;
	int64				iTo;

	do
	{
		bChanged = false;
		for (i = 0; i < masFlows.NumElements(); i++)
		{
			psFlow = masFlows.Get(i);
			iFrom = GetSourceThreads(psFlow->eFrom, psFlow->iFrom);
			iTo = maiHeld.GetValue(psFlow->iTo);
			if ((iFrom & iTo) != iFrom)
			{
				maiHeld.SetValue(psFlow->iTo, iTo | iFrom);
				bChanged = true;
			}
		}
	}
	while (bChanged);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CThreadModel::GetSourceThreads(EThreadModelSource eSource, int32 iSource)
{
	if ((eSource == TMS_Slot) || (eSource == TMS_Parameter))
	{
		return maiHeld.GetValue(iSource);
	}
	else if (eSource == TMS_Thread)
	{
		return ThreadBit(iSource);
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Each start and wait once for each thread it acts on.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::PlaceOperations(void)
{
	SThreadModelOperation*	psOperation;
	SThreadModelPlace*		psPlace;
	size					i;
	int64					iThreads;
	int32					iThread;

	for (i = 0; i < masOperations.NumElements(); i++)
	{
		psOperation = masOperations.Get(i);
		iThreads = GetSourceThreads(psOperation->eSource, psOperation->iSource);
		for (iThread = 0; iThreads != 0; iThread++)
		{
			if (!(iThreads & ThreadBit(iThread)))
			{
				continue;
			}
			iThreads &= ~ThreadBit(iThread);
			psPlace = psOperation->bStart ? masStartPlaces.Add() : masWaitPlaces.Add();
			psPlace->iContainer = psOperation->iContainer;
			psPlace->iCalled = psOperation->iCalled;
			psPlace->iFunction = psOperation->iFunction;
			psPlace->iThread = iThread;
			psPlace->uiFile = psOperation->uiFile;
			psPlace->iLine = psOperation->iLine;
			psPlace->iColumn = psOperation->iColumn;
			if (psOperation->bStart)
			{
				maiStarts.SetValue(psOperation->iFunction, maiStarts.GetValue(psOperation->iFunction) | ThreadBit(iThread));
			}
			else
			{
				maiWaitedFor.SetValue(psOperation->iContainer, maiWaitedFor.GetValue(psOperation->iContainer) | ThreadBit(iThread));
			}
		}
	}
	masStartPlaces.QuickSort(CompareThreadModelPlaces);
	masWaitPlaces.QuickSort(CompareThreadModelPlaces);
}


//////////////////////////////////////////////////////////////////////////
//
// The calls in order of caller, each function's first found by index.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::IndexCalls(void)
{
	size	i;
	size	uiCall;

	masCalls.QuickSort(CompareThreadModelCalls);
	maiFirstCalls.Resize(mpcIndex->NumSymbols() + 1);
	uiCall = 0;
	for (i = 0; i <= mpcIndex->NumSymbols(); i++)
	{
		while ((uiCall < masCalls.NumElements()) && (masCalls.Get(uiCall)->iCaller < (int32)i))
		{
			uiCall++;
		}
		maiFirstCalls.SetValue(i, (int32)uiCall);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each start's threads go to every function it calls, not past another
// start; then each function no start reaches is Window's, and so is
// every function it calls, but for FindOffWindow's.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::Infer(void)
{
	size		i;
	size		uiSymbols;
	CArrayInt	aiOffWindow;

	uiSymbols = mpcIndex->NumSymbols();
	for (i = 0; i < uiSymbols; i++)
	{
		if (maiStarts.GetValue(i) != 0)
		{
			Spread((int32)i, maiStarts.GetValue(i));
		}
	}
	FindOffWindow(&aiOffWindow);
	for (i = 0; i < uiSymbols; i++)
	{
		if ((maiThreads.GetValue(i) == 0) && IsCPPFunctionKind(mpcIndex->GetSymbol(i)->meKind) && (aiOffWindow.GetValue(i) == 0))
		{
			Spread((int32)i, ThreadBit(THREAD_MODEL_WINDOW));
		}
	}
	aiOffWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each function no start reaches that isn't the window's either: not 0 in
// paiDest.  A test's, or one only tests and such functions call: a test is
// its own program (the emulator's tests call its video board, which only
// the runner does in the emulator).  And a library's that nothing can call
// (FindCallable), or only such functions do: a program or a test that the
// index hasn't read calls it, if anything does.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::FindOffWindow(CArrayInt* paiDest)
{
	CArrayInt			aiCallers;
	CArrayInt			aiCallable;
	SThreadModelCall*	psCall;
	size				uiSymbols;
	size				i;
	int					iCallers;
	int					iOff;
	bool				bChanged;

	uiSymbols = mpcIndex->NumSymbols();
	paiDest->Init();
	paiDest->Resize(uiSymbols);
	paiDest->SetArrayValues(0);
	aiCallers.Init();
	aiCallers.Resize(uiSymbols);
	FindCallable(&aiCallable);
	for (i = 0; i < uiSymbols; i++)
	{
		if (IsCPPFunctionKind(mpcIndex->GetSymbol(i)->meKind) && IsTestFunction(mpcIndex->GetSymbol(i)))
		{
			paiDest->SetValue(i, THREAD_MODEL_TEST_CALLER);
		}
	}
	do
	{
		bChanged = false;
		aiCallers.SetArrayValues(0);
		for (i = 0; i < masCalls.NumElements(); i++)
		{
			psCall = masCalls.Get(i);
			if (psCall->iCaller != psCall->iCalled)
			{
				iOff = paiDest->GetValue(psCall->iCaller);
				aiCallers.SetValue(psCall->iCalled, aiCallers.GetValue(psCall->iCalled) | ((iOff != 0) ? iOff : THREAD_MODEL_OTHER_CALLER));
			}
		}
		for (i = 0; i < uiSymbols; i++)
		{
			iCallers = aiCallers.GetValue(i);
			if ((paiDest->GetValue(i) != 0) || (iCallers & THREAD_MODEL_OTHER_CALLER))
			{
				continue;
			}
			if (iCallers == THREAD_MODEL_TEST_CALLER)
			{
				paiDest->SetValue(i, THREAD_MODEL_TEST_CALLER);
				bChanged = true;
			}
			else if (aiCallable.GetValue(i) == 0)
			{
				//Asked of these few alone, as it goes through the classes.
				if (CAnalysis::IsOverride(mpcIndex, mpcIndex->GetSymbol(i)))
				{
					aiCallable.SetValue(i, 1);
					continue;
				}
				paiDest->SetValue(i, THREAD_MODEL_DEAD_CALLER);
				bChanged = true;
			}
		}
	}
	while (bChanged);
	aiCallable.Kill();
	aiCallers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The functions that something the calls don't show may call, 1 in
// paiDest: all of them if the analysis knows no program's files, as then
// nothing says which are a library's.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::FindCallable(CArrayInt* paiDest)
{
	SThreadModelReference*	psReference;
	size					i;

	paiDest->Init();
	paiDest->Resize(mpcIndex->NumSymbols());
	paiDest->SetArrayValues(1);
	if ((mpcAnalysis == NULL) || !mpcAnalysis->HasProgramFiles())
	{
		return;
	}
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		if (IsCPPFunctionKind(mpcIndex->GetSymbol(i)->meKind) && !IsCallable((int32)i))
		{
			paiDest->SetValue(i, 0);
		}
	}
	for (i = 0; i < masReferences.NumElements(); i++)
	{
		psReference = masReferences.Get(i);
		if ((psReference->uiUsage == CPPUT_Call) && (paiDest->GetValue(psReference->iSymbol) == 0) && IsDependentCall(i))
		{
			paiDest->SetValue(psReference->iSymbol, 1);
		}
	}
	FindUnreadCalls(paiDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function may be called by more than the index's calls of it:
// a program's (its own code is all there is, so what nothing calls is an
// entry or a handler); a virtual, a constructor, destructor or operator;
// one with C linkage or that a macro wrote; one a thread starts at; or one
// named anywhere but in a call in a function, as where its address is
// taken.
//
//////////////////////////////////////////////////////////////////////////
bool CThreadModel::IsCallable(int32 iFunction)
{
	CCPPIndexSymbol*	pcFunction;
	SCPPIndexLocation*	psLocation;
	const char*			szKey;
	size				uiOpen;
	size				i;

	pcFunction = mpcIndex->GetSymbol((size)iFunction);
	szKey = pcFunction->mszKey.Text();
	if (pcFunction->mbVirtual || (maiStarts.GetValue(iFunction) != 0) || CAnalysis::IsSpecialMember(szKey) || IsProgramEntry(pcFunction))
	{
		return true;
	}
	if (strncmp(&szKey[CAnalysis::FindFunctionName(szKey, &uiOpen)], "operator", 8) == 0)
	{
		return true;
	}
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if (psLocation->uiRole != CPPIR_Reference)
		{
			if ((psLocation->uiFlags & (CPPIF_C_LINKAGE | CPPIF_MACRO)) || mpcAnalysis->IsProgramFile(mpcIndex->GetFileName(psLocation->uiFile)))
			{
				return true;
			}
		}
		else if (psLocation->uiUsage != CPPUT_Documentation)
		{
			if ((psLocation->uiUsage != CPPUT_Call) || (psLocation->iContainer < 0) || !IsCPPFunctionKind(mpcIndex->GetSymbol(psLocation->iContainer)->meKind))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The index misses some calls (through a getter's result, in a macro): a
// function's body has a name there that the index has no reference for.
// The functions with such a name are callable too (paiCallable), whichever
// class's was meant.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::FindUnreadCalls(CArrayInt* paiCallable)
{
	CHashMapString<int32>		cNames;		//Each name of a function that isn't callable yet: its place in aiUnread.
	CHashMapString<int32>		cBodies;	//Each function that refers to one of the names, as its body has it.
	CHashMapLongTemplate<int32>	cRead;		//The body's in the top half, the name in the bottom.
	CArrayInt					aiNames;	//Each symbol's name in cNames, or -1.
	CArrayInt					aiTexts;	//Each of the bodies' texts' name in cNames, or -1.
	CArrayInt					aiUnread;
	CCPPIndexSymbol*			pcSymbol;
	CCPPIndexBodies*			pcBodies;
	SCPPIndexBody*				psBody;
	SThreadModelReference*		psReference;
	CChars						szName;
	int32*						piFound;
	int32						iBody;
	int32						iContainer;
	int32						iName;
	int32						iToken;
	size						uiOpen;
	size						i;
	size						j;

	cNames.Init();
	cBodies.Init();
	cRead.Init();
	aiNames.Init();
	aiTexts.Init();
	aiUnread.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		if (paiCallable->GetValue(i) == 0)
		{
			CAnalysis::InitFunctionName(&szName, mpcIndex->GetSymbol(i)->mszKey.Text());
			if (cNames.Get(szName.Text()) == NULL)
			{
				iName = (int32)aiUnread.NumElements();
				cNames.Put(szName.Text(), &iName);
				aiUnread.Add(0);
			}
			szName.Kill();
		}
	}
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (IsCPPFunctionKind(pcSymbol->meKind))
		{
			CAnalysis::InitFunctionName(&szName, pcSymbol->mszKey.Text());
		}
		else
		{
			szName.Init(CAnalysis::GetLocalName(pcSymbol));
		}
		piFound = cNames.Get(szName.Text());
		aiNames.Add(piFound ? *piFound : -1);
		szName.Kill();
	}

	iContainer = -1;
	iBody = -1;
	for (i = 0; i < masReferences.NumElements(); i++)
	{
		psReference = masReferences.Get(i);
		iName = aiNames.GetValue(psReference->iSymbol);
		if (iName < 0)
		{
			continue;
		}
		if (psReference->iContainer != iContainer)
		{
			iContainer = psReference->iContainer;
			pcSymbol = mpcIndex->GetSymbol((size)iContainer);
			CAnalysis::FindFunctionName(pcSymbol->mszKey.Text(), &uiOpen);
			szName.Init(pcSymbol->mszKey.Text(), 0, uiOpen);
			piFound = cBodies.Get(szName.Text());
			iBody = piFound ? *piFound : (int32)cBodies.NumElements();
			if (piFound == NULL)
			{
				cBodies.Put(szName.Text(), &iBody);
			}
			szName.Kill();
		}
		cRead.Put((((int64)iBody) << 32) | (uint32)iName, &iName);
	}

	pcBodies = mpcIndex->GetBodies();
	for (i = 0; i < pcBodies->NumTexts(); i++)
	{
		piFound = cNames.Get(pcBodies->GetText((int32)(i << CPP_BODY_TOKEN_KIND_BITS)));
		aiTexts.Add(piFound ? *piFound : -1);
	}
	for (i = 0; i < pcBodies->NumBodies(); i++)
	{
		psBody = pcBodies->GetBody(i);
		piFound = cBodies.Get(psBody->szName.Text());
		iBody = piFound ? *piFound : -1;
		for (j = 0; j < psBody->maiTokens.NumElements(); j++)
		{
			iToken = psBody->maiTokens.GetValue(j);
			iName = ((iToken & CPP_BODY_TOKEN_KIND_MASK) == CPPBT_Fixed) ? aiTexts.GetValue((size)(iToken >> CPP_BODY_TOKEN_KIND_BITS)) : -1;
			if ((iName >= 0) && (aiUnread.GetValue(iName) == 0) && ((iBody < 0) || (cRead.Get((((int64)iBody) << 32) | (uint32)iName) == NULL)))
			{
				aiUnread.SetValue(iName, 1);
			}
		}
	}
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		if ((paiCallable->GetValue(i) == 0) && (aiUnread.GetValue(aiNames.GetValue(i)) != 0))
		{
			paiCallable->SetValue(i, 1);
		}
	}
	aiUnread.Kill();
	aiTexts.Kill();
	aiNames.Kill();
	cRead.Kill();
	cBodies.Kill();
	cNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Declared or defined in a test's file: CAnalysis::IsTestFile's, or one
// in a folder (HCP65's TestHCP65Lib), or itself, whose name starts Test.
//
//////////////////////////////////////////////////////////////////////////
bool CThreadModel::IsTestFunction(CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psLocation;
	const char*			szFileName;
	size				i;

	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole != CPPIR_Declaration) && (psLocation->uiRole != CPPIR_Definition))
		{
			continue;
		}
		szFileName = mpcIndex->GetFileName(psLocation->uiFile);
		if (CAnalysis::HasPathPart(szFileName, "Test", false))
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
void CThreadModel::Spread(int32 iFrom, int64 iThreads)
{
	CArrayInt			aiStack;
	SThreadModelCall*	psCall;
	int32				iFunction;
	int32				iCalled;
	size				i;
	size				uiEnd;

	aiStack.Init();
	maiThreads.SetValue(iFrom, maiThreads.GetValue(iFrom) | iThreads);
	aiStack.Push(iFrom);
	while (aiStack.NumElements() > 0)
	{
		iFunction = aiStack.Pop();
		uiEnd = EndCall(iFunction);
		for (i = FirstCall(iFunction); i < uiEnd; i++)
		{
			psCall = masCalls.Get(i);
			iCalled = psCall->iCalled;
			if ((maiStarts.GetValue(iCalled) != 0) || ((maiThreads.GetValue(iCalled) & iThreads) == iThreads))
			{
				continue;
			}
			maiThreads.SetValue(iCalled, maiThreads.GetValue(iCalled) | iThreads);
			aiStack.Push(iCalled);
		}
	}
	aiStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Which threads are quiet where: each
// function's starts, waits and calls in order of place, what each
// function leaves its threads as, and what they are at each function's
// entry on each thread it runs on.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::Order(void)
{
	size	uiSymbols;
	int32	iThread;

	uiSymbols = mpcIndex->NumSymbols();
	GatherEvents();
	FindEffects();
	maiQuietEntry.Resize(uiSymbols * maszThreads.NumElements());
	maiQuietEntry.SetArrayValues(0);
	for (iThread = 0; iThread < (int32)maszThreads.NumElements(); iThread++)
	{
		FindEntries(iThread);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each call, start and wait as an event of the function it is in, in
// order of function and place, each function's first found by index.  A
// wait for Window (the runner's THREAD_WAITS(Window), waiting while the
// window pauses it) isn't one: the window's thread is never quiet.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::GatherEvents(void)
{
	SThreadModelCall*	psCall;
	SThreadModelPlace*	psPlace;
	size				i;
	size				uiEvent;

	for (i = 0; i < masCalls.NumElements(); i++)
	{
		psCall = masCalls.Get(i);
		AddEvent(psCall->iCaller, psCall->uiFile, psCall->iLine, psCall->iColumn, psCall->iCalled, 0, 0);
	}
	for (i = 0; i < masStartPlaces.NumElements(); i++)
	{
		psPlace = masStartPlaces.Get(i);
		AddEvent(psPlace->iContainer, psPlace->uiFile, psPlace->iLine, psPlace->iColumn, -1, 0, ThreadBit(psPlace->iThread));
	}
	for (i = 0; i < masWaitPlaces.NumElements(); i++)
	{
		psPlace = masWaitPlaces.Get(i);
		if (psPlace->iThread != THREAD_MODEL_WINDOW)
		{
			AddEvent(psPlace->iContainer, psPlace->uiFile, psPlace->iLine, psPlace->iColumn, -1, ThreadBit(psPlace->iThread), 0);
		}
	}
	masEvents.QuickSort(CompareThreadModelEvents);

	maiFirstEvents.Resize(mpcIndex->NumSymbols() + 1);
	uiEvent = 0;
	for (i = 0; i <= mpcIndex->NumSymbols(); i++)
	{
		while ((uiEvent < masEvents.NumElements()) && (masEvents.Get(uiEvent)->iContainer < (int32)i))
		{
			uiEvent++;
		}
		maiFirstEvents.SetValue(i, (int32)uiEvent);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::AddEvent(int32 iContainer, uint32 uiFile, int32 iLine, int32 iColumn, int32 iCalled, int64 iQuiet, int64 iRunning)
{
	SThreadModelEvent*	psEvent;

	psEvent = masEvents.Add();
	psEvent->iContainer = iContainer;
	psEvent->uiFile = uiFile;
	psEvent->iLine = iLine;
	psEvent->iColumn = iColumn;
	psEvent->iCalled = iCalled;
	psEvent->iQuiet = iQuiet;
	psEvent->iRunning = iRunning;
}


//////////////////////////////////////////////////////////////////////////
//
// What each function leaves its threads as: a marked function what its
// mark says (THREAD_WAITS quiet, but never Window, THREAD_RUNS and
// THREAD_RESUMES running), any other what its events do, in order, until
// nothing changes.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::FindEffects(void)
{
	size		uiSymbols;
	size		i;
	size		uiEvent;
	size		uiEnd;
	int64		iQuiet;
	int64		iRunning;
	bool		bChanged;
	int			iPass;
	CArrayInt	aiMarked;

	uiSymbols = mpcIndex->NumSymbols();
	maiQuietAfter.Resize(uiSymbols);
	maiQuietAfter.SetArrayValues(0);
	maiRunningAfter.Resize(uiSymbols);
	maiRunningAfter.SetArrayValues(0);
	aiMarked.Init();
	aiMarked.Resize(uiSymbols);
	aiMarked.SetArrayValues(0);
	for (i = 0; i < uiSymbols; i++)
	{
		iRunning = maiResumes.GetValue(i);
		if (maiRuns.GetValue(i) >= 0)
		{
			iRunning |= ThreadBit(maiRuns.GetValue(i));
		}
		iQuiet = maiWaits.GetValue(i) & ~iRunning & ~ThreadBit(THREAD_MODEL_WINDOW);
		if ((iQuiet | iRunning) != 0)
		{
			maiQuietAfter.SetValue(i, iQuiet);
			maiRunningAfter.SetValue(i, iRunning);
			aiMarked.SetValue(i, 1);
		}
	}

	for (iPass = 0; iPass < THREAD_MODEL_MAX_PASSES; iPass++)
	{
		bChanged = false;
		for (i = 0; i < uiSymbols; i++)
		{
			uiEvent = (size)maiFirstEvents.GetValue(i);
			uiEnd = (size)maiFirstEvents.GetValue(i + 1);
			if ((uiEvent == uiEnd) || (aiMarked.GetValue(i) != 0))
			{
				continue;
			}
			iQuiet = 0;
			iRunning = 0;
			while (uiEvent < uiEnd)
			{
				uiEvent = ApplyEvents(uiEvent, uiEnd, &iQuiet, &iRunning);
			}
			if ((iQuiet != maiQuietAfter.GetValue(i)) || (iRunning != maiRunningAfter.GetValue(i)))
			{
				maiQuietAfter.SetValue(i, iQuiet);
				maiRunningAfter.SetValue(i, iRunning);
				bChanged = true;
			}
		}
		if (!bChanged)
		{
			break;
		}
	}
	aiMarked.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The threads quiet at each function's entry when it runs on iThread: at
// one nothing on iThread calls, or one started, none (all the others at
// the program's entry); at any other, those quiet at every call of it on
// iThread, until nothing changes.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::FindEntries(int32 iThread)
{
	size				uiSymbols;
	size				i;
	size				j;
	size				uiEvent;
	size				uiEnd;
	size				uiNext;
	size				uiBase;
	int64				iBit;
	int64				iAll;
	int64				iQuiet;
	int64				iRunning;
	SThreadModelCall*	psCall;
	SThreadModelEvent*	psEvent;
	CArrayInt			aiRoots;
	CArrayInt64			aiNew;
	bool				bChanged;
	int					iPass;

	uiSymbols = mpcIndex->NumSymbols();
	uiBase = (size)iThread * uiSymbols;
	iBit = ThreadBit(iThread);
	iAll = AllThreads();

	aiRoots.Init();
	aiRoots.Resize(uiSymbols);
	aiRoots.SetArrayValues(1);
	for (i = 0; i < masCalls.NumElements(); i++)
	{
		psCall = masCalls.Get(i);
		if ((maiThreads.GetValue(psCall->iCaller) & iBit) && (maiThreads.GetValue(psCall->iCalled) & iBit))
		{
			aiRoots.SetValue(psCall->iCalled, 0);
		}
	}
	for (i = 0; i < uiSymbols; i++)
	{
		if (!(maiThreads.GetValue(i) & iBit))
		{
			continue;
		}
		if (maiStarts.GetValue(i) & iBit)
		{
			aiRoots.SetValue(i, 1);
		}
		if (aiRoots.GetValue(i) != 0)
		{
			maiQuietEntry.SetValue(uiBase + i, ((iThread == THREAD_MODEL_WINDOW) && IsProgramEntry(mpcIndex->GetSymbol(i))) ? (iAll & ~iBit) : 0);
		}
		else
		{
			maiQuietEntry.SetValue(uiBase + i, iAll & ~ThreadBit(THREAD_MODEL_WINDOW));
		}
	}

	aiNew.Init();
	aiNew.Resize(uiSymbols);
	for (iPass = 0; iPass < THREAD_MODEL_MAX_PASSES; iPass++)
	{
		aiNew.SetArrayValues(iAll & ~ThreadBit(THREAD_MODEL_WINDOW));
		for (i = 0; i < uiSymbols; i++)
		{
			if (!(maiThreads.GetValue(i) & iBit))
			{
				continue;
			}
			uiEvent = (size)maiFirstEvents.GetValue(i);
			uiEnd = (size)maiFirstEvents.GetValue(i + 1);
			iQuiet = maiQuietEntry.GetValue(uiBase + i);
			iRunning = iAll & ~iQuiet;
			while (uiEvent < uiEnd)
			{
				uiNext = ApplyEvents(uiEvent, uiEnd, NULL, NULL);
				for (j = uiEvent; j < uiNext; j++)
				{
					psEvent = masEvents.Get(j);
					if ((psEvent->iCalled >= 0) && (maiThreads.GetValue(psEvent->iCalled) & iBit))
					{
						aiNew.SetValue(psEvent->iCalled, aiNew.GetValue(psEvent->iCalled) & iQuiet);
					}
				}
				uiEvent = ApplyEvents(uiEvent, uiEnd, &iQuiet, &iRunning);
			}
		}
		bChanged = false;
		for (i = 0; i < uiSymbols; i++)
		{
			if ((maiThreads.GetValue(i) & iBit) && (aiRoots.GetValue(i) == 0) && (aiNew.GetValue(i) != maiQuietEntry.GetValue(uiBase + i)))
			{
				maiQuietEntry.SetValue(uiBase + i, aiNew.GetValue(i));
				bChanged = true;
			}
		}
		if (!bChanged)
		{
			break;
		}
	}
	aiNew.Kill();
	aiRoots.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The events at uiFirst's place (a virtual's call is a call of each of
// its overrides there) applied to the threads quiet and running: a start
// or a wait of the function's own decides; else a thread any call leaves
// running is running, and one every call leaves quiet is quiet.  Returns
// the first event past the place.  NULL threads: only finds it.
//
//////////////////////////////////////////////////////////////////////////
size CThreadModel::ApplyEvents(size uiFirst, size uiEnd, int64* piQuiet, int64* piRunning)
{
	SThreadModelEvent*	psFirst;
	SThreadModelEvent*	psEvent;
	size				i;
	int64				iOwnQuiet;
	int64				iOwnRunning;
	int64				iCallsQuiet;
	int64				iCallsRunning;
	bool				bCalls;
	int64				iQuiet;
	int64				iRunning;

	psFirst = masEvents.Get(uiFirst);
	iOwnQuiet = 0;
	iOwnRunning = 0;
	iCallsQuiet = AllThreads();
	iCallsRunning = 0;
	bCalls = false;
	for (i = uiFirst; i < uiEnd; i++)
	{
		psEvent = masEvents.Get(i);
		if ((psEvent->uiFile != psFirst->uiFile) || (psEvent->iLine != psFirst->iLine) || (psEvent->iColumn != psFirst->iColumn))
		{
			break;
		}
		if (psEvent->iCalled >= 0)
		{
			iCallsQuiet &= maiQuietAfter.GetValue(psEvent->iCalled);
			iCallsRunning |= maiRunningAfter.GetValue(psEvent->iCalled);
			bCalls = true;
		}
		else
		{
			iOwnQuiet |= psEvent->iQuiet;
			iOwnRunning |= psEvent->iRunning;
		}
	}
	if (piQuiet != NULL)
	{
		if (!bCalls)
		{
			iCallsQuiet = 0;
		}
		iRunning = iOwnRunning | (iCallsRunning & ~iOwnQuiet);
		iQuiet = iOwnQuiet | (iCallsQuiet & ~iRunning);
		*piQuiet = (*piQuiet & ~iRunning) | iQuiet;
		*piRunning = (*piRunning & ~iQuiet) | iRunning;
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// main, WinMain: no thread is started before it.
//
//////////////////////////////////////////////////////////////////////////
bool CThreadModel::IsProgramEntry(CCPPIndexSymbol* pcFunction)
{
	const char*	szKey;

	szKey = pcFunction->mszKey.Text();
	return (strncmp(szKey, "main(", 5) == 0) || (strncmp(szKey, "WinMain(", 8) == 0) || (strncmp(szKey, "wWinMain(", 9) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CThreadModel::AllThreads(void)
{
	return (maszThreads.NumElements() >= THREAD_MODEL_MAX_THREADS) ? -1 : (ThreadBit((int32)maszThreads.NumElements()) - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The threads quiet at a place in the function when it runs on iThread:
// those at its entry, then its events before the place.
//
//////////////////////////////////////////////////////////////////////////
int64 CThreadModel::GetQuietAt(int32 iFunction, int32 iThread, uint32 uiFile, int32 iLine, int32 iColumn)
{
	SThreadModelEvent*	psEvent;
	size				uiEvent;
	size				uiEnd;
	int64				iQuiet;
	int64				iRunning;

	if ((iThread < 0) || (iThread >= (int32)maszThreads.NumElements()))
	{
		return 0;
	}
	iQuiet = maiQuietEntry.GetValue((size)iThread * mpcIndex->NumSymbols() + iFunction);
	iRunning = AllThreads() & ~iQuiet;
	uiEvent = (size)maiFirstEvents.GetValue(iFunction);
	uiEnd = (size)maiFirstEvents.GetValue(iFunction + 1);
	while (uiEvent < uiEnd)
	{
		psEvent = masEvents.Get(uiEvent);
		if ((psEvent->uiFile != uiFile) || (psEvent->iLine > iLine) || ((psEvent->iLine == iLine) && (psEvent->iColumn >= iColumn)))
		{
			break;
		}
		uiEvent = ApplyEvents(uiEvent, uiEnd, &iQuiet, &iRunning);
	}
	return iQuiet;
}


//////////////////////////////////////////////////////////////////////////
//
// Each function with a definition whose order says something, in order
// of key: "CModel::Process(): leaves running Edits; on Window, quiet at
// entry Edits".
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::PrintOrder(CChars* pszDest)
{
	CCPPIndexSymbol*	pcSymbol;
	size				i;
	int32				iThread;
	int64				iQuiet;
	CArrayChars			aszFunctions;
	CChars				sz;

	aszFunctions.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind) || (pcSymbol->GetDefinition() == NULL))
		{
			continue;
		}
		sz.Init();
		if (maiQuietAfter.GetValue(i) != 0)
		{
			sz.Append("; leaves quiet ");
			AppendThreads(maiQuietAfter.GetValue(i), &sz);
		}
		if (maiRunningAfter.GetValue(i) != 0)
		{
			sz.Append("; leaves running ");
			AppendThreads(maiRunningAfter.GetValue(i), &sz);
		}
		for (iThread = 0; iThread < (int32)maszThreads.NumElements(); iThread++)
		{
			iQuiet = maiQuietEntry.GetValue((size)iThread * mpcIndex->NumSymbols() + i);
			if ((maiThreads.GetValue(i) & ThreadBit(iThread)) && (iQuiet != 0))
			{
				sz.Append("; on ");
				sz.Append(GetThreadName(iThread));
				sz.Append(", quiet at entry ");
				AppendThreads(iQuiet, &sz);
			}
		}
		if (!sz.Empty())
		{
			aszFunctions.Add(pcSymbol->mszKey.Text())->Append(":");
			aszFunctions.Get(aszFunctions.NumElements() - 1)->Append(sz.Text() + 1);
		}
		sz.Kill();
	}
	aszFunctions.QuickSort();
	for (i = 0; i < aszFunctions.NumElements(); i++)
	{
		pszDest->Append(aszFunctions.Get(i));
		pszDest->AppendNewLine();
	}
	aszFunctions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CThreadModel::NumThreads(void) { return maszThreads.NumElements(); }
const char* CThreadModel::GetThreadName(int32 iThread) { return maszThreads.Get(iThread)->Text(); }
int64 CThreadModel::GetThreads(int32 iFunction) { return maiThreads.GetValue(iFunction); }
int64 CThreadModel::GetStartThreads(int32 iFunction) { return maiStarts.GetValue(iFunction); }
int64 CThreadModel::GetOnThreads(int32 iFunction) { return maiOn.GetValue(iFunction); }
int64 CThreadModel::GetWaitThreads(int32 iFunction) { return maiWaitedFor.GetValue(iFunction); }
bool CThreadModel::IsSlot(int32 iSymbol) { return (maiFlags.GetValue(iSymbol) & THREAD_MODEL_SLOT) != 0; }
size CThreadModel::NumReferences(void) { return masReferences.NumElements(); }
SThreadModelReference* CThreadModel::GetReference(size uiIndex) { return masReferences.Get(uiIndex); }
size CThreadModel::NumCalls(void) { return masCalls.NumElements(); }
SThreadModelCall* CThreadModel::GetCall(size uiIndex) { return masCalls.Get(uiIndex); }
size CThreadModel::FirstCall(int32 iFunction) { return (size)maiFirstCalls.GetValue(iFunction); }
size CThreadModel::EndCall(int32 iFunction) { return (size)maiFirstCalls.GetValue(iFunction + 1); }
size CThreadModel::NumStarts(void) { return masStartPlaces.NumElements(); }
SThreadModelPlace* CThreadModel::GetStart(size uiIndex) { return masStartPlaces.Get(uiIndex); }
size CThreadModel::NumWaits(void) { return masWaitPlaces.NumElements(); }
SThreadModelPlace* CThreadModel::GetWait(size uiIndex) { return masWaitPlaces.Get(uiIndex); }
int64 CThreadModel::ThreadBit(int32 iThread) { return ((int64)1) << iThread; }
int64 CThreadModel::GetLineKey(uint32 uiFile, int32 iLine) { return (((int64)uiFile) << 32) | (uint32)iLine; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CThreadModel::FindThread(const char* szName)
{
	size	i;

	for (i = 0; i < maszThreads.NumElements(); i++)
	{
		if (maszThreads.Get(i)->Equals(szName))
		{
			return (int32)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The function runs on the thread and no other.
//
//////////////////////////////////////////////////////////////////////////
bool CThreadModel::IsOwned(int32 iFunction, int32 iThread)
{
	return maiThreads.GetValue(iFunction) == ThreadBit(iThread);
}


//////////////////////////////////////////////////////////////////////////
//
// The first wait in the function for one of the threads, NULL if none.
//
//////////////////////////////////////////////////////////////////////////
SThreadModelPlace* CThreadModel::FindWait(int32 iFunction, int64 iThreads)
{
	SThreadModelPlace*	psPlace;
	size				i;

	for (i = 0; i < masWaitPlaces.NumElements(); i++)
	{
		psPlace = masWaitPlaces.Get(i);
		if ((psPlace->iContainer == iFunction) && (iThreads & ThreadBit(psPlace->iThread)))
		{
			return psPlace;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The shortest path of calls from one of the functions to iTarget, or
// (iTarget -1) to a function that waits for one of the threads, its calls
// (in masCalls) added to paiDest in order.  The function it ends at, -1 if
// there is no path.  A function that is the end itself is a path of no
// calls.
//
//////////////////////////////////////////////////////////////////////////
int32 CThreadModel::FindPath(CArrayInt* paiFrom, int32 iTarget, int64 iWaitsFor, CArrayInt* paiDest)
{
	CArrayInt	aiReachedBy;	//Each function's call from the one before it on the path, -2 if not reached, -1 if a start.
	CArrayInt	aiQueue;
	size		uiNext;
	size		i;
	size		uiEnd;
	int32		iFunction;
	int32		iCalled;
	int32		iFound;
	CArrayInt	aiReversed;

	aiReachedBy.Init();
	aiReachedBy.Resize(mpcIndex->NumSymbols());
	aiReachedBy.SetArrayValues(-2);
	aiQueue.Init();
	for (i = 0; i < paiFrom->NumElements(); i++)
	{
		iFunction = paiFrom->GetValue(i);
		if (aiReachedBy.GetValue(iFunction) == -2)
		{
			aiReachedBy.SetValue(iFunction, -1);
			aiQueue.Add(iFunction);
		}
	}

	iFound = -1;
	for (uiNext = 0; uiNext < aiQueue.NumElements(); uiNext++)
	{
		iFunction = aiQueue.GetValue(uiNext);
		if ((iFunction == iTarget) || ((iTarget < 0) && (maiWaitedFor.GetValue(iFunction) & iWaitsFor)))
		{
			iFound = iFunction;
			break;
		}
		uiEnd = EndCall(iFunction);
		for (i = FirstCall(iFunction); i < uiEnd; i++)
		{
			iCalled = masCalls.Get(i)->iCalled;
			if (aiReachedBy.GetValue(iCalled) == -2)
			{
				aiReachedBy.SetValue(iCalled, (int32)i);
				aiQueue.Add(iCalled);
			}
		}
	}

	if (iFound >= 0)
	{
		aiReversed.Init();
		for (iFunction = iFound; aiReachedBy.GetValue(iFunction) >= 0; iFunction = masCalls.Get(aiReachedBy.GetValue(iFunction))->iCaller)
		{
			aiReversed.Add(aiReachedBy.GetValue(iFunction));
		}
		for (i = aiReversed.NumElements(); i > 0; i--)
		{
			paiDest->Add(aiReversed.GetValue(i - 1));
		}
		aiReversed.Kill();
	}
	aiQueue.Kill();
	aiReachedBy.Kill();
	return iFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The functions started on the thread, each once.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::FindStarts(int32 iThread, CArrayInt* paiDest)
{
	SThreadModelPlace*	psPlace;
	size				i;

	for (i = 0; i < masStartPlaces.NumElements(); i++)
	{
		psPlace = masStartPlaces.Get(i);
		if (psPlace->iThread == iThread)
		{
			paiDest->AddIfUnique(psPlace->iFunction);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "Job(void*) (Model.cpp:30) -> CModel::Shared() (Model.cpp:45), which
// waits for Edits (Model.cpp:41)": the path FindPath found from iFrom,
// each function at its definition, and the wait it ends at if it ends at
// one for iWaitsFor.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::AppendPath(int32 iFrom, CArrayInt* paiCalls, int64 iWaitsFor, CChars* pszDest)
{
	size				i;
	int32				iLast;
	SThreadModelPlace*	psWait;

	AppendFunction(iFrom, pszDest);
	iLast = iFrom;
	for (i = 0; i < paiCalls->NumElements(); i++)
	{
		iLast = masCalls.Get(paiCalls->GetValue(i))->iCalled;
		pszDest->Append(" -> ");
		AppendFunction(iLast, pszDest);
	}
	psWait = FindWait(iLast, iWaitsFor);
	if (psWait != NULL)
	{
		pszDest->Append(", which waits for ");
		pszDest->Append(GetThreadName(psWait->iThread));
		CAnalysis::AppendPlace("", mpcIndex->GetFileName(psWait->uiFile), psWait->iLine, pszDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "CModel::Shared() (Model.cpp:45)": a function at its definition, or its
// declaration if it has none.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::AppendFunction(int32 iFunction, CChars* pszDest)
{
	CCPPIndexSymbol*	pcFunction;
	SCPPIndexLocation*	psPlace;

	pcFunction = mpcIndex->GetSymbol(iFunction);
	psPlace = pcFunction->GetDefinition();
	if (psPlace == NULL)
	{
		psPlace = pcFunction->GetDeclaration();
	}
	if (psPlace == NULL)
	{
		pszDest->Append(pcFunction->mszKey);
		return;
	}
	CAnalysis::AppendPlace(pcFunction->mszKey.Text(), mpcIndex->GetFileName(psPlace->uiFile), psPlace->iLine, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The threads, the starts and the waits, then each function with a
// definition and its threads, in order of key.
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::Print(CChars* pszDest)
{
	SThreadModelPlace*	psPlace;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psDefinition;
	size				i;
	CArrayChars			aszFunctions;
	CChars*				psz;

	pszDest->Append("Threads: ");
	AppendThreads((maszThreads.NumElements() >= THREAD_MODEL_MAX_THREADS) ? -1 : (ThreadBit((int32)maszThreads.NumElements()) - 1), pszDest);
	pszDest->AppendNewLine();
	for (i = 0; i < masStartPlaces.NumElements(); i++)
	{
		psPlace = masStartPlaces.Get(i);
		pszDest->Append("Start ");
		pszDest->Append(GetThreadName(psPlace->iThread));
		pszDest->Append(": ");
		pszDest->Append(mpcIndex->GetSymbol(psPlace->iFunction)->mszKey);
		pszDest->Append(" in ");
		CAnalysis::AppendPlace(mpcIndex->GetSymbol(psPlace->iContainer)->mszKey.Text(), mpcIndex->GetFileName(psPlace->uiFile), psPlace->iLine, pszDest);
		pszDest->AppendNewLine();
	}
	for (i = 0; i < masWaitPlaces.NumElements(); i++)
	{
		psPlace = masWaitPlaces.Get(i);
		pszDest->Append("Wait ");
		pszDest->Append(GetThreadName(psPlace->iThread));
		pszDest->Append(": in ");
		CAnalysis::AppendPlace(mpcIndex->GetSymbol(psPlace->iContainer)->mszKey.Text(), mpcIndex->GetFileName(psPlace->uiFile), psPlace->iLine, pszDest);
		pszDest->AppendNewLine();
	}

	aszFunctions.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		psDefinition = pcSymbol->GetDefinition();
		if (!IsCPPFunctionKind(pcSymbol->meKind) || (psDefinition == NULL))
		{
			continue;
		}
		psz = aszFunctions.Add(pcSymbol->mszKey.Text());
		psz->Append(": ");
		AppendThreads(maiThreads.GetValue(i), psz);
	}
	aszFunctions.QuickSort();
	for (i = 0; i < aszFunctions.NumElements(); i++)
	{
		pszDest->Append(aszFunctions.Get(i));
		pszDest->AppendNewLine();
	}
	aszFunctions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// "Window, Edits", or "none".
//
//////////////////////////////////////////////////////////////////////////
void CThreadModel::AppendThreads(int64 iThreads, CChars* pszDest)
{
	int32	iThread;
	bool	bFirst;

	if (iThreads == 0)
	{
		pszDest->Append("none");
		return;
	}
	bFirst = true;
	for (iThread = 0; iThread < (int32)maszThreads.NumElements(); iThread++)
	{
		if (iThreads & ThreadBit(iThread))
		{
			if (!bFirst)
			{
				pszDest->Append(", ");
			}
			pszDest->Append(GetThreadName(iThread));
			bFirst = false;
		}
	}
}

