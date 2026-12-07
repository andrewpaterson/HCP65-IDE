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
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "UnusedStaticFunction.h"
#include "Analysis.h"


//////////////////////////////////////////////////////////////////////////
//
// Findings in order of file, line, column and check.
//
//////////////////////////////////////////////////////////////////////////
static int CompareInspectionFindings(const void* pvLeft, const void* pvRight)
{
	SInspectionFinding*	psLeft;
	SInspectionFinding*	psRight;
	int					iCompare;

	psLeft = (SInspectionFinding*)pvLeft;
	psRight = (SInspectionFinding*)pvRight;
	iCompare = StringCompare(psLeft->szFile.Text(), psRight->szFile.Text());
	if (iCompare != 0)
	{
		return iCompare;
	}
	if (psLeft->iLine != psRight->iLine)
	{
		return (psLeft->iLine < psRight->iLine) ? -1 : 1;
	}
	if (psLeft->iColumn != psRight->iColumn)
	{
		return (psLeft->iColumn < psRight->iColumn) ? -1 : 1;
	}
	return StringCompare(psLeft->szName, psRight->szName);
}


//////////////////////////////////////////////////////////////////////////
//
// The analysis of pcIndex's files under szRoot (every file if it is NULL
// or empty).  It has no checks until AddInspections or AddInspection.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::Init(CCPPIndex* pcIndex, const char* szRoot)
{
	mpcIndex = pcIndex;
	mszRoot.Init(szRoot ? szRoot : "");
	if (!mszRoot.Empty() && !mszRoot.EndsWith('/') && !mszRoot.EndsWith('\\'))
	{
		mszRoot.Append('/');
	}
	mapcInspections.Init();
	masFindings.Init();
	maiSuppressed.Init();
	maszUnparsed.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::Kill(void)
{
	size			i;
	CInspection*	pcInspection;

	maszUnparsed.Kill();
	maiSuppressed.Kill();
	KillInspectionFindings(&masFindings);
	for (i = 0; i < mapcInspections.NumElements(); i++)
	{
		pcInspection = mapcInspections.GetPtr(i);
		SafeKill(pcInspection);
	}
	mapcInspections.Kill();
	mszRoot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every check the Analyse command runs.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::AddInspections(void)
{
	CUnusedStaticFunction*	pcUnusedStaticFunction;

	pcUnusedStaticFunction = NewMalloc<CUnusedStaticFunction>();
	pcUnusedStaticFunction->Init();
	AddInspection(pcUnusedStaticFunction);
}


//////////////////////////////////////////////////////////////////////////
//
// pcInspection, made with NewMalloc and initialised, is killed and freed
// with the analysis.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::AddInspection(CInspection* pcInspection)
{
	mapcInspections.Add(pcInspection);
	maiSuppressed.Add(0);
}


//////////////////////////////////////////////////////////////////////////
//
// A unit that didn't parse, listed in the summary.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::AddUnparsed(const char* szFileName)
{
	maszUnparsed.Add(szFileName);
}


//////////////////////////////////////////////////////////////////////////
//
// Runs every check, then takes out what a //noinspection comment
// suppresses.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::Run(void)
{
	size	i;

	for (i = 0; i < mapcInspections.NumElements(); i++)
	{
		mapcInspections.GetPtr(i)->Inspect(this);
	}
	masFindings.TimSort(CompareInspectionFindings);
	Suppress();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPIndex* CAnalysis::GetIndex(void)
{
	return mpcIndex;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szFileName is under the root.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsAnalysed(const char* szFileName)
{
	if (mszRoot.Empty())
	{
		return true;
	}
	return strncmp(szFileName, mszRoot.Text(), mszRoot.Length()) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A finding of pcInspection at a place (from 0), if its file is under
// the root.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::AddFinding(CInspection* pcInspection, const char* szFileName, int32 iLine, int32 iColumn, const char* szMessage)
{
	SInspectionFinding*	psFinding;

	if (!IsAnalysed(szFileName))
	{
		return;
	}
	psFinding = masFindings.Add();
	psFinding->szFile.Init(szFileName);
	psFinding->iLine = iLine;
	psFinding->iColumn = iColumn;
	psFinding->eTier = pcInspection->GetTier();
	psFinding->szName = pcInspection->GetName();
	psFinding->szMessage.Init(szMessage);
}


//////////////////////////////////////////////////////////////////////////
//
// Takes out the findings a //noinspection comment names their check in,
// reading each file once (the findings are in order of file).
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::Suppress(void)
{
	size				i;
	SInspectionFinding*	psFinding;
	CChars				szFile;
	CChars				szText;
	CArrayChars			aszLines;
	bool				bRead;
	size				uiInspection;

	szFile.Init();
	aszLines.Init();
	bRead = false;
	i = 0;
	while (i < masFindings.NumElements())
	{
		psFinding = masFindings.Get(i);
		if (!szFile.Equals(psFinding->szFile.Text()))
		{
			szFile.Kill();
			szFile.Init(psFinding->szFile.Text());
			aszLines.ReInit();
			szText.Init();
			bRead = ReadText(szFile.Text(), &szText);
			if (bRead)
			{
				szText.SplitLines(&aszLines);
			}
			szText.Kill();
		}
		if (bRead && IsSuppressed(&aszLines, psFinding->iLine, psFinding->szName))
		{
			uiInspection = FindInspection(psFinding->szName);
			if (uiInspection < maiSuppressed.NumElements())
			{
				maiSuppressed.SetValue(uiInspection, maiSuppressed.GetValue(uiInspection) + 1);
			}
			psFinding->szFile.Kill();
			psFinding->szMessage.Kill();
			masFindings.RemoveAt(i, true);
		}
		else
		{
			i++;
		}
	}
	aszLines.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a "//noinspection Name" comment names szName for the
// declaration or statement at iLine (from 0): at the end of the line, or
// in the comments directly above it (blank lines between are allowed;
// the first line above with code ends the search).
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsSuppressed(CArrayChars* paszLines, int32 iLine, const char* szName)
{
	int32		i;
	const char*	szLine;

	if ((iLine < 0) || ((size)iLine >= paszLines->NumElements()))
	{
		return false;
	}
	if (IsSuppressedBy(paszLines->GetText((size)iLine), szName))
	{
		return true;
	}
	for (i = iLine - 1; i >= 0; i--)
	{
		szLine = paszLines->GetText((size)i);
		while ((*szLine == ' ') || (*szLine == '\t') || (*szLine == '\r'))
		{
			szLine++;
		}
		if (*szLine == '\0')
		{
			continue;
		}
		if ((szLine[0] != '/') || (szLine[1] != '/'))
		{
			return false;
		}
		if (IsSuppressedBy(szLine, szName))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szLine has a "//noinspection A,B" comment naming szName.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsSuppressedBy(const char* szLine, const char* szName)
{
	const char*	szComment;
	const char*	sz;
	size		uiName;
	size		uiLength;

	uiName = strlen(szName);
	for (szComment = strstr(szLine, "//"); szComment != NULL; szComment = strstr(szComment + 2, "//"))
	{
		sz = szComment + 2;
		while ((*sz == ' ') || (*sz == '\t'))
		{
			sz++;
		}
		if (strncmp(sz, "noinspection", 12) != 0)
		{
			continue;
		}
		sz += 12;
		if ((*sz != ' ') && (*sz != '\t'))
		{
			continue;
		}
		for (;;)
		{
			while ((*sz == ' ') || (*sz == '\t') || (*sz == ','))
			{
				sz++;
			}
			for (uiLength = 0; (sz[uiLength] != '\0') && (sz[uiLength] != ',') && (sz[uiLength] != ' ') && (sz[uiLength] != '\t') && (sz[uiLength] != '\r'); uiLength++)
			{
			}
			if (uiLength == 0)
			{
				break;
			}
			if ((uiLength == uiName) && (strncmp(sz, szName, uiName) == 0))
			{
				return true;
			}
			sz += uiLength;
			while ((*sz == ' ') || (*sz == '\t'))
			{
				sz++;
			}
			if (*sz != ',')
			{
				break;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The text of a file a finding is in, to read its suppressions.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::ReadText(const char* szFileName, CChars* pszDest)
{
	CTextFile	cFile;
	bool		bRead;

	cFile.Init();
	bRead = cFile.Read(szFileName);
	if (bRead)
	{
		pszDest->Append(cFile.Text(), (size)cFile.Length());
	}
	cFile.Kill();
	return bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the check named szName, NumElements if none is.
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::FindInspection(const char* szName)
{
	size	i;

	for (i = 0; i < mapcInspections.NumElements(); i++)
	{
		if (StringCompare(mapcInspections.GetPtr(i)->GetName(), szName) == 0)
		{
			return i;
		}
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::NumFindings(void)
{
	return masFindings.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInspectionFinding* CAnalysis::GetFinding(size uiIndex)
{
	return masFindings.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::NumFindings(EInspectionTier eTier)
{
	size	i;
	size	uiCount;

	uiCount = 0;
	for (i = 0; i < masFindings.NumElements(); i++)
	{
		if (masFindings.Get(i)->eTier == eTier)
		{
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::NumSuppressed(void)
{
	size	i;
	size	uiCount;

	uiCount = 0;
	for (i = 0; i < maiSuppressed.NumElements(); i++)
	{
		uiCount += (size)maiSuppressed.GetValue(i);
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The files of the index under the root.
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::NumAnalysedFiles(void)
{
	size	i;
	size	uiCount;

	uiCount = 0;
	for (i = 0; i < mpcIndex->NumFiles(); i++)
	{
		if (IsAnalysed(mpcIndex->GetFileName(i)))
		{
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// Each check's findings by its name (pcDest initialised), for the next
// run's summary.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::GetCounts(CMapStringInt* pcDest)
{
	size	i;
	size	j;
	int32	iCount;

	for (i = 0; i < mapcInspections.NumElements(); i++)
	{
		iCount = 0;
		for (j = 0; j < masFindings.NumElements(); j++)
		{
			if (StringCompare(masFindings.Get(j)->szName, mapcInspections.GetPtr(i)->GetName()) == 0)
			{
				iCount++;
			}
		}
		pcDest->Put(mapcInspections.GetPtr(i)->GetName(), iCount);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szFileName relative to the root if bRelative and it is under it.
//
//////////////////////////////////////////////////////////////////////////
const char* CAnalysis::Shown(const char* szFileName, bool bRelative)
{
	if (bRelative && !mszRoot.Empty() && IsAnalysed(szFileName))
	{
		return szFileName + mszRoot.Length();
	}
	return szFileName;
}


//////////////////////////////////////////////////////////////////////////
//
// "<file>:<line>:<column>: warning: [Name] message", a Review finding's
// kind "note"; its file relative to the root if bRelative.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::PrintFinding(CChars* pszDest, SInspectionFinding* psFinding, bool bRelative)
{
	pszDest->Append(Shown(psFinding->szFile.Text(), bRelative));
	pszDest->Append(':');
	pszDest->Append(psFinding->iLine + 1);
	pszDest->Append(':');
	pszDest->Append(psFinding->iColumn + 1);
	pszDest->Append((psFinding->eTier == IT_Warning) ? ": warning: [" : ": note: [");
	pszDest->Append(psFinding->szName);
	pszDest->Append("] ");
	pszDest->Append(psFinding->szMessage.Text());
	pszDest->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// The Warnings, then the Review findings, then the summary: each check's
// count (against pcLastCounts, the last run's, if given), the
// suppressions, and the units that didn't parse.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::Print(CChars* pszDest, bool bRelative, CMapStringInt* pcLastCounts)
{
	size			i;
	size			uiTier;
	CMapStringInt	cCounts;
	CInspection*	pcInspection;
	int32			iCount;
	int32			iLast;

	for (uiTier = IT_Warning; uiTier <= IT_Review; uiTier++)
	{
		for (i = 0; i < masFindings.NumElements(); i++)
		{
			if (masFindings.Get(i)->eTier == (EInspectionTier)uiTier)
			{
				PrintFinding(pszDest, masFindings.Get(i), bRelative);
			}
		}
	}

	pszDest->Append("Analysed ");
	pszDest->Append((int32)NumAnalysedFiles());
	pszDest->Append(" files: ");
	pszDest->Append((int32)NumFindings(IT_Warning));
	pszDest->Append(" warnings, ");
	pszDest->Append((int32)NumFindings(IT_Review));
	pszDest->Append(" for review, ");
	pszDest->Append((int32)NumSuppressed());
	pszDest->Append(" suppressed.");
	pszDest->AppendNewLine();

	cCounts.Init();
	GetCounts(&cCounts);
	for (i = 0; i < mapcInspections.NumElements(); i++)
	{
		pcInspection = mapcInspections.GetPtr(i);
		iCount = cCounts.Get(pcInspection->GetName(), 0);
		pszDest->Append("  ");
		pszDest->Append(pcInspection->GetName());
		pszDest->Append((pcInspection->GetTier() == IT_Warning) ? " (warning): " : " (review): ");
		pszDest->Append(iCount);
		if (pcLastCounts)
		{
			iLast = pcLastCounts->Get(pcInspection->GetName(), -1);
			if (iLast >= 0)
			{
				pszDest->Append(", last run ");
				pszDest->Append(iLast);
			}
		}
		if (maiSuppressed.GetValue(i) > 0)
		{
			pszDest->Append(", ");
			pszDest->Append(maiSuppressed.GetValue(i));
			pszDest->Append(" suppressed");
		}
		pszDest->AppendNewLine();
	}
	cCounts.Kill();

	if (maszUnparsed.NumElements() > 0)
	{
		pszDest->Append("Not analysed, units that didn't parse: ");
		pszDest->Append((int32)maszUnparsed.NumElements());
		pszDest->AppendNewLine();
		for (i = 0; i < maszUnparsed.NumElements(); i++)
		{
			pszDest->Append("  ");
			pszDest->Append(Shown(maszUnparsed.GetText(i), bRelative));
			pszDest->AppendNewLine();
		}
	}
}

