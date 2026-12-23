/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __IDE_LITERALS_H__
#define __IDE_LITERALS_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/Table.h"
#include "IDERefactorUnit.h"


class CIDEContent;


//A literal of some code that is another in a copy of it, the same but for its literals.  A number's - is part of it.
struct SIDELiteralDifference
{
	size	uiStart;	//Where it is in the text of the code's file,
	size	uiEnd;
	CChars	szHere;		//as it is written there,
	CChars	szThere;	//and in the copy.
	CChars	szType;
	CChars	szName;		//The name suggested for a parameter of it.

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplate<SIDELiteralDifference>			CArrayIDELiteralDifferences;
typedef CArrayTemplatePtr<CArrayIDELiteralDifferences>	CArrayIDELiteralCopies;


//A parameter in place of literals: every place of the code that has one value there and, in each copy, one value too.
struct SIDELiteralParameter
{
	CArrayInt	aiStarts;	//Where they are in the text of the code's file, in order,
	CArrayInt	aiEnds;
	CChars		szValue;	//what they all are there,
	CArrayChars	aszValues;	//and in each copy, by its number.
	CChars		szType;
	CChars		szName;
	bool		bNeeded;	//A copy that is being replaced has another value.

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplate<SIDELiteralParameter>	CArrayIDELiteralParameters;


//Copies that differ in their literals made one, with a parameter in place of each: for Merge Duplicates and for Extract
//Method from a DuplicatedCode finding.  Literals that are the same as each other in every copy are one parameter, and
//there are at most DUPLICATED_CODE_MAXIMUM_LITERALS.
//Design page: Docs/ide/design/refactoring.md
bool	IsIDELiteralDifferent(CIDERefactorUnit* pcHere, int32 iHere, int32 iTokens, CIDERefactorUnit* pcThere, int32 iThere);
bool	FindIDELiteralDifferences(CIDEContent* pcContent, CIDERefactorUnit* pcHere, int32 iHere, int32 iTokens, CIDERefactorUnit* pcThere, int32 iThere, CArrayIDELiteralDifferences* pasDest, CChars* pszWhyNot);
void	ChooseIDELiteralParameters(CArrayIDELiteralCopies* papasCopies, CArrayChars* paszUsed, CArrayIDELiteralParameters* pasDest, CArrayInt* paiLeft);
void	KillIDELiteralDifferences(CArrayIDELiteralDifferences* pasDifferences);
void	KillIDELiteralParameters(CArrayIDELiteralParameters* pasParameters);

void	FindIDELiteralsNeeded(CArrayIDELiteralParameters* pasParameters, CArrayInt* paiMerged);
void	ReplaceIDELiterals(CArrayIDELiteralParameters* pasParameters, const char* szText, CIDETextEdits* pcEdits);
size	AppendIDELiteralDeclarations(CArrayIDELiteralParameters* pasParameters, bool bFirst, CChars* pszDest);
size	AppendIDELiteralArguments(CArrayIDELiteralParameters* pasParameters, size uiCopy, bool bFirst, CChars* pszDest);
void	AppendIDELiteralsGiven(CArrayIDELiteralParameters* pasParameters, size uiCopy, CChars* pszDest);
void	AppendIDELiteralValues(SIDELiteralParameter* psParameter, CChars* pszDest);
const char*	GetIDELiteralNameProblem(CArrayIDELiteralParameters* pasParameters, CArrayChars* paszUsed);

Ptr<CTable>	AddIDELiteralsTable(Ptr<CDialog> pDialog);
void	ShowIDELiterals(Ptr<CTable> pTable, CArrayIDELiteralParameters* pasParameters);
void	ReadIDELiterals(Ptr<CTable> pTable, CArrayIDELiteralParameters* pasParameters);


#endif // __IDE_LITERALS_H__

