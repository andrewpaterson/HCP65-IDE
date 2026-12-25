/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/Timer.h"
#include "CppCompilerLib/SourceFile.h"
#include "IndexTimes.h"


//The phases' names in Print's table.
static const char* gaszIndexPhaseNames[IP_NumPhases] = { "preprocess", "tokenise", "parse", "check", "gather", "unit checks", "merge" };

//How many of a project's first units Print counts the headers of: its first, its first two and its first four.
static const size gauiIndexTimesFirstUnits[] = { 1, 2, 4 };
#define INDEX_TIMES_FIRSTS	(sizeof(gauiIndexTimesFirstUnits) / sizeof(gauiIndexTimesFirstUnits[0]))


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTimes::Init(void)
{
	mcMutex.Init();
	memset(maiMicroseconds, 0, sizeof(maiMicroseconds));
	mcFiles.Init();
	masUnits.Init();
	maiFileTokens.Init();
	muiWaiting = 0;
	muiRecords = 0;
	muiRecordBytes = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTimes::Kill(void)
{
	maiFileTokens.Kill();
	masUnits.Kill();
	mcFiles.Kill();
	mcMutex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing timed or counted, as before an index is started.
//
//////////////////////////////////////////////////////////////////////////
void CIndexTimes::Clear(void)
{
	mcMutex.Lock();
	memset(maiMicroseconds, 0, sizeof(maiMicroseconds));
	mcFiles.ReInit();
	masUnits.ReInit();
	maiFileTokens.ReInit();
	muiWaiting = 0;
	muiRecords = 0;
	muiRecordBytes = 0;
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// iMicroseconds more of a thread's time went on ePhase.
//
//////////////////////////////////////////////////////////////////////////
void CIndexTimes::Add(EIndexPhase ePhase, int64 iMicroseconds)
{
	mcMutex.Lock();
	maiMicroseconds[ePhase] += iMicroseconds;
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// uiWaiting gathered units wait for the ones before them to be merged; the
// most there were is kept.
//
//////////////////////////////////////////////////////////////////////////
void CIndexTimes::AddWaiting(size uiWaiting)
{
	mcMutex.Lock();
	if (uiWaiting > muiWaiting)
	{
		muiWaiting = uiWaiting;
	}
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// One of a project's first units recorded uiRecords header declarations, which take
// uiBytes.
//
//////////////////////////////////////////////////////////////////////////
void CIndexTimes::AddRecords(size uiRecords, size uiBytes)
{
	mcMutex.Lock();
	muiRecords += uiRecords;
	muiRecordBytes += uiBytes;
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CIndexTimes::GetMicroseconds(EIndexPhase ePhase)
{
	int64	iMicroseconds;

	mcMutex.Lock();
	iMicroseconds = maiMicroseconds[ePhase];
	mcMutex.Unlock();
	return iMicroseconds;
}


//A run of a unit's tokens from one file.
struct SIndexTokenRun
{
	CSourceFile*	pcFile;
	int32			iTokens;
};


//////////////////////////////////////////////////////////////////////////
//
// A parsed unit's tokens counted by the file each came from, and kept
// with psUnit (its job, its project and what it left unparsed are the
// caller's; where its counts are and its total are set here).  A token a
// macro made is its use's file's: the file of the last token before it
// that no macro made.
//
//////////////////////////////////////////////////////////////////////////
void CIndexTimes::AddUnit(SIndexUnitTokens* psUnit, CCPPTokeniser* pcTokeniser)
{
	CArrayTemplate<SIndexTokenRun>	asRuns;
	SIndexTokenRun*					psRun;
	SPreprocessedToken*				psSource;
	CSourceFile*					pcFile;
	size							uiNumTokens;
	size							i;
	bool							bAdded;

	//The runs are found without the lock: tokens come a file at a time, so there are few of them.
	asRuns.Init();
	uiNumTokens = pcTokeniser->NumTokens();
	pcFile = NULL;
	psRun = NULL;
	for (i = 0; i < uiNumTokens; i++)
	{
		psSource = pcTokeniser->GetSource(pcTokeniser->Get(i));
		if (psSource && psSource->pcFile && (psSource->iExpansion < 0))
		{
			pcFile = psSource->pcFile;
		}
		if (pcFile == NULL)
		{
			continue;
		}
		if ((psRun == NULL) || (psRun->pcFile != pcFile))
		{
			psRun = asRuns.Add();
			psRun->pcFile = pcFile;
			psRun->iTokens = 0;
		}
		psRun->iTokens++;
	}

	mcMutex.Lock();
	psUnit->uiFirst = maiFileTokens.NumElements();
	psUnit->uiCount = asRuns.NumElements();
	psUnit->iTokens = (int64)uiNumTokens;
	for (i = 0; i < asRuns.NumElements(); i++)
	{
		psRun = asRuns.Get(i);
		maiFileTokens.Add(psRun->pcFile->IsTranslationUnit() ? -1 : (int)mcFiles.FindOrAddIndex(psRun->pcFile->FullName(), &bAdded));
		maiFileTokens.Add(psRun->iTokens);
	}
	masUnits.Add(psUnit);
	mcMutex.Unlock();
	asRuns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIndexTimes::GetPhaseName(EIndexPhase ePhase)
{
	return gaszIndexPhaseNames[ePhase];
}


//////////////////////////////////////////////////////////////////////////
//
// iPart as a percentage of iWhole, to one decimal place: "12.3%".
//
//////////////////////////////////////////////////////////////////////////
void CIndexTimes::AppendPercent(int64 iPart, int64 iWhole, CChars* pszDest)
{
	int64	iTenths;

	iTenths = (iWhole > 0) ? ((iPart * 1000 + iWhole / 2) / iWhole) : 0;
	pszDest->Append(iTenths / 10);
	pszDest->Append('.');
	pszDest->Append(iTenths % 10);
	pszDest->Append('%');
}


//////////////////////////////////////////////////////////////////////////
//
// The phases' times and the projects' tokens, appended to pszDest: what
// `hcp65index -times` prints.  paszProjects are the workspace's projects'
// names, iMilliseconds the whole index's time by the clock and iThreads
// how many threads made it.
//
//////////////////////////////////////////////////////////////////////////
void CIndexTimes::Print(CArrayChars* paszProjects, int64 iMilliseconds, int iThreads, CChars* pszDest)
{
	mcMutex.Lock();
	PrintPhases(iMilliseconds, iThreads, pszDest);
	PrintProjects(paszProjects, pszDest);
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// A line a phase: its time added up over the threads, in seconds, and its
// share of all the phases' time.
//
//////////////////////////////////////////////////////////////////////////
void CIndexTimes::PrintPhases(int64 iMilliseconds, int iThreads, CChars* pszDest)
{
	int64	iAll;
	size	i;

	iAll = 0;
	for (i = 0; i < IP_NumPhases; i++)
	{
		iAll += maiMicroseconds[i];
	}
	pszDest->Append("times: ");
	pszDest->Append(iMilliseconds);
	pszDest->Append(" ms by the clock on ");
	pszDest->Append(iThreads);
	pszDest->Append((iThreads == 1) ? " thread; " : " threads; ");
	pszDest->Append(iAll / 1000);
	pszDest->Append(" ms of the threads' time in the phases");
	pszDest->AppendNewLine();
	for (i = 0; i < IP_NumPhases; i++)
	{
		pszDest->Append("times: phase\t");
		pszDest->Append(gaszIndexPhaseNames[i]);
		pszDest->Append('\t');
		pszDest->Append(maiMicroseconds[i] / 1000);
		pszDest->Append(" ms\t");
		AppendPercent(maiMicroseconds[i], iAll, pszDest);
		pszDest->AppendNewLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Two units by their jobs: the order the index merges them in.
//
//////////////////////////////////////////////////////////////////////////
static int CompareIndexUnitTokens(const void* pvLeft, const void* pvRight)
{
	size	uiLeft;
	size	uiRight;

	uiLeft = ((SIndexUnitTokens*)pvLeft)->uiJob;
	uiRight = ((SIndexUnitTokens*)pvRight)->uiJob;
	return (uiLeft < uiRight) ? -1 : ((uiLeft > uiRight) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the tokens of the units from uiFirst on in paiUnits (indices
// into masUnits) came from a header whose stamp in paiStamps is iStamp.
//
//////////////////////////////////////////////////////////////////////////
int64 CIndexTimes::CountShared(CArrayInt* paiUnits, size uiFirst, CArrayInt* paiStamps, int iStamp)
{
	SIndexUnitTokens*	psUnit;
	int64				iShared;
	size				i;
	size				j;
	int					iFile;

	iShared = 0;
	for (i = uiFirst; i < paiUnits->NumElements(); i++)
	{
		psUnit = masUnits.Get((size)paiUnits->GetValue(i));
		for (j = 0; j < psUnit->uiCount; j++)
		{
			iFile = maiFileTokens.GetValue(psUnit->uiFirst + j * 2);
			if ((iFile >= 0) && (paiStamps->GetValue((size)iFile) == iStamp))
			{
				iShared += maiFileTokens.GetValue(psUnit->uiFirst + j * 2 + 1);
			}
		}
	}
	return iShared;
}


//////////////////////////////////////////////////////////////////////////
//
// How many units and tokens, and the part of the tokens in the headers each
// of gauiIndexTimesFirstUnits includes.
//
//////////////////////////////////////////////////////////////////////////
void CIndexTimes::AppendShares(size uiUnits, int64 iTokens, int64* paiShared, CChars* pszDest)
{
	size	j;

	pszDest->Append((uint64)uiUnits);
	pszDest->Append(" units\t");
	pszDest->Append(iTokens);
	pszDest->Append(" tokens");
	for (j = 0; j < INDEX_TIMES_FIRSTS; j++)
	{
		pszDest->Append('\t');
		AppendPercent(paiShared[j], iTokens, pszDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A line a project: its units, their tokens, and how many of them are in
// headers its first unit included, its first two and its first four (but
// those units' own tokens, which are parsed whatever is done); then the
// same for the whole workspace, as shares of every token parsed, the
// headers indexed on their own among them.  Then what the units left
// unparsed, if any did.
//
//////////////////////////////////////////////////////////////////////////
void CIndexTimes::PrintProjects(CArrayChars* paszProjects, CChars* pszDest)
{
	CArrayInt			aiUnits;
	CArrayInt			aiStamps;
	SIndexUnitTokens*	psUnit;
	int64				aiShared[INDEX_TIMES_FIRSTS];
	int64				aiAllShared[INDEX_TIMES_FIRSTS];
	int64				iTokens;
	int64				iAllTokens;
	int64				iSkipped;
	int64				iLoaded;
	int64				iRead;
	size				uiLazy;
	size				uiProject;
	size				i;
	size				j;
	size				k;
	int					iStamp;
	int					iFile;

	masUnits.QuickSort(&CompareIndexUnitTokens);
	aiStamps.Init();
	aiStamps.AddNum(mcFiles.NumElements());
	aiStamps.SetArrayValues(0);
	iStamp = 0;
	iAllTokens = 0;
	iSkipped = 0;
	iLoaded = 0;
	iRead = 0;
	uiLazy = 0;
	for (i = 0; i < masUnits.NumElements(); i++)
	{
		psUnit = masUnits.Get(i);
		iAllTokens += psUnit->iTokens;
		iSkipped += psUnit->iSkipped;
		iLoaded += psUnit->iLoaded;
		iRead += psUnit->iRead;
		uiLazy += psUnit->bLazy ? 1 : 0;
	}
	memset(aiAllShared, 0, sizeof(aiAllShared));

	for (uiProject = 0; uiProject < paszProjects->NumElements(); uiProject++)
	{
		aiUnits.Init();
		iTokens = 0;
		for (i = 0; i < masUnits.NumElements(); i++)
		{
			psUnit = masUnits.Get(i);
			if ((psUnit->uiProject == uiProject) && !psUnit->bHeader)
			{
				aiUnits.Add((int)i);
				iTokens += psUnit->iTokens;
			}
		}
		if (aiUnits.NumElements() == 0)
		{
			aiUnits.Kill();
			continue;
		}

		//The headers of the first unit are stamped, then the second's with them, then the third's and fourth's.
		iStamp++;
		k = 0;
		for (j = 0; j < INDEX_TIMES_FIRSTS; j++)
		{
			for (; (k < gauiIndexTimesFirstUnits[j]) && (k < aiUnits.NumElements()); k++)
			{
				psUnit = masUnits.Get((size)aiUnits.GetValue(k));
				for (i = 0; i < psUnit->uiCount; i++)
				{
					iFile = maiFileTokens.GetValue(psUnit->uiFirst + i * 2);
					if (iFile >= 0)
					{
						aiStamps.Set((size)iFile, &iStamp);
					}
				}
			}
			aiShared[j] = CountShared(&aiUnits, k, &aiStamps, iStamp);
			aiAllShared[j] += aiShared[j];
		}

		pszDest->Append("times: project\t");
		pszDest->Append(paszProjects->GetText(uiProject));
		pszDest->Append('\t');
		AppendShares(aiUnits.NumElements(), iTokens, aiShared, pszDest);
		pszDest->AppendNewLine();
		aiUnits.Kill();
	}

	pszDest->Append("times: all\t");
	AppendShares(masUnits.NumElements(), iAllTokens, aiAllShared, pszDest);
	pszDest->Append("\t(in headers each project's first unit includes, its first two, its first four)");
	pszDest->AppendNewLine();
	pszDest->Append("times: waiting\t");
	pszDest->Append((uint64)muiWaiting);
	pszDest->Append(" gathered units at most, for the ones before them to be merged");
	pszDest->AppendNewLine();
	if (uiLazy > 0)
	{
		pszDest->Append("times: lazy\t");
		pszDest->Append((uint64)uiLazy);
		pszDest->Append(" units left ");
		pszDest->Append(iSkipped);
		pszDest->Append(" header declarations unparsed, used ");
		pszDest->Append(iLoaded);
		pszDest->Append(" of them, and read ");
		pszDest->Append(iRead);
		pszDest->Append(" of those from their blocks");
		pszDest->AppendNewLine();
		pszDest->Append("times: records\t");
		pszDest->Append((uint64)muiRecords);
		pszDest->Append(" header declarations in ");
		pszDest->Append((uint64)(muiRecordBytes / 1024));
		pszDest->Append(" KB");
		pszDest->AppendNewLine();
	}
	aiStamps.Kill();
}
