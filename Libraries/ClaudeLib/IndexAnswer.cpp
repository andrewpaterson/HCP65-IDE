/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ClaudeLib

Codaphela ClaudeLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ClaudeLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ClaudeLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/StringHelper.h"
#include "IndexAnswer.h"


//////////////////////////////////////////////////////////////////////////
//
// An answer with nothing in it yet.
//
//////////////////////////////////////////////////////////////////////////
void CIndexAnswer::Init(void)
{
	mszText.Init();
	mszFile.Init();
	muiPlaces = 0;
	muiLeftOut = 0;
	mbError = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexAnswer::Kill(void)
{
	mszFile.Kill();
	mszText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The call failed: the answer is this, whatever was in it.
//
//////////////////////////////////////////////////////////////////////////
void CIndexAnswer::SetError(const char* szText)
{
	mszText.Set(szText);
	mszFile.Clear();
	mbError = true;
}


//////////////////////////////////////////////////////////////////////////
//
// A line that isn't one of what was found: a heading, or what is said of
// the answer.  It always goes in.
//
//////////////////////////////////////////////////////////////////////////
void CIndexAnswer::AddLine(const char* szLine)
{
	mszText.Append(szLine);
	mszText.Append('\n');
	mszFile.Clear();
}


//////////////////////////////////////////////////////////////////////////
//
// One of what was found that has no place of its own.  False if there was
// no room, and it is only counted.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexAnswer::AddItem(const char* szLine)
{
	if (!HasRoom(StrLen(szLine) + 1))
	{
		return false;
	}
	AddLine(szLine);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A place found: its file (named once for those of it added in a row), its
// line (0 based; written from 1), what is there (NULL for nothing said) and
// its code (NULL for none).  False if there was no room, and it is only
// counted.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexAnswer::AddPlace(const char* szFile, int32 iLine, const char* szWhat, const char* szCode)
{
	CChars	szPlace;
	bool	bAdded;

	szPlace.Init();
	if (!mszFile.Equals(szFile))
	{
		szPlace.Append(szFile)->Append('\n');
	}
	szPlace.Append("  ")->Append(iLine + 1)->Append(':');
	if (szWhat && (szWhat[0] != '\0'))
	{
		szPlace.Append(' ')->Append(szWhat);
		if (szCode && (szCode[0] != '\0'))
		{
			szPlace.Append(':');
		}
	}
	if (szCode && (szCode[0] != '\0'))
	{
		szPlace.Append(' ');
		AppendCode(&szPlace, szCode);
	}
	szPlace.Append('\n');

	bAdded = HasRoom((size)szPlace.Length());
	if (bAdded)
	{
		mszText.Append(szPlace);
		mszFile.Set(szFile);
	}
	szPlace.Kill();
	return bAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// Places there are that aren't given at all: once some are, no more are
// let in.
//
//////////////////////////////////////////////////////////////////////////
void CIndexAnswer::AddLeftOut(size uiPlaces)
{
	muiLeftOut += uiPlaces;
}


//////////////////////////////////////////////////////////////////////////
//
// What was left out, if anything was, and szHow: how to ask for less.
//
//////////////////////////////////////////////////////////////////////////
void CIndexAnswer::AddCut(const char* szHow)
{
	CChars	szLine;

	if (muiLeftOut == 0)
	{
		return;
	}
	szLine.Init("Cut: ");
	szLine.Append((uint64)muiPlaces)->Append(" of ")->Append((uint64)(muiPlaces + muiLeftOut))->Append(" are listed. ")->Append(szHow);
	AddLine(szLine.Text());
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one more of what was found, uiLength long, goes in; it is counted
// either way.  Once one hasn't, none does, so that what is listed is the
// first of them.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexAnswer::HasRoom(size uiLength)
{
	if ((muiLeftOut > 0) || (muiPlaces >= INDEX_ANSWER_PLACES) || ((size)mszText.Length() + uiLength > INDEX_ANSWER_LENGTH))
	{
		muiLeftOut++;
		return false;
	}
	muiPlaces++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// szCode's first INDEX_ANSWER_CODE characters, "..." after them if there
// are more.  A character of several bytes isn't cut in two.
//
//////////////////////////////////////////////////////////////////////////
void CIndexAnswer::AppendCode(CChars* pszDest, const char* szCode)
{
	size	uiLength;

	uiLength = StrLen(szCode);
	if (uiLength <= INDEX_ANSWER_CODE)
	{
		pszDest->Append(szCode);
		return;
	}
	for (uiLength = INDEX_ANSWER_CODE; (uiLength > 0) && ((szCode[uiLength] & 0xc0) == 0x80); uiLength--)
	{
	}
	pszDest->Append(szCode, uiLength);
	pszDest->Append("...");
}


const char* CIndexAnswer::GetText(void) { return mszText.Text(); }
size CIndexAnswer::GetLength(void) const { return (size)mszText.Length(); }
bool CIndexAnswer::IsError(void) const { return mbError; }
size CIndexAnswer::NumPlaces(void) const { return muiPlaces; }
size CIndexAnswer::NumLeftOut(void) const { return muiLeftOut; }

