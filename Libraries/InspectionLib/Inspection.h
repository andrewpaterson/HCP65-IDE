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
#ifndef __INSPECTION_H__
#define __INSPECTION_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"


//How sure a check is of its findings.  A Warning's check has had its precision measured on this code; a new check
//comes in as Review and is promoted when a sample of its findings has been read (Docs/ide/design/analysis.md).  A
//.inspections file may give its findings the other in a folder (CInspectionProfile::GetTier).
enum EInspectionTier
{
	IT_Warning,
	IT_Review,
};


//A place a check found, and what to do about it.
//The refactoring that does what a finding's message says to: the IDE applies it from the
//finding, to the finding's symbol.
enum EInspectionFix
{
	IF_None,
	IF_SafeDelete,			//Each of szSymbol's symbols deleted.
	IF_RemoveParameter,		//The function szSymbol's parameter iParameter taken out (Change Signature).
	IF_ReturnVoid,			//The function szSymbol made to return void (Change Signature).
	IF_UnifyNames,			//The function szSymbol's declarations given its definition's parameter names.
	IF_OptimiseIncludes,	//The finding's file's #includes optimised.
	IF_Rename,				//szSymbol renamed szNewName (Rename).
	IF_RemoveVariable,		//The field or local szSymbol, which nothing reads, taken out with its writes (Remove field, Remove variable).
	IF_MergeDuplicates,		//szSymbol's functions, whose bodies are the same or have the same run of statements (szStatements), made one: the finding's own function first.
};


struct SInspectionFinding
{
	CChars			szFile;
	int32			iLine;		//0 based.
	int32			iColumn;	//0 based.
	EInspectionTier	eTier;
	const char*		szName;		//The check's name, the one a //noinspection comment gives.
	CChars			szMessage;	//What is wrong and what to do: "Count() is never called...  Delete it (Safe Delete)."
	EInspectionFix	eFix;		//What does it, IF_None where it takes a person,
	CChars			szSymbol;	//to the symbol with this key in the index (several: a line each),
	int32			iParameter;	//and this parameter of it, from 0,
	CChars			szNewName;	//or this name given it.
	CChars			szStatements;	//Of each of szSymbol's functions, a line each: the run's first statement in its body, how many and a hash
									//of its tokens, "4 6 1f..." (CDuplicatedCode::FindFixRuns).  Empty for whole bodies.
	int32			iPairFile;	//A pair's other place (the index's file, -1 for none; CAnalysis::SetFindingPair), the only other copy named:
	int32			iPairLine;	//a //noinspection comment keeping that place's finding out keeps this one out too.
	int32			iPairColumn;
	bool			bSuppressed;	//Kept out by a comment its check read itself, where the index has none: above an #include (CIncludeHygiene::IsKept).
};


typedef CArrayTemplate<SInspectionFinding>	CArrayInspectionFindings;
void KillInspectionFindings(CArrayInspectionFindings* pasFindings);


class CAnalysis;
struct SCPPIndexFinding;
//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A check: its name, its tier, and what it finds in an analysis's index.
class CInspection
{
public:
	virtual void			Init(void);
	virtual void			Kill(void);

	virtual const char*		GetName(void) = 0;
	virtual EInspectionTier	GetTier(void) = 0;

	//What it reports and what to do about it, Markdown as a page's: the text of its report in the Inspection Results tab
	//and of its row in the table of Docs/ide/analysis.md, which hcp65index -checks prints (CAnalysis::PrintChecks).
	virtual const char*		GetFinds(void) = 0;
	virtual const char*		GetDo(void) = 0;

	virtual void			Inspect(CAnalysis* pcAnalysis) = 0;
	virtual void			AddUnitFinding(CAnalysis* pcAnalysis, SCPPIndexFinding* psFinding, const char* szFileName);
};


typedef CArrayTemplatePtr<CInspection>	CArrayInspections;


#endif // __INSPECTION_H__

