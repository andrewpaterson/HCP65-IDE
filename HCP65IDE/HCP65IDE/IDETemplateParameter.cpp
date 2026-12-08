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
#include "BaseLib/StringHelper.h"
#include "BaseLib/PointerFunctions.h"
#include "CppCompilerLib/CPPSyntaxes.h"
#include "IDEContent.h"
#include "IDERename.h"
#include "IDESafeDelete.h"
#include "IDEMemberQualifier.h"
#include "IDEMoveNamespace.h"
#include "IDETemplateParameter.h"
#include "IDEContextActions.h"


//The language's own types that can be a parameter: one word, written by itself.
static const char*	gaszIDEOwnTypes[] = { "int", "char", "float", "double", "bool", "long", "short" };
static const char*	gaszIDETypeWords[] = { "unsigned", "signed", "long", "short", "int", "char", "double" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDETemplateExtraction::Init(void)
{
	bPossible = false;
	szWhyNot.Init();
	szType.Init();
	szTypeKey.Init();
	sSignature.Init();
	szSuggested.Init();
	bDeduced = false;
	bClass = false;
	szClassKey.Init();
	szClassFile.Init();
	memset(&sClass, 0, sizeof(SCPPSyntaxRange));
	szSuggestedClass.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDETemplateExtraction::Kill(void)
{
	szSuggestedClass.Kill();
	szClassFile.Kill();
	szClassKey.Kill();
	szSuggested.Kill();
	sSignature.Kill();
	szTypeKey.Kill();
	szType.Kill();
	szWhyNot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpDialog);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ's nearest is Extract Type Parameter... no: it has none for a
// method's.  No key.
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("Refactor.ExtractTemplateParameter", "Extract Template Parameter...", "", Ptr<CImageCel>(), this, &CIDETemplateParameter::ShowExtract)->SetEnabledCheck(this, &CIDETemplateParameter::CanExtract);
	pCommands->AddPosted("Refactor.RemoveTemplateParameter", "Remove Template Parameter", "", Ptr<CImageCel>(), this, &CIDETemplateParameter::RemoveQueued)->SetEnabledCheck(this, &CIDETemplateParameter::CanExtract);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::AddEditorItems(Ptr<CMenuContainer> pRefactor)
{
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.ExtractTemplateParameter"));
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.RemoveTemplateParameter"));
}


//////////////////////////////////////////////////////////////////////////
//
// Show Context Actions: a type where it is used can be made a template
// parameter, and a template's parameter taken away.
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::AddContextActions(SIDECaretContext* psContext)
{
	if (psContext->bType)
	{
		psContext->Offer("Refactor.ExtractTemplateParameter");
	}
	if (psContext->bSymbol && ((psContext->uiKind == CPPSK_TypeParameter) || (psContext->uiKind == CPPSK_ValueParameter)))
	{
		psContext->Offer("Refactor.RemoveTemplateParameter");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The editor has a C++ file: what the caret is on is found when asked.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::CanExtract(void)
{
	ESourceFileKind	eType;

	if (!HasActiveTab())
	{
		return false;
	}
	eType = FindSourceFileKind(mpcContent->GetDocuments()->GetActiveTab()->GetFileName());
	return (eType == SFK_CPP) || (eType == SFK_Header);
}


void CIDETemplateParameter::RemoveQueued(void) { RemoveParameter(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::Refuse(SIDETemplateExtraction* psDest, const char* szWhyNot)
{
	if (psDest->bPossible)
	{
		psDest->bPossible = false;
		psDest->szWhyNot.Set(szWhyNot);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What a place FindTypePlaces gives is: whether typename goes before it,
// and how long the type's name is there with its qualifier.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDETypenamePlace(int iForm)
{
	return (iForm & 1) != 0;
}


static size GetIDETypePlaceLength(SIDETemplateExtraction* psExtraction, int iForm)
{
	return psExtraction->szType.Length() + (size)(iForm >> 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a range of a file names the type, in the file's text and in
// order, from the namespaces it is written with ("Geometry::CPoint");
// with each, its form: whether typename must go before it there (a type
// of its own is named through it: "CGauge::SMark" is "typename M::SMark")
// and its qualifier's length (IsIDETypenamePlace, GetIDETypePlaceLength).
// A type of the solution's is found by the index; one of the language's
// own by its word, where it is the whole of a type ("int", not "unsigned
// int").
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::FindTypePlaces(SIDETemplateExtraction* psExtraction, CIDERefactorUnit* pcUnit, const char* szFileName, const char* szText, SCPPSyntaxRange* psRange, CArrayInt* paiStarts, CArrayInt* paiTypenames)
{
	CIDECodeModel*		pcModel;
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	SCPPSyntaxRange		sToken;
	CChars				szKey;
	size				i;
	size				j;
	size				k;
	int32				iToken;
	int32				iFirst;
	int32				iLast;
	int					iStart;
	int					iTypename;
	int32				iQualifier;
	size				uiName;
	size				uiPlace;
	uint8				uiKind;
	bool				bPart;

	pcModel = mpcContent->GetCodeModel();
	if (!psExtraction->szTypeKey.Empty())
	{
		asLocations.Init();
		pcModel->GetSymbolLocations(psExtraction->szTypeKey.Text(), &asLocations, &uiKind);
		for (i = 0; i < asLocations.NumElements(); i++)
		{
			psLocation = asLocations.Get(i);
			if ((psLocation->uiRole != CPPIR_Reference) || (StringInsensitiveCompare(psLocation->szFileName.Text(), szFileName) != 0) ||
				ComesBeforeIDEPlace(psLocation->iLine, psLocation->iColumn, psRange->iLine, psRange->iColumn) ||
				!ComesBeforeIDEPlace(psLocation->iLine, psLocation->iColumn, psRange->iEndLine, psRange->iEndColumn))
			{
				continue;
			}
			iToken = pcUnit->FindTokenAt(psLocation->iLine, psLocation->iColumn);
			iTypename = 0;
			szKey.Init();
			if ((iToken != -1) && pcUnit->IsToken(iToken + 1, "::") && pcUnit->GetTokensRange(iToken + 2, iToken + 2, &sToken) &&
				pcModel->GetSymbolAt(szFileName, sToken.iLine, sToken.iColumn, &szKey, &uiKind) && ((uiKind == CPPSK_Class) || (uiKind == CPPSK_Enum) || (uiKind == CPPSK_Typedef)))
			{
				iTypename = 1;
			}
			szKey.Kill();
			uiName = FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn);
			uiPlace = uiName;
			iQualifier = (iToken != -1) ? mpcContent->GetMoveNamespace()->FindQualifier(pcUnit, iToken) : -1;
			if ((iQualifier >= 0) && (iQualifier < iToken) && pcUnit->GetTokensRange(iQualifier, iQualifier, &sToken))
			{
				uiPlace = FindIDETextOffset(szText, sToken.iLine, sToken.iColumn);
			}
			paiStarts->Add((int)uiPlace);
			paiTypenames->Add(iTypename | (int)((uiName - uiPlace) << 1));
		}
		KillIDELocations(&asLocations);
	}
	else if (pcUnit->FindTokensIn(psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn, &iFirst, &iLast))
	{
		for (iToken = iFirst; iToken <= iLast; iToken++)
		{
			if (!pcUnit->IsToken(iToken, psExtraction->szType.Text()) || !pcUnit->GetTokensRange(iToken, iToken, &sToken))
			{
				continue;
			}
			bPart = false;
			for (k = 0; k < sizeof(gaszIDETypeWords) / sizeof(char*); k++)
			{
				bPart |= pcUnit->IsToken(iToken - 1, gaszIDETypeWords[k]) || pcUnit->IsToken(iToken + 1, gaszIDETypeWords[k]);
			}
			if (!bPart)
			{
				paiStarts->Add((int)FindIDETextOffset(szText, sToken.iLine, sToken.iColumn));
				paiTypenames->Add(0);
			}
		}
	}

	//In the text's order.
	for (i = 1; i < paiStarts->NumElements(); i++)
	{
		iStart = paiStarts->GetValue(i);
		iTypename = paiTypenames->GetValue(i);
		for (j = i; (j > 0) && (paiStarts->GetValue(j - 1) > iStart); j--)
		{
			paiStarts->SetValue(j, paiStarts->GetValue(j - 1));
			paiTypenames->SetValue(j, paiTypenames->GetValue(j - 1));
		}
		paiStarts->SetValue(j, iStart);
		paiTypenames->SetValue(j, iTypename);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A piece of a text with the type made the parameter szName at each of
// its places in the piece, added to pszDest.
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::AppendReplaced(SIDETemplateExtraction* psExtraction, const char* szName, const char* szText, size uiStart, size uiEnd, CArrayInt* paiStarts, CArrayInt* paiTypenames, CChars* pszDest)
{
	size	uiAt;
	size	uiPlace;
	size	i;

	uiAt = uiStart;
	for (i = 0; i < paiStarts->NumElements(); i++)
	{
		uiPlace = (size)paiStarts->GetValue(i);
		if ((uiPlace < uiAt) || (uiPlace >= uiEnd))
		{
			continue;
		}
		pszDest->AppendSubString(szText, uiAt, uiPlace);
		pszDest->Append(IsIDETypenamePlace(paiTypenames->GetValue(i)) ? "typename " : "")->Append(szName);
		uiAt = uiPlace + GetIDETypePlaceLength(psExtraction, paiTypenames->GetValue(i));
	}
	pszDest->AppendSubString(szText, uiAt, uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function is named somewhere other than in a call or a
// using-declaration (which names a function template as well).
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::HasOtherUse(SIDESignature* psSignature)
{
	CIDEFileEdits	cFiles;
	size			uiStart;
	size			uiEnd;
	size			i;
	bool			bOther;

	cFiles.Init(mpcContent);
	bOther = false;
	for (i = 0; !bOther && (i < psSignature->asOtherUses.NumElements()); i++)
	{
		bOther = !mpcContent->GetMoveNamespace()->FindUsingDeclaration(psSignature->asOtherUses.Get(i), &cFiles, &uiStart, &uiEnd);
	}
	cFiles.Kill();
	return bOther;
}


//////////////////////////////////////////////////////////////////////////
//
// What Extract Template Parameter would work on: the type the caret is
// on and the function it is named in, with why it can't be if it can't.
// False if the caret isn't on a type in a function.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::FindExtraction(SIDETemplateExtraction* psDest)
{
	CIDECodeModel*					pcModel;
	CIDERefactorUnit				cUnit;
	Ptr<CTextArea>					pEditor;
	CArrayInt						aiStarts;
	CArrayInt						aiTypenames;
	SIDESignatureSite*				psSite;
	CCPPSyntax*						pcNode;
	CCPPSyntax*						pcWalk;
	CCPPSyntaxDeclarator*			pcDeclarator;
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	CCPPSyntaxName*					pcName;
	SCPPSyntaxRange					sRange;
	CChars							szScope;
	CChars							szClassName;
	CTextFile						cFile;
	const char*						szFileName;
	const char*						szText;
	size							uiLength;
	size							uiStart;
	size							uiEnd;
	size							uiLine;
	size							i;
	int								iLine;
	int								iColumn;
	int32							iToken;
	uint8							uiKind;
	bool							bFound;

	if (!CanExtract())
	{
		return false;
	}
	pcModel = mpcContent->GetCodeModel();
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	szFileName = mpcContent->GetDocuments()->GetActiveTab()->GetFileName();
	pEditor = mpcContent->GetDocuments()->GetEditor();
	szText = pEditor->GetText();
	if (!pEditor->GetSelection(&uiStart, &uiEnd))
	{
		uiStart = pEditor->GetCaretPosition();
	}
	FindIDEWordAt(szText, uiStart, &uiStart, &uiEnd);
	psDest->szType.AppendSubString(szText, uiStart, uiEnd);
	uiLine = pEditor->FindLine(uiStart);
	iLine = (int)uiLine;
	iColumn = (int)(uiStart - pEditor->GetLineStart(uiLine));

	//A type of the solution's, or one of the language's own.
	bFound = pcModel->GetSymbolAt(szFileName, iLine, iColumn, &psDest->szTypeKey, &uiKind) && ((uiKind == CPPSK_Class) || (uiKind == CPPSK_Enum) || (uiKind == CPPSK_Typedef));
	if (!bFound)
	{
		psDest->szTypeKey.Clear();
		for (i = 0; i < sizeof(gaszIDEOwnTypes) / sizeof(char*); i++)
		{
			bFound |= psDest->szType.Equals(gaszIDEOwnTypes[i]);
		}
	}
	if (!bFound)
	{
		return false;
	}

	//The function it is named in: its definition, or a declaration of it.
	cUnit.Init();
	bFound = false;
	if (cUnit.Parse(pcModel, &mpcContent->GetDocuments(), szFileName, false))
	{
		iToken = cUnit.FindTokenAt(iLine, iColumn);
		pcNode = (iToken != -1) ? cUnit.FindNodeOfTokens(iToken, iToken) : NULL;
		pcDeclarator = NULL;
		pcWalk = cUnit.FindAncestor(pcNode, CPPS_FunctionDefinition);
		if (pcWalk)
		{
			pcDeclarator = ((CCPPSyntaxFunctionDefinition*)pcWalk)->mpcDeclarator;
		}
		for (pcWalk = pcNode; pcWalk && !pcDeclarator; pcWalk = pcWalk->mpcParent)
		{
			if ((pcWalk->GetKind() == CPPS_Declarator) && ((CCPPSyntaxDeclarator*)pcWalk)->IsFunction())
			{
				pcDeclarator = (CCPPSyntaxDeclarator*)pcWalk;
			}
			else if (pcWalk->GetKind() == CPPS_SimpleDeclaration)
			{
				pcDeclaration = (CCPPSyntaxSimpleDeclaration*)pcWalk;
				if ((pcDeclaration->macpDeclarators.NumElements() == 1) && (pcDeclaration->macpDeclarators.GetPtr(0)->GetKind() == CPPS_InitDeclarator) &&
					((CCPPSyntaxInitDeclarator*)pcDeclaration->macpDeclarators.GetPtr(0))->mpcDeclarator && ((CCPPSyntaxInitDeclarator*)pcDeclaration->macpDeclarators.GetPtr(0))->mpcDeclarator->IsFunction())
				{
					pcDeclarator = ((CCPPSyntaxInitDeclarator*)pcDeclaration->macpDeclarators.GetPtr(0))->mpcDeclarator;
				}
				break;
			}
		}
		pcName = pcDeclarator ? pcDeclarator->GetName() : NULL;
		bFound = pcName && pcName->GetLast() && cUnit.GetTokensRange(pcName->GetLast()->miFirstToken, pcName->GetLast()->miFirstToken, &sRange) &&
				 mpcContent->GetSignatures()->FindSignature(&psDest->sSignature, szFileName, sRange.iLine, sRange.iColumn);
		if (!bFound && !pcDeclarator)
		{
			//Not in a function: in a class, then, which is what becomes a template.
			FindClass(psDest, &cUnit, pcNode, szFileName);
		}
	}
	cUnit.Kill();
	if (psDest->bClass)
	{
		psDest->szSuggested.Set("M");
		return true;
	}
	if (!bFound)
	{
		return false;
	}

	psDest->bPossible = true;
	szScope.Init();
	szClassName.Init();
	GetIDESymbolScope(psDest->sSignature.szKey.Text(), &szScope);
	GetIDESymbolName(szScope.Text(), &szClassName);
	if (!psDest->sSignature.bChangeable)
	{
		Refuse(psDest, psDest->sSignature.szWhyNot.Text());
	}
	else if ((psDest->sSignature.uiOverrides > 0) || (psDest->sSignature.uiFamily > 0) || mpcContent->GetMemberQualifier()->IsDeclaredWith(psDest->sSignature.szKey.Text(), "virtual"))
	{
		Refuse(psDest, "its function is virtual, or a template's body calls it with other classes' functions: a virtual function can't be a template");
	}
	else if (HasOtherUse(&psDest->sSignature))
	{
		Refuse(psDest, "its function is named without being called");
	}
	else if (!szScope.Empty() && (psDest->sSignature.szOldName.Equals(szClassName.Text()) || psDest->sSignature.szOldName.StartsWith("~")))
	{
		Refuse(psDest, "a constructor or a destructor can't be a template here");
	}
	szClassName.Kill();
	szScope.Kill();
	for (i = 0; psDest->bPossible && (i < psDest->sSignature.apsSites.NumElements()); i++)
	{
		psSite = psDest->sSignature.apsSites.GetPtr(i);
		if (!psSite->szOwnTemplate.Empty() || !psSite->szClassTemplate.Empty())
		{
			Refuse(psDest, "its function is a template already, or a class template's");
		}
	}

	//Whether a call's arguments say what the type is: it is in the first declaration's parameters.
	if (psDest->bPossible)
	{
		psSite = psDest->sSignature.apsSites.GetPtr(0);
		cUnit.Init();
		aiStarts.Init();
		aiTypenames.Init();
		cFile.Init();
		if (mpcContent->GetDocuments()->GetFileText(psSite->szFileName.Text(), &cFile, &szText, &uiLength) && cUnit.Parse(pcModel, &mpcContent->GetDocuments(), psSite->szFileName.Text(), false))
		{
			FindTypePlaces(psDest, &cUnit, psSite->szFileName.Text(), szText, &psSite->sParameters, &aiStarts, &aiTypenames);
		}
		psDest->bDeduced = aiStarts.NumElements() > 0;
		cFile.Kill();
		aiTypenames.Kill();
		aiStarts.Kill();
		cUnit.Kill();
	}
	psDest->szSuggested.Set("M");
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Why the parameter can't be named szName, NULL if it can: it must be a
// name, and one the function doesn't write already.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDETemplateParameter::GetProblem(SIDETemplateExtraction* psExtraction, const char* szName)
{
	CIDEFileEdits		cFiles;
	SIDESignatureSite*	psSite;
	CChars				szSite;
	const char*			szFound;
	const char*			szProblem;
	const char*			szText;
	size				uiLength;
	size				i;

	if (!IsIDEName(szName))
	{
		return "The parameter's name isn't a name.";
	}
	uiLength = strlen(szName);
	szProblem = NULL;
	cFiles.Init(mpcContent);
	for (i = 0; (i < psExtraction->sSignature.apsSites.NumElements()) && !szProblem; i++)
	{
		psSite = psExtraction->sSignature.apsSites.GetPtr(i);
		szText = cFiles.GetText(psSite->szFileName.Text());
		if (!szText)
		{
			continue;
		}
		szSite.Init();
		AppendIDERangeText(szText, &psSite->sAll, &szSite);
		for (szFound = strstr(szSite.Text(), szName); szFound && !szProblem; szFound = strstr(szFound + 1, szName))
		{
			if (((szFound == szSite.Text()) || !IsSourceNameChar(szFound[-1])) && !IsSourceNameChar(szFound[uiLength]))
			{
				szProblem = "The function has something of the parameter's name already.";
			}
		}
		szSite.Kill();
	}
	cFiles.Kill();
	return szProblem;
}


//Where Extract Template Parameter's function goes: its definition moves from a source file to the header that
//declares it, as the template it is made.
struct SIDETemplateMove
{
	SIDESignatureSite*	psDefinition;		//The definition, NULL if there is none.
	SIDESignatureSite*	psHeader;			//The first declaration in a header, NULL if none.
	bool				bMove;				//The definition is in a source file and goes to psHeader.
	bool				bInBlocks;			//It goes after the outermost block of its namespace there, as psHeader is in one.
	CChars				szTemplate;			//"template<class M>\n".
	CChars				szScope;			//The function's class or namespace.
	CChars				szMoved;			//The definition, its type made the parameter.
	CChars				szBanner;			//The banner over the definition, which goes with it.
	SIDENamespaceSite	sHeaderSite;
	SIDENamespaceSite	sDefinitionSite;

	void	Init(const char* szName, const char* szKey);
	void	Kill(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDETemplateMove::Init(const char* szName, const char* szKey)
{
	psDefinition = NULL;
	psHeader = NULL;
	bMove = false;
	bInBlocks = false;
	szTemplate.Init("template<class ");
	szTemplate.Append(szName)->Append(">\n");
	szScope.Init();
	GetIDESymbolScope(szKey, &szScope);
	szMoved.Init();
	szBanner.Init();
	sHeaderSite.Init();
	sDefinitionSite.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDETemplateMove::Kill(void)
{
	sDefinitionSite.Kill();
	sHeaderSite.Kill();
	szBanner.Kill();
	szMoved.Kill();
	szScope.Kill();
	szTemplate.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The function made a template with the type its parameter szName, as
// one undo.  A definition in a source file goes to the header that
// declares the function.  The files changed are checked as they would be
// first.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::Extract(SIDETemplateExtraction* psExtraction, const char* szName, CChars* pszStatus)
{
	CIDEFileEdits		cFiles;
	SIDETemplateMove	sMove;
	SIDESignatureSite*	psSite;
	size				uiCalls;
	size				i;
	bool				bResult;

	if (!psExtraction->bPossible || GetProblem(psExtraction, szName))
	{
		return false;
	}
	cFiles.Init(mpcContent);
	sMove.Init(szName, psExtraction->sSignature.szKey.Text());
	FindTemplateMove(psExtraction, &cFiles, &sMove);
	bResult = !sMove.bMove || TakeDefinition(psExtraction, szName, &cFiles, &sMove);
	for (i = 0; bResult && (i < psExtraction->sSignature.apsSites.NumElements()); i++)
	{
		psSite = psExtraction->sSignature.apsSites.GetPtr(i);
		if (!sMove.bMove || (psSite != sMove.psDefinition))
		{
			bResult = MakeSiteTemplate(psExtraction, szName, psSite, &cFiles, &sMove);
		}
	}
	if (bResult && sMove.bMove && sMove.psHeader->bInClass)
	{
		bResult = PlaceAfterClass(&cFiles, &sMove);
	}
	if (bResult && sMove.bInBlocks)
	{
		PlaceAfterBlocks(&cFiles, &sMove);
	}
	uiCalls = (bResult && !psExtraction->bDeduced) ? NameCallsType(psExtraction, &cFiles) : 0;

	bResult = ShowExtractStatus(psExtraction, szName, &cFiles, bResult, &sMove, uiCalls, pszStatus);
	sMove.Kill();
	cFiles.Kill();
	mpcContent->GetMoveNamespace()->KillUnits();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function's definition moves: when it is in a source file
// and a header declares it, it goes there, and after the outermost block
// of its namespace in that header if the declaration is in one.
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::FindTemplateMove(SIDETemplateExtraction* psExtraction, CIDEFileEdits* pcFiles, SIDETemplateMove* psMove)
{
	SIDESignatureSite*	psSite;
	CChars				szWhyNot;
	size				i;

	for (i = 0; i < psExtraction->sSignature.apsSites.NumElements(); i++)
	{
		psSite = psExtraction->sSignature.apsSites.GetPtr(i);
		if (psSite->bBody)
		{
			psMove->psDefinition = psSite;
		}
		else if (!psMove->psHeader && (FindSourceFileKind(psSite->szFileName.Text()) == SFK_Header))
		{
			psMove->psHeader = psSite;
		}
	}
	psMove->bMove = psMove->psDefinition && psMove->psHeader && (FindSourceFileKind(psMove->psDefinition->szFileName.Text()) != SFK_Header);

	szWhyNot.Init();
	psMove->bInBlocks = psMove->bMove && !psMove->psHeader->bInClass && !psMove->szScope.Empty() && mpcContent->GetMoveNamespace()->IsNamespace(psMove->szScope.Text()) &&
						mpcContent->GetMoveNamespace()->FindSite(psMove->psHeader->szFileName.Text(), psMove->psHeader->sAll.iLine, psMove->psHeader->sAll.iColumn, false, pcFiles, &psMove->sHeaderSite, &szWhyNot) &&
						!psMove->sHeaderSite.bQualified && (psMove->sHeaderSite.asBlocks.NumElements() > 0) &&
						mpcContent->GetMoveNamespace()->FindSite(psMove->psDefinition->szFileName.Text(), psMove->psDefinition->sAll.iLine, psMove->psDefinition->sAll.iColumn, false, pcFiles, &psMove->sDefinitionSite, &szWhyNot);
	szWhyNot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The definition that moves taken out of its source file: its text, with
// the type made the parameter, kept in szMoved, and the banner over it
// in szBanner.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::TakeDefinition(SIDETemplateExtraction* psExtraction, const char* szName, CIDEFileEdits* pcFiles, SIDETemplateMove* psMove)
{
	CIDERefactorUnit	cUnit;
	CArrayInt			aiStarts;
	CArrayInt			aiTypenames;
	SIDESignatureSite*	psDefinition;
	const char*			szText;
	size				uiStart;
	size				uiEnd;
	size				uiAllStart;
	size				uiAllEnd;
	bool				bResult;

	psDefinition = psMove->psDefinition;
	szText = pcFiles->GetText(psDefinition->szFileName.Text());
	cUnit.Init();
	aiStarts.Init();
	aiTypenames.Init();
	bResult = szText && cUnit.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), psDefinition->szFileName.Text(), false);
	if (bResult)
	{
		FindTypePlaces(psExtraction, &cUnit, psDefinition->szFileName.Text(), szText, &psDefinition->sAll, &aiStarts, &aiTypenames);
		FindIDERangeOffsets(szText, &psDefinition->sAll, &uiAllStart, &uiAllEnd);
		AppendReplaced(psExtraction, szName, szText, uiAllStart, uiAllEnd, &aiStarts, &aiTypenames, &psMove->szMoved);
		uiStart = uiAllStart;
		uiEnd = uiAllEnd;
		ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);
		if ((uiStart < uiAllStart) && (szText[uiStart] == '/'))
		{
			//The banner over it goes with it.
			psMove->szBanner.AppendSubString(szText, uiStart, uiAllStart);
		}
		pcFiles->GetEdits(psDefinition->szFileName.Text())->Replace(uiStart, uiEnd, "");
	}
	aiTypenames.Kill();
	aiStarts.Kill();
	cUnit.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A declaration or definition of the function made the template: the
// moved definition put in the header's declaration's place, or
// template<class M> over it, at its own indent, and the type made M.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::MakeSiteTemplate(SIDETemplateExtraction* psExtraction, const char* szName, SIDESignatureSite* psSite, CIDEFileEdits* pcFiles, SIDETemplateMove* psMove)
{
	CIDERefactorUnit	cUnit;
	CArrayInt			aiStarts;
	CArrayInt			aiTypenames;
	CChars				szArgument;
	const char*			szText;
	size				uiAllStart;
	size				uiAllEnd;
	size				uiLine;
	size				j;
	bool				bResult;

	szText = pcFiles->GetText(psSite->szFileName.Text());
	cUnit.Init();
	aiStarts.Init();
	aiTypenames.Init();
	bResult = szText && cUnit.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), psSite->szFileName.Text(), false);
	if (bResult)
	{
		FindTypePlaces(psExtraction, &cUnit, psSite->szFileName.Text(), szText, &psSite->sAll, &aiStarts, &aiTypenames);
		FindIDERangeOffsets(szText, &psSite->sAll, &uiAllStart, &uiAllEnd);
		if (psMove->bMove && (psSite == psMove->psHeader) && !psSite->bInClass && !psMove->bInBlocks)
		{
			//The definition, in the declaration's place, two lines from what is above and below it.
			uiLine = FindIDELineStart(szText, uiAllStart);
			szArgument.Init();
			if ((uiLine >= 1) && !((uiLine >= 2) && (szText[uiLine - 2] == '\n')))
			{
				szArgument.Append("\n\n");
			}
			else if ((uiLine >= 3) && (szText[uiLine - 3] != '\n'))
			{
				szArgument.Append('\n');
			}
			szArgument.Append(psMove->szTemplate)->Append(psMove->szMoved);
			j = SkipIDEBlanksAndReturns(szText, uiAllEnd);
			if ((szText[j] == '\n') && (szText[j + 1] != '\n') && (szText[j + 1] != '\0'))
			{
				szArgument.Append("\n\n");
			}
			else if ((szText[j] == '\n') && (szText[j + 1] == '\n') && (szText[j + 2] != '\n') && (szText[j + 2] != '\0'))
			{
				szArgument.Append('\n');
			}
			pcFiles->GetEdits(psSite->szFileName.Text())->Replace(uiAllStart, uiAllEnd, szArgument.Text());
			szArgument.Kill();
		}
		else
		{
			//template<class M> over it, at its own indent, and the type made M.
			uiLine = FindIDELineStart(szText, uiAllStart);
			szArgument.Init(psMove->szTemplate);
			for (j = uiLine; (j < uiAllStart) && ((szText[j] == '\t') || (szText[j] == ' ')); j++)
			{
				szArgument.Append(szText[j]);
			}
			pcFiles->GetEdits(psSite->szFileName.Text())->Insert(uiAllStart, szArgument.Text());
			szArgument.Kill();
			for (j = 0; j < aiStarts.NumElements(); j++)
			{
				szArgument.Init(IsIDETypenamePlace(aiTypenames.GetValue(j)) ? "typename " : "");
				szArgument.Append(szName);
				pcFiles->GetEdits(psSite->szFileName.Text())->Replace((size)aiStarts.GetValue(j), (size)aiStarts.GetValue(j) + GetIDETypePlaceLength(psExtraction, aiTypenames.GetValue(j)), szArgument.Text());
				szArgument.Kill();
			}
		}
	}
	aiTypenames.Kill();
	aiStarts.Kill();
	cUnit.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A member function's definition moved: after its class, in the class's
// header.  False if the class's definition isn't found there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::PlaceAfterClass(CIDEFileEdits* pcFiles, SIDETemplateMove* psMove)
{
	CIDECodeModel*		pcModel;
	CIDERefactorUnit	cClassUnit;
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	CCPPSyntax*			pcNode;
	SCPPSyntaxRange		sClass;
	CChars				szArgument;
	const char*			szText;
	const char*			szHeader;
	size				uiEnd;
	size				i;
	int32				iToken;
	uint8				uiKind;
	bool				bPlaced;

	pcModel = mpcContent->GetCodeModel();
	szHeader = psMove->psHeader->szFileName.Text();
	szText = pcFiles->GetText(szHeader);
	asLocations.Init();
	pcModel->GetSymbolLocations(psMove->szScope.Text(), &asLocations, &uiKind);
	bPlaced = false;
	cClassUnit.Init();
	for (i = 0; (i < asLocations.NumElements()) && !bPlaced; i++)
	{
		psLocation = asLocations.Get(i);
		if ((psLocation->uiRole != CPPIR_Definition) || (StringInsensitiveCompare(psLocation->szFileName.Text(), szHeader) != 0) ||
			!cClassUnit.Parse(pcModel, &mpcContent->GetDocuments(), psLocation->szFileName.Text(), false))
		{
			continue;
		}
		iToken = cClassUnit.FindTokenAt(psLocation->iLine, psLocation->iColumn);
		pcNode = (iToken != -1) ? cClassUnit.FindAncestor(cClassUnit.FindNodeOfTokens(iToken, iToken), CPPS_SimpleDeclaration) : NULL;
		if (pcNode && cClassUnit.GetRange(pcNode, &sClass))
		{
			uiEnd = FindIDETextOffset(szText, sClass.iEndLine, sClass.iEndColumn);
			uiEnd = FindIDELineEnd(szText, uiEnd);
			szArgument.Init("\n\n");
			szArgument.Append(psMove->szBanner)->Append(psMove->szTemplate)->Append(psMove->szMoved)->Append('\n');
			pcFiles->GetEdits(szHeader)->Insert((szText[uiEnd] == '\n') ? uiEnd + 1 : uiEnd, szArgument.Text());
			szArgument.Kill();
			bPlaced = true;
		}
	}
	cClassUnit.Kill();
	KillIDELocations(&asLocations);
	return bPlaced;
}


//////////////////////////////////////////////////////////////////////////
//
// A function its namespace's block declares: its definition after the
// namespace's outermost block there, in blocks of its own if the source
// file had it in some.
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::PlaceAfterBlocks(CIDEFileEdits* pcFiles, SIDETemplateMove* psMove)
{
	CChars		szArgument;
	CChars		szPiece;
	const char*	szText;
	const char*	szDefinitionText;
	size		uiLine;
	size		uiStrip;
	size		uiEnd;

	szText = pcFiles->GetText(psMove->psHeader->szFileName.Text());
	szArgument.Init("\n\n");
	if (psMove->sDefinitionSite.bQualified || (psMove->sDefinitionSite.asBlocks.NumElements() == 0))
	{
		szArgument.Append(psMove->szBanner)->Append(psMove->szTemplate)->Append(psMove->szMoved)->Append('\n');
	}
	else
	{
		szPiece.Init(psMove->szBanner);
		szPiece.Append(psMove->szTemplate)->Append(psMove->szMoved)->Append('\n');
		szDefinitionText = pcFiles->GetText(psMove->psDefinition->szFileName.Text());
		uiLine = FindIDETextOffset(szDefinitionText, psMove->psDefinition->sAll.iLine, 0);
		for (uiStrip = 0; (szDefinitionText[uiLine + uiStrip] == '\t') || (szDefinitionText[uiLine + uiStrip] == ' '); uiStrip++)
		{
		}
		mpcContent->GetMoveNamespace()->AppendBlockLines(psMove->szScope.Text(), 0, "\t", 0, true, &szArgument);
		mpcContent->GetMoveNamespace()->AppendReindented(szPiece.Text(), uiStrip, psMove->sDefinitionSite.asBlocks.NumElements(), &szArgument);
		mpcContent->GetMoveNamespace()->AppendBlockLines(psMove->szScope.Text(), 0, "\t", 0, false, &szArgument);
		szPiece.Kill();
	}
	uiEnd = psMove->sHeaderSite.asBlocks.Get(0)->uiEnd;
	if ((uiEnd > 0) && (szText[uiEnd - 1] != '\n'))
	{
		szArgument.Insert(0, "\n");
	}
	pcFiles->GetEdits(psMove->psHeader->szFileName.Text())->Insert(uiEnd, szArgument.Text());
	szArgument.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The calls name the type where their arguments don't say it, with its
// namespaces.  How many do.
//
//////////////////////////////////////////////////////////////////////////
size CIDETemplateParameter::NameCallsType(SIDETemplateExtraction* psExtraction, CIDEFileEdits* pcFiles)
{
	SIDESignatureCall*	psCall;
	CChars				szArgument;
	const char*			szText;
	size				uiCalls;
	size				i;

	uiCalls = 0;
	for (i = 0; i < psExtraction->sSignature.apsCalls.NumElements(); i++)
	{
		psCall = psExtraction->sSignature.apsCalls.GetPtr(i);
		szText = pcFiles->GetText(psCall->szFileName.Text());
		if (szText)
		{
			szArgument.Init("<");
			if (psExtraction->szTypeKey.Contains("::"))
			{
				GetIDEScopedName(psExtraction->szTypeKey.Text(), &szArgument);
			}
			else
			{
				szArgument.Append(psExtraction->szType);
			}
			szArgument.Append('>');
			pcFiles->GetEdits(psCall->szFileName.Text())->Insert(FindIDETextOffset(szText, psCall->iLine, psCall->iColumn) + psExtraction->sSignature.szOldName.Length(), szArgument.Text());
			szArgument.Kill();
			uiCalls++;
		}
	}
	return uiCalls;
}


//////////////////////////////////////////////////////////////////////////
//
// The edits applied if they compile no worse than the files do now and
// don't overlap, and what was done, or why not, said.  Whether they were.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::ShowExtractStatus(SIDETemplateExtraction* psExtraction, const char* szName, CIDEFileEdits* pcFiles, bool bResult, SIDETemplateMove* psMove, size uiCalls, CChars* pszStatus)
{
	CChars	szMessage;
	size	uiBefore;

	szMessage.Init();
	if (bResult)
	{
		uiBefore = pcFiles->CountErrors(false);
		bResult = pcFiles->CountErrors(true) <= uiBefore;
	}
	if (bResult && pcFiles->HasOverlap())
	{
		szMessage.Append("Can't extract a template parameter from ")->Append(psExtraction->szType)->Append(" in ")->Append(psExtraction->sSignature.szName)->Append(": ")->Append(IDE_EDITS_OVERLAP)->Append('.');
		bResult = false;
	}
	else if (bResult)
	{
		pcFiles->Apply();
		szMessage.Append("Extracted the template parameter ")->Append(szName)->Append(" from ")->Append(psExtraction->szType)->Append(" in ")->Append(psExtraction->sSignature.szName);
		if (psMove->bMove)
		{
			szMessage.Append(": its definition is in ")->Append(GetIDEFileNamePart(psMove->psHeader->szFileName.Text()))->Append(" now");
		}
		if (uiCalls > 0)
		{
			AppendIDECount(szMessage.Append(psMove->bMove ? ", and " : ": "), uiCalls, " call names the type", " calls name the type");
		}
		szMessage.Append('.');
	}
	else
	{
		szMessage.Append("Can't extract a template parameter from ")->Append(psExtraction->szType)->Append(" in ")->Append(psExtraction->sSignature.szName)->Append(": the code doesn't compile with it a template.");
	}
	mpcContent->ShowStatus(szMessage.Text(), pszStatus);
	szMessage.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Extract Template Parameter's dialog, for the type at the caret: the
// parameter's name.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::ShowExtract(void)
{
	SIDETemplateExtraction	sExtraction;
	Ptr<CTextField>			pName;
	Ptr<CTextField>			pTemplateName;
	CChars					szMessage;
	CChars					szName;
	CChars					szTemplateName;
	bool					bResult;

	sExtraction.Init();
	if (!FindExtraction(&sExtraction))
	{
		mpcContent->ShowStatus("The caret isn't on a type in a function or a class.");
		sExtraction.Kill();
		return false;
	}
	szMessage.Init();
	if (!sExtraction.bPossible)
	{
		szMessage.Append("Can't extract a template parameter from ")->Append(sExtraction.szType)->Append(": ")->Append(sExtraction.szWhyNot)->Append('.');
		mpcContent->ShowStatus(szMessage.Text());
		szMessage.Kill();
		sExtraction.Kill();
		return false;
	}
	szMessage.Append("Extract Template Parameter from ")->Append(sExtraction.szType);
	mpDialog = OMalloc<CDialog>(mpcContent->GetWindow(), mpcContent->GetDialogLook(), szMessage.Text());
	szMessage.Kill();
	pName = mpDialog->AddTextField("The parameter's name:", sExtraction.szSuggested.Text());
	if (sExtraction.bClass)
	{
		//Its class becomes the template, and the class's name a typedef of it.
		pTemplateName = mpDialog->AddTextField("The class template's name:", sExtraction.szSuggestedClass.Text());
	}
	mpDialog->SetOKCaption("Refactor");
	bResult = mpDialog->Show(480);
	szName.Init(pName->GetText());
	szTemplateName.Init(pTemplateName.IsNotNull() ? pTemplateName->GetText() : "");
	pName = NULL;
	pTemplateName = NULL;
	mpDialog = NULL;
	if (bResult && sExtraction.bClass)
	{
		if (GetClassProblem(&sExtraction, szName.Text(), szTemplateName.Text()))
		{
			mpcContent->ShowStatus(GetClassProblem(&sExtraction, szName.Text(), szTemplateName.Text()));
			bResult = false;
		}
		bResult = bResult && ExtractClass(&sExtraction, szName.Text(), szTemplateName.Text());
	}
	else if (bResult)
	{
		if (GetProblem(&sExtraction, szName.Text()))
		{
			mpcContent->ShowStatus(GetProblem(&sExtraction, szName.Text()));
			bResult = false;
		}
		bResult = bResult && Extract(&sExtraction, szName.Text());
	}
	szTemplateName.Kill();
	szName.Kill();
	sExtraction.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The class a node is in, for a type named in it outside its functions'
// declarations: psDest is a class's extraction (bClass), with why the
// class can't become a template if it can't.
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::FindClass(SIDETemplateExtraction* psDest, CIDERefactorUnit* pcUnit, CCPPSyntax* pcNode, const char* szFileName)
{
	CIDECodeModel*				pcModel;
	CCPPSyntaxClassSpecifier*	pcClass;
	CCPPSyntax*					pcDeclaration;
	SCPPSyntaxRange				sName;
	uint8						uiKind;

	pcModel = mpcContent->GetCodeModel();
	pcClass = (CCPPSyntaxClassSpecifier*)pcUnit->FindAncestor(pcNode, CPPS_ClassSpecifier);
	pcDeclaration = pcClass ? pcUnit->FindAncestor(pcClass, CPPS_SimpleDeclaration) : NULL;
	if (!pcDeclaration || !pcClass->mpcName || !pcUnit->GetRange(pcDeclaration, &psDest->sClass) || !pcUnit->GetTokensRange(pcClass->mpcName->miLastToken, pcClass->mpcName->miLastToken, &sName) ||
		!pcModel->GetSymbolAt(szFileName, sName.iLine, sName.iColumn, &psDest->szClassKey, &uiKind))
	{
		return;
	}
	psDest->bClass = true;
	psDest->bPossible = true;
	psDest->szClassFile.Set(szFileName);
	psDest->szSuggestedClass.Set(psDest->szClassKey);
	psDest->szSuggestedClass.Append("Template");
	if (uiKind != CPPSK_Class)
	{
		Refuse(psDest, "its class is a template already");
	}
	else if (strchr(psDest->szClassKey.Text(), ':'))
	{
		Refuse(psDest, "its class is in a class or a namespace");
	}
	else if (psDest->szClassKey.Equals(psDest->szTypeKey.Text()))
	{
		Refuse(psDest, "it is its class itself");
	}
	else if (pcUnit->FindAncestor(pcDeclaration, CPPS_TemplateDeclaration))
	{
		Refuse(psDest, "its class is a template already");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a range of a file writes the name szName as a token, in the
// file's text and in order: a class's own name, in itself and its
// members.
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::FindNamePlaces(CIDERefactorUnit* pcUnit, const char* szText, SCPPSyntaxRange* psRange, const char* szName, CArrayInt* paiStarts)
{
	SCPPSyntaxRange	sToken;
	int32			iToken;
	int32			iFirst;
	int32			iLast;

	if (!pcUnit->FindTokensIn(psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn, &iFirst, &iLast))
	{
		return;
	}
	for (iToken = iFirst; iToken <= iLast; iToken++)
	{
		if (pcUnit->IsToken(iToken, szName) && pcUnit->GetTokensRange(iToken, iToken, &sToken))
		{
			paiStarts->Add((int)FindIDETextOffset(szText, sToken.iLine, sToken.iColumn));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A piece of the class (all of it, or one of its members' definitions) as
// the template has it, added to pszDest: the type made the parameter
// szName, the class's own name made szTemplateName, and, for a member
// defined outside the class, the name it is defined by (psQualified,
// "CTank::Fill") made "CTankTemplate<M>::Fill".
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::AppendClassText(SIDETemplateExtraction* psExtraction, CIDERefactorUnit* pcUnit, const char* szFileName, const char* szText, SCPPSyntaxRange* psRange, SCPPSyntaxRange* psQualified,
											 const char* szOwnName, const char* szName, const char* szTemplateName, CChars* pszDest)
{
	CArrayInt	aiTypes;
	CArrayInt	aiTypenames;
	CArrayInt	aiNames;
	CChars		szClassName;
	CChars		szQualified;
	size		uiStart;
	size		uiEnd;
	size		uiQualified;
	size		uiQualifiedEnd;
	size		uiAt;
	size		uiType;
	size		uiNamePlace;
	size		uiNext;
	size		i;
	size		j;

	szClassName.Init();
	GetIDESymbolName(psExtraction->szClassKey.Text(), &szClassName);
	FindIDERangeOffsets(szText, psRange, &uiStart, &uiEnd);
	uiQualified = psQualified ? FindIDETextOffset(szText, psQualified->iLine, psQualified->iColumn) : MAX_SIZE;
	uiQualifiedEnd = psQualified ? FindIDETextOffset(szText, psQualified->iEndLine, psQualified->iEndColumn) : MAX_SIZE;
	aiTypes.Init();
	aiTypenames.Init();
	aiNames.Init();
	FindTypePlaces(psExtraction, pcUnit, szFileName, szText, psRange, &aiTypes, &aiTypenames);
	FindNamePlaces(pcUnit, szText, psRange, szClassName.Text(), &aiNames);

	//Whichever comes next: the type, the class's name, or the name the member is defined by.
	uiAt = uiStart;
	i = 0;
	j = 0;
	while (uiAt < uiEnd)
	{
		for (; (i < aiTypes.NumElements()) && ((size)aiTypes.GetValue(i) < uiAt); i++)
		{
		}
		for (; (j < aiNames.NumElements()) && ((size)aiNames.GetValue(j) < uiAt); j++)
		{
		}
		uiType = (i < aiTypes.NumElements()) ? (size)aiTypes.GetValue(i) : MAX_SIZE;
		uiNamePlace = (j < aiNames.NumElements()) ? (size)aiNames.GetValue(j) : MAX_SIZE;
		uiNext = (uiType < uiNamePlace) ? uiType : uiNamePlace;
		if ((uiQualified != MAX_SIZE) && (uiQualified >= uiAt) && (uiQualified <= uiNext))
		{
			pszDest->AppendSubString(szText, uiAt, uiQualified);
			szQualified.Init(szOwnName);
			if (szQualified.Equals(szClassName.Text()))
			{
				szQualified.Set(szTemplateName);
			}
			else if (szQualified.StartsWith("~") && (strcmp(&szQualified.Text()[1], szClassName.Text()) == 0))
			{
				szQualified.Set("~");
				szQualified.Append(szTemplateName);
			}
			pszDest->Append(szTemplateName)->Append('<')->Append(szName)->Append(">::")->Append(szQualified);
			szQualified.Kill();
			uiAt = uiQualifiedEnd;
			uiQualified = MAX_SIZE;
		}
		else if ((uiNext == MAX_SIZE) || (uiNext >= uiEnd))
		{
			break;
		}
		else if (uiNext == uiType)
		{
			pszDest->AppendSubString(szText, uiAt, uiType);
			pszDest->Append(IsIDETypenamePlace(aiTypenames.GetValue(i)) ? "typename " : "")->Append(szName);
			uiAt = uiType + GetIDETypePlaceLength(psExtraction, aiTypenames.GetValue(i));
		}
		else
		{
			pszDest->AppendSubString(szText, uiAt, uiNamePlace);
			pszDest->Append(szTemplateName);
			uiAt = uiNamePlace + szClassName.Length();
		}
	}
	pszDest->AppendSubString(szText, uiAt, uiEnd);
	aiNames.Kill();
	aiTypenames.Kill();
	aiTypes.Kill();
	szClassName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Why the class can't become the template szTemplateName with the
// parameter szName, NULL if it can.
//
//A class Extract Template Parameter makes a template, as it is worked out.
struct SIDEClassTemplating
{
	SIDETemplateExtraction*	psExtraction;
	const char*				szName;				//The parameter's.
	const char*				szTemplateName;		//The template's.
	CIDERefactorUnit		cUnit;				//The class's file,
	const char*				szText;				//and its text.
	CChars					szClassName;
	CChars					szTemplate;			//"template<class M>\n".
	CArrayIDEFileRanges		asRanges;			//The class.
	CArrayChars				aszKeys;			//What it declares.
	CArrayIDELocations		asDefinitions;		//Its members' definitions outside it,
	CArrayChars				aszDefinitionKeys;	//and what each defines.
	const char*				szProblem;			//Why it can't be done, NULL if nothing is known.
	size					uiMoved;			//The definitions brought to the class's header.
	size					uiLabels;			//Assembly labels changed.

	void	Init(SIDETemplateExtraction* psExtraction, const char* szName, const char* szTemplateName);
	void	Kill(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEClassTemplating::Init(SIDETemplateExtraction* psExtraction, const char* szName, const char* szTemplateName)
{
	this->psExtraction = psExtraction;
	this->szName = szName;
	this->szTemplateName = szTemplateName;
	cUnit.Init();
	szText = NULL;
	szClassName.Init();
	GetIDESymbolName(psExtraction->szClassKey.Text(), &szClassName);
	szTemplate.Init("template<class ");
	szTemplate.Append(szName)->Append(">\n");
	asRanges.Init();
	aszKeys.Init();
	asDefinitions.Init();
	aszDefinitionKeys.Init();
	szProblem = NULL;
	uiMoved = 0;
	uiLabels = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEClassTemplating::Kill(void)
{
	aszDefinitionKeys.Kill();
	KillIDELocations(&asDefinitions);
	aszKeys.Kill();
	KillIDEFileRanges(&asRanges);
	szTemplate.Kill();
	szClassName.Kill();
	cUnit.Kill();
}


//////////////////////////////////////////////////////////////////////////
const char* CIDETemplateParameter::GetClassProblem(SIDETemplateExtraction* psExtraction, const char* szName, const char* szTemplateName)
{
	CTextFile	cFile;
	CChars		szClass;
	const char*	szFound;
	const char*	szProblem;
	const char*	szText;
	size		uiLength;
	size		uiName;

	if (!IsIDEName(szName))
	{
		return "The parameter's name isn't a name.";
	}
	if (!IsIDEName(szTemplateName))
	{
		return "The template's name isn't a name.";
	}
	if (mpcContent->GetCodeModel()->HasSymbol(szTemplateName))
	{
		return "There is something of the template's name already.";
	}
	szProblem = NULL;
	uiName = strlen(szName);
	cFile.Init();
	if (mpcContent->GetDocuments()->GetFileText(psExtraction->szClassFile.Text(), &cFile, &szText, &uiLength))
	{
		szClass.Init();
		AppendIDERangeText(szText, &psExtraction->sClass, &szClass);
		for (szFound = strstr(szClass.Text(), szName); szFound && !szProblem; szFound = strstr(szFound + 1, szName))
		{
			if (((szFound == szClass.Text()) || !IsSourceNameChar(szFound[-1])) && !IsSourceNameChar(szFound[uiName]))
			{
				szProblem = "The class has something of the parameter's name already.";
			}
		}
		szClass.Kill();
	}
	cFile.Kill();
	return szProblem;
}


//////////////////////////////////////////////////////////////////////////
//
// The class made a class template named szTemplateName with the type its
// parameter szName, as one undo: the class, then its members' definitions
// (those outside it, brought to its header from wherever they are, in
// their order), then the class that is its old name: one that derives
// from the template with the type it had and has nothing of its own but
// the class's constructors, each handing what it is given to the
// template's ("class CTank : public CTankTemplate<CGauge>").  Unlike a
// typedef it is a type of its own, so the class can stay declared ahead
// of its definition wherever it is; and the compiler warns where the
// template's instance is written out under it.  The files changed are
// checked as they would be first.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::ExtractClass(SIDETemplateExtraction* psExtraction, const char* szName, const char* szTemplateName, CChars* pszStatus)
{
	CIDEFileEdits		cFiles;
	SIDEClassTemplating	sClass;
	CChars				szClass;
	CChars				szNameClass;
	size				uiBefore;
	bool				bResult;

	if (!psExtraction->bPossible || !psExtraction->bClass || GetClassProblem(psExtraction, szName, szTemplateName))
	{
		return false;
	}
	cFiles.Init(mpcContent);
	sClass.Init(psExtraction, szName, szTemplateName);
	sClass.szText = cFiles.GetText(psExtraction->szClassFile.Text());
	bResult = sClass.szText && sClass.cUnit.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), psExtraction->szClassFile.Text(), false);
	bResult = bResult && FindMemberDefinitions(&sClass, &cFiles);

	//The class as the template has it, then its members' definitions.
	szClass.Init(sClass.szTemplate);
	szNameClass.Init();
	if (bResult)
	{
		AppendClassText(psExtraction, &sClass.cUnit, psExtraction->szClassFile.Text(), sClass.szText, &psExtraction->sClass, NULL, "", szName, szTemplateName, &szClass);
		bResult = MoveMemberDefinitions(&sClass, &cFiles, &szClass);
	}
	bResult = bResult && MakeNameClass(&sClass, &szNameClass);
	if (bResult)
	{
		//And the class that is its old name.
		szClass.Append("\n\n\n")->Append(szNameClass);
		cFiles.GetEdits(psExtraction->szClassFile.Text())->Replace(FindIDETextOffset(sClass.szText, psExtraction->sClass.iLine, psExtraction->sClass.iColumn),
																 FindIDETextOffset(sClass.szText, psExtraction->sClass.iEndLine, psExtraction->sClass.iEndColumn), szClass.Text());
		uiBefore = cFiles.CountErrors(false);
		if (cFiles.CountErrors(true) > uiBefore)
		{
			sClass.szProblem = "the code doesn't compile with it a template";
			bResult = false;
		}
	}
	if (bResult && !psExtraction->szTypeKey.Empty())
	{
		MoveClassLabels(&sClass, &cFiles);
	}

	bResult = ShowExtractClassStatus(&sClass, &cFiles, bResult, pszStatus);
	szNameClass.Kill();
	szClass.Kill();
	sClass.Kill();
	cFiles.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The definitions of the class's members outside it: its functions' and
// its destructor's.  False if one is a static field's, which can't be
// moved.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::FindMemberDefinitions(SIDEClassTemplating* psClass, CIDEFileEdits* pcFiles)
{
	CIDECodeModel*			pcModel;
	SIDETemplateExtraction*	psExtraction;
	CArrayIDELocations		asLocations;
	SIDELocation*			psLocation;
	SIDELocation*			psDefinition;
	CChars					szScope;
	const char*				szOther;
	size					uiStart;
	size					i;
	size					j;
	uint8					uiKind;
	bool					bResult;

	pcModel = mpcContent->GetCodeModel();
	psExtraction = psClass->psExtraction;
	psClass->asRanges.Add()->Init(psExtraction->szClassFile.Text(), psExtraction->sClass.iLine, psExtraction->sClass.iColumn, psExtraction->sClass.iEndLine, psExtraction->sClass.iEndColumn);
	pcModel->FindSymbolsDeclaredIn(&psClass->asRanges, &psClass->aszKeys);
	bResult = true;
	for (i = 0; bResult && (i < psClass->aszKeys.NumElements()); i++)
	{
		szScope.Init();
		GetIDESymbolScope(psClass->aszKeys.GetText(i), &szScope);
		asLocations.Init();
		if (szScope.Equals(psExtraction->szClassKey.Text()) && pcModel->GetSymbolLocations(psClass->aszKeys.GetText(i), &asLocations, &uiKind))
		{
			for (j = 0; j < asLocations.NumElements(); j++)
			{
				psLocation = asLocations.Get(j);
				if ((psLocation->uiRole != CPPIR_Definition) || psClass->asRanges.Get(0)->Has(psLocation->szFileName.Text(), psLocation->iLine, psLocation->iColumn))
				{
					continue;
				}
				if (!IsCPPFunctionKind(uiKind))
				{
					psClass->szProblem = "one of its fields is static and defined outside it";
					bResult = false;
					break;
				}
				psDefinition = psClass->asDefinitions.Add();
				psDefinition->Init(psLocation);
				psClass->aszDefinitionKeys.Add(psClass->aszKeys.GetText(i));
			}
		}
		KillIDELocations(&asLocations);
		szScope.Kill();
	}
	if (!bResult)
	{
		return false;
	}

	//Its destructor's definition: the index has the destructor's name as its class's, so it is found by how it is
	//written, "CTank::~CTank".
	asLocations.Init();
	pcModel->GetSymbolLocations(psExtraction->szClassKey.Text(), &asLocations, &uiKind);
	for (j = 0; j < asLocations.NumElements(); j++)
	{
		psLocation = asLocations.Get(j);
		szOther = psClass->asRanges.Get(0)->Has(psLocation->szFileName.Text(), psLocation->iLine, psLocation->iColumn) ? NULL : pcFiles->GetText(psLocation->szFileName.Text());
		uiStart = szOther ? FindIDETextOffset(szOther, psLocation->iLine, psLocation->iColumn) : 0;
		if ((uiStart >= 3) && (szOther[uiStart - 1] == '~') && (szOther[uiStart - 2] == ':') && (szOther[uiStart - 3] == ':'))
		{
			psDefinition = psClass->asDefinitions.Add();
			psDefinition->Init(psLocation);
			psDefinition->uiRole = CPPIR_Definition;
			psDefinition->iLength = (int32)psClass->szClassName.Length();
			psClass->aszDefinitionKeys.Add(psExtraction->szClassKey.Text());
		}
	}
	KillIDELocations(&asLocations);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The members' definitions outside the class, by file and line, each
// taken from where it is and appended to pszDest as the template has it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::MoveMemberDefinitions(SIDEClassTemplating* psClass, CIDEFileEdits* pcFiles, CChars* pszDest)
{
	SIDELocation*	psLocation;
	SIDELocation*	psDefinition;
	size			uiFirst;
	size			i;
	size			j;
	bool			bResult;

	bResult = true;
	uiFirst = 0;
	for (i = 0; bResult && (i < psClass->asDefinitions.NumElements()); i++)
	{
		//The first, by file and line, that isn't done.
		psDefinition = NULL;
		for (j = 0; j < psClass->asDefinitions.NumElements(); j++)
		{
			psLocation = psClass->asDefinitions.Get(j);
			if ((psLocation->iLength >= 0) && (!psDefinition || (StringInsensitiveCompare(psLocation->szFileName.Text(), psDefinition->szFileName.Text()) < 0) ||
				((StringInsensitiveCompare(psLocation->szFileName.Text(), psDefinition->szFileName.Text()) == 0) && (psLocation->iLine < psDefinition->iLine))))
			{
				psDefinition = psLocation;
				uiFirst = j;
			}
		}
		psDefinition->iLength = -1;
		bResult = MoveMemberDefinition(psClass, pcFiles, psDefinition, psClass->aszDefinitionKeys.GetText(uiFirst), pszDest);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A member's definition (of szKey) taken from where it is, with the
// banner over it, and appended to pszDest as the template has it, three
// lines from what is before it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::MoveMemberDefinition(SIDEClassTemplating* psClass, CIDEFileEdits* pcFiles, SIDELocation* psDefinition, const char* szKey, CChars* pszDest)
{
	CIDERefactorUnit	cOther;
	SIDESignatureSite	sSite;
	CChars				szPiece;
	const char*			szWhyNot;
	const char*			szOther;
	size				uiStart;
	size				uiEnd;
	size				uiAllStart;
	bool				bResult;

	szOther = pcFiles->GetText(psDefinition->szFileName.Text());
	cOther.Init();
	sSite.Init();
	szWhyNot = NULL;
	bResult = true;
	if (!szOther || !cOther.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), psDefinition->szFileName.Text(), false) ||
		!mpcContent->GetSignatures()->ReadSite(&cOther, psDefinition, szKey, &sSite, &szWhyNot) || !sSite.bBody)
	{
		psClass->szProblem = "one of its members' definitions can't be read (a macro makes it)";
		bResult = false;
	}
	else if (!sSite.szOwnTemplate.Empty())
	{
		psClass->szProblem = "one of its members is a template";
		bResult = false;
	}
	else
	{
		uiAllStart = FindIDETextOffset(szOther, sSite.sAll.iLine, sSite.sAll.iColumn);
		uiStart = uiAllStart;
		uiEnd = FindIDETextOffset(szOther, sSite.sAll.iEndLine, sSite.sAll.iEndColumn);
		ExtendIDEDeletion(szOther, &uiStart, &uiEnd, true);
		szPiece.Init();
		if ((uiStart < uiAllStart) && (szOther[uiStart] == '/'))
		{
			szPiece.AppendSubString(szOther, uiStart, uiAllStart);
		}
		szPiece.Append(psClass->szTemplate);
		AppendClassText(psClass->psExtraction, &cOther, psDefinition->szFileName.Text(), szOther, &sSite.sAll, &sSite.sName, sSite.szOwnName.Text(), psClass->szName, psClass->szTemplateName, &szPiece);
		pszDest->Append("\n\n\n")->Append(szPiece);
		szPiece.Kill();
		pcFiles->GetEdits(psDefinition->szFileName.Text())->Replace(uiStart, uiEnd, "");
		psClass->uiMoved++;
	}
	sSite.Kill();
	cOther.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The class that is its old name: each constructor the class declares,
// with its access, its parameters as they are written and their names
// given to the template's.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::MakeNameClass(SIDEClassTemplating* psClass, CChars* pszDest)
{
	SIDETemplateExtraction*	psExtraction;
	CArrayIDELocations		asLocations;
	SIDELocation*			psLocation;
	CChars					szScope;
	CChars					szPiece;
	const char*				szKey;
	size					i;
	size					j;
	int32					iLastAccess;
	uint8					uiKind;
	bool					bStruct;
	bool					bResult;

	psExtraction = psClass->psExtraction;
	bStruct = (strncmp(&psClass->szText[FindIDETextOffset(psClass->szText, psExtraction->sClass.iLine, psExtraction->sClass.iColumn)], "struct", 6) == 0);
	pszDest->Append(bStruct ? "struct " : "class ")->Append(psClass->szClassName)->Append(" : public ")->Append(psClass->szTemplateName)->Append('<')->Append(psExtraction->szType)->Append(">\n{\n");
	iLastAccess = bStruct ? IDE_ACCESS_PUBLIC : IDE_ACCESS_PRIVATE;
	bResult = true;
	for (i = 0; bResult && (i < psClass->aszKeys.NumElements()); i++)
	{
		szKey = psClass->aszKeys.GetText(i);
		szScope.Init();
		szPiece.Init();
		GetIDESymbolScope(szKey, &szScope);
		GetIDESymbolName(szKey, &szPiece);
		asLocations.Init();
		if (szScope.Equals(psExtraction->szClassKey.Text()) && szPiece.Equals(psClass->szClassName.Text()) && mpcContent->GetCodeModel()->GetSymbolLocations(szKey, &asLocations, &uiKind) && (uiKind == CPPSK_Function))
		{
			for (j = 0; j < asLocations.NumElements(); j++)
			{
				psLocation = asLocations.Get(j);
				if ((psLocation->uiRole != CPPIR_Reference) && psClass->asRanges.Get(0)->Has(psLocation->szFileName.Text(), psLocation->iLine, psLocation->iColumn))
				{
					bResult = AppendNameConstructor(psClass, psLocation, szKey, &iLastAccess, pszDest);
					break;
				}
			}
		}
		KillIDELocations(&asLocations);
		szPiece.Kill();
		szScope.Kill();
	}
	pszDest->Append("};");
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// One of the class's constructors (szKey, declared at psLocation) in the
// class that is its old name: after its access if that changes, its
// parameters as they are written, each name handed to the template's.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::AppendNameConstructor(SIDEClassTemplating* psClass, SIDELocation* psLocation, const char* szKey, int32* piLastAccess, CChars* pszDest)
{
	SIDESignatureSite	sSite;
	SCPPSyntaxRange*	psName;
	const char*			szText;
	const char*			szWhyNot;
	size				k;
	int32				iAccess;
	bool				bResult;

	szText = psClass->szText;
	sSite.Init();
	szWhyNot = NULL;
	bResult = true;
	if (!mpcContent->GetSignatures()->ReadSite(&psClass->cUnit, psLocation, szKey, &sSite, &szWhyNot))
	{
		psClass->szProblem = "one of its constructors can't be read (a macro makes it)";
		bResult = false;
	}
	else
	{
		iAccess = mpcContent->GetMoveMembers()->FindMemberAccess(szKey);
		if (iAccess != *piLastAccess)
		{
			pszDest->Append((iAccess == IDE_ACCESS_PUBLIC) ? "public:\n" : ((iAccess == IDE_ACCESS_PROTECTED) ? "protected:\n" : "private:\n"));
			*piLastAccess = iAccess;
		}
		pszDest->Append('\t')->Append(psClass->szClassName)->Append('(');
		pszDest->AppendSubString(szText, FindIDETextOffset(szText, sSite.sParameters.iLine, sSite.sParameters.iColumn), FindIDETextOffset(szText, sSite.sParameters.iEndLine, sSite.sParameters.iEndColumn));
		pszDest->Append(") : ")->Append(psClass->szTemplateName)->Append('<')->Append(psClass->psExtraction->szType)->Append(">(");
		for (k = 0; k < sSite.asParameters.NumElements(); k++)
		{
			if (!sSite.asParameters.Get(k)->bName)
			{
				psClass->szProblem = "one of its constructors has a parameter with no name to hand on";
				bResult = false;
				break;
			}
			psName = &sSite.asParameters.Get(k)->sName;
			pszDest->Append((k > 0) ? ", " : "");
			pszDest->AppendSubString(szText, FindIDETextOffset(szText, psName->iLine, psName->iColumn), FindIDETextOffset(szText, psName->iEndLine, psName->iEndColumn));
		}
		pszDest->Append(") {}\n");
	}
	sSite.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Hand written assembly's labels for the class's functions and fields:
// they are the template's instance's now, whose labels have the argument
// in them ("_CTankTemplate__T_C6CGauge__Fill": a class's is C, its
// name's length and its name with __ between its scopes).  Only for a
// class as the argument: the language's own types are written as each
// processor has them.
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::MoveClassLabels(SIDEClassTemplating* psClass, CIDEFileEdits* pcFiles)
{
	SIDETemplateExtraction*	psExtraction;
	CArrayIDELocations		asLocations;
	CChars					szScope;
	CChars					szPiece;
	size					uiUnsure;
	size					i;
	uint8					uiKind;

	psExtraction = psClass->psExtraction;
	szScope.Init(psExtraction->szTypeKey);
	szScope.Replace("::", "__");
	szPiece.Init();
	GetIDESymbolScope(psExtraction->szClassKey.Text(), &szPiece);
	if (!szPiece.Empty())
	{
		szPiece.Append("::");
	}
	szPiece.Append(psClass->szTemplateName)->Append("__T_C")->Append((uint32)szScope.Length())->Append(szScope);
	for (i = 0; i < psClass->aszKeys.NumElements(); i++)
	{
		szScope.Clear();
		GetIDESymbolScope(psClass->aszKeys.GetText(i), &szScope);
		asLocations.Init();
		if (szScope.Equals(psExtraction->szClassKey.Text()) && mpcContent->GetCodeModel()->GetSymbolLocations(psClass->aszKeys.GetText(i), &asLocations, &uiKind) && ((uiKind == CPPSK_Function) || (uiKind == CPPSK_Variable)))
		{
			psClass->uiLabels += mpcContent->GetRename()->MoveAssembly(psClass->aszKeys.GetText(i), szPiece.Text(), pcFiles, &uiUnsure);
		}
		KillIDELocations(&asLocations);
	}
	szPiece.Kill();
	szScope.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The edits applied if they don't overlap, and what was done, or why
// not, said.  Whether they were.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::ShowExtractClassStatus(SIDEClassTemplating* psClass, CIDEFileEdits* pcFiles, bool bResult, CChars* pszStatus)
{
	SIDETemplateExtraction*	psExtraction;
	CChars					szMessage;

	psExtraction = psClass->psExtraction;
	szMessage.Init();
	if (bResult && pcFiles->HasOverlap())
	{
		szMessage.Append("Can't extract a template parameter from ")->Append(psExtraction->szType)->Append(" in ")->Append(psClass->szClassName)->Append(": ")->Append(IDE_EDITS_OVERLAP)->Append('.');
		bResult = false;
	}
	else if (bResult)
	{
		pcFiles->Apply();
		szMessage.Append("Extracted the template parameter ")->Append(psClass->szName)->Append(" from ")->Append(psExtraction->szType)->Append(" in ")->Append(psClass->szClassName)->Append(": ")->Append(psClass->szClassName);
		szMessage.Append(" is a class that derives from ")->Append(psClass->szTemplateName)->Append('<')->Append(psExtraction->szType)->Append('>');
		if (psClass->uiMoved > 0)
		{
			AppendIDECount(szMessage.Append(", and "), psClass->uiMoved, " definition is in ", " definitions are in ")->Append(GetIDEFileNamePart(psExtraction->szClassFile.Text()))->Append(" now");
		}
		if (psClass->uiLabels > 0)
		{
			AppendIDECount(szMessage.Append("; "), psClass->uiLabels, " label in assembly changed", " labels in assembly changed");
		}
		szMessage.Append('.');
	}
	else
	{
		szMessage.Append("Can't extract a template parameter from ")->Append(psExtraction->szType)->Append(" in ")->Append(psClass->szClassName)->Append(": ")->Append(psClass->szProblem ? psClass->szProblem : "its class can't be read")->Append('.');
	}
	mpcContent->ShowStatus(szMessage.Text(), pszStatus);
	szMessage.Kill();
	return bResult;
}


//A declaration of a class template or of one of its members outside it, for Remove Template Parameter.
struct SIDEOwnTemplate
{
	CChars	szFileName;
	size	uiStart;			//Its template<...>,
	size	uiHeaderEnd;		//what it declares,
	size	uiEnd;				//and its end.
	size	uiParameterStart;	//The parameter that goes, with the comma it is written with if it isn't the only one.
	size	uiParameterEnd;
	CChars	szParameter;		//Its name here.
	bool	bMember;			//A member's definition, not the class.
};


typedef CArrayTemplate<SIDEOwnTemplate>	CArrayIDEOwnTemplates;


//////////////////////////////////////////////////////////////////////////
//
// The template arguments written after a name that ends at uiAt in a
// text: where each starts and ends, and where the > that closes them is.
// False if no < follows the name.
//
//////////////////////////////////////////////////////////////////////////
static bool FindIDETemplateArguments(const char* szText, size uiAt, CArrayInt* paiStarts, CArrayInt* paiEnds, size* puiOpen, size* puiClose)
{
	size	uiStart;
	int		iDepth;
	int		iBrackets;

	uiAt = SkipSourceBlanks(szText, uiAt);
	if (szText[uiAt] != '<')
	{
		return false;
	}
	*puiOpen = uiAt;
	iDepth = 1;
	iBrackets = 0;
	uiStart = uiAt + 1;
	for (uiAt++; (szText[uiAt] != '\0') && (iDepth > 0); uiAt++)
	{
		if (szText[uiAt] == '(')
		{
			iBrackets++;
		}
		else if (szText[uiAt] == ')')
		{
			iBrackets--;
		}
		else if ((szText[uiAt] == '<') && (iBrackets == 0))
		{
			iDepth++;
		}
		else if ((szText[uiAt] == '>') && (iBrackets == 0))
		{
			iDepth--;
		}
		else if ((szText[uiAt] == ';') || (szText[uiAt] == '{'))
		{
			//Not arguments: a comparison.
			return false;
		}
		if ((iDepth == 0) || ((szText[uiAt] == ',') && (iDepth == 1) && (iBrackets == 0)))
		{
			paiStarts->Add((int)uiStart);
			paiEnds->Add((int)uiAt);
			uiStart = uiAt + 1;
		}
	}
	*puiClose = uiAt - 1;
	return iDepth == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A class that was a template until its last parameter went may have a
// class that was its name ("class CTank : public CTankTemplate", what
// Extract Template Parameter left where the class was): one class
// derives from it, from it alone, and has nothing of its own but
// constructors written in it.  Then the class takes the name again: the
// name's class goes, and the class is called by the name wherever it is
// named, its constructors and destructor too.  As edits of their own,
// checked as they would be: false, with nothing changed, if there is no
// such class or the code wouldn't compile so.  *pszName is the name.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::FoldNameClass(const char* szClassKey, CChars* pszName)
{
	CIDECodeModel*				pcModel;
	CIDEFileEdits				cFiles;
	CIDERefactorUnit			cUnit;
	CArrayChars					aszDerived;
	CArrayIDELocations			asLocations;
	SIDERenameTarget			sTarget;
	SIDELocation*				psLocation;
	CCPPSyntaxClassSpecifier*	pcClass;
	CCPPSyntaxDeclarator*		pcDeclarator;
	CCPPSyntax*					pcNode;
	CCPPSyntax*					pcDeclaration;
	CCPPSyntax*					pcMember;
	SCPPSyntaxRange				sRange;
	CChars						szFileName;
	CChars						szName;
	CChars						szOldName;
	const char*					szText;
	size						uiStart;
	size						uiEnd;
	size						uiAt;
	size						uiBefore;
	size						i;
	int32						iToken;
	int32						iLine;
	int32						iColumn;
	uint8						uiKind;
	bool						bResult;

	pcModel = mpcContent->GetCodeModel();
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	aszDerived.Init();
	pcModel->FindClassDerived(szClassKey, false, &aszDerived);
	szFileName.Init();
	szName.Init();
	szOldName.Init();
	GetIDESymbolName(szClassKey, &szOldName);
	iLine = 0;
	iColumn = 0;
	bResult = false;
	if (aszDerived.NumElements() == 1)
	{
		GetIDESymbolName(aszDerived.GetText(0), &szName);
		asLocations.Init();
		if (pcModel->GetSymbolLocations(aszDerived.GetText(0), &asLocations, &uiKind) && (uiKind == CPPSK_Class))
		{
			for (i = 0; !bResult && (i < asLocations.NumElements()); i++)
			{
				if (asLocations.Get(i)->uiRole == CPPIR_Definition)
				{
					szFileName.Set(asLocations.Get(i)->szFileName);
					iLine = asLocations.Get(i)->iLine;
					iColumn = asLocations.Get(i)->iColumn;
					bResult = true;
				}
			}
		}
		KillIDELocations(&asLocations);
	}
	aszDerived.Kill();

	//The name's class: one base, and constructors written in it.
	memset(&sRange, 0, sizeof(SCPPSyntaxRange));
	cUnit.Init();
	pcClass = NULL;
	if (bResult && cUnit.Parse(pcModel, &mpcContent->GetDocuments(), szFileName.Text(), false))
	{
		iToken = cUnit.FindTokenAt(iLine, iColumn);
		pcNode = (iToken != -1) ? cUnit.FindNodeOfTokens(iToken, iToken) : NULL;
		pcClass = pcNode ? (CCPPSyntaxClassSpecifier*)cUnit.FindAncestor(pcNode, CPPS_ClassSpecifier) : NULL;
	}
	pcDeclaration = pcClass ? cUnit.FindAncestor(pcClass, CPPS_SimpleDeclaration) : NULL;
	bResult = bResult && pcClass && pcDeclaration && (pcClass->macpBases.NumElements() == 1) && cUnit.GetRange(pcDeclaration, &sRange);
	for (i = 0; bResult && (i < pcClass->macpMembers.NumElements()); i++)
	{
		pcMember = pcClass->macpMembers.GetPtr(i);
		if (pcMember->GetKind() == CPPS_AccessSpecifier)
		{
			continue;
		}
		pcDeclarator = (pcMember->GetKind() == CPPS_FunctionDefinition) ? ((CCPPSyntaxFunctionDefinition*)pcMember)->mpcDeclarator : NULL;
		bResult = pcDeclarator && pcDeclarator->mpcName && (pcDeclarator->mpcName->miFirstToken == pcDeclarator->mpcName->miLastToken) && cUnit.IsToken(pcDeclarator->mpcName->miLastToken, szName.Text());
	}
	cUnit.Kill();

	//Every place the class is named, for the name it takes.
	sTarget.Init();
	if (bResult)
	{
		bResult = false;
		asLocations.Init();
		pcModel->GetSymbolLocations(szClassKey, &asLocations, &uiKind);
		for (i = 0; !bResult && (i < asLocations.NumElements()); i++)
		{
			psLocation = asLocations.Get(i);
			bResult = (psLocation->uiRole == CPPIR_Definition) && pcModel->FindRenameTarget(psLocation->szFileName.Text(), psLocation->iLine, psLocation->iColumn, &sTarget) &&
					  (sTarget.asLocations.NumElements() > 0);
		}
		KillIDELocations(&asLocations);
	}
	cFiles.Init(mpcContent);
	szText = bResult ? cFiles.GetText(szFileName.Text()) : NULL;
	bResult = bResult && szText;
	uiStart = 0;
	uiEnd = 0;
	if (bResult)
	{
		FindIDERangeOffsets(szText, &sRange, &uiStart, &uiEnd);
		ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);
		cFiles.GetEdits(szFileName.Text())->Replace(uiStart, uiEnd, "");
	}
	for (i = 0; bResult && (i < sTarget.asLocations.NumElements()); i++)
	{
		psLocation = sTarget.asLocations.Get(i);
		szText = cFiles.GetText(psLocation->szFileName.Text());
		if (!szText)
		{
			bResult = false;
			break;
		}
		uiAt = FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn);
		if ((StringInsensitiveCompare(psLocation->szFileName.Text(), szFileName.Text()) == 0) && (uiAt >= uiStart) && (uiAt < uiEnd))
		{
			continue;
		}
		if (strncmp(&szText[uiAt], szOldName.Text(), szOldName.Length()) != 0)
		{
			bResult = false;
			break;
		}
		cFiles.GetEdits(psLocation->szFileName.Text())->Replace(uiAt, uiAt + szOldName.Length(), szName.Text());
	}
	if (bResult)
	{
		uiBefore = cFiles.CountErrors(false);
		bResult = cFiles.CountErrors(true) <= uiBefore;
	}
	if (bResult)
	{
		bResult = cFiles.Apply();
	}
	if (bResult)
	{
		pszName->Set(szName);
	}
	cFiles.Kill();
	sTarget.Kill();
	szOldName.Kill();
	szName.Kill();
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What Remove Template Parameter finds, phase by phase (RemoveParameter),
// and the edits it makes.
//
//////////////////////////////////////////////////////////////////////////
struct SIDEParameterRemoval
{
	CChars					szWord;			//The parameter's name at the caret.
	CChars					szClassKey;		//The class template it is a parameter of.
	size					uiParameter;	//Its index in the template<...>,
	size					uiParameters;	//of these many.
	CArrayIDELocations		asDeclared;		//The class's declarations, and its members'.
	CArrayChars				aszMemberKeys;	//Its member functions and variables.
	CArrayIDEOwnTemplates	asOwn;			//Each template<...> that is the template's own.
	CArrayChars				aszRemovedFiles;	//Each argument for it that goes: the file,
	CArrayInt				aiRemovedStarts;	//where it starts
	CArrayInt				aiRemovedEnds;		//and ends.
	CChars					szArgument;		//What every use gives it.
	size					uiUses;			//The uses outside the template's own declarations.
	CIDEFileEdits			cFiles;
	CChars					szProblem;		//Why it can't be, once something says so.

	void	Init(CIDEContent* pcContent);
	void	Kill(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEParameterRemoval::Init(CIDEContent* pcContent)
{
	szWord.Init();
	szClassKey.Init();
	uiParameter = MAX_SIZE;
	uiParameters = 0;
	asDeclared.Init();
	aszMemberKeys.Init();
	asOwn.Init();
	aszRemovedFiles.Init();
	aiRemovedStarts.Init();
	aiRemovedEnds.Init();
	szArgument.Init();
	uiUses = 0;
	cFiles.Init(pcContent);
	szProblem.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEParameterRemoval::Kill(void)
{
	size	i;

	szProblem.Kill();
	cFiles.Kill();
	szArgument.Kill();
	aiRemovedEnds.Kill();
	aiRemovedStarts.Kill();
	aszRemovedFiles.Kill();
	for (i = 0; i < asOwn.NumElements(); i++)
	{
		asOwn.Get(i)->szParameter.Kill();
		asOwn.Get(i)->szFileName.Kill();
	}
	asOwn.Kill();
	aszMemberKeys.Kill();
	KillIDELocations(&asDeclared);
	szClassKey.Kill();
	szWord.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Remove Template Parameter (Refactorings.txt, 20, the inverse of Extract
// Template Parameter), for the class template's parameter the caret is
// on: if every place the template is used gives the parameter the same
// argument, the argument takes the parameter's place throughout the
// template and its members' definitions, the parameter goes from each
// template<...> (the whole of it, if it was the only parameter: the class
// is a template no longer, and a member defined outside it in a header
// becomes inline), and the argument goes from every use.  The files
// changed are checked as they would be first.  Where the class is a
// template no longer and a class was its name, it takes the name again
// (FoldNameClass), in the same undo.  The status says what was done, or
// why nothing was.
//
// It is five phases, each going on only if the one before found what it
// needs: the parameter, the template's own declarations, the uses'
// arguments, the edits checked, and the edits made.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::RemoveParameter(CChars* pszStatus)
{
	SIDEParameterRemoval	sRemoval;
	CChars					szMessage;
	bool					bResult;

	if (!CanExtract())
	{
		return false;
	}
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	sRemoval.Init(mpcContent);
	szMessage.Init();
	bResult = FindRemovedParameter(&sRemoval);
	if (bResult)
	{
		FindOwnTemplates(&sRemoval);
		bResult = FindRemovedArguments(&sRemoval);
	}
	if (bResult)
	{
		bResult = MakeRemovalEdits(&sRemoval);
	}
	if (bResult)
	{
		ApplyRemoval(&sRemoval, &szMessage);
	}
	else
	{
		szMessage.Append("Can't remove the template parameter ")->Append(sRemoval.szWord)->Append(": ")->Append(sRemoval.szProblem);
	}
	mpcContent->ShowStatus(szMessage.Text(), pszStatus);
	szMessage.Kill();
	sRemoval.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Remove Template Parameter's first phase: the template the caret's name
// is a parameter of (its index and how many it has), and the class
// template that is, or that its member is of.  False, with the problem,
// if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::FindRemovedParameter(SIDEParameterRemoval* psRemoval)
{
	CIDECodeModel*					pcModel;
	CIDERefactorUnit				cUnit;
	Ptr<CTextArea>					pEditor;
	CCPPSyntax*						pcNode;
	CCPPSyntaxTemplateDeclaration*	pcTemplate;
	CCPPSyntaxTypeParameter*		pcParameter;
	SCPPSyntaxRange					sToken;
	const char*						szFileName;
	const char*						szText;
	size							uiStart;
	size							uiEnd;
	size							uiLine;
	size							i;
	int32							iToken;
	uint8							uiKind;
	bool							bResult;

	pcModel = mpcContent->GetCodeModel();
	szFileName = mpcContent->GetDocuments()->GetActiveTab()->GetFileName();
	pEditor = mpcContent->GetDocuments()->GetEditor();
	szText = pEditor->GetText();
	if (!pEditor->GetSelection(&uiStart, &uiEnd))
	{
		uiStart = pEditor->GetCaretPosition();
	}
	FindIDEWordAt(szText, uiStart, &uiStart, &uiEnd);
	psRemoval->szWord.AppendSubString(szText, uiStart, uiEnd);
	uiLine = pEditor->FindLine(uiStart);

	cUnit.Init();
	bResult = false;
	if (cUnit.Parse(pcModel, &mpcContent->GetDocuments(), szFileName, false))
	{
		iToken = cUnit.FindTokenAt((int)uiLine, (int)(uiStart - pEditor->GetLineStart(uiLine)));
		pcNode = (iToken != -1) ? cUnit.FindNodeOfTokens(iToken, iToken) : NULL;
		pcTemplate = (CCPPSyntaxTemplateDeclaration*)cUnit.FindAncestor(pcNode, CPPS_TemplateDeclaration);
		while (pcTemplate)
		{
			for (i = 0; i < pcTemplate->macpParameters.NumElements(); i++)
			{
				pcParameter = (CCPPSyntaxTypeParameter*)pcTemplate->macpParameters.GetPtr(i);
				if ((pcParameter->GetKind() == CPPS_TypeParameter) && cUnit.IsToken(pcParameter->miName, psRemoval->szWord.Text()))
				{
					psRemoval->uiParameter = i;
					psRemoval->uiParameters = pcTemplate->macpParameters.NumElements();
				}
			}
			if (psRemoval->uiParameter != MAX_SIZE)
			{
				break;
			}
			pcTemplate = (CCPPSyntaxTemplateDeclaration*)cUnit.FindAncestor(pcTemplate->mpcParent, CPPS_TemplateDeclaration);
		}
		if (pcTemplate && (psRemoval->uiParameter != MAX_SIZE) && pcTemplate->mpcDeclaration)
		{
			//What it declares: "class CName", or a member "... CName<M>::Name(".
			iToken = pcTemplate->mpcDeclaration->miFirstToken;
			if ((cUnit.IsToken(iToken, "class") || cUnit.IsToken(iToken, "struct")) && cUnit.GetTokensRange(iToken + 1, iToken + 1, &sToken))
			{
				bResult = pcModel->GetSymbolAt(szFileName, sToken.iLine, sToken.iColumn, &psRemoval->szClassKey, &uiKind) && (uiKind == CPPSK_ClassTemplate);
			}
			else
			{
				for (; (iToken < pcTemplate->mpcDeclaration->miLastToken) && !cUnit.IsToken(iToken, "(") && !bResult; iToken++)
				{
					bResult = cUnit.GetTokensRange(iToken, iToken, &sToken) && pcModel->GetSymbolAt(szFileName, sToken.iLine, sToken.iColumn, &psRemoval->szClassKey, &uiKind) && (uiKind == CPPSK_ClassTemplate);
				}
			}
		}
	}
	cUnit.Kill();
	if (!bResult)
	{
		psRemoval->szProblem.Set((psRemoval->uiParameter == MAX_SIZE) ? "The caret isn't on a template's parameter." :
								 "Only a class template's parameter can be removed: a function template's arguments aren't written at its calls.");
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Remove Template Parameter's second phase: every declaration that is the
// template's, the class and its members' definitions outside it (with
// its member functions and variables), and of those each template<...>
// that is the template's own: where it is, what it declares, and where
// the parameter and its name are in it.
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::FindOwnTemplates(SIDEParameterRemoval* psRemoval)
{
	CIDECodeModel*					pcModel;
	CIDERefactorUnit*				pcOther;
	CArrayIDEFileRanges				asRanges;
	CArrayIDELocations				asLocations;
	CArrayChars						aszKeys;
	SIDEOwnTemplate*				psOwn;
	SIDELocation*					psLocation;
	CCPPSyntax*						pcNode;
	CCPPSyntaxTemplateDeclaration*	pcTemplate;
	CCPPSyntaxTypeParameter*		pcParameter;
	SCPPSyntaxRange					sRange;
	SCPPSyntaxRange					sToken;
	CChars							szScope;
	const char*						szText;
	size							uiStart;
	size							uiParameter;
	size							uiParameters;
	size							i;
	size							j;
	int32							iToken;
	int32							iFirst;
	int32							iLast;
	uint8							uiKind;
	bool							bOwn;

	pcModel = mpcContent->GetCodeModel();
	uiParameter = psRemoval->uiParameter;
	uiParameters = psRemoval->uiParameters;
	asLocations.Init();
	pcModel->GetSymbolLocations(psRemoval->szClassKey.Text(), &asLocations, &uiKind);
	for (i = 0; i < asLocations.NumElements(); i++)
	{
		psLocation = asLocations.Get(i);
		szText = psRemoval->cFiles.GetText(psLocation->szFileName.Text());
		uiStart = szText ? FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn) : 0;
		if ((psLocation->uiRole != CPPIR_Reference) || ((uiStart >= 3) && (szText[uiStart - 1] == '~') && (szText[uiStart - 2] == ':')))
		{
			//The class, a declaration of it ahead, or its destructor's definition.
			psRemoval->asDeclared.Add()->Init(psLocation);
		}
		if (psLocation->uiRole == CPPIR_Definition)
		{
			//Its members: what is declared from there on that is the template's.
			asRanges.Init();
			asRanges.Add()->Init(psLocation->szFileName.Text(), psLocation->iLine, 0, 0x7fffffff, 0);
			aszKeys.Init();
			pcModel->FindSymbolsDeclaredIn(&asRanges, &aszKeys);
			for (j = 0; j < aszKeys.NumElements(); j++)
			{
				szScope.Init();
				GetIDESymbolScope(aszKeys.GetText(j), &szScope);
				if (szScope.Equals(psRemoval->szClassKey.Text()))
				{
					pcModel->GetSymbolLocations(aszKeys.GetText(j), &psRemoval->asDeclared, &uiKind);
					if ((uiKind == CPPSK_Function) || (uiKind == CPPSK_Variable))
					{
						psRemoval->aszMemberKeys.AddIfUnique(aszKeys.GetText(j));
					}
				}
				szScope.Kill();
			}
			aszKeys.Kill();
			KillIDEFileRanges(&asRanges);
		}
	}
	KillIDELocations(&asLocations);

	for (i = 0; i < psRemoval->asDeclared.NumElements(); i++)
	{
		psLocation = psRemoval->asDeclared.Get(i);
		if (psLocation->uiRole == CPPIR_Reference)
		{
			continue;
		}
		szText = psRemoval->cFiles.GetText(psLocation->szFileName.Text());
		pcOther = NewMalloc<CIDERefactorUnit>();
		pcOther->Init();
		pcTemplate = NULL;
		if (szText && pcOther->Parse(pcModel, &mpcContent->GetDocuments(), psLocation->szFileName.Text(), false))
		{
			iToken = pcOther->FindTokenAt(psLocation->iLine, psLocation->iColumn);
			pcNode = (iToken != -1) ? pcOther->FindNodeOfTokens(iToken, iToken) : NULL;
			pcTemplate = (CCPPSyntaxTemplateDeclaration*)pcOther->FindAncestor(pcNode, CPPS_TemplateDeclaration);
			//The outermost that has the template's number of parameters: a member's own template<...> is inside it.
			for (pcNode = pcTemplate ? pcTemplate->mpcParent : NULL; pcNode; pcNode = pcNode->mpcParent)
			{
				if (pcNode->GetKind() == CPPS_TemplateDeclaration)
				{
					pcTemplate = (CCPPSyntaxTemplateDeclaration*)pcNode;
				}
			}
		}
		//The parameter must be a type's, as the removed one is: a partial specialisation's may be a value (CleanupPlan3 R16).
		if (pcTemplate && (pcTemplate->macpParameters.NumElements() == uiParameters) && pcTemplate->mpcDeclaration &&
			(pcTemplate->macpParameters.GetPtr(uiParameter)->GetKind() == CPPS_TypeParameter) &&
			pcOther->GetRange(pcTemplate, &sRange) && pcOther->GetTokensRange(pcTemplate->mpcDeclaration->miFirstToken, pcTemplate->mpcDeclaration->miFirstToken, &sToken))
		{
			uiStart = FindIDETextOffset(szText, sRange.iLine, sRange.iColumn);
			bOwn = false;
			for (j = 0; j < psRemoval->asOwn.NumElements(); j++)
			{
				bOwn |= (psRemoval->asOwn.Get(j)->uiStart == uiStart) && (StringInsensitiveCompare(psRemoval->asOwn.Get(j)->szFileName.Text(), psLocation->szFileName.Text()) == 0);
			}
			if (!bOwn)
			{
				psOwn = psRemoval->asOwn.Add();
				psOwn->szFileName.Init(psLocation->szFileName);
				psOwn->uiStart = uiStart;
				psOwn->uiEnd = FindIDETextOffset(szText, sRange.iEndLine, sRange.iEndColumn);
				psOwn->uiHeaderEnd = FindIDETextOffset(szText, sToken.iLine, sToken.iColumn);
				psOwn->bMember = !pcOther->IsToken(pcTemplate->mpcDeclaration->miFirstToken, "class") && !pcOther->IsToken(pcTemplate->mpcDeclaration->miFirstToken, "struct");
				pcParameter = (CCPPSyntaxTypeParameter*)pcTemplate->macpParameters.GetPtr(uiParameter);
				psOwn->szParameter.Init();
				pcOther->AppendTokens(pcParameter->miName, pcParameter->miName, &psOwn->szParameter);
				iFirst = pcParameter->miFirstToken;
				iLast = pcParameter->miLastToken;
				if (uiParameter + 1 < uiParameters)
				{
					//To the next parameter: its comma with it.
					iLast = pcTemplate->macpParameters.GetPtr(uiParameter + 1)->miFirstToken - 1;
				}
				else if (uiParameter > 0)
				{
					iFirst = pcTemplate->macpParameters.GetPtr(uiParameter - 1)->miLastToken + 1;
				}
				pcOther->GetTokensRange(iFirst, iFirst, &sToken);
				psOwn->uiParameterStart = FindIDETextOffset(szText, sToken.iLine, sToken.iColumn);
				if (uiParameter + 1 < uiParameters)
				{
					pcOther->GetTokensRange(iLast + 1, iLast + 1, &sToken);
					psOwn->uiParameterEnd = FindIDETextOffset(szText, sToken.iLine, sToken.iColumn);
				}
				else
				{
					pcOther->GetTokensRange(iLast, iLast, &sToken);
					psOwn->uiParameterEnd = FindIDETextOffset(szText, sToken.iEndLine, sToken.iEndColumn);
				}
			}
		}
		pcOther->Kill();
		free(pcOther);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Remove Template Parameter's third phase: every place the template is
// named, its argument for the parameter, which goes, and which outside
// the template's own declarations must be one argument.  False, with the
// problem, if a use has no arguments, two uses give it different ones,
// or nothing uses it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::FindRemovedArguments(SIDEParameterRemoval* psRemoval)
{
	CArrayIDELocations	asLocations;
	CArrayInt			aiStarts;
	CArrayInt			aiEnds;
	SIDEOwnTemplate*	psOwn;
	SIDELocation*		psLocation;
	CChars				szKey;
	CChars				szOne;
	const char*			szText;
	size				uiStart;
	size				uiEnd;
	size				uiOpen;
	size				uiClose;
	size				uiParameter;
	size				uiParameters;
	size				i;
	size				j;
	uint8				uiKind;
	bool				bOwn;
	bool				bResult;

	uiParameter = psRemoval->uiParameter;
	uiParameters = psRemoval->uiParameters;
	bResult = true;
	asLocations.Init();
	mpcContent->GetCodeModel()->GetSymbolLocations(psRemoval->szClassKey.Text(), &asLocations, &uiKind);
	szOne.Init();
	GetIDESymbolName(psRemoval->szClassKey.Text(), &szOne);
	for (i = 0; bResult && (i < asLocations.NumElements()); i++)
	{
		psLocation = asLocations.Get(i);
		szText = psRemoval->cFiles.GetText(psLocation->szFileName.Text());
		if (!szText)
		{
			continue;
		}
		uiStart = FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn);
		bOwn = false;
		for (j = 0; j < psRemoval->asOwn.NumElements(); j++)
		{
			psOwn = psRemoval->asOwn.Get(j);
			bOwn |= (uiStart >= psOwn->uiStart) && (uiStart < psOwn->uiEnd) && (StringInsensitiveCompare(psOwn->szFileName.Text(), psLocation->szFileName.Text()) == 0);
		}
		aiStarts.Init();
		aiEnds.Init();
		if (!FindIDETemplateArguments(szText, uiStart + szOne.Length(), &aiStarts, &aiEnds, &uiOpen, &uiClose) || (aiStarts.NumElements() != uiParameters))
		{
			if (!bOwn)
			{
				psRemoval->szProblem.Set("It is named without its arguments in ");
				psRemoval->szProblem.Append(GetIDEFileNamePart(psLocation->szFileName.Text()))->Append(" at line ")->Append((int32)(psLocation->iLine + 1))->Append('.');
				bResult = false;
			}
			aiEnds.Kill();
			aiStarts.Kill();
			continue;
		}
		if (!bOwn)
		{
			szKey.Init();
			szKey.AppendSubString(szText, (size)aiStarts.GetValue(uiParameter), (size)aiEnds.GetValue(uiParameter));
			szKey.StripWhitespace();
			if (psRemoval->uiUses == 0)
			{
				psRemoval->szArgument.Set(szKey);
			}
			else if (!psRemoval->szArgument.Equals(szKey.Text()))
			{
				psRemoval->szProblem.Set("It isn't given one argument everywhere: ");
				psRemoval->szProblem.Append(psRemoval->szArgument)->Append(" and ")->Append(szKey)->Append(" (")->Append(GetIDEFileNamePart(psLocation->szFileName.Text()))->Append(" line ")->Append((int32)(psLocation->iLine + 1))->Append(").");
				bResult = false;
			}
			szKey.Kill();
			psRemoval->uiUses++;
		}
		//The argument out: all of <...> if it is the only one, else with its comma.
		if (uiParameters == 1)
		{
			uiStart = uiOpen;
			uiEnd = uiClose + 1;
		}
		else if (uiParameter + 1 < uiParameters)
		{
			uiStart = (size)aiStarts.GetValue(uiParameter);
			uiEnd = (size)aiStarts.GetValue(uiParameter + 1);
			uiEnd = SkipSourceBlanks(szText, uiEnd);
		}
		else
		{
			uiStart = (size)aiEnds.GetValue(uiParameter - 1);
			uiEnd = (size)aiEnds.GetValue(uiParameter);
		}
		psRemoval->aszRemovedFiles.Add(psLocation->szFileName.Text());
		psRemoval->aiRemovedStarts.Add((int)uiStart);
		psRemoval->aiRemovedEnds.Add((int)uiEnd);
		aiEnds.Kill();
		aiStarts.Kill();
	}
	szOne.Kill();
	KillIDELocations(&asLocations);
	if (bResult && (psRemoval->uiUses == 0))
	{
		psRemoval->szProblem.Set("Nothing uses the template: there is no argument to put in the parameter's place.");
		bResult = false;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Remove Template Parameter's fourth phase: the edits, not yet made.  The
// uses' arguments go; the parameter goes from each of the template's own
// template<...> (all of it if it was the only one), and the argument
// takes its name's place where it isn't in an argument that goes.  False,
// with the problem, if the code doesn't compile with them.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETemplateParameter::MakeRemovalEdits(SIDEParameterRemoval* psRemoval)
{
	CIDEFileEdits*		pcFiles;
	SIDEOwnTemplate*	psOwn;
	const char*			szText;
	size				uiEnd;
	size				uiBefore;
	size				i;
	size				j;
	size				k;
	bool				bRemoved;

	pcFiles = &psRemoval->cFiles;
	for (i = 0; i < psRemoval->aiRemovedStarts.NumElements(); i++)
	{
		pcFiles->GetEdits(psRemoval->aszRemovedFiles.GetText(i))->Replace((size)psRemoval->aiRemovedStarts.GetValue(i), (size)psRemoval->aiRemovedEnds.GetValue(i), "");
	}
	for (i = 0; i < psRemoval->asOwn.NumElements(); i++)
	{
		psOwn = psRemoval->asOwn.Get(i);
		szText = pcFiles->GetText(psOwn->szFileName.Text());
		if (psRemoval->uiParameters == 1)
		{
			//No template any more; a member defined in a header is inline, as every file that has it defines it.
			pcFiles->GetEdits(psOwn->szFileName.Text())->Replace(psOwn->uiStart, psOwn->uiHeaderEnd, (psOwn->bMember && (FindSourceFileKind(psOwn->szFileName.Text()) == SFK_Header)) ? "inline " : "");
		}
		else
		{
			pcFiles->GetEdits(psOwn->szFileName.Text())->Replace(psOwn->uiParameterStart, psOwn->uiParameterEnd, "");
		}
		//The parameter's name, where it isn't in an argument that goes, nor in a comment or a string (CleanupPlan3 R16).
		for (j = psOwn->uiHeaderEnd; j < psOwn->uiEnd; j++)
		{
			uiEnd = j;
			if (SkipSourceNonCode(szText, psOwn->uiEnd, &uiEnd) != SOURCE_SKIPPED_NOTHING)
			{
				j = uiEnd - 1;
				continue;
			}
			if (!IsSourceNameChar(szText[j]) || IsSourceNameChar(szText[j - 1]))
			{
				continue;
			}
			uiEnd = FindIDENameEnd(szText, j);
			if ((uiEnd - j == psOwn->szParameter.Length()) && (strncmp(&szText[j], psOwn->szParameter.Text(), uiEnd - j) == 0))
			{
				bRemoved = false;
				for (k = 0; k < psRemoval->aiRemovedStarts.NumElements(); k++)
				{
					bRemoved |= (j >= (size)psRemoval->aiRemovedStarts.GetValue(k)) && (j < (size)psRemoval->aiRemovedEnds.GetValue(k)) && (StringInsensitiveCompare(psRemoval->aszRemovedFiles.GetText(k), psOwn->szFileName.Text()) == 0);
				}
				if (!bRemoved)
				{
					pcFiles->GetEdits(psOwn->szFileName.Text())->Replace(j, uiEnd, psRemoval->szArgument.Text());
				}
			}
			j = uiEnd;
		}
	}
	if (pcFiles->HasOverlap())
	{
		psRemoval->szProblem.Set(IDE_EDITS_OVERLAP);
		psRemoval->szProblem.Append('.');
		return false;
	}
	uiBefore = pcFiles->CountErrors(false);
	if (pcFiles->CountErrors(true) > uiBefore)
	{
		psRemoval->szProblem.Set("The code doesn't compile without it.");
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Remove Template Parameter's last phase: the edits made, as one undo,
// with hand written assembly's labels for the template's functions where
// it was its only parameter, and the class that was its name folded back
// into it; what was done in pszMessage (initialised).
//
//////////////////////////////////////////////////////////////////////////
void CIDETemplateParameter::ApplyRemoval(SIDEParameterRemoval* psRemoval, CChars* pszMessage)
{
	CIDEFileEdits	cFolded;
	CChars			szOne;
	CChars			szScope;
	CChars			szWas;
	size			uiLabels;
	size			uiUnsure;
	size			i;

	uiLabels = 0;
	mpcContent->GetEdit()->BeginUndoGroup();
	for (i = 0; (psRemoval->uiParameters == 1) && (i < psRemoval->aszMemberKeys.NumElements()); i++)
	{
		//It was the template's only parameter: hand written assembly's labels for its functions lose the
		//instance's argument ("_CTankTemplate__T_C6CGauge__Level" is "_CTankTemplate__Level").
		uiLabels += mpcContent->GetRename()->MoveAssembly(psRemoval->aszMemberKeys.GetText(i), psRemoval->szClassKey.Text(), &psRemoval->cFiles, &uiUnsure, true);
	}
	psRemoval->cFiles.Apply();
	szOne.Init();
	GetIDESymbolName(psRemoval->szClassKey.Text(), &szOne);
	pszMessage->Append("Removed the template parameter ")->Append(psRemoval->szWord)->Append(" from ")->Append(szOne)->Append(": it is ")->Append(psRemoval->szArgument);
	if (psRemoval->uiUses == 1)
	{
		pszMessage->Append(" in the one place the template is used.");
	}
	else
	{
		pszMessage->Append(" in all ")->Append((uint32)psRemoval->uiUses)->Append(" places the template is used.");
	}
	if (uiLabels > 0)
	{
		AppendIDECount(pszMessage->Append("  "), uiLabels, " label in assembly changed.", " labels in assembly changed.");
	}
	szOne.Kill();

	//A template no longer: the class that was its name gives it the name back.
	szOne.Init();
	if ((psRemoval->uiParameters == 1) && FoldNameClass(psRemoval->szClassKey.Text(), &szOne))
	{
		//Its labels in assembly have the name it has again.
		szScope.Init();
		szWas.Init();
		GetIDESymbolScope(psRemoval->szClassKey.Text(), &szScope);
		GetIDESymbolName(psRemoval->szClassKey.Text(), &szWas);
		cFolded.Init(mpcContent);
		if (mpcContent->GetRename()->RenameTypeInAssembly(szWas.Text(), szOne.Text(), szScope.Text(), &cFolded) > 0)
		{
			cFolded.Apply();
		}
		cFolded.Kill();
		szWas.Kill();
		szScope.Kill();
		pszMessage->Append("  It is ")->Append(szOne)->Append(" again, which was the class that was its name.");
	}
	szOne.Kill();
	mpcContent->GetEdit()->EndUndoGroup();
}
