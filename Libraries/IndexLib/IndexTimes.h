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
#ifndef __INDEX_TIMES_H__
#define __INDEX_TIMES_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/HashSetString.h"
#include "BaseLib/Mutex.h"
#include "CppCompilerLib/CppTokeniser.h"


//What an indexed unit's time goes on.
enum EIndexPhase
{
	IP_Preprocess,
	IP_Tokenise,
	IP_Parse,
	IP_Check,		//The semantic pass (CParsedUnit::Check).
	IP_Gather,		//CCPPIndex::Gather, but for the unit checks.
	IP_UnitChecks,	//The Analyse command's checks of the unit (CCPPIndexUnitChecks).
	IP_Merge,		//CWorkspaceIndex::MergeJob, one thread at a time.

	IP_NumPhases
};


//A unit's tokens, by the files they came from: uiCount pairs from iFirst in CIndexTimes's maiFileTokens.
struct SIndexUnitTokens
{
	size	uiJob;
	size	uiProject;
	bool	bHeader;	//A header indexed as a unit of its own.
	bool	bLazy;		//It read its project's records, so its headers' declarations could be left unparsed.
	size	uiFirst;
	size	uiCount;
	int64	iTokens;	//All of them.
	int64	iSkipped;	//The header declarations it left unparsed, how many of those it parsed or read after all, and how
	int64	iLoaded;	//many of those were read from their blocks (CCPPParser::NumLazySkipped, NumLazyLoaded,
	int64	iRead;		//NumLazyRead).
};


typedef CArrayTemplate<SIndexUnitTokens>	CArrayIndexUnitTokens;


//Where a workspace's indexing spends its time (CWorkspaceIndex::SetTimes; `hcp65index -times` prints it): each
//phase's time added up over the threads, and each unit's tokens by the file they came from.  From the tokens it works
//out, for each project, how many of the tokens its units parse are in headers its first unit includes (and its first
//two's, and four's): the most that leaving a header's declarations unparsed in the units after them could leave out
//(HCP65IDE's IndexingSpeedPlan.txt, step 0).  The indexing threads add to it, one at a time.
class CIndexTimes
{
protected:
	CMutex					mcMutex;
	int64					maiMicroseconds[IP_NumPhases];	//With mcMutex, as the rest.
	CHashSetString<>		mcFiles;			//The files the units' tokens came from, each by its number.
	CArrayIndexUnitTokens	masUnits;
	CArrayInt				maiFileTokens;		//Pairs: a file's number (-1 for the unit's own file) and the unit's tokens from it.
	size					muiWaiting;			//The most gathered units there were at once waiting for those before them to be merged.
	size					muiRecords;			//The header declarations the projects' first units recorded for the others, and the memory they take.
	size					muiRecordBytes;

public:
	void		Init(void);
	void		Kill(void);
	void		Clear(void);

	void		Add(EIndexPhase ePhase, int64 iMicroseconds);
	void		AddUnit(SIndexUnitTokens* psUnit, CCPPTokeniser* pcTokeniser);
	void		AddWaiting(size uiWaiting);
	void		AddRecords(size uiRecords, size uiBytes);
	int64		GetMicroseconds(EIndexPhase ePhase);
	void		Print(CArrayChars* paszProjects, int64 iMilliseconds, int iThreads, CChars* pszDest);

	static const char*	GetPhaseName(EIndexPhase ePhase);

protected:
	void		PrintPhases(int64 iMilliseconds, int iThreads, CChars* pszDest);
	void		PrintProjects(CArrayChars* paszProjects, CChars* pszDest);
	int64		CountShared(CArrayInt* paiUnits, size uiFirst, CArrayInt* paiStamps, int iStamp);
	static void	AppendPercent(int64 iPart, int64 iWhole, CChars* pszDest);
	static void	AppendShares(size uiUnits, int64 iTokens, int64* paiShared, CChars* pszDest);
};


#endif // __INDEX_TIMES_H__
