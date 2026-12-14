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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/FileUtil.h"
#include "CppCompilerLib/CPPIndex.h"
#include "IDEContent.h"
#include "IDERename.h"
#include "IDEFileRename.h"
#include "IDESafeDelete.h"
#include "IDEIntroduceVariable.h"
#include "IDEDefinitions.h"
#include "IDEContextActions.h"


#define IDE_DEFINITION_ONE_LINE	60	//A body of one statement this long or shorter stays on its declaration's line in a class.

#define IDE_PLACE_AFTER		0	//After the definition of the function declared before it.
#define IDE_PLACE_BEFORE	1	//Before the definition of one declared after it, or before a header's #endif.
#define IDE_PLACE_END		2	//At the end of the file.

#define IDE_FILES_ANY		0	//Where the functions declared with it are defined.
#define IDE_FILES_HEADER	1	//In the file it is declared in.
#define IDE_FILES_SOURCE	2	//Not in the file it is declared in: in that header's source file.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEFunction::Init(void)
{
	szKey.Init();
	szName.Init();
	bFunction = false;
	sDeclaration.Init();
	bDeclaration = false;
	sDefinition.Init();
	bDefinition = false;
	bUndeclared = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEFunction::Kill(void)
{
	sDefinition.Kill();
	sDeclaration.Kill();
	szName.Kill();
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcUnits.Init(pcContent);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CIDERefactorUnits, mcUnits);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::Free(void)
{
	mcUnits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Generate Definition has CLion's keys; the others have none.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Refactor.GenerateDefinition", "Generate Definition", "Control+Shift+D", Ptr<CImageCel>(), this, &CIDEDefinitions::GenerateDefinitionCommand)->SetEnabledCheck(this, &CIDEDefinitions::CanChange);
	pCommands->Add("Refactor.GenerateDeclaration", "Generate Declaration", "", Ptr<CImageCel>(), this, &CIDEDefinitions::GenerateDeclarationCommand)->SetEnabledCheck(this, &CIDEDefinitions::CanChange);
	pCommands->Add("Refactor.MoveDefinitionOut", "Move Definition out of Class", "", Ptr<CImageCel>(), this, &CIDEDefinitions::MoveDefinitionOutCommand)->SetEnabledCheck(this, &CIDEDefinitions::CanChange);
	pCommands->Add("Refactor.MoveDefinitionIn", "Move Definition into Class", "", Ptr<CImageCel>(), this, &CIDEDefinitions::MoveDefinitionInCommand)->SetEnabledCheck(this, &CIDEDefinitions::CanChange);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::AddEditorItems(Ptr<CMenuContainer> pRefactor)
{
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.GenerateDefinition"));
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.GenerateDeclaration"));
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.MoveDefinitionOut"));
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.MoveDefinitionIn"));
}


//////////////////////////////////////////////////////////////////////////
//
// Show Context Actions: what a function has says which of these it can
// have.  One only declared can be defined; one only defined can be
// declared, if it is no class's (a class's is defined in the class, and
// can be moved out), and so can a member defined that its class doesn't
// declare; one defined in its class, or in a header, can be moved out,
// and one declared and defined apart can be moved in.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::AddContextActions(SIDECaretContext* psContext)
{
	if (psContext->bFunction)
	{
		if (psContext->bDeclared && !psContext->bDefined)
		{
			psContext->Offer("Refactor.GenerateDefinition");
		}
		if (psContext->bDefined && !psContext->bDeclared && !psContext->bMember)
		{
			psContext->Offer("Refactor.GenerateDeclaration");
		}
		if (psContext->bDefined && !psContext->bDeclared && (psContext->bMember || psContext->bHeaderDefined))
		{
			psContext->Offer("Refactor.MoveDefinitionOut");
		}
		if (psContext->bDefined && psContext->bDeclared)
		{
			psContext->Offer("Refactor.MoveDefinitionIn");
		}
	}
	else if (psContext->bUndeclaredFunction)
	{
		psContext->Offer("Refactor.GenerateDeclaration");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::CanChange(void)
{
	//A member defined that its class doesn't declare is no symbol at all, and Generate Declaration is for it.
	return HasActiveTab();
}


void CIDEDefinitions::GenerateDefinitionCommand(void) { GenerateDefinition(); }
void CIDEDefinitions::GenerateDeclarationCommand(void) { GenerateDeclaration(); }
void CIDEDefinitions::MoveDefinitionOutCommand(void) { MoveDefinitionOut(); }
void CIDEDefinitions::MoveDefinitionInCommand(void) { MoveDefinitionIn(); }


//////////////////////////////////////////////////////////////////////////
//
// The function named at the caret, from its declaration, its definition
// or a use of it: its declaration and its definition as they are
// written.  False, with why, if there is no function there or one of
// them can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::FindFunction(SIDEFunction* psDest, CChars* pszWhyNot)
{
	CIDECodeModel*		pcModel;
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	CIDERefactorUnit*	pcUnit;
	SIDESignatureSite	sSite;
	const char*			szWhyNot;
	uint8				uiKind;
	size				i;

	pcModel = mpcContent->GetCodeModel();
	if (!HasActiveTab())
	{
		pszWhyNot->Set("there is no file open");
		return false;
	}
	if (!FindCaretSymbol(&psDest->szKey, &uiKind))
	{
		if (FindUndeclaredFunction(psDest))
		{
			return true;
		}
		pszWhyNot->Set("there is no function at the caret");
		return false;
	}
	GetIDEScopedName(psDest->szKey.Text(), &psDest->szName);
	psDest->bFunction = IsCPPFunctionKind(uiKind);
	if (!psDest->bFunction)
	{
		pszWhyNot->Set("it isn't a function");
		return false;
	}

	asLocations.Init();
	pcModel->GetSymbolLocations(psDest->szKey.Text(), &asLocations, &uiKind);
	szWhyNot = NULL;
	for (i = 0; !szWhyNot && (i < asLocations.NumElements()); i++)
	{
		psLocation = asLocations.Get(i);
		if (psLocation->uiRole == CPPIR_Reference)
		{
			continue;
		}
		if (pcModel->FindProjectOfFile(psLocation->szFileName.Text()) == WORKSPACE_NO_PROJECT)
		{
			szWhyNot = "it is declared in a file that isn't in the solution";
			break;
		}
		pcUnit = mcUnits.Get(psLocation->szFileName.Text());
		if (!pcUnit)
		{
			szWhyNot = "a file it is declared in couldn't be parsed";
			break;
		}
		sSite.Init();
		if (!mpcContent->GetSignatures()->ReadSite(pcUnit, psLocation, psDest->szKey.Text(), &sSite, &szWhyNot))
		{
			sSite.Kill();
		}
		else if (sSite.bBody && !psDest->bDefinition)
		{
			psDest->sDefinition.Kill();
			psDest->sDefinition = sSite;
			psDest->bDefinition = true;
		}
		else if (!sSite.bBody && !psDest->bDeclaration)
		{
			psDest->sDeclaration.Kill();
			psDest->sDeclaration = sSite;
			psDest->bDeclaration = true;
		}
		else
		{
			sSite.Kill();
		}
	}
	KillIDELocations(&asLocations);
	if (szWhyNot)
	{
		pszWhyNot->Set(szWhyNot);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The function whose definition's name the caret is in, where that is a
// member defined outside a class that doesn't declare it,
// "void CFoo::Reset(int)": it is nothing the compiler knows, so the index
// has no symbol for it, and it is read from the file as it is written.
// Its key is its name in its class, without parameters.  False if the
// caret isn't in such a name.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::FindUndeclaredFunction(SIDEFunction* psDest)
{
	Ptr<CIDEEditorTab>				pTab;
	CIDERefactorUnit*				pcUnit;
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CCPPSyntaxName*					pcName;
	SCPPSyntaxRange					sName;
	SCPPSyntaxRange					sLast;
	SIDELocation					sLocation;
	CChars							szScope;
	const char*						szWhyNot;
	size							uiCaret;
	int32							iLine;
	int32							iColumn;
	bool							bRead;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	pcUnit = mcUnits.Get(pTab->GetFileName());
	if (!pcUnit)
	{
		return false;
	}
	uiCaret = pTab->GetEditor()->GetCaretPosition();
	iLine = (int32)pTab->GetEditor()->FindLine(uiCaret);
	iColumn = (int32)(uiCaret - pTab->GetEditor()->GetLineStart((size)iLine));
	pcDefinition = (CCPPSyntaxFunctionDefinition*)pcUnit->FindAncestor(pcUnit->FindNodeAt(iLine, iColumn), CPPS_FunctionDefinition);
	pcName = (pcDefinition && pcDefinition->mpcDeclarator) ? pcDefinition->mpcDeclarator->GetName() : NULL;
	if (!pcName || pcName->IsSimple() || !pcName->GetLast() || !pcUnit->GetRange(pcName, &sName) ||
		!pcUnit->GetTokensRange(pcName->GetLast()->miFirstToken, pcName->GetLast()->miFirstToken, &sLast))
	{
		return false;
	}
	if (ComesBeforeIDEPlace(iLine, iColumn, sName.iLine, sName.iColumn) || ComesBeforeIDEPlace(sName.iEndLine, sName.iEndColumn, iLine, iColumn))
	{
		return false;
	}

	//Its class, as it is written before its name's last ::.
	szScope.Init();
	pcUnit->AppendTokens(pcName->miFirstToken, pcName->GetLast()->miFirstToken - 2, &szScope);
	szScope.Replace(" ", "");

	sLocation.Init(pTab->GetFileName());
	sLocation.iLine = sLast.iLine;
	sLocation.iColumn = sLast.iColumn;
	sLocation.iLength = sLast.iEndColumn - sLast.iColumn;
	sLocation.uiRole = CPPIR_Definition;
	szWhyNot = NULL;
	bRead = !szScope.Empty() && mpcContent->GetSignatures()->ReadSite(pcUnit, &sLocation, "", &psDest->sDefinition, &szWhyNot) && psDest->sDefinition.bBody;
	if (bRead)
	{
		psDest->szKey.Set(szScope);
		psDest->szKey.Append("::");
		psDest->szKey.Append(psDest->sDefinition.szOwnName);
		psDest->szName.Set(psDest->szKey);
		psDest->bFunction = true;
		psDest->bDefinition = true;
		psDest->bUndeclared = true;
	}
	sLocation.szFileName.Kill();
	szScope.Kill();
	return bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// The function at the caret for an operation; if there is none the
// status line says the operation can't be done and why.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::ReadFunction(SIDEFunction* psDest, const char* szOperation)
{
	CChars	szWhyNot;
	bool	bFound;

	szWhyNot.Init();
	bFound = FindFunction(psDest, &szWhyNot);
	if (!bFound)
	{
		Refuse(szOperation, psDest, szWhyNot.Text());
	}
	szWhyNot.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// "Can't generate a definition of CFoo::Init: it is defined already."
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::Refuse(const char* szOperation, SIDEFunction* psFunction, const char* szWhyNot)
{
	CChars	szMessage;

	szMessage.Init("Can't ");
	szMessage.Append(szOperation);
	if (psFunction->bFunction)
	{
		szMessage.Append(" of ");
		szMessage.Append(psFunction->szName);
	}
	szMessage.Append(": ");
	szMessage.Append(szWhyNot);
	szMessage.Append(".");
	mpcContent->ShowStatus(szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A declaration's or definition's parameters as it writes them, with
// their default values or without, each with one space after its comma:
// what is between its parentheses if it has none ("void", or nothing).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::AppendParameters(SIDESignatureSite* psSite, const char* szText, bool bDefaults, CChars* pszDest)
{
	SIDEWrittenParameter*	psWritten;
	SCPPSyntaxRange			sRange;
	CChars					szPart;
	size					i;

	if (psSite->asParameters.NumElements() == 0)
	{
		szPart.Init();
		AppendIDERangeText(szText, &psSite->sParameters, &szPart);
		szPart.StripWhitespace();
		pszDest->Append(szPart);
		szPart.Kill();
		return;
	}
	for (i = 0; i < psSite->asParameters.NumElements(); i++)
	{
		psWritten = psSite->asParameters.Get(i);
		sRange = psWritten->sAll;
		if (!bDefaults && psWritten->bDefault)
		{
			sRange.iEndLine = psWritten->sDefault.iLine;
			sRange.iEndColumn = psWritten->sDefault.iColumn;
		}
		szPart.Init();
		AppendIDERangeText(szText, &sRange, &szPart);
		szPart.StripWhitespace();
		pszDest->Append((i > 0) ? ", " : "");
		pszDest->Append(szPart);
		szPart.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The comment to go over a new definition, like the one over the
// definition at uiDefinition of szText: that one's lines, if they say
// nothing (a banner of slashes with nothing written in it, as most of a
// file's are); otherwise the Definition Banner template's.  *pszWhyNot is
// set if that has an error.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::AppendBanner(const char* szText, size uiDefinition, CChars* pszDest, const char** pszWhyNot)
{
	size	uiStart;
	size	uiEnd;
	size	i;
	bool	bSaysNothing;

	bSaysNothing = false;
	uiStart = 0;
	uiEnd = 0;
	if (szText)
	{
		uiEnd = FindSourceLineStart(szText, uiDefinition);
		uiStart = FindSourceCommentStart(szText, uiDefinition);
		bSaysNothing = (uiEnd > uiStart);
		for (i = uiStart; bSaysNothing && (i < uiEnd); i++)
		{
			bSaysNothing = !IsAsciiNameCharacter(szText[i]);
		}
	}
	if (bSaysNothing)
	{
		pszDest->AppendSubString(szText, uiStart, uiEnd);
	}
	else
	{
		AppendNewBanner(pszDest, pszWhyNot);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The comment over a new definition with nothing to copy it from: the
// Definition Banner template's.  False, with why, if it has an error.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::AppendNewBanner(CChars* pszDest, const char** pszWhyNot)
{
	if (!mpcContent->GetFileTemplates()->ApplyCode(IDE_TEMPLATE_DEFINITION_BANNER, pszDest, NULL))
	{
		*pszWhyNot = mpcContent->GetFileTemplates()->GetError();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A body as it is written outside a class: its braces at the start of
// their lines and what is in it one tab in.  One written on one line,
// "{ return mi; }", is opened out; one of several lines has the
// indentation of its closing brace's line taken from each line.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::AppendBodyOutside(const char* szBody, CChars* pszDest)
{
	CChars		szInner;
	CArrayChars	aszLines;
	CChars		szAll;
	CChars*		pszLine;
	size		uiLength;
	size		uiIndent;
	size		i;
	size		j;

	uiLength = strlen(szBody);
	if (strchr(szBody, '\n') == NULL)
	{
		szInner.Init();
		if (uiLength >= 2)
		{
			szInner.AppendSubString(szBody, 1, uiLength - 1);
		}
		szInner.StripWhitespace();
		pszDest->Append("{\n");
		if (!szInner.Empty())
		{
			pszDest->Append('\t')->Append(szInner)->Append('\n');
		}
		pszDest->Append("}");
		szInner.Kill();
		return;
	}

	szAll.Init(szBody);
	szAll.Replace("\r", "");
	aszLines.Init();
	szAll.Split(&aszLines, '\n');
	pszLine = aszLines.Get(aszLines.NumElements() - 1);
	for (uiIndent = 0; (uiIndent < pszLine->Length()) && ((pszLine->Text()[uiIndent] == ' ') || (pszLine->Text()[uiIndent] == '\t')); uiIndent++)
	{
	}
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		pszLine = aszLines.Get(i);
		for (j = 0; (j < uiIndent) && (j < pszLine->Length()) && ((pszLine->Text()[j] == ' ') || (pszLine->Text()[j] == '\t')); j++)
		{
		}
		pszDest->Append((i > 0) ? "\n" : "");
		pszDest->Append(&pszLine->Text()[(i == 0) ? 0 : j]);
	}
	aszLines.Kill();
	szAll.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A body (as it is written outside a class, AppendBodyOutside) as it
// goes after a declaration in a class whose line is indented szIndent:
// one short statement on the declaration's line, " { return mi; }", as
// the house style has a class's short functions, nothing as " {}", and
// anything else under it, each line indented with the declaration.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::AppendBodyInClass(const char* szBody, const char* szIndent, CChars* pszDest)
{
	CArrayChars	aszLines;
	CChars		szAll;
	CChars		szStatement;
	size		i;

	szAll.Init(szBody);
	aszLines.Init();
	szAll.Split(&aszLines, '\n');
	if (aszLines.NumElements() == 2)
	{
		pszDest->Append(" {}");
	}
	else if ((aszLines.NumElements() == 3) && (aszLines.Get(1)->Length() <= IDE_DEFINITION_ONE_LINE))
	{
		szStatement.Init(aszLines.GetText(1));
		szStatement.StripWhitespace();
		pszDest->Append(" { ")->Append(szStatement)->Append(" }");
		szStatement.Kill();
	}
	else
	{
		for (i = 0; i < aszLines.NumElements(); i++)
		{
			pszDest->Append('\n');
			if (!aszLines.Get(i)->Empty())
			{
				pszDest->Append(szIndent)->Append(aszLines.GetText(i));
			}
		}
	}
	aszLines.Kill();
	szAll.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a function's definition goes outside its class, and the comment
// to go over it: in the file the functions declared with it (its
// class's, or its header's) are defined in, after the definition of the
// nearest one declared before it that has one, or before the nearest
// after it; a class template's member, and a function template, in the
// header they are declared in.  With none of them defined, at the end of
// the header's source file (its stem with .cpp or .c), or for a
// template before the header's #endif.  iFiles (IDE_FILES_) keeps it in
// the file it is declared in, or out of it.  *puiAt is in the file's
// editor's text and *piWhere says how it is put there (IDE_PLACE_).
// False, with why, if there is nowhere.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::FindDefinitionPlace(SIDEFunction* psFunction, CIDEFileEdits* pcEdits, int iFiles, CChars* pszFileName, size* puiAt, int* piWhere, CChars* pszBanner, const char** pszWhyNot)
{
	CIDECodeModel*		pcModel;
	CArrayIDELocations	asDeclared;
	CArrayIDELocations	asDefined;
	CArrayChars			aszRelated;
	SIDESignatureSite*	psDeclared;
	SIDESignatureSite	sSibling;
	SIDELocation*		psDefined;
	CIDERefactorUnit*	pcUnit;
	const char*			szWhyNot;
	const char*			szText;
	size				uiOwn;
	size				uiSibling;
	size				uiLength;
	size				uiLine;
	size				i;
	int					iStep;
	bool				bInHeader;
	bool				bFound;
	bool				bSameFile;

	pcModel = mpcContent->GetCodeModel();
	psDeclared = psFunction->bDeclaration ? &psFunction->sDeclaration : &psFunction->sDefinition;
	bInHeader = (iFiles == IDE_FILES_HEADER) || !psDeclared->szOwnTemplate.Empty() || (psDeclared->bInClass && !psDeclared->szClassTemplate.Empty());

	asDeclared.Init();
	asDefined.Init();
	pcModel->FindSiblingFunctions(psFunction->szKey.Text(), psDeclared->szFileName.Text(), &asDeclared, &asDefined);
	uiOwn = MAX_SIZE;
	for (i = 0; i < asDeclared.NumElements(); i++)
	{
		//A function outside a class moved into its header goes last in it: what its body names is all declared by
		//there, as it was for the source file.
		if ((asDeclared.Get(i)->iLine == psDeclared->iLine) && (asDeclared.Get(i)->iColumn == psDeclared->iColumn) && (iFiles != IDE_FILES_HEADER))
		{
			uiOwn = i;
		}
	}

	//The nearest declared before it with a definition outside the class, then the nearest after it.
	bFound = false;
	uiSibling = 0;
	for (iStep = -1; !bFound && (uiOwn != MAX_SIZE) && (iStep <= 1); iStep += 2)
	{
		for (i = uiOwn + (size)iStep; !bFound && (i < asDeclared.NumElements()); i += (size)iStep)
		{
			psDefined = asDefined.Get(i);
			bSameFile = (psDefined->iLine >= 0) && (StringInsensitiveCompare(psDefined->szFileName.Text(), psDeclared->szFileName.Text()) == 0);
			if ((psDefined->iLine >= 0) && (!bInHeader || bSameFile) && ((iFiles != IDE_FILES_SOURCE) || !bSameFile))
			{
				bFound = true;
				uiSibling = i;
				*piWhere = (iStep < 0) ? IDE_PLACE_AFTER : IDE_PLACE_BEFORE;
			}
		}
	}

	*pszWhyNot = NULL;
	if (bFound)
	{
		psDefined = asDefined.Get(uiSibling);
		pszFileName->Set(psDefined->szFileName);
		pcUnit = mcUnits.Get(psDefined->szFileName.Text());
		szText = pcEdits->GetText(psDefined->szFileName.Text());
		sSibling.Init();
		if (!pcUnit || !szText || !mpcContent->GetSignatures()->ReadSite(pcUnit, psDefined, "", &sSibling, &szWhyNot))
		{
			*pszWhyNot = "the definition it would go beside couldn't be read";
		}
		else if (*piWhere == IDE_PLACE_AFTER)
		{
			AppendBanner(szText, FindIDETextOffset(szText, sSibling.sAll.iLine, sSibling.sAll.iColumn), pszBanner, pszWhyNot);
			for (*puiAt = FindIDETextOffset(szText, sSibling.sAll.iEndLine, sSibling.sAll.iEndColumn); (szText[*puiAt] != '\0') && (szText[*puiAt] != '\n'); (*puiAt)++)
			{
			}
			if (szText[*puiAt] == '\n')
			{
				(*puiAt)++;
			}
		}
		else
		{
			AppendBanner(szText, FindIDETextOffset(szText, sSibling.sAll.iLine, sSibling.sAll.iColumn), pszBanner, pszWhyNot);
			*puiAt = FindSourceCommentStart(szText, FindIDETextOffset(szText, sSibling.sAll.iLine, sSibling.sAll.iColumn));
		}
		sSibling.Kill();
	}
	else if (bInHeader)
	{
		//Before the header's closing #endif, or at its end.
		pszFileName->Set(psDeclared->szFileName);
		szText = pcEdits->GetText(psDeclared->szFileName.Text());
		AppendNewBanner(pszBanner, pszWhyNot);
		if (!szText)
		{
			*pszWhyNot = "its header couldn't be opened";
		}
		else
		{
			uiLength = strlen(szText);
			*puiAt = uiLength;
			*piWhere = IDE_PLACE_END;
			for (uiLine = uiLength; uiLine > 0; uiLine--)
			{
				if (((uiLine == 1) || (szText[uiLine - 2] == '\n')) && (strncmp(&szText[uiLine - 1], "#endif", 6) == 0))
				{
					*puiAt = uiLine - 1;
					*piWhere = IDE_PLACE_BEFORE;
					break;
				}
			}
		}
	}
	else
	{
		//The header's source file.
		aszRelated.Init();
		mpcContent->GetFileRename()->FindRelatedFiles(psDeclared->szFileName.Text(), &aszRelated);
		for (i = 0; i < aszRelated.NumElements(); i++)
		{
			if (IsSourceUnitFile(aszRelated.Get(i)->Text()) && pszFileName->Empty())
			{
				pszFileName->Set(aszRelated.GetText(i));
			}
		}
		aszRelated.Kill();
		szText = pszFileName->Empty() ? NULL : pcEdits->GetText(pszFileName->Text());
		AppendNewBanner(pszBanner, pszWhyNot);
		if (!szText)
		{
			*pszWhyNot = psDeclared->bInClass ? "none of its class's functions is defined outside it, and its header has no source file in the solution to define it in" :
												 "its header has no source file in the solution to define it in";
		}
		else
		{
			*puiAt = strlen(szText);
			*piWhere = IDE_PLACE_END;
		}
	}
	KillIDELocations(&asDefined);
	KillIDELocations(&asDeclared);
	return *pszWhyNot == NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a word (static, friend) is written before a function's name
// where it is declared or defined.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::IsWrittenBeforeName(SIDESignatureSite* psSite, const char* szText, const char* szWord)
{
	CChars	szStart;
	bool	bWritten;

	if (!szText)
	{
		return false;
	}
	szStart.Init();
	szStart.AppendSubString(szText, FindIDETextOffset(szText, psSite->sAll.iLine, psSite->sAll.iColumn), FindIDETextOffset(szText, psSite->sName.iLine, psSite->sName.iColumn));
	bWritten = ContainsWholeWord(szStart.Text(), szWord);
	szStart.Kill();
	return bWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place in a file (its text szText) is in a namespace's block.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::IsInNamespaceAt(const char* szFileName, const char* szText, size uiAt)
{
	CIDERefactorUnit*	pcUnit;
	CCPPSyntax*			pcNode;
	int32				iLine;
	int32				iColumn;

	pcUnit = mcUnits.Get(szFileName);
	FindIDELineColumn(szText, uiAt, &iLine, &iColumn);
	pcNode = pcUnit ? pcUnit->FindNodeAt(iLine, iColumn) : NULL;
	return pcNode && ((pcNode->GetKind() == CPPS_Namespace) || (pcUnit->FindAncestor(pcNode, CPPS_Namespace) != NULL));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function's return type, as written ("TLength", "CPoint*"),
// names something of szNamespace ("Geometry::"): it needs its name
// before the function's.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::IsNamespaceType(const char* szNamespace, const char* szType)
{
	CChars	szKey;
	size	uiStart;
	size	uiEnd;
	bool	bResult;

	for (uiStart = 0; (szType[uiStart] != '\0') && !IsAsciiNameCharacter(szType[uiStart]); uiStart++)
	{
	}
	if (StartsWithWholeWord(&szType[uiStart], "const"))
	{
		uiStart = SkipSourceBlanks(szType, uiStart + 5);
	}
	uiEnd = FindIDENameEnd(szType, uiStart);
	if ((uiEnd == uiStart) || (szType[uiEnd] == ':'))
	{
		return false;
	}
	szKey.Init(szNamespace);
	szKey.AppendSubString(szType, uiStart, uiEnd);
	bResult = mpcContent->GetCodeModel()->HasSymbol(szKey.Text());
	szKey.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A function's definition as it is written outside its class, from where
// it is declared (szDeclarationText is that file's text): the comment
// over it, its class template's template<...> and its own, szPrefix
// ("inline ", or NULL), what it returns, its name after its class's, its
// parameters without their
// default values, what follows them (const), a constructor's
// initialisers, and its body (an empty one if szBody is NULL).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::AppendDefinition(SIDEFunction* psFunction, const char* szDeclarationText, const char* szBanner, const char* szPrefix, const char* szInitialisers, const char* szBody, CChars* pszDest, bool bInNamespace)
{
	SIDESignatureSite*	psDeclared;
	CChars				szPart;
	CChars				szNamespace;
	CChars				szScope;

	psDeclared = psFunction->bDeclaration ? &psFunction->sDeclaration : &psFunction->sDefinition;
	pszDest->Append(szBanner);
	if (psDeclared->bInClass && !psDeclared->szClassTemplate.Empty())
	{
		pszDest->Append(psDeclared->szClassTemplate)->Append('\n');
	}
	if (!psDeclared->szOwnTemplate.Empty())
	{
		pszDest->Append(psDeclared->szOwnTemplate)->Append('\n');
	}
	pszDest->Append(szPrefix ? szPrefix : "");
	//A function of a namespace's, not a class's, defined outside the namespace's blocks (not bInNamespace): with the
	//namespace's name, and so is what it returns if that is the namespace's (CleanupPlan3 R12: it was defined as a
	//global function, a link error).
	szNamespace.Init();
	if (!psDeclared->bInClass && !bInNamespace)
	{
		szScope.Init();
		GetIDESymbolScope(psFunction->szKey.Text(), &szScope);
		GetIDEScopedName(szScope.Text(), &szNamespace);
		szScope.Kill();
		if (!szNamespace.Empty())
		{
			szNamespace.Append("::");
		}
	}
	if (psDeclared->bReturn)
	{
		szPart.Init();
		AppendIDERangeText(szDeclarationText, &psDeclared->sReturn, &szPart);
		szPart.StripWhitespace();
		if (!szNamespace.Empty() && IsNamespaceType(szNamespace.Text(), szPart.Text()))
		{
			pszDest->Append(szNamespace);
		}
		pszDest->Append(szPart)->Append(' ');
		szPart.Kill();
	}
	if (psDeclared->bInClass)
	{
		pszDest->Append(psDeclared->szClassQualifier)->Append(psDeclared->szOwnName);
	}
	else
	{
		szPart.Init();
		AppendIDERangeText(szDeclarationText, &psDeclared->sName, &szPart);
		if (szPart.Find("::") >= szPart.Length())
		{
			pszDest->Append(szNamespace);
		}
		pszDest->Append(szPart);
		szPart.Kill();
	}
	szNamespace.Kill();
	pszDest->Append('(');
	AppendParameters(psDeclared, szDeclarationText, false, pszDest);
	pszDest->Append(')');
	pszDest->Append(psDeclared->szQualifiers);
	if (szInitialisers && (szInitialisers[0] != '\0'))
	{
		pszDest->Append(' ')->Append(szInitialisers);
	}
	pszDest->Append('\n');
	pszDest->Append(szBody ? szBody : "{\n}");
	pszDest->Append('\n');
}


//////////////////////////////////////////////////////////////////////////
//
// A function's definition put outside its class (FindDefinitionPlace,
// AppendDefinition), two blank lines from what is around it, as an edit
// of the file it goes in.  *puiAt is where its text starts in that file
// as it is now.  False, with why, if there is nowhere for it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::PutDefinition(SIDEFunction* psFunction, CIDEFileEdits* pcEdits, int iFiles, const char* szPrefix, const char* szInitialisers, const char* szBody, CChars* pszFileName, size* puiAt, const char** pszWhyNot)
{
	SIDESignatureSite*	psDeclared;
	CChars				szBanner;
	CChars				szDefinition;
	CChars				szNewBody;
	const char*			szDeclarationText;
	const char*			szText;
	int					iWhere;

	psDeclared = psFunction->bDeclaration ? &psFunction->sDeclaration : &psFunction->sDefinition;
	szBanner.Init();
	iWhere = IDE_PLACE_END;
	if (!FindDefinitionPlace(psFunction, pcEdits, iFiles, pszFileName, puiAt, &iWhere, &szBanner, pszWhyNot))
	{
		szBanner.Kill();
		return false;
	}
	szDeclarationText = pcEdits->GetText(psDeclared->szFileName.Text());
	szText = pcEdits->GetText(pszFileName->Text());
	if (!szDeclarationText || !szText)
	{
		*pszWhyNot = "a file couldn't be opened";
		szBanner.Kill();
		return false;
	}

	//A new function's body, with none given: the New Function Body template's between its braces.
	szNewBody.Init();
	if (!szBody)
	{
		szNewBody.Append("{\n");
		if (!mpcContent->GetFileTemplates()->ApplyCode(IDE_TEMPLATE_NEW_FUNCTION_BODY, &szNewBody, "FUNCTION_NAME", psFunction->szName.Text(), "BODY", "", NULL))
		{
			*pszWhyNot = mpcContent->GetFileTemplates()->GetError();
			szNewBody.Kill();
			szBanner.Kill();
			return false;
		}
		szNewBody.Append("}");
		szBody = szNewBody.Text();
	}

	szDefinition.Init();
	if (iWhere != IDE_PLACE_BEFORE)
	{
		//After what is before it: on a line of its own, two blank lines down.
		szDefinition.Append(((*puiAt > 0) && (szText[*puiAt - 1] != '\n')) ? "\n\n\n" : "\n\n");
	}
	AppendDefinition(psFunction, szDeclarationText, szBanner.Text(), szPrefix, szInitialisers, szBody, &szDefinition, IsInNamespaceAt(pszFileName->Text(), szText, *puiAt));
	if (iWhere == IDE_PLACE_BEFORE)
	{
		szDefinition.Append("\n\n");
	}
	pcEdits->GetEdits(pszFileName->Text())->Insert(*puiAt, szDefinition.Text());
	szDefinition.Kill();
	szNewBody.Kill();
	szBanner.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The file shown, its caret at a place.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::ShowDefinition(const char* szFileName, size uiAt)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = mpcContent->GetDocuments()->OpenFileTab(szFileName, true);
	if (pTab.IsNotNull())
	{
		pTab->GetEditor()->SetCaretPosition(uiAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A function that is declared and not defined is defined, with an empty
// body, and shown.  False (the status line says why) if it has a
// definition, is pure, or has nowhere to go.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::GenerateDefinition(void)
{
	SIDEFunction		sFunction;
	CIDEFileEdits		cEdits;
	SIDESignatureSite	sStale;
	CChars				szFileName;
	CChars				szMessage;
	const char*			szWhyNot;
	const char*			szText;
	size				uiAt;
	bool				bResult;

	sFunction.Init();
	bResult = ReadFunction(&sFunction, "generate a definition");
	if (bResult)
	{
		szWhyNot = NULL;
		if (sFunction.bDefinition)
		{
			szWhyNot = "it is defined already";
		}
		else if (!sFunction.bDeclaration)
		{
			szWhyNot = "it has no declaration";
		}
		else if (sFunction.sDeclaration.bPure)
		{
			szWhyNot = "it is pure virtual";
		}
		cEdits.Init(mpcContent);
		szFileName.Init();
		uiAt = 0;
		sStale.Init();
		if (!szWhyNot && FindUndeclaredDefinition(&sFunction, &cEdits, &sStale))
		{
			//It has a definition that was left behind when one of them was edited: that is changed to match.
			szFileName.Set(sStale.szFileName);
			szText = cEdits.GetText(szFileName.Text());
			MatchSite(&sStale, szText, &sFunction.sDeclaration, cEdits.GetText(sFunction.sDeclaration.szFileName.Text()), false, cEdits.GetEdits(szFileName.Text()));
			uiAt = FindIDETextOffset(szText, sStale.sName.iLine, sStale.sName.iColumn);
			if (!cEdits.Apply())
			{
				Refuse("generate a definition", &sFunction, IDE_EDITS_OVERLAP);
				sStale.Kill();
				szFileName.Kill();
				cEdits.Kill();
				mcUnits.Clear();
				sFunction.Kill();
				return false;
			}
			else
			{
				ShowDefinition(szFileName.Text(), uiAt);
				szMessage.Init("Changed ");
				szMessage.Append(sFunction.szName);
				szMessage.Append("'s definition in ");
				szMessage.Append(FindPathFileName(szFileName.Text()));
				szMessage.Append(" to match its declaration.");
				mpcContent->ShowStatus(szMessage.Text());
				szMessage.Kill();
				sStale.Kill();
				szFileName.Kill();
				cEdits.Kill();
				mcUnits.Clear();
				sFunction.Kill();
				return true;
			}
		}
		sStale.Kill();
		bResult = !szWhyNot && PutDefinition(&sFunction, &cEdits, IDE_FILES_ANY, NULL, NULL, NULL, &szFileName, &uiAt, &szWhyNot);
		if (bResult)
		{
			if (!cEdits.Apply())
			{
				Refuse("generate a definition", &sFunction, IDE_EDITS_OVERLAP);
				bResult = false;
			}
			else
			{
				ShowDefinition(szFileName.Text(), uiAt);
				szMessage.Init("Defined ");
				szMessage.Append(sFunction.szName);
				szMessage.Append(" in ");
				szMessage.Append(FindPathFileName(szFileName.Text()));
				szMessage.Append(".");
				mpcContent->ShowStatus(szMessage.Text());
				szMessage.Kill();
			}
		}
		else
		{
			Refuse("generate a definition", &sFunction, szWhyNot);
		}
		szFileName.Kill();
		cEdits.Kill();
	}
	mcUnits.Clear();
	sFunction.Kill();
	return bResult;
}


//Where Generate Declaration declares a function, as it is found: the file, the function to go after, and its text.
struct SIDEDeclarationPlace
{
	SIDEFunction*		psFunction;
	SIDESignatureSite*	psDefinition;		//Its definition.
	CIDEFileEdits		cEdits;
	CChars				szHeader;			//The file it is declared in: its class's, or the header of the file that defines it,
	const char*			szText;				//and that file's text (NULL if not found).
	const char*			szDefinitionText;	//The text of the file that defines it.
	CChars				szScope;			//Its scope: a class, or none (or a namespace).
	bool				bMember;			//It is a member of a class.
	SIDESignatureSite	sLast;				//The last function declared there, if it goes after it.
	bool				bLast;
	SIDESignatureSite	sStale;				//Its class's declaration of it as it was before its definition was edited, if any.
	bool				bStale;
	CChars				szBreak;			//Where code shares the class's closing brace's line: the line broken there,
	CChars				szBreakIndent;		//and indented.
	size				uiAt;				//Where it goes,
	size				uiClose;			//and the class's closing brace.

	void	Init(CIDEContent* pcContent, SIDEFunction* psFunction);
	void	Kill(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEDeclarationPlace::Init(CIDEContent* pcContent, SIDEFunction* psFunction)
{
	this->psFunction = psFunction;
	psDefinition = &psFunction->sDefinition;
	cEdits.Init(pcContent);
	szHeader.Init();
	szText = NULL;
	szDefinitionText = NULL;
	szScope.Init();
	bMember = false;
	sLast.Init();
	bLast = false;
	sStale.Init();
	bStale = false;
	szBreak.Init();
	szBreakIndent.Init();
	uiAt = 0;
	uiClose = MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEDeclarationPlace::Kill(void)
{
	sStale.Kill();
	sLast.Kill();
	szScope.Kill();
	szBreakIndent.Kill();
	szBreak.Kill();
	szHeader.Kill();
	cEdits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function that is defined and not declared is declared: a member in
// its class, after the last function it declares and lined up with it
// (before its closing brace if it declares none); a function outside a
// class in the header of the file that defines it, after the last
// function that declares.  False (the status line says why) if it is
// declared, is defined in its class, or its class or header isn't found.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::GenerateDeclaration(void)
{
	SIDEFunction			sFunction;
	SIDEDeclarationPlace	sPlace;
	CArrayIDELocations		asClass;
	const char*				szWhyNot;
	uint8					uiKind;
	bool					bResult;

	sFunction.Init();
	bResult = ReadFunction(&sFunction, "generate a declaration");
	if (bResult)
	{
		sPlace.Init(mpcContent, &sFunction);
		szWhyNot = FindWhyNotDeclared(&sPlace);
		sPlace.szDefinitionText = szWhyNot ? NULL : sPlace.cEdits.GetText(sPlace.psDefinition->szFileName.Text());

		//Its scope: a class, whose definition is where it is declared, or none (or a namespace).
		GetIDESymbolScope(sFunction.szKey.Text(), &sPlace.szScope);
		asClass.Init();
		sPlace.bMember = !szWhyNot && !sPlace.szScope.Empty() && mpcContent->GetCodeModel()->GetSymbolLocations(sPlace.szScope.Text(), &asClass, &uiKind) && (IsCPPClassKind(uiKind));
		if (!szWhyNot && sPlace.bMember)
		{
			szWhyNot = FindClassPlace(&sPlace, &asClass);
		}
		else if (!szWhyNot)
		{
			szWhyNot = FindHeaderPlace(&sPlace);
		}

		if (!szWhyNot && sPlace.szDefinitionText && sPlace.szText && sPlace.bStale)
		{
			//The class declares it as it was before its definition was edited: that declaration is changed to match.
			MatchSite(&sPlace.sStale, sPlace.szText, sPlace.psDefinition, sPlace.szDefinitionText, true, sPlace.cEdits.GetEdits(sPlace.szHeader.Text()));
			sPlace.uiAt = FindIDETextOffset(sPlace.szText, sPlace.sStale.sName.iLine, sPlace.sStale.sName.iColumn);
			bResult = ApplyDeclaration(&sPlace, "Changed ", "'s declaration in ", " to match its definition.");
		}
		else if (!szWhyNot && sPlace.szDefinitionText && sPlace.szText)
		{
			WriteDeclaration(&sPlace);
			bResult = ApplyDeclaration(&sPlace, "Declared ", " in ", ".");
		}
		else
		{
			Refuse("generate a declaration", &sFunction, szWhyNot ? szWhyNot : "a file couldn't be opened");
			bResult = false;
		}
		KillIDELocations(&asClass);
		sPlace.Kill();
	}
	mcUnits.Clear();
	sFunction.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Why the function can't be declared: it is declared already, has no
// definition, is defined in its class, or is static.  NULL if it can.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEDefinitions::FindWhyNotDeclared(SIDEDeclarationPlace* psPlace)
{
	SIDESignatureSite*	psDefinition;

	psDefinition = psPlace->psDefinition;
	if (psPlace->psFunction->bDeclaration)
	{
		return "it is declared already";
	}
	else if (!psPlace->psFunction->bDefinition)
	{
		return "it has no definition";
	}
	else if (psDefinition->bInClass)
	{
		return "it is defined in its class, which declares it";
	}
	else if (IsWrittenBeforeName(psDefinition, psPlace->cEdits.GetText(psDefinition->szFileName.Text()), "static"))
	{
		//Its own file's alone: a header's declaration of it would be a function no file defines (CleanupPlan3 R12).
		return "it is static: only its own file can call it";
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A member's place: in its class's definition (pasClass are the class's
// places), after the last function it declares, else before its closing
// brace; and its class's declaration of it as it was before its
// definition was edited, if it has one.  Why not, if the class's
// definition isn't found; else NULL.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEDefinitions::FindClassPlace(SIDEDeclarationPlace* psPlace, CArrayIDELocations* pasClass)
{
	CIDECodeModel*		pcModel;
	CArrayIDELocations	asDeclared;
	CArrayIDELocations	asDefined;
	SIDELocation*		psLocation;
	CIDERefactorUnit*	pcUnit;
	CCPPSyntax*			pcClass;
	SCPPSyntaxRange		sRange;
	const char*			szText;
	const char*			szSiteWhyNot;
	size				i;

	//The class's definition, and in it the last function it declares.
	pcModel = mpcContent->GetCodeModel();
	pcClass = NULL;
	pcUnit = NULL;
	for (i = 0; !pcClass && (i < pasClass->NumElements()); i++)
	{
		psLocation = pasClass->Get(i);
		if (psLocation->uiRole == CPPIR_Definition)
		{
			psPlace->szHeader.Set(psLocation->szFileName);
			pcUnit = mcUnits.Get(psLocation->szFileName.Text());
			pcClass = pcUnit ? pcUnit->FindAncestor(pcUnit->FindNodeAt(psLocation->iLine, psLocation->iColumn), CPPS_ClassSpecifier) : NULL;
		}
	}
	szText = pcClass ? psPlace->cEdits.GetText(psPlace->szHeader.Text()) : NULL;
	psPlace->szText = szText;
	if (!pcClass || !szText || !pcUnit->GetRange(pcClass, &sRange))
	{
		return "its class's definition wasn't found in the solution";
	}

	//Before the class's closing brace, unless a function is found to go after; where code shares the
	//brace's line, the line is broken there (CleanupPlan3 R14).
	for (psPlace->uiClose = FindIDETextOffset(szText, sRange.iEndLine, sRange.iEndColumn); (psPlace->uiClose > 0) && (szText[psPlace->uiClose] != '}'); psPlace->uiClose--)
	{
	}
	psPlace->uiAt = FindIDELineBefore(szText, psPlace->uiClose, &psPlace->szBreak, &psPlace->szBreakIndent);
	asDeclared.Init();
	asDefined.Init();
	pcModel->FindSiblingFunctions(psPlace->psFunction->szKey.Text(), psPlace->szHeader.Text(), &asDeclared, &asDefined);
	for (i = asDeclared.NumElements(); !psPlace->bLast && (i > 0); i--)
	{
		psLocation = asDeclared.Get(i - 1);
		if ((psLocation->iLine >= sRange.iLine) && (psLocation->iLine <= sRange.iEndLine))
		{
			//Why it can't be read doesn't matter here: the one before it is looked at.
			psPlace->bLast = mpcContent->GetSignatures()->ReadSite(pcUnit, psLocation, "", &psPlace->sLast, &szSiteWhyNot);
			if (!psPlace->bLast)
			{
				psPlace->sLast.Kill();
				psPlace->sLast.Init();
			}
		}
	}
	//A member with a definition and no declaration: its class may declare it as it was before it was edited.
	psPlace->bStale = FindUndefinedNamesake(pcUnit, &asDeclared, &asDefined, &sRange, psPlace->psDefinition->szOwnName.Text(), &psPlace->sStale);
	KillIDELocations(&asDefined);
	KillIDELocations(&asDeclared);
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A function outside a class's place: in the header of the file that
// defines it, after the last function that declares, else before its
// closing #endif.  Why not, if there is no such header; else NULL.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEDefinitions::FindHeaderPlace(SIDEDeclarationPlace* psPlace)
{
	CArrayIDELocations	asDeclared;
	CArrayIDELocations	asDefined;
	CArrayChars			aszRelated;
	CIDERefactorUnit*	pcUnit;
	const char*			szText;
	const char*			szSiteWhyNot;
	size				i;

	//The header of the file that defines it, and the last function that declares.
	aszRelated.Init();
	mpcContent->GetFileRename()->FindRelatedFiles(psPlace->psDefinition->szFileName.Text(), &aszRelated);
	for (i = 0; i < aszRelated.NumElements(); i++)
	{
		if (IsSourceHeaderFile(aszRelated.Get(i)->Text()) && psPlace->szHeader.Empty())
		{
			psPlace->szHeader.Set(aszRelated.GetText(i));
		}
	}
	aszRelated.Kill();
	szText = psPlace->szHeader.Empty() ? NULL : psPlace->cEdits.GetText(psPlace->szHeader.Text());
	psPlace->szText = szText;
	pcUnit = szText ? mcUnits.Get(psPlace->szHeader.Text()) : NULL;
	if (!szText || !pcUnit)
	{
		return "the file that defines it has no header in the solution to declare it in";
	}

	//Before the header's closing #endif, unless a function is found to go after.
	psPlace->uiAt = strlen(szText);
	for (i = psPlace->uiAt; i > 0; i--)
	{
		if (((i == 1) || (szText[i - 2] == '\n')) && (strncmp(&szText[i - 1], "#endif", 6) == 0))
		{
			psPlace->uiAt = i - 1;
			break;
		}
	}
	asDeclared.Init();
	asDefined.Init();
	mpcContent->GetCodeModel()->FindSiblingFunctions(psPlace->psFunction->szKey.Text(), psPlace->szHeader.Text(), &asDeclared, &asDefined);
	for (i = asDeclared.NumElements(); !psPlace->bLast && (i > 0); i--)
	{
		//Why it can't be read doesn't matter here: the one before it is looked at.
		if (mpcContent->GetSignatures()->ReadSite(pcUnit, asDeclared.Get(i - 1), "", &psPlace->sLast, &szSiteWhyNot))
		{
			psPlace->bLast = true;
		}
	}
	KillIDELocations(&asDefined);
	KillIDELocations(&asDeclared);
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The declaration written where it goes: after the last function, or in
// its class before the closing brace (the line broken there if code
// shares it), or in a header before its #endif, in a block of its
// namespace of its own if it has one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::WriteDeclaration(SIDEDeclarationPlace* psPlace)
{
	CIDECodeModel*	pcModel;
	CChars			szLine;
	CChars			szNamespace;
	CChars			szBlock;
	CChars			szLastKey;
	CChars			szLastScope;
	uint8			uiKind;

	pcModel = mpcContent->GetCodeModel();

	//A function of a namespace's: after the last function only if that is of the same namespace.
	szNamespace.Init();
	if (!psPlace->bMember)
	{
		GetIDEScopedName(psPlace->szScope.Text(), &szNamespace);
	}
	if (!psPlace->bMember && psPlace->bLast)
	{
		szLastKey.Init();
		szLastScope.Init();
		if (pcModel->GetSymbolAt(psPlace->szHeader.Text(), psPlace->sLast.sName.iLine, psPlace->sLast.sName.iColumn, &szLastKey, &uiKind))
		{
			GetIDESymbolScope(szLastKey.Text(), &szLastScope);
		}
		psPlace->bLast = szLastScope.Equals(psPlace->szScope);
		szLastScope.Kill();
		szLastKey.Kill();
	}

	szLine.Init();
	MakeDeclarationLine(psPlace, &szLine);
	if (!szNamespace.Empty() && !psPlace->bLast)
	{
		//In a block of its namespace of its own (CleanupPlan3 R12: it was declared outside it).
		szBlock.Init();
		mpcContent->GetMoveNamespace()->AppendBlockLines(szNamespace.Text(), 0, "\t", 0, true, &szBlock);
		szBlock.Append('\t')->Append(szLine);
		mpcContent->GetMoveNamespace()->AppendBlockLines(szNamespace.Text(), 0, "\t", 0, false, &szBlock);
		szLine.Set(szBlock);
		szBlock.Kill();
	}
	szNamespace.Kill();
	if (!psPlace->bLast && !psPlace->bMember)
	{
		szLine.Append("\n\n");
	}
	if (psPlace->bMember && !psPlace->bLast && !psPlace->szBreak.Empty())
	{
		szLine.Insert(0, psPlace->szBreak.Text());
		szLine.Append(psPlace->szBreakIndent);
	}
	psPlace->cEdits.GetEdits(psPlace->szHeader.Text())->Insert(psPlace->uiAt, szLine.Text());
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The declaration's line: indented and lined up as the last function's
// is, or one tab in a class.  After the last function, uiAt is moved to
// the line after it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::MakeDeclarationLine(SIDEDeclarationPlace* psPlace, CChars* pszLine)
{
	SIDESignatureSite*	psDefinition;
	CChars				szReturn;
	const char*			szText;
	size				uiLineStart;
	size				uiNameColumn;
	size				uiReturnEnd;
	size				uiIndentEnd;

	psDefinition = psPlace->psDefinition;
	szText = psPlace->szText;
	uiNameColumn = 0;
	szReturn.Init();
	if (psDefinition->bReturn)
	{
		AppendIDERangeText(psPlace->szDefinitionText, &psDefinition->sReturn, &szReturn);
		szReturn.StripWhitespace();
	}
	if (psPlace->bLast && psPlace->bMember && (FindIDELineEnd(szText, FindIDETextOffset(szText, psPlace->sLast.sAll.iEndLine, psPlace->sLast.sAll.iEndColumn)) > psPlace->uiClose))
	{
		//The last function shares the class's closing line: before the brace, the line broken there.
		psPlace->bLast = false;
	}
	if (psPlace->bLast)
	{
		uiLineStart = FindIDETextOffset(szText, psPlace->sLast.sAll.iLine, 0);
		uiIndentEnd = SkipSourceBlanks(szText, uiLineStart);
		pszLine->AppendSubString(szText, uiLineStart, uiIndentEnd);
		uiNameColumn = FindIDEVisualColumn(szText, FindIDETextOffset(szText, psPlace->sLast.sName.iLine, 0), FindIDETextOffset(szText, psPlace->sLast.sName.iLine, psPlace->sLast.sName.iColumn), IDE_TAB_WIDTH);
		psPlace->uiAt = FindIDELineEnd(szText, FindIDETextOffset(szText, psPlace->sLast.sAll.iEndLine, psPlace->sLast.sAll.iEndColumn));
		psPlace->uiAt = (szText[psPlace->uiAt] == '\n') ? psPlace->uiAt + 1 : psPlace->uiAt;
	}
	else if (psPlace->bMember && !psPlace->szBreak.Empty())
	{
		pszLine->Append(psPlace->szBreakIndent)->Append('\t');
	}
	else if (psPlace->bMember)
	{
		pszLine->Append('\t');
	}
	uiReturnEnd = FindIDEVisualColumn(pszLine->Text(), 0, pszLine->Length(), IDE_TAB_WIDTH) + szReturn.Length();
	pszLine->Append(szReturn);
	if (!szReturn.Empty())
	{
		if (uiNameColumn > uiReturnEnd)
		{
			AppendIDETabsTo(pszLine, uiReturnEnd, uiNameColumn, IDE_TAB_WIDTH);
		}
		else
		{
			pszLine->Append('\t');
		}
	}
	pszLine->Append(psDefinition->szOwnName);
	pszLine->Append('(');
	AppendParameters(psDefinition, psPlace->szDefinitionText, true, pszLine);
	pszLine->Append(')');
	pszLine->Append(psDefinition->szQualifiers);
	pszLine->Append(";\n");
	szReturn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The declaration's edits made, the declaration shown and what was done
// said ("<szDone><name><szIn><header><szEnd>"); or, if the edits
// overlap, refused.  False if they did.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::ApplyDeclaration(SIDEDeclarationPlace* psPlace, const char* szDone, const char* szIn, const char* szEnd)
{
	CChars	szMessage;

	if (!psPlace->cEdits.Apply())
	{
		Refuse("generate a declaration", psPlace->psFunction, IDE_EDITS_OVERLAP);
		return false;
	}
	ShowDefinition(psPlace->szHeader.Text(), psPlace->uiAt);
	szMessage.Init(szDone);
	szMessage.Append(psPlace->psFunction->szName);
	szMessage.Append(szIn);
	szMessage.Append(FindPathFileName(psPlace->szHeader.Text()));
	szMessage.Append(szEnd);
	mpcContent->ShowStatus(szMessage.Text());
	szMessage.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The one function of a name that a class declares and nothing defines:
// what a member's definition was the definition of before it was edited.
// pasDeclared and pasDefined are the class's file's functions
// (FindSiblingFunctions) and psClass is the class in it.  False if there
// is none, or more than one (overloads: which one it was can't be told).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::FindUndefinedNamesake(CIDERefactorUnit* pcUnit, CArrayIDELocations* pasDeclared, CArrayIDELocations* pasDefined, SCPPSyntaxRange* psClass, const char* szOwnName, SIDESignatureSite* psDest)
{
	SIDESignatureSite	sSite;
	SIDELocation*		psLocation;
	const char*			szWhyNot;
	size				uiFound;
	size				i;

	uiFound = 0;
	for (i = 0; i < pasDeclared->NumElements(); i++)
	{
		psLocation = pasDeclared->Get(i);
		if ((psLocation->iLine < psClass->iLine) || (psLocation->iLine > psClass->iEndLine) || (pasDefined->Get(i)->iLine >= 0))
		{
			continue;
		}
		sSite.Init();
		if (mpcContent->GetSignatures()->ReadSite(pcUnit, psLocation, "", &sSite, &szWhyNot) && !sSite.bBody && !sSite.bPure && sSite.szOwnName.Equals(szOwnName))
		{
			uiFound++;
			if (uiFound == 1)
			{
				psDest->Kill();
				memcpy(psDest, &sSite, sizeof(SIDESignatureSite));
				continue;
			}
		}
		sSite.Kill();
	}
	return uiFound == 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The definition a member that is declared and not defined had before it
// or its declaration was edited: the one definition written with its
// class's name and its own, "CFoo::Fill(", in the files its class's
// functions are defined in, that defines nothing the class declares (it
// is no symbol, or one with that definition and nothing else).  False if
// there is none, or more than one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::FindUndeclaredDefinition(SIDEFunction* psFunction, CIDEFileEdits* pcEdits, SIDESignatureSite* psDest)
{
	CIDECodeModel*		pcModel;
	CArrayIDELocations	asDeclared;
	CArrayIDELocations	asDefined;
	CArrayIDELocations	asLocations;
	CArrayChars			aszFiles;
	CArrayChars			aszRelated;
	SIDESignatureSite*	psDeclaration;
	SIDESignatureSite	sSite;
	SIDELocation		sLocation;
	CIDERefactorUnit*	pcUnit;
	CChars				szWritten;
	CChars				szKey;
	const char*			szWhyNot;
	const char*			szFound;
	const char*			szText;
	size				uiFound;
	size				uiName;
	size				uiLineStart;
	size				uiDeclared;
	size				i;
	size				j;
	int32				iLine;
	uint8				uiKind;

	psDeclaration = &psFunction->sDeclaration;
	if (!psFunction->bDeclaration || !psDeclaration->bInClass || psDeclaration->szClassQualifier.Empty())
	{
		return false;
	}
	pcModel = mpcContent->GetCodeModel();

	//The files: where the class's functions are defined, its header's source files, and its header.
	aszFiles.Init();
	asDeclared.Init();
	asDefined.Init();
	pcModel->FindSiblingFunctions(psFunction->szKey.Text(), psDeclaration->szFileName.Text(), &asDeclared, &asDefined);
	for (i = 0; i < asDefined.NumElements(); i++)
	{
		if (asDefined.Get(i)->iLine >= 0)
		{
			aszFiles.AddIfUnique(asDefined.Get(i)->szFileName.Text());
		}
	}
	KillIDELocations(&asDefined);
	KillIDELocations(&asDeclared);
	aszRelated.Init();
	mpcContent->GetFileRename()->FindRelatedFiles(psDeclaration->szFileName.Text(), &aszRelated);
	for (i = 0; i < aszRelated.NumElements(); i++)
	{
		aszFiles.AddIfUnique(aszRelated.GetText(i));
	}
	aszRelated.Kill();
	aszFiles.AddIfUnique(psDeclaration->szFileName.Text());

	szWritten.Init();
	szWritten.Append(psDeclaration->szClassQualifier);
	szWritten.Append(psDeclaration->szOwnName);
	uiFound = 0;
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		szText = pcEdits->GetText(aszFiles.GetText(i));
		pcUnit = szText ? mcUnits.Get(aszFiles.GetText(i)) : NULL;
		if (!pcUnit)
		{
			continue;
		}
		for (szFound = strstr(szText, szWritten.Text()); szFound; szFound = strstr(szFound + 1, szWritten.Text()))
		{
			if (((szFound > szText) && IsAsciiNameCharacter(szFound[-1])) || IsAsciiNameCharacter(szFound[szWritten.Length()]))
			{
				continue;
			}
			uiName = (size)(szFound - szText) + psDeclaration->szClassQualifier.Length();
			iLine = 0;
			uiLineStart = 0;
			for (j = 0; j < uiName; j++)
			{
				if (szText[j] == '\n')
				{
					iLine++;
					uiLineStart = j + 1;
				}
			}
			//What it defines is declared nowhere else.
			szKey.Init();
			uiDeclared = 0;
			if (pcModel->GetSymbolAt(aszFiles.GetText(i), iLine, (int)(uiName - uiLineStart), &szKey, &uiKind))
			{
				asLocations.Init();
				pcModel->GetSymbolLocations(szKey.Text(), &asLocations, &uiKind);
				for (j = 0; j < asLocations.NumElements(); j++)
				{
					uiDeclared += (asLocations.Get(j)->uiRole != CPPIR_Reference) ? 1 : 0;
				}
				KillIDELocations(&asLocations);
			}
			szKey.Kill();
			if (uiDeclared > 1)
			{
				continue;
			}
			sLocation.Init(aszFiles.GetText(i));
			sLocation.iLine = iLine;
			sLocation.iColumn = (int32)(uiName - uiLineStart);
			sLocation.iLength = (int32)psDeclaration->szOwnName.Length();
			sLocation.uiRole = CPPIR_Definition;
			sSite.Init();
			if (mpcContent->GetSignatures()->ReadSite(pcUnit, &sLocation, "", &sSite, &szWhyNot) && sSite.bBody && !sSite.bInClass)
			{
				uiFound++;
				if (uiFound == 1)
				{
					psDest->Kill();
					memcpy(psDest, &sSite, sizeof(SIDESignatureSite));
					sLocation.szFileName.Kill();
					continue;
				}
			}
			sSite.Kill();
			sLocation.szFileName.Kill();
		}
	}
	szWritten.Kill();
	aszFiles.Kill();
	return uiFound == 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter's type as a declaration or definition writes it, without
// its name, its default value or any space: what tells whether two write
// the same parameter.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::AppendParameterType(SIDESignatureSite* psSite, const char* szText, size uiParameter, CChars* pszDest)
{
	SIDEWrittenParameter*	psWritten;
	SCPPSyntaxRange			sRange;
	CChars					szType;

	psWritten = psSite->asParameters.Get(uiParameter);
	szType.Init();
	sRange = psWritten->sAll;
	if (psWritten->bName)
	{
		sRange.iEndLine = psWritten->sName.iLine;
		sRange.iEndColumn = psWritten->sName.iColumn;
		AppendIDERangeText(szText, &sRange, &szType);
		sRange = psWritten->sAll;
		sRange.iLine = psWritten->sName.iEndLine;
		sRange.iColumn = psWritten->sName.iEndColumn;
	}
	if (psWritten->bDefault)
	{
		sRange.iEndLine = psWritten->sDefault.iLine;
		sRange.iEndColumn = psWritten->sDefault.iColumn;
	}
	AppendIDERangeText(szText, &sRange, &szType);
	szType.Replace(" ", "");
	szType.Replace("\t", "");
	szType.Replace("\n", "");
	szType.Replace("\r", "");
	pszDest->Append(szType);
	szType.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A declaration or a definition changed to match the other (psModel):
// its parameters, what it returns and what follows its parameters (const)
// become the model's, as edits of its file.  A declaration keeps what
// only it writes: its parameters' default values, where each still has
// one after it, and override and final.  A definition keeps the name it
// gave a parameter whose type is as it was, since its body uses it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDefinitions::MatchSite(SIDESignatureSite* psChanged, const char* szChangedText, SIDESignatureSite* psModel, const char* szModelText, bool bDeclaration, CIDETextEdits* pcEdits)
{
	SIDEWrittenParameter*	psWritten;
	SCPPSyntaxRange			sRange;
	CArrayChars				aszParameters;
	CArrayChars				aszDefaults;
	CChars					szNew;
	CChars					szOld;
	CChars					szType;
	CChars					szOtherType;
	size					uiCount;
	size					uiStart;
	size					uiName;
	size					uiLineStart;
	size					uiNameColumn;
	size					uiReturnEnd;
	size					i;
	bool					bDefaults;
	bool					bKeep;
	bool					bTabs;

	//Its parameters.
	uiCount = psModel->asParameters.NumElements();
	aszParameters.Init();
	aszDefaults.Init();
	for (i = 0; i < uiCount; i++)
	{
		bKeep = false;
		if (!bDeclaration && (i < psChanged->asParameters.NumElements()) && psChanged->asParameters.Get(i)->bName)
		{
			szType.Init();
			szOtherType.Init();
			AppendParameterType(psChanged, szChangedText, i, &szType);
			AppendParameterType(psModel, szModelText, i, &szOtherType);
			bKeep = szType.Equals(szOtherType.Text());
			szOtherType.Kill();
			szType.Kill();
		}
		psWritten = bKeep ? psChanged->asParameters.Get(i) : psModel->asParameters.Get(i);
		sRange = psWritten->sAll;
		if (psWritten->bDefault)
		{
			sRange.iEndLine = psWritten->sDefault.iLine;
			sRange.iEndColumn = psWritten->sDefault.iColumn;
		}
		szNew.Init();
		AppendIDERangeText(bKeep ? szChangedText : szModelText, &sRange, &szNew);
		szNew.StripWhitespace();
		aszParameters.Add(szNew.Text());
		szNew.Kill();

		szNew.Init();
		if (bDeclaration && (i < psChanged->asParameters.NumElements()) && psChanged->asParameters.Get(i)->bDefault)
		{
			AppendIDERangeText(szChangedText, &psChanged->asParameters.Get(i)->sDefault, &szNew);
			szNew.StripWhitespace();
		}
		aszDefaults.Add(szNew.Text());
		szNew.Kill();
	}
	szNew.Init();
	if (uiCount == 0)
	{
		AppendIDERangeText(szModelText, &psModel->sParameters, &szNew);
		szNew.StripWhitespace();
	}
	//A default value stays where every parameter after it has one.
	bDefaults = true;
	for (i = uiCount; i > 0; i--)
	{
		bDefaults = bDefaults && !aszDefaults.Get(i - 1)->Empty();
		if (!bDefaults)
		{
			aszDefaults.Get(i - 1)->Clear();
		}
	}
	for (i = 0; i < uiCount; i++)
	{
		szNew.Append((i > 0) ? ", " : "");
		szNew.Append(aszParameters.GetText(i));
		if (!aszDefaults.Get(i)->Empty())
		{
			szNew.Append(' ');
			szNew.Append(aszDefaults.GetText(i));
		}
	}
	pcEdits->Replace(FindIDETextOffset(szChangedText, psChanged->sParameters.iLine, psChanged->sParameters.iColumn),
					 FindIDETextOffset(szChangedText, psChanged->sParameters.iEndLine, psChanged->sParameters.iEndColumn), szNew.Text());
	szNew.Kill();
	aszDefaults.Kill();
	aszParameters.Kill();

	//What it returns.  Its name stays in its column where tabs put it there (a class's declarations are lined up);
	//otherwise the space after what it returns stays as it is.
	if (psChanged->bReturn && psModel->bReturn)
	{
		szOld.Init();
		szNew.Init();
		AppendIDERangeText(szChangedText, &psChanged->sReturn, &szOld);
		AppendIDERangeText(szModelText, &psModel->sReturn, &szNew);
		szOld.StripWhitespace();
		szNew.StripWhitespace();
		if (!szOld.Equals(szNew.Text()))
		{
			uiStart = FindIDETextOffset(szChangedText, psChanged->sReturn.iLine, psChanged->sReturn.iColumn);
			uiName = FindIDETextOffset(szChangedText, psChanged->sName.iLine, psChanged->sName.iColumn);
			bTabs = uiName > uiStart + szOld.Length();
			for (i = uiStart + szOld.Length(); i < uiName; i++)
			{
				bTabs = bTabs && (szChangedText[i] == '\t');
			}
			if (bTabs)
			{
				uiLineStart = FindIDETextOffset(szChangedText, psChanged->sReturn.iLine, 0);
				uiNameColumn = FindIDEVisualColumn(szChangedText, uiLineStart, uiName, IDE_TAB_WIDTH);
				uiReturnEnd = FindIDEVisualColumn(szChangedText, uiLineStart, uiStart, IDE_TAB_WIDTH) + szNew.Length();
				if (uiNameColumn > uiReturnEnd)
				{
					AppendIDETabsTo(&szNew, uiReturnEnd, uiNameColumn, IDE_TAB_WIDTH);
				}
				else
				{
					szNew.Append('\t');
				}
				pcEdits->Replace(uiStart, uiName, szNew.Text());
			}
			else
			{
				pcEdits->Replace(uiStart, uiStart + szOld.Length(), szNew.Text());
			}
		}
		szNew.Kill();
		szOld.Kill();
	}

	//What follows its parameters.
	szOld.Init();
	szNew.Init();
	AppendIDERangeText(szChangedText, &psChanged->sAfter, &szOld);
	szNew.Append(psModel->szQualifiers);
	if (bDeclaration)
	{
		szNew.Append(szOld.Contains("override") ? " override" : "");
		szNew.Append(szOld.Contains("final") ? " final" : "");
	}
	if (!szOld.Equals(szNew.Text()))
	{
		pcEdits->Replace(FindIDETextOffset(szChangedText, psChanged->sAfter.iLine, psChanged->sAfter.iColumn),
						 FindIDETextOffset(szChangedText, psChanged->sAfter.iEndLine, psChanged->sAfter.iEndColumn), szNew.Text());
	}
	szNew.Kill();
	szOld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function outside any class that is defined in a header (inline) is
// defined in the header's source file instead, without its inline, where
// PutDefinition puts it.  In the header its definition goes, with the
// comment over it, if the header declares it too; otherwise it becomes
// its declaration, there.  A function template stays where it is.  False,
// with why, if it can't be.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::MoveFunctionToSource(SIDEFunction* psFunction, CIDEFileEdits* pcEdits, CChars* pszFileName, const char** pszWhyNot)
{
	SIDESignatureSite*	psDefinition;
	CChars				szBody;
	CChars				szOutside;
	CChars				szDeclaration;
	CChars				szPart;
	const char*			szText;
	size				uiStart;
	size				uiEnd;
	size				uiAt;
	bool				bResult;

	psDefinition = &psFunction->sDefinition;
	if (!psDefinition->szOwnTemplate.Empty())
	{
		*pszWhyNot = "a function template is defined in its header";
		return false;
	}
	szText = pcEdits->GetText(psDefinition->szFileName.Text());
	if (!szText)
	{
		*pszWhyNot = "its file couldn't be opened";
		return false;
	}
	szBody.Init();
	szOutside.Init();
	AppendIDERangeText(szText, &psDefinition->sBody, &szBody);
	AppendBodyOutside(szBody.Text(), &szOutside);
	uiAt = 0;
	bResult = PutDefinition(psFunction, pcEdits, IDE_FILES_SOURCE, NULL, NULL, szOutside.Text(), pszFileName, &uiAt, pszWhyNot);
	if (bResult)
	{
		FindIDERangeOffsets(szText, &psDefinition->sAll, &uiStart, &uiEnd);
		if (psFunction->bDeclaration)
		{
			ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);
			pcEdits->GetEdits(psDefinition->szFileName.Text())->Replace(uiStart, uiEnd, "");
		}
		else
		{
			//Its declaration, where its definition and the comment over that were.
			szDeclaration.Init();
			if (psDefinition->bReturn)
			{
				szPart.Init();
				AppendIDERangeText(szText, &psDefinition->sReturn, &szPart);
				szPart.StripWhitespace();
				szDeclaration.Append(szPart)->Append(' ');
				szPart.Kill();
			}
			AppendIDERangeText(szText, &psDefinition->sName, &szDeclaration);
			szDeclaration.Append('(');
			AppendParameters(psDefinition, szText, true, &szDeclaration);
			szDeclaration.Append(')');
			szDeclaration.Append(psDefinition->szQualifiers);
			szDeclaration.Append(';');
			pcEdits->GetEdits(psDefinition->szFileName.Text())->Replace(FindSourceCommentStart(szText, uiStart), uiEnd, szDeclaration.Text());
			szDeclaration.Kill();
		}
	}
	szOutside.Kill();
	szBody.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A function outside any class that a header declares and a source file
// defines is defined in the header, inline: after the header's other
// definitions or before its #endif (PutDefinition), and it stays declared
// where it was, with its default values.  Its definition in the source
// file goes with the comment over it.  The definition is written as the
// source file wrote it: its parameters' names are the ones its body
// uses.  False, with why, if it can't be.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::MoveFunctionToHeader(SIDEFunction* psFunction, CIDEFileEdits* pcEdits, CChars* pszFileName, const char** pszWhyNot)
{
	SIDESignatureSite*	psDefinition;
	SIDEFunction		sWritten;
	CChars				szBanner;
	CChars				szDefinition;
	CChars				szBody;
	CChars				szOutside;
	const char*			szText;
	const char*			szHeaderText;
	size				uiStart;
	size				uiEnd;
	size				uiAt;
	int					iWhere;

	psDefinition = &psFunction->sDefinition;
	szText = pcEdits->GetText(psDefinition->szFileName.Text());
	szHeaderText = pcEdits->GetText(psFunction->sDeclaration.szFileName.Text());
	if (!szText || !szHeaderText)
	{
		*pszWhyNot = "a file couldn't be opened";
		return false;
	}
	szBanner.Init();
	uiAt = 0;
	iWhere = IDE_PLACE_END;
	if (!FindDefinitionPlace(psFunction, pcEdits, IDE_FILES_HEADER, pszFileName, &uiAt, &iWhere, &szBanner, pszWhyNot))
	{
		szBanner.Kill();
		return false;
	}

	//The definition as its own file writes it (AppendDefinition writes from the declaration, if there is one).
	memcpy(&sWritten, psFunction, sizeof(SIDEFunction));
	sWritten.bDeclaration = false;
	szBody.Init();
	szOutside.Init();
	szDefinition.Init();
	AppendIDERangeText(szText, &psDefinition->sBody, &szBody);
	AppendBodyOutside(szBody.Text(), &szOutside);
	if (iWhere != IDE_PLACE_BEFORE)
	{
		szDefinition.Append(((uiAt > 0) && (szHeaderText[uiAt - 1] != '\n')) ? "\n\n\n" : "\n\n");
	}
	AppendDefinition(&sWritten, szText, szBanner.Text(), "inline ", NULL, szOutside.Text(), &szDefinition, IsInNamespaceAt(pszFileName->Text(), szHeaderText, uiAt));
	if (iWhere == IDE_PLACE_BEFORE)
	{
		szDefinition.Append("\n\n");
	}
	pcEdits->GetEdits(pszFileName->Text())->Insert(uiAt, szDefinition.Text());

	FindIDERangeOffsets(szText, &psDefinition->sAll, &uiStart, &uiEnd);
	ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);
	pcEdits->GetEdits(psDefinition->szFileName.Text())->Replace(uiStart, uiEnd, "");
	szDefinition.Kill();
	szOutside.Kill();
	szBody.Kill();
	szBanner.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A function defined in its class is left declared there, its body and a
// constructor's initialisers gone from it, and defined outside it with
// them (PutDefinition).  False (the status line says why) if it isn't
// defined in its class or has nowhere to go.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::MoveDefinitionOut(void)
{
	SIDEFunction		sFunction;
	CIDEFileEdits		cEdits;
	SIDESignatureSite*	psDefinition;
	SCPPSyntaxRange		sRange;
	CChars				szFileName;
	CChars				szBody;
	CChars				szOutside;
	CChars				szInitialisers;
	CChars				szMessage;
	const char*			szWhyNot;
	const char*			szText;
	size				uiAt;
	bool				bResult;

	sFunction.Init();
	bResult = ReadFunction(&sFunction, "move the definition");
	if (bResult)
	{
		psDefinition = &sFunction.sDefinition;
		szWhyNot = NULL;
		cEdits.Init(mpcContent);
		szFileName.Init();
		if (sFunction.bDefinition && !psDefinition->bInClass && (!sFunction.bDeclaration || !sFunction.sDeclaration.bInClass) && IsSourceHeaderFile(psDefinition->szFileName.Text()))
		{
			//A function outside any class, defined in a header: to the header's source file.
			bResult = MoveFunctionToSource(&sFunction, &cEdits, &szFileName, &szWhyNot);
			if (bResult)
			{
				if (!cEdits.Apply())
				{
					Refuse("move the definition", &sFunction, IDE_EDITS_OVERLAP);
					bResult = false;
				}
				else
				{
					szMessage.Init("Moved ");
					szMessage.Append(sFunction.szName);
					szMessage.Append("'s definition out of its header, to ");
					szMessage.Append(FindPathFileName(szFileName.Text()));
					szMessage.Append(".");
					mpcContent->ShowStatus(szMessage.Text());
					szMessage.Kill();
				}
			}
			else
			{
				Refuse("move the definition", &sFunction, szWhyNot);
			}
			szFileName.Kill();
			cEdits.Kill();
			mcUnits.Clear();
			sFunction.Kill();
			return bResult;
		}
		if (!sFunction.bDefinition || !psDefinition->bInClass)
		{
			szWhyNot = "it isn't defined in its class";
		}
		szBody.Init();
		szOutside.Init();
		szInitialisers.Init();
		szText = szWhyNot ? NULL : cEdits.GetText(psDefinition->szFileName.Text());
		if (!szWhyNot && !szText)
		{
			szWhyNot = "its file couldn't be opened";
		}
		if (!szWhyNot && IsWrittenBeforeName(psDefinition, szText, "friend"))
		{
			//A hidden friend isn't the class's member: outside, CFoo::operator== would be (CleanupPlan3 R12).
			szWhyNot = "it is a friend, not a member of the class";
		}
		if (!szWhyNot)
		{
			AppendIDERangeText(szText, &psDefinition->sBody, &szBody);
			AppendBodyOutside(szBody.Text(), &szOutside);
			sRange = psDefinition->sBody;
			sRange.iLine = psDefinition->sAfter.iEndLine;
			sRange.iColumn = psDefinition->sAfter.iEndColumn;
			sRange.iEndLine = psDefinition->sBody.iLine;
			sRange.iEndColumn = psDefinition->sBody.iColumn;
			AppendIDERangeText(szText, &sRange, &szInitialisers);
			szInitialisers.StripWhitespace(true);
		}
		uiAt = 0;
		bResult = !szWhyNot && PutDefinition(&sFunction, &cEdits, IDE_FILES_ANY, NULL, szInitialisers.Text(), szOutside.Text(), &szFileName, &uiAt, &szWhyNot);
		if (bResult)
		{
			//In the class: what follows its parameters stays, and a ; is where its initialisers and body were.
			cEdits.GetEdits(psDefinition->szFileName.Text())->Replace(FindIDETextOffset(szText, psDefinition->sAfter.iEndLine, psDefinition->sAfter.iEndColumn), FindIDETextOffset(szText, psDefinition->sBody.iEndLine, psDefinition->sBody.iEndColumn), ";");
			if (!cEdits.Apply())
			{
				Refuse("move the definition", &sFunction, IDE_EDITS_OVERLAP);
				bResult = false;
			}
			else
			{
				szMessage.Init("Moved ");
				szMessage.Append(sFunction.szName);
				szMessage.Append("'s definition out of its class, to ");
				szMessage.Append(FindPathFileName(szFileName.Text()));
				szMessage.Append(".");
				mpcContent->ShowStatus(szMessage.Text());
				szMessage.Kill();
			}
		}
		else
		{
			Refuse("move the definition", &sFunction, szWhyNot);
		}
		szInitialisers.Kill();
		szOutside.Kill();
		szBody.Kill();
		szFileName.Kill();
		cEdits.Kill();
	}
	mcUnits.Clear();
	sFunction.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A function declared in its class and defined outside it is defined in
// the class: its declaration's ; becomes its body (AppendBodyInClass)
// after a constructor's initialisers, its parameters take the names the
// definition gave them (the body uses those), and the definition
// outside is taken out with the comment over it.  False (the status line
// says why) if it isn't declared in a class and defined outside it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDefinitions::MoveDefinitionIn(void)
{
	SIDEFunction			sFunction;
	CIDEFileEdits			cEdits;
	SIDESignatureSite*		psDeclaration;
	SIDESignatureSite*		psDefinition;
	SIDEWrittenParameter*	psDeclared;
	SIDEWrittenParameter*	psDefined;
	SCPPSyntaxRange			sRange;
	CChars					szBody;
	CChars					szOutside;
	CChars					szInClass;
	CChars					szInitialisers;
	CChars					szIndent;
	CChars					szName;
	CChars					szMessage;
	const char*				szWhyNot;
	const char*				szText;
	const char*				szDefinitionText;
	size					uiStart;
	size					uiEnd;
	size					uiLineStart;
	size					i;
	bool					bResult;

	sFunction.Init();
	bResult = ReadFunction(&sFunction, "move the definition");
	if (bResult)
	{
		psDeclaration = &sFunction.sDeclaration;
		psDefinition = &sFunction.sDefinition;
		szWhyNot = NULL;
		if (sFunction.bDeclaration && sFunction.bDefinition && !psDeclaration->bInClass && !psDefinition->bInClass && IsSourceHeaderFile(psDeclaration->szFileName.Text()) &&
			!IsSourceHeaderFile(psDefinition->szFileName.Text()))
		{
			//A function outside any class, declared in a header and defined in a source file: into the header, inline.
			cEdits.Init(mpcContent);
			szName.Init();
			bResult = MoveFunctionToHeader(&sFunction, &cEdits, &szName, &szWhyNot);
			if (bResult)
			{
				if (!cEdits.Apply())
				{
					Refuse("move the definition", &sFunction, IDE_EDITS_OVERLAP);
					bResult = false;
				}
				else
				{
					szMessage.Init("Moved ");
					szMessage.Append(sFunction.szName);
					szMessage.Append("'s definition into its header, ");
					szMessage.Append(FindPathFileName(szName.Text()));
					szMessage.Append(", from ");
					szMessage.Append(FindPathFileName(psDefinition->szFileName.Text()));
					szMessage.Append(".");
					mpcContent->ShowStatus(szMessage.Text());
					szMessage.Kill();
				}
			}
			else
			{
				Refuse("move the definition", &sFunction, szWhyNot);
			}
			szName.Kill();
			cEdits.Kill();
			mcUnits.Clear();
			sFunction.Kill();
			return bResult;
		}
		if (!sFunction.bDeclaration || !psDeclaration->bInClass)
		{
			szWhyNot = (sFunction.bDefinition && psDefinition->bInClass) ? "it is defined in its class already" : "it isn't declared in a class";
		}
		else if (!sFunction.bDefinition)
		{
			szWhyNot = "it has no definition";
		}
		else if (psDeclaration->bPure)
		{
			//A pure virtual with a definition: defined in the class it would lose its = 0, and the class would stop
			//being abstract (CleanupPlan3 R12).
			szWhyNot = "it is pure virtual: a definition in the class can't say so";
		}
		cEdits.Init(mpcContent);
		szText = szWhyNot ? NULL : cEdits.GetText(psDeclaration->szFileName.Text());
		szDefinitionText = szWhyNot ? NULL : cEdits.GetText(psDefinition->szFileName.Text());
		if (!szWhyNot && (!szText || !szDefinitionText))
		{
			szWhyNot = "a file couldn't be opened";
		}
		if (!szWhyNot)
		{
			szBody.Init();
			szOutside.Init();
			szInClass.Init();
			szInitialisers.Init();
			szIndent.Init();
			AppendIDERangeText(szDefinitionText, &psDefinition->sBody, &szBody);
			AppendBodyOutside(szBody.Text(), &szOutside);
			sRange = psDefinition->sBody;
			sRange.iLine = psDefinition->sAfter.iEndLine;
			sRange.iColumn = psDefinition->sAfter.iEndColumn;
			sRange.iEndLine = psDefinition->sBody.iLine;
			sRange.iEndColumn = psDefinition->sBody.iColumn;
			AppendIDERangeText(szDefinitionText, &sRange, &szInitialisers);
			szInitialisers.StripWhitespace(true);

			uiLineStart = FindIDETextOffset(szText, psDeclaration->sAll.iLine, 0);
			i = SkipSourceBlanks(szText, uiLineStart);
			szIndent.AppendSubString(szText, uiLineStart, i);
			if (!szInitialisers.Empty())
			{
				szInClass.Append(' ')->Append(szInitialisers);
			}
			AppendBodyInClass(szOutside.Text(), szIndent.Text(), &szInClass);

			//The declaration's ; (and nothing else: it isn't pure) becomes the body.
			uiStart = FindIDETextOffset(szText, psDeclaration->sAfter.iEndLine, psDeclaration->sAfter.iEndColumn);
			uiEnd = FindIDETextOffset(szText, psDeclaration->sAll.iEndLine, psDeclaration->sAll.iEndColumn);
			uiEnd = SkipSourceBlanks(szText, uiEnd);
			if (szText[uiEnd] == ';')
			{
				uiEnd++;
			}
			cEdits.GetEdits(psDeclaration->szFileName.Text())->Replace(uiStart, uiEnd, szInClass.Text());

			//Its parameters are named as the definition names them.
			for (i = 0; (i < psDeclaration->asParameters.NumElements()) && (i < psDefinition->asParameters.NumElements()); i++)
			{
				psDeclared = psDeclaration->asParameters.Get(i);
				psDefined = psDefinition->asParameters.Get(i);
				if (!psDefined->bName)
				{
					continue;
				}
				szName.Init();
				AppendIDERangeText(szDefinitionText, &psDefined->sName, &szName);
				FindIDERangeOffsets(szText, &psDeclared->sName, &uiStart, &uiEnd);
				if ((uiEnd - uiStart != szName.Length()) || (strncmp(&szText[uiStart], szName.Text(), szName.Length()) != 0))
				{
					if (!psDeclared->bName)
					{
						szName.Insert(0, ' ');
					}
					cEdits.GetEdits(psDeclaration->szFileName.Text())->Replace(uiStart, uiEnd, szName.Text());
				}
				szName.Kill();
			}

			//The definition outside goes, with the comment over it.
			FindIDERangeOffsets(szDefinitionText, &psDefinition->sAll, &uiStart, &uiEnd);
			ExtendIDEDeletion(szDefinitionText, &uiStart, &uiEnd, true);
			cEdits.GetEdits(psDefinition->szFileName.Text())->Replace(uiStart, uiEnd, "");
			if (!cEdits.Apply())
			{
				Refuse("move the definition", &sFunction, IDE_EDITS_OVERLAP);
				bResult = false;
			}
			else
			{
				szMessage.Init("Moved ");
				szMessage.Append(sFunction.szName);
				szMessage.Append("'s definition into its class, from ");
				szMessage.Append(FindPathFileName(psDefinition->szFileName.Text()));
				szMessage.Append(".");
				mpcContent->ShowStatus(szMessage.Text());
				szMessage.Kill();
			}
			szIndent.Kill();
			szInitialisers.Kill();
			szInClass.Kill();
			szOutside.Kill();
			szBody.Kill();
		}
		else
		{
			Refuse("move the definition", &sFunction, szWhyNot);
			bResult = false;
		}
		cEdits.Kill();
	}
	mcUnits.Clear();
	sFunction.Kill();
	return bResult;
}
