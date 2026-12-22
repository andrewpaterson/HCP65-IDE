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
#include <string.h>
#include "CppCompilerLib/CPPIndex.h"
#include "IDEContent.h"
#include "IDESuppression.h"


#define IDE_SUPPRESSION_COMMENT	"//noinspection "


void CIDESuppression::Init(CIDEContent* pcContent)
{
	mpcContent = pcContent;
	mcUnits.Init(pcContent);
}
void CIDESuppression::Kill(void) { mcUnits.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// The comment that keeps szCheck's finding at a place out of the next run,
// as one undo step in the file's editor, which is opened if it isn't.  False
// if there is none that would, pszWhyNot saying why.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESuppression::Suppress(const char* szFileName, int32 iLine, int32 iColumn, const char* szCheck, CChars* pszWhyNot)
{
	CIDERefactorUnit*	pcUnit;
	CIDEFileEdits		cEdits;
	int32				iCovering;
	bool				bResult;

	pcUnit = mcUnits.Get(szFileName);
	if (pcUnit == NULL)
	{
		pszWhyNot->Append("the file can't be read as C++");
		return false;
	}
	iCovering = FindCoveringLine(pcUnit, iLine, iColumn);
	if (iCovering == -1)
	{
		pszWhyNot->Append("it is in no declaration or statement a comment can go above");
		return false;
	}
	cEdits.Init(mpcContent);
	AddComment(&cEdits, szFileName, iCovering, szCheck);
	bResult = cEdits.Apply();
	cEdits.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest line at iLine or above it whose first token starts a
// declaration or statement that holds the place, -1 if none does.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDESuppression::FindCoveringLine(CIDERefactorUnit* pcUnit, int32 iLine, int32 iColumn)
{
	CArrayInt			aiFirstTokens;	//Each line's first token that is written in the file, -1 for none.
	CCPPTokeniser*		pcTokeniser;
	CCPPSyntax*			pcNode;
	SPreprocessedToken*	psSource;
	SPreprocessedToken*	psLast;
	size				i;
	int32				iAt;

	pcTokeniser = pcUnit->GetTokeniser();
	aiFirstTokens.Init();
	for (iAt = 0; iAt <= iLine; iAt++)
	{
		aiFirstTokens.Add(-1);
	}
	for (i = 0; i < pcTokeniser->NumTokens(); i++)
	{
		psSource = pcTokeniser->GetSource(pcTokeniser->Get(i));
		if ((psSource->pcFile == pcUnit->GetFile()) && (psSource->iExpansion == -1) && (psSource->iLine <= iLine) && (aiFirstTokens.GetValue((size)psSource->iLine) == -1))
		{
			aiFirstTokens.SetValue((size)psSource->iLine, (int)i);
		}
	}

	for (iAt = iLine; iAt >= 0; iAt--)
	{
		if (aiFirstTokens.GetValue((size)iAt) == -1)
		{
			continue;
		}
		pcNode = CCPPIndex::FindAppliedTo(pcTokeniser, pcUnit->GetTree(), pcUnit->GetFile(), aiFirstTokens.GetValue((size)iAt), &psLast);
		if (pcNode && IsCovered(pcNode) && ((psLast->iLine > iLine) || ((psLast->iLine == iLine) && (psLast->iColumn >= iColumn))))
		{
			break;
		}
	}
	aiFirstTokens.Kill();
	return iAt;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a comment goes above a node of this kind: a declaration or a
// statement, not a part of one that a line starts with (a parameter, an
// operand), nor a block, whose brace belongs to the line above it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESuppression::IsCovered(CCPPSyntax* pcNode)
{
	switch (pcNode->GetKind())
	{
	case CPPS_SimpleDeclaration:
	case CPPS_FunctionDefinition:
	case CPPS_TemplateDeclaration:
	case CPPS_UsingDirective:
	case CPPS_UsingDeclaration:
	case CPPS_AliasDeclaration:
	case CPPS_StaticAssert:
	case CPPS_Enumerator:
	case CPPS_DeclarationStatement:
	case CPPS_ExpressionStatement:
	case CPPS_IfStatement:
	case CPPS_SwitchStatement:
	case CPPS_CaseStatement:
	case CPPS_LabelStatement:
	case CPPS_AttributedStatement:
	case CPPS_WhileStatement:
	case CPPS_DoStatement:
	case CPPS_ForStatement:
	case CPPS_RangeForStatement:
	case CPPS_BreakStatement:
	case CPPS_ContinueStatement:
	case CPPS_ReturnStatement:
	case CPPS_GotoStatement:
	case CPPS_TryStatement:
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The check added to the noinspection comment on the line above iLine, or
// a comment naming it on a line of its own there, indented as iLine is.
//
//////////////////////////////////////////////////////////////////////////
void CIDESuppression::AddComment(CIDEFileEdits* pcEdits, const char* szFileName, int32 iLine, const char* szCheck)
{
	Ptr<CTextArea>	pEditor;
	CChars			szNew;
	CChars			szNames;
	const char*		szText;
	size			uiStart;
	size			uiIndent;
	size			uiAbove;
	int32			iNamesEnd;

	pEditor = pcEdits->GetEditor(szFileName);
	szText = pEditor->GetText();
	uiStart = pEditor->GetLineStart((size)iLine);
	szNew.Init();
	if (iLine > 0)
	{
		uiAbove = pEditor->GetLineStart((size)iLine - 1);
		uiAbove += strspn(szText + uiAbove, " \t");
		szNames.Init();
		if ((uiAbove < uiStart) && CCPPIndex::ReadSuppressedNames(szText + uiAbove, (int32)(pEditor->GetLineEnd((size)iLine - 1) - uiAbove), &szNames, &iNamesEnd))
		{
			szNew.Append(", ")->Append(szCheck);
			pcEdits->GetEdits(szFileName)->Insert(uiAbove + (size)iNamesEnd, szNew.Text());
		}
		szNames.Kill();
	}
	if (szNew.Empty())
	{
		uiIndent = strspn(szText + uiStart, " \t");
		szNew.Append(szText + uiStart, (int)uiIndent);
		szNew.Append(IDE_SUPPRESSION_COMMENT)->Append(szCheck)->Append("\n");
		pcEdits->GetEdits(szFileName)->Insert(uiStart, szNew.Text());
	}
	szNew.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the line is a preprocessor directive's, which no comment covers
// (IncludeHygiene's #include): seen without reading the file as C++.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESuppression::IsDirective(const char* szText, int32 iLine)
{
	int32	i;

	for (i = 0; szText && (i < iLine); i++)
	{
		szText = strchr(szText, '\n');
		szText = szText ? szText + 1 : NULL;
	}
	return szText && (szText[strspn(szText, " \t")] == '#');
}
