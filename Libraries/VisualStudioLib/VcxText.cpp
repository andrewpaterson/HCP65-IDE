/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela VisualStudioLib

Codaphela VisualStudioLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela VisualStudioLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela VisualStudioLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/TextFile.h"
#include "VcxText.h"


//////////////////////////////////////////////////////////////////////////
//
// The file szFileName's text, byte for byte, appended to pszDest.  False
// if it can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool ReadVcxText(const char* szFileName, CChars* pszDest)
{
	CTextFile	cFile;
	bool		bResult;

	cFile.Init();
	bResult = cFile.Read(szFileName);
	if (bResult)
	{
		pszDest->AppendSubString(cFile.Text(), (size)cFile.Length());
	}
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// pszText written to the file szFileName, byte for byte.  False if it
// can't be written.
//
//////////////////////////////////////////////////////////////////////////
bool WriteVcxText(const char* szFileName, CChars* pszText)
{
	CTextFile	cFile;
	bool		bResult;

	cFile.Init();
	cFile.mcText.AppendSubString(pszText->Text(), (lsize)pszText->Length());
	bResult = cFile.Write(szFileName);
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The line ending a text writes: a carriage return and a line feed if it
// has one, else a line feed.
//
//////////////////////////////////////////////////////////////////////////
const char* FindVcxNewLine(const char* szText)
{
	return strstr(szText, "\r\n") ? "\r\n" : "\n";
}


//////////////////////////////////////////////////////////////////////////
//
// Text as an element's: & < and > as their entities.
//
//////////////////////////////////////////////////////////////////////////
void EscapeVcxValue(const char* szValue, CChars* pszDest)
{
	pszDest->Set(szValue);
	pszDest->Replace("&", "&amp;");
	pszDest->Replace("<", "&lt;");
	pszDest->Replace(">", "&gt;");
}


//////////////////////////////////////////////////////////////////////////
//
// Writes szValue, escaped, over the text from uiValue to uiValueEnd.
// False if it says that already.
//
//////////////////////////////////////////////////////////////////////////
bool ReplaceVcxValue(CChars* pszText, size uiValue, size uiValueEnd, const char* szValue)
{
	CChars	szEscaped;
	CChars	szOld;
	bool	bReplace;

	szEscaped.Init();
	EscapeVcxValue(szValue, &szEscaped);
	szOld.Init();
	szOld.AppendSubString(pszText->Text(), uiValue, uiValueEnd);
	bReplace = !szOld.Equals(szEscaped);
	if (bReplace)
	{
		pszText->Remove(uiValue, uiValueEnd);
		pszText->Insert(uiValue, szEscaped.Text());
	}
	szOld.Kill();
	szEscaped.Kill();
	return bReplace;
}


//////////////////////////////////////////////////////////////////////////
//
// An element's text as it was written: its entities as their characters.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CMarkupBase's ReplaceIllegalChars goes the other way, characters to entities.
void UnescapeVcxValue(CChars* pszValue)
{
	pszValue->Replace("&lt;", "<");
	pszValue->Replace("&gt;", ">");
	pszValue->Replace("&quot;", "\"");
	pszValue->Replace("&apos;", "'");
	pszValue->Replace("&amp;", "&");
}


//////////////////////////////////////////////////////////////////////////
//
// The start of the line uiAt is in.
//
//////////////////////////////////////////////////////////////////////////
size StartOfVcxLine(const char* szText, size uiAt)
{
	while ((uiAt > 0) && (szText[uiAt - 1] != '\n'))
	{
		uiAt--;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The start of the line after the one uiAt is in.
//
//////////////////////////////////////////////////////////////////////////
size AfterVcxLine(const char* szText, size uiAt)
{
	while ((szText[uiAt] != '\0') && (szText[uiAt] != '\n'))
	{
		uiAt++;
	}
	return (szText[uiAt] == '\n') ? uiAt + 1 : uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The indent of the line uiAt is in: its spaces and tabs.
//
//////////////////////////////////////////////////////////////////////////
void GetVcxIndent(const char* szText, size uiAt, CChars* pszDest)
{
	size	uiStart;
	size	uiEnd;

	uiStart = StartOfVcxLine(szText, uiAt);
	uiEnd = uiStart;
	while ((szText[uiEnd] == ' ') || (szText[uiEnd] == '\t'))
	{
		uiEnd++;
	}
	pszDest->Set("");
	pszDest->AppendSubString(szText, uiStart, uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// A configuration's name's platform: what follows its first bar, NULL if
// it has none.
//
//////////////////////////////////////////////////////////////////////////
const char* FindVcxPlatform(const char* szName)
{
	const char*	szBar;

	szBar = strchr(szName, '|');
	return szBar ? szBar + 1 : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A configuration's name's configuration, appended to pszDest: what
// comes before its first bar, all of it if it has none.
//
//////////////////////////////////////////////////////////////////////////
void AppendVcxConfiguration(const char* szName, CChars* pszDest)
{
	const char*	szBar;

	szBar = strchr(szName, '|');
	pszDest->AppendSubString(szName, szBar ? (size)(szBar - szName) : strlen(szName));
}

