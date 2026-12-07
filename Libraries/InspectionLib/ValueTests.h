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
#ifndef __VALUE_TESTS_H__
#define __VALUE_TESTS_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"


//What a value test is.
enum EValueTestKind
{
	VTK_CaseGroup,	//"case A: case B: case C:", one or more labels together.
	VTK_Chain,		//"e == A || e == B", or "e != A && e != B": two or more compares of one expression.
	VTK_Compare,	//"e == A" or "e != A" alone.
};


//The values a body tests one expression against: enumerators, macros and string and character literals.  Its tokens
//in the body, from its first to its last (a case group's ends with the statement it leads to when that says true or
//false), and its values in CValueTests' values, their text's indices in the bodies' texts, sorted.
struct SValueTest
{
	int32			iBody;
	int32			iFirst;
	int32			iLast;
	int32			iValues;
	int32			iNumValues;
	EValueTestKind	eKind;
	bool			bTrueFalse;	//A case group whose statement returns or assigns true or false; a chain always is.
	bool			bFact;		//A case group whose statement returns or assigns an expression with no call: a fact of the values.
};

typedef CArrayTemplate<SValueTest>	CArrayValueTests;


//What a body token's text is as a value.
enum EValueTextKind
{
	VXK_None,
	VXK_Enumerator,
	VXK_Macro,
	VXK_String,
	VXK_Character,
};


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//Each body's tests of one expression against values: case groups, chains of == or != and single compares (the
//index's CCPPIndexBodies' tokens).  RepeatedValueSet and EnumFactScatter read them.  An enumerator is known by its
//name (the last of a qualified one); its enum is the one whose definition comes before it in its file.
class CValueTests
{
protected:
	CCPPIndex*			mpcIndex;
	CCPPIndexBodies*	mpcBodies;
	CArrayValueTests	masTests;
	CArrayInt			maiValues;
	CArrayInt			maiTextKinds;	//Each text's EValueTextKind.
	CArrayInt			maiTextEnums;	//Each text's enum's symbol for an enumerator, else -1.

public:
	void				Init(CCPPIndex* pcIndex);
	void				Kill(void);
	size				NumTests(void);
	SValueTest*			GetTest(size uiIndex);
	int32				GetValue(SValueTest* psTest, int32 iValue);
	EValueTextKind		GetTextKind(int32 iText);
	int32				GetEnum(int32 iText);
	const char*			GetValueText(int32 iText);
	bool				SameValues(SValueTest* psFirst, SValueTest* psSecond);
	void				GetPlace(SValueTest* psTest, int32* piLine, int32* piColumn);

protected:
	void				ClassifyTexts(void);
	void				FindEnums(CArrayInt* paiNameEnums, CMapStringInt* pcNames);
	void				ScanBody(int32 iBody);
	int32				ScanCaseGroup(SCPPIndexBody* psBody, int32 iBody, int32 iCase);
	void				ScanCompares(SCPPIndexBody* psBody, int32 iBody);
	int32				ParseValue(SCPPIndexBody* psBody, int32 iToken, int32* piText);
	int32				FindExpressionStart(SCPPIndexBody* psBody, int32 iOperator);
	int32				FindTrueFalse(SCPPIndexBody* psBody, int32 iToken);
	bool				IsFact(SCPPIndexBody* psBody, int32 iToken);
	bool				IsJoinedBy(SCPPIndexBody* psBody, int32 iStart, int32 iEnd, const char* szOther);
	bool				IsText(SCPPIndexBody* psBody, int32 iToken, const char* szText);
	const char*			GetTokenText(SCPPIndexBody* psBody, int32 iToken);
	SValueTest*			AddTest(int32 iBody, int32 iFirst, int32 iLast, CArrayInt* paiValues, EValueTestKind eKind, bool bTrueFalse);
};


#endif // __VALUE_TESTS_H__
