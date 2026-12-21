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
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "ChangeHistory.h"


//git log's arguments after the commits' count (AddLogArguments).
static const char* gaszChangeHistoryArguments[] = { "--no-merges", "--format=tformat:commit", "-p", "-U0", "--no-color", "--no-ext-diff", "--", "*.cpp", "*.h", NULL };


//////////////////////////////////////////////////////////////////////////
//
// Whether szName (uiLength characters) has a scope: "::" in it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsScoped(const char* szName, size uiLength)
{
	size	i;

	for (i = 0; i + 1 < uiLength; i++)
	{
		if ((szName[i] == ':') && (szName[i + 1] == ':'))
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
void CChangeHistory::Init(void)
{
	mcFunctions.Init();
	mcPairs.Init();
	maiCommit.Init();
	muiCommits = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChangeHistory::Kill(void)
{
	maiCommit.Kill();
	mcPairs.Kill();
	mcFunctions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// git log's arguments for the text AddLog reads: the most recent commits
// (CHANGE_HISTORY_COMMITS), merges left out, each started "commit", its
// C++ files' hunks with no lines of context.
//
//////////////////////////////////////////////////////////////////////////
void CChangeHistory::AddLogArguments(CArrayChars* paszArguments)
{
	CChars	szCount;
	size	i;

	szCount.Init("--max-count=");
	szCount.Append((int)CHANGE_HISTORY_COMMITS);
	paszArguments->Add("log");
	paszArguments->Add(szCount.Text());
	for (i = 0; gaszChangeHistoryArguments[i] != NULL; i++)
	{
		paszArguments->Add(gaszChangeHistoryArguments[i]);
	}
	szCount.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The commits of szLog, git log's text (AddLogArguments), added: each
// hunk's function, by its header, unless the hunk starts with a function
// of its own (after comments or blank lines: a function added after the
// header's), and each function a hunk's lines define.
//
//////////////////////////////////////////////////////////////////////////
void CChangeHistory::AddLog(const char* szLog)
{
	const char*	szLine;
	const char*	szEnd;
	const char*	szHeader;
	const char*	szHunk;
	size		uiHeaderLength;
	bool		bCommit;
	bool		bFile;

	bCommit = false;
	bFile = false;
	szHeader = NULL;
	szHunk = NULL;
	szEnd = NULL;
	uiHeaderLength = 0;
	for (szLine = szLog; *szLine != '\0'; szLine = (*szEnd == '\n') ? szEnd + 1 : szEnd)
	{
		szEnd = strchr(szLine, '\n');
		if (szEnd == NULL)
		{
			szEnd = szLine + strlen(szLine);
		}
		if ((szHeader != NULL) && ((*szLine == '+') || (*szLine == '-') || (*szLine == '\\')) && !StringStartsWith(szLine, "+++ ") && !StringStartsWith(szLine, "--- "))
		{
			continue;
		}
		if (szHeader != NULL)
		{
			AddHunk(szHeader, uiHeaderLength, szHunk, (size)(szLine - szHunk));
			szHeader = NULL;
		}
		if (StringStartsWith(szLine, "commit") && ((szLine[6] == '\n') || (szLine[6] == '\0')))
		{
			if (bCommit)
			{
				EndCommit();
			}
			bCommit = true;
			bFile = false;
		}
		else if (StringStartsWith(szLine, "+++ "))
		{
			bFile = StringStartsWith(szLine, "+++ b/");
		}
		else if (bFile && StringStartsWith(szLine, "@@ "))
		{
			szHeader = strstr(szLine + 3, "@@");
			if ((szHeader == NULL) || (szHeader > szEnd))
			{
				szHeader = NULL;
				continue;
			}
			szHeader += 2;
			uiHeaderLength = (size)(szEnd - szHeader);
			szHunk = szEnd + ((*szEnd == '\n') ? 1 : 0);
		}
	}
	if (szHeader != NULL)
	{
		AddHunk(szHeader, uiHeaderLength, szHunk, (size)(szEnd - szHunk));
	}
	if (bCommit)
	{
		EndCommit();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A hunk's functions: those its lines (each starting + or -) define, and
// the one its header names unless the first of its lines that isn't a
// comment or blank defines one.
//
//////////////////////////////////////////////////////////////////////////
void CChangeHistory::AddHunk(const char* szHeader, size uiHeaderLength, const char* szLines, size uiLength)
{
	const char*	szLine;
	const char*	szEnd;
	const char*	szStop;
	size		uiStart;
	size		uiNameLength;
	bool		bFirst;
	bool		bDefines;

	bFirst = true;
	szStop = szLines + uiLength;
	for (szLine = szLines; szLine < szStop; szLine = szEnd + 1)
	{
		szEnd = (const char*)memchr(szLine, '\n', (size)(szStop - szLine));
		if (szEnd == NULL)
		{
			szEnd = szStop;
		}
		if (IsCommentOrBlank(szLine + 1, (size)(szEnd - szLine) - 1))
		{
			continue;
		}
		bDefines = ReadDefinedName(szLine + 1, (size)(szEnd - szLine) - 1, &uiStart, &uiNameLength);
		if (bDefines)
		{
			AddFunction(szLine + 1 + uiStart, uiNameLength);
		}
		else if (bFirst && ReadDefinedName(szHeader, uiHeaderLength, &uiStart, &uiNameLength))
		{
			AddFunction(szHeader + uiStart, uiNameLength);
		}
		bFirst = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szLine (uiLength characters, its + or - taken off) is blank or
// a comment's: a hunk's opening lines a function added below another
// starts with.
//
//////////////////////////////////////////////////////////////////////////
bool CChangeHistory::IsCommentOrBlank(const char* szLine, size uiLength)
{
	size	i;

	for (i = 0; (i < uiLength) && ((szLine[i] == ' ') || (szLine[i] == '\t') || (szLine[i] == '\r')); i++)
	{
	}
	return (i == uiLength) || (szLine[i] == '/') || ((szLine[i] == '*') && ((i + 1 == uiLength) || (szLine[i + 1] != '=')));
}


//////////////////////////////////////////////////////////////////////////
//
// The scoped name szLine (uiLength characters) defines, a function's
// first line as the house writes it: from its first column, the name
// (CFoo::Bar, CFoo::~CFoo) before the first '(', and not a declaration
// (ending ';').  Its start and length put in puiStart and puiNameLength.
//
//////////////////////////////////////////////////////////////////////////
bool CChangeHistory::ReadDefinedName(const char* szLine, size uiLength, size* puiStart, size* puiNameLength)
{
	const char*	szOpen;
	size		uiOpen;
	size		uiStart;
	size		uiEnd;

	for (uiStart = 0; (uiStart < uiLength) && (szLine[uiStart] == ' '); uiStart++)
	{
	}
	szLine += uiStart;
	uiLength -= uiStart;
	for (uiEnd = uiLength; (uiEnd > 0) && ((szLine[uiEnd - 1] == ' ') || (szLine[uiEnd - 1] == '\t') || (szLine[uiEnd - 1] == '\r')); uiEnd--)
	{
	}
	if ((uiLength == 0) || !IsAsciiNameStart(szLine[0]) || ((uiEnd > 0) && (szLine[uiEnd - 1] == ';')))
	{
		return false;
	}
	szOpen = (const char*)memchr(szLine, '(', uiLength);
	if (szOpen == NULL)
	{
		return false;
	}
	uiOpen = (size)(szOpen - szLine);
	for (uiEnd = uiOpen; (uiEnd > 0) && (szLine[uiEnd - 1] == ' '); uiEnd--)
	{
	}
	for (*puiStart = uiEnd; (*puiStart > 0) && (IsAsciiNameCharacter(szLine[*puiStart - 1]) || (szLine[*puiStart - 1] == ':') || (szLine[*puiStart - 1] == '~')); (*puiStart)--)
	{
	}
	*puiNameLength = uiEnd - *puiStart;
	if ((*puiNameLength < 4) || (szLine[*puiStart] == ':') || !IsScoped(&szLine[*puiStart], *puiNameLength) || (szLine[uiEnd - 1] == ':'))
	{
		return false;
	}
	*puiStart += uiStart;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The function named szName (uiLength characters) changed by the commit
// being read.
//
//////////////////////////////////////////////////////////////////////////
void CChangeHistory::AddFunction(const char* szName, size uiLength)
{
	bool	bAdded;
	size	uiIndex;

	uiIndex = mcFunctions.FindOrAddIndex(szName, uiLength, &bAdded);
	if (bAdded)
	{
		*mcFunctions.GetValue(uiIndex) = 0;
	}
	maiCommit.AddIfUnique((int)uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The commit read: each of its functions' commits counted, and each pair
// of them unless it changed more than CHANGE_HISTORY_MOST_FUNCTIONS.
//
//////////////////////////////////////////////////////////////////////////
void CChangeHistory::EndCommit(void)
{
	int32*	piTogether;
	bool	bAdded;
	size	i;
	size	j;

	muiCommits++;
	for (i = 0; i < maiCommit.NumElements(); i++)
	{
		(*mcFunctions.GetValue((size)maiCommit.GetValue(i)))++;
	}
	if (maiCommit.NumElements() <= CHANGE_HISTORY_MOST_FUNCTIONS)
	{
		for (i = 0; i < maiCommit.NumElements(); i++)
		{
			for (j = i + 1; j < maiCommit.NumElements(); j++)
			{
				piTogether = mcPairs.FindOrAdd(GetPairKey((size)maiCommit.GetValue(i), (size)maiCommit.GetValue(j)), &bAdded);
				*piTogether = bAdded ? 1 : *piTogether + 1;
			}
		}
	}
	maiCommit.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Two functions' key in mcPairs, the lower first whichever order given.
//
//////////////////////////////////////////////////////////////////////////
int64 CChangeHistory::GetPairKey(size uiFirst, size uiSecond)
{
	if (uiFirst > uiSecond)
	{
		return ((int64)uiSecond << 32) | (int64)uiFirst;
	}
	return ((int64)uiFirst << 32) | (int64)uiSecond;
}


//////////////////////////////////////////////////////////////////////////
//
// The commits changing both of two functions (GetFunction's numbers).
//
//////////////////////////////////////////////////////////////////////////
int32 CChangeHistory::GetTogether(size uiFirst, size uiSecond)
{
	int32*	piTogether;

	piTogether = mcPairs.Get(GetPairKey(uiFirst, uiSecond));
	return (piTogether != NULL) ? *piTogether : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The pair numbered uiIndex: its functions put in puiFirst and puiSecond,
// the commits changing both returned.
//
//////////////////////////////////////////////////////////////////////////
int32 CChangeHistory::GetPair(size uiIndex, size* puiFirst, size* puiSecond)
{
	int64	lliKey;

	lliKey = *mcPairs.GetKey(uiIndex);
	*puiFirst = (size)(lliKey >> 32);
	*puiSecond = (size)(lliKey & 0xFFFFFFFF);
	return *mcPairs.GetValue(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The function numbered uiIndex: its name, and the commits changing it.
//
//////////////////////////////////////////////////////////////////////////
const char* CChangeHistory::GetFunction(size uiIndex)
{
	return mcFunctions.GetKey(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The number of the function named szName, -1 if no commit changed it.
//
//////////////////////////////////////////////////////////////////////////
int32 CChangeHistory::Find(const char* szName)
{
	size	uiIndex;

	uiIndex = mcFunctions.Find(szName);
	return (uiIndex < mcFunctions.NumElements()) ? (int32)uiIndex : -1;
}


int32 CChangeHistory::GetChanges(size uiIndex) { return *mcFunctions.GetValue(uiIndex); }
size CChangeHistory::NumCommits(void) { return muiCommits; }
size CChangeHistory::NumFunctions(void) { return mcFunctions.NumElements(); }
size CChangeHistory::NumPairs(void) { return mcPairs.NumElements(); }

