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
#include "BaseLib/TextFile.h"
#include "SymbolTable.h"
#include "IndexOrder.h"


//////////////////////////////////////////////////////////////////////////
//
// The index's files, symbols and what else it keeps of the files,
// appended to pszDest in the index's own order.
//
//////////////////////////////////////////////////////////////////////////
void CIndexOrder::Print(CCPPIndex* pcIndex, CChars* pszDest)
{
	size	i;

	for (i = 0; i < pcIndex->NumFiles(); i++)
	{
		pszDest->Append("file\t");
		pszDest->Append((uint64)i);
		pszDest->Append('\t');
		pszDest->Append(pcIndex->GetFileName(i));
		pszDest->AppendNewLine();
	}
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		PrintSymbol(pcIndex, i, pszDest);
	}
	PrintRest(pcIndex, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// A symbol's line, then a line for each of its places, in their order,
// and its base and derived classes'.
//
//////////////////////////////////////////////////////////////////////////
void CIndexOrder::PrintSymbol(CCPPIndex* pcIndex, size uiSymbol, CChars* pszDest)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				i;

	pcSymbol = pcIndex->GetSymbol(uiSymbol);
	pszDest->Append("symbol\t");
	pszDest->Append((uint64)uiSymbol);
	pszDest->Append('\t');
	pszDest->Append(CSymbolTable::GetKindName(pcSymbol->meKind));
	pszDest->Append('\t');
	pszDest->Append(pcSymbol->mszKey);
	if (pcSymbol->mbVirtual)
	{
		pszDest->Append("\tvirtual");
	}
	pszDest->AppendNewLine();
	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		pszDest->Append("at\t");
		PrintPlace(psLocation->uiFile, psLocation->iLine, psLocation->iColumn, pszDest);
		pszDest->Append(':');
		pszDest->Append(psLocation->iLength);
		pszDest->Append('\t');
		pszDest->Append((int32)psLocation->uiRole);
		pszDest->Append('\t');
		pszDest->Append((int32)psLocation->uiUsage);
		pszDest->Append('\t');
		pszDest->AppendHex((uint64)psLocation->uiFlags);
		pszDest->Append('\t');
		pszDest->Append(psLocation->iContainer);
		pszDest->AppendNewLine();
	}
	PrintSymbols("bases", &pcSymbol->maiBases, pszDest);
	PrintSymbols("derived", &pcSymbol->maiDerived, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// A line of symbols' numbers after szName, or nothing if there are none.
//
//////////////////////////////////////////////////////////////////////////
void CIndexOrder::PrintSymbols(const char* szName, CArrayInt* paiSymbols, CChars* pszDest)
{
	size	i;

	if (paiSymbols->NumElements() == 0)
	{
		return;
	}
	pszDest->Append(szName);
	for (i = 0; i < paiSymbols->NumElements(); i++)
	{
		pszDest->Append('\t');
		pszDest->Append(paiSymbols->GetValue(i));
	}
	pszDest->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// <file's number>:<line>:<column>, the line and column from 1.
//
//////////////////////////////////////////////////////////////////////////
void CIndexOrder::PrintPlace(uint32 uiFile, int32 iLine, int32 iColumn, CChars* pszDest)
{
	pszDest->Append((uint64)uiFile);
	pszDest->Append(':');
	pszDest->Append(iLine + 1);
	pszDest->Append(':');
	pszDest->Append(iColumn + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The //noinspection comments, the ThreadRole.h marks and the unit
// checks' findings, each a line, in the index's order.
//
//////////////////////////////////////////////////////////////////////////
void CIndexOrder::PrintRest(CCPPIndex* pcIndex, CChars* pszDest)
{
	SCPPIndexSuppression*	psSuppression;
	SCPPIndexThreadMark*	psMark;
	SCPPIndexFinding*		psFinding;
	size					i;

	for (i = 0; i < pcIndex->NumSuppressions(); i++)
	{
		psSuppression = pcIndex->GetSuppression(i);
		pszDest->Append("suppression\t");
		PrintPlace(psSuppression->uiFile, psSuppression->iFirstLine, psSuppression->iFirstColumn, pszDest);
		pszDest->Append('\t');
		pszDest->Append(psSuppression->szNames);
		pszDest->AppendNewLine();
	}
	for (i = 0; i < pcIndex->NumThreadMarks(); i++)
	{
		psMark = pcIndex->GetThreadMark(i);
		pszDest->Append("mark\t");
		PrintPlace(psMark->uiFile, psMark->iLine, psMark->iColumn, pszDest);
		pszDest->Append('\t');
		pszDest->Append(GetCPPThreadMarkName((ECPPThreadMark)psMark->uiKind));
		pszDest->Append('\t');
		pszDest->Append(psMark->szThread);
		pszDest->Append('\t');
		pszDest->Append(psMark->iSymbol);
		pszDest->AppendNewLine();
	}
	for (i = 0; i < pcIndex->NumFindings(); i++)
	{
		psFinding = pcIndex->GetFinding(i);
		pszDest->Append("finding\t");
		PrintPlace(psFinding->uiFile, psFinding->iLine, psFinding->iColumn, pszDest);
		pszDest->Append('\t');
		pszDest->Append(psFinding->szCheck);
		pszDest->Append('\t');
		pszDest->Append(psFinding->szMessage);
		pszDest->AppendNewLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Print's text written to szFileName.  False if it couldn't be.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexOrder::Write(CCPPIndex* pcIndex, const char* szFileName)
{
	CTextFile	cFile;
	CChars		szText;
	bool		bWritten;

	szText.Init();
	Print(pcIndex, &szText);
	cFile.Init(szText.Text());
	szText.Kill();
	bWritten = cFile.Write(szFileName);
	cFile.Kill();
	return bWritten;
}
