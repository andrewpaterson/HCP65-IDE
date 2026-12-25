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
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/SystemRandom.h"
#include "IndexMessage.h"


#define INDEX_MAGIC			"HCP65IDX "
#define INDEX_MAGIC_LENGTH	9

//A number is written as eight hexadecimal digits.
#define INDEX_NUMBER_LENGTH	8


//////////////////////////////////////////////////////////////////////////
//
// The number of the INDEX_NUMBER_LENGTH digits at szText, which end with
// cAfter.  False if they aren't digits or something else is after them.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: a JEDEC checksum is four digits with nothing after them, and another library's.
static bool ReadIndexNumber(const char* szText, char cAfter, uint32* puiDest)
{
	uint32	uiValue;
	size	uiDigit;
	size	i;

	uiValue = 0;
	for (i = 0; i < INDEX_NUMBER_LENGTH; i++)
	{
		uiDigit = GetCharHex(szText[i]);
		if (uiDigit == MAX_SIZE)
		{
			return false;
		}
		uiValue = (uiValue << 4) | (uint32)uiDigit;
	}
	*puiDest = uiValue;
	return szText[INDEX_NUMBER_LENGTH] == cAfter;
}


//////////////////////////////////////////////////////////////////////////
//
// Its length and then itself.
//
//////////////////////////////////////////////////////////////////////////
static void WriteIndexText(CChars* pszDest, const char* szText)
{
	pszDest->AppendHexLower(StrLen(szText), INDEX_NUMBER_LENGTH)->Append(':')->Append(szText);
}


