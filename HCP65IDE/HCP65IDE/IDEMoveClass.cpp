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
#include "BaseLib/NameMatcher.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPIndex.h"
#include "WindowLib/GridContainer.h"
#include "IDEContent.h"
#include "IDETemplateVariables.h"
#include "IDERename.h"
#include "IDEFileRename.h"
#include "IDESafeDelete.h"
#include "IDEMoveMembers.h"
#include "IDEMoveClass.h"
#include "IDEMoveNamespace.h"
#include "IDEContextActions.h"
#include "IDEUsedNames.h"
#include "IDEIncludes.h"
#include "IDEConflicts.h"


#define IDE_MOVE_CLASS_END_LINE		0x3fffffff


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEClassMove::Init(void)
{
	szKey.Init();
	szName.Init();
	bMovable = false;
	szWhyNot.Init();
	szHeader.Init();
	memset(&sClass, 0, sizeof(SCPPSyntaxRange));
	asOutside.Init();
	szSource.Init();
	szStem.Init();
	aszUsers.Init();
	bHeaderUses = false;
	bNeedsHeader = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEClassMove::Kill(void)
{
	aszUsers.Kill();
	szStem.Kill();
	szSource.Kill();
	KillIDEFileRanges(&asOutside);
	szHeader.Kill();
	szWhyNot.Kill();
	szName.Kill();
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What is taken out of a file, where it is the last thing in it: the
// blank lines before it go too, so the file doesn't end with them.
//
//////////////////////////////////////////////////////////////////////////
static void ExtendIDEDeletionAtEnd(const char* szText, size* puiStart, size uiEnd)
{
	size	uiStart;
	size	uiPrevious;
	size	i;
	bool	bBlank;

	i = SkipIDEWhiteSpace(szText, uiEnd);
	if (szText[i] != '\0')
	{
		return;
	}
	uiStart = *puiStart;
	while (uiStart > 0)
	{
		uiPrevious = FindSourceLineStart(szText, uiStart - 1);
		bBlank = true;
		for (i = uiPrevious; i < uiStart; i++)
		{
			bBlank = bBlank && ((szText[i] == ' ') || (szText[i] == '\t') || (szText[i] == '\r') || (szText[i] == '\n'));
		}
		if (!bBlank)
		{
			break;
		}
		uiStart = uiPrevious;
	}
	*puiStart = uiStart;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the name the #include at uiLine includes is (between its quotes
// or angle brackets).  False if the line isn't an #include of a name in
// quotes or angle brackets.
//
//////////////////////////////////////////////////////////////////////////
static bool FindIDEIncludeName(const char* szText, size uiLine, size* puiName, size* puiNameEnd)
{
	size	i;
	char	cClose;

	i = SkipSourceBlanks(szText, uiLine);
	if (szText[i] != '#')
	{
		return false;
	}
	i = SkipSourceBlanks(szText, i + 1);
	if (strncmp(&szText[i], "include", 7) != 0)
	{
		return false;
	}
	for (i += 7; (szText[i] == ' ') || (szText[i] == '\t'); i++)
	{
	}
	if ((szText[i] != '"') && (szText[i] != '<'))
	{
		return false;
	}
	cClose = (szText[i] == '"') ? '"' : '>';
	*puiName = i + 1;
	for (i++; (szText[i] != cClose) && (szText[i] != '\n') && (szText[i] != '\0'); i++)
	{
	}
	*puiNameEnd = i;
	return szText[i] == cClose;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mpsMove = NULL;
	mpsFunctionMove = NULL;
	mcUnits.Init(pcContent);
	maszCreated.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpDialog);
	M_Pointer(mpNameField);
	M_Pointer(mpHeaderField);
	M_Pointer(mpChooseButton);
	M_Pointer(mpError);
	U_Pointer(mpsMove);
	U_Pointer(mpsFunctionMove);
	U_Unknown(CIDERefactorUnits, mcUnits);
	U_Unknown(CArrayChars, maszCreated);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::Free(void)
{
	maszCreated.Kill();
	mcUnits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// F6, IntelliJ's Move.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("Refactor.MoveClass", "Move...", "F6", Ptr<CImageCel>(), this, &CIDEMoveClass::ShowMove)->SetEnabledCheck(this, &CIDEMoveClass::CanMove);
	pCommands->AddPosted("Refactor.CopyClass", "Copy Class...", "", Ptr<CImageCel>(), this, &CIDEMoveClass::ShowCopy)->SetEnabledCheck(this, &CIDEMoveClass::CanMove);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AddEditorItems(Ptr<CMenuContainer> pRefactor)
{
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.MoveClass"));
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.CopyClass"));
}


//////////////////////////////////////////////////////////////////////////
//
// Show Context Actions: a class can be moved and copied, a function
// that is no class's moved.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AddContextActions(SIDECaretContext* psContext)
{
	if (psContext->bClass)
	{
		psContext->Offer("Refactor.MoveClass");
		psContext->Offer("Refactor.CopyClass");
	}
	else if (psContext->bFunction && !psContext->bMember)
	{
		psContext->Offer("Refactor.MoveClass");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::CanMove(void)
{
	return IsSymbolAtCaret();
}


//////////////////////////////////////////////////////////////////////////
//
// A definition outside the class added to the move's, in its file's
// order (the header's first); one already in them (or inside one of
// them) isn't added again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AddOutside(SIDEClassMove* psMove, const char* szFileName, SCPPSyntaxRange* psRange)
{
	SIDEFileRange*	psOther;
	SIDEFileRange	sRange;
	size			uiAt;
	bool			bHeader;
	bool			bOtherHeader;
	bool			bSameFile;

	if (IsMoved(psMove, szFileName, psRange->iLine))
	{
		return;
	}
	bHeader = StringInsensitiveCompare(szFileName, psMove->szHeader.Text()) == 0;
	for (uiAt = 0; uiAt < psMove->asOutside.NumElements(); uiAt++)
	{
		psOther = psMove->asOutside.Get(uiAt);
		bOtherHeader = StringInsensitiveCompare(psOther->szFileName.Text(), psMove->szHeader.Text()) == 0;
		bSameFile = StringInsensitiveCompare(psOther->szFileName.Text(), szFileName) == 0;
		if ((bHeader && !bOtherHeader) || (bSameFile && (psOther->iLine > psRange->iLine)))
		{
			break;
		}
	}
	sRange.Init(szFileName, psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn);
	psMove->asOutside.InsertAt(&sRange, uiAt);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a line of a file is in what moves: the class, or one of its
// members' definitions outside it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::IsMoved(SIDEClassMove* psMove, const char* szFileName, int32 iLine)
{
	SIDEFileRange*	psRange;
	size			i;

	if ((StringInsensitiveCompare(szFileName, psMove->szHeader.Text()) == 0) && (iLine >= psMove->sClass.iLine) && (iLine <= psMove->sClass.iEndLine))
	{
		return true;
	}
	for (i = 0; i < psMove->asOutside.NumElements(); i++)
	{
		psRange = psMove->asOutside.Get(i);
		if ((StringInsensitiveCompare(szFileName, psRange->szFileName.Text()) == 0) && (iLine >= psRange->iLine) && (iLine <= psRange->iEndLine))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What Move Class to Its Own Files has to work with, for the class the
// caret is in (on its name or one of its members).  False if there is no
// class there; psDest->bMovable says whether it can be moved, szWhyNot
// why not.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::FindMove(SIDEClassMove* psDest, bool bCopy)
{
	CIDECodeModel*			pcModel;
	CArrayIDELocations		asLocations;
	CArrayIDEFileRanges		asRanges;
	CArrayChars				aszKeys;
	SIDELocation*			psLocation;
	CIDERefactorUnit*		pcUnit;
	CCPPSyntax*				pcClass;
	CCPPSyntax*				pcOuter;
	CCPPSyntaxDeclarator*	pcDeclarator;
	SIDESignatureSite		sSite;
	SCPPSyntaxRange			sRange;
	CChars					szKey;
	CChars					szScope;
	CChars					szPrefix;
	CChars					szOwnName;
	const char*				szWhyNot;
	size					uiOthers;
	size					i;
	size					j;
	uint8					uiKind;
	bool					bFound;

	pcModel = mpcContent->GetCodeModel();
	szKey.Init();
	if (!FindCaretSymbol(&szKey, &uiKind))
	{
		szKey.Kill();
		return false;
	}
	if (IsCPPClassKind(uiKind))
	{
		psDest->szKey.Set(szKey);
	}
	else
	{
		GetIDESymbolScope(szKey.Text(), &psDest->szKey);
	}
	szKey.Kill();

	//Where it is defined: all of its definition, from its template<...> to its ;.
	asLocations.Init();
	bFound = false;
	if (!psDest->szKey.Empty() && pcModel->GetSymbolLocations(psDest->szKey.Text(), &asLocations, &uiKind) && (IsCPPClassKind(uiKind)))
	{
		for (i = 0; !bFound && (i < asLocations.NumElements()); i++)
		{
			psLocation = asLocations.Get(i);
			if ((psLocation->uiRole != CPPIR_Definition) || (pcModel->FindProjectOfFile(psLocation->szFileName.Text()) == WORKSPACE_NO_PROJECT))
			{
				continue;
			}
			pcUnit = mcUnits.Get(psLocation->szFileName.Text());
			pcClass = pcUnit ? pcUnit->FindAncestor(pcUnit->FindNodeAt(psLocation->iLine, psLocation->iColumn), CPPS_ClassSpecifier) : NULL;
			pcOuter = pcClass ? pcUnit->FindAncestor(pcClass, CPPS_SimpleDeclaration) : NULL;
			pcOuter = pcOuter ? pcOuter : pcClass;
			while (pcOuter && pcOuter->mpcParent && (pcOuter->mpcParent->GetKind() == CPPS_TemplateDeclaration))
			{
				pcOuter = pcOuter->mpcParent;
			}
			if (pcOuter && pcUnit->GetRange(pcOuter, &psDest->sClass))
			{
				psDest->szHeader.Set(psLocation->szFileName);
				bFound = true;
			}
		}
	}
	KillIDELocations(&asLocations);
	if (!bFound)
	{
		mcUnits.Clear();
		return false;
	}
	GetIDEScopedName(psDest->szKey.Text(), &psDest->szName);
	szOwnName.Init();
	GetIDESymbolName(psDest->szKey.Text(), &szOwnName);
	psDest->szStem.Set(&szOwnName.Text()[((szOwnName.Text()[0] == 'C') && (szOwnName.Text()[1] >= 'A') && (szOwnName.Text()[1] <= 'Z')) ? 1 : 0]);
	szOwnName.Kill();
	psDest->bMovable = true;

	//A class declared in another moves with it.
	szScope.Init();
	GetIDESymbolScope(psDest->szKey.Text(), &szScope);
	if (!szScope.Empty() && pcModel->GetSymbolKind(szScope.Text(), &uiKind) && (IsCPPClassKind(uiKind)))
	{
		psDest->bMovable = false;
		psDest->szWhyNot.Set("it is declared in ");
		psDest->szWhyNot.Append(szScope);
	}
	szScope.Kill();

	//Its members' definitions outside it.
	szPrefix.Init(psDest->szKey);
	szPrefix.Append("::");
	asRanges.Init();
	asRanges.Add()->Init(psDest->szHeader.Text(), psDest->sClass.iLine, psDest->sClass.iColumn, psDest->sClass.iEndLine, psDest->sClass.iEndColumn);
	aszKeys.Init();
	pcModel->FindSymbolsDeclaredIn(&asRanges, &aszKeys);
	KillIDEFileRanges(&asRanges);
	for (i = 0; psDest->bMovable && (i < aszKeys.NumElements()); i++)
	{
		szScope.Init();
		GetIDESymbolScope(aszKeys.GetText(i), &szScope);
		bFound = aszKeys.Get(i)->StartsWith(szPrefix.Text()) && !szScope.Contains("(");
		szScope.Kill();
		asLocations.Init();
		if (bFound && pcModel->GetSymbolLocations(aszKeys.GetText(i), &asLocations, &uiKind) &&
			(IsCPPFunctionKind(uiKind) || (uiKind == CPPSK_Variable) || (uiKind == CPPSK_Field)))
		{
			for (j = 0; j < asLocations.NumElements(); j++)
			{
				psLocation = asLocations.Get(j);
				if ((psLocation->uiRole != CPPIR_Definition) || IsMoved(psDest, psLocation->szFileName.Text(), psLocation->iLine))
				{
					continue;
				}
				pcUnit = mcUnits.Get(psLocation->szFileName.Text());
				bFound = false;
				if (pcUnit && (IsCPPFunctionKind(uiKind)))
				{
					sSite.Init();
					bFound = mpcContent->GetSignatures()->ReadSite(pcUnit, psLocation, "", &sSite, &szWhyNot);
					sRange = sSite.sAll;
					sSite.Kill();
				}
				else if (pcUnit)
				{
					pcDeclarator = pcUnit->FindOutermostDeclarator(pcUnit->FindNodeAt(psLocation->iLine, psLocation->iColumn));
					pcOuter = pcUnit->FindDeclarationOf(pcDeclarator);
					bFound = pcOuter && pcUnit->GetRange(pcOuter, &sRange);
				}
				if (!bFound)
				{
					psDest->bMovable = false;
					psDest->szWhyNot.Set("a definition of ");
					GetIDEScopedName(aszKeys.GetText(i), &psDest->szWhyNot);
					psDest->szWhyNot.Append(" can't be read (a macro makes it)");
					break;
				}
				AddOutside(psDest, psLocation->szFileName.Text(), &sRange);
			}
		}
		KillIDELocations(&asLocations);
	}
	aszKeys.Kill();

	//One source file has them, if any has.
	for (i = 0; psDest->bMovable && (i < psDest->asOutside.NumElements()); i++)
	{
		if (StringInsensitiveCompare(psDest->asOutside.Get(i)->szFileName.Text(), psDest->szHeader.Text()) == 0)
		{
			continue;
		}
		if (psDest->szSource.Empty())
		{
			psDest->szSource.Set(psDest->asOutside.Get(i)->szFileName);
		}
		else if (StringInsensitiveCompare(psDest->asOutside.Get(i)->szFileName.Text(), psDest->szSource.Text()) != 0)
		{
			psDest->bMovable = false;
			psDest->szWhyNot.Set("its members are defined in more than one file (");
			psDest->szWhyNot.Append(FindPathFileName(psDest->szSource.Text()))->Append(", ")->Append(FindPathFileName(psDest->asOutside.Get(i)->szFileName.Text()))->Append(")");
		}
	}

	//It shares its header with something (a copy needn't).
	if (psDest->bMovable && !bCopy)
	{
		asRanges.Init();
		asRanges.Add()->Init(psDest->szHeader.Text(), 0, 0, IDE_MOVE_CLASS_END_LINE, 0);
		aszKeys.Init();
		pcModel->FindSymbolsDeclaredIn(&asRanges, &aszKeys);
		//Another class, enum, typedef, function or variable (not what is in one: a parameter, an enumerator).
		uiOthers = 0;
		for (i = 0; i < aszKeys.NumElements(); i++)
		{
			if (aszKeys.Get(i)->Equals(psDest->szKey.Text()) || aszKeys.Get(i)->StartsWith(szPrefix.Text()) || (aszKeys.GetText(i)[0] == '@'))
			{
				continue;
			}
			szScope.Init();
			GetIDESymbolScope(aszKeys.GetText(i), &szScope);
			if (pcModel->GetSymbolKind(aszKeys.GetText(i), &uiKind) && !szScope.Contains("(") &&
				(IsCPPClassKind(uiKind) || (uiKind == CPPSK_Enum) || (uiKind == CPPSK_Typedef) || (uiKind == CPPSK_Function) ||
				 (uiKind == CPPSK_FunctionTemplate) || (uiKind == CPPSK_Variable)))
			{
				uiOthers++;
			}
			szScope.Kill();
		}
		aszKeys.Kill();
		KillIDEFileRanges(&asRanges);
		if (uiOthers == 0)
		{
			psDest->bMovable = false;
			psDest->szWhyNot.Set("it is the only thing ");
			psDest->szWhyNot.Append(FindPathFileName(psDest->szHeader.Text()));
			psDest->szWhyNot.Append(" declares: Rename File renames its files");
		}
	}
	szPrefix.Kill();
	if (psDest->bMovable)
	{
		FindUsers(psDest);
		if (psDest->bHeaderUses && psDest->bNeedsHeader && !bCopy)
		{
			psDest->bMovable = false;
			psDest->szWhyNot.Set("it and what stays in ");
			psDest->szWhyNot.Append(FindPathFileName(psDest->szHeader.Text()));
			psDest->szWhyNot.Append(" each name the other: their headers would each have to #include the other");
		}
	}
	mcUnits.Clear();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Who names the class or a member of it, outside what moves (the files,
// and whether what stays in its header does), and whether what moves
// names anything that stays in its header.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::FindUsers(SIDEClassMove* psMove)
{
	CIDECodeModel*		pcModel;
	CArrayIDEFileRanges	asRanges;
	CArrayIDELocations	asLocations;
	CArrayChars			aszKeys;
	SIDEFileRange*		psRange;
	CChars				szPrefix;
	size				i;
	size				j;
	uint8				uiKind;

	pcModel = mpcContent->GetCodeModel();
	szPrefix.Init(psMove->szKey);
	szPrefix.Append("::");
	asRanges.Init();
	asRanges.Add()->Init(psMove->szHeader.Text(), psMove->sClass.iLine, psMove->sClass.iColumn, psMove->sClass.iEndLine, psMove->sClass.iEndColumn);
	aszKeys.Init();
	aszKeys.Add(psMove->szKey.Text());
	pcModel->FindSymbolsDeclaredIn(&asRanges, &aszKeys);
	for (i = 0; i < aszKeys.NumElements(); i++)
	{
		if (!aszKeys.Get(i)->Equals(psMove->szKey.Text()) && !aszKeys.Get(i)->StartsWith(szPrefix.Text()))
		{
			continue;
		}
		asLocations.Init();
		pcModel->GetSymbolLocations(aszKeys.GetText(i), &asLocations, &uiKind);
		for (j = 0; j < asLocations.NumElements(); j++)
		{
			if (IsMoved(psMove, asLocations.Get(j)->szFileName.Text(), asLocations.Get(j)->iLine) || (pcModel->FindProjectOfFile(asLocations.Get(j)->szFileName.Text()) == WORKSPACE_NO_PROJECT))
			{
				continue;
			}
			if (aszKeys.Get(i)->Equals(psMove->szKey.Text()) && (asLocations.Get(j)->uiRole == CPPIR_Declaration))
			{
				//class CFoo;: a file that declares it ahead doesn't need its header, and an #include of it there
				//could make a cycle.
				continue;
			}
			if (StringInsensitiveCompare(asLocations.Get(j)->szFileName.Text(), psMove->szHeader.Text()) == 0)
			{
				psMove->bHeaderUses = true;
			}
			else
			{
				psMove->aszUsers.AddIfUnique(asLocations.Get(j)->szFileName.Text());
			}
		}
		KillIDELocations(&asLocations);
	}
	aszKeys.Kill();

	//What moves names: is any of it declared in what stays in the header?
	for (i = 0; i < psMove->asOutside.NumElements(); i++)
	{
		psRange = psMove->asOutside.Get(i);
		asRanges.Add()->Init(psRange->szFileName.Text(), psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn);
	}
	aszKeys.Init();
	pcModel->FindSymbolsUsedIn(&asRanges, &aszKeys);
	pcModel->FindMacrosUsedIn(&asRanges, &aszKeys);
	for (i = 0; !psMove->bNeedsHeader && (i < aszKeys.NumElements()); i++)
	{
		if (aszKeys.Get(i)->Equals(psMove->szKey.Text()) || aszKeys.Get(i)->StartsWith(szPrefix.Text()))
		{
			continue;
		}
		asLocations.Init();
		pcModel->GetSymbolLocations(aszKeys.GetText(i), &asLocations, &uiKind);
		for (j = 0; j < asLocations.NumElements(); j++)
		{
			if ((asLocations.Get(j)->uiRole != CPPIR_Reference) && (StringInsensitiveCompare(asLocations.Get(j)->szFileName.Text(), psMove->szHeader.Text()) == 0) &&
				!IsMoved(psMove, asLocations.Get(j)->szFileName.Text(), asLocations.Get(j)->iLine))
			{
				psMove->bNeedsHeader = true;
			}
		}
		KillIDELocations(&asLocations);
	}
	aszKeys.Kill();
	KillIDEFileRanges(&asRanges);
	szPrefix.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file of a stem and an extension in the directory of another file.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AppendNewPath(const char* szBeside, const char* szStem, const char* szExtension, CChars* pszDest)
{
	pszDest->AppendSubString(szBeside, 0, (size)(FindPathFileName(szBeside) - szBeside));
	pszDest->Append(szStem);
	pszDest->Append(szExtension);
}


//////////////////////////////////////////////////////////////////////////
//
// Why the class's files can't have a stem: it isn't a file's name, or a
// file they would be is there already.  False if they can.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::FindProblem(SIDEClassMove* psMove, const char* szStem, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szPath;
	size		i;
	bool		bProblem;

	bProblem = (szStem[0] == '\0');
	for (i = 0; szStem[i] != '\0'; i++)
	{
		bProblem = bProblem || !(IsAsciiNameCharacter(szStem[i]) || (szStem[i] == '-'));
	}
	if (bProblem)
	{
		pszDest->Set("the files' name is letters, digits, _ and -, without an extension");
		return true;
	}
	if (HasIDEUnsafeFileChar(psMove->szHeader.Text()) || HasIDEUnsafeFileChar(psMove->szSource.Text()))
	{
		//The new files go in the projects beside the class's, whose items can't be found.
		pszDest->Set(FindPathFileName(HasIDEUnsafeFileChar(psMove->szHeader.Text()) ? psMove->szHeader.Text() : psMove->szSource.Text()));
		pszDest->Append(": ")->Append(IDE_UNSAFE_FILE_NAME);
		return true;
	}
	szPath.Init();
	AppendNewPath(psMove->szHeader.Text(), szStem, ".h", &szPath);
	bProblem = cFileUtil.Exists(szPath.Text());
	if (!bProblem && !psMove->szSource.Empty())
	{
		szPath.Clear();
		AppendNewPath(psMove->szSource.Text(), szStem, ".cpp", &szPath);
		bProblem = cFileUtil.Exists(szPath.Text());
	}
	if (bProblem)
	{
		pszDest->Set(FindPathFileName(szPath.Text()));
		pszDest->Append(" is there already");
	}
	szPath.Kill();
	return bProblem;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a file's code starts: after the comments and blank lines it
// opens with (its licence).
//
//////////////////////////////////////////////////////////////////////////
size CIDEMoveClass::FindOpeningEnd(const char* szText)
{
	size		uiAt;
	size		i;
	const char*	szEnd;

	uiAt = 0;
	for (;;)
	{
		for (i = (uiAt == 0) ? SkipIDEByteOrderMark(szText) : uiAt; (szText[i] == ' ') || (szText[i] == '\t') || (szText[i] == '\r') || (szText[i] == '\n'); i++)
		{
		}
		if ((szText[i] == '/') && (szText[i + 1] == '/'))
		{
			uiAt = FindIDENextLine(szText, i);
		}
		else if ((szText[i] == '/') && (szText[i + 1] == '*'))
		{
			szEnd = strstr(&szText[i + 2], "*/");
			if (!szEnd)
			{
				return uiAt;
			}
			uiAt = FindIDENextLine(szText, (size)(szEnd - szText));
		}
		else
		{
			//The blank lines after the last comment are the code's.
			return uiAt;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What is written at a range of a file, as it goes to another: from the
// comment over it to the end of its last line (its ; too).
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AppendBlock(const char* szText, int32 iLine, int32 iColumn, int32 iEndLine, int32 iEndColumn, CChars* pszDest)
{
	size	uiStart;
	size	uiEnd;

	uiStart = FindSourceCommentStart(szText, FindIDETextOffset(szText, iLine, iColumn));
	uiEnd = FindIDENextLine(szText, FindIDETextOffset(szText, iEndLine, iEndColumn));
	pszDest->AppendSubString(szText, uiStart, uiEnd);
	if (!pszDest->EndsWith("\n"))
	{
		pszDest->Append('\n');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The text in szNamespace's blocks ("A::B": namespace A { namespace B {
// ... } }), as a new file has them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::WrapInNamespace(const char* szNamespace, CChars* pszBody)
{
	CChars	szWrapped;

	szWrapped.Init();
	mpcContent->GetMoveNamespace()->AppendBlockLines(szNamespace, 0, "\t", 0, true, &szWrapped);
	szWrapped.Append(*pszBody);
	mpcContent->GetMoveNamespace()->AppendBlockLines(szNamespace, 0, "\t", 0, false, &szWrapped);
	pszBody->Set(szWrapped);
	szWrapped.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a range of a file is in a namespace's block (not at the file's
// level, written with the namespace's name).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::IsInNamespaceBlock(SIDEFileRange* psRange)
{
	CIDERefactorUnit*	pcUnit;
	CCPPSyntax*			pcNode;

	pcUnit = mcUnits.Get(psRange->szFileName.Text());
	pcNode = pcUnit ? pcUnit->FindNodeAt(psRange->iLine, psRange->iColumn) : NULL;
	return pcNode && (pcUnit->FindAncestor(pcNode, CPPS_Namespace) != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// A file's #include lines, as it writes them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AppendIncludes(const char* szText, CChars* pszDest)
{
	size	uiLine;
	size	uiNext;
	size	uiName;
	size	uiNameEnd;
	size	uiAt;
	size	uiDirective;
	size	uiDirectiveName;
	size	uiAfter;
	int		iDepth;
	int		iGuard;
	bool	bCode;

	//Those the file always makes, before its code: not one in an #if (but its include guard's), nor one after the
	//code (a .inl at its end).
	iGuard = FindSourceIncludeGuard(szText, SkipSourceOpening(szText), NULL) ? 1 : 0;
	iDepth = 0;
	bCode = false;
	for (uiLine = 0; (szText[uiLine] != '\0') && !bCode; uiLine = uiNext)
	{
		uiNext = FindIDENextLine(szText, uiLine);
		uiAt = SkipSourceBlanks(szText, (uiLine == 0) ? SkipIDEByteOrderMark(szText) : uiLine);
		if (szText[uiAt] == '#')
		{
			//#if, #ifdef and #ifndef as whole words.
			uiDirective = FindSourceDirective(szText, uiAt, &uiDirectiveName, &uiAfter);
			if (((uiDirective == 2) && (strncmp(&szText[uiDirectiveName], "if", 2) == 0)) || ((uiDirective == 5) && (strncmp(&szText[uiDirectiveName], "ifdef", 5) == 0)) ||
				((uiDirective == 6) && (strncmp(&szText[uiDirectiveName], "ifndef", 6) == 0)))
			{
				iDepth++;
			}
			else if ((uiDirective == 5) && (strncmp(&szText[uiDirectiveName], "endif", 5) == 0))
			{
				iDepth--;
			}
		}
		else if ((szText[uiAt] != '\n') && (szText[uiAt] != '\r') && (szText[uiAt] != '\0') && (szText[uiAt] != '/'))
		{
			bCode = true;
		}
		if ((iDepth == iGuard) && FindIDEIncludeName(szText, uiLine, &uiName, &uiNameEnd))
		{
			pszDest->AppendSubString(szText, uiLine, uiNext);
			if (!pszDest->EndsWith("\n"))
			{
				pszDest->Append('\n');
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A new header's or source file's text from a Files template (C++ Header,
// C++ Source): szIncludes its #includes (each line ended) and szBody
// what goes in it, with the file's variables (SetIDETemplateFileVariables;
// szProjectOf is a file of the project it is added to).  False, with the
// template's error (GetFileTemplates()->GetError()), if it has one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::AppendNewFileText(const char* szTemplate, const char* szPath, const char* szProjectOf, const char* szClassName, const char* szIncludes, const char* szBody, CChars* pszDest)
{
	CTemplateValues	cValues;
	bool			bResult;

	cValues.Init();
	SetIDETemplateFileVariables(mpcContent, szPath, szProjectOf, szClassName, &cValues);
	cValues.Set("INCLUDES", szIncludes);
	cValues.Set("BODY", szBody);
	bResult = mpcContent->GetFileTemplates()->Apply(ITT_Files, szTemplate, &cValues, pszDest);
	cValues.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an #include's file name (at uiFile, of a path that starts at
// uiName) is szName, whatever its case; in <> only if the case is the
// same too: <limits.h> isn't a solution's Limits.h.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSameIncludeName(const char* szText, size uiName, size uiFile, const char* szName)
{
	if ((uiName > 0) && (szText[uiName - 1] == '<'))
	{
		return strncmp(szName, &szText[uiFile], strlen(szName)) == 0;
	}
	return MemICmp(szName, &szText[uiFile], strlen(szName)) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a file gets its #include of the new header (szNewName), and the
// line: after its #include of the file at szIncluded, written as that
// one is but for the name (true), or, if it has none of that, bare, after
// its last #include that isn't inside an #if or among code, or its
// guard's #define, or the comment it opens with (false).  The line is
// empty if the file #includes the new header already.  What only looks
// like an #include, in a string or a comment, isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::FindIncludePlace(const char* szFileName, const char* szText, const char* szIncluded, const char* szNewName, size* puiAt, CChars* pszLine)
{
	CArrayWorkspaceIncludes	asIncludes;
	SSourceIncludeGuard		sGuard;
	SWorkspaceInclude*		psInclude;
	const char*				szOldName;
	size					uiFile;
	size					uiLast;
	size					uiOpening;
	size					uiOldLength;
	size					i;
	bool					bFound;
	bool					bHas;

	szOldName = FindPathFileName(szIncluded);
	uiOldLength = strlen(szOldName);
	uiLast = MAX_SIZE;
	bFound = false;
	bHas = false;
	asIncludes.Init();
	mpcContent->GetCodeModel()->FindIncludesIn(szFileName, szText, &asIncludes);
	for (i = 0; (i < asIncludes.NumElements()) && !bHas; i++)
	{
		psInclude = asIncludes.Get(i);
		for (uiFile = psInclude->uiNameEnd; (uiFile > psInclude->uiNameStart) && (szText[uiFile - 1] != '/') && (szText[uiFile - 1] != '\\'); uiFile--)
		{
		}
		if (!psInclude->bConditional && (psInclude->uiNameEnd - uiFile == strlen(szNewName)) && IsSameIncludeName(szText, psInclude->uiNameStart, uiFile, szNewName))
		{
			bHas = true;
			*puiAt = psInclude->uiLineEnd;
			pszLine->Clear();
		}
		else if (!bFound && (uiOldLength > 0) && (psInclude->uiNameEnd - uiFile == uiOldLength) && IsSameIncludeName(szText, psInclude->uiNameStart, uiFile, szOldName))
		{
			bFound = true;
			*puiAt = psInclude->uiLineEnd;
			pszLine->Clear();
			pszLine->AppendSubString(szText, psInclude->uiLineStart, uiFile);
			pszLine->Append(szNewName);
			pszLine->AppendSubString(szText, psInclude->uiNameEnd, psInclude->uiLineEnd);
			if (!pszLine->EndsWith("\n"))
			{
				pszLine->Append('\n');
			}
		}
		if (!psInclude->bConditional && !psInclude->bText)
		{
			uiLast = psInclude->uiLineEnd;
		}
	}
	KillWorkspaceIncludes(&asIncludes);
	if (bHas || bFound)
	{
		return true;
	}

	pszLine->Set("#include \"");
	pszLine->Append(szNewName);
	pszLine->Append("\"\n");
	if (uiLast != MAX_SIZE)
	{
		*puiAt = uiLast;
		return false;
	}
	uiOpening = FindOpeningEnd(szText);
	*puiAt = FindSourceIncludeGuard(szText, uiOpening, &sGuard) ? sGuard.uiAfter : uiOpening;
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The #include line a file gets of szNewName, a header in the folder that
// szHeader is in: named as the file's project finds that one, or by its
// path from the file.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::MakeIncludeLine(const char* szFileName, const char* szHeader, const char* szNewName, CChars* pszLine)
{
	CChars	szName;
	CChars	szFolder;

	szName.Init();
	if (!mpcContent->GetCodeModel()->MakeIncludeName(szFileName, szHeader, &szName))
	{
		szFolder.Init(szFileName);
		szFolder.SetLength((FindPathFileName(szFileName) > szFileName) ? FindPathFileName(szFileName) - szFileName - 1 : 0);
		szName.Clear();
		MakeRelativePath(szFolder.Text(), szHeader, &szName);
		szName.Replace('\\', '/');
		szFolder.Kill();
	}
	szName.SetLength(FindPathFileName(szName.Text()) - szName.Text());
	pszLine->Set("#include \"");
	pszLine->Append(szName)->Append(szNewName)->Append("\"\n");
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A new file made, empty, and made an item of every project the file at
// szBeside is an item of, beside it, and a line of the CMakeLists.txt
// that list that one.  Its making is a step of the undo log, in the
// group of the edits that write it (BeginCreating): undo takes the file
// away again.  False if it can't be made.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::CreateFile(const char* szPath, const char* szBeside)
{
	CFileUtil			cFileUtil;
	CBuildWorkspace*	pcWorkspace;
	CVcxProject*		pcProject;
	size				i;

	if (cFileUtil.Exists(szPath) || !cFileUtil.Touch(szPath))
	{
		return false;
	}
	pcWorkspace = mpcContent->GetWorkspace();
	for (i = 0; i < pcWorkspace->NumProjects(); i++)
	{
		pcProject = pcWorkspace->GetSolutionProject(i)->GetProject();
		if (pcProject)
		{
			pcProject->AddItemBeside(szBeside, FindPathFileName(szPath));
		}
	}
	AddToListFiles(szBeside, FindPathFileName(szPath));
	mpcContent->GetEdit()->LogFileCreated((char*)szPath, (char*)szBeside);
	maszCreated.Add(szPath);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Files are about to be made and written (CreateFile, then the edits
// that fill them): all of it is one undo, from here to EndCreating,
// which is told whether they were written and saved, and then stages
// them where their directory is a git repository's (as Rename File
// stages its renames).
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::BeginCreating(void)
{
	maszCreated.ReInit();
	mpcContent->GetEdit()->BeginUndoGroup();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::EndCreating(bool bWritten)
{
	CGitRepository*	pcRepository;
	size			i;
	bool			bCreated;

	for (i = 0; bWritten && (i < maszCreated.NumElements()); i++)
	{
		pcRepository = mpcContent->GetGitStatus()->GetGit()->FindRepository(maszCreated.GetText(i));
		if (pcRepository)
		{
			pcRepository->Add(maszCreated.GetText(i));
		}
	}
	bCreated = maszCreated.NumElements() > 0;
	maszCreated.ReInit();
	mpcContent->GetEdit()->EndUndoGroup();
	if (!bWritten && bCreated)
	{
		//Not written: the files made are taken away again, out of the projects too, not left empty in them, and the
		//projects read again as they now are (before, the model kept the files made).
		mpcContent->GetEdit()->UndoLastLogGroup();
		mpcContent->GetCodeModel()->Reset();
		mpcContent->GetSolutions()->WorkspaceChanged(true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What BeginCreating began, ended: every path after BeginCreating ends
// here, once.  If bWrite, each new file (paszPaths) is given its text
// (paszTexts, in the same order) by an edit, so undo empties it, and if
// no file's edits overlap they are all made and every file saved.  Then
// EndCreating is told whether they were written, and when they were the
// code model and the projects are read again (EndCreating does that when
// they weren't).  False if not written; *pbOverlap (if given) says
// whether the edits overlapped.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::FinishCreating(CIDEFileEdits* pcEdits, CArrayChars* paszPaths, CArrayChars* paszTexts, bool bWrite, bool* pbOverlap)
{
	size	i;
	bool	bOverlap;
	bool	bResult;

	bResult = bWrite;
	for (i = 0; bResult && (i < paszPaths->NumElements()); i++)
	{
		bResult = (pcEdits->GetText(paszPaths->GetText(i)) != NULL);
		if (bResult)
		{
			pcEdits->GetEdits(paszPaths->GetText(i))->Insert(0, paszTexts->GetText(i));
		}
	}
	bOverlap = bResult && pcEdits->HasOverlap();
	bResult = bResult && !bOverlap;
	if (bResult)
	{
		pcEdits->Apply();
		mpcContent->GetDocuments()->SaveAllFiles();
	}
	EndCreating(bResult);
	if (bResult)
	{
		mpcContent->GetCodeModel()->Reset();
		mpcContent->GetSolutions()->WorkspaceChanged(true);
	}
	if (pbOverlap)
	{
		*pbOverlap = bOverlap;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A file a refactoring made taken away again, for the undo of its
// making: out of git's index if it was staged, off the disk, out of
// every project that has it and out of the CMakeLists.txt that list it.
// False if it couldn't be deleted, when nothing else changes.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::RemoveCreatedFile(const char* szPath)
{
	CFileUtil			cFileUtil;
	CGitRepository*		pcRepository;
	CBuildWorkspace*	pcWorkspace;
	CVcxProject*		pcProject;
	size				i;

	pcRepository = mpcContent->GetGitStatus()->GetGit()->FindRepository(szPath);
	if (pcRepository && pcRepository->IsTracked(szPath))
	{
		pcRepository->Unstage(szPath);
	}
	if (cFileUtil.Exists(szPath) && !cFileUtil.Delete(szPath))
	{
		return false;
	}
	pcWorkspace = mpcContent->GetWorkspace();
	for (i = 0; i < pcWorkspace->NumProjects(); i++)
	{
		pcProject = pcWorkspace->GetSolutionProject(i)->GetProject();
		if (pcProject)
		{
			pcProject->RemoveItem(szPath);
		}
	}
	AddToListFiles(szPath, NULL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A file that was taken away made again, for the redo of its making:
// with the text it had, in the projects and the CMakeLists.txt beside
// the file it was first made beside, and staged.  Nothing is logged.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::RecreateFile(const char* szPath, const char* szBeside, const char* szContent)
{
	CFileUtil			cFileUtil;
	CGitRepository*		pcRepository;
	CTextFile			cFile;
	bool				bWritten;

	if (cFileUtil.Exists(szPath))
	{
		return false;
	}
	cFile.Init();
	cFile.mcText.Append(szContent);
	bWritten = cFile.Write(szPath);
	cFile.Kill();
	if (!bWritten)
	{
		return false;
	}
	PlaceFile(szPath, szBeside);
	pcRepository = mpcContent->GetGitStatus()->GetGit()->FindRepository(szPath);
	if (pcRepository)
	{
		pcRepository->Add(szPath);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A file made in its project's place (New's: nothing beside it to copy):
// in pcProject, in szFilter, and in the CMakeLists.txt lines that name
// szListBeside (if it isn't empty), staged when EndCreating says.  What
// the undo log keeps for its redo is the place itself, "<project>\n
// <filter>\n<list beside>".  False if it is there already or can't be
// made or added.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::CreateNewFile(const char* szPath, CVcxProject* pcProject, const char* szFilter, const char* szListBeside)
{
	CFileUtil	cFileUtil;
	CChars		szPlace;

	if (!pcProject || cFileUtil.Exists(szPath) || !cFileUtil.Touch(szPath))
	{
		return false;
	}
	if (!pcProject->AddItem(szPath, szFilter))
	{
		cFileUtil.Delete(szPath);
		return false;
	}
	if (szListBeside && (szListBeside[0] != '\0'))
	{
		AddToListFiles(szListBeside, FindPathFileName(szPath));
	}
	szPlace.Init(pcProject->GetFileName());
	szPlace.Append('\n')->Append(szFilter ? szFilter : "")->Append('\n')->Append(szListBeside ? szListBeside : "");
	mpcContent->GetEdit()->LogFileCreated((char*)szPath, szPlace.Text());
	szPlace.Kill();
	maszCreated.Add(szPath);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A file made again put back where it was: beside the file it was made
// beside (szBeside, a path), in that one's projects and CMakeLists.txt;
// or, for one New made (szBeside "<project>\n<filter>\n<list beside>"),
// in that project and filter.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::PlaceFile(const char* szPath, const char* szBeside)
{
	CBuildWorkspace*	pcWorkspace;
	CVcxProject*		pcProject;
	CArrayChars			aszPlace;
	size				i;

	pcWorkspace = mpcContent->GetWorkspace();
	if (!strchr(szBeside, '\n'))
	{
		for (i = 0; i < pcWorkspace->NumProjects(); i++)
		{
			pcProject = pcWorkspace->GetSolutionProject(i)->GetProject();
			if (pcProject)
			{
				pcProject->AddItemBeside(szBeside, FindPathFileName(szPath));
			}
		}
		AddToListFiles(szBeside, FindPathFileName(szPath));
		return;
	}

	aszPlace.Init();
	aszPlace.Split(szBeside, '\n');
	for (i = 0; i < pcWorkspace->NumProjects(); i++)
	{
		pcProject = pcWorkspace->GetSolutionProject(i)->GetProject();
		if (pcProject && (aszPlace.NumElements() > 0) && (StringInsensitiveCompare(pcProject->GetFileName(), aszPlace.GetText(0)) == 0))
		{
			pcProject->AddItem(szPath, (aszPlace.NumElements() > 1) ? aszPlace.GetText(1) : NULL);
		}
	}
	if ((aszPlace.NumElements() > 2) && !aszPlace.Get(2)->Empty())
	{
		AddToListFiles(aszPlace.GetText(2), FindPathFileName(szPath));
	}
	aszPlace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szText from uiStart to uiEnd is only white space.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDEBlankRange(const char* szText, size uiStart, size uiEnd)
{
	size	i;

	for (i = uiStart; i < uiEnd; i++)
	{
		if (!strchr(" \t\r\n", szText[i]))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each CMakeLists.txt in a project's directory, or one or two above it,
// that has a line naming the file at szBeside gets that line again after
// it with szNewName in the name's place, or, on a line that names more
// than the file, the new name after it on the line.  With no szNewName
// the names of the file are taken out, a line of its own with them: what
// was added for it, taken away.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AddToListFiles(const char* szBeside, const char* szNewName)
{
	CBuildWorkspace*	pcWorkspace;
	CVcxProject*		pcProject;
	CFileUtil			cFileUtil;
	CArrayChars			aszLists;
	CTextFile			cFile;
	CChars				szDirectory;
	CChars				szList;
	CChars				szText;
	CChars				szLine;
	const char*			szOldName;
	const char*			szFound;
	size				uiOldLength;
	size				uiAt;
	size				uiLineStart;
	size				uiNext;
	size				uiTokenStart;
	size				uiTokenEnd;
	size				i;
	size				j;
	bool				bChanged;

	szOldName = FindPathFileName(szBeside);
	uiOldLength = strlen(szOldName);
	aszLists.Init();
	pcWorkspace = mpcContent->GetWorkspace();
	for (i = 0; i < pcWorkspace->NumProjects(); i++)
	{
		pcProject = pcWorkspace->GetSolutionProject(i)->GetProject();
		if (!pcProject)
		{
			continue;
		}
		szDirectory.Init(pcProject->GetDirectory());
		for (j = 0; j < 3; j++)
		{
			szList.Init(szDirectory);
			szList.Append(FILE_SEPARATOR);
			szList.Append("CMakeLists.txt");
			if (cFileUtil.Exists(szList.Text()))
			{
				aszLists.AddIfUnique(szList.Text());
			}
			szList.Kill();
			cFileUtil.RemoveLastFromPath(&szDirectory);
		}
		szDirectory.Kill();
	}

	for (i = 0; i < aszLists.NumElements(); i++)
	{
		cFile.Init();
		if (!cFile.Read(aszLists.GetText(i)))
		{
			cFile.Kill();
			continue;
		}
		szText.Init();
		szText.AppendSubString(cFile.Text(), (size)cFile.Length());
		cFile.Kill();
		bChanged = false;
		uiAt = 0;
		for (;;)
		{
			szFound = strstr(&szText.Text()[uiAt], szOldName);
			if (!szFound)
			{
				break;
			}
			uiAt = (size)(szFound - szText.Text());
			if (((uiAt > 0) && IsAsciiNameCharacter(szText.Text()[uiAt - 1])) || IsAsciiNameCharacter(szText.Text()[uiAt + uiOldLength]))
			{
				uiAt += uiOldLength;
				continue;
			}
			uiLineStart = FindSourceLineStart(szText.Text(), uiAt);
			uiNext = FindIDENextLine(szText.Text(), uiAt);

			//The name as the list writes it (with its folder, in its quotes), and whether the line has anything else: a
			//line like add_executable(App Main.cpp Drum.cpp) is given the new file, or loses it, on itself (before,
			//the line was copied whole, a second add_executable, and taken out whole).
			for (uiTokenStart = uiAt; (uiTokenStart > uiLineStart) && !strchr(" \t()", szText.Text()[uiTokenStart - 1]); uiTokenStart--)
			{
			}
			for (uiTokenEnd = uiAt + uiOldLength; (szText.Text()[uiTokenEnd] != '\0') && !strchr(" \t()\r\n", szText.Text()[uiTokenEnd]); uiTokenEnd++)
			{
			}
			if (!IsIDEBlankRange(szText.Text(), uiLineStart, uiTokenStart) || !IsIDEBlankRange(szText.Text(), uiTokenEnd, uiNext))
			{
				if (!szNewName)
				{
					while ((uiTokenStart > uiLineStart) && ((szText.Text()[uiTokenStart - 1] == ' ') || (szText.Text()[uiTokenStart - 1] == '\t')))
					{
						uiTokenStart--;
					}
					szText.Remove(uiTokenStart, uiTokenEnd);
					uiAt = uiTokenStart;
				}
				else
				{
					szLine.Init(" ");
					szLine.AppendSubString(szText.Text(), uiTokenStart, uiAt);
					szLine.Append(szNewName);
					szLine.AppendSubString(szText.Text(), uiAt + uiOldLength, uiTokenEnd);
					szText.Insert(uiTokenEnd, szLine.Text());
					uiAt = uiTokenEnd + szLine.Length();
					szLine.Kill();
				}
				bChanged = true;
				continue;
			}
			if (!szNewName)
			{
				szText.Remove(uiLineStart, uiNext);
				uiAt = uiLineStart;
				bChanged = true;
				continue;
			}
			szLine.Init();
			szLine.AppendSubString(szText.Text(), uiLineStart, uiAt);
			szLine.Append(szNewName);
			szLine.AppendSubString(szText.Text(), uiAt + uiOldLength, uiNext);
			if (!szLine.EndsWith("\n"))
			{
				szLine.Append('\n');
			}
			szText.Insert(uiNext, szLine.Text());
			uiAt = uiNext + szLine.Length();
			szLine.Kill();
			bChanged = true;
		}
		if (bChanged)
		{
			cFile.Init();
			cFile.mcText.AppendSubString(szText.Text(), (lsize)szText.Length());
			cFile.Write(aszLists.GetText(i));
			cFile.Kill();
		}
		szText.Kill();
	}
	aszLists.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Ranges of the same file that touch or overlap made one: the first of
// them takes the others' ends, and they are left empty (Move and
// MoveFunction each had this before).
//
//////////////////////////////////////////////////////////////////////////
static void MergeIDEFileRanges(CArrayIDEFileRanges* pasRanges)
{
	SIDEFileRange*	psRange;
	SIDEFileRange*	psOther;
	size			i;
	size			j;
	bool			bMerged;

	bMerged = true;
	while (bMerged)
	{
		bMerged = false;
		for (i = 0; i < pasRanges->NumElements(); i++)
		{
			psRange = pasRanges->Get(i);
			for (j = 0; (j < pasRanges->NumElements()) && (psRange->uiEnd > psRange->uiStart); j++)
			{
				psOther = pasRanges->Get(j);
				if ((j != i) && (psOther->uiEnd > psOther->uiStart) && (psOther->uiStart >= psRange->uiStart) && (psOther->uiStart <= psRange->uiEnd) &&
					(StringInsensitiveCompare(psOther->szFileName.Text(), psRange->szFileName.Text()) == 0))
				{
					psRange->uiEnd = (psOther->uiEnd > psRange->uiEnd) ? psOther->uiEnd : psRange->uiEnd;
					psOther->uiEnd = psOther->uiStart;
					bMerged = true;
				}
			}
		}
	}
}


//A Move Class or Copy Class as it is made: the new files, their texts, and what is taken out of the old ones.
struct SIDEClassMoving
{
	SIDEClassMove*		psMove;
	const char*			szCopyName;			//The copy's name; NULL for a move.
	CIDEFileEdits		cEdits;
	const char*			szText;				//The old header's text,
	const char*			szOldSource;		//and the old source file's (NULL for none).
	CChars				szNewHeader;		//The new files,
	CChars				szNewSource;		//(none if the class has no source file)
	CChars				szNewName;			//and the new header's name, as it is #included.
	CChars				szOldName;			//The class's name.
	SIDERenameTarget	sTarget;			//A copy's: every place the class's name is written, as Rename finds them.
	SIDERenameTarget*	psTarget;			//&sTarget for a copy, else NULL.
	CArrayIDEFileRanges	asTaken;			//What is taken out of the old files.
	CArrayChars			aszNewFiles;		//The new files with their texts, for FinishCreating.
	CArrayChars			aszNewTexts;
	size				uiIncludes;			//The #includes of the new header added,
	size				uiOutside;			//and the definitions outside the class moved with it.
	bool				bTemplates;			//The C++ Header and C++ Source templates could be applied.

	void	Init(CIDEContent* pcContent, SIDEClassMove* psMove, const char* szCopyName);
	void	Kill(void);
	void	AddTaken(const char* szFileName, size uiStart, size uiEnd);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEClassMoving::Init(CIDEContent* pcContent, SIDEClassMove* psMove, const char* szCopyName)
{
	this->psMove = psMove;
	this->szCopyName = szCopyName;
	cEdits.Init(pcContent);
	szText = cEdits.GetText(psMove->szHeader.Text());
	szOldSource = psMove->szSource.Empty() ? NULL : cEdits.GetText(psMove->szSource.Text());
	szNewHeader.Init();
	szNewSource.Init();
	szNewName.Init();
	szOldName.Init();
	GetIDESymbolName(psMove->szKey.Text(), &szOldName);
	sTarget.Init();
	psTarget = NULL;
	asTaken.Init();
	aszNewFiles.Init();
	aszNewTexts.Init();
	uiIncludes = 0;
	uiOutside = 0;
	bTemplates = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEClassMoving::Kill(void)
{
	aszNewTexts.Kill();
	aszNewFiles.Kill();
	KillIDEFileRanges(&asTaken);
	sTarget.Kill();
	szOldName.Kill();
	szNewName.Kill();
	szNewSource.Kill();
	szNewHeader.Kill();
	cEdits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A piece of an old file to take out, from uiStart to uiEnd.
//
//////////////////////////////////////////////////////////////////////////
void SIDEClassMoving::AddTaken(const char* szFileName, size uiStart, size uiEnd)
{
	asTaken.Add()->Init(szFileName, 0, 0, 0, 0);
	asTaken.Get(asTaken.NumElements() - 1)->uiStart = uiStart;
	asTaken.Get(asTaken.NumElements() - 1)->uiEnd = uiEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// The class moved to files of a stem: see the class's comment.  False if
// the files can't be made.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::Move(SIDEClassMove* psMove, const char* szStem, CChars* pszStatus, const char* szCopyName)
{
	SIDEClassMoving	sMoving;
	bool			bOverlap;
	bool			bResult;

	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	sMoving.Init(mpcContent, psMove, szCopyName);
	AppendNewPath(psMove->szHeader.Text(), szStem, ".h", &sMoving.szNewHeader);
	if (!psMove->szSource.Empty())
	{
		AppendNewPath(psMove->szSource.Text(), szStem, ".cpp", &sMoving.szNewSource);
	}
	sMoving.szNewName.Append(FindPathFileName(sMoving.szNewHeader.Text()));
	bResult = sMoving.szText && (psMove->szSource.Empty() || sMoving.szOldSource);
	bResult = bResult && (!szCopyName || FindCopyTarget(&sMoving));

	//The new files, empty, in the projects: one undo with the edits that write them.
	BeginCreating();
	bResult = bResult && CreateFile(sMoving.szNewHeader.Text(), psMove->szHeader.Text());
	bResult = bResult && (sMoving.szNewSource.Empty() || CreateFile(sMoving.szNewSource.Text(), psMove->szSource.Text()));
	if (bResult)
	{
		MakeNewFileTexts(&sMoving);
		TakeOutOfOldFiles(&sMoving);
		IncludeNewHeader(&sMoving);
	}

	//The parsed files are forgotten first: their translation units are the code model's projects', which FinishCreating
	//frees when it reads the projects again (CWorkspaceIndex::Reset).
	mcUnits.Clear();

	//The new files filled and everything written, or what was begun taken away again.
	bResult = FinishCreating(&sMoving.cEdits, &sMoving.aszNewFiles, &sMoving.aszNewTexts, bResult && sMoving.bTemplates, &bOverlap);
	ShowClassMovedStatus(&sMoving, bResult, bOverlap, pszStatus);
	sMoving.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A copy: every place the class's name is written, as Rename finds them,
// from its definition.  False if they can't be found.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::FindCopyTarget(SIDEClassMoving* psMoving)
{
	CIDECodeModel*		pcModel;
	CArrayIDELocations	asLocations;
	SIDEClassMove*		psMove;
	size				i;
	uint8				uiKind;

	pcModel = mpcContent->GetCodeModel();
	psMove = psMoving->psMove;
	asLocations.Init();
	pcModel->GetSymbolLocations(psMove->szKey.Text(), &asLocations, &uiKind);
	for (i = 0; !psMoving->psTarget && (i < asLocations.NumElements()); i++)
	{
		if ((asLocations.Get(i)->uiRole == CPPIR_Definition) && IsMoved(psMove, asLocations.Get(i)->szFileName.Text(), asLocations.Get(i)->iLine) &&
			pcModel->FindRenameTarget(asLocations.Get(i)->szFileName.Text(), asLocations.Get(i)->iLine, asLocations.Get(i)->iColumn, &psMoving->sTarget))
		{
			psMoving->psTarget = &psMoving->sTarget;
		}
	}
	KillIDELocations(&asLocations);
	return (psMoving->psTarget != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The new header's #includes (the old one's) and what goes in it: the
// class, and what it defines of the class's outside it; the new source
// file's the same.  The C++ Header and C++ Source templates lay them
// out, into the new files' texts.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::MakeNewFileTexts(SIDEClassMoving* psMoving)
{
	SIDEClassMove*	psMove;
	CChars			szHeaderIncludes;
	CChars			szHeaderBody;
	CChars			szSourceIncludes;
	CChars			szSourceBody;
	CChars*			pszNewText;
	const char*		szClassName;

	psMove = psMoving->psMove;
	szHeaderIncludes.Init();
	AppendIncludes(psMoving->szText, &szHeaderIncludes);
	if (psMove->bNeedsHeader)
	{
		szHeaderIncludes.Append("#include \"")->Append(FindPathFileName(psMove->szHeader.Text()))->Append("\"\n");
	}
	szSourceIncludes.Init();
	if (psMoving->szOldSource)
	{
		AppendIncludes(psMoving->szOldSource, &szSourceIncludes);
	}
	szHeaderBody.Init();
	szSourceBody.Init();
	MakeNewBodies(psMoving, &szHeaderBody, &szSourceBody);

	szClassName = psMoving->szCopyName ? psMoving->szCopyName : psMoving->szOldName.Text();
	psMoving->aszNewFiles.Add(psMoving->szNewHeader.Text());
	psMoving->bTemplates = AppendNewFileText(IDE_TEMPLATE_CPP_HEADER, psMoving->szNewHeader.Text(), psMove->szHeader.Text(), szClassName, szHeaderIncludes.Text(), szHeaderBody.Text(), psMoving->aszNewTexts.Add());
	if (!psMoving->szNewSource.Empty())
	{
		psMoving->aszNewFiles.Add(psMoving->szNewSource.Text());
		pszNewText = psMoving->aszNewTexts.Add();
		psMoving->bTemplates = psMoving->bTemplates && AppendNewFileText(IDE_TEMPLATE_CPP_SOURCE, psMoving->szNewSource.Text(), psMove->szSource.Text(), szClassName, szSourceIncludes.Text(), szSourceBody.Text(), pszNewText);
	}
	szSourceBody.Kill();
	szSourceIncludes.Kill();
	szHeaderBody.Kill();
	szHeaderIncludes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What goes in the new files: the class, and the definitions outside it,
// each into the new file beside the old one it is in; in the class's
// namespace's blocks, as in the old files.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::MakeNewBodies(SIDEClassMoving* psMoving, CChars* pszHeaderBody, CChars* pszSourceBody)
{
	SIDEClassMove*	psMove;
	SIDEFileRange*	psRange;
	CChars			szNamespace;
	size			i;
	bool			bSourceInNamespace;

	psMove = psMoving->psMove;
	AppendMovedBlock(psMoving->szText, psMove->szHeader.Text(), &psMove->sClass, psMoving->psTarget, psMoving->szOldName.Text(), psMoving->szCopyName, pszHeaderBody);
	bSourceInNamespace = false;
	for (i = 0; i < psMove->asOutside.NumElements(); i++)
	{
		psRange = psMove->asOutside.Get(i);
		if (StringInsensitiveCompare(psRange->szFileName.Text(), psMove->szHeader.Text()) == 0)
		{
			MoveOutsideBlock(psMoving, psRange, psMoving->szText, psMove->szHeader.Text(), pszHeaderBody);
		}
		else
		{
			MoveOutsideBlock(psMoving, psRange, psMoving->szOldSource, psMove->szSource.Text(), pszSourceBody);
			bSourceInNamespace |= IsInNamespaceBlock(psRange);
		}
	}

	//In the class's namespace's blocks, as in the old files: the class, and the definitions that were in a block
	//(not those written with the namespace's name).
	szNamespace.Init();
	GetIDESymbolScope(psMove->szKey.Text(), &szNamespace);
	if (!szNamespace.Empty())
	{
		WrapInNamespace(szNamespace.Text(), pszHeaderBody);
		if (bSourceInNamespace)
		{
			WrapInNamespace(szNamespace.Text(), pszSourceBody);
		}
	}
	szNamespace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A definition of the class's outside it, in an old file (szFileName,
// whose text is szText): onto the body of the new file beside it, and
// to be taken out of the old one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::MoveOutsideBlock(SIDEClassMoving* psMoving, SIDEFileRange* psRange, const char* szText, const char* szFileName, CChars* pszBody)
{
	SCPPSyntaxRange	sRange;
	size			uiStart;
	size			uiEnd;

	pszBody->Append("\n\n");
	sRange.iLine = psRange->iLine;
	sRange.iColumn = psRange->iColumn;
	sRange.iEndLine = psRange->iEndLine;
	sRange.iEndColumn = psRange->iEndColumn;
	AppendMovedBlock(szText, psRange->szFileName.Text(), &sRange, psMoving->psTarget, psMoving->szOldName.Text(), psMoving->szCopyName, pszBody);
	uiStart = FindIDETextOffset(szText, psRange->iLine, psRange->iColumn);
	uiEnd = FindIDETextOffset(szText, psRange->iEndLine, psRange->iEndColumn);
	ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);
	psMoving->AddTaken(szFileName, uiStart, uiEnd);
	psMoving->uiOutside++;
}


//////////////////////////////////////////////////////////////////////////
//
// The class out of the old header, and what is taken out (nothing, for
// a copy): pieces that touch or overlap (each takes the blank lines
// around it) are one piece, and one a file ends with takes the blank
// lines before it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::TakeOutOfOldFiles(SIDEClassMoving* psMoving)
{
	SIDEClassMove*	psMove;
	SIDEFileRange*	psRange;
	const char*		szText;
	const char*		szUser;
	size			uiStart;
	size			uiEnd;
	size			i;

	psMove = psMoving->psMove;
	szText = psMoving->szText;
	FindIDERangeOffsets(szText, &psMove->sClass, &uiStart, &uiEnd);
	ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);
	psMoving->AddTaken(psMove->szHeader.Text(), uiStart, uiEnd);

	if (psMoving->szCopyName)
	{
		KillIDEFileRanges(&psMoving->asTaken);
		psMoving->asTaken.Init();
	}
	MergeIDEFileRanges(&psMoving->asTaken);
	for (i = 0; i < psMoving->asTaken.NumElements(); i++)
	{
		psRange = psMoving->asTaken.Get(i);
		if (psRange->uiEnd > psRange->uiStart)
		{
			szUser = psMoving->cEdits.GetText(psRange->szFileName.Text());
			ExtendIDEDeletionAtEnd(szUser, &psRange->uiStart, psRange->uiEnd);
			psMoving->cEdits.GetEdits(psRange->szFileName.Text())->Replace(psRange->uiStart, psRange->uiEnd, "");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The new header #included where the class is needed: by the old header
// if what stays in it names the class, else by each file that does
// (nowhere yet, for a copy).
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::IncludeNewHeader(SIDEClassMoving* psMoving)
{
	SIDEClassMove*	psMove;
	CChars			szLine;
	const char*		szUser;
	size			uiAt;
	size			i;
	bool			bBeside;

	psMove = psMoving->psMove;
	szLine.Init();
	if (psMoving->szCopyName)
	{
	}
	else if (psMove->bHeaderUses)
	{
		FindIncludePlace(psMove->szHeader.Text(), psMoving->szText, "", psMoving->szNewName.Text(), &uiAt, &szLine);
		if (!szLine.Empty())
		{
			psMoving->cEdits.GetEdits(psMove->szHeader.Text())->Insert(uiAt, szLine.Text());
			psMoving->uiIncludes++;
		}
	}
	else
	{
		for (i = 0; i < psMove->aszUsers.NumElements(); i++)
		{
			szUser = psMoving->cEdits.GetText(psMove->aszUsers.GetText(i));
			if (!szUser)
			{
				continue;
			}
			bBeside = FindIncludePlace(psMove->aszUsers.GetText(i), szUser, psMove->szHeader.Text(), psMoving->szNewName.Text(), &uiAt, &szLine);
			if (!szLine.Empty())
			{
				if (!bBeside)
				{
					MakeIncludeLine(psMove->aszUsers.GetText(i), psMove->szHeader.Text(), psMoving->szNewName.Text(), &szLine);
				}
				psMoving->cEdits.GetEdits(psMove->aszUsers.GetText(i))->Insert(uiAt, szLine.Text());
				psMoving->uiIncludes++;
			}
		}
	}
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What was done said: the class, its new files, and the definitions and
// #includes; or why it wasn't, if the edits overlap, a template can't be
// applied or the new files couldn't be made or opened.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::ShowClassMovedStatus(SIDEClassMoving* psMoving, bool bResult, bool bOverlap, CChars* pszStatus)
{
	SIDEClassMove*	psMove;
	CChars			szMessage;
	const char*		szCopyName;

	psMove = psMoving->psMove;
	szCopyName = psMoving->szCopyName;
	if (bResult)
	{
		szMessage.Init(szCopyName ? "Copied " : "Moved ");
		szMessage.Append(psMove->szName);
		if (szCopyName)
		{
			szMessage.Append(" as ");
			szMessage.Append(szCopyName);
		}
		szMessage.Append(" to ");
		szMessage.Append(psMoving->szNewName);
		if (!psMoving->szNewSource.Empty())
		{
			szMessage.Append(" and ");
			szMessage.Append(FindPathFileName(psMoving->szNewSource.Text()));
		}
		szMessage.Append(": ");
		AppendIDECount(&szMessage, psMoving->uiOutside, " definition outside it", " definitions outside it");
		if (!szCopyName)
		{
			szMessage.Append(", ");
			AppendIDECount(&szMessage, psMoving->uiIncludes, " #include added", " #includes added");
		}
		szMessage.Append(".");
		mpcContent->ShowStatus(szMessage.Text(), pszStatus);
		szMessage.Kill();
	}
	else if (bOverlap)
	{
		szMessage.Init(szCopyName ? "Can't copy " : "Can't move ");
		szMessage.Append(psMove->szName)->Append(": ")->Append(IDE_EDITS_OVERLAP)->Append('.');
		mpcContent->ShowStatus(szMessage.Text(), pszStatus);
		szMessage.Kill();
	}
	else if (!psMoving->bTemplates)
	{
		szMessage.Init(szCopyName ? "Copy Class: " : "Move Class: ");
		szMessage.Append(mpcContent->GetFileTemplates()->GetError())->Append('.');
		mpcContent->ShowStatus(szMessage.Text(), pszStatus);
		szMessage.Kill();
	}
	else
	{
		//The new files couldn't be made (one of their names is a file already) or opened: said, not silent.
		szMessage.Init(szCopyName ? "Can't copy " : "Can't move ");
		szMessage.Append(psMove->szName)->Append(": its new files couldn't be made or opened.");
		mpcContent->ShowStatus(szMessage.Text(), pszStatus);
		szMessage.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was found, for the checks.
//
//////////////////////////////////////////////////////////////////////////
char* CIDEMoveClass::PrintMove(SIDEClassMove* psMove, CChars* pszDest)
{
	pszDest->Append("Move Class: ")->Append(psMove->szKey);
	if (!psMove->bMovable)
	{
		pszDest->Append(" can't be moved: ")->Append(psMove->szWhyNot)->Append('\n');
		return pszDest->Text();
	}
	pszDest->Append(" from ")->Append(FindPathFileName(psMove->szHeader.Text()));
	pszDest->Append(", ");
	pszDest->Append((uint32)psMove->asOutside.NumElements());
	pszDest->Append(" outside");
	if (!psMove->szSource.Empty())
	{
		pszDest->Append(" (")->Append(FindPathFileName(psMove->szSource.Text()))->Append(")");
	}
	pszDest->Append(", to ")->Append(psMove->szStem)->Append('\n');
	return pszDest->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog says why the name written can't be the files' (FindProblem).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::ApproveMove(void)
{
	CChars	szProblem;
	bool	bProblem;

	szProblem.Init();
	bProblem = FindProblem(mpsMove, mpNameField->GetText(), &szProblem);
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
//
//////////////////////////////////////////////////////////////////////////
void SIDEFunctionMove::Init(void)
{
	szKey.Init();
	szName.Init();
	bMovable = false;
	szWhyNot.Init();
	bFunction = true;
	asDeclarations.Init();
	sDefinition.Init("", 0, 0, 0, 0);
	bDefinition = false;
	aszUsers.Init();
	szNamespace.Init();
	asSpecialisations.Init();
	bStatic = false;
	szPrototype.Init();
	sSignature.Init("", 0, 0, 0, 0);
	szNewHeader.Init();
	szNewSource.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// What moves: its declarations, its definition, then its explicit
// specialisations (each after what it specialises).
//
//////////////////////////////////////////////////////////////////////////
size SIDEFunctionMove::NumPieces(void) const
{
	return asDeclarations.NumElements() + (bDefinition ? 1 : 0) + asSpecialisations.NumElements();
}


SIDEFileRange* SIDEFunctionMove::GetPiece(size uiPiece)
{
	if (uiPiece < asDeclarations.NumElements())
	{
		return asDeclarations.Get(uiPiece);
	}
	uiPiece -= asDeclarations.NumElements();
	if (bDefinition)
	{
		if (uiPiece == 0)
		{
			return &sDefinition;
		}
		uiPiece--;
	}
	return asSpecialisations.Get(uiPiece);
}


bool SIDEFunctionMove::IsDeclarationPiece(size uiPiece)
{
	return uiPiece < asDeclarations.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the header is to be given a declaration that isn't written yet:
// a source file's own function with only its definition.
//
//////////////////////////////////////////////////////////////////////////
bool SIDEFunctionMove::IsPrototypeMade(void) const
{
	return bStatic && (asDeclarations.NumElements() == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEFunctionMove::Kill(void)
{
	szNewSource.Kill();
	szNewHeader.Kill();
	sSignature.Kill();
	szPrototype.Kill();
	KillIDEFileRanges(&asSpecialisations);
	szNamespace.Kill();
	aszUsers.Kill();
	sDefinition.Kill();
	KillIDEFileRanges(&asDeclarations);
	szWhyNot.Kill();
	szName.Kill();
	szKey.Kill();
}


#define IDE_MOVE_COMPLETIONS			12


//////////////////////////////////////////////////////////////////////////
//
// Whether a line of a file is in what moves with a function: one of its
// declarations, its definition, or a specialisation of it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::IsFunctionMoved(SIDEFunctionMove* psMove, const char* szFileName, int32 iLine)
{
	SIDEFileRange*	psRange;
	size			i;

	for (i = 0; i < psMove->NumPieces(); i++)
	{
		psRange = psMove->GetPiece(i);
		if ((StringInsensitiveCompare(szFileName, psRange->szFileName.Text()) == 0) && (iLine >= psRange->iLine) && (iLine <= psRange->iEndLine))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Past the static and inline a declaration starts with, at uiAt.
//
//////////////////////////////////////////////////////////////////////////
static size SkipIDEStatic(const char* szText, size uiAt)
{
	while (((strncmp(&szText[uiAt], "static", 6) == 0) || (strncmp(&szText[uiAt], "inline", 6) == 0)) && !IsAsciiNameCharacter(szText[uiAt + 6]))
	{
		uiAt = SkipIDEWhiteSpace(szText, uiAt + 6);
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function's tokens start as a template's, or say constexpr
// before its parameters: its definition has to be where it is used.
//
//////////////////////////////////////////////////////////////////////////
static bool IsConstantOrTemplate(CIDERefactorUnit* pcUnit, int32 iFirst, int32 iLast)
{
	int32	i;

	for (i = iFirst; (i <= iLast) && !pcUnit->IsToken(i, "("); i++)
	{
		if (pcUnit->IsToken(i, "constexpr") || pcUnit->IsToken(i, "template"))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What Move to File has to work with, for the function or variable at
// the caret that is in no class.  False if there is none there;
// psDest->bMovable says whether it can be moved, szWhyNot why not.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::FindFunctionMove(SIDEFunctionMove* psDest)
{
	CIDECodeModel*			pcModel;
	CArrayIDELocations		asLocations;
	SIDELocation*			psLocation;
	CIDERefactorUnit*		pcUnit;
	CCPPSyntaxDeclarator*	pcDeclarator;
	CCPPSyntax*				pcOuter;
	SIDESignatureSite		sSite;
	SIDENamespaceSite		sNamespaceSite;
	CIDEFileEdits			cFiles;
	CCPPSyntax*				pcSpecialisation;
	SCPPSyntaxRange			sRange;
	CChars					szScope;
	CChars					szCaretFile;
	bool					bStatic;
	const char*				szWhyNot;
	int32					iFirst;
	int32					iLast;
	size					i;
	uint8					uiKind;
	bool					bRead;
	bool					bBody;

	pcModel = mpcContent->GetCodeModel();
	if (!FindCaretSymbol(&psDest->szKey, &uiKind) ||
		(!IsCPPFunctionKind(uiKind) && (uiKind != CPPSK_Variable) && (uiKind != CPPSK_VariableTemplate)))
	{
		return false;
	}
	psDest->bFunction = (uiKind != CPPSK_Variable) && (uiKind != CPPSK_VariableTemplate);
	GetIDEScopedName(psDest->szKey.Text(), &psDest->szName);
	szScope.Init();
	GetIDESymbolScope(psDest->szKey.Text(), &szScope);
	if (szScope.Contains("(") || (psDest->szKey.Text()[0] == '@'))
	{
		//A function's own variable.
		szScope.Kill();
		return false;
	}
	psDest->bMovable = true;
	if (!szScope.Empty() && mpcContent->GetMoveNamespace()->IsNamespace(szScope.Text()))
	{
		//In a namespace: it goes into a block of it.
		psDest->szNamespace.Set(szScope);
	}
	else if (!szScope.Empty())
	{
		psDest->bMovable = false;
		psDest->szWhyNot.Set("it is in ");
		psDest->szWhyNot.Append(szScope);
	}
	szScope.Kill();

	szCaretFile.Init(mpcContent->GetDocuments()->GetActiveTab()->GetFileName());
	asLocations.Init();
	pcModel->GetSymbolLocations(psDest->szKey.Text(), &asLocations, &uiKind);
	for (i = 0; psDest->bMovable && (i < asLocations.NumElements()); i++)
	{
		psLocation = asLocations.Get(i);
		if ((psLocation->uiRole == CPPIR_Reference) || IsAnotherFilesOwn(szCaretFile.Text(), &asLocations, psLocation))
		{
			continue;
		}
		pcUnit = (pcModel->FindProjectOfFile(psLocation->szFileName.Text()) != WORKSPACE_NO_PROJECT) ? mcUnits.Get(psLocation->szFileName.Text()) : NULL;
		pcSpecialisation = ((uiKind == CPPSK_VariableTemplate) && pcUnit) ? FindExplicitSpecialisation(pcUnit, psLocation) : NULL;
		if (pcSpecialisation)
		{
			//An explicit specialisation's name ("template<> int gmPi<int> = 3;", a declaration of it to the index): it
			//goes after the template, whole.
			if (pcUnit->GetRange(pcSpecialisation, &sRange))
			{
				psDest->asSpecialisations.Add()->Init(psLocation->szFileName.Text(), sRange.iLine, sRange.iColumn, sRange.iEndLine, sRange.iEndColumn);
			}
			continue;
		}
		bRead = false;
		bBody = (psLocation->uiRole == CPPIR_Definition);
		if (pcUnit && psDest->bFunction)
		{
			sSite.Init();
			bRead = mpcContent->GetSignatures()->ReadSite(pcUnit, psLocation, "", &sSite, &szWhyNot);
			sRange = sSite.sAll;
			bBody = sSite.bBody;
			if (bRead && bBody && psDest->szPrototype.Empty())
			{
				FindPrototype(psLocation->szFileName.Text(), &sSite, psDest);
			}
			sSite.Kill();
		}
		else if (pcUnit)
		{
			pcDeclarator = pcUnit->FindOutermostDeclarator(pcUnit->FindNodeAt(psLocation->iLine, psLocation->iColumn));
			pcOuter = pcUnit->FindDeclarationOf(pcDeclarator);
			while (pcOuter && pcOuter->mpcParent && (pcOuter->mpcParent->GetKind() == CPPS_TemplateDeclaration))
			{
				//A variable template's: with its template<...> (and an explicit specialisation's template<>).
				pcOuter = pcOuter->mpcParent;
			}
			bRead = pcOuter && pcUnit->GetRange(pcOuter, &sRange);
			if (bRead && pcUnit->FindTokensIn(sRange.iLine, sRange.iColumn, sRange.iEndLine, sRange.iEndColumn, &iFirst, &iLast))
			{
				//A variable is defined where it is declared without extern.
				bBody = !pcUnit->IsToken(iFirst, "extern");
			}
		}
		if (!bRead)
		{
			psDest->bMovable = false;
			psDest->szWhyNot.Set("a declaration of it can't be read (it isn't in the solution, or a macro makes it)");
			break;
		}
		if (!psDest->szNamespace.Empty())
		{
			//Its namespace's blocks have to be read too, and none of them unnamed or inline.
			sNamespaceSite.Init();
			cFiles.Init(mpcContent);
			if (!mpcContent->GetMoveNamespace()->FindSite(psLocation->szFileName.Text(), psLocation->iLine, psLocation->iColumn, false, &cFiles, &sNamespaceSite, &psDest->szWhyNot))
			{
				psDest->bMovable = false;
			}
			cFiles.Kill();
			sNamespaceSite.Kill();
			if (!psDest->bMovable)
			{
				break;
			}
		}
		bStatic = pcUnit->FindTokensIn(sRange.iLine, sRange.iColumn, sRange.iEndLine, sRange.iEndColumn, &iFirst, &iLast) && pcUnit->IsToken(iFirst, "static");
		if (psDest->bFunction && (psLocation->uiFlags & CPPIF_INTERNAL) && !IsSourceHeaderFile(psLocation->szFileName.Text()) && !IsConstantOrTemplate(pcUnit, iFirst, iLast))
		{
			//Its file's own, by a static here or on another declaration of it, which goes.
			psDest->bStatic = true;
		}
		else if (bStatic || (psDest->bFunction && (psLocation->uiFlags & CPPIF_INTERNAL)))
		{
			psDest->bMovable = false;
			psDest->szWhyNot.Set("it is static: only ");
			psDest->szWhyNot.Append(FindPathFileName(psLocation->szFileName.Text()));
			psDest->szWhyNot.Append(" can use it");
			break;
		}
		if (bBody && !psDest->bDefinition)
		{
			psDest->sDefinition.Kill();
			psDest->sDefinition.Init(psLocation->szFileName.Text(), sRange.iLine, sRange.iColumn, sRange.iEndLine, sRange.iEndColumn);
			psDest->bDefinition = true;
		}
		else if (!bBody)
		{
			psDest->asDeclarations.Add()->Init(psLocation->szFileName.Text(), sRange.iLine, sRange.iColumn, sRange.iEndLine, sRange.iEndColumn);
		}
	}
	for (i = 0; psDest->bMovable && (i < asLocations.NumElements()); i++)
	{
		psLocation = asLocations.Get(i);
		if ((psLocation->uiRole == CPPIR_Reference) && !IsAnotherFilesOwn(szCaretFile.Text(), &asLocations, psLocation) && !IsFunctionMoved(psDest, psLocation->szFileName.Text(), psLocation->iLine) && (pcModel->FindProjectOfFile(psLocation->szFileName.Text()) != WORKSPACE_NO_PROJECT))
		{
			psDest->aszUsers.AddIfUnique(psLocation->szFileName.Text());
		}
	}
	psDest->bStatic = psDest->bStatic && psDest->bMovable;
	KillIDELocations(&asLocations);
	szCaretFile.Kill();
	mcUnits.Clear();
	mpcContent->GetMoveNamespace()->KillUnits();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file declares a function for itself (static), by the places
// the index has of its name.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::HasOwn(const char* szFileName, CArrayIDELocations* pasLocations)
{
	SIDELocation*	psLocation;
	size			i;

	for (i = 0; i < pasLocations->NumElements(); i++)
	{
		psLocation = pasLocations->Get(i);
		if ((psLocation->uiRole != CPPIR_Reference) && (psLocation->uiFlags & CPPIF_INTERNAL) && (StringInsensitiveCompare(psLocation->szFileName.Text(), szFileName) == 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place is another function's than the one in szFileName: a
// source file's static function has its name for itself, and the index has
// those of every file, and the one that isn't static, as one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::IsAnotherFilesOwn(const char* szFileName, CArrayIDELocations* pasLocations, SIDELocation* psLocation)
{
	bool	bSame;

	bSame = (StringInsensitiveCompare(psLocation->szFileName.Text(), szFileName) == 0);
	if (bSame || IsSourceHeaderFile(szFileName))
	{
		return !bSame && !IsSourceHeaderFile(psLocation->szFileName.Text()) && HasOwn(psLocation->szFileName.Text(), pasLocations);
	}
	return HasOwn(szFileName, pasLocations) || (!IsSourceHeaderFile(psLocation->szFileName.Text()) && HasOwn(psLocation->szFileName.Text(), pasLocations));
}


//////////////////////////////////////////////////////////////////////////
//
// What declares a function that has only its definition, for a header:
// what that starts with, but for its static and inline, its parameters
// with their default values, and what follows them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::FindPrototype(const char* szFileName, SIDESignatureSite* psSite, SIDEFunctionMove* psDest)
{
	CTextFile	cFile;
	const char*	szText;
	CChars		szStart;
	size		uiLength;

	psDest->sSignature.Kill();
	psDest->sSignature.Init(szFileName, psSite->sAll.iLine, psSite->sAll.iColumn, psSite->sParameters.iEndLine, psSite->sParameters.iEndColumn);
	cFile.Init();
	if (mpcContent->GetDocuments()->GetFileText(szFileName, &cFile, &szText, &uiLength))
	{
		szStart.Init();
		szStart.AppendSubString(szText, SkipIDEStatic(szText, FindIDETextOffset(szText, psSite->sAll.iLine, psSite->sAll.iColumn)), FindIDETextOffset(szText, psSite->sName.iLine, psSite->sName.iColumn));
		szStart.Replace("\r", "");
		szStart.Replace('\n', ' ');
		psDest->szPrototype.Append(szStart);
		szStart.Kill();
		AppendIDERangeText(szText, &psSite->sName, &psDest->szPrototype);
		psDest->szPrototype.Append('(');
		mpcContent->GetDefinitions()->AppendParameters(psSite, szText, true, &psDest->szPrototype);
		psDest->szPrototype.Append(')')->Append(psSite->szQualifiers)->Append(';');
	}
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A definition's default values taken out of it, for one whose prototype
// has them (AppendPrototype).
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::RemoveDefaults(SIDEFunctionMove* psMove, const char* szText, CIDETextEdits* pcEdits)
{
	CIDERefactorUnit*	pcUnit;
	CArrayIDELocations	asLocations;
	SIDESignatureSite	sSite;
	SIDEWrittenParameter*	psParameter;
	const char*			szWhyNot;
	size				uiStart;
	size				uiEnd;
	size				i;
	size				j;
	uint8				uiKind;

	asLocations.Init();
	mpcContent->GetCodeModel()->GetSymbolLocations(psMove->szKey.Text(), &asLocations, &uiKind);
	pcUnit = mcUnits.Get(psMove->sDefinition.szFileName.Text());
	for (i = 0; pcUnit && (i < asLocations.NumElements()); i++)
	{
		if ((asLocations.Get(i)->uiRole != CPPIR_Definition) || !psMove->sDefinition.Has(asLocations.Get(i)->szFileName.Text(), asLocations.Get(i)->iLine, asLocations.Get(i)->iColumn))
		{
			continue;
		}
		sSite.Init();
		if (mpcContent->GetSignatures()->ReadSite(pcUnit, asLocations.Get(i), "", &sSite, &szWhyNot))
		{
			for (j = 0; j < sSite.asParameters.NumElements(); j++)
			{
				psParameter = sSite.asParameters.Get(j);
				if (psParameter->bDefault)
				{
					uiStart = SkipIDEWhiteSpaceBack(szText, FindIDETextOffset(szText, psParameter->sDefault.iLine, psParameter->sDefault.iColumn));
					uiEnd = FindIDETextOffset(szText, psParameter->sAll.iEndLine, psParameter->sAll.iEndColumn);
					pcEdits->Replace(uiStart, uiEnd, "");
				}
			}
		}
		sSite.Kill();
	}
	KillIDELocations(&asLocations);
}


//////////////////////////////////////////////////////////////////////////
//
// The explicit specialisation (a template<> declaration) a place is in,
// or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CIDEMoveClass::FindExplicitSpecialisation(CIDERefactorUnit* pcUnit, SIDELocation* psLocation)
{
	CCPPSyntax*	pcTemplate;
	int32		iToken;

	iToken = pcUnit->FindTokenAt(psLocation->iLine, psLocation->iColumn);
	pcTemplate = (iToken >= 0) ? pcUnit->FindAncestor(pcUnit->FindNodeOfTokens(iToken, iToken), CPPS_TemplateDeclaration) : NULL;
	if (pcTemplate && pcUnit->IsToken(pcTemplate->miFirstToken, "template") && pcUnit->IsToken(pcTemplate->miFirstToken + 1, "<") && pcUnit->IsToken(pcTemplate->miFirstToken + 2, ">"))
	{
		return pcTemplate;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The header a function is to go to, named as it is typed: its path and,
// if the function is defined in a source file, the path of the header's
// source file.  A header the solution hasn't is to be made, with its source
// file, beside the function's (psMove's szNewHeader, szNewSource).  True,
// with why, if it can't go there: more than one header has the name, or it
// is there already, or the header has no source file, or a file to be made
// is there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::FindFunctionProblem(SIDEFunctionMove* psMove, const char* szHeaderName, CChars* pszHeader, CChars* pszSource, CChars* pszDest)
{
	CArrayChars	aszFound;
	CArrayChars	aszRelated;
	size		i;
	bool		bThere;

	aszFound.Init();
	psMove->szNewHeader.Clear();
	psMove->szNewSource.Clear();
	if (!IsSourceHeaderFile(szHeaderName))
	{
		pszDest->Set("it goes to a header: a .h file");
	}
	else if (mpcContent->GetCodeModel()->FindFilesNamed(szHeaderName, &aszFound) == 0)
	{
		FindNewFilesProblem(psMove, szHeaderName, pszDest);
		pszHeader->Set(psMove->szNewHeader);
		pszSource->Set(psMove->szNewSource);
	}
	else if (aszFound.NumElements() > 1)
	{
		pszDest->Set("there is more than one ");
		pszDest->Append(szHeaderName);
		pszDest->Append(" in the solution");
	}
	else
	{
		pszHeader->Set(aszFound.GetText(0));
		bThere = psMove->bDefinition && (StringInsensitiveCompare(psMove->sDefinition.szFileName.Text(), pszHeader->Text()) == 0);
		for (i = 0; i < psMove->asDeclarations.NumElements(); i++)
		{
			bThere = bThere || (StringInsensitiveCompare(psMove->asDeclarations.Get(i)->szFileName.Text(), pszHeader->Text()) == 0);
		}
		if (bThere)
		{
			pszDest->Set("it is in ");
			pszDest->Append(szHeaderName);
			pszDest->Append(" already");
		}
		else if (psMove->bDefinition && !IsSourceHeaderFile(psMove->sDefinition.szFileName.Text()))
		{
			aszRelated.Init();
			mpcContent->GetFileRename()->FindRelatedFiles(pszHeader->Text(), &aszRelated);
			for (i = 0; i < aszRelated.NumElements(); i++)
			{
				if (IsSourceUnitFile(aszRelated.Get(i)->Text()) && pszSource->Empty())
				{
					pszSource->Set(aszRelated.GetText(i));
				}
			}
			aszRelated.Kill();
			if (pszSource->Empty())
			{
				pszDest->Set(szHeaderName);
				pszDest->Append(" has no source file in the solution for its definition");
			}
			else if (StringInsensitiveCompare(pszSource->Text(), psMove->sDefinition.szFileName.Text()) == 0)
			{
				pszDest->Set("it is defined in ");
				pszDest->Append(FindPathFileName(pszSource->Text()));
				pszDest->Append(" already");
			}
		}
	}
	aszFound.Kill();
	return !pszDest->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// Text to go into a file at a place, gathered: what goes to one place is
// one insertion (the place is kept in the range's uiStart).
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AddInsert(const char* szFileName, size uiAt, const char* szText, CArrayIDEFileRanges* pasInserts, CArrayChars* paszTexts)
{
	size	i;
	size	uiInclude;

	for (i = 0; i < pasInserts->NumElements(); i++)
	{
		if ((pasInserts->Get(i)->uiStart == uiAt) && (StringInsensitiveCompare(pasInserts->Get(i)->szFileName.Text(), szFileName) == 0))
		{
			if (!paszTexts->Get(i)->Contains(szText))
			{
				if (strncmp(szText, "#include", 8) == 0)
				{
					//An #include goes with the #includes at the start, before the code given there (an empty file's
					//only place).
					for (uiInclude = 0; strncmp(&paszTexts->Get(i)->Text()[uiInclude], "#include", 8) == 0; uiInclude = FindIDENextLine(paszTexts->Get(i)->Text(), uiInclude))
					{
					}
					paszTexts->Get(i)->Insert(uiInclude, szText);
				}
				else
				{
					paszTexts->Get(i)->Append(szText);
				}
			}
			return;
		}
	}
	pasInserts->Add()->Init(szFileName, 0, 0, 0, 0);
	pasInserts->Get(pasInserts->NumElements() - 1)->uiStart = uiAt;
	paszTexts->Add(szText);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two files are in one folder ("" is in none).
//
//////////////////////////////////////////////////////////////////////////
static bool IsInSameFolder(const char* szPath, const char* szOther)
{
	size	uiFolder;

	uiFolder = FindPathFileName(szPath) - szPath;
	return (szPath[0] != '\0') && (uiFolder == (size)(FindPathFileName(szOther) - szOther)) && (MemICmp(szPath, szOther, uiFolder) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The files to make for a header the solution hasn't: the header beside
// the one that declares the function, or beside its definition if none
// does, and a source file beside a source file's definition.  Why they
// can't be, if they can't.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::FindNewFilesProblem(SIDEFunctionMove* psMove, const char* szHeaderName, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szStem;
	const char*	szDefined;
	const char*	szBeside;
	size		i;
	bool		bName;

	szStem.Init(szHeaderName);
	bName = szStem.EndsWith(".h") && (szStem.Length() > 2);
	if (bName)
	{
		szStem.SetLength(szStem.Length() - 2);
	}
	for (i = 0; bName && (i < szStem.Length()); i++)
	{
		bName = IsAsciiNameCharacter(szStem.Text()[i]) || (szStem.Text()[i] == '-');
	}
	szDefined = psMove->bDefinition ? psMove->sDefinition.szFileName.Text() : "";
	szBeside = szDefined;
	for (i = psMove->asDeclarations.NumElements(); i > 0; i--)
	{
		if (IsSourceHeaderFile(psMove->asDeclarations.Get(i - 1)->szFileName.Text()) || (szBeside[0] == '\0'))
		{
			szBeside = psMove->asDeclarations.Get(i - 1)->szFileName.Text();
		}
	}
	if (!bName)
	{
		pszDest->Append("there is no ")->Append(szHeaderName)->Append(" in the solution, and a new one is named with letters, digits, _ and -");
	}
	else if (HasIDEUnsafeFileChar(szBeside) || HasIDEUnsafeFileChar(szDefined))
	{
		pszDest->Append(FindPathFileName(HasIDEUnsafeFileChar(szBeside) ? szBeside : szDefined))->Append(": ")->Append(IDE_UNSAFE_FILE_NAME);
	}
	else
	{
		AppendNewPath(szBeside, szStem.Text(), ".h", &psMove->szNewHeader);
		if (psMove->bDefinition && !IsSourceHeaderFile(szDefined))
		{
			AppendNewPath(szDefined, szStem.Text(), ".cpp", &psMove->szNewSource);
		}
		if (cFileUtil.Exists(psMove->szNewHeader.Text()))
		{
			pszDest->Append(szHeaderName)->Append(" is there already, and isn't in the solution");
		}
		else if (!psMove->szNewSource.Empty() && cFileUtil.Exists(psMove->szNewSource.Text()))
		{
			pszDest->Append(FindPathFileName(psMove->szNewSource.Text()))->Append(" is there already");
		}
	}
	szStem.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A new header and source file made for a function (BeginCreating before
// it), each what its template makes with nothing in it.  The header goes
// in the projects beside a header in its folder: the one that declares the
// function, its source file's, or else the project's first there; with none,
// where its kind goes.  False if one can't be made.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::MakeNewFunctionFiles(SIDEFunctionMove* psMove)
{
	CIDECodeModel*	pcModel;
	CArrayChars		aszRelated;
	CTextFile		cFile;
	CChars			szText;
	CVcxProject*	pcProject;
	size			uiProject;
	const char*		szDefined;
	const char*		szBeside;
	const char*		szPath;
	size			uiEnd;
	size			uiGuard;
	size			i;
	size			j;
	bool			bResult;

	szDefined = psMove->bDefinition ? psMove->sDefinition.szFileName.Text() : psMove->asDeclarations.Get(0)->szFileName.Text();
	aszRelated.Init();
	for (i = 0; i < psMove->asDeclarations.NumElements(); i++)
	{
		aszRelated.Add(psMove->asDeclarations.Get(i)->szFileName.Text());
	}
	aszRelated.Add(szDefined);
	mpcContent->GetFileRename()->FindRelatedFiles(szDefined, &aszRelated);
	pcModel = mpcContent->GetCodeModel();
	uiProject = pcModel->FindProjectOfFile(szDefined);
	for (i = 0; i < pcModel->NumProjectFiles(); i++)
	{
		if (pcModel->FindProjectOfFile(pcModel->GetProjectFile(i)) == uiProject)
		{
			aszRelated.AddIfUnique(pcModel->GetProjectFile(i));
		}
	}
	szBeside = NULL;
	for (i = 0; (i < aszRelated.NumElements()) && !szBeside; i++)
	{
		if (IsSourceHeaderFile(aszRelated.GetText(i)) && IsInSameFolder(aszRelated.GetText(i), psMove->szNewHeader.Text()))
		{
			szBeside = aszRelated.GetText(i);
		}
	}
	if (szBeside)
	{
		bResult = CreateFile(psMove->szNewHeader.Text(), szBeside);
	}
	else
	{
		pcProject = (uiProject != WORKSPACE_NO_PROJECT) ? mpcContent->GetWorkspace()->GetSolutionProject(uiProject)->GetProject() : NULL;
		bResult = CreateNewFile(psMove->szNewHeader.Text(), pcProject, "", szDefined);
	}
	aszRelated.Kill();
	bResult = bResult && (psMove->szNewSource.Empty() || CreateFile(psMove->szNewSource.Text(), szDefined));

	for (j = 0; bResult && (j < (psMove->szNewSource.Empty() ? (size)1 : (size)2)); j++)
	{
		szPath = (j == 0) ? psMove->szNewHeader.Text() : psMove->szNewSource.Text();
		szText.Init();
		bResult = AppendNewFileText((j == 0) ? IDE_TEMPLATE_CPP_HEADER : IDE_TEMPLATE_CPP_SOURCE, szPath, szDefined, "", "", "", &szText);
		cFile.Init();
		//The template's blank lines for what a class would have there are left out: one stays before the #endif.
		uiEnd = FindEndPlace(szText.Text());
		uiGuard = uiEnd;
		while (szText.Text()[uiGuard] == '\n')
		{
			uiGuard++;
		}
		cFile.mcText.Append(szText.Text(), uiEnd);
		cFile.mcText.Append((uiGuard > uiEnd) ? "\n" : "");
		cFile.mcText.Append(&szText.Text()[uiGuard]);
		bResult = bResult && cFile.Write(szPath);
		cFile.Kill();
		szText.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A file given an #include of a header, if it has none: beside its
// #include of szBeside (written as that one is), or after its last.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AddInclude(const char* szFileName, const char* szBeside, const char* szIncluded, CIDEFileEdits* pcEdits, CArrayIDEFileRanges* pasInserts, CArrayChars* paszTexts)
{
	CChars		szLine;
	const char*	szText;
	size		uiAt;

	szText = (StringInsensitiveCompare(szFileName, szIncluded) != 0) ? pcEdits->GetText(szFileName) : NULL;
	if (!szText)
	{
		return;
	}
	szLine.Init();
	//Written as its #include of szBeside is only if the header is in the same folder as that.
	if (!FindIncludePlace(szFileName, szText, IsInSameFolder(szBeside, szIncluded) ? szBeside : "", FindPathFileName(szIncluded), &uiAt, &szLine))
	{
		MakeIncludeLine(szFileName, szIncluded, FindPathFileName(szIncluded), &szLine);
	}
	if (!szLine.Empty())
	{
		AddInsert(szFileName, uiAt, szLine.Text(), pasInserts, paszTexts);
	}
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a piece of moved text names, macros too, but not what moves with
// it.  Makes pcNames.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::FindPieceNames(SIDEFileRange* psRange, SIDEFunctionMove* psMove, CIDEUsedNames* pcNames)
{
	SIDEUsedName*	psName;
	size			i;
	size			j;
	bool			bMoved;

	pcNames->Init(mpcContent->GetCodeModel());
	pcNames->Find(psRange);
	pcNames->FindMacros(psRange, &mpcContent->GetDocuments());
	for (i = pcNames->NumNames(); i > 0; i--)
	{
		psName = pcNames->Get(i - 1);
		bMoved = psName->szKey.Equals(psMove->szKey);
		for (j = 0; (j < psName->asDeclared.NumElements()) && !bMoved; j++)
		{
			bMoved = IsFunctionMoved(psMove, psName->asDeclared.Get(j)->szFileName.Text(), psName->asDeclared.Get(j)->iLine);
		}
		if (bMoved)
		{
			pcNames->Remove(i - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The file a piece of what moves goes to: a declaration, and a definition
// a header has, to the header; a source file's definition to the source
// file.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEMoveClass::GetPieceTarget(SIDEFunctionMove* psMove, size uiPiece, const char* szHeader, const char* szSource)
{
	return (psMove->IsDeclarationPiece(uiPiece) || IsSourceHeaderFile(psMove->GetPiece(uiPiece)->szFileName.Text())) ? szHeader : szSource;
}


//////////////////////////////////////////////////////////////////////////
//
// Move to File's graph of what #includes what, with the #include of the
// header its definition's file is given.  Makes pcGraph.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::InitMoveGraph(SIDEFunctionMove* psMove, const char* szHeader, const char* szSource, CIncludeGraph* pcGraph)
{
	pcGraph->Init(mpcContent->GetCodeModel(), &mpcContent->GetDocuments());
	pcGraph->FollowSystem();
	if (psMove->bDefinition && !IsSourceHeaderFile(psMove->sDefinition.szFileName.Text()))
	{
		pcGraph->AddInclude(pcGraph->Get(szSource), pcGraph->Get(szHeader));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What Move to File would leave that doesn't compile, a line each: what
// the moved text names that no #include can give the file it goes to, as
// the file it leaves has it for itself or its header #includes that file
// (CIDEUsedNames::FindMissing); and a header that names what moves, which
// the header it goes to #includes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::FindFunctionConflicts(SIDEFunctionMove* psMove, const char* szHeader, const char* szSource, CArrayChars* paszDest)
{
	CIncludeGraph	cGraph;
	CIDEUsedNames	cNames;
	CArrayChars		aszHeaders;
	CArrayChars		aszNames;
	CArrayChars		aszFiles;
	CArrayIDELocations	asLocations;
	SIDEFileRange*	psRange;
	CChars			szLine;
	const char*		szTarget;
	const char*		szUser;
	uint8			uiKind;
	size			uiPieces;
	size			i;
	size			j;

	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	InitMoveGraph(psMove, szHeader, szSource, &cGraph);
	uiPieces = psMove->NumPieces();
	for (i = 0; i < uiPieces + (psMove->IsPrototypeMade() ? 1 : 0); i++)
	{
		psRange = (i < uiPieces) ? psMove->GetPiece(i) : &psMove->sSignature;
		szTarget = (i < uiPieces) ? GetPieceTarget(psMove, i, szHeader, szSource) : szHeader;
		aszHeaders.Init();
		aszNames.Init();
		aszFiles.Init();
		FindPieceNames(psRange, psMove, &cNames);
		cNames.FindMissing(szTarget, &cGraph, &aszHeaders, &aszNames, &aszFiles);
		cNames.Kill();
		for (j = 0; j < aszHeaders.NumElements(); j++)
		{
			cGraph.AddInclude(cGraph.Get(szTarget), cGraph.Get(aszHeaders.GetText(j)));
		}
		for (j = 0; j < aszNames.NumElements(); j++)
		{
			szLine.Init(psMove->szName);
			szLine.Append(" names ")->Append(aszNames.GetText(j));
			if ((StringInsensitiveCompare(aszFiles.GetText(j), psRange->szFileName.Text()) == 0) && !IsSourceHeaderFile(psRange->szFileName.Text()))
			{
				szLine.Append(", which is ")->Append(FindPathFileName(aszFiles.GetText(j)))->Append("'s own: ")->Append(FindPathFileName(szTarget))->Append(" hasn't it.");
			}
			else
			{
				szLine.Append(", whose header, ")->Append(FindPathFileName(aszFiles.GetText(j)))->Append(", #includes ")->Append(FindPathFileName(szTarget))->Append(", so that can't #include it.");
			}
			paszDest->AddIfUnique(szLine.Text());
			szLine.Kill();
		}
		aszFiles.Kill();
		aszNames.Kill();
		aszHeaders.Kill();
	}

	if (psMove->bStatic)
	{
		//Another of its name, which its file had for itself: one that isn't static, or one of a file that will have both.
		asLocations.Init();
		mpcContent->GetCodeModel()->GetSymbolLocations(psMove->szKey.Text(), &asLocations, &uiKind);
		for (i = 0; i < asLocations.NumElements(); i++)
		{
			szUser = asLocations.Get(i)->szFileName.Text();
			if ((asLocations.Get(i)->uiRole != CPPIR_Reference) && !IsFunctionMoved(psMove, szUser, asLocations.Get(i)->iLine) &&
				(!(asLocations.Get(i)->uiFlags & CPPIF_INTERNAL) || (StringInsensitiveCompare(szUser, szSource) == 0) || cGraph.Reaches(cGraph.Get(szUser), cGraph.Get(szHeader), -1, NULL)))
			{
				szLine.Init(FindPathFileName(szUser));
				szLine.Append(" has a ")->Append(psMove->szName)->Append(" too, and this one won't be static.");
				paszDest->AddIfUnique(szLine.Text());
				szLine.Kill();
			}
		}
		KillIDELocations(&asLocations);
	}

	for (i = 0; i < psMove->aszUsers.NumElements(); i++)
	{
		szUser = psMove->aszUsers.GetText(i);
		if (IsSourceHeaderFile(szUser) && (StringInsensitiveCompare(szUser, szHeader) != 0) && cGraph.Reaches(cGraph.Get(szHeader), cGraph.Get(szUser), -1, NULL))
		{
			szLine.Init(FindPathFileName(szUser));
			szLine.Append(" names ")->Append(psMove->szName)->Append(", and ")->Append(FindPathFileName(szHeader))->Append(" #includes ")->Append(FindPathFileName(szUser))->Append(", so that can't #include it.");
			paszDest->AddIfUnique(szLine.Text());
			szLine.Kill();
		}
	}
	cGraph.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The file that moved text goes to (szTarget) #includes the headers that
// have what the text names and that nothing it #includes reaches
// (CIDEUsedNames): the solution's, macros' too, and the compiler's that
// the text's own file has.  Not for what moves with it.  pcGraph is given
// each, for the next piece.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AddUsedIncludes(SIDEFileRange* psRange, const char* szTarget, CIncludeGraph* pcGraph, SIDEFunctionMove* psMove, CIDEFileEdits* pcEdits, CArrayIDEFileRanges* pasInserts, CArrayChars* paszTexts)
{
	CIDEUsedNames	cNames;
	CArrayChars		aszHeaders;
	CArrayChars		aszNames;
	CArrayChars		aszFiles;
	CArrayChars		aszSystem;
	size			i;

	FindPieceNames(psRange, psMove, &cNames);
	aszHeaders.Init();
	aszNames.Init();
	aszFiles.Init();
	aszSystem.Init();
	cNames.FindMissing(szTarget, pcGraph, &aszHeaders, &aszNames, &aszFiles);
	for (i = 0; i < aszHeaders.NumElements(); i++)
	{
		AddInclude(szTarget, "", aszHeaders.GetText(i), pcEdits, pasInserts, paszTexts);
		pcGraph->AddInclude(pcGraph->Get(szTarget), pcGraph->Get(aszHeaders.GetText(i)));
	}
	cNames.FindMissingSystem(szTarget, pcGraph, &aszSystem);
	mpcContent->GetIncludes()->AddSystemIncludes(szTarget, pcEdits->GetText(szTarget), &aszSystem, pcEdits->GetEdits(szTarget));
	aszSystem.Kill();
	aszFiles.Kill();
	aszNames.Kill();
	aszHeaders.Kill();
	cNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a declaration goes in a header: after the last function it
// declares without defining (true), so its prototypes stay together;
// false if it has none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::FindPrototypePlace(const char* szHeader, const char* szText, size* puiAt)
{
	CArrayIDELocations	asDeclared;
	CArrayIDELocations	asDefined;
	CIDERefactorUnit*	pcUnit;
	SIDESignatureSite	sSite;
	const char*			szWhyNot;
	size				i;
	bool				bFound;

	asDeclared.Init();
	asDefined.Init();
	mpcContent->GetCodeModel()->FindSiblingFunctions("x", szHeader, &asDeclared, &asDefined);
	pcUnit = mcUnits.Get(szHeader);
	bFound = false;
	for (i = asDeclared.NumElements(); pcUnit && !bFound && (i > 0); i--)
	{
		sSite.Init();
		if (mpcContent->GetSignatures()->ReadSite(pcUnit, asDeclared.Get(i - 1), "", &sSite, &szWhyNot) && !sSite.bBody && !sSite.bInClass && sSite.szOwnTemplate.Empty())
		{
			*puiAt = FindIDENextLine(szText, FindIDETextOffset(szText, sSite.sAll.iEndLine, sSite.sAll.iEndColumn));
			bFound = true;
		}
		sSite.Kill();
	}
	KillIDELocations(&asDefined);
	KillIDELocations(&asDeclared);
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Where something goes at the end of a file: before a header's closing
// #endif and the blank lines over it, or at the text's end.
//
//////////////////////////////////////////////////////////////////////////
size CIDEMoveClass::FindEndPlace(const char* szText)
{
	size	uiAt;
	size	uiLine;
	size	uiPrevious;
	size	i;
	bool	bBlank;
	bool	bGuard;

	uiAt = strlen(szText);
	bGuard = FindSourceIncludeGuard(szText, SkipSourceOpening(szText), NULL);
	for (uiLine = uiAt; (uiLine > 0) && bGuard; uiLine--)
	{
		//Before the include guard's #endif: a file without one may end with another's (#ifdef _WIN32 ... #endif),
		//which its code isn't in.
		if (((uiLine == 1) || (szText[uiLine - 2] == '\n')) && (strncmp(&szText[uiLine - 1], "#endif", 6) == 0))
		{
			uiAt = uiLine - 1;
			break;
		}
	}
	while (uiAt > 0)
	{
		uiPrevious = FindSourceLineStart(szText, uiAt - 1);
		bBlank = true;
		for (i = uiPrevious; i < uiAt; i++)
		{
			bBlank = bBlank && ((szText[i] == ' ') || (szText[i] == '\t') || (szText[i] == '\r') || (szText[i] == '\n'));
		}
		if (!bBlank)
		{
			break;
		}
		uiAt = uiPrevious;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the line that ends just before uiAt (a line's start) is blank.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDEBlankLineBefore(const char* szText, size uiAt)
{
	size	i;

	if (uiAt == 0)
	{
		return false;
	}
	for (i = uiAt - 1; i > 0; i--)
	{
		if (szText[i - 1] == '\n')
		{
			break;
		}
		if ((szText[i - 1] != ' ') && (szText[i - 1] != '\t') && (szText[i - 1] != '\r'))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What is taken out from *puiStart to *puiEnd (whole lines) made to take
// the blank lines between it and a block's braces: after it if it was
// first in its block, before it if it was last, so what stays starts
// after the opening brace and ends at the closing one.
//
//////////////////////////////////////////////////////////////////////////
static void TrimIDEBlockEdges(const char* szText, size* puiStart, size* puiEnd)
{
	size	uiAt;
	size	uiLine;

	//The first line before it that isn't blank: an opening brace's?
	uiLine = *puiStart;
	while ((uiLine > 0) && IsIDEBlankLineBefore(szText, uiLine))
	{
		uiLine = FindSourceLineStart(szText, uiLine - 1);
	}
	if (uiLine > 0)
	{
		for (uiAt = uiLine - 1; (uiAt > 0) && ((szText[uiAt - 1] == ' ') || (szText[uiAt - 1] == '\t') || (szText[uiAt - 1] == '\r')); uiAt--)
		{
		}
		if ((uiAt > 0) && (szText[uiAt - 1] == '{'))
		{
			*puiStart = uiLine;
			while (szText[*puiEnd] != '\0')
			{
				uiAt = SkipIDEBlanksAndReturns(szText, *puiEnd);
				if (szText[uiAt] != '\n')
				{
					break;
				}
				*puiEnd = uiAt + 1;
			}
			return;
		}
	}

	//The first line after it that isn't blank: a closing brace's?
	uiAt = SkipIDEWhiteSpace(szText, *puiEnd);
	if (szText[uiAt] == '}')
	{
		while ((*puiStart > 0) && IsIDEBlankLineBefore(szText, *puiStart))
		{
			for ((*puiStart)--; (*puiStart > 0) && (szText[*puiStart - 1] != '\n'); (*puiStart)--)
			{
			}
		}
		for (uiAt = *puiEnd; szText[uiAt] != '\0'; )
		{
			uiLine = SkipIDEBlanksAndReturns(szText, uiAt);
			if (szText[uiLine] != '\n')
			{
				break;
			}
			uiAt = uiLine + 1;
		}
		*puiEnd = uiAt;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The function or variable moved to a header (and its source file): see
// the class's comment.  One undo across the files.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::MoveFunction(SIDEFunctionMove* psMove, const char* szHeader, const char* szSource, CChars* pszStatus)
{
	CIncludeGraph		cGraph;
	CIDEFileEdits		cEdits;
	CArrayIDEFileRanges	asInserts;
	CArrayIDEFileRanges	asTaken;
	CArrayChars			aszTexts;
	CArrayChars			aszNone;
	SIDEFileRange*		psRange;
	SIDEFileRange		sPlain;
	CChars				szPlain;
	CChars				szMessage;
	const char*			szTarget;
	const char*			szOldHeader;
	const char*			szText;
	size				uiStart;
	size				uiEnd;
	size				uiPieces;
	size				uiBefore;
	size				i;
	bool				bResult;
	bool				bInBlocks;
	bool				bNewFiles;
	bool				bOverlap;
	SIDENamespaceSite	sNamespaceSite;
	CChars				szWhyNot;

	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();

	//The new files, in the projects with nothing in them: one undo with the edits that fill them.
	bNewFiles = !psMove->szNewHeader.Empty();
	if (bNewFiles)
	{
		BeginCreating();
		if (!MakeNewFunctionFiles(psMove))
		{
			EndCreating(false);
			mpcContent->ShowCannot("move ", psMove->szName.Text(), "a new file couldn't be made", pszStatus);
			return false;
		}
	}
	szWhyNot.Init();
	cEdits.Init(mpcContent);
	asInserts.Init();
	asTaken.Init();
	aszTexts.Init();
	szOldHeader = "";
	InitMoveGraph(psMove, szHeader, szSource, &cGraph);
	bResult = true;
	uiPieces = psMove->NumPieces();
	for (i = 0; bResult && (i < uiPieces); i++)
	{
		//Its declarations to the header; its definition to the header's source file, or to the header if a
		//header had it.
		psRange = psMove->GetPiece(i);
		szTarget = GetPieceTarget(psMove, i, szHeader, szSource);
		szText = cEdits.GetText(psRange->szFileName.Text());
		if (!szText || !cEdits.GetText(szTarget))
		{
			bResult = false;
			break;
		}
		if (psMove->IsDeclarationPiece(i) && IsSourceHeaderFile(psRange->szFileName.Text()) && (szOldHeader[0] == '\0'))
		{
			szOldHeader = psRange->szFileName.Text();
		}
		sNamespaceSite.Init();
		bInBlocks = !psMove->szNamespace.Empty() && mpcContent->GetMoveNamespace()->FindSite(psRange->szFileName.Text(), psRange->iLine, psRange->iColumn, false, &cEdits, &sNamespaceSite, &szWhyNot) &&
					!sNamespaceSite.bQualified && (sNamespaceSite.asBlocks.NumElements() > 0);
		if (psMove->IsPrototypeMade())
		{
			//What declares it, which nothing did.
			sPlain.Init(szHeader, 0, 0, 0, (int32)psMove->szPrototype.Length());
			AddPiece(psMove, psMove->szPrototype.Text(), &sPlain, szHeader, true, bInBlocks, &cEdits, &asInserts, &aszTexts);
			sPlain.Kill();
			AddUsedIncludes(&psMove->sSignature, szHeader, &cGraph, psMove, &cEdits, &asInserts, &aszTexts);
		}
		szPlain.Init();
		MakePlain(psMove, szText, psRange, &szPlain, &sPlain);
		AddPiece(psMove, szPlain.Text(), &sPlain, szTarget, psMove->IsDeclarationPiece(i), bInBlocks, &cEdits, &asInserts, &aszTexts);
		sPlain.Kill();
		szPlain.Kill();
		AddUsedIncludes(psRange, szTarget, &cGraph, psMove, &cEdits, &asInserts, &aszTexts);

		uiStart = FindIDETextOffset(szText, psRange->iLine, psRange->iColumn);
		uiEnd = FindIDETextOffset(szText, psRange->iEndLine, psRange->iEndColumn);
		ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);
		if (bInBlocks)
		{
			//A block it leaves empty goes with it.
			uiBefore = uiStart;
			mpcContent->GetMoveNamespace()->WidenToEmptyBlocks(&sNamespaceSite, szText, &uiStart, &uiEnd);
			if (uiStart != uiBefore)
			{
				ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);
			}
			TrimIDEBlockEdges(szText, &uiStart, &uiEnd);
		}
		sNamespaceSite.Kill();
		asTaken.Add()->Init(psRange->szFileName.Text(), 0, 0, 0, 0);
		asTaken.Get(asTaken.NumElements() - 1)->uiStart = uiStart;
		asTaken.Get(asTaken.NumElements() - 1)->uiEnd = uiEnd;
	}
	if (bResult)
	{
		//Its definition's file #includes the header it is declared in, and so does each file that names it.
		if (psMove->bDefinition && !IsSourceHeaderFile(psMove->sDefinition.szFileName.Text()))
		{
			AddInclude(szSource, "", szHeader, &cEdits, &asInserts, &aszTexts);
		}
		for (i = 0; i < psMove->aszUsers.NumElements(); i++)
		{
			if ((!szSource || (StringInsensitiveCompare(psMove->aszUsers.GetText(i), szSource) != 0)) && !cGraph.Reaches(cGraph.Get(psMove->aszUsers.GetText(i)), cGraph.Get(szHeader), -1, NULL))
			{
				AddInclude(psMove->aszUsers.GetText(i), szOldHeader, szHeader, &cEdits, &asInserts, &aszTexts);
			}
		}

		MergeIDEFileRanges(&asTaken);
		for (i = 0; i < asTaken.NumElements(); i++)
		{
			psRange = asTaken.Get(i);
			if (psRange->uiEnd > psRange->uiStart)
			{
				szText = cEdits.GetText(psRange->szFileName.Text());
				ExtendIDEDeletionAtEnd(szText, &psRange->uiStart, psRange->uiEnd);
				cEdits.GetEdits(psRange->szFileName.Text())->Replace(psRange->uiStart, psRange->uiEnd, "");
			}
		}
		for (i = 0; i < asInserts.NumElements(); i++)
		{
			cEdits.GetEdits(asInserts.Get(i)->szFileName.Text())->Insert(asInserts.Get(i)->uiStart, aszTexts.GetText(i));
		}
	}

	//The parsed files are forgotten before the projects are read again, as FinishCreating does.
	mcUnits.Clear();
	mpcContent->GetMoveNamespace()->KillUnits();
	bOverlap = false;
	if (bNewFiles)
	{
		aszNone.Init();
		bResult = FinishCreating(&cEdits, &aszNone, &aszNone, bResult, &bOverlap);
		aszNone.Kill();
	}
	else if (bResult)
	{
		bOverlap = cEdits.HasOverlap();
		bResult = !bOverlap;
		if (bResult)
		{
			cEdits.Apply();
		}
	}
	if (bOverlap)
	{
		mpcContent->ShowCannot("move ", psMove->szName.Text(), IDE_EDITS_OVERLAP, pszStatus);
	}
	if (bResult)
	{
		szMessage.Init("Moved ");
		szMessage.Append(psMove->szName);
		szMessage.Append(" to ");
		szMessage.Append(FindPathFileName(szHeader));
		if (szSource && (szSource[0] != '\0'))
		{
			szMessage.Append(" and ");
			szMessage.Append(FindPathFileName(szSource));
		}
		szMessage.Append(": ");
		AppendIDECount(&szMessage, cEdits.NumFiles(), " file changed.", " files changed.");
		mpcContent->ShowStatus(szMessage.Text(), pszStatus);
		szMessage.Kill();
	}
	aszTexts.Kill();
	KillIDEFileRanges(&asTaken);
	KillIDEFileRanges(&asInserts);
	cGraph.Kill();
	cEdits.Kill();
	szWhyNot.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A file's text as a piece of what moves goes out of it, and where the
// piece is in that: a source file's own function without its static (and
// inline), nor the default values its new declaration has.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::MakePlain(SIDEFunctionMove* psMove, const char* szText, SIDEFileRange* psRange, CChars* pszPlain, SIDEFileRange* psPlain)
{
	CIDETextEdits	cPlain;
	size			uiStart;
	size			uiEnd;

	psPlain->Init(psRange->szFileName.Text(), psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn);
	if (!psMove->bStatic)
	{
		pszPlain->Append(szText);
		return;
	}
	uiStart = FindIDETextOffset(szText, psRange->iLine, psRange->iColumn);
	uiEnd = FindIDETextOffset(szText, psRange->iEndLine, psRange->iEndColumn);
	cPlain.Init();
	if (SkipIDEStatic(szText, uiStart) > uiStart)
	{
		cPlain.Replace(uiStart, SkipIDEStatic(szText, uiStart), "");
	}
	if (psMove->IsPrototypeMade())
	{
		RemoveDefaults(psMove, szText, &cPlain);
	}
	cPlain.ApplyTo(szText, pszPlain);
	FindIDELineColumn(pszPlain->Text(), cPlain.AdjustPosition(uiEnd), &psPlain->iEndLine, &psPlain->iEndColumn);
	cPlain.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A piece of what moves (psRange of szText) gathered to go into its file:
// in its namespace's blocks, into the last block of the namespace there,
// or one of its own at the end; a declaration, after the header's other
// prototypes; anything else, at the end.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AddPiece(SIDEFunctionMove* psMove, const char* szText, SIDEFileRange* psRange, const char* szTarget, bool bDeclaration, bool bInBlocks, CIDEFileEdits* pcEdits, CArrayIDEFileRanges* pasInserts, CArrayChars* paszTexts)
{
	CChars		szBlock;
	const char*	szTargetText;
	size		uiAt;

	szTargetText = pcEdits->GetText(szTarget);
	szBlock.Init();
	if (bInBlocks)
	{
		AppendNamespacedBlock(psMove->szNamespace.Text(), szText, psRange, szTarget, szTargetText, pcEdits, &uiAt, &szBlock);
	}
	else if (bDeclaration && FindPrototypePlace(szTarget, szTargetText, &uiAt))
	{
		AppendBlock(szText, psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn, &szBlock);
	}
	else
	{
		//Two blank lines from what is before it, and, before a header's #endif, the blank lines there stay.
		uiAt = FindEndPlace(szTargetText);
		szBlock.Append(((uiAt > 0) && (szTargetText[uiAt - 1] != '\n')) ? "\n\n\n" : "\n\n");
		AppendBlock(szText, psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn, &szBlock);
	}
	AddInsert(szTarget, uiAt, szBlock.Text(), pasInserts, paszTexts);
	szBlock.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What is at psRange of szText (a function's declaration or definition
// in szNamespace's blocks) as it goes to szTarget: into the last block of
// szNamespace there, before its closing brace, or else a block of its own
// at the end (before a header's #endif), indented as the block is.  The
// place it goes is *puiAt.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AppendNamespacedBlock(const char* szNamespace, const char* szText, SIDEFileRange* psRange, const char* szTarget, const char* szTargetText, CIDEFileEdits* pcEdits, size* puiAt, CChars* pszDest)
{
	SIDENamespaceBlock	sBlock;
	CChars				szMoved;
	size				uiLine;
	size				uiStrip;
	size				uiDepth;
	size				uiFound;
	size				uiCut;
	CChars				szOuter;
	size				i;

	szMoved.Init();
	AppendBlock(szText, psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn, &szMoved);
	uiLine = FindSourceLineStart(szText, FindIDETextOffset(szText, psRange->iLine, psRange->iColumn));
	for (uiStrip = 0; (szText[uiLine + uiStrip] == '\t') || (szText[uiLine + uiStrip] == ' '); uiStrip++)
	{
	}
	uiDepth = 1;
	for (i = 0; szNamespace[i] != '\0'; i++)
	{
		if ((szNamespace[i] == ':') && (szNamespace[i + 1] == ':'))
		{
			uiDepth++;
			i++;
		}
	}

	sBlock.Init();
	szOuter.Init(szNamespace);
	for (uiFound = uiDepth; uiFound > 0; uiFound--)
	{
		if (mpcContent->GetMoveNamespace()->FindBlockIn(szTarget, szOuter.Text(), pcEdits, &sBlock))
		{
			break;
		}
		uiCut = szOuter.FindFromEnd("::");
		if (uiCut == ARRAY_ELEMENT_NOT_FOUND)
		{
			uiFound = 1;
			continue;
		}
		szOuter.SetLength(uiCut);
	}
	szOuter.Kill();
	if (uiFound > 0)
	{
		//The block of the namespace, or of the outermost uiFound of its parts, before its closing brace; the parts
		//it doesn't have opened in it.
		*puiAt = sBlock.uiCloseStart;
		if (sBlock.uiCloseStart > sBlock.uiOpenEnd)
		{
			pszDest->Append(IsSourceHeaderFile(szTarget) ? "\n" : "\n\n");
		}
		mpcContent->GetMoveNamespace()->AppendBlockLines(szNamespace, uiFound, "\t", uiFound, true, pszDest);
		mpcContent->GetMoveNamespace()->AppendReindented(szMoved.Text(), uiStrip, uiDepth, pszDest);
		mpcContent->GetMoveNamespace()->AppendBlockLines(szNamespace, uiFound, "\t", uiFound, false, pszDest);
	}
	else
	{
		*puiAt = FindEndPlace(szTargetText);
		pszDest->Append(((*puiAt > 0) && (szTargetText[*puiAt - 1] != '\n')) ? "\n\n\n" : "\n\n");
		mpcContent->GetMoveNamespace()->AppendBlockLines(szNamespace, 0, "\t", 0, true, pszDest);
		mpcContent->GetMoveNamespace()->AppendReindented(szMoved.Text(), uiStrip, uiDepth, pszDest);
		mpcContent->GetMoveNamespace()->AppendBlockLines(szNamespace, 0, "\t", 0, false, pszDest);
	}
	sBlock.Kill();
	szMoved.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What was found, for the checks.
//
//////////////////////////////////////////////////////////////////////////
char* CIDEMoveClass::PrintFunctionMove(SIDEFunctionMove* psMove, CChars* pszDest)
{
	size	i;

	pszDest->Append("Move to File: ")->Append(psMove->szKey);
	if (!psMove->bMovable)
	{
		pszDest->Append(" can't be moved: ")->Append(psMove->szWhyNot)->Append('\n');
		return pszDest->Text();
	}
	for (i = 0; i < psMove->asDeclarations.NumElements(); i++)
	{
		pszDest->Append(", declared in ")->Append(FindPathFileName(psMove->asDeclarations.Get(i)->szFileName.Text()));
	}
	if (psMove->bDefinition)
	{
		pszDest->Append(", defined in ")->Append(FindPathFileName(psMove->sDefinition.szFileName.Text()));
	}
	for (i = 0; i < psMove->asSpecialisations.NumElements(); i++)
	{
		pszDest->Append(", specialised in ")->Append(FindPathFileName(psMove->asSpecialisations.Get(i)->szFileName.Text()));
	}
	pszDest->Append(psMove->bStatic ? ", static, " : ", ");
	AppendIDECount(pszDest, psMove->aszUsers.NumElements(), " file names it\n", " files name it\n");
	return pszDest->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog says why the header written can't be where it goes.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::ApproveFunctionMove(void)
{
	CChars	szProblem;
	CChars	szHeader;
	CChars	szSource;
	bool	bProblem;

	szProblem.Init();
	szHeader.Init();
	szSource.Init();
	bProblem = FindFunctionProblem(mpsFunctionMove, mpNameField->GetText(), &szHeader, &szSource, &szProblem);
	if (bProblem)
	{
		if ((szProblem.Text()[0] >= 'a') && (szProblem.Text()[0] <= 'z'))
		{
			szProblem.Text()[0] -= 'a' - 'A';
		}
		szProblem.Append('.');
	}
	mpError->SetText(szProblem.Text());
	szSource.Kill();
	szHeader.Kill();
	szProblem.Kill();
	return !bProblem;
}


//////////////////////////////////////////////////////////////////////////
//
// A header as Move to File's field names it: its name, or its path if
// another of the solution's files has the name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AppendHeaderText(const char* szPath, CChars* pszDest)
{
	CArrayChars	aszFound;
	CChars		szText;

	aszFound.Init();
	if (mpcContent->GetCodeModel()->FindFilesNamed(FindPathFileName(szPath), &aszFound) > 1)
	{
		szText.Init(szPath);
		szText.Replace('\\', '/');
		pszDest->Append(szText);
		szText.Kill();
	}
	else
	{
		pszDest->Append(FindPathFileName(szPath));
	}
	aszFound.Kill();
}


//A header Move to File's field could mean: its path's index and how well it matches.
struct SIDEHeaderMatch
{
	size	uiPath;
	int32	iScore;
};
typedef CArrayTemplate<SIDEHeaderMatch>	CArrayIDEHeaderMatches;


//////////////////////////////////////////////////////////////////////////
//
// Two header matches, the better first.
//
//////////////////////////////////////////////////////////////////////////
static int CompareIDEHeaderMatches(const void* pvLeft, const void* pvRight)
{
	int32	iLeft;
	int32	iRight;

	iLeft = ((SIDEHeaderMatch*)pvLeft)->iScore;
	iRight = ((SIDEHeaderMatch*)pvRight)->iScore;
	return (iLeft > iRight) ? -1 : ((iLeft < iRight) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Move to File's field was typed in: the solution's headers that what is
// in it could mean, as Go to File matches them, the best first, each
// with its folder.  None once it names one of them in full.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::HeaderTyped(CTextField* pcField)
{
	CIDECodeModel*	pcModel;
	CNameMatcher	cMatcher;
	SNameMatch		sMatch;
	CArrayChars				aszPaths;
	CArrayIDEHeaderMatches	asMatches;
	SIDEHeaderMatch*		psMatch;
	CArrayChars		aszTexts;
	CArrayChars		aszNotes;
	CFileUtil		cFileUtil;
	CChars			szName;
	CChars			szFolder;
	const char*		szPath;
	size			i;

	aszTexts.Init();
	aszNotes.Init();
	if (pcField->GetText()[0] != '\0')
	{
		pcModel = mpcContent->GetCodeModel();
		cMatcher.Init(pcField->GetText());
		aszPaths.Init();
		asMatches.Init();
		for (i = 0; i < pcModel->NumProjectFiles(); i++)
		{
			szPath = pcModel->GetProjectFile(i);
			if (IsSourceHeaderFile(szPath) && !aszPaths.Contains(szPath) && cMatcher.MatchPath(szPath, &sMatch))
			{
				aszPaths.Add(szPath);
				psMatch = asMatches.Add();
				psMatch->uiPath = aszPaths.NumElements() - 1;
				psMatch->iScore = (int32)sMatch.iScore;
			}
		}
		//The best first; those that match alike in the solution's order.
		asMatches.TimSort(&CompareIDEHeaderMatches);
		for (i = 0; (i < asMatches.NumElements()) && (i < IDE_MOVE_COMPLETIONS); i++)
		{
			szPath = aszPaths.GetText(asMatches.Get(i)->uiPath);
			szName.Init();
			AppendHeaderText(szPath, &szName);
			aszTexts.Add(szName.Text());
			szName.Clear();
			szFolder.Init();
			cFileUtil.SplitPath(szPath, &szName, &szFolder);
			aszNotes.Add(szFolder.Text());
			szFolder.Kill();
			szName.Kill();
		}
		asMatches.Kill();
		aszPaths.Kill();
		cMatcher.Kill();
		if ((aszTexts.NumElements() == 1) && aszTexts.Get(0)->EqualsIgnoreCase(pcField->GetText()))
		{
			aszTexts.ReInit();
			aszNotes.ReInit();
		}
	}
	mpHeaderField->SetCompletions(&aszTexts, &aszNotes);
	aszNotes.Kill();
	aszTexts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The button beside Move to File's field was clicked: the chooser is
// shown at the dialog's next tick, not from the click (CWindow::
// ShowModal).
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::ChooseHeaderClicked(void)
{
	mpDialog->GetWindow()->Post(this, &CIDEMoveClass::ChooseHeader);
}


//////////////////////////////////////////////////////////////////////////
//
// The button beside Move to File's field: the chooser of the solutions'
// files, on the header the field names (or the file in the editor), and
// the header chosen in it goes in the field.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::ChooseHeader(void)
{
	Ptr<CIDEEditorTab>	pTab;
	CArrayChars			aszFound;
	CChars				szSelected;
	CChars				szPath;
	CChars				szText;

	mpHeaderField->CloseCompletions();
	szSelected.Init();
	aszFound.Init();
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if ((mpHeaderField->GetText()[0] != '\0') && (mpcContent->GetCodeModel()->FindFilesNamed(mpHeaderField->GetText(), &aszFound) == 1))
	{
		szSelected.Set(aszFound.GetText(0));
	}
	else if (pTab.IsNotNull())
	{
		szSelected.Set(pTab->GetFileName());
	}
	aszFound.Kill();
	szPath.Init();
	if (mpcContent->GetSolutionFileChooser()->Choose(mpDialog->GetWindow(), "Choose the Header", ".h;.hpp;.hh;.inl", szSelected.Text(), &szPath))
	{
		szText.Init();
		AppendHeaderText(szPath.Text(), &szText);
		mpHeaderField->SetText(szText.Text());
		mpHeaderField->SetCaretPosition(szText.Length());
		mpHeaderField->CloseCompletions();
		szText.Kill();
	}
	mpDialog->GetWindow()->GetFocus()->SetFocus(mpHeaderField);
	szPath.Kill();
	szSelected.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Move to File's dialog (the header it goes to), then the move.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::ShowFunctionMove(SIDEFunctionMove* psMove)
{
	Ptr<CGridContainer>	pRow;
	CChars				szMessage;
	CChars				szName;
	CChars				szHeader;
	CChars				szSource;
	CChars				szProblem;
	CArrayChars			aszConflicts;
	bool				bResult;

	if (!psMove->bMovable)
	{
		szMessage.Init("Can't move ");
		szMessage.Append(psMove->szName);
		szMessage.Append(" to another file: ");
		szMessage.Append(psMove->szWhyNot);
		szMessage.Append(".");
		mpcContent->ShowStatus(szMessage.Text());
		szMessage.Kill();
		return false;
	}
	szMessage.Init("Move ");
	szMessage.Append(psMove->szName);
	szMessage.Append(" to File");
	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), szMessage.Text());
	szMessage.Kill();
	mpsFunctionMove = psMove;

	//The header's field, which completes, and the button beside it that opens the chooser.
	pRow = OTMalloc<CGridContainer>(mpDialog->GetWindow());
	pRow->SetAlignment(CSH_Stretch, CSV_Center);
	OTMallocHeld<CCompletionField>(mpHeaderField, mpDialog->GetWindow(), mpDialog->GetLook()->pcTheme, "");
	mpHeaderField->SetColumns(10);
	mpHeaderField->SetAlignment(CSH_Stretch, CSV_Center);
	pRow->AddComponent(mpHeaderField, 0, 0, 1, 1, 1, 0);
	OTMallocHeld<CButton>(mpChooseButton, mpDialog->GetWindow(), mpDialog->GetLook()->pcTheme, "...");
	mpChooseButton->SetAlignment(CSH_Right, CSV_Center);
	pRow->AddComponent(mpChooseButton, 1, 0);
	mpDialog->AddEditor("To header:", pRow);
	mpDialog->SetFirstEditor(mpHeaderField);
	pRow = NULL;
	mpNameField = mpHeaderField;
	mpHeaderField->GetChangeEvent()->Add(this, &CIDEMoveClass::HeaderTyped);
	mpChooseButton->GetClickEvent()->Add(this, &CIDEMoveClass::ChooseHeaderClicked);

	mpError = mpDialog->GetForm()->AddText("", true);
	mpDialog->SetOKCaption("Refactor");
	mpDialog->SetApprover(this, &CIDEMoveClass::ApproveFunctionMove);
	bResult = mpDialog->Show(560);
	mpDialog->GetWindow()->CancelPosted(this);
	szName.Init(bResult ? mpNameField->GetText() : "");
	mpDialog->ClearApprover();
	mpHeaderField->GetChangeEvent()->Remove(this);
	mpChooseButton->GetClickEvent()->Remove(this);
	mpHeaderField = NULL;
	mpChooseButton = NULL;
	mpNameField = NULL;
	mpError = NULL;
	mpDialog = NULL;
	mpsFunctionMove = NULL;
	szHeader.Init();
	szSource.Init();
	szProblem.Init();
	bResult = bResult && !FindFunctionProblem(psMove, szName.Text(), &szHeader, &szSource, &szProblem);
	if (bResult)
	{
		aszConflicts.Init();
		FindFunctionConflicts(psMove, szHeader.Text(), szSource.Text(), &aszConflicts);
		bResult = (aszConflicts.NumElements() == 0) || mpcContent->GetConflicts()->ShowConflicts(&aszConflicts);
		aszConflicts.Kill();
		bResult = bResult && MoveFunction(psMove, szHeader.Text(), szSource.Text());
	}
	szProblem.Kill();
	szSource.Kill();
	szHeader.Kill();
	szName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A place added to places kept in order, once.
//
//////////////////////////////////////////////////////////////////////////
static void AddIDEMovedPlace(CArrayInt* paiPlaces, size uiPlace)
{
	size	j;

	for (j = 0; (j < paiPlaces->NumElements()) && ((size)paiPlaces->GetValue(j) < uiPlace); j++)
	{
	}
	if ((j == paiPlaces->NumElements()) || ((size)paiPlaces->GetValue(j) != uiPlace))
	{
		paiPlaces->InsertAt((int)uiPlace, j);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The places szName is a word in the comments of szText from uiStart to
// uiEnd (not in its strings or character literals: what a program says
// isn't changed), added to paiPlaces.
//
//////////////////////////////////////////////////////////////////////////
static void AddIDECommentPlaces(const char* szText, size uiStart, size uiEnd, const char* szName, CArrayInt* paiPlaces)
{
	SIDELineCounter				sLines;
	CArrayIDENameOccurrences	asFound;
	const char*					szClose;
	size						uiNameLength;
	size						i;
	size						j;
	size						uiSkipped;

	uiNameLength = strlen(szName);
	sLines.Init(szText);
	asFound.Init();
	for (i = uiStart; i < uiEnd; i++)
	{
		uiSkipped = i;
		if (((szText[i] == '"') || (szText[i] == '\'')) && (SkipSourceNonCode(szText, uiEnd, &uiSkipped) == SOURCE_SKIPPED_LITERAL))
		{
			//(As every scanner steps over them.)
			i = uiSkipped - 1;
		}
		else if ((szText[i] == '/') && (szText[i + 1] == '/'))
		{
			for (j = i; (j < uiEnd) && (szText[j] != '\n'); j++)
			{
			}
			FindIDEWords(szText, i, j, szName, uiNameLength, true, &sLines, &asFound);
			i = j;
		}
		else if ((szText[i] == '/') && (szText[i + 1] == '*'))
		{
			szClose = strstr(&szText[i + 2], "*/");
			j = szClose ? (size)(szClose - szText) + 2 : uiEnd;
			j = (j > uiEnd) ? uiEnd : j;
			FindIDEWords(szText, i, j, szName, uiNameLength, true, &sLines, &asFound);
			i = j - 1;
		}
	}
	for (i = 0; i < asFound.NumElements(); i++)
	{
		AddIDEMovedPlace(paiPlaces, asFound.Get(i)->uiStart);
	}
	asFound.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What is written at a range of a file as it goes to another
// (AppendBlock); for a copy (psTarget isn't NULL), with szNewName in
// place of the class's name at each place in it that Rename would change
// (psTarget's places): its own name, its constructors', its destructor's;
// and where its comments name the class (the copy's are about the new
// class).
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveClass::AppendMovedBlock(const char* szText, const char* szFileName, SCPPSyntaxRange* psRange, SIDERenameTarget* psTarget, const char* szOldName, const char* szNewName, CChars* pszDest)
{
	CArrayInt		aiPlaces;
	SIDELocation*	psLocation;
	size			uiStart;
	size			uiEnd;
	size			uiAt;
	size			uiPlace;
	size			uiOldLength;
	size			i;

	if (!psTarget)
	{
		AppendBlock(szText, psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn, pszDest);
		return;
	}
	uiStart = FindSourceCommentStart(szText, FindIDETextOffset(szText, psRange->iLine, psRange->iColumn));
	uiEnd = FindIDENextLine(szText, FindIDETextOffset(szText, psRange->iEndLine, psRange->iEndColumn));
	uiOldLength = strlen(szOldName);

	//The places in it, in order.
	aiPlaces.Init();
	for (i = 0; i < psTarget->asLocations.NumElements(); i++)
	{
		psLocation = psTarget->asLocations.Get(i);
		if (StringInsensitiveCompare(psLocation->szFileName.Text(), szFileName) != 0)
		{
			continue;
		}
		uiPlace = FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn);
		if ((uiPlace >= uiStart) && (uiPlace + uiOldLength <= uiEnd) && (strncmp(&szText[uiPlace], szOldName, uiOldLength) == 0))
		{
			AddIDEMovedPlace(&aiPlaces, uiPlace);
		}
	}
	AddIDECommentPlaces(szText, uiStart, uiEnd, szOldName, &aiPlaces);
	uiAt = uiStart;
	for (i = 0; i < aiPlaces.NumElements(); i++)
	{
		uiPlace = (size)aiPlaces.GetValue(i);
		pszDest->AppendSubString(szText, uiAt, uiPlace);
		pszDest->Append(szNewName);
		uiAt = uiPlace + uiOldLength;
	}
	pszDest->AppendSubString(szText, uiAt, uiEnd);
	if (!pszDest->EndsWith("\n"))
	{
		pszDest->Append('\n');
	}
	aiPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Why a class can't be copied under a name: it isn't a name, it is the
// class's own, something has it already, or the files it would have are
// there.  *pszStem is the name its files get: the new name without its C.
// False if it can.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::FindCopyProblem(SIDEClassMove* psMove, const char* szNewName, CChars* pszStem, CChars* pszDest)
{
	CChars	szOwnName;
	CChars	szKey;
	size	i;
	bool	bName;

	bName = (szNewName[0] != '\0') && !((szNewName[0] >= '0') && (szNewName[0] <= '9'));
	for (i = 0; szNewName[i] != '\0'; i++)
	{
		bName = bName && IsAsciiNameCharacter(szNewName[i]);
	}
	if (!bName)
	{
		pszDest->Set("the copy's name is letters, digits and _");
		return true;
	}
	szOwnName.Init();
	GetIDESymbolName(psMove->szKey.Text(), &szOwnName);
	szKey.Init();
	szKey.AppendSubString(psMove->szKey.Text(), 0, psMove->szKey.Length() - szOwnName.Length());
	szKey.Append(szNewName);
	if (szOwnName.Equals(szNewName))
	{
		pszDest->Set("the copy has another name");
	}
	else if (mpcContent->GetCodeModel()->HasSymbol(szKey.Text()))
	{
		pszDest->Set("there is a ");
		pszDest->Append(szNewName);
		pszDest->Append(" already");
	}
	szKey.Kill();
	szOwnName.Kill();
	if (!pszDest->Empty())
	{
		return true;
	}
	pszStem->Set(&szNewName[((szNewName[0] == 'C') && (szNewName[1] >= 'A') && (szNewName[1] <= 'Z')) ? 1 : 0]);
	return FindProblem(psMove, pszStem->Text(), pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog says why the name written can't be the copy's.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::ApproveCopy(void)
{
	CChars	szProblem;
	CChars	szStem;
	bool	bProblem;

	szProblem.Init();
	szStem.Init();
	bProblem = FindCopyProblem(mpsMove, mpNameField->GetText(), &szStem, &szProblem);
	if (bProblem)
	{
		if ((szProblem.Text()[0] >= 'a') && (szProblem.Text()[0] <= 'z'))
		{
			szProblem.Text()[0] -= 'a' - 'A';
		}
		szProblem.Append('.');
	}
	mpError->SetText(szProblem.Text());
	szStem.Kill();
	szProblem.Kill();
	return !bProblem;
}


//////////////////////////////////////////////////////////////////////////
//
// Copy Class for the class at the caret: its dialog (the copy's name),
// then the copy.  False if nothing was copied.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::ShowCopy(void)
{
	SIDEClassMove	sMove;
	CChars			szMessage;
	CChars			szName;
	CChars			szStem;
	CChars			szProblem;
	bool			bResult;

	sMove.Init();
	if (!FindMove(&sMove, true))
	{
		mpcContent->ShowStatus("There is no class at the caret to copy.");
		sMove.Kill();
		return false;
	}
	if (!sMove.bMovable)
	{
		mpcContent->ShowCannot("copy ", sMove.szName.Text(), sMove.szWhyNot.Text());
		sMove.Kill();
		return false;
	}

	szMessage.Init("Copy ");
	szMessage.Append(sMove.szName);
	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), szMessage.Text());
	szMessage.Kill();
	mpsMove = &sMove;
	szName.Init();
	GetIDESymbolName(sMove.szKey.Text(), &szName);
	mpNameField = mpDialog->AddTextField("New name:", szName.Text());
	mpError = mpDialog->GetForm()->AddText("", true);
	mpDialog->SetOKCaption("Refactor");
	mpDialog->SetApprover(this, &CIDEMoveClass::ApproveCopy);
	bResult = mpDialog->Show(560);
	szName.Set(bResult ? mpNameField->GetText() : "");
	mpDialog->ClearApprover();
	mpNameField = NULL;
	mpError = NULL;
	mpDialog = NULL;
	mpsMove = NULL;
	szStem.Init();
	szProblem.Init();
	bResult = bResult && !FindCopyProblem(&sMove, szName.Text(), &szStem, &szProblem) && Move(&sMove, szStem.Text(), NULL, szName.Text());
	szProblem.Kill();
	szStem.Kill();
	szName.Kill();
	sMove.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Move Class to Its Own Files for the class at the caret: its dialog (the
// files' name), then the move.  False if nothing was moved.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveClass::ShowMove(void)
{
	SIDEClassMove		sMove;
	SIDEFunctionMove	sFunctionMove;
	CChars				szMessage;
	CChars				szStem;
	bool				bResult;

	sMove.Init();
	if (!FindMove(&sMove))
	{
		//Not a class: a function or a variable that is in none?
		sMove.Kill();
		sFunctionMove.Init();
		bResult = FindFunctionMove(&sFunctionMove);
		if (bResult)
		{
			bResult = ShowFunctionMove(&sFunctionMove);
		}
		else
		{
			mpcContent->ShowStatus("There is no class or function at the caret to move.");
		}
		sFunctionMove.Kill();
		return bResult;
	}
	if (!sMove.bMovable)
	{
		szMessage.Init("Can't move ");
		szMessage.Append(sMove.szName);
		szMessage.Append(" to its own files: ");
		szMessage.Append(sMove.szWhyNot);
		szMessage.Append(".");
		mpcContent->ShowStatus(szMessage.Text());
		szMessage.Kill();
		sMove.Kill();
		return false;
	}

	szMessage.Init("Move ");
	szMessage.Append(sMove.szName);
	szMessage.Append(" to Its Own Files");
	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), szMessage.Text());
	szMessage.Kill();
	mpsMove = &sMove;
	mpNameField = mpDialog->AddTextField(sMove.szSource.Empty() ? "Header (.h):" : "Files (.h and .cpp):", sMove.szStem.Text());
	mpError = mpDialog->GetForm()->AddText("", true);
	mpDialog->SetOKCaption("Refactor");
	mpDialog->SetApprover(this, &CIDEMoveClass::ApproveMove);
	bResult = mpDialog->Show(560);
	szStem.Init(bResult ? mpNameField->GetText() : "");
	mpDialog->ClearApprover();
	mpNameField = NULL;
	mpError = NULL;
	mpDialog = NULL;
	mpsMove = NULL;
	bResult = bResult && Move(&sMove, szStem.Text());
	szStem.Kill();
	sMove.Kill();
	return bResult;
}
