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
#include "BaseLib/StringHelper.h"
#include "IndexLib/WorkspaceIncludes.h"
#include "Analysis.h"
#include "HouseCalls.h"


//The calls the house writes another way (CommonLibraries' CLAUDE.md, "Rules for the code").
static SHouseCall gasHouseCalls[] =
{
	{"strcmp", "StringCompare (BaseLib/StringHelper.h)", "also takes NULL"},
	{"stricmp", "StringInsensitiveCompare (BaseLib/StringHelper.h)", "is the same on every compiler and takes NULL"},
	{"_stricmp", "StringInsensitiveCompare (BaseLib/StringHelper.h)", "is the same on every compiler and takes NULL"},
	{"strcasecmp", "StringInsensitiveCompare (BaseLib/StringHelper.h)", "is the same on every compiler and takes NULL"},
	{"strcmpi", "StringInsensitiveCompare (BaseLib/StringHelper.h)", "is the same on every compiler and takes NULL"},
	{"new", "NewMalloc<T>() (BaseLib/ConstructorCall.h)", "allocates through the house's allocator, zeroes the object and runs its constructor; SafeKill kills and frees it"},
	{"delete", "SafeKill (BaseLib/ConstructorCall.h)", "kills the object (its Kill) and frees it through the house's allocator"},
};
#define NUM_HOUSE_CALLS	(sizeof(gasHouseCalls) / sizeof(SHouseCall))

