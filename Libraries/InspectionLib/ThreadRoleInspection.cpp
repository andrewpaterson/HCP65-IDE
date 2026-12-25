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
#include "ThreadRoleInspection.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CThreadRoleInspection::GetName(void)
{
	return "ThreadRole";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CThreadRoleInspection::GetFinds(void)
{
	return "A job that waits for its own thread's jobs, itself among them, so never finishes: a path from where a "
		"thread's job starts to a wait for that thread, written out call by call.  Also a mark in a function's "
		"body or before no declaration, and a function marked [`THREAD_ON`] for threads it doesn't only run on.  "
		"The threads are found from the [marks](#marking-threads).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CThreadRoleInspection::GetDo(void)
{
	return "Wait for the thread only from other threads: give the job what it waits for.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CThreadRoleInspection::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CThreadRoleInspection::Inspect(CAnalysis* pcAnalysis)
{
	CThreadModel	cModel;

	cModel.Init(pcAnalysis->GetIndex(), pcAnalysis);
	cModel.Build();
	ReportMarks(pcAnalysis);
	ReportWaits(pcAnalysis, &cModel);
	ReportOn(pcAnalysis, &cModel);
	cModel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each function started on a thread, once for each thread.
//
//////////////////////////////////////////////////////////////////////////
void CThreadRoleInspection::ReportWaits(CAnalysis* pcAnalysis, CThreadModel* pcModel)
{
	SThreadModelPlace*	psStart;
	SThreadModelPlace*	psLast;
	size				i;

	psLast = NULL;
	for (i = 0; i < pcModel->NumStarts(); i++)
	{
		psStart = pcModel->GetStart(i);
		if ((psLast == NULL) || (psLast->iFunction != psStart->iFunction) || (psLast->iThread != psStart->iThread))
		{
			ReportWait(pcAnalysis, pcModel, psStart->iFunction, psStart->iThread);
		}
		psLast = psStart;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The shortest path from the function started on the thread to a wait
// for the thread, reported at the call leaving the thread's own code, or
// at the wait if the path never leaves it.
//
//////////////////////////////////////////////////////////////////////////
void CThreadRoleInspection::ReportWait(CAnalysis* pcAnalysis, CThreadModel* pcModel, int32 iFunction, int32 iThread)
{
	CArrayInt			aiFrom;
	CArrayInt			aiCalls;
	int32				iEnd;
	int64				iWaitsFor;
	size				i;
	SThreadModelCall*	psCall;
	SThreadModelPlace*	psWait;
	CCPPIndex*			pcIndex;
	uint32				uiFile;
	int32				iLine;
	int32				iColumn;
	bool				bPlaced;
	CChars				szMessage;
	const char*			szThread;

	pcIndex = pcAnalysis->GetIndex();
	iWaitsFor = CThreadModel::ThreadBit(iThread);
	aiFrom.Init();
	aiCalls.Init();
	aiFrom.Add(iFunction);
	iEnd = pcModel->FindPath(&aiFrom, -1, iWaitsFor, &aiCalls);
	if (iEnd < 0)
	{
		aiCalls.Kill();
		aiFrom.Kill();
		return;
	}

	bPlaced = false;
	uiFile = 0;
	iLine = 0;
	iColumn = 0;
	for (i = 0; i < aiCalls.NumElements(); i++)
	{
		psCall = pcModel->GetCall((size)aiCalls.GetValue(i));
		if (!pcModel->IsOwned(psCall->iCalled, iThread))
		{
			uiFile = psCall->uiFile;
			iLine = psCall->iLine;
			iColumn = psCall->iColumn;
			bPlaced = true;
			break;
		}
	}
	if (!bPlaced)
	{
		psWait = pcModel->FindWait(iEnd, iWaitsFor);
		uiFile = psWait->uiFile;
		iLine = psWait->iLine;
		iColumn = psWait->iColumn;
	}

	if (pcAnalysis->IsAnalysed(pcIndex->GetFileName(uiFile)))
	{
		szThread = pcModel->GetThreadName(iThread);
		szMessage.Init();
		szMessage.Append(pcIndex->GetSymbol(iFunction)->mszKey);
		szMessage.Append(" runs on ");
		szMessage.Append(szThread);
		szMessage.Append(" and waits for every job on ");
		szMessage.Append(szThread);
		szMessage.Append(", itself among them, so it never finishes: ");
		pcModel->AppendPath(iFunction, &aiCalls, iWaitsFor, &szMessage);
		szMessage.Append(".  Wait for ");
		szMessage.Append(szThread);
		szMessage.Append(" only from other threads: give the job what it waits for.");
		pcAnalysis->AddFinding(this, pcIndex->GetFileName(uiFile), iLine, iColumn, szMessage.Text());
		szMessage.Kill();
	}
	aiCalls.Kill();
	aiFrom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A mark in a function's body, or before no declaration, marks nothing.
//
//////////////////////////////////////////////////////////////////////////
void CThreadRoleInspection::ReportMarks(CAnalysis* pcAnalysis)
{
	CCPPIndex*				pcIndex;
	SCPPIndexThreadMark*	psMark;
	size					i;
	const char*				szFileName;
	CChars					szMessage;

	pcIndex = pcAnalysis->GetIndex();
	for (i = 0; i < pcIndex->NumThreadMarks(); i++)
	{
		psMark = pcIndex->GetThreadMark(i);
		szFileName = pcIndex->GetFileName(psMark->uiFile);
		if (((psMark->iSymbol >= 0) && !psMark->bInBody) || !pcAnalysis->IsAnalysed(szFileName))
		{
			continue;
		}
		szMessage.Init();
		szMessage.Append(GetCPPThreadMarkName((ECPPThreadMark)psMark->uiKind));
		szMessage.Append('(');
		szMessage.Append(psMark->szThread);
		szMessage.Append(')');
		if (psMark->bInBody)
		{
			szMessage.Append(" is in a function's body, where it marks nothing.  Move it to the line above the declaration it is about.");
		}
		else
		{
			szMessage.Append(" marks nothing: no declaration follows it.  Move it to the line above the declaration it is about.");
		}
		pcAnalysis->AddFinding(this, szFileName, psMark->iLine, psMark->iColumn, szMessage.Text());
		szMessage.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each function with THREAD_ON marks that runs on a thread they don't
// name, reported once, for the first such thread.
//
//////////////////////////////////////////////////////////////////////////
void CThreadRoleInspection::ReportOn(CAnalysis* pcAnalysis, CThreadModel* pcModel)
{
	CCPPIndex*	pcIndex;
	size		i;
	int64		iOn;
	int64		iOthers;
	int32		iThread;

	pcIndex = pcAnalysis->GetIndex();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		iOn = pcModel->GetOnThreads((int32)i);
		if (iOn == 0)
		{
			continue;
		}
		iOthers = pcModel->GetThreads((int32)i) & ~iOn;
		for (iThread = 0; iOthers != 0; iThread++)
		{
			if (iOthers & CThreadModel::ThreadBit(iThread))
			{
				ReportOn(pcAnalysis, pcModel, (int32)i, iThread);
				break;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The function, marked THREAD_ON for other threads, runs on iThread:
// reported at its declaration with the path from a start on iThread.
//
//////////////////////////////////////////////////////////////////////////
void CThreadRoleInspection::ReportOn(CAnalysis* pcAnalysis, CThreadModel* pcModel, int32 iFunction, int32 iThread)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcFunction;
	SCPPIndexLocation*	psPlace;
	CArrayInt			aiFrom;
	CArrayInt			aiCalls;
	const char*			szFileName;
	CChars				szMessage;
	int32				iStart;

	pcIndex = pcAnalysis->GetIndex();
	pcFunction = pcIndex->GetSymbol(iFunction);
	psPlace = CAnalysis::GetFirstPlace(pcFunction);
	szFileName = pcIndex->GetFileName(psPlace->uiFile);
	if (!pcAnalysis->IsAnalysed(szFileName))
	{
		return;
	}

	szMessage.Init();
	szMessage.Append(pcFunction->mszKey);
	szMessage.Append(" is marked THREAD_ON for ");
	pcModel->AppendThreads(pcModel->GetOnThreads(iFunction), &szMessage);
	szMessage.Append(" but runs on ");
	szMessage.Append(pcModel->GetThreadName(iThread));
	aiFrom.Init();
	aiCalls.Init();
	pcModel->FindStarts(iThread, &aiFrom);
	iStart = -1;
	if (pcModel->FindPath(&aiFrom, iFunction, 0, &aiCalls) >= 0)
	{
		iStart = (aiCalls.NumElements() > 0) ? pcModel->GetCall((size)aiCalls.GetValue(0))->iCaller : iFunction;
	}
	if (iStart >= 0)
	{
		szMessage.Append(": ");
		pcModel->AppendPath(iStart, &aiCalls, 0, &szMessage);
	}
	else
	{
		szMessage.Append(", called by a function no thread is started in");
	}
	szMessage.Append(".  Mark the thread too, or call it only from the threads it is marked for.");
	pcAnalysis->AddFinding(this, szFileName, psPlace->iLine, psPlace->iColumn, szMessage.Text());
	szMessage.Kill();
	aiCalls.Kill();
	aiFrom.Kill();
}

