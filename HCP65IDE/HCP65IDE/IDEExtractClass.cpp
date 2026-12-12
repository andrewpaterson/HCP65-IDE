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
#include "CppCompilerLib/CPPSyntaxBaseSpecifier.h"
#include "CppCompilerLib/CPPSyntaxClassSpecifier.h"
#include "CppCompilerLib/CPPSyntaxName.h"
#include "CppCompilerLib/CPPSyntaxEnums.h"
#include "WindowLib/CheckBox.h"
#include "IDEContent.h"
#include "IDERename.h"
#include "IDESafeDelete.h"
#include "IDEMoveClass.h"
#include "WindowLib/Table.h"
#include "IDEExtractClass.h"
#include "IDEContextActions.h"


static const char*	gaszIDEExtractAccess[] = { "public", "protected", "private" };
static const char*	gaszIDEExtractKinds[] = { "superclass", "interface", "class" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mpsShown = NULL;
	miShownKind = IDE_EXTRACT_SUPERCLASS;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpDialog);
	M_Pointer(mpNameField);
	M_Pointer(mpFieldField);
	M_Pointer(mpError);
	U_Pointer(mpsShown);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ gives none of them a key.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("Refactor.ExtractSuperclass", "Extract Superclass...", "", Ptr<CImageCel>(), this, &CIDEExtractClass::ShowQueuedSuperclass)->SetEnabledCheck(this, &CIDEExtractClass::CanExtract);
	pCommands->AddPosted("Refactor.ExtractInterface", "Extract Interface...", "", Ptr<CImageCel>(), this, &CIDEExtractClass::ShowQueuedInterface)->SetEnabledCheck(this, &CIDEExtractClass::CanExtract);
	pCommands->AddPosted("Refactor.ExtractClass", "Extract Class...", "", Ptr<CImageCel>(), this, &CIDEExtractClass::ShowQueuedDelegate)->SetEnabledCheck(this, &CIDEExtractClass::CanExtract);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::AddEditorItems(Ptr<CMenuContainer> pRefactor)
{
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.ExtractSuperclass"));
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.ExtractInterface"));
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.ExtractClass"));
}


