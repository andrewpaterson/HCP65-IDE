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
#include "BaseLib/Chars.h"
#include "BaseLib/StringHelper.h"
#include "Analysis.h"
#include "HandLoop.h"


//The shapes, each written as the loop's tokens are with their grouping parentheses left out: a ( after a name or a
//keyword (a call's, if's, while's) is kept, any other dropped with its ).  Not memcpy's and memset's: a copy forwards
//may overlap on purpose (CInflater::InflateCodes), and the arrays zeroed by hand were of a few elements.
static SHandLoopShape gasHandLoopShapes[] =
{
	{"while ( * $0 == '\\s' || * $0 == '\\t' ) { $0 ++ ; }", "skips spaces and tabs", "SkipBlanks", "BaseLib/StringHelper.h", NULL},
	{"while ( * $0 == '\\t' || * $0 == '\\s' ) { $0 ++ ; }", "skips spaces and tabs", "SkipBlanks", "BaseLib/StringHelper.h", NULL},
	{"for ( ; * $0 == '\\s' || * $0 == '\\t' ; $0 ++ ) { }", "skips spaces and tabs", "SkipBlanks", "BaseLib/StringHelper.h", NULL},
	{"while ( $1 < ... && $0 [ $1 ] == '\\s' || $0 [ $1 ] == '\\t' ) { $1 ++ ; }", "skips spaces and tabs", "SkipBlanks", "BaseLib/StringHelper.h", NULL},
	{"while ( $1 < ... && $0 [ $1 ] == '\\t' || $0 [ $1 ] == '\\s' ) { $1 ++ ; }", "skips spaces and tabs", "SkipBlanks", "BaseLib/StringHelper.h", NULL},
	{"for ( ; $1 < ... && $0 [ $1 ] == '\\s' || $0 [ $1 ] == '\\t' ; $1 ++ ) { }", "skips spaces and tabs", "SkipBlanks", "BaseLib/StringHelper.h", NULL},
	{"while ( $1 > ... && $0 [ $1 - 1 ] == '\\s' || $0 [ $1 - 1 ] == '\\t' ) { $1 -- ; }", "steps back over spaces and tabs", "SkipBlanksBack", "BaseLib/StringHelper.h", NULL},
	{"while ( $1 > ... && $0 [ $1 - 1 ] == '\\t' || $0 [ $1 - 1 ] == '\\s' ) { $1 -- ; }", "steps back over spaces and tabs", "SkipBlanksBack", "BaseLib/StringHelper.h", NULL},
	{"while ( * $0 >= '0' && * $0 <= '9' ) { $1 = $1 * 10 + * $0 - '0' ; $0 ++ ; }", "reads decimal digits", "ReadDecimal", "BaseLib/StringHelper.h", NULL},
	{"while ( $1 < ... && $0 [ $1 ] >= '0' && $0 [ $1 ] <= '9' ) { $2 = $2 * 10 + $0 [ $1 ] - '0' ; $1 ++ ; }", "reads decimal digits", "ReadDecimal", "BaseLib/StringHelper.h", NULL},
	{"for ( $1 = ... ; $1 < ... && $0 [ $1 ] >= '0' && $0 [ $1 ] <= '9' ; $1 ++ ) { $2 = $2 * 10 + $0 [ $1 ] - '0' ; }", "reads decimal digits", "ReadDecimal", "BaseLib/StringHelper.h", NULL},
	{"while ( * $0 ) { $0 ++ ; }", "finds the end of a string", "StrLen", "BaseLib/StringHelper.h", "strlen"},
	{"while ( * $0 != '\\0' ) { $0 ++ ; }", "finds the end of a string", "StrLen", "BaseLib/StringHelper.h", "strlen"},
	{"for ( $1 = 0 ; $0 [ $1 ] != '\\0' ; $1 ++ ) { }", "finds the end of a string", "StrLen", "BaseLib/StringHelper.h", "strlen"},
	{"for ( $1 = 0 ; $0 [ $1 ] ; $1 ++ ) { }", "finds the end of a string", "StrLen", "BaseLib/StringHelper.h", "strlen"},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CHandLoop::GetName(void)
{
	return "HandLoop";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CHandLoop::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Every loop of every body but tests' against every shape: one finding
// a loop, at it.
//
//////////////////////////////////////////////////////////////////////////
void CHandLoop::Inspect(CAnalysis* pcAnalysis)
{
	size	i;
	size	j;

	mpcAnalysis = pcAnalysis;
	mpcBodies = pcAnalysis->GetIndex()->GetBodies();
	muiShapes = sizeof(gasHandLoopShapes) / sizeof(SHandLoopShape);
	mpasShapes = (CArrayHandLoopTokens*)malloc(sizeof(CArrayHandLoopTokens) * muiShapes);
	for (i = 0; i < muiShapes; i++)
	{
		ReadShape(gasHandLoopShapes[i].szShape, &mpasShapes[i]);
	}
	maiTokens.Init();

	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		if (!CAnalysis::IsTestFile(pcAnalysis->GetIndex()->GetFileName(mpcBodies->GetBody(i)->uiFile)))
		{
			InspectBody(i);
		}
	}

	maiTokens.Kill();
	for (i = 0; i < muiShapes; i++)
	{
		for (j = 0; j < mpasShapes[i].NumElements(); j++)
		{
			mpasShapes[i].Get(j)->szText.Kill();
		}
		mpasShapes[i].Kill();
	}
	free(mpasShapes);
}


//////////////////////////////////////////////////////////////////////////
//
// A shape's tokens: $0 to $3 a name, ... a run, 'ch' a character literal,
// '\s' a space's literal (a shape's tokens are separated by spaces).
//
//////////////////////////////////////////////////////////////////////////
void CHandLoop::ReadShape(const char* szShape, CArrayHandLoopTokens* pasDest)
{
	SHandLoopToken*	psToken;
	const char*		szStart;
	const char*		szEnd;

	pasDest->Init();
	szStart = szShape;
	while (*szStart != '\0')
	{
		szEnd = FindChar(szStart, ' ');
		if (szEnd == NULL)
		{
			szEnd = szStart + strlen(szStart);
		}
		psToken = pasDest->Add();
		psToken->iName = -1;
		psToken->szText.Init(szStart, 0, (size)(szEnd - szStart));
		if ((szStart[0] == '$') && (szEnd - szStart == 2))
		{
			psToken->eKind = HLT_Name;
			psToken->iName = szStart[1] - '0';
		}
		else if (psToken->szText.Equals("..."))
		{
			psToken->eKind = HLT_Any;
		}
		else if (psToken->szText.Equals("'ch'"))
		{
			psToken->eKind = HLT_Character;
		}
		else
		{
			psToken->eKind = HLT_Text;
			if (psToken->szText.Equals("'\\s'"))
			{
				psToken->szText.Kill();
				psToken->szText.Init("' '");
			}
		}
		szStart = (*szEnd == ' ') ? szEnd + 1 : szEnd;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A body's for and while statements against the shapes, the first shape
// matching reported, unless the body is the helper's own.
//
//////////////////////////////////////////////////////////////////////////
void CHandLoop::InspectBody(size uiBody)
{
	SCPPIndexBody*		psBody;
	SCPPIndexStatement*	psStatement;
	SHandLoopShape*		psShape;
	CChars				szMessage;
	const char*			szFirst;
	size				i;
	size				j;
	int32				k;

	psBody = mpcBodies->GetBody(uiBody);
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		if (psStatement->iLast - psStatement->iFirst + 1 > HAND_LOOP_MOST_TOKENS)
		{
			continue;
		}
		szFirst = mpcBodies->GetText(psBody->maiTokens.GetValue((size)psStatement->iFirst));
		if ((StringCompare(szFirst, "for") != 0) && (StringCompare(szFirst, "while") != 0))
		{
			continue;
		}
		GatherTokens(psBody, psStatement);
		for (j = 0; j < muiShapes; j++)
		{
			for (k = 0; k < HAND_LOOP_BINDINGS; k++)
			{
				maiBound[k] = -1;
			}
			if (Matches(&mpasShapes[j], 0, 0))
			{
				if (!IsHelper(psBody, j))
				{
					psShape = &gasHandLoopShapes[j];
					szMessage.Init();
					szMessage.Append(psBody->szName.Text());
					szMessage.Append("'s loop ");
					szMessage.Append(psShape->szDoes);
					szMessage.Append(" by hand, as ");
					szMessage.Append(psShape->szHelper);
					szMessage.Append(" (");
					szMessage.Append(psShape->szHeader);
					szMessage.Append(") does.  Call it.");
					mpcAnalysis->AddFinding(this, mpcAnalysis->GetIndex()->GetFileName(psBody->uiFile), psStatement->iLine, psStatement->iColumn, szMessage.Text());
					szMessage.Kill();
				}
				break;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The statement's tokens but its grouping parentheses: a ( after a name
// or a keyword is kept, with its ), any other dropped with its ).
//
//////////////////////////////////////////////////////////////////////////
void CHandLoop::GatherTokens(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement)
{
	CArrayInt	aiKept;
	int32		i;
	int32		iToken;
	int32		iPrevious;
	const char*	szText;
	const char*	szPrevious;
	char		c;
	bool		bKept;

	maiTokens.ReInit();
	aiKept.Init();
	iPrevious = -1;
	for (i = psStatement->iFirst; i <= psStatement->iLast; i++)
	{
		iToken = psBody->maiTokens.GetValue((size)i);
		szText = mpcBodies->GetText(iToken);
		if (StringCompare(szText, "(") == 0)
		{
			bKept = false;
			if (iPrevious != -1)
			{
				szPrevious = mpcBodies->GetText(iPrevious);
				c = szPrevious[0];
				bKept = ((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || (c == '_');
				bKept = bKept && ((iPrevious & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_String) && ((iPrevious & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Character);
			}
			aiKept.Add(bKept ? 1 : 0);
			if (!bKept)
			{
				iPrevious = iToken;
				continue;
			}
		}
		else if ((StringCompare(szText, ")") == 0) && (aiKept.NumElements() > 0))
		{
			bKept = aiKept.GetValue(aiKept.NumElements() - 1) != 0;
			aiKept.RemoveTail();
			if (!bKept)
			{
				iPrevious = iToken;
				continue;
			}
		}
		maiTokens.Add(iToken);
		iPrevious = iToken;
	}
	aiKept.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the shape from its token uiShape matches the loop's tokens
// from uiToken to their end, binding its names as it goes (and undoing
// a binding it backs out of).
//
//////////////////////////////////////////////////////////////////////////
bool CHandLoop::Matches(CArrayHandLoopTokens* pasShape, size uiShape, size uiToken)
{
	SHandLoopToken*	psShape;
	int32			iToken;
	int32			iDepth;
	int32			iKind;
	size			uiEnd;
	const char*		szText;

	if (uiShape == pasShape->NumElements())
	{
		return uiToken == maiTokens.NumElements();
	}
	if (uiToken == maiTokens.NumElements())
	{
		return false;
	}

	psShape = pasShape->Get(uiShape);
	iToken = maiTokens.GetValue(uiToken);
	iKind = iToken & CPP_BODY_TOKEN_KIND_MASK;
	szText = mpcBodies->GetText(iToken);
	if (psShape->eKind == HLT_Text)
	{
		return psShape->szText.Equals(szText) && Matches(pasShape, uiShape + 1, uiToken + 1);
	}
	else if (psShape->eKind == HLT_Character)
	{
		return (iKind == CPPBT_Character) && Matches(pasShape, uiShape + 1, uiToken + 1);
	}
	else if (psShape->eKind == HLT_Name)
	{
		if ((iKind != CPPBT_Fixed) && (iKind != CPPBT_Local))
		{
			return false;
		}
		if (maiBound[psShape->iName] != -1)
		{
			return (maiBound[psShape->iName] == iToken) && Matches(pasShape, uiShape + 1, uiToken + 1);
		}
		if (!(((szText[0] >= 'a') && (szText[0] <= 'z')) || ((szText[0] >= 'A') && (szText[0] <= 'Z')) || (szText[0] == '_')))
		{
			return false;
		}
		maiBound[psShape->iName] = iToken;
		if (Matches(pasShape, uiShape + 1, uiToken + 1))
		{
			return true;
		}
		maiBound[psShape->iName] = -1;
		return false;
	}

	//HLT_Any: one token or more, their brackets balanced, not past a ; or a brace.
	iDepth = 0;
	for (uiEnd = uiToken; uiEnd < maiTokens.NumElements(); uiEnd++)
	{
		szText = mpcBodies->GetText(maiTokens.GetValue(uiEnd));
		if ((StringCompare(szText, ";") == 0) || (StringCompare(szText, "{") == 0) || (StringCompare(szText, "}") == 0))
		{
			return false;
		}
		if ((StringCompare(szText, "(") == 0) || (StringCompare(szText, "[") == 0))
		{
			iDepth++;
		}
		else if ((StringCompare(szText, ")") == 0) || (StringCompare(szText, "]") == 0))
		{
			iDepth--;
			if (iDepth < 0)
			{
				return false;
			}
		}
		if ((iDepth == 0) && Matches(pasShape, uiShape + 1, uiEnd + 1))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the body is the shape's helper itself (SkipBlanks's loop is
// SkipBlanks's shape), or the C library's of the same job.
//
//////////////////////////////////////////////////////////////////////////
bool CHandLoop::IsHelper(SCPPIndexBody* psBody, size uiShape)
{
	SHandLoopShape*	psShape;

	psShape = &gasHandLoopShapes[uiShape];
	if (psBody->szName.Equals(psShape->szHelper))
	{
		return true;
	}
	return (psShape->szAlso != NULL) && psBody->szName.Equals(psShape->szAlso);
}