//////////////////////////////////////////////////////////////////////////
//
// The text at *puiPos, which is moved after it.  False if it isn't all
// there.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadIndexText(const char* szText, size uiLength, size* puiPos, CChars* pszDest)
{
	uint32	uiText;

	if ((uiLength - *puiPos < INDEX_NUMBER_LENGTH + 1) || !ReadIndexNumber(&szText[*puiPos], ':', &uiText))
	{
		return false;
	}
	*puiPos += INDEX_NUMBER_LENGTH + 1;
	if (uiText > uiLength - *puiPos)
	{
		return false;
	}
	pszDest->Clear();
	pszDest->Append(&szText[*puiPos], uiText);
	*puiPos += uiText;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexRequest::Init(void)
{
	mszTool.Init();
	mszFolder.Init();
	mcArguments.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexRequest::Kill(void)
{
	mcArguments.Kill();
	mszFolder.Kill();
	mszTool.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Appends the request, header and all, as the holder of szToken sends it.
//
//////////////////////////////////////////////////////////////////////////
void CIndexRequest::Write(CChars* pszDest, const char* szToken)
{
	CChars	szBody;
	size	i;

	szBody.Init();
	WriteIndexText(&szBody, mszTool.Text());
	WriteIndexText(&szBody, mszFolder.Text());
	for (i = 0; i < mcArguments.NumElements(); i++)
	{
		WriteIndexText(&szBody, mcArguments.GetName(i));
		WriteIndexText(&szBody, mcArguments.GetValue(i));
	}

	pszDest->Append(INDEX_MAGIC)->Append(szToken)->Append(' ')->AppendHexLower(INDEX_PROTOCOL, INDEX_NUMBER_LENGTH)->Append(' ');
	pszDest->AppendHexLower(szBody.Length(), INDEX_NUMBER_LENGTH)->Append('\n')->Append(szBody);
	szBody.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Reads what follows a request's header.  False if it isn't a request.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexRequest::Read(const char* szText, size uiLength)
{
	CChars	szName;
	CChars	szValue;
	size	uiPos;
	bool	bRead;

	uiPos = 0;
	if (!ReadIndexText(szText, uiLength, &uiPos, &mszTool) || !ReadIndexText(szText, uiLength, &uiPos, &mszFolder))
	{
		return false;
	}
	szName.Init();
	szValue.Init();
	bRead = true;
	while (bRead && (uiPos < uiLength))
	{
		bRead = ReadIndexText(szText, uiLength, &uiPos, &szName) && ReadIndexText(szText, uiLength, &uiPos, &szValue);
		if (bRead)
		{
			mcArguments.Add(szName.Text(), szValue.Text());
		}
	}
	szValue.Kill();
	szName.Kill();
	return bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// The header in the INDEX_REQUEST_HEADER_LENGTH characters at szText.
// False if they aren't one.  Its protocol and token aren't checked.
//
//////////////////////////////////////////////////////////////////////////
bool ReadIndexRequestHeader(const char* szText, SIndexRequestHeader* psDest)
{
	const char*	szNumbers;

	if (memcmp(szText, INDEX_MAGIC, INDEX_MAGIC_LENGTH) != 0)
	{
		return false;
	}
	memcpy(psDest->szToken, &szText[INDEX_MAGIC_LENGTH], INDEX_TOKEN_LENGTH);
	psDest->szToken[INDEX_TOKEN_LENGTH] = '\0';
	szNumbers = &szText[INDEX_MAGIC_LENGTH + INDEX_TOKEN_LENGTH];
	return (szNumbers[0] == ' ') && ReadIndexNumber(&szNumbers[1], ' ', &psDest->uiProtocol) && ReadIndexNumber(&szNumbers[1 + INDEX_NUMBER_LENGTH + 1], '\n', &psDest->uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
// Appends an answer, header and all.
//
//////////////////////////////////////////////////////////////////////////
void WriteIndexAnswer(CChars* pszDest, bool bError, const char* szText, size uiLength)
{
	pszDest->Append(INDEX_MAGIC)->AppendHexLower(INDEX_PROTOCOL, INDEX_NUMBER_LENGTH)->Append(' ')->Append(bError ? '1' : '0')->Append(' ');
	pszDest->AppendHexLower(uiLength, INDEX_NUMBER_LENGTH)->Append('\n')->Append(szText, uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
// The header in the INDEX_ANSWER_HEADER_LENGTH characters at szText.
// False if they aren't one: something that isn't the IDE answered.
//
//////////////////////////////////////////////////////////////////////////
bool ReadIndexAnswerHeader(const char* szText, SIndexAnswerHeader* psDest)
{
	const char*	szError;

	szError = &szText[INDEX_MAGIC_LENGTH + INDEX_NUMBER_LENGTH + 1];
	if ((memcmp(szText, INDEX_MAGIC, INDEX_MAGIC_LENGTH) != 0) || !ReadIndexNumber(&szText[INDEX_MAGIC_LENGTH], ' ', &psDest->uiProtocol))
	{
		return false;
	}
	psDest->bError = (szError[0] == '1');
	return ((szError[0] == '0') || (szError[0] == '1')) && (szError[1] == ' ') && ReadIndexNumber(&szError[2], '\n', &psDest->uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
// A token no one can guess.  False if the system has no random bytes to
// make it of.
//
//////////////////////////////////////////////////////////////////////////
bool MakeIndexToken(CChars* pszDest)
{
	uint8	auiRandom[INDEX_TOKEN_BYTES];
	size	i;

	pszDest->Clear();
	if (!SystemRandomBytes(auiRandom, INDEX_TOKEN_BYTES))
	{
		return false;
	}
	for (i = 0; i < INDEX_TOKEN_BYTES; i++)
	{
		pszDest->AppendHexLower(auiRandom[i], 2);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two tokens are the same, taking as long to say no wherever they
// first differ, so that how long it takes gives nothing away.
//
//////////////////////////////////////////////////////////////////////////
bool IsSameIndexToken(const char* szToken, const char* szOther)
{
	uint8	uiDifferent;
	size	i;

	if ((StrLen(szToken) != INDEX_TOKEN_LENGTH) || (StrLen(szOther) != INDEX_TOKEN_LENGTH))
	{
		return false;
	}
	uiDifferent = 0;
	for (i = 0; i < INDEX_TOKEN_LENGTH; i++)
	{
		uiDifferent |= (uint8)(szToken[i] ^ szOther[i]);
	}
	return uiDifferent == 0;
}

