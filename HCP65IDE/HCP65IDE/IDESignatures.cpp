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
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CPPSyntaxEnums.h"
#include "IDEContent.h"
#include "IDERename.h"
#include "IDESafeDelete.h"
#include "IDEIntroduceVariable.h"
#include "IDERenameAssembly.h"
#include "IDEText.h"
#include "IDESignatures.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESignatureSite::Init(void)
{
	szFileName.Init();
	szKey.Init();
	iLine = 0;
	iColumn = 0;
	memset(&sParameters, 0, sizeof(SCPPSyntaxRange));
	memset(&sReturn, 0, sizeof(SCPPSyntaxRange));
	bReturn = false;
	bDefinition = false;
	bFirst = false;
	szLabel.Init();
	uiNewName = 0;
	memset(&sAll, 0, sizeof(SCPPSyntaxRange));
	memset(&sName, 0, sizeof(SCPPSyntaxRange));
	memset(&sAfter, 0, sizeof(SCPPSyntaxRange));
	memset(&sBody, 0, sizeof(SCPPSyntaxRange));
	bBody = false;
	bInClass = false;
	bPure = false;
	szOwnName.Init();
	szQualifiers.Init();
	szOwnTemplate.Init();
	szClassQualifier.Init();
	szClassTemplate.Init();
	asParameters.Init();
	asReturns.Init();
	bReturnsRead = true;
	iUnreadReturn = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESignatureSite::Kill(void)
{
	size	i;

	asReturns.Kill();
	for (i = 0; i < asParameters.NumElements(); i++)
	{
		asParameters.Get(i)->szKey.Kill();
	}
	asParameters.Kill();
	szClassTemplate.Kill();
	szClassQualifier.Kill();
	szOwnTemplate.Kill();
	szQualifiers.Kill();
	szOwnName.Kill();
	szLabel.Kill();
	szKey.Kill();
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESignatureCall::Init(void)
{
	szFileName.Init();
	iLine = 0;
	iColumn = 0;
	memset(&sArguments, 0, sizeof(SCPPSyntaxRange));
	asArguments.Init();
	aiEffects.Init();
	bValueUsed = false;
	bBare = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESignatureCall::Kill(void)
{
	aiEffects.Kill();
	asArguments.Kill();
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESignature::Init(void)
{
	szKey.Init();
	szName.Init();
	bChangeable = false;
	szWhyNot.Init();
	uiOverrides = 0;
	uiFamily = 0;
	szFamily.Init();
	apsSites.Init();
	apsCalls.Init();
	asOtherUses.Init();
	aszOldTypes.Init();
	aszOldNames.Init();
	aszOldDefaults.Init();
	szOldReturn.Init();
	szOldName.Init();
	aszOverloads.Init();
	iCaretParameter = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESignature::Kill(void)
{
	size	i;

	aszOverloads.Kill();
	szOldName.Kill();
	szOldReturn.Kill();
	aszOldDefaults.Kill();
	aszOldNames.Kill();
	aszOldTypes.Kill();
	KillIDELocations(&asOtherUses);
	for (i = 0; i < apsCalls.NumElements(); i++)
	{
		apsCalls.GetPtr(i)->Kill();
		free(apsCalls.GetPtr(i));
	}
	apsCalls.Kill();
	for (i = 0; i < apsSites.NumElements(); i++)
	{
		apsSites.GetPtr(i)->Kill();
		free(apsSites.GetPtr(i));
	}
	apsSites.Kill();
	szFamily.Kill();
	szWhyNot.Kill();
	szName.Kill();
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The text of a range of szText, appended.
//
//////////////////////////////////////////////////////////////////////////
void AppendIDERangeText(const char* szText, SCPPSyntaxRange* psRange, CChars* pszDest)
{
	size	uiStart;
	size	uiEnd;

	FindIDERangeOffsets(szText, psRange, &uiStart, &uiEnd);
	if (uiEnd > uiStart)
	{
		pszDest->AppendSubString(szText, uiStart, uiEnd);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "File.cpp:12", appended.
//
//////////////////////////////////////////////////////////////////////////
void AppendIDEPlace(const char* szFileName, int32 iLine, CChars* pszDest)
{
	pszDest->Append(FindPathFileName(szFileName))->Append(':')->Append(iLine + 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESignatures::Init(CIDEContent* pcContent)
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
void CIDESignatures::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CIDERefactorUnits, mcUnits);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESignatures::Free(void)
{
	mcUnits.Kill();
}



//////////////////////////////////////////////////////////////////////////
//
// A declaration or definition of a function named at psLocation: where
// its parameters are, and each of them.  False, with why, if it can't be
// changed there: a macro made it, or what declares the name isn't a
// function's declarator.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESignatures::AddSite(SIDESignature* psSignature, SIDELocation* psLocation, const char* szKey, const char** pszWhyNot)
{
	CIDERefactorUnit*	pcUnit;
	SIDESignatureSite*	psSite;

	pcUnit = mcUnits.Get(psLocation->szFileName.Text());
	if (!pcUnit)
	{
		*pszWhyNot = "a file it is declared in couldn't be parsed";
		return false;
	}
	psSite = NewMalloc<SIDESignatureSite>();
	psSite->Init();
	if (!ReadSite(pcUnit, psLocation, szKey, psSite, pszWhyNot))
	{
		psSite->Kill();
		free(psSite);
		return false;
	}
	psSignature->apsSites.Add(psSite);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A declaration or definition of a function named at psLocation in the
// file pcUnit has parsed, read into psSite: where its parameters are and
// each of them, what it returns, and the rest of what it writes (its
// name, what follows its parameters, its body, its template<...>, and in
// its class what its name is written after outside it).  False, with
// why, if a macro made it or what declares the name isn't a function's
// declarator.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESignatures::ReadSite(CIDERefactorUnit* pcUnit, SIDELocation* psLocation, const char* szKey, SIDESignatureSite* psSite, const char** pszWhyNot)
{
	CCPPSyntaxDeclarator*		pcDeclarator;
	CCPPSyntaxFunctionSuffix*	pcSuffix;
	CCPPSyntaxClassSpecifier*	pcClass;

	pcDeclarator = FindSiteDeclarator(pcUnit, psLocation);
	pcSuffix = pcDeclarator ? pcDeclarator->GetFunctionSuffix() : NULL;
	if (!pcSuffix)
	{
		*pszWhyNot = "a declaration of it is made by a macro, is left out by the configuration, or isn't a function's";
		return false;
	}
	if (!ReadSiteParentheses(pcUnit, psLocation, szKey, pcSuffix, psSite))
	{
		*pszWhyNot = "a declaration of it has its parameters made by a macro";
		return false;
	}
	if (!ReadSiteOuter(pcUnit, pcDeclarator, psSite, &pcClass))
	{
		*pszWhyNot = "a declaration of it is partly made by a macro";
		return false;
	}
	ReadClassQualifier(pcUnit, pcClass, psSite);
	ReadSiteReturn(pcUnit, pcDeclarator, psSite);
	return ReadWrittenParameters(pcUnit, psLocation, pcSuffix, psSite, pszWhyNot);
}


//////////////////////////////////////////////////////////////////////////
//
// The outermost declarator around the name at psLocation: the
// function's, if it is one.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxDeclarator* CIDESignatures::FindSiteDeclarator(CIDERefactorUnit* pcUnit, SIDELocation* psLocation)
{
	CCPPSyntax*	pcNode;
	int32		iToken;

	iToken = pcUnit->FindTokenAt(psLocation->iLine, psLocation->iColumn);
	pcNode = pcUnit->FindNodeOfTokens(iToken, iToken);
	return pcUnit->FindOutermostDeclarator(pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// Where its parameters are, between its parentheses, and what follows
// them: const and the like (szQualifiers), and override and final.
// False if a macro made its parentheses.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESignatures::ReadSiteParentheses(CIDERefactorUnit* pcUnit, SIDELocation* psLocation, const char* szKey, CCPPSyntaxFunctionSuffix* pcSuffix, SIDESignatureSite* psSite)
{
	SCPPSyntaxRange	sOpen;
	SCPPSyntaxRange	sClose;
	SCPPSyntaxRange	sRange;
	int32			iToken;
	int32			iClose;
	int32			iDepth;

	//Its parentheses: the suffix's first token, and the one that closes it.
	iClose = -1;
	iDepth = 0;
	for (iToken = pcSuffix->miFirstToken; iToken <= pcSuffix->miLastToken; iToken++)
	{
		if (pcUnit->IsToken(iToken, "("))
		{
			iDepth++;
		}
		else if (pcUnit->IsToken(iToken, ")"))
		{
			iDepth--;
			if (iDepth == 0)
			{
				iClose = iToken;
				break;
			}
		}
	}
	if (!pcUnit->IsToken(pcSuffix->miFirstToken, "(") || (iClose < 0) || !pcUnit->GetTokensRange(pcSuffix->miFirstToken, pcSuffix->miFirstToken, &sOpen) || !pcUnit->GetTokensRange(iClose, iClose, &sClose))
	{
		return false;
	}

	psSite->szFileName.Set(psLocation->szFileName);
	psSite->szKey.Set(szKey);
	psSite->iLine = psLocation->iLine;
	psSite->iColumn = psLocation->iColumn;
	psSite->bDefinition = (psLocation->uiRole == CPPIR_Definition);
	psSite->sParameters.iLine = sOpen.iEndLine;
	psSite->sParameters.iColumn = sOpen.iEndColumn;
	psSite->sParameters.iEndLine = sClose.iLine;
	psSite->sParameters.iEndColumn = sClose.iColumn;

	//What follows its parameters: const and the like, which a definition outside its class writes too, and override
	//and final, which it doesn't.
	psSite->sAfter.iLine = sClose.iEndLine;
	psSite->sAfter.iColumn = sClose.iEndColumn;
	psSite->sAfter.iEndLine = sClose.iEndLine;
	psSite->sAfter.iEndColumn = sClose.iEndColumn;
	if ((pcSuffix->miLastToken > iClose) && pcUnit->GetTokensRange(iClose + 1, pcSuffix->miLastToken, &sRange))
	{
		psSite->sAfter.iEndLine = sRange.iEndLine;
		psSite->sAfter.iEndColumn = sRange.iEndColumn;
	}
	for (iToken = iClose + 1; iToken <= pcSuffix->miLastToken; iToken++)
	{
		if (!pcUnit->IsToken(iToken, "override") && !pcUnit->IsToken(iToken, "final"))
		{
			psSite->szQualifiers.Append(' ');
			pcUnit->AppendTokens(iToken, iToken, &psSite->szQualifiers);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// All of it (sAll), its body, its own template<...>, whether it is pure
// and whether it is in its class (*ppcClass, NULL if it isn't).  False if
// a macro made part of it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESignatures::ReadSiteOuter(CIDERefactorUnit* pcUnit, CCPPSyntaxDeclarator* pcDeclarator, SIDESignatureSite* psSite, CCPPSyntaxClassSpecifier** ppcClass)
{
	CCPPSyntax*						pcOuter;
	CCPPSyntaxInitDeclarator*		pcInit;
	CCPPSyntaxClassSpecifier*		pcClass;
	CCPPSyntaxTemplateDeclaration*	pcTemplate;
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CChars							szPart;

	pcOuter = pcUnit->FindDeclarationOf(pcDeclarator, &pcInit);
	psSite->bPure = pcInit && (pcInit->meInitializer == CPPI_Equals);
	if (pcOuter && (pcOuter->GetKind() == CPPS_FunctionDefinition))
	{
		pcDefinition = (CCPPSyntaxFunctionDefinition*)pcOuter;
		psSite->bBody = (pcDefinition->meBody == CPPFB_Body) && pcDefinition->mpcBody && pcUnit->GetRange(pcDefinition->mpcBody, &psSite->sBody);
		if (psSite->bBody)
		{
			ReadSiteReturns(pcUnit, pcDefinition->mpcBody, psSite);
		}
	}
	pcClass = pcOuter ? (CCPPSyntaxClassSpecifier*)pcUnit->FindAncestor(pcOuter, CPPS_ClassSpecifier) : NULL;
	psSite->bInClass = (pcClass != NULL);
	while (pcOuter && pcOuter->mpcParent && (pcOuter->mpcParent->GetKind() == CPPS_TemplateDeclaration))
	{
		pcTemplate = (CCPPSyntaxTemplateDeclaration*)pcOuter->mpcParent;
		szPart.Init();
		pcUnit->AppendTokens(pcTemplate->miFirstToken, pcOuter->miFirstToken - 1, &szPart);
		szPart.Append(psSite->szOwnTemplate.Empty() ? "" : "\n");
		psSite->szOwnTemplate.Insert(0, &szPart);
		szPart.Kill();
		pcOuter = pcTemplate;
	}
	*ppcClass = pcClass;
	return pcOuter && pcUnit->GetRange(pcOuter, &psSite->sAll);
}


//Finds the return statements under a node that return something, but not a lambda's, nor those of the functions of
//a class declared there: they return from something else.
class CIDEReturnFinder : public CCPPSyntaxChildVisitor
{
public:
	CArrayTemplatePtr<CCPPSyntaxReturnStatement>	mapcReturns;

	void	Look(CCPPSyntax* pcNode)
	{
		ECPPSyntax	eKind;

		eKind = pcNode->GetKind();
		if ((eKind == CPPS_LambdaExpression) || (eKind == CPPS_ClassSpecifier))
		{
			return;
		}
		if ((eKind == CPPS_ReturnStatement) && ((CCPPSyntaxReturnStatement*)pcNode)->mpcValue)
		{
			mapcReturns.Add((CCPPSyntaxReturnStatement*)pcNode);
		}
		pcNode->VisitFields(this);
	}

	void	Visit(CCPPSyntax* pcChild) override	{ Look(pcChild); }
};


//////////////////////////////////////////////////////////////////////////
//
// A definition's body's returns of something (SIDESignatureReturn): where
// each is, whether what it returns does something, and where it stands
// in the body.  One a macro makes can't be read: the site says so
// (bReturnsRead), with its line.
//
//////////////////////////////////////////////////////////////////////////
void CIDESignatures::ReadSiteReturns(CIDERefactorUnit* pcUnit, CCPPSyntax* pcBody, SIDESignatureSite* psSite)
{
	CIDEReturnFinder				cFinder;
	CIDEEffectFinder				cEffects;
	CCPPSyntaxReturnStatement*		pcReturn;
	CCPPSyntaxBinaryExpression*		pcBinary;
	CCPPSyntaxCompoundStatement*	pcBlock;
	SIDESignatureReturn				sReturn;
	SCPPSyntaxRange					sRange;
	size							i;
	bool							bLeft;
	bool							bRight;

	cFinder.mapcReturns.Init();
	cFinder.Look(pcBody);
	pcBlock = (pcBody->GetKind() == CPPS_CompoundStatement) ? (CCPPSyntaxCompoundStatement*)pcBody : NULL;
	for (i = 0; i < cFinder.mapcReturns.NumElements(); i++)
	{
		pcReturn = cFinder.mapcReturns.GetPtr(i);
		memset(&sReturn, 0, sizeof(SIDESignatureReturn));
		if (!pcUnit->GetRange(pcReturn, &sReturn.sStatement) || !(pcUnit->GetRange(pcReturn->mpcValue, &sReturn.sValue) || pcUnit->GetEnclosedRange(pcReturn->mpcValue, &sReturn.sValue)))
		{
			if (psSite->bReturnsRead)
			{
				psSite->bReturnsRead = false;
				psSite->iUnreadReturn = pcUnit->GetTokensRange(pcReturn->miFirstToken, pcReturn->miFirstToken, &sRange) ? sRange.iLine : psSite->iLine;
			}
			continue;
		}
		cEffects.mbEffects = false;
		cEffects.Look(pcReturn->mpcValue);
		sReturn.uiShape = cEffects.mbEffects ? IDE_RETURN_EFFECTS : IDE_RETURN_PLAIN;
		pcBinary = (pcReturn->mpcValue->GetKind() == CPPS_BinaryExpression) ? (CCPPSyntaxBinaryExpression*)pcReturn->mpcValue : NULL;
		if (cEffects.mbEffects && pcBinary && pcBinary->mpcLeft && pcBinary->mpcRight && ((pcBinary->meOperator == CT_LogicalAnd) || (pcBinary->meOperator == CT_LogicalOr)))
		{
			cEffects.mbEffects = false;
			cEffects.Look(pcBinary->mpcLeft);
			bLeft = cEffects.mbEffects;
			cEffects.mbEffects = false;
			cEffects.Look(pcBinary->mpcRight);
			bRight = cEffects.mbEffects;
			if (!bLeft && bRight && pcUnit->GetRange(pcBinary->mpcLeft, &sReturn.sLeft) && pcUnit->GetRange(pcBinary->mpcRight, &sReturn.sRight))
			{
				sReturn.uiShape = (pcBinary->meOperator == CT_LogicalAnd) ? IDE_RETURN_AND : IDE_RETURN_OR;
				sReturn.bLeftBracketed = (pcBinary->mpcLeft->GetKind() == CPPS_ParenthesisedExpression);
			}
		}
		sReturn.bInBlock = pcReturn->mpcParent && (pcReturn->mpcParent->GetKind() == CPPS_CompoundStatement);
		sReturn.bLast = pcBlock && (pcBlock->macpStatements.NumElements() > 0) && (pcBlock->macpStatements.GetPtr(pcBlock->macpStatements.NumElements() - 1) == pcReturn);
		psSite->asReturns.Add(&sReturn);
	}
	cFinder.mapcReturns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In its class: the classes and namespaces it is in (szClassQualifier),
// each a class template's with its parameters' names, and the
// template<...> of each (szClassTemplate).
//
//////////////////////////////////////////////////////////////////////////
void CIDESignatures::ReadClassQualifier(CIDERefactorUnit* pcUnit, CCPPSyntaxClassSpecifier* pcClass, SIDESignatureSite* psSite)
{
	CCPPSyntax*						pcNode;
	CCPPSyntax*						pcParent;
	CCPPSyntaxTemplateDeclaration*	pcTemplate;
	CCPPSyntaxName*					pcName;
	CChars							szPart;
	CChars							szArguments;
	bool							bClassFound;
	int32							iToken;
	size							i;

	bClassFound = false;
	for (pcParent = pcClass; pcParent; pcParent = pcParent->mpcParent)
	{
		szPart.Init();
		if ((pcParent->GetKind() == CPPS_ClassSpecifier) && ((CCPPSyntaxClassSpecifier*)pcParent)->mpcName)
		{
			pcUnit->AppendTokens(((CCPPSyntaxClassSpecifier*)pcParent)->mpcName->miFirstToken, ((CCPPSyntaxClassSpecifier*)pcParent)->mpcName->miLastToken, &szPart);
			bClassFound = true;
		}
		else if ((pcParent->GetKind() == CPPS_Namespace) && (((CCPPSyntaxNamespace*)pcParent)->miName >= 0))
		{
			pcUnit->AppendTokens(((CCPPSyntaxNamespace*)pcParent)->miName, ((CCPPSyntaxNamespace*)pcParent)->miName, &szPart);
		}
		else if ((pcParent->GetKind() == CPPS_TemplateDeclaration) && bClassFound)
		{
			//The class just named is a template: its parameters' names after it, and its template<...>.
			pcTemplate = (CCPPSyntaxTemplateDeclaration*)pcParent;
			szArguments.Init("<");
			for (i = 0; i < pcTemplate->macpParameters.NumElements(); i++)
			{
				szArguments.Append((i > 0) ? ", " : "");
				pcNode = pcTemplate->macpParameters.GetPtr(i);
				if (pcNode->GetKind() == CPPS_TypeParameter)
				{
					pcUnit->AppendTokens(((CCPPSyntaxTypeParameter*)pcNode)->miName, ((CCPPSyntaxTypeParameter*)pcNode)->miName, &szArguments);
				}
				else if ((pcNode->GetKind() == CPPS_Parameter) && ((CCPPSyntaxParameter*)pcNode)->mpcDeclarator && ((CCPPSyntaxParameter*)pcNode)->mpcDeclarator->GetName())
				{
					pcName = ((CCPPSyntaxParameter*)pcNode)->mpcDeclarator->GetName();
					pcUnit->AppendTokens(pcName->miFirstToken, pcName->miLastToken, &szArguments);
				}
			}
			szArguments.Append(">");
			//After the class's name, which is the qualifier's first part so far.
			iToken = (int32)psSite->szClassQualifier.Find("::");
			psSite->szClassQualifier.Insert((iToken >= 0) ? (size)iToken : psSite->szClassQualifier.Length(), &szArguments);
			szArguments.Kill();
			if (pcTemplate->mpcDeclaration)
			{
				szArguments.Init();
				pcUnit->AppendTokens(pcTemplate->miFirstToken, pcTemplate->mpcDeclaration->miFirstToken - 1, &szArguments);
				szArguments.Append(psSite->szClassTemplate.Empty() ? "" : "\n");
				psSite->szClassTemplate.Insert(0, &szArguments);
				szArguments.Kill();
			}
			bClassFound = false;
		}
		if (!szPart.Empty())
		{
			szPart.Append("::");
			psSite->szClassQualifier.Insert(0, &szPart);
		}
		szPart.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What it returns (sReturn): from the first of its specifiers that is of
// its type (not virtual, static and the like, which come first) to its
// name; and its name (sName, szOwnName).
//
//////////////////////////////////////////////////////////////////////////
void CIDESignatures::ReadSiteReturn(CIDERefactorUnit* pcUnit, CCPPSyntaxDeclarator* pcDeclarator, SIDESignatureSite* psSite)
{
	CCPPSyntax*					pcNode;
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPSyntaxName*				pcName;
	SCPPSyntaxRange				sOpen;
	SCPPSyntaxRange				sClose;
	int32						iToken;
	bool						bStorage;
	size						i;

	pcSpecifiers = NULL;
	pcNode = pcDeclarator->mpcParent;
	if (pcNode && (pcNode->GetKind() == CPPS_InitDeclarator))
	{
		pcNode = pcNode->mpcParent;
	}
	if (pcNode && (pcNode->GetKind() == CPPS_SimpleDeclaration))
	{
		pcSpecifiers = ((CCPPSyntaxSimpleDeclaration*)pcNode)->mpcSpecifiers;
	}
	else if (pcNode && (pcNode->GetKind() == CPPS_FunctionDefinition))
	{
		pcSpecifiers = ((CCPPSyntaxFunctionDefinition*)pcNode)->mpcSpecifiers;
	}
	pcName = pcDeclarator->GetName();
	if (pcName && pcName->GetLast())
	{
		pcUnit->GetRange(pcName, &psSite->sName);
		pcUnit->AppendTokens(pcName->GetLast()->miFirstToken, pcName->GetLast()->miLastToken, &psSite->szOwnName);
	}
	if (pcSpecifiers && (pcSpecifiers->miFirstToken >= 0) && pcName)
	{
		for (iToken = pcSpecifiers->miFirstToken; iToken <= pcSpecifiers->miLastToken; iToken++)
		{
			bStorage = false;
			for (i = 0; i < NumIDENotTypeWords(); i++)
			{
				bStorage |= pcUnit->IsToken(iToken, GetIDENotTypeWord(i));
			}
			if (!bStorage)
			{
				break;
			}
		}
		if ((iToken <= pcSpecifiers->miLastToken) && pcUnit->GetTokensRange(iToken, iToken, &sOpen) && pcUnit->GetRange(pcName, &sClose))
		{
			psSite->sReturn.iLine = sOpen.iLine;
			psSite->sReturn.iColumn = sOpen.iColumn;
			psSite->sReturn.iEndLine = sClose.iLine;
			psSite->sReturn.iEndColumn = sClose.iColumn;
			psSite->bReturn = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each parameter as it is written: all of it, its name or where one would
// go, and its default value.  A parameter a macro makes part of
// ("CFoo* pcFoo = NULL") is what is written between its commas, as text.
// False, with why, if a macro makes the list's commas or a parameter's
// name: where its body uses it can't be found then.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESignatures::ReadWrittenParameters(CIDERefactorUnit* pcUnit, SIDELocation* psLocation, CCPPSyntaxFunctionSuffix* pcSuffix, SIDESignatureSite* psSite, const char** pszWhyNot)
{
	CCPPSyntaxParameter*	pcParameter;
	CCPPSyntaxName*			pcName;
	SIDEWrittenParameter*	psWritten;
	SCPPSyntaxRange			sRange;
	int32					iEquals;
	size					i;
	uint8					uiKind;

	for (i = 0; i < pcSuffix->macpParameters.NumElements(); i++)
	{
		pcParameter = (CCPPSyntaxParameter*)pcSuffix->macpParameters.GetPtr(i);
		if ((pcSuffix->macpParameters.NumElements() == 1) && (pcParameter->miFirstToken == pcParameter->miLastToken) && pcUnit->IsToken(pcParameter->miFirstToken, "void"))
		{
			//(void): no parameters.
			break;
		}
		if ((pcParameter->GetKind() != CPPS_Parameter) || !pcUnit->GetArgumentRange(pcParameter, &sRange))
		{
			*pszWhyNot = "a declaration of it has its parameters made by a macro";
			return false;
		}
		psWritten = psSite->asParameters.Add();
		psWritten->sAll = sRange;
		psWritten->szKey.Init();
		psWritten->bName = false;
		psWritten->bDefault = false;

		psWritten->sDefault = sRange;
		psWritten->sDefault.iLine = sRange.iEndLine;
		psWritten->sDefault.iColumn = sRange.iEndColumn;
		if (pcParameter->mpcDefault && pcUnit->GetRange(pcParameter->mpcDefault, &sRange))
		{
			//From its =, the token before it.
			iEquals = pcParameter->mpcDefault->miFirstToken - 1;
			psWritten->sDefault = sRange;
			if (ComesBeforeIDEPlace(psWritten->sAll.iEndLine, psWritten->sAll.iEndColumn, sRange.iEndLine, sRange.iEndColumn))
			{
				psWritten->sAll.iEndLine = sRange.iEndLine;
				psWritten->sAll.iEndColumn = sRange.iEndColumn;
			}
			if (pcUnit->IsToken(iEquals, "=") && pcUnit->GetTokensRange(iEquals, iEquals, &sRange))
			{
				psWritten->sDefault.iLine = sRange.iLine;
				psWritten->sDefault.iColumn = sRange.iColumn;
			}
			psWritten->bDefault = true;
		}
		else if (pcParameter->mpcDefault && pcUnit->IsToken(pcParameter->mpcDefault->miFirstToken - 1, "=") &&
				 pcUnit->GetTokensRange(pcParameter->mpcDefault->miFirstToken - 1, pcParameter->mpcDefault->miFirstToken - 1, &sRange))
		{
			//A default value a macro makes (= NULL): from its = to the parameter's end.
			psWritten->sDefault = psWritten->sAll;
			psWritten->sDefault.iLine = sRange.iLine;
			psWritten->sDefault.iColumn = sRange.iColumn;
			psWritten->bDefault = true;
		}

		//Its name, or where one would go: before its default value.
		psWritten->sName.iLine = psWritten->sDefault.iLine;
		psWritten->sName.iColumn = psWritten->sDefault.iColumn;
		psWritten->sName.iEndLine = psWritten->sDefault.iLine;
		psWritten->sName.iEndColumn = psWritten->sDefault.iColumn;
		pcName = pcParameter->mpcDeclarator ? pcParameter->mpcDeclarator->GetName() : NULL;
		if (pcName && pcUnit->GetRange(pcName, &sRange))
		{
			psWritten->sName = sRange;
			psWritten->bName = true;
			mpcContent->GetCodeModel()->GetSymbolAt(psLocation->szFileName.Text(), sRange.iLine, sRange.iColumn, &psWritten->szKey, &uiKind);
		}
		else if (pcName)
		{
			*pszWhyNot = "a declaration of it has a parameter's name made by a macro";
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many parameters a function's key has ("CBox::CBox(int, int)" two,
// "CBox::CBox()" none).
//
//////////////////////////////////////////////////////////////////////////
static size CountIDEKeyParameters(const char* szKey)
{
	const char*	szOpen;
	size		uiCount;
	size		i;
	int			iDepth;
	bool		bAny;

	szOpen = strchr(szKey, '(');
	if (!szOpen)
	{
		return 0;
	}
	uiCount = 0;
	iDepth = 0;
	bAny = false;
	for (i = 1; (szOpen[i] != '\0') && !((szOpen[i] == ')') && (iDepth == 0)); i++)
	{
		iDepth += ((szOpen[i] == '(') || (szOpen[i] == '<')) ? 1 : (((szOpen[i] == ')') || (szOpen[i] == '>')) ? -1 : 0);
		uiCount += ((szOpen[i] == ',') && (iDepth == 0)) ? 1 : 0;
		bAny = bAny || ((szOpen[i] != ' ') && (szOpen[i] != '\t'));
	}
	return bAny ? uiCount + 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the constructor is the one an object made with uiArguments
// arguments is made with: it can take that many, with its default values
// or without, and no other constructor of its class has that many
// parameters (the count is all there is to go by).
//
//////////////////////////////////////////////////////////////////////////
bool CIDESignatures::TakesArguments(SIDESignature* psSignature, size uiArguments)
{
	SIDESignatureSite*	psSite;
	size				uiTotal;
	size				uiDefaults;
	size				uiSiteDefaults;
	size				i;
	size				j;

	uiTotal = (psSignature->apsSites.NumElements() > 0) ? psSignature->apsSites.GetPtr(0)->asParameters.NumElements() : 0;
	uiDefaults = 0;
	for (i = 0; i < psSignature->apsSites.NumElements(); i++)
	{
		psSite = psSignature->apsSites.GetPtr(i);
		uiSiteDefaults = 0;
		for (j = 0; j < psSite->asParameters.NumElements(); j++)
		{
			uiSiteDefaults += psSite->asParameters.Get(j)->bDefault ? 1 : 0;
		}
		uiDefaults = (uiSiteDefaults > uiDefaults) ? uiSiteDefaults : uiDefaults;
	}
	if ((uiArguments > uiTotal) || (uiArguments + uiDefaults < uiTotal))
	{
		return false;
	}
	for (i = 0; i < psSignature->aszOverloads.NumElements(); i++)
	{
		if (!psSignature->aszOverloads.Get(i)->Equals(psSignature->szKey) && (CountIDEKeyParameters(psSignature->aszOverloads.GetText(i)) == uiArguments))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An object made with no brackets at all ("CBox cBox;", "new CBox"), as
// a call of the constructor with no arguments, if it is the one that
// takes none: iLastToken is what the brackets would follow.  If its
// place can't be read (a macro makes it) it is another use at psWhere.
//
//////////////////////////////////////////////////////////////////////////
void CIDESignatures::AddBareObject(SIDESignature* psSignature, CIDERefactorUnit* pcUnit, int32 iLastToken, SIDELocation* psWhere)
{
	SIDESignatureCall*	psCall;
	SCPPSyntaxRange		sRange;
	size				i;

	if (!TakesArguments(psSignature, 0))
	{
		return;
	}
	if (!pcUnit->GetTokensRange(iLastToken, iLastToken, &sRange))
	{
		AddUnreadConstruction(psSignature, psWhere);
		return;
	}
	for (i = 0; i < psSignature->apsCalls.NumElements(); i++)
	{
		psCall = psSignature->apsCalls.GetPtr(i);
		if ((psCall->sArguments.iLine == sRange.iEndLine) && (psCall->sArguments.iColumn == sRange.iEndColumn) && psCall->szFileName.Equals(psWhere->szFileName))
		{
			return;
		}
	}
	psCall = NewMalloc<SIDESignatureCall>();
	psCall->Init();
	psCall->szFileName.Set(psWhere->szFileName);
	psCall->iLine = sRange.iLine;
	psCall->iColumn = sRange.iColumn;
	psCall->sArguments.iLine = sRange.iEndLine;
	psCall->sArguments.iColumn = sRange.iEndColumn;
	psCall->sArguments.iEndLine = sRange.iEndLine;
	psCall->sArguments.iEndColumn = sRange.iEndColumn;
	psCall->bValueUsed = true;
	psCall->bBare = true;
	psSignature->apsCalls.Add(psCall);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's initialiser, "(3, 4)" or "{3, 4}", as a call of the
// constructor: its arguments are the call's.  Only if they are as many as
// the constructor can take, and no other constructor of the class takes
// that many (which one is meant is told by the count alone).  One that is
// the constructor's but can't be read, a macro making its brackets or an
// argument, is another use of it at psWhere (AddUnreadConstruction), as a
// call like that is.
//
//////////////////////////////////////////////////////////////////////////
void CIDESignatures::AddInitializer(SIDESignature* psSignature, CIDERefactorUnit* pcUnit, CCPPSyntax* pcInitializer, const char* szFileName, SIDELocation* psWhere)
{
	CArraySyntax*		papcElements;
	SIDESignatureCall*	psCall;
	CIDEEffectFinder	cEffects;
	SCPPSyntaxRange		sOpen;
	SCPPSyntaxRange		sClose;
	SCPPSyntaxRange		sRange;
	size				i;

	if (!pcInitializer)
	{
		return;
	}
	if (pcInitializer->GetKind() == CPPS_ParenthesisedInitializer)
	{
		papcElements = &((CCPPSyntaxParenthesisedInitializer*)pcInitializer)->macpElements;
	}
	else if (pcInitializer->GetKind() == CPPS_InitializerList)
	{
		papcElements = &((CCPPSyntaxInitializerList*)pcInitializer)->macpElements;
	}
	else
	{
		return;
	}
	if (!(pcUnit->IsToken(pcInitializer->miFirstToken, "(") || pcUnit->IsToken(pcInitializer->miFirstToken, "{")) || !TakesArguments(psSignature, papcElements->NumElements()))
	{
		return;
	}
	if (!pcUnit->GetTokensRange(pcInitializer->miFirstToken, pcInitializer->miFirstToken, &sOpen) || !pcUnit->GetTokensRange(pcInitializer->miLastToken, pcInitializer->miLastToken, &sClose))
	{
		AddUnreadConstruction(psSignature, psWhere);
		return;
	}
	for (i = 0; i < psSignature->apsCalls.NumElements(); i++)
	{
		psCall = psSignature->apsCalls.GetPtr(i);
		if ((psCall->sArguments.iLine == sOpen.iEndLine) && (psCall->sArguments.iColumn == sOpen.iEndColumn) && psCall->szFileName.Equals(szFileName))
		{
			return;
		}
	}

	psCall = NewMalloc<SIDESignatureCall>();
	psCall->Init();
	psCall->szFileName.Set(szFileName);
	psCall->iLine = sOpen.iLine;
	psCall->iColumn = sOpen.iColumn;
	psCall->sArguments.iLine = sOpen.iEndLine;
	psCall->sArguments.iColumn = sOpen.iEndColumn;
	psCall->sArguments.iEndLine = sClose.iLine;
	psCall->sArguments.iEndColumn = sClose.iColumn;
	for (i = 0; i < papcElements->NumElements(); i++)
	{
		if (!pcUnit->GetArgumentRange(papcElements->GetPtr(i), &sRange))
		{
			psCall->Kill();
			free(psCall);
			AddUnreadConstruction(psSignature, psWhere);
			return;
		}
		psCall->asArguments.Add(&sRange);
		cEffects.mbEffects = false;
		cEffects.Look(papcElements->GetPtr(i));
		psCall->aiEffects.Add(cEffects.mbEffects ? 1 : 0);
	}
	psCall->bValueUsed = true;
	psSignature->apsCalls.Add(psCall);
}


//////////////////////////////////////////////////////////////////////////
//
// An object made with the constructor whose arguments can't be read (a
// macro makes them): psWhere is one of the constructor's other uses, which
// are shown and not changed, unless it is one already.
//
//////////////////////////////////////////////////////////////////////////
void CIDESignatures::AddUnreadConstruction(SIDESignature* psSignature, SIDELocation* psWhere)
{
	SIDELocation*	psUse;
	size			i;

	for (i = 0; i < psSignature->asOtherUses.NumElements(); i++)
	{
		psUse = psSignature->asOtherUses.Get(i);
		if ((psUse->iLine == psWhere->iLine) && (psUse->iColumn == psWhere->iColumn) && psUse->szFileName.Equals(psWhere->szFileName))
		{
			return;
		}
	}
	psSignature->asOtherUses.Add()->Init(psWhere);
}


//////////////////////////////////////////////////////////////////////////
//
// A place the constructor's class is named: if an object is made there
// with arguments, they are a call of the constructor (AddInitializer).
// A variable ("CBox cBox(3, 4);", "CBox cBox{3, 4};"), new, a temporary,
// a base's initialiser in a constructor, and, for a data member of the
// class's type, its initialiser in each constructor that has one.
//
//////////////////////////////////////////////////////////////////////////
void CIDESignatures::AddConstruction(SIDESignature* psSignature, SIDELocation* psLocation)
{
	CIDECodeModel*					pcModel;
	CIDERefactorUnit*				pcUnit;
	CIDERefactorUnit*				pcOtherUnit;
	CArrayIDELocations				asLocations;
	SIDELocation*					psUse;
	CCPPSyntax*						pcNode;
	CCPPSyntax*						pcUp;
	CCPPSyntax*						pcType;
	CCPPSyntax*						pcMember;
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	CCPPSyntaxInitDeclarator*		pcInit;
	CCPPSyntaxDeclarator*			pcDeclarator;
	SCPPSyntaxRange					sRange;
	CChars							szKey;
	size							i;
	size							j;
	int32							iToken;
	int32							iUse;
	uint8							uiKind;

	pcModel = mpcContent->GetCodeModel();
	pcUnit = mcUnits.Get(psLocation->szFileName.Text());
	if (!pcUnit)
	{
		return;
	}
	iToken = pcUnit->FindTokenAt(psLocation->iLine, psLocation->iColumn);
	pcNode = (iToken >= 0) ? pcUnit->FindNodeOfTokens(iToken, iToken) : NULL;
	for (pcUp = pcNode; pcUp; pcUp = pcUp->mpcParent)
	{
		pcType = NULL;
		switch (pcUp->GetKind())
		{
		case CPPS_ConstructExpression:
			pcType = ((CCPPSyntaxConstructExpression*)pcUp)->mpcType;
			if (pcType && (pcType->miFirstToken <= iToken) && (pcType->miLastToken >= iToken))
			{
				AddInitializer(psSignature, pcUnit, ((CCPPSyntaxConstructExpression*)pcUp)->mpcInitializer, psLocation->szFileName.Text(), psLocation);
			}
			return;
		case CPPS_NewExpression:
			pcType = ((CCPPSyntaxNewExpression*)pcUp)->mpcType;
			if (pcType && (pcType->miFirstToken <= iToken) && (pcType->miLastToken >= iToken) && (((CCPPSyntaxNewExpression*)pcUp)->macpArraySizes.NumElements() == 0))
			{
				if (((CCPPSyntaxNewExpression*)pcUp)->mpcInitializer)
				{
					AddInitializer(psSignature, pcUnit, ((CCPPSyntaxNewExpression*)pcUp)->mpcInitializer, psLocation->szFileName.Text(), psLocation);
				}
				else if (pcUp->miLastToken == pcType->miLastToken)
				{
					AddBareObject(psSignature, pcUnit, pcType->miLastToken, psLocation);
				}
			}
			return;
		case CPPS_MemberInitializer:
			pcType = ((CCPPSyntaxMemberInitializer*)pcUp)->mpcName;
			if (pcType && (pcType->miFirstToken <= iToken) && (pcType->miLastToken >= iToken))
			{
				AddInitializer(psSignature, pcUnit, ((CCPPSyntaxMemberInitializer*)pcUp)->mpcInitializer, psLocation->szFileName.Text(), psLocation);
			}
			return;
		case CPPS_CallExpression:
			//A temporary read as a call of the class's name.
			if (((CCPPSyntaxCallExpression*)pcUp)->mpcCallee && (((CCPPSyntaxCallExpression*)pcUp)->mpcCallee->miLastToken == iToken))
			{
				AddCall(psSignature, psLocation);
				return;
			}
			break;
		case CPPS_SimpleDeclaration:
			pcDeclaration = (CCPPSyntaxSimpleDeclaration*)pcUp;
			if (!pcDeclaration->mpcSpecifiers || (pcDeclaration->mpcSpecifiers->miFirstToken > iToken) || (pcDeclaration->mpcSpecifiers->miLastToken < iToken))
			{
				return;
			}
			for (i = 0; i < pcDeclaration->macpDeclarators.NumElements(); i++)
			{
				pcInit = (pcDeclaration->macpDeclarators.GetPtr(i)->GetKind() == CPPS_InitDeclarator) ? (CCPPSyntaxInitDeclarator*)pcDeclaration->macpDeclarators.GetPtr(i) : NULL;
				pcDeclarator = pcInit ? pcInit->mpcDeclarator : (CCPPSyntaxDeclarator*)pcDeclaration->macpDeclarators.GetPtr(i);
				if (!pcDeclarator || (pcDeclarator->GetKind() != CPPS_Declarator) || (pcDeclarator->NumPointers() > 0) || pcDeclarator->IsFunction() || (pcDeclarator->macpSuffixes.NumElements() > 0) ||
					!pcDeclarator->GetName())
				{
					continue;
				}
				if (pcInit && pcInit->mpcInitializer)
				{
					AddInitializer(psSignature, pcUnit, pcInit->mpcInitializer, psLocation->szFileName.Text(), psLocation);
				}

				//A data member: its initialiser in each constructor that names it.  A variable with no brackets is made
				//with no arguments (not one only declared, with extern).
				szKey.Init();
				asLocations.Init();
				uiKind = 0;
				if (pcUnit->GetTokensRange(pcDeclarator->GetName()->miFirstToken, pcDeclarator->GetName()->miFirstToken, &sRange) &&
					pcModel->GetSymbolAt(psLocation->szFileName.Text(), sRange.iLine, sRange.iColumn, &szKey, &uiKind) && (uiKind == CPPSK_Field))
				{
					pcModel->GetSymbolLocations(szKey.Text(), &asLocations, &uiKind);
				}
				else if ((uiKind == CPPSK_Variable) && !(pcInit && pcInit->mpcInitializer) && !pcUnit->IsToken(pcDeclaration->miFirstToken, "extern"))
				{
					AddBareObject(psSignature, pcUnit, pcDeclarator->GetName()->miLastToken, psLocation);
				}
				for (j = 0; j < asLocations.NumElements(); j++)
				{
					psUse = asLocations.Get(j);
					pcOtherUnit = (psUse->uiRole == CPPIR_Reference) ? mcUnits.Get(psUse->szFileName.Text()) : NULL;
					iUse = pcOtherUnit ? pcOtherUnit->FindTokenAt(psUse->iLine, psUse->iColumn) : -1;
					pcMember = (iUse >= 0) ? pcOtherUnit->FindAncestor(pcOtherUnit->FindNodeOfTokens(iUse, iUse), CPPS_MemberInitializer) : NULL;
					if (pcMember && ((CCPPSyntaxMemberInitializer*)pcMember)->mpcName && (((CCPPSyntaxMemberInitializer*)pcMember)->mpcName->miLastToken == iUse))
					{
						AddInitializer(psSignature, pcOtherUnit, ((CCPPSyntaxMemberInitializer*)pcMember)->mpcInitializer, psUse->szFileName.Text(), psUse);
					}
				}
				KillIDELocations(&asLocations);
				szKey.Kill();
			}
			return;
		case CPPS_FunctionDefinition:
		case CPPS_ClassSpecifier:
		case CPPS_CompoundStatement:
			return;
		default:
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For a constructor: where an object of its class is made with arguments,
// which the index has as a place the class is named, not as a call.
//
//////////////////////////////////////////////////////////////////////////
void CIDESignatures::AddConstructions(SIDESignature* psSignature)
{
	CArrayIDELocations	asLocations;
	CChars				szClassKey;
	CChars				szClassName;
	CChars				szName;
	size				i;
	uint8				uiKind;

	szClassKey.Init();
	szClassName.Init();
	szName.Init();
	GetIDESymbolScope(psSignature->szKey.Text(), &szClassKey);
	GetIDESymbolName(szClassKey.Text(), &szClassName);
	GetIDESymbolName(psSignature->szKey.Text(), &szName);
	asLocations.Init();
	if (!szClassKey.Empty() && szName.Equals(szClassName) && mpcContent->GetCodeModel()->GetSymbolLocations(szClassKey.Text(), &asLocations, &uiKind))
	{
		for (i = 0; i < asLocations.NumElements(); i++)
		{
			if (asLocations.Get(i)->uiRole == CPPIR_Reference)
			{
				AddConstruction(psSignature, asLocations.Get(i));
			}
		}
	}
	KillIDELocations(&asLocations);
	szName.Kill();
	szClassName.Kill();
	szClassKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A call of a function whose name is written at psLocation: where its
// arguments are, each of them, and whether each does something.  False if
// the name isn't what a call calls there (its address is taken, it is
// named for a pointer to it) or a macro makes the call.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESignatures::AddCall(SIDESignature* psSignature, SIDELocation* psLocation)
{
	CIDERefactorUnit*			pcUnit;
	CCPPSyntax*					pcNode;
	CCPPSyntax*					pcCallee;
	CCPPSyntaxName*				pcName;
	CCPPSyntaxCallExpression*	pcCall;
	SIDESignatureCall*			psCall;
	CIDEEffectFinder			cEffects;
	SCPPSyntaxRange				sOpen;
	SCPPSyntaxRange				sClose;
	SCPPSyntaxRange				sRange;
	int32						iToken;
	size						i;

	pcUnit = mcUnits.Get(psLocation->szFileName.Text());
	if (!pcUnit)
	{
		return false;
	}
	iToken = pcUnit->FindTokenAt(psLocation->iLine, psLocation->iColumn);
	pcNode = pcUnit->FindNodeOfTokens(iToken, iToken);
	while (pcNode && (pcNode->GetKind() != CPPS_IdExpression) && (pcNode->GetKind() != CPPS_MemberExpression))
	{
		pcNode = pcNode->mpcParent;
	}
	if (!pcNode)
	{
		return false;
	}
	pcName = (pcNode->GetKind() == CPPS_IdExpression) ? ((CCPPSyntaxIdExpression*)pcNode)->mpcName : ((CCPPSyntaxMemberExpression*)pcNode)->mpcName;
	if (!pcName || !pcName->GetLast() || (pcName->GetLast()->miName != iToken))
	{
		return false;
	}
	pcCallee = pcNode;
	while (pcCallee->mpcParent && (pcCallee->mpcParent->GetKind() == CPPS_ParenthesisedExpression))
	{
		pcCallee = pcCallee->mpcParent;
	}
	pcCall = (CCPPSyntaxCallExpression*)pcCallee->mpcParent;
	if (!pcCall || (pcCall->GetKind() != CPPS_CallExpression) || (pcCall->mpcCallee != pcCallee))
	{
		return false;
	}
	if (!pcUnit->IsToken(pcCallee->miLastToken + 1, "(") || !pcUnit->IsToken(pcCall->miLastToken, ")") ||
		!pcUnit->GetTokensRange(pcCallee->miLastToken + 1, pcCallee->miLastToken + 1, &sOpen) || !pcUnit->GetTokensRange(pcCall->miLastToken, pcCall->miLastToken, &sClose))
	{
		return false;
	}

	psCall = NewMalloc<SIDESignatureCall>();
	psCall->Init();
	psCall->szFileName.Set(psLocation->szFileName);
	psCall->iLine = psLocation->iLine;
	psCall->iColumn = psLocation->iColumn;
	psCall->sArguments.iLine = sOpen.iEndLine;
	psCall->sArguments.iColumn = sOpen.iEndColumn;
	psCall->sArguments.iEndLine = sClose.iLine;
	psCall->sArguments.iEndColumn = sClose.iColumn;
	for (i = 0; i < pcCall->macpArguments.NumElements(); i++)
	{
		if (!pcUnit->GetArgumentRange(pcCall->macpArguments.GetPtr(i), &sRange))
		{
			psCall->Kill();
			free(psCall);
			return false;
		}
		psCall->asArguments.Add(&sRange);
		cEffects.mbEffects = false;
		cEffects.Look(pcCall->macpArguments.GetPtr(i));
		psCall->aiEffects.Add(cEffects.mbEffects ? 1 : 0);
	}
	pcNode = pcCall;
	while (pcNode->mpcParent && (pcNode->mpcParent->GetKind() == CPPS_ParenthesisedExpression))
	{
		pcNode = pcNode->mpcParent;
	}
	psCall->bValueUsed = !pcNode->mpcParent || (pcNode->mpcParent->GetKind() != CPPS_ExpressionStatement);
	psSignature->apsCalls.Add(psCall);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The parameters the first declaration has, as they are shown: each
// one's type (what it writes before its name and after it, an array's
// size), its name and its default value.
//
//////////////////////////////////////////////////////////////////////////
void CIDESignatures::FindOldParameters(SIDESignature* psSignature)
{
	SIDESignatureSite*		psSite;
	SIDEWrittenParameter*	psWritten;
	SCPPSyntaxRange			sRange;
	CTextFile				cFile;
	CChars					szPart;
	const char*				szText;
	size					uiLength;
	size					i;

	psSite = psSignature->apsSites.GetPtr(0);
	psSignature->szOldName.Clear();
	GetIDESymbolName(psSignature->szKey.Text(), &psSignature->szOldName);
	cFile.Init();
	if (mpcContent->GetDocuments()->GetFileText(psSite->szFileName.Text(), &cFile, &szText, &uiLength))
	{
		if (psSite->bReturn)
		{
			AppendIDERangeText(szText, &psSite->sReturn, &psSignature->szOldReturn);
			psSignature->szOldReturn.StripWhitespace();
		}
		for (i = 0; i < psSite->asParameters.NumElements(); i++)
		{
			psWritten = psSite->asParameters.Get(i);
			szPart.Init();
			sRange = psWritten->sAll;
			sRange.iEndLine = psWritten->sName.iLine;
			sRange.iEndColumn = psWritten->sName.iColumn;
			AppendIDERangeText(szText, &sRange, &szPart);
			szPart.StripWhitespace();
			sRange = psWritten->sAll;
			sRange.iLine = psWritten->sName.iEndLine;
			sRange.iColumn = psWritten->sName.iEndColumn;
			sRange.iEndLine = psWritten->sDefault.iLine;
			sRange.iEndColumn = psWritten->sDefault.iColumn;
			AppendIDERangeText(szText, &sRange, &szPart);
			szPart.StripWhitespace();
			psSignature->aszOldTypes.Add(szPart.Text());
			szPart.Kill();

			szPart.Init();
			AppendIDERangeText(szText, &psWritten->sName, &szPart);
			psSignature->aszOldNames.Add(szPart.Text());
			szPart.Kill();

			szPart.Init();
			if (psWritten->bDefault)
			{
				AppendIDERangeText(szText, &psWritten->sDefault, &szPart);
				if (!szPart.Empty() && (szPart.Text()[0] == '='))
				{
					szPart.RemoveFromStart(1);
				}
				szPart.StripWhitespace();
			}
			psSignature->aszOldDefaults.Add(szPart.Text());
			szPart.Kill();
		}
	}
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The name before the parentheses the active editor's caret is in, on a
// parameter of a declaration or an argument of a call: the line and
// column (0 based) of its last character, and which parameter or argument
// the caret is in, from 0.  The text is read back from the caret to the
// parenthesis that opens round it, within its statement (a ; or a brace
// ends the search).  False if the caret is in no parentheses, or no name
// comes before them (an if's or a cast's).
//
//////////////////////////////////////////////////////////////////////////
bool CIDESignatures::FindParenthesesName(int* piLine, int* piColumn, int32* piParameter)
{
	Ptr<CTextArea>	pEditor;
	const char*		szText;
	size			uiPosition;
	size			uiLine;
	int32			iDepth;
	int32			iCommas;
	char			c;

	pEditor = mpcContent->GetDocuments()->GetActiveTab()->GetEditor();
	szText = pEditor->GetText();
	uiPosition = pEditor->GetCaretPosition();
	iDepth = 0;
	iCommas = 0;
	for (;;)
	{
		if (uiPosition == 0)
		{
			return false;
		}
		uiPosition--;
		c = szText[uiPosition];
		if ((c == ')') || (c == ']'))
		{
			iDepth++;
		}
		else if ((c == '(') || (c == '['))
		{
			if (iDepth == 0)
			{
				break;
			}
			iDepth--;
		}
		else if ((c == ';') || (c == '{') || (c == '}'))
		{
			return false;
		}
		else if ((c == ',') && (iDepth == 0))
		{
			iCommas++;
		}
	}
	if (szText[uiPosition] != '(')
	{
		return false;
	}
	while ((uiPosition > 0) && ((szText[uiPosition - 1] == ' ') || (szText[uiPosition - 1] == '\t')))
	{
		uiPosition--;
	}
	if (uiPosition == 0)
	{
		return false;
	}
	uiPosition--;
	c = szText[uiPosition];
	if (!IsAsciiNameCharacter(c))
	{
		return false;
	}
	uiLine = pEditor->FindLine(uiPosition);
	*piLine = (int)uiLine;
	*piColumn = (int)(uiPosition - pEditor->GetLineStart(uiLine));
	*piParameter = iCommas;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What Change Signature would change for the function at the caret,
// whether the caret is on a declaration, a definition or a call of it,
// or inside the parentheses of one (on a parameter or an argument:
// FindParenthesesName, as IntelliJ takes the function there):
// its declarations and definitions, those of what is changed with it
// (CIDECodeModel::FindRenameTarget: its overrides and its family), their
// calls, and where they are named without being called.  False if no
// symbol is named at the caret.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESignatures::FindSignature(SIDESignature* psDest, const char* szFileName, int iAtLine, int iAtColumn)
{
	SIDERenameTarget	sTarget;
	SIDELocation*		psLocation;
	SIDESignatureSite*	psSite;
	SIDESignatureCall*	psCall;
	CChars				szKey;
	const char*			szWhyNot;
	int					iLine;
	int					iColumn;
	uint8				uiRole;
	uint8				uiKind;
	size				i;
	size				j;
	bool				bFound;
	bool				bCaret;
	int					iNameLine;
	int					iNameColumn;
	int32				iParameter;
	CChars				szNameKey;
	uint8				uiNameKind;

	if (!szFileName && !HasActiveTab())
	{
		return false;
	}
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	bCaret = (szFileName == NULL);
	if (szFileName)
	{
		//The function named at a place, not at the caret (Introduce Parameter's).
		iLine = iAtLine;
		iColumn = iAtColumn;
		bFound = true;
	}
	else
	{
		szFileName = mpcContent->GetDocuments()->GetActiveTab()->GetFileName();
		bFound = mpcContent->GetDocuments()->FindSymbolPlace(&iLine, &iColumn, &uiRole);
	}
	bFound = bFound && mpcContent->GetCodeModel()->GetSymbolAt(szFileName, iLine, iColumn, &psDest->szKey, &uiKind);
	if (bCaret && !(bFound && IsCPPFunctionKind(uiKind)) && FindParenthesesName(&iNameLine, &iNameColumn, &iParameter))
	{
		//On a parameter or an argument, or between them: the function whose parentheses they are in.
		szNameKey.Init();
		if (mpcContent->GetCodeModel()->GetSymbolAt(szFileName, iNameLine, iNameColumn, &szNameKey, &uiNameKind) && IsCPPFunctionKind(uiNameKind))
		{
			psDest->szKey.Set(szNameKey);
			uiKind = uiNameKind;
			iLine = iNameLine;
			iColumn = iNameColumn;
			psDest->iCaretParameter = iParameter;
			bFound = true;
		}
		szNameKey.Kill();
	}
	if (!bFound)
	{
		return false;
	}
	GetIDEScopedName(psDest->szKey.Text(), &psDest->szName);
	if (!IsCPPFunctionKind(uiKind))
	{
		psDest->szWhyNot.Set("it isn't a function");
		return true;
	}

	sTarget.Init();
	if (!mpcContent->GetCodeModel()->FindRenameTarget(szFileName, iLine, iColumn, &sTarget))
	{
		sTarget.Kill();
		return false;
	}
	if (!sTarget.bRenamable)
	{
		psDest->szWhyNot.Set(sTarget.szWhyNot);
		sTarget.Kill();
		return true;
	}
	psDest->uiOverrides = sTarget.uiOverrides;
	psDest->uiFamily = sTarget.uiFamily;
	psDest->szFamily.Set(sTarget.szFamily);
	for (i = 0; i < sTarget.aszOverloads.NumElements(); i++)
	{
		psDest->aszOverloads.Add(sTarget.aszOverloads.GetText(i));
	}

	szWhyNot = NULL;
	szKey.Init();
	for (i = 0; (i < sTarget.asLocations.NumElements()) && !szWhyNot; i++)
	{
		psLocation = sTarget.asLocations.Get(i);
		if (psLocation->uiRole != CPPIR_Reference)
		{
			//The same declaration can be a place of two symbols only as a reference.
			szKey.Clear();
			mpcContent->GetCodeModel()->GetSymbolAt(psLocation->szFileName.Text(), psLocation->iLine, psLocation->iColumn, &szKey, &uiKind);
			AddSite(psDest, psLocation, szKey.Text(), &szWhyNot);
			continue;
		}

		//A template's call is a place of each of its family.
		bFound = false;
		for (j = 0; (j < psDest->apsCalls.NumElements()) && !bFound; j++)
		{
			psCall = psDest->apsCalls.GetPtr(j);
			bFound = (psCall->iLine == psLocation->iLine) && (psCall->iColumn == psLocation->iColumn) && psCall->szFileName.Equals(psLocation->szFileName);
		}
		for (j = 0; (j < psDest->asOtherUses.NumElements()) && !bFound; j++)
		{
			bFound = (psDest->asOtherUses.Get(j)->iLine == psLocation->iLine) && (psDest->asOtherUses.Get(j)->iColumn == psLocation->iColumn) && psDest->asOtherUses.Get(j)->szFileName.Equals(psLocation->szFileName);
		}
		if (!bFound && !AddCall(psDest, psLocation))
		{
			MoveIDELocation(psDest->asOtherUses.Add(), psLocation);
		}
	}
	if (!szWhyNot)
	{
		AddConstructions(psDest);
	}
	szKey.Kill();
	sTarget.Kill();
	mcUnits.Clear();

	if (!szWhyNot && (psDest->apsSites.NumElements() == 0))
	{
		szWhyNot = "it has no declaration in the solution";
	}
	if (szWhyNot)
	{
		psDest->szWhyNot.Set(szWhyNot);
		return true;
	}

	//The function's own declaration first, before its definition: what the dialog shows, and where a new default goes.
	for (i = 0; i < psDest->apsSites.NumElements(); i++)
	{
		psSite = psDest->apsSites.GetPtr(i);
		if (psSite->szKey.Equals(psDest->szKey) && !psSite->bDefinition)
		{
			break;
		}
	}
	if (i == psDest->apsSites.NumElements())
	{
		for (i = 0; i < psDest->apsSites.NumElements(); i++)
		{
			if (psDest->apsSites.GetPtr(i)->szKey.Equals(psDest->szKey))
			{
				break;
			}
		}
	}
	if ((i > 0) && (i < psDest->apsSites.NumElements()))
	{
		psSite = psDest->apsSites.GetPtr(i);
		psDest->apsSites.RemoveAt(i);
		psDest->apsSites.InsertAt(&psSite, 0);
	}
	//Where each symbol is first declared: its declaration, or its definition if it has none.
	for (i = 0; i < psDest->apsSites.NumElements(); i++)
	{
		psSite = psDest->apsSites.GetPtr(i);
		bFound = false;
		for (j = 0; j < psDest->apsSites.NumElements(); j++)
		{
			if ((j != i) && psDest->apsSites.GetPtr(j)->szKey.Equals(psSite->szKey) && (psDest->apsSites.GetPtr(j)->bFirst || (psSite->bDefinition && !psDest->apsSites.GetPtr(j)->bDefinition)))
			{
				bFound = true;
			}
		}
		psSite->bFirst = !bFound;
	}
	FindOldParameters(psDest);
	psDest->bChangeable = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What a signature found, for checking.
//
//////////////////////////////////////////////////////////////////////////
char* CIDESignatures::PrintSignature(SIDESignature* psSignature, CChars* pszDest)
{
	SIDESignatureSite*	psSite;
	SIDESignatureCall*	psCall;
	size				i;

	pszDest->Append("Change Signature: ")->Append(psSignature->szName)->Append(" [")->Append(psSignature->szKey)->Append("]");
	if (!psSignature->bChangeable)
	{
		pszDest->Append(" can't be changed: ")->Append(psSignature->szWhyNot)->AppendNewLine();
		return pszDest->Text();
	}
	pszDest->Append(' ')->Append(psSignature->szOldReturn)->Append(" (");
	for (i = 0; i < psSignature->aszOldTypes.NumElements(); i++)
	{
		pszDest->Append((i > 0) ? ", " : "")->Append(psSignature->aszOldTypes.GetText(i));
		if (!psSignature->aszOldNames.Get(i)->Empty())
		{
			pszDest->Append(' ')->Append(psSignature->aszOldNames.GetText(i));
		}
		if (!psSignature->aszOldDefaults.Get(i)->Empty())
		{
			pszDest->Append(" = ")->Append(psSignature->aszOldDefaults.GetText(i));
		}
	}
	pszDest->Append("): ")->Append((uint32)psSignature->apsSites.NumElements())->Append(" declarations and definitions, ");
	pszDest->Append((uint32)psSignature->uiOverrides)->Append(" overrides, ")->Append((uint32)psSignature->uiFamily)->Append(" family, ");
	pszDest->Append((uint32)psSignature->apsCalls.NumElements())->Append(" calls, ")->Append((uint32)psSignature->asOtherUses.NumElements())->Append(" other uses")->AppendNewLine();
	for (i = 0; i < psSignature->apsSites.NumElements(); i++)
	{
		psSite = psSignature->apsSites.GetPtr(i);
		pszDest->Append(psSite->bDefinition ? "  defined " : "  declared ");
		AppendIDEPlace(psSite->szFileName.Text(), psSite->iLine, pszDest);
		pszDest->Append(" [")->Append(psSite->szKey)->Append("] ")->Append((uint32)psSite->asParameters.NumElements())->Append(" parameters")->AppendNewLine();
	}
	for (i = 0; i < psSignature->apsCalls.NumElements(); i++)
	{
		psCall = psSignature->apsCalls.GetPtr(i);
		pszDest->Append("  called ");
		AppendIDEPlace(psCall->szFileName.Text(), psCall->iLine, pszDest);
		pszDest->Append(" with ")->Append((uint32)psCall->asArguments.NumElements())->Append(" arguments")->AppendNewLine();
	}
	for (i = 0; i < psSignature->asOtherUses.NumElements(); i++)
	{
		pszDest->Append("  named ");
		AppendIDEPlace(psSignature->asOtherUses.Get(i)->szFileName.Text(), psSignature->asOtherUses.Get(i)->iLine, pszDest);
		pszDest->AppendNewLine();
	}
	return pszDest->Text();
}