//The house's own functions for those calls, which call them.
static const char* gaszHouseCallsFunctions[] = {"StringCompare", "StringInsensitiveCompare", "NewMalloc", "New", "SafeKill", NULL};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CHouseCalls::GetName(void)
{
	return "HouseCalls";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CHouseCalls::GetFinds(void)
{
	return "A call the house writes another way: `#!text strcmp` (and `#!text stricmp`, `#!text strcasecmp`), where "
		"it calls [`StringCompare`] (or [`StringInsensitiveCompare`]); `#!text new` and `#!text delete`, where "
		"it calls [`NewMalloc`] and [`SafeKill`].  Once a function and call, at the first, counted.  Not a "
		"member of the same name, nor `#!text new` given a place, nor in a file that reaches none of BaseLib's "
		"headers.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CHouseCalls::GetDo(void)
{
	return "Call the house's function.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CHouseCalls::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHouseCalls::Start(void)
{
	maiReaches.Init();
	maiReaches.Resize(mpcIndex->NumFiles());
	maiReaches.SetArrayValues(HOUSE_CALLS_UNKNOWN);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHouseCalls::Stop(void)
{
	maiReaches.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each call of the table's in the body, counted; reported at its first.
//
//////////////////////////////////////////////////////////////////////////
void CHouseCalls::InspectBody(void)
{
	int32	i;
	int		iCall;
	int32	aiFirsts[NUM_HOUSE_CALLS];
	int		aiCounts[NUM_HOUSE_CALLS];
	size	j;

	if (IsHouseFunction())
	{
		return;
	}
	for (j = 0; j < NUM_HOUSE_CALLS; j++)
	{
		aiFirsts[j] = -1;
		aiCounts[j] = 0;
	}
	for (i = 0; i < (int32)mpsBody->maiTokens.NumElements(); i++)
	{
		iCall = MatchCall(i);
		if (iCall >= 0)
		{
			if (aiCounts[iCall] == 0)
			{
				aiFirsts[iCall] = i;
			}
			aiCounts[iCall]++;
		}
	}
	for (j = 0; j < NUM_HOUSE_CALLS; j++)
	{
		if ((aiCounts[j] > 0) && ReachesHouse(mpsBody->uiFile))
		{
			Report((int)j, aiFirsts[j], aiCounts[j]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the table's calls the token at iToken is, or -1: a function's
// name followed by (, not after . or ->; new not followed by ( (a place)
// and delete, neither after operator.
//
//////////////////////////////////////////////////////////////////////////
int CHouseCalls::MatchCall(int32 iToken)
{
	const char*	szText;
	size		i;

	szText = mpcBodies->GetTokenText(mpsBody, iToken);
	i = FindStringInTable(szText, &gasHouseCalls[0].szCall, sizeof(SHouseCall), NUM_HOUSE_CALLS);
	if ((i == ARRAY_ELEMENT_NOT_FOUND) || IsAfterMember(iToken) || (StringCompare(mpcBodies->GetTokenText(mpsBody, iToken - 1), "operator") == 0))
	{
		return -1;
	}
	if (StringCompare(szText, "new") == 0)
	{
		return (StringCompare(mpcBodies->GetTokenText(mpsBody, iToken + 1), "(") != 0) ? (int)i : -1;
	}
	if (StringCompare(szText, "delete") == 0)
	{
		return (int)i;
	}
	return (StringCompare(mpcBodies->GetTokenText(mpsBody, iToken + 1), "(") == 0) ? (int)i : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the token before iToken is . or ->: a member of the same name.
//
//////////////////////////////////////////////////////////////////////////
bool CHouseCalls::IsAfterMember(int32 iToken)
{
	const char*	szBefore;

	szBefore = mpcBodies->GetTokenText(mpsBody, iToken - 1);
	return (StringCompare(szBefore, ".") == 0) || (StringCompare(szBefore, "->") == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The finding at the statement holding the body's first call iCall of
// the table's, iCount of them in it.
//
//////////////////////////////////////////////////////////////////////////
void CHouseCalls::Report(int iCall, int32 iToken, int iCount)
{
	SCPPIndexStatement*	psStatement;
	SHouseCall*			psCall;
	CChars				szMessage;

	psStatement = CAnalysis::FindInnermostStatement(mpsBody, iToken);
	if (psStatement == NULL)
	{
		return;
	}
	psCall = &gasHouseCalls[iCall];
	szMessage.Init(mpsBody->szName.Text());
	szMessage.AppendList(" uses ", psCall->szCall, NULL);
	if (iCount > 1)
	{
		szMessage.Append(' ');
		szMessage.Append(iCount);
		szMessage.Append(" times");
	}
	szMessage.AppendList(" where the house calls ", psCall->szHouse, ", which ", psCall->szWhy, ".  Call it.", NULL);
	mpcAnalysis->AddStatementFinding(this, mpsBody, psStatement, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the body is one of the house's own functions for the calls,
// which call them: its name, less its class and parameters.
//
//////////////////////////////////////////////////////////////////////////
bool CHouseCalls::IsHouseFunction(void)
{
	const char*	szName;
	const char*	szStart;
	const char*	szOpen;

	szName = mpsBody->szName.Text();
	szOpen = strchr(szName, '(');
	if (szOpen == NULL)
	{
		szOpen = szName + strlen(szName);
	}
	for (szStart = szOpen; (szStart > szName) && (szStart[-1] != ':'); szStart--)
	{
	}
	return IsStringInList(szStart, (size)(szOpen - szStart), gaszHouseCallsFunctions);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the file is BaseLib's or reaches a header of it, asked of the
// #include graph once a file.  Without a graph (no workspace) it is taken
// to.
//
//////////////////////////////////////////////////////////////////////////
bool CHouseCalls::ReachesHouse(uint32 uiFile)
{
	CIncludeGraph*	pcGraph;
	CArrayInt		aiReached;
	size			i;
	bool			bReaches;

	pcGraph = mpcAnalysis->GetIncludeGraph();
	if (!pcGraph)
	{
		return true;
	}
	if (maiReaches.GetValue(uiFile) == HOUSE_CALLS_UNKNOWN)
	{
		aiReached.Init();
		pcGraph->FindReached(pcGraph->Get(mpcIndex->GetFileName(uiFile)), -1, NULL, &aiReached);
		bReaches = IsHouseFile(mpcIndex->GetFileName(uiFile));
		for (i = 0; (i < aiReached.NumElements()) && !bReaches; i++)
		{
			bReaches = IsHouseFile(pcGraph->GetFileName(aiReached.GetValue(i)));
		}
		aiReached.Kill();
		maiReaches.SetValue(uiFile, bReaches ? 1 : 0);
	}
	return maiReaches.GetValue(uiFile) == 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHouseCalls::IsHouseFile(const char* szFileName)
{
	return CAnalysis::HasPathPart(szFileName, HOUSE_CALLS_FOLDER, true);
}

