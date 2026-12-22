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
#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "RedundantDeclaration.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRedundantDeclaration::GetName(void)
{
	return "RedundantDeclaration";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRedundantDeclaration::GetFinds(void)
{
	return "A function declared in two files or more: each declaration a copy to keep in step.  Listed once, at the "
		"first.  Not one defined in two files: two programs' functions of one name.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRedundantDeclaration::GetDo(void)
{
	return "Declare it once, in a header the others include.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CRedundantDeclaration::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each function declared in two files or more, reported once at its first
// declaration.  Two in one file are a template and a function the index
// gives one key (Get(OIndex) and template<class M> Get(OIndex)), not
// redundant; nor is one defined in two files, which is two programs'
// functions of one name (IsDefinedTwice).
//
//////////////////////////////////////////////////////////////////////////
void CRedundantDeclaration::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	SCPPIndexLocation*	psFirst;
	SCPPIndexLocation*	psSecond;
	size				i;
	size				j;
	CArrayInt			aiFiles;
	CChars				szMessage;
	const char*			szFileName;
	bool				bHeader;
	CFileUtil			cFileUtil;
	CChars				szFile;

	pcIndex = pcAnalysis->GetIndex();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind))
		{
			continue;
		}
		if (IsDefinedTwice(pcSymbol))
		{
			continue;
		}
		psFirst = NULL;
		aiFiles.Init();
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole != CPPIR_Declaration) || (psLocation->uiFlags & CPPIF_MACRO))
			{
				continue;
			}
			if (aiFiles.Find((int32)psLocation->uiFile) == ARRAY_ELEMENT_NOT_FOUND)
			{
				aiFiles.Add((int32)psLocation->uiFile);
			}
			if ((psFirst == NULL) || (CAnalysis::ComparePlaces(pcIndex->GetFileName(psLocation->uiFile), psLocation->iLine, psLocation->iColumn, pcIndex->GetFileName(psFirst->uiFile), psFirst->iLine, psFirst->iColumn) < 0))
			{
				psFirst = psLocation;
			}
		}
		if ((aiFiles.NumElements() < 2) || !pcAnalysis->IsAnalysed(pcIndex->GetFileName(psFirst->uiFile)))
		{
			aiFiles.Kill();
			continue;
		}
		psSecond = NULL;
		bHeader = false;
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole != CPPIR_Declaration) || (psLocation->uiFlags & CPPIF_MACRO) || (psLocation->uiFile == psFirst->uiFile))
			{
				continue;
			}
			if ((psSecond == NULL) || (CAnalysis::ComparePlaces(pcIndex->GetFileName(psLocation->uiFile), psLocation->iLine, psLocation->iColumn, pcIndex->GetFileName(psSecond->uiFile), psSecond->iLine, psSecond->iColumn) < 0))
			{
				psSecond = psLocation;
			}
		}
		for (j = 0; j < aiFiles.NumElements(); j++)
		{
			if (IsHeader(pcIndex->GetFileName((size)aiFiles.GetValue(j))))
			{
				bHeader = true;
			}
		}
		szFileName = pcIndex->GetFileName(psFirst->uiFile);
		szMessage.Init();
		szMessage.Append(pcSymbol->mszKey);
		szMessage.Append(" is declared in ");
		szMessage.Append((int)aiFiles.NumElements());
		szMessage.Append(" files: here and ");
		szFile.Init();
		cFileUtil.GetFileName(&szFile, pcIndex->GetFileName(psSecond->uiFile));
		szMessage.Append(szFile);
		szFile.Kill();
		szMessage.Append(':');
		szMessage.Append(psSecond->iLine + 1);
		CAnalysis::AppendOtherPlaces(aiFiles.NumElements() - 2, &szMessage);
		if (bHeader)
		{
			szMessage.Append(".  Keep the header's, and include the header where the others are.");
		}
		else
		{
			szMessage.Append(".  Declare it once, in a header they include.");
		}
		pcAnalysis->AddFinding(this, szFileName, psFirst->iLine, psFirst->iColumn, szMessage.Text());
		szMessage.Kill();
		aiFiles.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRedundantDeclaration::IsHeader(const char* szFileName)
{
	size	uiLength;

	uiLength = strlen(szFileName);
	return ((uiLength > 2) && (StringCompare(szFileName + uiLength - 2, ".h") == 0)) || ((uiLength > 4) && (StringCompare(szFileName + uiLength - 4, ".hpp") == 0)) || ((uiLength > 4) && (StringCompare(szFileName + uiLength - 4, ".inl") == 0));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction is defined in two files or more: two programs'
// functions the index gives one key (TestBaseLib's and TestThreadLib's
// TestMutex, each its own suite's, each declared by its own main), not
// one function declared twice.
//
//////////////////////////////////////////////////////////////////////////
bool CRedundantDeclaration::IsDefinedTwice(CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psLocation;
	size				i;
	int32				iFile;

	iFile = -1;
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole != CPPIR_Definition) || (psLocation->uiFlags & CPPIF_MACRO))
		{
			continue;
		}
		if (iFile == -1)
		{
			iFile = (int32)psLocation->uiFile;
		}
		else if (iFile != (int32)psLocation->uiFile)
		{
			return true;
		}
	}
	return false;
}
