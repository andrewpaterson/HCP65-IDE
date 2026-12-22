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
#include "BaseLib/Chars.h"
#include "BaseLib/PointerFunctions.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "TemplateOneInstantiation.h"




//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTemplateOneInstantiation::GetName(void)
{
	return "TemplateOneInstantiation";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTemplateOneInstantiation::GetFinds(void)
{
	return "A program's class template only ever used with one set of arguments.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTemplateOneInstantiation::GetDo(void)
{
	return "Make it a class of those arguments.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CTemplateOneInstantiation::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each class template of a program's files whose references outside it
// all give the same arguments, reported at its definition.
//
//////////////////////////////////////////////////////////////////////////
void CTemplateOneInstantiation::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcTemplate;
	SCPPIndexLocation*	psPlace;
	SCPPIndexLocation*	psLocation;
	const char*			szFileName;
	size				i;
	size				j;
	CChars				szArguments;
	CChars				szFirst;
	bool				bOne;
	size				uiUses;
	CChars				szMessage;

	pcIndex = pcAnalysis->GetIndex();
	mcLines.Init();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcTemplate = pcIndex->GetSymbol(i);
		if (pcTemplate->meKind != CPPSK_ClassTemplate)
		{
			continue;
		}
		psPlace = pcTemplate->GetDefinition();
		if ((psPlace == NULL) || (psPlace->uiFlags & CPPIF_MACRO))
		{
			continue;
		}
		szFileName = pcIndex->GetFileName(psPlace->uiFile);
		if (!pcAnalysis->IsAnalysed(szFileName) || !pcAnalysis->IsProgramFile(szFileName))
		{
			continue;
		}

		szFirst.Init();
		bOne = true;
		uiUses = 0;
		for (j = 0; (j < pcTemplate->NumLocations()) && bOne; j++)
		{
			psLocation = pcTemplate->GetLocation(j);
			if ((psLocation->uiRole != CPPIR_Reference) || (psLocation->uiUsage == CPPUT_Documentation) || IsInTemplate(pcIndex, pcTemplate, psLocation->iContainer))
			{
				continue;
			}
			szArguments.Init();
			if (IsInOtherTemplate(pcIndex, psLocation->iContainer) || !FindArguments(pcIndex, psLocation, &szArguments))
			{
				bOne = false;
			}
			else if (uiUses == 0)
			{
				szFirst.Append(szArguments);
			}
			else if (!szFirst.Equals(szArguments))
			{
				bOne = false;
			}
			szArguments.Kill();
			uiUses++;
		}
		if (bOne && (uiUses > 0))
		{
			szMessage.Init();
			szMessage.Append(pcTemplate->mszKey);
			szMessage.Append(" is a template, but it is only ever ");
			szMessage.Append(pcTemplate->mszKey);
			szMessage.Append(szFirst);
			szMessage.Append(".  Make it a class of those arguments.");
			pcAnalysis->AddFinding(this, szFileName, psPlace->iLine, psPlace->iColumn, szMessage.Text());
			szMessage.Kill();
		}
		szFirst.Kill();
	}
	mcLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The arguments written after the name psLocation is, "<int, CChars>"
// with no spaces, from its file's text; false if none follow it.
//
//////////////////////////////////////////////////////////////////////////
bool CTemplateOneInstantiation::FindArguments(CCPPIndex* pcIndex, SCPPIndexLocation* psLocation, CChars* pszDest)
{
	CArrayChars*	paszLines;
	size			uiLine;
	const char*		sz;
	int				iDepth;

	paszLines = mcLines.Get(pcIndex->GetFileName(psLocation->uiFile));
	if ((paszLines == NULL) || (psLocation->iLine < 0) || ((size)psLocation->iLine >= paszLines->NumElements()) || (psLocation->uiFlags & CPPIF_MACRO))
	{
		return false;
	}
	uiLine = (size)psLocation->iLine;
	sz = paszLines->GetText(uiLine);
	if ((size)(psLocation->iColumn + psLocation->iLength) > strlen(sz))
	{
		return false;
	}
	sz += psLocation->iColumn + psLocation->iLength;
	iDepth = 0;
	for (;;)
	{
		if (*sz == '\0')
		{
			uiLine++;
			if ((iDepth == 0) || (uiLine >= paszLines->NumElements()))
			{
				return false;
			}
			sz = paszLines->GetText(uiLine);
			continue;
		}
		if ((*sz == ' ') || (*sz == '\t'))
		{
			sz++;
			continue;
		}
		if ((iDepth == 0) && (*sz != '<'))
		{
			return false;
		}
		if (*sz == '<')
		{
			iDepth++;
		}
		else if (*sz == '>')
		{
			iDepth--;
		}
		pszDest->Append(*sz);
		sz++;
		if (iDepth == 0)
		{
			return true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iContainer is pcTemplate or one of its members: its own code
// names it with its parameters.
//
//////////////////////////////////////////////////////////////////////////
bool CTemplateOneInstantiation::IsInTemplate(CCPPIndex* pcIndex, CCPPIndexSymbol* pcTemplate, int32 iContainer)
{
	const char*	szContainer;
	size		uiLength;

	if (iContainer < 0)
	{
		return false;
	}
	szContainer = pcIndex->GetSymbol((size)iContainer)->mszKey.Text();
	uiLength = pcTemplate->mszKey.Length();
	if (strncmp(szContainer, pcTemplate->mszKey.Text(), uiLength) != 0)
	{
		return false;
	}
	return (szContainer[uiLength] == '\0') || (szContainer[uiLength] == ':') || (szContainer[uiLength] == '<');
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iContainer is a template (or a member of a class template): the
// arguments it writes may be its parameters, which aren't one set.
//
//////////////////////////////////////////////////////////////////////////
bool CTemplateOneInstantiation::IsInOtherTemplate(CCPPIndex* pcIndex, int32 iContainer)
{
	CCPPIndexSymbol*	pcContainer;

	if (iContainer < 0)
	{
		return false;
	}
	pcContainer = pcIndex->GetSymbol((size)iContainer);
	return (pcContainer->meKind == CPPSK_FunctionTemplate) || (pcContainer->meKind == CPPSK_ClassTemplate) || (strchr(pcContainer->mszKey.Text(), '<') != NULL);
}
