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
#include "Analysis.h"
#include "SharedPool.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSharedPool::GetName(void)
{
	return "SharedPool";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSharedPool::GetFinds(void)
{
	return "A thread object waited for from two threads, each wait waiting for the other's jobs too, with a path to "
		"a wait from each.  Not one only the window waits for.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSharedPool::GetDo(void)
{
	return "Give each thread its own thread object, or wait from one.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CSharedPool::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each thread's waits, and the other threads the functions waiting run
// on: two or more is a pool shared.
//
//////////////////////////////////////////////////////////////////////////
void CSharedPool::Inspect(CAnalysis* pcAnalysis)
{
	CThreadModel		cModel;
	SThreadModelPlace*	psWait;
	int32				iPool;
	int64				iWaiting;
	int32				iThreads;
	int32				iThread;
	size				i;

	cModel.Init(pcAnalysis->GetIndex(), pcAnalysis);
	cModel.Build();
	for (iPool = THREAD_MODEL_WINDOW + 1; iPool < (int32)cModel.NumThreads(); iPool++)
	{
		iWaiting = 0;
		for (i = 0; i < cModel.NumWaits(); i++)
		{
			psWait = cModel.GetWait(i);
			if (psWait->iThread == iPool)
			{
				iWaiting |= cModel.GetThreads(psWait->iContainer);
			}
		}
		iWaiting &= ~CThreadModel::ThreadBit(iPool);
		iThreads = 0;
		for (iThread = 0; iThread < (int32)cModel.NumThreads(); iThread++)
		{
			if (iWaiting & CThreadModel::ThreadBit(iThread))
			{
				iThreads++;
			}
		}
		if (iThreads >= 2)
		{
			Report(pcAnalysis, &cModel, iPool, iWaiting);
		}
	}
	cModel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// At the pool's THREAD_ROLE declaration, with the waits of the first two
// threads waiting for it.
//
//////////////////////////////////////////////////////////////////////////
void CSharedPool::Report(CAnalysis* pcAnalysis, CThreadModel* pcModel, int32 iPool, int64 iWaiting)
{
	CCPPIndex*				pcIndex;
	SCPPIndexThreadMark*	psMark;
	SCPPIndexThreadMark*	psRole;
	const char*				szFileName;
	const char*				szPool;
	CChars					szMessage;
	size					i;
	int32					iThread;
	int32					iShown;
	int32					iCount;

	pcIndex = pcAnalysis->GetIndex();
	szPool = pcModel->GetThreadName(iPool);
	psRole = NULL;
	for (i = 0; i < pcIndex->NumThreadMarks(); i++)
	{
		psMark = pcIndex->GetThreadMark(i);
		if ((psMark->uiKind == CPPTM_Role) && (psMark->iSymbol >= 0) && psMark->szThread.Equals(szPool))
		{
			psRole = psMark;
			break;
		}
	}
	if (psRole == NULL)
	{
		return;
	}
	szFileName = pcIndex->GetFileName(psRole->uiFile);
	if (!pcAnalysis->IsAnalysed(szFileName))
	{
		return;
	}

	szMessage.Init();
	szMessage.Append(szPool);
	szMessage.Append(" is waited for from ");
	iCount = 0;
	for (iThread = 0; iThread < (int32)pcModel->NumThreads(); iThread++)
	{
		if (iWaiting & CThreadModel::ThreadBit(iThread))
		{
			iCount++;
			if (iCount > 1)
			{
				szMessage.Append(((iWaiting >> (iThread + 1)) == 0) ? " and " : ", ");
			}
			szMessage.Append(pcModel->GetThreadName(iThread));
		}
	}
	szMessage.Append(", and a Wait waits for every job on it, the other threads' too: ");
	iShown = 0;
	for (iThread = 0; (iThread < (int32)pcModel->NumThreads()) && (iShown < 2); iThread++)
	{
		if (iWaiting & CThreadModel::ThreadBit(iThread))
		{
			if (iShown > 0)
			{
				szMessage.Append("; ");
			}
			AppendWaiter(pcModel, iPool, iThread, &szMessage);
			iShown++;
		}
	}
	szMessage.Append(".  Give each thread a pool of its own, or, if their waits never overlap, suppress this saying why.");
	pcAnalysis->AddFinding(this, szFileName, psRole->iFirstLine, psRole->iFirstColumn, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// "Baker: BakerThread(void*) (Bake.cpp:30) -> CBake::Bake() (Bake.cpp:20),
// which waits for Pool (Bake.cpp:20)": a path from a start on the thread
// to a wait for the pool, or for Window a function on it that waits.
//
//////////////////////////////////////////////////////////////////////////
void CSharedPool::AppendWaiter(CThreadModel* pcModel, int32 iPool, int32 iThread, CChars* pszDest)
{
	SThreadModelPlace*	psWait;
	CArrayInt			aiFrom;
	CArrayInt			aiCalls;
	int32				iEnd;
	int32				iStart;
	int64				iWaitsFor;
	size				i;

	pszDest->Append(pcModel->GetThreadName(iThread));
	pszDest->Append(": ");
	iWaitsFor = CThreadModel::ThreadBit(iPool);
	aiCalls.Init();
	if (iThread == THREAD_MODEL_WINDOW)
	{
		for (i = 0; i < pcModel->NumWaits(); i++)
		{
			psWait = pcModel->GetWait(i);
			if ((psWait->iThread == iPool) && (pcModel->GetThreads(psWait->iContainer) & CThreadModel::ThreadBit(iThread)))
			{
				pcModel->AppendPath(psWait->iContainer, &aiCalls, iWaitsFor, pszDest);
				break;
			}
		}
	}
	else
	{
		aiFrom.Init();
		pcModel->FindStarts(iThread, &aiFrom);
		iEnd = pcModel->FindPath(&aiFrom, -1, iWaitsFor, &aiCalls);
		if (iEnd >= 0)
		{
			iStart = (aiCalls.NumElements() > 0) ? pcModel->GetCall((size)aiCalls.GetValue(0))->iCaller : iEnd;
			pcModel->AppendPath(iStart, &aiCalls, iWaitsFor, pszDest);
		}
		aiFrom.Kill();
	}
	aiCalls.Kill();
}