//////////////////////////////////////////////////////////////////////////
//
// Show Context Actions: a class can have a superclass, an interface or a
// class extracted from it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::AddContextActions(SIDECaretContext* psContext)
{
	if (psContext->bClass)
	{
		psContext->Offer("Refactor.ExtractSuperclass");
		psContext->Offer("Refactor.ExtractInterface");
		psContext->Offer("Refactor.ExtractClass");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractClass::CanExtract(void)
{
	return mpcContent->GetMoveMembers()->CanMove();
}


void CIDEExtractClass::ShowQueuedSuperclass(void) { ShowExtract(IDE_EXTRACT_SUPERCLASS); }
void CIDEExtractClass::ShowQueuedInterface(void) { ShowExtract(IDE_EXTRACT_INTERFACE); }
void CIDEExtractClass::ShowQueuedDelegate(void) { ShowExtract(IDE_EXTRACT_DELEGATE); }


//////////////////////////////////////////////////////////////////////////
//
// The class the caret is in and its members (Pull Members Up's), the one
// at the caret chosen.  False if there is no class there; bMovable is
// whether it has members to make a class of.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractClass::FindExtraction(SIDEMembersMove* psDest)
{
	if (!mpcContent->GetMoveMembers()->FindMove(true, psDest))
	{
		return false;
	}
	psDest->bMovable = psDest->apsMembers.NumElements() > 0;
	psDest->szWhyNot.Set(psDest->bMovable ? "" : "it has no functions or fields");
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The members chosen, as a script writes them: "Fill(int);miLevel", and
// those of them to be only declared, pure virtual, in a superclass.
// False, with why, if a name isn't one of the class's members.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractClass::ParseMembers(SIDEMembersMove* psMove, const char* szMembers, const char* szAbstract, CChars* pszProblem)
{
	CChars	szSpec;
	bool	bResult;

	szSpec.Init("|");
	szSpec.Append(szMembers);
	szSpec.Append("|");
	szSpec.Append(szAbstract);
	bResult = mpcContent->GetMoveMembers()->ParseSpec(psMove, szSpec.Text(), pszProblem);
	szSpec.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The new class as where the members go: Pull Members Up's conflicts and
// its texts are worked out against it, though no file has it yet.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::SetTarget(SIDEMembersMove* psMove, int iKind, const char* szName)
{
	SIDEMoveClass*	psTo;
	size			i;

	for (i = 0; i < psMove->asTargets.NumElements(); i++)
	{
		psMove->asTargets.Get(i)->Kill();
	}
	psMove->asTargets.ReInit();
	psTo = psMove->asTargets.Add();
	psTo->Init();
	psTo->szKey.Set(szName);
	psTo->bChosen = true;
	psMove->uiTarget = 0;
	psMove->bUp = true;
	for (i = 0; i < psMove->apsMembers.NumElements(); i++)
	{
		if (iKind == IDE_EXTRACT_INTERFACE)
		{
			psMove->apsMembers.GetPtr(i)->bAbstract = psMove->apsMembers.GetPtr(i)->bChosen;
		}
		else if (iKind == IDE_EXTRACT_DELEGATE)
		{
			psMove->apsMembers.GetPtr(i)->bAbstract = false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Why the new class can't have a name (or, a class extracted as a field,
// the field can't): it isn't a name, something has it, its files are
// there, nothing is chosen, or an interface is asked for of a field.
// False if it can.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractClass::FindProblem(SIDEMembersMove* psMove, int iKind, const char* szName, const char* szField, CChars* pszDest)
{
	CFileUtil			cFileUtil;
	SIDEMovedMember*	psMember;
	CChars				szPath;
	CChars				szKey;
	size				uiChosen;
	size				i;

	uiChosen = 0;
	for (i = 0; i < psMove->apsMembers.NumElements(); i++)
	{
		psMember = psMove->apsMembers.GetPtr(i);
		if (!psMember->bChosen)
		{
			continue;
		}
		uiChosen++;
		if ((iKind == IDE_EXTRACT_INTERFACE) && !psMember->bFunction)
		{
			pszDest->Set("an interface has only functions, and ");
			pszDest->Append(psMember->szName);
			pszDest->Append(" isn't one");
			return true;
		}
	}
	if (uiChosen == 0)
	{
		pszDest->Set("no member is chosen");
	}
	else if (HasIDEUnsafeFileChar(psMove->sClass.szFileName.Text()))
	{
		//Its files go in the projects beside the class's header, whose item can't be found (CleanupPlan3 P1).
		pszDest->Set(GetIDEFileNamePart(psMove->sClass.szFileName.Text()));
		pszDest->Append(": ")->Append(IDE_UNSAFE_FILE_NAME);
	}
	else if (!IsIDEName(szName))
	{
		pszDest->Set("the new class's name isn't a name");
	}
	else if (mpcContent->GetCodeModel()->HasSymbol(szName))
	{
		pszDest->Set("there is a ");
		pszDest->Append(szName);
		pszDest->Append(" already");
	}
	else if (iKind == IDE_EXTRACT_DELEGATE)
	{
		szKey.Init(psMove->sClass.szKey);
		szKey.Append("::");
		szKey.Append(szField);
		if (!IsIDEName(szField))
		{
			pszDest->Set("the field's name isn't a name");
		}
		else if (mpcContent->GetCodeModel()->HasSymbol(szKey.Text()))
		{
			pszDest->Set("the class has a ");
			pszDest->Append(szField);
			pszDest->Append(" already");
		}
		szKey.Kill();
	}
	if (pszDest->Empty() && !((iKind == IDE_EXTRACT_SUPERCLASS) && IsBaseInHeader(psMove)))
	{
		//Its header (none is made where it goes in the class's).
		szPath.Init();
		mpcContent->GetMoveClass()->AppendNewPath(psMove->sClass.szFileName.Text(), &szName[((szName[0] == 'C') && (szName[1] >= 'A') && (szName[1] <= 'Z')) ? 1 : 0], ".h", &szPath);
		if (cFileUtil.Exists(szPath.Text()))
		{
			pszDest->Set(GetIDEFileNamePart(szPath.Text()));
			pszDest->Append(" is there already");
		}
		szPath.Kill();
	}
	return !pszDest->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// What stands in the way: Pull Members Up's conflicts against the new
// class.  A class extracted as a field has its members public, so none
// "will be private".
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::FindConflicts(SIDEMembersMove* psMove, int iKind, const char* szName, CArrayChars* paszDest)
{
	CArrayChars	aszAll;
	size		i;

	SetTarget(psMove, iKind, szName);
	aszAll.Init();
	mpcContent->GetMoveMembers()->FindConflicts(psMove, &aszAll);
	for (i = 0; i < aszAll.NumElements(); i++)
	{
		if (((iKind == IDE_EXTRACT_DELEGATE) && aszAll.Get(i)->Contains(" will be private in ")) || ((iKind == IDE_EXTRACT_INTERFACE) && aszAll.Get(i)->Contains(" can't be abstract")))
		{
			continue;
		}
		paszDest->Add(aszAll.GetText(i));
	}
	aszAll.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a line of a file is in what moves to the new class: a chosen
// member's declaration in the class, or its definition outside it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractClass::IsMoved(SIDEMembersMove* psMove, const char* szFileName, int32 iLine)
{
	SIDEMovedMember*	psMember;
	size				i;

	for (i = 0; i < psMove->apsMembers.NumElements(); i++)
	{
		psMember = psMove->apsMembers.GetPtr(i);
		if (!psMember->bChosen || psMember->bAbstract)
		{
			continue;
		}
		if ((StringInsensitiveCompare(szFileName, psMove->sClass.szFileName.Text()) == 0) && (iLine >= psMember->sDeclared.iLine) && (iLine <= psMember->sDeclared.iEndLine))
		{
			return true;
		}
		if (psMember->bOutside && (StringInsensitiveCompare(szFileName, psMember->szOutsideFile.Text()) == 0) && (iLine >= psMember->sOutside.iLine) && (iLine <= psMember->sOutside.iEndLine))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what moves, or the bases the new class takes (szBases), names a
// parameter of the class template the class is: then the new class is a
// template of the same parameters.  Its template<...> as the class writes
// it, and the parameters as a use of the new class names them ("<M>").
// False, and nothing, if the class is no template or nothing that moves
// names its parameters.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractClass::NamesParameters(SIDEMembersMove* psMove, CIDEFileEdits* pcEdits, const char* szBases, CChars* pszTemplate, CChars* pszArguments)
{
	SIDEMovedMember*	psMember;
	CArrayChars			aszPieces;
	CArrayChars			aszNames;
	CChars				szInside;
	CChars				szPiece;
	CChars				szMoved;
	const char*			szFound;
	const char*			szText;
	const char*			szOutside;
	size				uiClass;
	size				uiEnd;
	size				uiStart;
	size				i;
	size				j;
	bool				bNames;

	szText = psMove->sClass.bTemplate ? pcEdits->GetText(psMove->sClass.szFileName.Text()) : NULL;
	if (!szText)
	{
		return false;
	}
	//Its template<...>: what ends just before the class.
	uiClass = FindIDETextOffset(szText, psMove->sClass.sRange.iLine, psMove->sClass.sRange.iColumn);
	uiEnd = SkipIDEWhiteSpaceBack(szText, uiClass);
	if ((uiEnd == 0) || (szText[uiEnd - 1] != '>'))
	{
		return false;
	}
	for (uiStart = uiEnd; (uiStart > 0) && (strncmp(&szText[uiStart], "template", 8) != 0); uiStart--)
	{
	}
	if (strncmp(&szText[uiStart], "template", 8) != 0)
	{
		return false;
	}
	pszTemplate->AppendSubString(szText, uiStart, uiEnd);

	szInside.Init();
	szInside.AppendSubString(szText, uiStart + (size)(strchr(&szText[uiStart], '<') - &szText[uiStart]) + 1, uiEnd - 1);
	aszPieces.Init();
	szInside.Split(&aszPieces, ',');
	aszNames.Init();
	pszArguments->Append('<');
	for (i = 0; i < aszPieces.NumElements(); i++)
	{
		szPiece.Init(aszPieces.GetText(i));
		if (szPiece.Contains("="))
		{
			szPiece.SetLength(szPiece.Find('='));
		}
		szPiece.StripWhitespace();
		j = FindSourceNameStart(szPiece.Text(), szPiece.Length());
		aszNames.Add(&szPiece.Text()[j]);
		pszArguments->Append((i > 0) ? ", " : "");
		pszArguments->Append(&szPiece.Text()[j]);
		szPiece.Kill();
	}
	pszArguments->Append('>');
	aszPieces.Kill();
	szInside.Kill();

	//Does a base the new class takes, or a chosen member's text, name one of them?
	bNames = false;
	for (i = 0; !bNames && (i <= psMove->apsMembers.NumElements()); i++)
	{
		szMoved.Init();
		if (i == psMove->apsMembers.NumElements())
		{
			szMoved.Append(szBases);
		}
		else
		{
			psMember = psMove->apsMembers.GetPtr(i);
			if (!psMember->bChosen)
			{
				szMoved.Kill();
				continue;
			}
			AppendIDERangeText(szText, &psMember->sDeclared, &szMoved);
			szOutside = psMember->bOutside ? pcEdits->GetText(psMember->szOutsideFile.Text()) : NULL;
			if (szOutside)
			{
				AppendIDERangeText(szOutside, &psMember->sDefinition.sBody, &szMoved);
			}
		}
		for (j = 0; !bNames && (j < aszNames.NumElements()); j++)
		{
			for (szFound = strstr(szMoved.Text(), aszNames.GetText(j)); szFound && !bNames; szFound = strstr(szFound + 1, aszNames.GetText(j)))
			{
				bNames = ((szFound == szMoved.Text()) || !IsSourceNameChar(szFound[-1])) && !IsSourceNameChar(szFound[aszNames.Get(j)->Length()]);
			}
		}
		szMoved.Kill();
	}
	aszNames.Kill();
	if (!bNames)
	{
		pszTemplate->Clear();
		pszArguments->Clear();
	}
	return bNames;
}


//What stands for the new class's Init among its public declarations until it is known how it is written.
#define IDE_EXTRACT_INIT_PLACE	"\x01Init\x01\n"


//////////////////////////////////////////////////////////////////////////
//
// The class a class was extracted from calls the Init of the field it
// has of it: "mcGauge.Init();" in each Init the class defines, after
// what it starts with (its variables, PreInit() and the Init of a base
// class).  Nothing, if the class has no Init.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::AddInitCalls(SIDEMembersMove* psMove, const char* szField, CIDEFileEdits* pcFiles)
{
	CIDECodeModel*					pcModel;
	CIDERefactorUnit				cUnit;
	CArrayIDEFileRanges				asRanges;
	CArrayIDELocations				asLocations;
	CArrayChars						aszKeys;
	SIDELocation*					psLocation;
	CCPPSyntaxFunctionDefinition*	pcFunction;
	CCPPSyntaxCompoundStatement*	pcBody;
	CCPPSyntax*						pcNode;
	CCPPSyntax*						pcStatement;
	SCPPSyntaxRange					sRange;
	CChars							szScope;
	CChars							szName;
	CChars							szLine;
	CChars							szStatement;
	const char*						szText;
	size							i;
	size							j;
	size							k;
	int32							iToken;
	uint8							uiKind;
	bool							bPlaced;

	pcModel = mpcContent->GetCodeModel();
	asRanges.Init();
	asRanges.Add()->Init(psMove->sClass.szFileName.Text(), psMove->sClass.sRange.iLine, psMove->sClass.sRange.iColumn, psMove->sClass.sRange.iEndLine, psMove->sClass.sRange.iEndColumn);
	aszKeys.Init();
	pcModel->FindSymbolsDeclaredIn(&asRanges, &aszKeys);
	for (i = 0; i < aszKeys.NumElements(); i++)
	{
		szScope.Init();
		szName.Init();
		GetIDESymbolScope(aszKeys.GetText(i), &szScope);
		GetIDESymbolName(aszKeys.GetText(i), &szName);
		asLocations.Init();
		if (szScope.Equals(psMove->sClass.szKey.Text()) && szName.Equals("Init") && pcModel->GetSymbolLocations(aszKeys.GetText(i), &asLocations, &uiKind) && (uiKind == CPPSK_Function))
		{
			for (j = 0; j < asLocations.NumElements(); j++)
			{
				psLocation = asLocations.Get(j);
				szText = (psLocation->uiRole == CPPIR_Definition) ? pcFiles->GetText(psLocation->szFileName.Text()) : NULL;
				cUnit.Init();
				if (szText && cUnit.Parse(pcModel, &mpcContent->GetDocuments(), psLocation->szFileName.Text(), false))
				{
					iToken = cUnit.FindTokenAt(psLocation->iLine, psLocation->iColumn);
					pcNode = (iToken != -1) ? cUnit.FindNodeOfTokens(iToken, iToken) : NULL;
					pcFunction = pcNode ? (CCPPSyntaxFunctionDefinition*)cUnit.FindAncestor(pcNode, CPPS_FunctionDefinition) : NULL;
					pcBody = (pcFunction && pcFunction->mpcBody && (pcFunction->mpcBody->GetKind() == CPPS_CompoundStatement)) ? (CCPPSyntaxCompoundStatement*)pcFunction->mpcBody : NULL;

					//Before the first statement that isn't one it starts with; or before its closing brace.
					bPlaced = false;
					for (k = 0; pcBody && !bPlaced && (k < pcBody->macpStatements.NumElements()); k++)
					{
						pcStatement = pcBody->macpStatements.GetPtr(k);
						if ((pcStatement->GetKind() == CPPS_DeclarationStatement) || !cUnit.GetRange(pcStatement, &sRange))
						{
							continue;
						}
						szStatement.Init();
						AppendIDERangeText(szText, &sRange, &szStatement);
						if (!szStatement.StartsWith("PreInit(") && !szStatement.Contains("::Init("))
						{
							szLine.Init(szField);
							szLine.Append(".Init();");
							InsertIDELineBefore(pcFiles->GetEdits(psLocation->szFileName.Text()), szText, FindIDETextOffset(szText, sRange.iLine, sRange.iColumn), szLine.Text(), false);
							szLine.Kill();
							bPlaced = true;
						}
						szStatement.Kill();
					}
					if (pcBody && !bPlaced && cUnit.GetTokensRange(pcBody->miLastToken, pcBody->miLastToken, &sRange))
					{
						szLine.Init(szField);
						szLine.Append(".Init();");
						InsertIDELineBefore(pcFiles->GetEdits(psLocation->szFileName.Text()), szText, FindIDETextOffset(szText, sRange.iLine, sRange.iColumn), szLine.Text(), true);
						szLine.Kill();
					}
				}
				cUnit.Kill();
			}
		}
		KillIDELocations(&asLocations);
		szName.Kill();
		szScope.Kill();
	}
	aszKeys.Kill();
	KillIDEFileRanges(&asRanges);
}


//An Extract Superclass, Interface or Class as it is worked out: what goes in the new class and its files.
struct SIDEClassExtraction
{
	SIDEMembersMove*	psMove;
	int					iKind;				//IDE_EXTRACT_SUPERCLASS, _INTERFACE or _DELEGATE.
	const char*			szName;				//The new class's,
	const char*			szField;			//and the field of it a class had as a field (IDE_EXTRACT_DELEGATE).
	const char*			szText;				//The class's header's text.
	SIDEMoveClass*		psTo;				//The new class.
	CChars				szTemplate;			//Its template<...>, if it is a template,
	CChars				szUsed;				//and its name as the class uses it, with its arguments.
	bool				bTemplate;
	CChars				szBases;			//Its bases, the class's (Extract Superclass): "public CShape".  Empty if it has none.
	size				uiBasesStart;		//The class's base list in its header, from its ':'
	size				uiBasesEnd;			//to the end of its last base.
	bool				bInHeader;			//One of them is declared in the class's header: the new class goes there.
	CChars				aszSections[3];		//Its members' declarations, by access.
	CChars				szHeaderBlocks;		//Its members' definitions in its header,
	CChars				szSourceBlocks;		//and in its source file,
	CChars				szSourceFile;		//beside this one.
	size				uiMoved;			//The members that go to it.
	size				uiLabels;			//Assembly labels changed,
	size				uiLeft;				//and left as they may be an overload's.
	bool				bInit;				//It is given an Init of its own,
	bool				bInitPlaced;		//whose place among its declarations is marked.
	bool				bFieldPut;			//The field of it is in the class.

	void	Init(SIDEMembersMove* psMove, int iKind, const char* szName, const char* szField, const char* szText);
	void	Kill(void);
};


//////////////////////////////////////////////////////////////////////////
//
// A class had as a field is given an Init of its own, empty, for the
// class it came from to call: unless one of the functions that move is
// an Init.
//
//////////////////////////////////////////////////////////////////////////
void SIDEClassExtraction::Init(SIDEMembersMove* psMove, int iKind, const char* szName, const char* szField, const char* szText)
{
	SIDEMovedMember*	psMember;
	size				i;

	this->psMove = psMove;
	this->iKind = iKind;
	this->szName = szName;
	this->szField = szField;
	this->szText = szText;
	psTo = psMove->asTargets.Get(0);
	szTemplate.Init();
	szUsed.Init(szName);
	bTemplate = false;
	szBases.Init();
	uiBasesStart = 0;
	uiBasesEnd = 0;
	bInHeader = false;
	for (i = 0; i < 3; i++)
	{
		aszSections[i].Init();
	}
	szHeaderBlocks.Init();
	szSourceBlocks.Init();
	szSourceFile.Init();
	uiMoved = 0;
	uiLabels = 0;
	uiLeft = 0;
	bInit = (iKind == IDE_EXTRACT_DELEGATE);
	for (i = 0; i < psMove->apsMembers.NumElements(); i++)
	{
		psMember = psMove->apsMembers.GetPtr(i);
		bInit = bInit && !(psMember->bChosen && psMember->szWhyNot.Empty() && psMember->bFunction && psMember->szOwnName.Equals("Init"));
	}
	bInitPlaced = false;
	bFieldPut = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEClassExtraction::Kill(void)
{
	size	i;

	szSourceFile.Kill();
	szSourceBlocks.Kill();
	szHeaderBlocks.Kill();
	for (i = 0; i < 3; i++)
	{
		aszSections[i].Kill();
	}
	szBases.Kill();
	szUsed.Kill();
	szTemplate.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Extract Superclass: the bases the new class takes from the class, all
// of them, each as the class names it ("CBox<M>", "Shapes::CShape") with
// the access the class has it with written out (a struct's unwritten
// public too), a private one made protected so the class still reaches
// it; and where the class's base list is in its header, from its ':' to
// the end of its last base.  Nothing if the class has no bases.  False
// if its header can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractClass::ReadBases(SIDEClassExtraction* psExtraction, CIDEFileEdits* pcFiles)
{
	static const char*			aszAccess[] = { "", "public", "protected", "private" };
	CIDERefactorUnit			cUnit;
	CCPPSyntaxClassSpecifier*	pcClass;
	CCPPSyntaxBaseSpecifier*	pcBase;
	CCPPSyntax*					pcAttribute;
	SIDEMoveClass*				psClass;
	SCPPSyntaxRange				sRange;
	CChars*						pszBases;
	const char*					szText;
	size						uiStart;
	size						uiEnd;
	size						i;
	size						j;
	ECPPAccess					eAccess;
	bool						bResult;

	psClass = &psExtraction->psMove->sClass;
	szText = pcFiles->GetText(psClass->szFileName.Text());
	pszBases = &psExtraction->szBases;
	cUnit.Init();
	bResult = szText && cUnit.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), psClass->szFileName.Text(), false);
	pcClass = bResult ? (CCPPSyntaxClassSpecifier*)cUnit.FindAncestor(cUnit.FindNodeAt(psClass->sRange.iLine, psClass->sRange.iColumn), CPPS_ClassSpecifier) : NULL;
	bResult = (pcClass != NULL);
	for (i = 0; bResult && (i < pcClass->macpBases.NumElements()); i++)
	{
		pcBase = (CCPPSyntaxBaseSpecifier*)pcClass->macpBases.GetPtr(i);
		bResult = cUnit.GetRange(pcBase, &sRange);
		if (bResult)
		{
			FindIDERangeOffsets(szText, &sRange, &uiStart, &uiEnd);
			psExtraction->uiBasesStart = (i == 0) ? uiStart : psExtraction->uiBasesStart;
			psExtraction->uiBasesEnd = uiEnd;
		}
		pszBases->Append((i > 0) ? ", " : "");
		for (j = 0; bResult && (j < pcBase->macpAttributes.NumElements()); j++)
		{
			pcAttribute = pcBase->macpAttributes.GetPtr(j);
			bResult = cUnit.GetRange(pcAttribute, &sRange);
			if (bResult)
			{
				AppendIDERangeText(szText, &sRange, pszBases);
				pszBases->Append(' ');
			}
		}
		eAccess = pcBase->meAccess;
		if (eAccess == CPPA_None)
		{
			eAccess = psClass->bStruct ? CPPA_Public : CPPA_Private;
		}
		if (eAccess == CPPA_Private)
		{
			eAccess = CPPA_Protected;
		}
		pszBases->Append(aszAccess[eAccess]);
		pszBases->Append(pcBase->mbVirtual ? " virtual " : " ");
		bResult = bResult && pcBase->mpcName && cUnit.GetRange(pcBase->mpcName, &sRange);
		if (bResult)
		{
			AppendIDERangeText(szText, &sRange, pszBases);
			pszBases->Append(pcBase->mbPack ? "..." : "");
		}
	}

	//The class's ':': the last before its first base that isn't half of a "::".
	for (i = psExtraction->uiBasesStart; bResult && !pszBases->Empty() && (i > 1); i--)
	{
		if ((szText[i - 1] == ':') && (szText[i - 2] != ':') && (szText[i] != ':'))
		{
			psExtraction->uiBasesStart = i - 1;
			break;
		}
	}
	bResult = bResult && (pszBases->Empty() || (szText[psExtraction->uiBasesStart] == ':'));
	cUnit.Kill();
	if (!bResult)
	{
		pszBases->Clear();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of the bases the class names is declared in the class's
// header: a header of the new class's couldn't include it there, as the
// class's header would include the new one above it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractClass::IsBaseInHeader(SIDEMembersMove* psMove)
{
	CIDECodeModel*		pcModel;
	CArrayChars			aszBases;
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	size				i;
	size				j;
	uint8				uiKind;
	bool				bInHeader;

	pcModel = mpcContent->GetCodeModel();
	aszBases.Init();
	pcModel->FindClassBases(psMove->sClass.szKey.Text(), false, &aszBases);
	bInHeader = false;
	for (i = 0; !bInHeader && (i < aszBases.NumElements()); i++)
	{
		asLocations.Init();
		if (pcModel->GetSymbolLocations(aszBases.GetText(i), &asLocations, &uiKind))
		{
			for (j = 0; !bInHeader && (j < asLocations.NumElements()); j++)
			{
				psLocation = asLocations.Get(j);
				bInHeader = (psLocation->uiRole == CPPIR_Definition) && (StringInsensitiveCompare(psLocation->szFileName.Text(), psMove->sClass.szFileName.Text()) == 0);
			}
		}
		KillIDELocations(&asLocations);
	}
	aszBases.Kill();
	return bInHeader;
}


//////////////////////////////////////////////////////////////////////////
//
// The new class made of the chosen members: see the class's comment.
// One undo; the files changed are saved and the projects read again, as
// after Move Class.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractClass::Extract(SIDEMembersMove* psMove, int iKind, const char* szName, const char* szField, CChars* pszStatus)
{
	CIDEMoveClass*		pcMoveClass;
	CIDEFileEdits		cFiles;
	SIDEClassExtraction	sExtraction;
	SIDEMovedMember*	psMember;
	CChars				szArguments;
	CChars				szNewHeader;
	CChars				szNewSource;
	CArrayChars			aszNewFiles;
	CArrayChars			aszNewTexts;
	CChars*				pszNewText;
	CChars				szLine;
	const char*			szStem;
	const char*			szText;
	size				uiAt;
	size				i;
	bool				bTemplates;
	bool				bOverlap;
	bool				bResult;

	pcMoveClass = &mpcContent->GetMoveClass();
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	SetTarget(psMove, iKind, szName);
	cFiles.Init(mpcContent);
	szText = cFiles.GetText(psMove->sClass.szFileName.Text());
	if (!szText)
	{
		cFiles.Kill();
		return false;
	}
	szStem = &szName[((szName[0] == 'C') && (szName[1] >= 'A') && (szName[1] <= 'Z')) ? 1 : 0];
	sExtraction.Init(psMove, iKind, szName, szField, szText);
	if ((iKind == IDE_EXTRACT_SUPERCLASS) && !ReadBases(&sExtraction, &cFiles))
	{
		szLine.Init("Can't extract a superclass: ");
		GetIDEScopedName(psMove->sClass.szKey.Text(), &szLine);
		szLine.Append("'s bases can't be read.");
		mpcContent->ShowStatus(szLine.Text(), pszStatus);
		szLine.Kill();
		sExtraction.Kill();
		cFiles.Kill();
		return false;
	}
	sExtraction.bInHeader = !sExtraction.szBases.Empty() && IsBaseInHeader(psMove);
	szArguments.Init();
	sExtraction.bTemplate = NamesParameters(psMove, &cFiles, sExtraction.szBases.Text(), &sExtraction.szTemplate, &szArguments);
	sExtraction.psTo->szKey.Append(szArguments);
	sExtraction.psTo->bTemplate = sExtraction.bTemplate;
	sExtraction.szUsed.Append(szArguments);
	szArguments.Kill();

	//Each chosen member: into the new class, under its access; out of the class unless it is only declared there.
	for (i = 0; i < psMove->apsMembers.NumElements(); i++)
	{
		psMember = psMove->apsMembers.GetPtr(i);
		if (psMember->bChosen && psMember->szWhyNot.Empty())
		{
			ExtractMember(&sExtraction, psMember, &cFiles);
		}
	}
	bTemplates = !sExtraction.bInit || WriteExtractedInit(&sExtraction, &cFiles);

	//The class derives from the new class (a superclass, an interface), and its header #includes the new one.
	if (iKind != IDE_EXTRACT_DELEGATE)
	{
		DeriveFromExtracted(&sExtraction, &cFiles);
	}
	szNewHeader.Init();
	szNewSource.Init();
	aszNewFiles.Init();
	aszNewTexts.Init();
	if (sExtraction.bInHeader)
	{
		//A base of the class is declared in its header, which a header of the new class's couldn't include: the new
		//class goes in the class's header, and its functions defined outside the class in the class's source file.
		szNewHeader.Set(psMove->sClass.szFileName);
		if (!sExtraction.szSourceBlocks.Empty())
		{
			szNewSource.Set(sExtraction.szSourceFile);
		}
		PutExtractedInHeader(&sExtraction, &cFiles);
	}
	else
	{
		pcMoveClass->AppendNewPath(psMove->sClass.szFileName.Text(), szStem, ".h", &szNewHeader);
		if (!sExtraction.szSourceBlocks.Empty())
		{
			pcMoveClass->AppendNewPath(sExtraction.szSourceFile.Text(), szStem, ".cpp", &szNewSource);
		}
		szLine.Init();
		pcMoveClass->FindIncludePlace(szText, "", GetIDEFileNamePart(szNewHeader.Text()), &uiAt, &szLine);
		if (!szLine.Empty())
		{
			cFiles.GetEdits(psMove->sClass.szFileName.Text())->Insert(uiAt, szLine.Text());
		}
		szLine.Kill();

		aszNewFiles.Add(szNewHeader.Text());
		pszNewText = aszNewTexts.Add();
		bTemplates = bTemplates && MakeExtractedHeader(&sExtraction, szNewHeader.Text(), pszNewText);
		if (!szNewSource.Empty())
		{
			aszNewFiles.Add(szNewSource.Text());
			pszNewText = aszNewTexts.Add();
			bTemplates = bTemplates && MakeExtractedSource(&sExtraction, &cFiles, szNewSource.Text(), pszNewText);
		}
	}

	//The new files made, filled and everything written, or what was begun taken away again.
	pcMoveClass->BeginCreating();
	bResult = bTemplates && (sExtraction.uiMoved > 0);
	if (!sExtraction.bInHeader)
	{
		bResult = bResult && pcMoveClass->CreateFile(szNewHeader.Text(), psMove->sClass.szFileName.Text());
		bResult = bResult && (szNewSource.Empty() || pcMoveClass->CreateFile(szNewSource.Text(), sExtraction.szSourceFile.Text()));
	}
	bResult = pcMoveClass->FinishCreating(&cFiles, &aszNewFiles, &aszNewTexts, bResult, &bOverlap);
	ShowExtractedStatus(&sExtraction, bResult, bOverlap, bTemplates, szNewHeader.Text(), szNewSource.Text(), pszStatus);
	aszNewTexts.Kill();
	aszNewFiles.Kill();
	szNewSource.Kill();
	szNewHeader.Kill();
	sExtraction.Kill();
	cFiles.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A chosen member: into the new class, under its access; out of the
// class unless it is only declared there (an abstract one stays and is
// marked override); its definition outside the class moved; and, for a
// class had as a field, named through the field where it is used.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::ExtractMember(SIDEClassExtraction* psExtraction, SIDEMovedMember* psMember, CIDEFileEdits* pcFiles)
{
	CIDEMoveMembers*	pcMembers;
	CChars				szDeclaration;
	CChars*				pszPublic;
	int					iAccess;

	pcMembers = &mpcContent->GetMoveMembers();
	psExtraction->uiMoved++;
	if (!psMember->bAbstract)
	{
		MoveMemberLabels(psExtraction, psMember, pcFiles);
	}
	szDeclaration.Init();
	if (psMember->bAbstract)
	{
		pcMembers->AppendPureText(psMember, psExtraction->szText, &szDeclaration);
	}
	else
	{
		pcMembers->AppendDeclarationText(psExtraction->psMove, psMember, psExtraction->psTo, pcFiles, &szDeclaration);
	}
	iAccess = (psExtraction->iKind == IDE_EXTRACT_DELEGATE) ? IDE_ACCESS_PUBLIC : psMember->iAccess;
	if (psExtraction->bInit && !psExtraction->bInitPlaced && psMember->bFunction)
	{
		//Its Init goes before the first of its functions (how it is written is known once they are all read).
		pszPublic = &psExtraction->aszSections[IDE_ACCESS_PUBLIC];
		pszPublic->Append(pszPublic->Empty() ? "" : "\n");
		pszPublic->Append(IDE_EXTRACT_INIT_PLACE);
		psExtraction->bInitPlaced = true;
	}
	psExtraction->aszSections[iAccess].Append(szDeclaration);
	szDeclaration.Kill();
	if (psMember->bAbstract)
	{
		//It stays, and overrides what the new class declares: it says so.
		pcMembers->MarkOverride(psMember->szKey.Text(), pcFiles);
		return;
	}

	TakeMemberDeclaration(psExtraction, psMember, pcFiles);
	if (psMember->bOutside && pcFiles->GetText(psMember->szOutsideFile.Text()))
	{
		MoveOutsideDefinition(psExtraction, psMember, pcFiles);
	}
	if (psExtraction->iKind == IDE_EXTRACT_DELEGATE)
	{
		NameThroughField(psExtraction, psMember, pcFiles);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Hand written assembly's labels for a member that moves get the class
// it goes to (CIDERename::MoveAssembly).
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::MoveMemberLabels(SIDEClassExtraction* psExtraction, SIDEMovedMember* psMember, CIDEFileEdits* pcFiles)
{
	CChars	szLine;
	size	uiUnsure;

	szLine.Init();
	GetIDESymbolScope(psExtraction->psMove->sClass.szKey.Text(), &szLine);
	if (!szLine.Empty())
	{
		szLine.Append("::");
	}
	szLine.Append(psExtraction->szName);
	psExtraction->uiLabels += mpcContent->GetRename()->MoveAssembly(psMember->szKey.Text(), szLine.Text(), pcFiles, &uiUnsure);
	psExtraction->uiLeft += uiUnsure;
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A member's declaration taken out of the class: for a class had as a
// field, the first of them is replaced by the field of the new class.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::TakeMemberDeclaration(SIDEClassExtraction* psExtraction, SIDEMovedMember* psMember, CIDEFileEdits* pcFiles)
{
	CChars		szLine;
	const char*	szText;
	size		uiStart;
	size		uiEnd;

	szText = psExtraction->szText;
	FindIDERangeOffsets(szText, &psMember->sDeclared, &uiStart, &uiEnd);
	if ((psExtraction->iKind == IDE_EXTRACT_DELEGATE) && !psExtraction->bFieldPut)
	{
		//The field of the new class, where the first of them was.
		for (; (szText[uiEnd] == ' ') || (szText[uiEnd] == '\t') || (szText[uiEnd] == ';'); uiEnd++)
		{
		}
		szLine.Init(psExtraction->szUsed);
		szLine.Append('\t');
		szLine.Append(psExtraction->szField);
		szLine.Append(';');
		pcFiles->GetEdits(psExtraction->psMove->sClass.szFileName.Text())->Replace(uiStart, uiEnd, szLine.Text());
		szLine.Kill();
		psExtraction->bFieldPut = true;
	}
	else
	{
		ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);
		pcFiles->GetEdits(psExtraction->psMove->sClass.szFileName.Text())->Replace(uiStart, uiEnd, "");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A member's definition outside the class taken from where it is: to the
// new class's header if it is in the class's header, otherwise to its
// source file; a template's function is written in the class instead.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::MoveOutsideDefinition(SIDEClassExtraction* psExtraction, SIDEMovedMember* psMember, CIDEFileEdits* pcFiles)
{
	CChars		szBlock;
	const char*	szOutside;
	size		uiStart;
	size		uiEnd;

	szOutside = pcFiles->GetText(psMember->szOutsideFile.Text());
	if (!(psMember->bFunction && (psExtraction->psMove->sClass.bTemplate || psExtraction->psTo->bTemplate)))
	{
		szBlock.Init();
		mpcContent->GetMoveMembers()->AppendOutsideText(psMember, psExtraction->psTo, szOutside, &szBlock);
		if (StringInsensitiveCompare(psMember->szOutsideFile.Text(), psExtraction->psMove->sClass.szFileName.Text()) == 0)
		{
			psExtraction->szHeaderBlocks.Append("\n\n");
			psExtraction->szHeaderBlocks.Append(szBlock);
		}
		else
		{
			psExtraction->szSourceBlocks.Append("\n\n");
			psExtraction->szSourceBlocks.Append(szBlock);
			if (psExtraction->szSourceFile.Empty())
			{
				psExtraction->szSourceFile.Set(psMember->szOutsideFile);
			}
		}
		szBlock.Kill();
	}
	FindIDERangeOffsets(szOutside, &psMember->sOutside, &uiStart, &uiEnd);
	ExtendIDEDeletion(szOutside, &uiStart, &uiEnd, true);
	pcFiles->GetEdits(psMember->szOutsideFile.Text())->Replace(uiStart, uiEnd, "");
}


//////////////////////////////////////////////////////////////////////////
//
// A class had as a field: each place the member is named, outside what
// moves, names it through the field.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::NameThroughField(SIDEClassExtraction* psExtraction, SIDEMovedMember* psMember, CIDEFileEdits* pcFiles)
{
	CIDECodeModel*		pcModel;
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	CChars				szLine;
	const char*			szUser;
	size				j;
	uint8				uiKind;

	pcModel = mpcContent->GetCodeModel();
	asLocations.Init();
	pcModel->GetSymbolLocations(psMember->szKey.Text(), &asLocations, &uiKind);
	for (j = 0; j < asLocations.NumElements(); j++)
	{
		psLocation = asLocations.Get(j);
		if ((psLocation->uiRole != CPPIR_Reference) || IsMoved(psExtraction->psMove, psLocation->szFileName.Text(), psLocation->iLine) || (pcModel->FindProjectOfFile(psLocation->szFileName.Text()) == WORKSPACE_NO_PROJECT))
		{
			continue;
		}
		szUser = pcFiles->GetText(psLocation->szFileName.Text());
		if (szUser)
		{
			szLine.Init(psExtraction->szField);
			szLine.Append('.');
			pcFiles->GetEdits(psLocation->szFileName.Text())->Insert(FindIDETextOffset(szUser, psLocation->iLine, psLocation->iColumn), szLine.Text());
			szLine.Kill();
		}
	}
	KillIDELocations(&asLocations);
}


//////////////////////////////////////////////////////////////////////////
//
// The new class's Init: declared, and defined with the functions that
// have a source file; or in the class, if none has.  Its body is the New
// Function Body template's, and its banner the Definition Banner's.  The
// class it came from calls it.  False if a template can't be applied.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractClass::WriteExtractedInit(SIDEClassExtraction* psExtraction, CIDEFileEdits* pcFiles)
{
	CChars*	pszPublic;
	CChars	szInitBody;
	CChars	szBlock;
	bool	bTemplates;

	pszPublic = &psExtraction->aszSections[IDE_ACCESS_PUBLIC];
	if (!psExtraction->bInitPlaced)
	{
		pszPublic->Append(pszPublic->Empty() ? "" : "\n");
		pszPublic->Append(IDE_EXTRACT_INIT_PLACE);
	}
	szInitBody.Init("{\n");
	bTemplates = mpcContent->GetFileTemplates()->ApplyCode(IDE_TEMPLATE_NEW_FUNCTION_BODY, &szInitBody, "FUNCTION_NAME", "Init", "BODY", "", NULL);
	szInitBody.Append("}");
	if (psExtraction->szSourceFile.Empty())
	{
		szBlock.Init("\tvoid\tInit(void)");
		mpcContent->GetDefinitions()->AppendBodyInClass(szInitBody.Text(), "\t", &szBlock);
		szBlock.Append('\n');
		pszPublic->Replace(IDE_EXTRACT_INIT_PLACE, szBlock.Text());
		szBlock.Kill();
	}
	else
	{
		pszPublic->Replace(IDE_EXTRACT_INIT_PLACE, "\tvoid\tInit(void);\n");
		szBlock.Init("\n\n");
		bTemplates = bTemplates && mpcContent->GetFileTemplates()->ApplyCode(IDE_TEMPLATE_DEFINITION_BANNER, &szBlock, NULL);
		szBlock.Append("void ")->Append(psExtraction->szName)->Append("::Init(void)\n")->Append(szInitBody)->Append('\n');
		psExtraction->szSourceBlocks.Insert(0, szBlock.Text());
		szBlock.Kill();
	}
	szInitBody.Kill();
	AddInitCalls(psExtraction->psMove, psExtraction->szField, pcFiles);
	return bTemplates;
}


//////////////////////////////////////////////////////////////////////////
//
// The class derives from the new class (a superclass, an interface):
// after its other bases, or its first.  A superclass of a class with
// bases has taken them: the class derives from it alone, public.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::DeriveFromExtracted(SIDEClassExtraction* psExtraction, CIDEFileEdits* pcFiles)
{
	CChars		szLine;
	const char*	szText;
	size		uiAt;
	size		uiBrace;
	size		i;
	bool		bBases;

	if (!psExtraction->szBases.Empty())
	{
		szLine.Init(": public ");
		szLine.Append(psExtraction->szUsed);
		pcFiles->GetEdits(psExtraction->psMove->sClass.szFileName.Text())->Replace(psExtraction->uiBasesStart, psExtraction->uiBasesEnd, szLine.Text());
		szLine.Kill();
		return;
	}

	szText = psExtraction->szText;
	uiAt = FindIDETextOffset(szText, psExtraction->psMove->sClass.sRange.iLine, psExtraction->psMove->sClass.sRange.iColumn);
	for (uiBrace = uiAt; (szText[uiBrace] != '\0') && (szText[uiBrace] != '{'); uiBrace++)
	{
	}
	bBases = false;
	for (i = uiAt; i < uiBrace; i++)
	{
		bBases = bBases || ((szText[i] == ':') && (szText[i + 1] != ':') && (szText[i - 1] != ':'));
	}
	uiAt = SkipIDEWhiteSpaceBack(szText, uiBrace);
	szLine.Init(bBases ? ", public " : " : public ");
	szLine.Append(psExtraction->szUsed);
	pcFiles->GetEdits(psExtraction->psMove->sClass.szFileName.Text())->Insert(uiAt, szLine.Text());
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The new class: its template<...>, its bases, its sections (private,
// protected, public: as classes here are written) and the definitions
// that go in its header.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::AppendExtractedClass(SIDEClassExtraction* psExtraction, CChars* pszDest)
{
	size	i;
	bool	bAfter;

	if (psExtraction->bTemplate)
	{
		pszDest->Append(psExtraction->szTemplate)->Append('\n');
	}
	pszDest->Append("class ")->Append(psExtraction->szName);
	if (!psExtraction->szBases.Empty())
	{
		pszDest->Append(" : ")->Append(psExtraction->szBases);
	}
	pszDest->Append("\n{\n");
	bAfter = false;
	for (i = 3; i > 0; i--)
	{
		if (!psExtraction->aszSections[i - 1].Empty())
		{
			pszDest->Append(bAfter ? "\n" : "");
			pszDest->Append(gaszIDEExtractAccess[i - 1])->Append(":\n")->Append(psExtraction->aszSections[i - 1]);
			bAfter = true;
		}
	}
	pszDest->Append("};\n");
	pszDest->Append(psExtraction->szHeaderBlocks);
}


//////////////////////////////////////////////////////////////////////////
//
// The new header's text, from the C++ Header template: the class's
// header's #includes (its bases' headers among them), and the new class.
// False if the template can't be applied.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractClass::MakeExtractedHeader(SIDEClassExtraction* psExtraction, const char* szNewHeader, CChars* pszDest)
{
	CIDEMoveClass*	pcMoveClass;
	CChars			szHeaderIncludes;
	CChars			szHeaderBody;
	bool			bResult;

	pcMoveClass = &mpcContent->GetMoveClass();
	szHeaderIncludes.Init();
	pcMoveClass->AppendIncludes(psExtraction->szText, &szHeaderIncludes);
	szHeaderBody.Init();
	AppendExtractedClass(psExtraction, &szHeaderBody);
	bResult = pcMoveClass->AppendNewFileText(IDE_TEMPLATE_CPP_HEADER, szNewHeader, psExtraction->psMove->sClass.szFileName.Text(), psExtraction->szName, szHeaderIncludes.Text(), szHeaderBody.Text(), pszDest);
	szHeaderBody.Kill();
	szHeaderIncludes.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The new source file's text, from the C++ Source template, if anything
// of the class is defined in one: that file's #includes, and the
// definitions.  False if the template can't be applied.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractClass::MakeExtractedSource(SIDEClassExtraction* psExtraction, CIDEFileEdits* pcFiles, const char* szNewSource, CChars* pszDest)
{
	CIDEMoveClass*	pcMoveClass;
	CChars			szIncludes;
	const char*		szOutside;
	bool			bResult;

	szOutside = pcFiles->GetText(psExtraction->szSourceFile.Text());
	if (!szOutside)
	{
		return true;
	}
	pcMoveClass = &mpcContent->GetMoveClass();
	szIncludes.Init();
	pcMoveClass->AppendIncludes(szOutside, &szIncludes);
	bResult = pcMoveClass->AppendNewFileText(IDE_TEMPLATE_CPP_SOURCE, szNewSource, psExtraction->szSourceFile.Text(), psExtraction->szName, szIncludes.Text(), psExtraction->szSourceBlocks.Text(), pszDest);
	szIncludes.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The new class put in the class's header, as a base of the class is
// declared there: just above the class (its template<...> and the
// comment over it), so below the base.  Its functions defined outside
// the class go at the end of the class's source file they came from.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::PutExtractedInHeader(SIDEClassExtraction* psExtraction, CIDEFileEdits* pcFiles)
{
	SIDEMoveClass*	psClass;
	CChars			szClass;
	const char*		szText;
	const char*		szSource;
	size			uiAt;
	size			uiEnd;

	psClass = &psExtraction->psMove->sClass;
	szText = psExtraction->szText;
	uiAt = FindIDETextOffset(szText, psClass->sRange.iLine, psClass->sRange.iColumn);
	uiEnd = SkipIDEWhiteSpaceBack(szText, uiAt);
	if (psClass->bTemplate && (uiEnd > 0) && (szText[uiEnd - 1] == '>'))
	{
		for (uiEnd--; (uiEnd > 0) && (strncmp(&szText[uiEnd], "template", 8) != 0); uiEnd--)
		{
		}
		uiAt = (strncmp(&szText[uiEnd], "template", 8) == 0) ? uiEnd : uiAt;
	}
	szClass.Init();
	AppendExtractedClass(psExtraction, &szClass);
	if (!szClass.EndsWith("\n"))
	{
		szClass.Append('\n');
	}
	szClass.Append("\n\n");
	pcFiles->GetEdits(psClass->szFileName.Text())->Insert(FindIDECommentStart(szText, uiAt), szClass.Text());
	szClass.Kill();

	szSource = psExtraction->szSourceBlocks.Empty() ? NULL : pcFiles->GetText(psExtraction->szSourceFile.Text());
	if (szSource)
	{
		szClass.Init(psExtraction->szSourceBlocks);
		if (!szClass.EndsWith("\n"))
		{
			szClass.Append('\n');
		}
		pcFiles->GetEdits(psExtraction->szSourceFile.Text())->Insert(strlen(szSource), szClass.Text());
		szClass.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was done said: the members and the files they are in now, and
// the assembly labels; or why it wasn't, if the edits overlap, a
// template can't be applied or the new files can't be made or opened.
//
//////////////////////////////////////////////////////////////////////////
void CIDEExtractClass::ShowExtractedStatus(SIDEClassExtraction* psExtraction, bool bResult, bool bOverlap, bool bTemplates, const char* szNewHeader, const char* szNewSource, CChars* pszStatus)
{
	CChars		szMessage;
	const char*	szCant;
	int			iKind;

	iKind = psExtraction->iKind;
	szCant = (iKind == IDE_EXTRACT_SUPERCLASS) ? "Can't extract a superclass: " : ((iKind == IDE_EXTRACT_INTERFACE) ? "Can't extract an interface: " : "Can't extract a class: ");
	if (bResult)
	{
		szMessage.Init("Extracted the ");
		szMessage.Append(gaszIDEExtractKinds[iKind]);
		szMessage.Append(' ');
		szMessage.Append(psExtraction->szName);
		szMessage.Append(" from ");
		GetIDEScopedName(psExtraction->psMove->sClass.szKey.Text(), &szMessage);
		szMessage.Append(": ");
		AppendIDECount(&szMessage, psExtraction->uiMoved, " member, in ", " members, in ");
		szMessage.Append(GetIDEFileNamePart(szNewHeader));
		if (szNewSource[0] != '\0')
		{
			szMessage.Append(" and ");
			szMessage.Append(GetIDEFileNamePart(szNewSource));
		}
		if (psExtraction->uiLabels > 0)
		{
			AppendIDECount(szMessage.Append("; "), psExtraction->uiLabels, " label in assembly changed", " labels in assembly changed");
		}
		if (psExtraction->uiLeft > 0)
		{
			AppendIDECount(szMessage.Append("; "), psExtraction->uiLeft, " label that may be an overload's left", " labels that may be an overload's left");
		}
		szMessage.Append(".");
	}
	else if (bOverlap)
	{
		szMessage.Init(szCant);
		szMessage.Append(IDE_EDITS_OVERLAP)->Append('.');
	}
	else if (!bTemplates)
	{
		szMessage.Init((iKind == IDE_EXTRACT_SUPERCLASS) ? "Extract Superclass: " : ((iKind == IDE_EXTRACT_INTERFACE) ? "Extract Interface: " : "Extract Class: "));
		szMessage.Append(mpcContent->GetFileTemplates()->GetError())->Append('.');
	}
	else if (psExtraction->uiMoved > 0)
	{
		//The new files couldn't be made (one of their names is a file already) or opened: said, not silent, as Move
		//Class says it (CleanupPlan2 question 29).
		szMessage.Init(szCant);
		szMessage.Append("its new files couldn't be made or opened.");
	}
	else
	{
		return;
	}
	mpcContent->ShowStatus(szMessage.Text(), pszStatus);
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog says why the names written can't be had.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractClass::ApproveName(void)
{
	CChars	szProblem;
	bool	bProblem;

	szProblem.Init();
	bProblem = FindProblem(mpsShown, miShownKind, mpNameField->GetText(), mpFieldField.IsNotNull() ? mpFieldField->GetText() : "", &szProblem);
	if (bProblem && szProblem.Equals("no member is chosen"))
	{
		//What is chosen is ticked in the dialog, and looked at when it is done.
		bProblem = false;
		szProblem.Clear();
	}
	if (bProblem)
	{
		if ((szProblem.Text()[0] >= 'a') && (szProblem.Text()[0] <= 'z'))
		{
			szProblem.Text()[0] -= 'a' - 'A';
		}
		szProblem.Append('.');
	}
	mpError->SetText(szProblem.Text());
	szProblem.Kill();
	return !bProblem;
}


//////////////////////////////////////////////////////////////////////////
//
// Extract Superclass, Interface or Class for the class at the caret: its
// dialog (the new class's name, the field's for a class, and a tick for
// each member), Problems Detected if anything stands in the way, then the
// extraction.  False if nothing changed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEExtractClass::ShowExtract(int iKind)
{
	SIDEMembersMove					sMove;
	SIDEMovedMember*				psMember;
	CArrayChars						aszConflicts;
	Ptr<CTable>						pMembers;
	CChars							szLabel;
	CChars							szMessage;
	CChars							szName;
	CChars							szField;
	CChars							szProblem;
	size							i;
	bool							bResult;

	sMove.Init();
	if (!FindExtraction(&sMove))
	{
		mpcContent->ShowStatus("There is no class at the caret to extract from.");
		sMove.Kill();
		return false;
	}
	szMessage.Init();
	GetIDEScopedName(sMove.sClass.szKey.Text(), &szMessage);
	if (!sMove.bMovable)
	{
		szMessage.Insert(0, "Can't extract from ");
		szMessage.Append(": ");
		szMessage.Append(sMove.szWhyNot);
		szMessage.Append(".");
		mpcContent->ShowStatus(szMessage.Text());
		szMessage.Kill();
		sMove.Kill();
		return false;
	}
	szMessage.Insert(0, (iKind == IDE_EXTRACT_SUPERCLASS) ? "Extract Superclass from " : ((iKind == IDE_EXTRACT_INTERFACE) ? "Extract Interface from " : "Extract Class from "));
	OMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), szMessage.Text());
	szMessage.Kill();
	mpsShown = &sMove;
	miShownKind = iKind;
	mpNameField = mpDialog->AddTextField("New class:", "");
	mpFieldField = NULL;
	if (iKind == IDE_EXTRACT_DELEGATE)
	{
		mpFieldField = mpDialog->AddTextField("Field:", "");
	}
	//The members in a table, as Pull Members Up's: a tick for each that goes and, for a superclass, a second for
	//each function that stays in the class and is only declared, abstract, in the superclass (IntelliJ's column).
	mpDialog->AddDivider("Members");
	pMembers = OMalloc<CTable>(mpDialog->GetWindow(), mpDialog->GetLook()->pcTheme);
	pMembers->AddColumn("Extract", TCK_Tick, 0);
	pMembers->AddColumn("Member", TCK_Text, 1);
	pMembers->SetColumnEditable(1, false);
	if (iKind == IDE_EXTRACT_SUPERCLASS)
	{
		pMembers->AddColumn("Make abstract", TCK_Tick, 0);
	}
	for (i = 0; i < sMove.apsMembers.NumElements(); i++)
	{
		psMember = sMove.apsMembers.GetPtr(i);
		szLabel.Init(psMember->szName);
		if (!psMember->szWhyNot.Empty())
		{
			szLabel.Append("  (")->Append(psMember->szWhyNot)->Append(")");
		}
		pMembers->AddRow();
		pMembers->SetCellTicked((int32)i, 0, psMember->bChosen);
		pMembers->SetCellEditable((int32)i, 0, psMember->szWhyNot.Empty());
		pMembers->SetCellText((int32)i, 1, szLabel.Text());
		if (iKind == IDE_EXTRACT_SUPERCLASS)
		{
			pMembers->SetCellTicked((int32)i, 2, psMember->bAbstract);
			pMembers->SetCellEditable((int32)i, 2, psMember->bFunction && psMember->szWhyNot.Empty());
		}
		szLabel.Kill();
	}
	pMembers->SetVisibleRows((sMove.apsMembers.NumElements() < 12) ? (int32)sMove.apsMembers.NumElements() : 12);
	pMembers->SetAlignment(CSH_Stretch, CSV_Top);
	mpDialog->AddEditor(NULL, pMembers);
	mpError = mpDialog->GetForm()->AddText("", true);
	mpDialog->SetOKCaption("Refactor");
	mpDialog->SetApprover(this, &CIDEExtractClass::ApproveName);
	bResult = mpDialog->Show(560);
	szName.Init(bResult ? mpNameField->GetText() : "");
	szField.Init((bResult && mpFieldField.IsNotNull()) ? mpFieldField->GetText() : "");
	for (i = 0; bResult && (i < sMove.apsMembers.NumElements()); i++)
	{
		psMember = sMove.apsMembers.GetPtr(i);
		psMember->bChosen = psMember->szWhyNot.Empty() && pMembers->IsCellTicked((int32)i, 0);
		if (iKind == IDE_EXTRACT_SUPERCLASS)
		{
			psMember->bAbstract = psMember->bChosen && psMember->bFunction && pMembers->IsCellTicked((int32)i, 2);
		}
	}
	pMembers = NULL;
	mpDialog->ClearApprover();
	mpNameField = NULL;
	mpFieldField = NULL;
	mpError = NULL;
	mpDialog = NULL;
	mpsShown = NULL;
	if (bResult)
	{
		szProblem.Init();
		if (FindProblem(&sMove, iKind, szName.Text(), szField.Text(), &szProblem))
		{
			szProblem.Insert(0, "Can't extract it: ");
			szProblem.Append(".");
			mpcContent->ShowStatus(szProblem.Text());
			bResult = false;
		}
		szProblem.Kill();
	}
	if (bResult)
	{
		aszConflicts.Init();
		FindConflicts(&sMove, iKind, szName.Text(), &aszConflicts);
		bResult = (aszConflicts.NumElements() == 0) || mpcContent->GetConflicts()->ShowConflicts(&aszConflicts);
		aszConflicts.Kill();
		bResult = bResult && Extract(&sMove, iKind, szName.Text(), szField.Text());
	}
	szField.Kill();
	szName.Kill();
	sMove.Kill();
	return bResult;
}
