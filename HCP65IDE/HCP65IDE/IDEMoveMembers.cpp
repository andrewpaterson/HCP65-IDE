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
#include "BaseLib/ArrayRecords.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/ConstructorCall.h"
#include "CppCompilerLib/CPP65Type.h"
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CPPSyntaxBaseSpecifier.h"
#include "CppCompilerLib/CPPSyntaxClassSpecifier.h"
#include "CppCompilerLib/CPPSyntaxEnumSpecifier.h"
#include "CppCompilerLib/CPPSyntaxMemberExpression.h"
#include "WindowLib/CheckBox.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/Table.h"
#include "IDEContent.h"
#include "IDERename.h"
#include "IDEFileRename.h"
#include "IDESafeDelete.h"
#include "IDEIntroduceVariable.h"
#include "IDEIncludes.h"
#include "IDEUsedNames.h"
#include "IDEMoveMembers.h"
#include "IDEContextActions.h"


//The columns of the members' table in the dialog, and the most rows it shows before it scrolls.
#define IDE_MEMBERS_COLUMN_MOVE		0
#define IDE_MEMBERS_COLUMN_NAME		1
#define IDE_MEMBERS_COLUMN_ABSTRACT	2
#define IDE_MEMBERS_VISIBLE_ROWS	12


//What is put in after everything else at its place: the access of what followed a class's { (AddIDEMoveInsert).
#define IDE_ACCESS_REST		3


static const char*	gaszIDEAccess[] = { "public", "protected", "private" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDEPlaceIn(SCPPSyntaxRange* psRange, int32 iLine, int32 iColumn)
{
	return !ComesBeforeIDEPlace(iLine, iColumn, psRange->iLine, psRange->iColumn) && ComesBeforeIDEPlace(iLine, iColumn, psRange->iEndLine, psRange->iEndColumn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDEMemberType(uint8 uiKind) { return IsCPPClassKind(uiKind) || (uiKind == CPPSK_Enum) || (uiKind == CPPSK_Typedef); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMoveClass::Init(void)
{
	szKey.Init();
	szFileName.Init();
	memset(&sRange, 0, sizeof(SCPPSyntaxRange));
	bTemplate = false;
	bStruct = false;
	bChosen = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMoveClass::Kill(void)
{
	szFileName.Kill();
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMovedMember::Init(void)
{
	szKey.Init();
	szName.Init();
	szOwnName.Init();
	bFunction = false;
	bType = false;
	aszInside.Init();
	bStatic = false;
	iAccess = IDE_ACCESS_PUBLIC;
	memset(&sDeclared, 0, sizeof(SCPPSyntaxRange));
	sDeclaration.Init();
	bOutside = false;
	szOutsideFile.Init();
	memset(&sOutside, 0, sizeof(SCPPSyntaxRange));
	memset(&sOutsideName, 0, sizeof(SCPPSyntaxRange));
	sDefinition.Init();
	szWhyNot.Init();
	bChosen = false;
	bAbstract = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMovedMember::Kill(void)
{
	szWhyNot.Kill();
	sDefinition.Kill();
	szOutsideFile.Kill();
	sDeclaration.Kill();
	aszInside.Kill();
	szOwnName.Kill();
	szName.Kill();
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMemberQualifier::Init(void)
{
	szFileName.Init();
	iLine = 0;
	iColumn = 0;
	iLength = 0;
	szContainer.Init();
	psMember = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMemberQualifier::Kill(void)
{
	szContainer.Kill();
	szFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMembersMove::Init(void)
{
	bUp = true;
	bMovable = false;
	szWhyNot.Init();
	sClass.Init();
	asTargets.Init();
	uiTarget = 0;
	apsMembers.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMembersMove::Kill(void)
{
	size	i;

	for (i = 0; i < apsMembers.NumElements(); i++)
	{
		apsMembers.GetPtr(i)->Kill();
		free(apsMembers.GetPtr(i));
	}
	apsMembers.Kill();
	for (i = 0; i < asTargets.NumElements(); i++)
	{
		asTargets.Get(i)->Kill();
	}
	asTargets.Kill();
	sClass.Kill();
	szWhyNot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The column the names of a class's declarations are lined up in, by the
// line above uiAt: the column its last run of tabs ends in, where that
// is after something (a type).  0 if the line isn't such a declaration.
//
//////////////////////////////////////////////////////////////////////////
size FindIDENameColumn(const char* szText, size uiAt)
{
	size	uiLineStart;
	size	uiRunEnd;
	size	i;

	if (uiAt == 0)
	{
		return 0;
	}
	uiLineStart = FindSourceLineStart(szText, uiAt - 1);
	i = SkipSourceBlanks(szText, uiLineStart);
	if ((szText[i] == '/') || (szText[i] == '{') || (szText[i] == '}'))
	{
		return 0;
	}
	uiRunEnd = 0;
	for (; i + 1 < uiAt; i++)
	{
		if ((szText[i] == '\t') && (szText[i + 1] != '\t') && (szText[i + 1] != '\n') && (szText[i + 1] != '\r'))
		{
			uiRunEnd = i + 1;
		}
		if ((szText[i] == '(') || (szText[i] == ';') || (szText[i] == '='))
		{
			break;
		}
	}
	return (uiRunEnd > 0) ? FindIDEVisualColumn(szText, uiLineStart, uiRunEnd, IDE_TAB_WIDTH) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The start of a declaration's line, after its comment's lines, and of its
// first word.  False if there is only a comment.
//
//////////////////////////////////////////////////////////////////////////
static bool FindIDEDeclarationLine(const char* szText, size* puiLineStart, size* puiWord)
{
	size	i;

	*puiLineStart = 0;
	for (;;)
	{
		i = SkipSourceBlanks(szText, *puiLineStart);
		if ((szText[i] != '/') || (szText[i + 1] != '/'))
		{
			break;
		}
		i = FindIDELineEnd(szText, i);
		if (szText[i] == '\0')
		{
			return false;
		}
		*puiLineStart = i + 1;
	}
	*puiWord = i;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A declaration's lines (comment lines, then the declaration) with its
// name put in a column: the run of tabs before its name made to end
// there, where its name is after tabs at all and the column is far
// enough along.
//
//////////////////////////////////////////////////////////////////////////
void RealignIDEDeclaration(CChars* pszLines, size uiNameColumn)
{
	CChars		szNew;
	const char*	szText;
	size		uiLineStart;
	size		uiRunStart;
	size		uiRunEnd;
	size		uiColumn;
	size		i;

	if (uiNameColumn == 0)
	{
		return;
	}
	szText = pszLines->Text();
	if (!FindIDEDeclarationLine(szText, &uiLineStart, &i))
	{
		return;
	}
	uiRunStart = 0;
	uiRunEnd = 0;
	for (; (szText[i] != '\0') && (szText[i] != '\n') && (szText[i] != '(') && (szText[i] != ';') && (szText[i] != '='); i++)
	{
		if ((szText[i] == '\t') && (szText[i + 1] != '\t'))
		{
			uiRunEnd = i + 1;
			for (uiRunStart = i; szText[uiRunStart - 1] == '\t'; uiRunStart--)
			{
			}
		}
	}
	if (uiRunEnd == 0)
	{
		return;
	}
	uiColumn = FindIDEVisualColumn(szText, uiLineStart, uiRunStart, IDE_TAB_WIDTH);
	szNew.Init();
	szNew.AppendSubString(szText, 0, uiRunStart);
	if (uiNameColumn > uiColumn)
	{
		AppendIDETabsTo(&szNew, uiColumn, uiNameColumn, IDE_TAB_WIDTH);
	}
	else
	{
		szNew.Append('\t');
	}
	szNew.Append(&szText[uiRunEnd]);
	pszLines->Set(szNew.Text());
	szNew.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szText starts with one of the words a class keeps a column for
// before its functions' types (virtual, static); its length, or 0.
// bColumn: only where a tab follows it, as it does in such a column
// ("static int\tCount(void);", with a space, is written with no column).
//
//////////////////////////////////////////////////////////////////////////
static size FindIDEColumnWord(const char* szText, bool bColumn)
{
	if ((strncmp(szText, "virtual", 7) == 0) && ((szText[7] == '\t') || (!bColumn && (szText[7] == ' '))))
	{
		return 7;
	}
	if ((strncmp(szText, "static", 6) == 0) && ((szText[6] == '\t') || (!bColumn && (szText[6] == ' '))))
	{
		return 6;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A function's declaration (its lines, comment lines first) for a class
// that keeps a column for virtual and static before its functions' types
// ("\t\t\tvoid\tInit(void);" under "\tvirtual\tint\t\tFill(...);"): its
// type is put in the column the type of the function on the line above
// uiAt is in, after its own virtual or static if it has one.  Nothing is
// changed if either isn't a function, or the class keeps no such column.
//
//////////////////////////////////////////////////////////////////////////
void RetypeIDEDeclaration(CChars* pszLines, const char* szText, size uiAt)
{
	CChars		szNew;
	const char*	szLines;
	size		uiLineStart;
	size		uiTypeColumn;
	size		uiDeclaration;
	size		uiWord;
	size		uiType;
	size		i;

	if (uiAt == 0)
	{
		return;
	}
	uiLineStart = FindSourceLineStart(szText, uiAt - 1);
	i = SkipSourceBlanks(szText, uiLineStart);
	if ((szText[i] == '/') || (szText[i] == '{') || (szText[i] == '}'))
	{
		return;
	}
	uiWord = FindIDEColumnWord(&szText[i], true);
	for (i += uiWord; (uiWord > 0) && ((szText[i] == ' ') || (szText[i] == '\t')); i++)
	{
	}
	uiTypeColumn = FindIDEVisualColumn(szText, uiLineStart, i, IDE_TAB_WIDTH);
	for (; (i < uiAt) && (szText[i] != '(') && (szText[i] != ';'); i++)
	{
	}
	if ((uiTypeColumn <= 4) || (szText[i] != '('))
	{
		return;
	}

	//The declaration's own line, after its comment's.
	szLines = pszLines->Text();
	if (!FindIDEDeclarationLine(szLines, &uiDeclaration, &i))
	{
		return;
	}
	uiDeclaration = (FindIDEColumnWord(&szLines[i], false) > 0) ? i + FindIDEColumnWord(&szLines[i], false) : uiDeclaration;
	uiWord = FindIDEColumnWord(&szLines[i], false);
	for (uiType = i + uiWord; (uiWord > 0) && ((szLines[uiType] == ' ') || (szLines[uiType] == '\t')); uiType++)
	{
	}
	for (i = uiType; (szLines[i] != '\0') && (szLines[i] != '\n') && (szLines[i] != '(') && (szLines[i] != ';'); i++)
	{
	}
	if (szLines[i] != '(')
	{
		return;
	}

	//To the end of its virtual or static, or of the lines before it; then tabs to the column.
	i = FindSourceLineStart(szLines, uiDeclaration);
	szNew.Init();
	szNew.AppendSubString(szLines, 0, uiDeclaration);
	AppendIDETabsTo(&szNew, FindIDEVisualColumn(szLines, i, uiDeclaration, IDE_TAB_WIDTH), uiTypeColumn, IDE_TAB_WIDTH);
	szNew.Append(&szLines[uiType]);
	pszLines->Set(szNew.Text());
	szNew.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Text to go into a file at a place, gathered: what goes to one place (in
// a class, with one access) is one insertion, szBefore written before the
// first of it.
//
//////////////////////////////////////////////////////////////////////////
struct SIDEMoveInsert
{
	CChars	szFileName;
	size	uiAt;
	int32	iAccess;
	CChars	szText;
};


typedef CArrayTemplate<SIDEMoveInsert>	CArrayIDEMoveInserts;


static CChars* AddIDEMoveInsert(CArrayIDEMoveInserts* pasInserts, const char* szFileName, size uiAt, int32 iAccess, const char* szBefore)
{
	SIDEMoveInsert*	psInsert;
	size			i;

	for (i = 0; i < pasInserts->NumElements(); i++)
	{
		psInsert = pasInserts->Get(i);
		if ((psInsert->uiAt == uiAt) && (psInsert->iAccess == iAccess) && (StringInsensitiveCompare(psInsert->szFileName.Text(), szFileName) == 0))
		{
			return &psInsert->szText;
		}
	}
	psInsert = pasInserts->Add();
	psInsert->szFileName.Init(szFileName);
	psInsert->uiAt = uiAt;
	psInsert->iAccess = iAccess;
	psInsert->szText.Init(szBefore);
	return &psInsert->szText;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcUnits.Init(pcContent);
	mcChecked.Init(pcContent, true);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpDialog);
	U_Unknown(CIDERefactorUnits, mcUnits);
	U_Unknown(CIDERefactorUnits, mcChecked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::Free(void)
{
	mcChecked.Kill();
	mcUnits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ gives neither a key.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("Refactor.PullMembersUp", "Pull Members Up...", "", Ptr<CImageCel>(), this, &CIDEMoveMembers::ShowQueuedPullUp)->SetEnabledCheck(this, &CIDEMoveMembers::CanMove);
	pCommands->AddPosted("Refactor.PushMembersDown", "Push Members Down...", "", Ptr<CImageCel>(), this, &CIDEMoveMembers::ShowQueuedPushDown)->SetEnabledCheck(this, &CIDEMoveMembers::CanMove);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::AddEditorItems(Ptr<CMenuContainer> pRefactor)
{
	mpcContent->AddMenuCommands(pRefactor, "Refactor.PullMembersUp", "Refactor.PushMembersDown", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Show Context Actions: a class, or a member where it is declared, with
// a class to pull members up to or to push them down to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::AddContextActions(SIDECaretContext* psContext)
{
	if (!psContext->szClassKey.Empty() && (psContext->uiBases > 0))
	{
		psContext->Offer("Refactor.PullMembersUp");
	}
	if (!psContext->szClassKey.Empty() && (psContext->uiDerived > 0))
	{
		psContext->Offer("Refactor.PushMembersDown");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::CanMove(void)
{
	return IsSymbolAtCaret();
}


//////////////////////////////////////////////////////////////////////////
//
// Pull Members Up's and Push Members Down's commands, posted (see
// AddCommands): the dialog is shown at the next tick, once a menu's popup
// has gone.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::ShowQueuedPullUp(void) { ShowMove(true); }
void CIDEMoveMembers::ShowQueuedPushDown(void) { ShowMove(false); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIDERefactorUnit* CIDEMoveMembers::GetUnit(const char* szFileName) { return mcUnits.Get(szFileName); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::KillUnits(void)
{
	mcUnits.Clear();
	mcChecked.Clear();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member is named at psLocation through an object of one of
// paszClasses: "cDrum.Seal()", "pcDrum->Seal()" where the object is a
// CDrum, by the type the compiler gives the object.  False if it is
// named some other way, or the type can't be had.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::IsUsedThrough(SIDELocation* psLocation, CArrayChars* paszClasses)
{
	CIDERefactorUnit*				pcUnit;
	CCPPSyntaxMemberExpression*		pcMember;
	SCPP65Type*						psType;
	CChars							szType;
	bool							bThrough;

	pcUnit = mcChecked.Get(psLocation->szFileName.Text());
	pcMember = pcUnit ? (CCPPSyntaxMemberExpression*)pcUnit->FindAncestor(pcUnit->FindNodeAt(psLocation->iLine, psLocation->iColumn), CPPS_MemberExpression) : NULL;
	psType = (pcMember && pcMember->mpcObject) ? pcUnit->GetPass()->GetType(pcMember->mpcObject) : NULL;
	if (psType && pcMember->mbArrow && psType->IsPointer())
	{
		psType = psType->psBase;
	}
	if (!psType)
	{
		return false;
	}
	szType.Init();
	bThrough = pcUnit->GetPass()->AppendType(psType->Unqualified(), &szType);
	szType.Replace("&", "");
	szType.StripWhitespace();
	bThrough = bThrough && paszClasses->Contains(szType.Text());
	szType.Kill();
	return bThrough;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the class szKey is defined, in a file of the solution.  False if
// it isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::ReadClass(const char* szKey, SIDEMoveClass* psDest)
{
	CIDECodeModel*		pcModel;
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	CIDERefactorUnit*	pcUnit;
	CCPPSyntax*			pcClass;
	int32				iFirst;
	int32				iLast;
	size				i;
	uint8				uiKind;
	bool				bFound;

	pcModel = mpcContent->GetCodeModel();
	asLocations.Init();
	bFound = false;
	if (pcModel->GetSymbolLocations(szKey, &asLocations, &uiKind) && (IsCPPClassKind(uiKind)))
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
			if (pcClass && pcUnit->GetRange(pcClass, &psDest->sRange) &&
				pcUnit->FindTokensIn(psDest->sRange.iLine, psDest->sRange.iColumn, psDest->sRange.iEndLine, psDest->sRange.iEndColumn, &iFirst, &iLast))
			{
				psDest->szKey.Set(szKey);
				psDest->szFileName.Set(psLocation->szFileName);
				psDest->bTemplate = (uiKind == CPPSK_ClassTemplate);
				psDest->bStruct = pcUnit->IsToken(iFirst, "struct");
				bFound = true;
			}
		}
	}
	KillIDELocations(&asLocations);
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// A class's access parts, by its tokens.  The access in force at the
// token iAtToken (*piAccessAt, if asked); the token that ends the last
// part with iAccess (the next part's public, or the closing brace; -1 if
// the class has no such part); and its closing brace's token.  False if
// the class's tokens can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::ScanClass(SIDEMoveClass* psClass, int32 iAtToken, int32 iAccess, int32* piAccessAt, int32* piBoundaryToken, int32* piCloseToken)
{
	CIDERefactorUnit*	pcUnit;
	int32				iFirst;
	int32				iLast;
	int32				iOpen;
	int32				iClose;
	int32				iBoundary;
	int32				iCurrent;
	int32				iPartStart;
	int32				iDepth;
	int32				i;
	int32				j;

	pcUnit = mcUnits.Get(psClass->szFileName.Text());
	if (!pcUnit || !pcUnit->FindTokensIn(psClass->sRange.iLine, psClass->sRange.iColumn, psClass->sRange.iEndLine, psClass->sRange.iEndColumn, &iFirst, &iLast))
	{
		return false;
	}
	for (iOpen = iFirst; (iOpen <= iLast) && !pcUnit->IsToken(iOpen, "{"); iOpen++)
	{
	}
	iCurrent = psClass->bStruct ? IDE_ACCESS_PUBLIC : IDE_ACCESS_PRIVATE;
	iPartStart = iOpen + 1;
	iBoundary = -1;
	iClose = iLast;
	iDepth = 1;
	for (i = iOpen + 1; i <= iLast; i++)
	{
		if (piAccessAt && (i == iAtToken))
		{
			*piAccessAt = iCurrent;
		}
		if (pcUnit->IsToken(i, "{"))
		{
			iDepth++;
		}
		else if (pcUnit->IsToken(i, "}"))
		{
			iDepth--;
			if (iDepth == 0)
			{
				iClose = i;
				break;
			}
		}
		else if ((iDepth == 1) && pcUnit->IsToken(i + 1, ":"))
		{
			for (j = 0; j < 3; j++)
			{
				if (pcUnit->IsToken(i, gaszIDEAccess[j]))
				{
					//A part with nothing in it (a class's private part before its first public:) isn't one.
					if ((iCurrent == iAccess) && (i > iPartStart))
					{
						iBoundary = i;
					}
					iCurrent = j;
					iPartStart = i + 2;
				}
			}
		}
	}
	if ((iCurrent == iAccess) && ((iClose > iPartStart) || (iPartStart > iOpen + 1)))
	{
		iBoundary = iClose;
	}
	if (piBoundaryToken)
	{
		*piBoundaryToken = iBoundary;
	}
	if (piCloseToken)
	{
		*piCloseToken = iClose;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a member with iAccess goes in a class: the end of the last part
// of the class with that access, above the blank lines that end it.  If
// the class has no such part, above its closing brace, and *pszBefore is
// the "public:" line to write first.  szText is the class's file's text
// and *puiAt is in it.  False if the class can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::FindInsertPlace(SIDEMoveClass* psClass, const char* szText, int32 iAccess, size* puiAt, CChars* pszBefore, bool bLastPart, CChars* pszAfter)
{
	CIDERefactorUnit*	pcUnit;
	CChars				szPrefix;
	CChars				szSuffix;
	SCPPSyntaxRange		sRange;
	int32				iBoundary;
	int32				iClose;
	size				uiAt;
	size				uiPrevious;
	size				i;
	bool				bBlank;

	pcUnit = mcUnits.Get(psClass->szFileName.Text());
	if (!pcUnit || !ScanClass(psClass, -1, iAccess, NULL, &iBoundary, &iClose))
	{
		return false;
	}
	if (bLastPart && (iBoundary != iClose))
	{
		//Only the class's last part will do (a function's, after the parts its fields and public functions are in):
		//a new part is made.
		iBoundary = -1;
	}
	if (!pcUnit->GetTokensRange((iBoundary >= 0) ? iBoundary : iClose, (iBoundary >= 0) ? iBoundary : iClose, &sRange))
	{
		return false;
	}

	//Before the token, on a line of its own: where code shares the token's line (class C {};), the line is broken
	//there, not the lines put before all of it.
	szPrefix.Init();
	szSuffix.Init();
	uiAt = FindIDELineBefore(szText, FindIDETextOffset(szText, sRange.iLine, sRange.iColumn), &szPrefix, &szSuffix);
	if (pszAfter)
	{
		pszAfter->Append(szSuffix);
	}
	if (!szPrefix.Empty())
	{
		pszBefore->Append(szPrefix);
		if (iBoundary < 0)
		{
			pszBefore->Append(szSuffix)->Append(gaszIDEAccess[iAccess])->Append(":\n");
		}
	}
	else if (iBoundary < 0)
	{
		pszBefore->Append('\n');
		pszBefore->AppendSubString(szText, uiAt, FindIDETextOffset(szText, sRange.iLine, sRange.iColumn));
		pszBefore->Append(gaszIDEAccess[iAccess]);
		pszBefore->Append(":\n");
	}
	else
	{
		while (uiAt > 0)
		{
			uiPrevious = FindSourceLineStart(szText, uiAt - 1);
			bBlank = true;
			for (i = uiPrevious; i < uiAt; i++)
			{
				bBlank = bBlank && IsWhitespace(szText[i]);
			}
			if (!bBlank)
			{
				break;
			}
			uiAt = uiPrevious;
		}
	}
	szSuffix.Kill();
	szPrefix.Kill();
	*puiAt = uiAt;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A member's declaration names what its class's file must have declared
// above the class.  A class of the solution's that the file declares
// only below it (one that derives from it, say) is declared above it too
// ("class CDeepVat;"): with the declarations already there, or on its
// own above the class, its template<...> and its comment.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::AddForwardDeclarations(SIDEMoveClass* psClass, const char* szText, const char* szDeclaration, CIDEFileEdits* pcEdits)
{
	CIDECodeModel*		pcModel;
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	CChars				szWord;
	CChars				szOwnName;
	CChars				szNote;
	CChars				szForward;
	const char*			szFrom;
	const char*			szEnd;
	size				uiLine;
	size				uiPrevious;
	size				uiName;
	size				uiAt;
	size				i;
	uint8				uiKind;
	bool				bAbove;
	bool				bBelow;
	bool				bElsewhere;
	bool				bStruct;
	bool				bDeclarations;

	pcModel = mpcContent->GetCodeModel();
	szOwnName.Init();
	GetIDESymbolName(psClass->szKey.Text(), &szOwnName);
	for (szFrom = szDeclaration; *szFrom != '\0'; szFrom = szEnd)
	{
		szEnd = szFrom + 1;
		if (!IsAsciiNameCharacter(*szFrom))
		{
			continue;
		}
		for (; IsAsciiNameCharacter(*szEnd); szEnd++)
		{
		}
		if (((*szFrom >= '0') && (*szFrom <= '9')) || ((szFrom - szDeclaration >= 2) && (szFrom[-1] == ':') && (szFrom[-2] == ':')))
		{
			continue;
		}
		szWord.Init();
		szWord.AppendSubString(szDeclaration, (size)(szFrom - szDeclaration), (size)(szEnd - szDeclaration));
		asLocations.Init();
		if (!szWord.Equals(szOwnName.Text()) && pcModel->GetSymbolLocations(szWord.Text(), &asLocations, &uiKind) && (uiKind == CPPSK_Class))
		{
			bAbove = false;
			bBelow = false;
			bElsewhere = false;
			bStruct = false;
			for (i = 0; i < asLocations.NumElements(); i++)
			{
				psLocation = asLocations.Get(i);
				if (psLocation->uiRole == CPPIR_Reference)
				{
					continue;
				}
				if (StringInsensitiveCompare(psLocation->szFileName.Text(), psClass->szFileName.Text()) != 0)
				{
					bElsewhere = true;
				}
				else if (psLocation->iLine < psClass->sRange.iLine)
				{
					bAbove = true;
				}
				else if (!bBelow)
				{
					//Declared as it is where it is: "struct SLevel".
					uiName = FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn);
					uiName = SkipIDEBlanksBack(szText, uiName);
					bStruct = (uiName >= 6) && (memcmp(&szText[uiName - 6], "struct", 6) == 0);
					bBelow = true;
				}
			}
			szNote.Init("forward ");
			szNote.Append(psClass->szFileName)->Append(' ')->Append(szWord);
			if (bBelow && !bAbove && !bElsewhere && pcEdits->NoteOnce(szNote.Text()))
			{
				//Above the class: its line, and the template<...> and the comment's lines over it.
				uiLine = FindIDETextOffset(szText, psClass->sRange.iLine, 0);
				while (uiLine > 0)
				{
					uiPrevious = FindSourceLineStart(szText, uiLine - 1);
					uiAt = SkipSourceBlanks(szText, uiPrevious);
					if ((strncmp(&szText[uiAt], "//", 2) != 0) && (strncmp(&szText[uiAt], "template", 8) != 0))
					{
						break;
					}
					uiLine = uiPrevious;
				}

				//The line with something on it above that: another such declaration, and this one goes under it.
				for (uiAt = uiLine; (uiAt > 0) && IsWhitespace(szText[uiAt - 1]); uiAt--)
				{
				}
				uiPrevious = FindSourceLineStart(szText, uiAt);
				bDeclarations = (uiAt > uiPrevious) && (szText[uiAt - 1] == ';') && ((strncmp(&szText[uiPrevious], "class ", 6) == 0) || (strncmp(&szText[uiPrevious], "struct ", 7) == 0)) &&
								(memchr(&szText[uiPrevious], '{', uiAt - uiPrevious) == NULL) && (memchr(&szText[uiPrevious], ':', uiAt - uiPrevious) == NULL);
				szForward.Init(bStruct ? "struct " : "class ");
				szForward.Append(szWord)->Append(";\n");
				if (bDeclarations)
				{
					uiLine = FindIDELineEnd(szText, uiAt);
					uiLine += (szText[uiLine] == '\n') ? 1 : 0;
				}
				else
				{
					szForward.Append("\n\n");
				}
				pcEdits->GetEdits(psClass->szFileName.Text())->Insert(uiLine, szForward.Text());
				szForward.Kill();
			}
			szNote.Kill();
		}
		KillIDELocations(&asLocations);
		szWord.Kill();
	}
	szOwnName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a field goes in a class that has fields: after the last one it
// declares (*puiAt, the end of that field's line), of any access, or of
// iAccess (IDE_ACCESS_) if it isn't -1.  False if it has none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::FindLastFieldPlace(SIDEMoveClass* psClass, const char* szText, int32 iAccess, size* puiAt)
{
	CIDECodeModel*		pcModel;
	CArrayIDEFileRanges	asRanges;
	CArrayIDELocations	asLocations;
	CArrayChars			aszKeys;
	CChars				szScope;
	size				uiAt;
	size				i;
	size				j;
	int32				iLastLine;
	int32				iLastColumn;
	uint8				uiKind;

	pcModel = mpcContent->GetCodeModel();
	asRanges.Init();
	asRanges.Add()->Init(psClass->szFileName.Text(), psClass->sRange.iLine, psClass->sRange.iColumn, psClass->sRange.iEndLine, psClass->sRange.iEndColumn);
	aszKeys.Init();
	pcModel->FindSymbolsDeclaredIn(&asRanges, &aszKeys);
	iLastLine = -1;
	iLastColumn = 0;
	for (i = 0; i < aszKeys.NumElements(); i++)
	{
		szScope.Init();
		GetIDESymbolScope(aszKeys.GetText(i), &szScope);
		asLocations.Init();
		if (szScope.Equals(psClass->szKey.Text()) && pcModel->GetSymbolLocations(aszKeys.GetText(i), &asLocations, &uiKind) && (uiKind == CPPSK_Field) &&
			((iAccess < 0) || (FindMemberAccess(aszKeys.GetText(i)) == iAccess)))
		{
			for (j = 0; j < asLocations.NumElements(); j++)
			{
				if ((asLocations.Get(j)->uiRole != CPPIR_Reference) && (asLocations.Get(j)->iLine > iLastLine) && (asLocations.Get(j)->iLine >= psClass->sRange.iLine) &&
					(asLocations.Get(j)->iLine <= psClass->sRange.iEndLine) && (StringInsensitiveCompare(asLocations.Get(j)->szFileName.Text(), psClass->szFileName.Text()) == 0))
				{
					iLastLine = asLocations.Get(j)->iLine;
					iLastColumn = asLocations.Get(j)->iColumn;
				}
			}
		}
		KillIDELocations(&asLocations);
		szScope.Kill();
	}
	aszKeys.Kill();
	KillIDEFileRanges(&asRanges);
	if (iLastLine < 0)
	{
		return false;
	}
	for (uiAt = FindIDETextOffset(szText, iLastLine, iLastColumn); (szText[uiAt] != '\0') && (szText[uiAt] != ';'); uiAt++)
	{
	}
	*puiAt = FindIDENextLine(szText, uiAt);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A member's declaration (its line, "\tint\tmiCount;\n") added to a
// class: at the end of its part with iAccess (IDE_ACCESS_), or, for -1,
// where its fields go: after the last field it has, or, if it has none,
// at the end of its protected part (a struct's public).  It is lined up
// with the declaration above it, as an edit of the class's file.
// Introduce Field adds its field so.  False if the class isn't defined in
// the solution.  bLastPart: only the class's last part will do, and one
// is made if that hasn't iAccess (a function's own part, after the parts
// its fields and its public functions are in).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::AddMember(const char* szClassKey, int32 iAccess, const char* szDeclaration, CIDEFileEdits* pcEdits, bool bLastPart)
{
	SIDEMoveClass		sClass;
	CArrayChars			aszLines;
	CChars				szBefore;
	CChars				szAfter;
	CChars				szLine;
	const char*			szText;
	size				uiAt;
	size				i;
	bool				bField;
	bool				bResult;

	sClass.Init();
	szBefore.Init();
	szAfter.Init();
	bResult = ReadClass(szClassKey, &sClass);
	szText = bResult ? pcEdits->GetText(sClass.szFileName.Text()) : NULL;
	bField = false;
	if (szText && (iAccess < 0))
	{
		//After the class's last field.
		bField = FindLastFieldPlace(&sClass, szText, -1, &uiAt);
		iAccess = sClass.bStruct ? IDE_ACCESS_PUBLIC : IDE_ACCESS_PROTECTED;
	}
	bResult = szText && (bField || FindInsertPlace(&sClass, szText, iAccess, &uiAt, &szBefore, bLastPart, &szAfter));
	if (bResult)
	{
		//Each of its lines (it may be several declarations) lined up with the declaration above where it goes.
		aszLines.Init();
		szLine.Init(szDeclaration);
		szLine.Split(&aszLines, '\n');
		szLine.Kill();
		for (i = 0; i < aszLines.NumElements(); i++)
		{
			if (!aszLines.Get(i)->Empty())
			{
				szLine.Init(aszLines.GetText(i));
				szLine.Append('\n');
				RetypeIDEDeclaration(&szLine, szText, uiAt);
				RealignIDEDeclaration(&szLine, FindIDENameColumn(szText, uiAt));
				szBefore.Append(szLine);
				szLine.Kill();
			}
		}
		aszLines.Kill();
		szBefore.Append(szAfter);
		pcEdits->GetEdits(sClass.szFileName.Text())->Insert(uiAt, szBefore.Text());
		AddForwardDeclarations(&sClass, szText, szDeclaration, pcEdits);
	}
	szAfter.Kill();
	szBefore.Kill();
	sClass.Kill();
	KillUnits();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The access a class gives one of its members (IDE_ACCESS_), by where the
// class declares it; public if the class or the member isn't found (so
// nothing is said against it).
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEMoveMembers::FindMemberAccess(const char* szMemberKey)
{
	CIDECodeModel*		pcModel;
	CArrayIDELocations	asLocations;
	SIDEMoveClass		sClass;
	SIDELocation*		psLocation;
	CIDERefactorUnit*	pcUnit;
	CChars				szScope;
	size				i;
	int32				iAccess;
	uint8				uiKind;

	pcModel = mpcContent->GetCodeModel();
	iAccess = IDE_ACCESS_PUBLIC;
	szScope.Init();
	GetIDESymbolScope(szMemberKey, &szScope);
	sClass.Init();
	asLocations.Init();
	if (!szScope.Empty() && ReadClass(szScope.Text(), &sClass) && pcModel->GetSymbolLocations(szMemberKey, &asLocations, &uiKind))
	{
		pcUnit = mcUnits.Get(sClass.szFileName.Text());
		for (i = 0; pcUnit && (i < asLocations.NumElements()); i++)
		{
			psLocation = asLocations.Get(i);
			if ((psLocation->uiRole != CPPIR_Reference) && (StringInsensitiveCompare(psLocation->szFileName.Text(), sClass.szFileName.Text()) == 0) &&
				(psLocation->iLine >= sClass.sRange.iLine) && (psLocation->iLine <= sClass.sRange.iEndLine))
			{
				ScanClass(&sClass, pcUnit->FindTokenAt(psLocation->iLine, psLocation->iColumn), -1, &iAccess, NULL, NULL);
				break;
			}
		}
	}
	KillIDELocations(&asLocations);
	sClass.Kill();
	szScope.Kill();
	KillUnits();
	return iAccess;
}


//////////////////////////////////////////////////////////////////////////
//
// The access the class szClassKey has its base class szBaseKey's members
// with (IDE_ACCESS_), however far up it is: the least any class on the way
// inherits with.  Public if it can't be read (so nothing is said against
// it).
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEMoveMembers::FindBaseAccess(const char* szClassKey, const char* szBaseKey)
{
	CIDECodeModel*				pcModel;
	SIDEMoveClass				sClass;
	CIDERefactorUnit*			pcUnit;
	CCPPSyntaxClassSpecifier*	pcClass;
	CCPPSyntaxBaseSpecifier*	pcBase;
	CArrayChars					aszClasses;
	CArrayChars					aszBases;
	SCPPSyntaxRange				sRange;
	CChars						szKey;
	size						i;
	size						j;
	int32						iAccess;
	int32						iInherited;
	uint8						uiKind;

	pcModel = mpcContent->GetCodeModel();
	iAccess = IDE_ACCESS_PUBLIC;
	aszClasses.Init();
	aszClasses.Add(szClassKey);
	pcModel->FindClassBases(szClassKey, true, &aszClasses);
	for (i = 0; i < aszClasses.NumElements(); i++)
	{
		sClass.Init();
		pcUnit = ReadClass(aszClasses.GetText(i), &sClass) ? mcUnits.Get(sClass.szFileName.Text()) : NULL;
		pcClass = pcUnit ? (CCPPSyntaxClassSpecifier*)pcUnit->FindAncestor(pcUnit->FindNodeAt(sClass.sRange.iLine, sClass.sRange.iColumn), CPPS_ClassSpecifier) : NULL;
		for (j = 0; pcClass && (j < pcClass->macpBases.NumElements()); j++)
		{
			pcBase = (CCPPSyntaxBaseSpecifier*)pcClass->macpBases.GetPtr(j);
			szKey.Init();
			if (pcBase->mpcName && pcBase->mpcName->GetLast() && pcUnit->GetTokensRange(pcBase->mpcName->GetLast()->miFirstToken, pcBase->mpcName->GetLast()->miFirstToken, &sRange) &&
				pcModel->GetSymbolAt(sClass.szFileName.Text(), sRange.iLine, sRange.iColumn, &szKey, &uiKind))
			{
				aszBases.Init();
				aszBases.Add(szKey.Text());
				pcModel->FindClassBases(szKey.Text(), true, &aszBases);
				if (aszBases.Contains(szBaseKey))
				{
					iInherited = (pcBase->meAccess == CPPA_Private) ? IDE_ACCESS_PRIVATE : ((pcBase->meAccess == CPPA_Protected) ? IDE_ACCESS_PROTECTED : IDE_ACCESS_PUBLIC);
					if ((pcBase->meAccess == CPPA_None) && !sClass.bStruct)
					{
						iInherited = IDE_ACCESS_PRIVATE;
					}
					iAccess = (iInherited > iAccess) ? iInherited : iAccess;
				}
				aszBases.Kill();
			}
			szKey.Kill();
		}
		sClass.Kill();
	}
	aszClasses.Kill();
	KillUnits();
	return iAccess;
}


//////////////////////////////////////////////////////////////////////////
//
// A member of the move's class, read from where the class declares it
// and where it is defined outside the class.  False if szKey isn't a
// function or a field of it that can be moved at all (a constructor, the
// destructor).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::ReadMember(SIDEMembersMove* psMove, const char* szKey, SIDEMovedMember* psDest)
{
	CIDECodeModel*			pcModel;
	CArrayIDELocations		asLocations;
	SIDELocation*			psLocation;
	CIDERefactorUnit*		pcUnit;
	CCPPSyntaxDeclarator*	pcDeclarator;
	CCPPSyntax*				pcOuter;
	CChars					szClassName;
	const char*				szWhyNot;
	int32					iFirst;
	int32					iLast;
	size					i;
	uint8					uiKind;
	bool					bInClass;
	bool					bDeclared;

	pcModel = mpcContent->GetCodeModel();
	asLocations.Init();
	if (!pcModel->GetSymbolLocations(szKey, &asLocations, &uiKind) || (!IsCPPFunctionKind(uiKind) && !IsIDEMemberType(uiKind) && (uiKind != CPPSK_Field) && (uiKind != CPPSK_Variable)))
	{
		KillIDELocations(&asLocations);
		return false;
	}
	psDest->szKey.Set(szKey);
	psDest->szName.Set(&szKey[psMove->sClass.szKey.Length() + 2]);
	psDest->szOwnName.Clear();
	GetIDESymbolName(szKey, &psDest->szOwnName);
	psDest->bFunction = IsCPPFunctionKind(uiKind);
	psDest->bType = IsIDEMemberType(uiKind);
	szClassName.Init();
	GetIDESymbolName(psMove->sClass.szKey.Text(), &szClassName);
	if (psDest->szOwnName.Equals(szClassName.Text()) || psDest->szOwnName.StartsWith("~"))
	{
		szClassName.Kill();
		KillIDELocations(&asLocations);
		return false;
	}
	szClassName.Kill();

	bDeclared = false;
	for (i = 0; i < asLocations.NumElements(); i++)
	{
		psLocation = asLocations.Get(i);
		if (psLocation->uiRole == CPPIR_Reference)
		{
			continue;
		}
		bInClass = (StringInsensitiveCompare(psLocation->szFileName.Text(), psMove->sClass.szFileName.Text()) == 0) &&
				   (psLocation->iLine >= psMove->sClass.sRange.iLine) && (psLocation->iLine <= psMove->sClass.sRange.iEndLine);
		if ((bInClass && bDeclared) || (!bInClass && (psDest->bOutside || (psLocation->uiRole != CPPIR_Definition))))
		{
			continue;
		}
		pcUnit = mcUnits.Get(psLocation->szFileName.Text());
		if (!pcUnit)
		{
			psDest->szWhyNot.Set("a file it is declared in couldn't be parsed");
			continue;
		}
		szWhyNot = NULL;
		if (psDest->bFunction)
		{
			if (!mpcContent->GetSignatures()->ReadSite(pcUnit, psLocation, szKey, bInClass ? &psDest->sDeclaration : &psDest->sDefinition, &szWhyNot))
			{
				psDest->szWhyNot.Set(szWhyNot);
				continue;
			}
			if (bInClass)
			{
				psDest->sDeclared = psDest->sDeclaration.sAll;
			}
			else
			{
				psDest->sOutside = psDest->sDefinition.sAll;
				psDest->sOutsideName = psDest->sDefinition.sName;
			}
		}
		else if (psDest->bType)
		{
			if (!bInClass || !ReadType(psMove, pcUnit, psLocation, uiKind, psDest))
			{
				psDest->szWhyNot.Set(bInClass ? "its declaration can't be read" : "it is defined outside the class");
				continue;
			}
		}
		else
		{
			pcDeclarator = pcUnit->FindOutermostDeclarator(pcUnit->FindNodeAt(psLocation->iLine, psLocation->iColumn));
			pcOuter = pcUnit->FindDeclarationOf(pcDeclarator);
			if (!pcOuter || !pcDeclarator->GetName() || !pcUnit->GetRange(pcOuter, bInClass ? &psDest->sDeclared : &psDest->sOutside) ||
				(!bInClass && !pcUnit->GetRange(pcDeclarator->GetName(), &psDest->sOutsideName)))
			{
				psDest->szWhyNot.Set("a declaration of it is made by a macro");
				continue;
			}
		}
		if (bInClass)
		{
			bDeclared = true;
			psDest->bStatic = pcUnit->FindTokensIn(psDest->sDeclared.iLine, psDest->sDeclared.iColumn, psDest->sDeclared.iEndLine, psDest->sDeclared.iEndColumn, &iFirst, &iLast) && pcUnit->IsToken(iFirst, "static");
			ScanClass(&psMove->sClass, pcUnit->FindTokenAt(psLocation->iLine, psLocation->iColumn), -1, &psDest->iAccess, NULL, NULL);
		}
		else
		{
			psDest->bOutside = true;
			psDest->szOutsideFile.Set(psLocation->szFileName);
		}
	}
	KillIDELocations(&asLocations);
	if (!bDeclared && psDest->szWhyNot.Empty())
	{
		psDest->szWhyNot.Set("its declaration in the class wasn't found");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A type the class declares at psLocation: all of its declaration, and
// what is declared in it.  One that has something defined outside the
// class (a function of a nested class's) can't be moved.  False if its
// declaration can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::ReadType(SIDEMembersMove* psMove, CIDERefactorUnit* pcUnit, SIDELocation* psLocation, uint8 uiKind, SIDEMovedMember* psDest)
{
	CIDECodeModel*		pcModel;
	CArrayIDEFileRanges	asRanges;
	CArrayIDELocations	asLocations;
	CArrayChars			aszKeys;
	CCPPSyntax*			pcNode;
	CCPPSyntax*			pcType;
	size				i;
	size				j;
	uint8				uiInside;

	pcNode = pcUnit->FindNodeAt(psLocation->iLine, psLocation->iColumn);
	if (uiKind == CPPSK_Typedef)
	{
		pcType = pcNode ? pcUnit->FindDeclarationOf(pcUnit->FindOutermostDeclarator(pcNode)) : NULL;
		pcType = (pcNode && !pcType) ? pcUnit->FindAncestor(pcNode, CPPS_AliasDeclaration) : pcType;
	}
	else
	{
		pcType = pcNode ? pcUnit->FindAncestor(pcNode, (uiKind == CPPSK_Enum) ? CPPS_EnumSpecifier : CPPS_ClassSpecifier) : NULL;
		pcType = pcType ? pcUnit->FindAncestor(pcType, CPPS_SimpleDeclaration) : NULL;
	}
	if (pcType && pcType->mpcParent && (pcType->mpcParent->GetKind() == CPPS_TemplateDeclaration))
	{
		pcType = pcType->mpcParent;
	}
	if (!pcType || !pcUnit->GetRange(pcType, &psDest->sDeclared) || !IsIDEPlaceIn(&psMove->sClass.sRange, psDest->sDeclared.iLine, psDest->sDeclared.iColumn) ||
		((psDest->sDeclared.iLine == psMove->sClass.sRange.iLine) && (psDest->sDeclared.iColumn == psMove->sClass.sRange.iColumn)))
	{
		return false;
	}

	pcModel = mpcContent->GetCodeModel();
	asRanges.Init();
	asRanges.Add()->Init(psLocation->szFileName.Text(), psDest->sDeclared.iLine, psDest->sDeclared.iColumn, psDest->sDeclared.iEndLine, psDest->sDeclared.iEndColumn);
	aszKeys.Init();
	pcModel->FindSymbolsDeclaredIn(&asRanges, &aszKeys);
	KillIDEFileRanges(&asRanges);
	for (i = 0; i < aszKeys.NumElements(); i++)
	{
		if (aszKeys.Get(i)->Equals(psDest->szKey.Text()) || aszKeys.Get(i)->StartsWith("@") || !aszKeys.Get(i)->StartsWith(psMove->sClass.szKey.Text()))
		{
			continue;
		}
		psDest->aszInside.Add(aszKeys.GetText(i));
		asLocations.Init();
		pcModel->GetSymbolLocations(aszKeys.GetText(i), &asLocations, &uiInside);
		for (j = 0; j < asLocations.NumElements(); j++)
		{
			if ((asLocations.Get(j)->uiRole == CPPIR_Definition) && ((StringInsensitiveCompare(asLocations.Get(j)->szFileName.Text(), psLocation->szFileName.Text()) != 0) || !IsIDEPlaceIn(&psDest->sDeclared, asLocations.Get(j)->iLine, asLocations.Get(j)->iColumn)))
			{
				psDest->szWhyNot.Clear();
				GetIDEScopedName(aszKeys.GetText(i), &psDest->szWhyNot);
				psDest->szWhyNot.Append(" is defined outside it");
			}
		}
		KillIDELocations(&asLocations);
	}
	aszKeys.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Two moved members by where they are declared (pvLeft and pvRight point
// at their pointers).
//
//////////////////////////////////////////////////////////////////////////
static int CompareIDEMovedMembers(const void* pvLeft, const void* pvRight)
{
	SCPPSyntaxRange*	psLeft;
	SCPPSyntaxRange*	psRight;

	psLeft = &(*(SIDEMovedMember**)pvLeft)->sDeclared;
	psRight = &(*(SIDEMovedMember**)pvRight)->sDeclared;
	if (ComesBeforeIDEPlace(psLeft->iLine, psLeft->iColumn, psRight->iLine, psRight->iColumn))
	{
		return -1;
	}
	return ComesBeforeIDEPlace(psRight->iLine, psRight->iColumn, psLeft->iLine, psLeft->iColumn) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The class's members, in the order it declares them (a stable sort, so
// those declared together keep the index's order); the one named at
// the caret is chosen.  Those one declaration declares together
// ("int x, y;") can't be moved apart.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::ReadMembers(SIDEMembersMove* psMove, const char* szCaretKey)
{
	CIDECodeModel*			pcModel;
	CArrayIDEFileRanges		asRanges;
	CArrayChars				aszKeys;
	SIDEMovedMember*		psMember;
	SIDEMovedMember*		psOther;
	size					i;
	size					j;

	pcModel = mpcContent->GetCodeModel();
	asRanges.Init();
	asRanges.Add()->Init(psMove->sClass.szFileName.Text(), psMove->sClass.sRange.iLine, psMove->sClass.sRange.iColumn, psMove->sClass.sRange.iEndLine, psMove->sClass.sRange.iEndColumn);
	aszKeys.Init();
	pcModel->FindMembersOf(psMove->sClass.szKey.Text(), &asRanges, &aszKeys);
	for (i = 0; i < aszKeys.NumElements(); i++)
	{
		psMember = NewMalloc<SIDEMovedMember>();
		psMember->Init();
		if (ReadMember(psMove, aszKeys.GetText(i), psMember))
		{
			psMember->bChosen = psMember->szKey.Equals(szCaretKey);
			psMove->apsMembers.Add(psMember);
		}
		else
		{
			psMember->Kill();
			free(psMember);
		}
	}
	aszKeys.Kill();
	KillIDEFileRanges(&asRanges);
	psMove->apsMembers.TimSort(&CompareIDEMovedMembers);

	for (i = 0; i < psMove->apsMembers.NumElements(); i++)
	{
		psMember = psMove->apsMembers.GetPtr(i);
		for (j = 0; j < psMove->apsMembers.NumElements(); j++)
		{
			psOther = psMove->apsMembers.GetPtr(j);
			if ((i != j) && psMember->szWhyNot.Empty() && (memcmp(&psMember->sDeclared, &psOther->sDeclared, sizeof(SCPPSyntaxRange)) == 0))
			{
				psMember->szWhyNot.Set("it is declared with ");
				psMember->szWhyNot.Append(psOther->szName);
				psMember->szWhyNot.Append(" in one declaration");
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What Pull Members Up (bUp) or Push Members Down has to work with, for
// the class the caret is in: on one of its members, or on its name.
// False if there is no class there; psDest->bMovable says whether there
// is anywhere for its members to go, szWhyNot why not.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::FindMove(bool bUp, SIDEMembersMove* psDest)
{
	CIDECodeModel*	pcModel;
	CArrayChars		aszClasses;
	SIDEMoveClass	sTarget;
	CChars			szKey;
	CChars			szClass;
	CChars			szScope;
	size			i;
	uint8			uiKind;

	pcModel = mpcContent->GetCodeModel();
	psDest->bUp = bUp;
	szKey.Init();
	if (!FindCaretSymbol(&szKey, &uiKind))
	{
		szKey.Kill();
		return false;
	}
	szClass.Init();
	if (IsCPPClassKind(uiKind))
	{
		szClass.Set(szKey);

		//A class of another's that has nowhere for its own members to go is a member of that one's.
		aszClasses.Init();
		if (bUp ? (pcModel->FindClassBases(szKey.Text(), false, &aszClasses) == 0) : (pcModel->FindClassDerived(szKey.Text(), false, &aszClasses) == 0))
		{
			szScope.Init();
			GetIDESymbolScope(szKey.Text(), &szScope);
			if (!szScope.Empty() && pcModel->GetSymbolKind(szScope.Text(), &uiKind) && IsCPPClassKind(uiKind))
			{
				szClass.Set(szScope);
			}
			szScope.Kill();
		}
		aszClasses.Kill();
	}
	else
	{
		GetIDESymbolScope(szKey.Text(), &szClass);
	}
	if (szClass.Empty() || !ReadClass(szClass.Text(), &psDest->sClass))
	{
		szClass.Kill();
		szKey.Kill();
		KillUnits();
		return false;
	}
	ReadMembers(psDest, szKey.Text());

	aszClasses.Init();
	if (bUp)
	{
		pcModel->FindClassBases(szClass.Text(), true, &aszClasses);
	}
	else
	{
		pcModel->FindClassDerived(szClass.Text(), false, &aszClasses);
	}
	for (i = 0; i < aszClasses.NumElements(); i++)
	{
		sTarget.Init();
		if (ReadClass(aszClasses.GetText(i), &sTarget))
		{
			sTarget.bChosen = !bUp;
			memcpy(psDest->asTargets.Add(), &sTarget, sizeof(SIDEMoveClass));
		}
		else
		{
			sTarget.Kill();
		}
	}
	aszClasses.Kill();

	psDest->bMovable = true;
	if (psDest->asTargets.NumElements() == 0)
	{
		psDest->bMovable = false;
		psDest->szWhyNot.Set(bUp ? "it has no base class in the solution" : "no class in the solution derives from it");
	}
	else if (psDest->apsMembers.NumElements() == 0)
	{
		psDest->bMovable = false;
		psDest->szWhyNot.Set("it has no functions, fields or types");
	}
	szClass.Kill();
	szKey.Kill();
	KillUnits();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What is asked for, written as a script writes it:
// "CVessel|Fill(int, int);miLevel|Vent()": the class to (Push Down: the
// classes, or * for all of them), the members to move, and those of them
// to make or keep abstract.  A member is named as it is shown, or by its
// name alone if it has no overloads.  False, with why, if it names what
// isn't there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::ParseSpec(SIDEMembersMove* psMove, const char* szSpec, CChars* pszProblem)
{
	CArrayChars			aszParts;
	CArrayChars			aszNames;
	CChars				szAll;
	CChars				szName;
	SIDEMovedMember*	psMember;
	SIDEMovedMember*	psFound;
	size				uiPart;
	size				i;
	size				j;
	size				uiFound;
	bool				bResult;

	szAll.Init(szSpec);
	aszParts.Init();
	szAll.Split(&aszParts, '|');
	bResult = true;
	for (i = 0; i < psMove->apsMembers.NumElements(); i++)
	{
		psMove->apsMembers.GetPtr(i)->bChosen = false;
		psMove->apsMembers.GetPtr(i)->bAbstract = false;
	}
	for (uiPart = 0; bResult && (uiPart < aszParts.NumElements()) && (uiPart < 3); uiPart++)
	{
		aszNames.Init();
		aszParts.Get(uiPart)->Split(&aszNames, ';');
		if ((uiPart == 0) && !psMove->bUp)
		{
			for (j = 0; j < psMove->asTargets.NumElements(); j++)
			{
				psMove->asTargets.Get(j)->bChosen = aszParts.Get(0)->Equals("*");
			}
		}
		for (i = 0; bResult && (i < aszNames.NumElements()); i++)
		{
			if (aszNames.Get(i)->Empty() || ((uiPart == 0) && aszNames.Get(i)->Equals("*")))
			{
				continue;
			}
			uiFound = 0;
			if (uiPart == 0)
			{
				for (j = 0; j < psMove->asTargets.NumElements(); j++)
				{
					szName.Init();
					GetIDESymbolName(psMove->asTargets.Get(j)->szKey.Text(), &szName);
					if (szName.Equals(aszNames.GetText(i)) || psMove->asTargets.Get(j)->szKey.Equals(aszNames.GetText(i)))
					{
						uiFound++;
						psMove->uiTarget = j;
						psMove->asTargets.Get(j)->bChosen = true;
					}
					szName.Kill();
				}
			}
			else
			{
				psFound = NULL;
				for (j = 0; j < psMove->apsMembers.NumElements(); j++)
				{
					psMember = psMove->apsMembers.GetPtr(j);
					if (psMember->szName.Equals(aszNames.GetText(i)) || psMember->szOwnName.Equals(aszNames.GetText(i)))
					{
						uiFound++;
						psFound = psMember;
					}
				}
				if (uiFound == 1)
				{
					psFound->bChosen = true;
					psFound->bAbstract = (uiPart == 2);
				}
			}
			if (uiFound != 1)
			{
				pszProblem->Set((uiFound == 0) ? "there is no " : "there is more than one ");
				pszProblem->Append(aszNames.GetText(i));
				bResult = false;
			}
		}
		aszNames.Kill();
	}
	aszParts.Kill();
	szAll.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member is to be moved, or something in a type that is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::IsChosen(SIDEMembersMove* psMove, const char* szKey, bool bAbstractToo)
{
	SIDEMovedMember*	psMember;
	size				i;

	for (i = 0; i < psMove->apsMembers.NumElements(); i++)
	{
		psMember = psMove->apsMembers.GetPtr(i);
		if (psMember->bChosen && (bAbstractToo || !psMember->bAbstract) && (psMember->szKey.Equals(szKey) || psMember->aszInside.Contains(szKey)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The key a member has as a member of another class.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::AppendMemberKeyIn(SIDEMovedMember* psMember, const char* szClassKey, CChars* pszDest)
{
	pszDest->Append(szClassKey);
	pszDest->Append("::");
	pszDest->Append(psMember->szName);
}


//////////////////////////////////////////////////////////////////////////
//
// The places the chosen types, and what is in them, are written with
// their class's name before them, that name's in each.  Not one whose
// class is a template's: its name there is an instance's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::FindQualifiers(SIDEMembersMove* psMove, CArrayIDEMemberQualifiers* pasDest)
{
	CIDECodeModel*			pcModel;
	CArrayIDELocations		asLocations;
	SIDELocation*			psLocation;
	SIDEMovedMember*		psMember;
	SIDEMemberQualifier*	psQualifier;
	CTextFile				cFile;
	CChars					szClassName;
	const char*				szText;
	size					uiLength;
	size					uiAt;
	size					uiStart;
	size					i;
	size					j;
	size					k;
	uint8					uiKind;

	pcModel = mpcContent->GetCodeModel();
	szClassName.Init();
	GetIDESymbolName(psMove->sClass.szKey.Text(), &szClassName);
	for (i = 0; i < psMove->apsMembers.NumElements(); i++)
	{
		psMember = psMove->apsMembers.GetPtr(i);
		for (j = 0; psMember->bChosen && psMember->bType && (j <= psMember->aszInside.NumElements()); j++)
		{
			asLocations.Init();
			pcModel->GetSymbolLocations((j == 0) ? psMember->szKey.Text() : psMember->aszInside.GetText(j - 1), &asLocations, &uiKind);
			for (k = 0; k < asLocations.NumElements(); k++)
			{
				psLocation = asLocations.Get(k);
				cFile.Init();
				if ((psLocation->uiRole == CPPIR_Reference) && mpcContent->GetDocuments()->GetFileText(psLocation->szFileName.Text(), &cFile, &szText, &uiLength))
				{
					uiAt = SkipIDEBlanksBack(szText, FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn));
					if ((uiAt >= 2) && (szText[uiAt - 1] == ':') && (szText[uiAt - 2] == ':'))
					{
						uiAt = SkipIDEBlanksBack(szText, uiAt - 2);
						for (uiStart = uiAt; (uiStart > 0) && IsAsciiNameCharacter(szText[uiStart - 1]); uiStart--)
						{
						}
						if ((uiAt - uiStart == szClassName.Length()) && (strncmp(&szText[uiStart], szClassName.Text(), uiAt - uiStart) == 0))
						{
							psQualifier = pasDest->Add();
							psQualifier->Init();
							psQualifier->szFileName.Set(psLocation->szFileName);
							FindIDELineColumn(szText, uiStart, &psQualifier->iLine, &psQualifier->iColumn);
							psQualifier->iLength = (int32)(uiAt - uiStart);
							pcModel->GetSymbolKey(psLocation->iContainer, &psQualifier->szContainer, &uiKind);
							psQualifier->psMember = psMember;
						}
					}
				}
				cFile.Kill();
			}
			KillIDELocations(&asLocations);
		}
	}
	szClassName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place is in the text of a member that moves: what is written
// there goes with it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::IsMovedText(SIDEMembersMove* psMove, const char* szFileName, int32 iLine, int32 iColumn)
{
	SIDEMovedMember*	psMember;
	size				i;

	for (i = 0; i < psMove->apsMembers.NumElements(); i++)
	{
		psMember = psMove->apsMembers.GetPtr(i);
		if (!psMember->bChosen || !psMember->szWhyNot.Empty())
		{
			continue;
		}
		if (((StringInsensitiveCompare(psMove->sClass.szFileName.Text(), szFileName) == 0) && IsIDEPlaceIn(&psMember->sDeclared, iLine, iColumn)) ||
			(psMember->bOutside && (StringInsensitiveCompare(psMember->szOutsideFile.Text(), szFileName) == 0) && IsIDEPlaceIn(&psMember->sOutside, iLine, iColumn)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The class that has a type pushed down, where it is written with its old
// class's name in what doesn't move: the class it is written in, if that is
// one of those chosen, or the only one chosen.  NULL if there is no one such
// class, or its name isn't enough to name it (a template's).
//
//////////////////////////////////////////////////////////////////////////
SIDEMoveClass* CIDEMoveMembers::FindQualifierClass(SIDEMembersMove* psMove, SIDEMemberQualifier* psQualifier)
{
	SIDEMoveClass*	psClass;
	SIDEMoveClass*	psOnly;
	CChars			szScope;
	size			uiChosen;
	size			i;
	bool			bIn;

	szScope.Init();
	GetIDESymbolScope(psQualifier->szContainer.Text(), &szScope);
	psOnly = NULL;
	uiChosen = 0;
	bIn = false;
	for (i = 0; (i < psMove->asTargets.NumElements()) && !bIn; i++)
	{
		psClass = psMove->asTargets.Get(i);
		if (psClass->bChosen)
		{
			bIn = szScope.Equals(psClass->szKey.Text()) || psQualifier->szContainer.Equals(psClass->szKey.Text());
			psOnly = psClass;
			uiChosen++;
		}
	}
	szScope.Kill();
	return (psOnly && (bIn || (uiChosen == 1)) && !psOnly->bTemplate) ? psOnly : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A part of a file's text that goes to the class psTo: as it is, but the
// types that move with it are that class's where they are written with the
// name of the class they leave.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::AppendRequalified(SIDEMembersMove* psMove, SIDEMoveClass* psTo, const char* szFileName, const char* szText, size uiStart, size uiEnd, CChars* pszDest)
{
	CArrayIDEMemberQualifiers	asQualifiers;
	SIDEMemberQualifier*		psQualifier;
	size						uiNext;
	size						uiName;
	size						uiAt;
	size						i;

	asQualifiers.Init();
	if (!psTo->bTemplate)
	{
		FindQualifiers(psMove, &asQualifiers);
	}
	for (;;)
	{
		//The next in the part: they are few, and in no order.
		uiNext = uiEnd;
		uiName = 0;
		for (i = 0; i < asQualifiers.NumElements(); i++)
		{
			psQualifier = asQualifiers.Get(i);
			uiAt = (StringInsensitiveCompare(psQualifier->szFileName.Text(), szFileName) == 0) ? FindIDETextOffset(szText, psQualifier->iLine, psQualifier->iColumn) : uiEnd;
			if ((uiAt >= uiStart) && (uiAt < uiNext))
			{
				uiNext = uiAt;
				uiName = (size)psQualifier->iLength;
			}
		}
		pszDest->AppendSubString(szText, uiStart, uiNext);
		if (uiName == 0)
		{
			break;
		}
		GetIDESymbolName(psTo->szKey.Text(), pszDest);
		uiStart = uiNext + uiName;
	}
	KillRecords(&asQualifiers);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a type with iAccess goes in a class: before anything the class
// declares, which may name it.  That is the start of the class's first
// part with anything in it, if that has the access; otherwise a part of
// its own is made before that one (*pszBefore), and, where nothing says
// what access that one has, it is said (*pszAfter).  szText is the class's
// file's text.  False if the class can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::FindTypePlace(SIDEMoveClass* psClass, const char* szText, int32 iAccess, size* puiAt, CChars* pszBefore, CChars* pszAfter)
{
	CIDERefactorUnit*	pcUnit;
	CArrayIDEFileRanges	asRanges;
	CArrayIDELocations	asLocations;
	CArrayChars			aszKeys;
	SCPPSyntaxRange		sRange;
	CChars				szPrefix;
	CChars				szSuffix;
	int32				iFirst;
	int32				iLast;
	int32				iOpen;
	int32				iDepth;
	int32				iLabel;
	int32				iLabelAccess;
	int32				iMemberLine;
	int32				i;
	size				j;
	size				k;
	uint8				uiKind;
	bool				bStart;

	pcUnit = mcUnits.Get(psClass->szFileName.Text());
	if (!pcUnit || !pcUnit->FindTokensIn(psClass->sRange.iLine, psClass->sRange.iColumn, psClass->sRange.iEndLine, psClass->sRange.iEndColumn, &iFirst, &iLast))
	{
		return false;
	}
	for (iOpen = iFirst; (iOpen <= iLast) && !pcUnit->IsToken(iOpen, "{"); iOpen++)
	{
	}

	//The line of the first thing the class declares.
	asRanges.Init();
	asRanges.Add()->Init(psClass->szFileName.Text(), psClass->sRange.iLine, psClass->sRange.iColumn, psClass->sRange.iEndLine, psClass->sRange.iEndColumn);
	aszKeys.Init();
	mpcContent->GetCodeModel()->FindMembersOf(psClass->szKey.Text(), &asRanges, &aszKeys);
	iMemberLine = psClass->sRange.iEndLine;
	for (j = 0; j < aszKeys.NumElements(); j++)
	{
		asLocations.Init();
		mpcContent->GetCodeModel()->GetSymbolLocations(aszKeys.GetText(j), &asLocations, &uiKind);
		for (k = 0; k < asLocations.NumElements(); k++)
		{
			if ((asLocations.Get(k)->uiRole != CPPIR_Reference) && (StringInsensitiveCompare(asLocations.Get(k)->szFileName.Text(), psClass->szFileName.Text()) == 0) &&
				IsIDEPlaceIn(&psClass->sRange, asLocations.Get(k)->iLine, asLocations.Get(k)->iColumn) && (asLocations.Get(k)->iLine < iMemberLine))
			{
				iMemberLine = asLocations.Get(k)->iLine;
			}
		}
		KillIDELocations(&asLocations);
	}
	aszKeys.Kill();
	KillIDEFileRanges(&asRanges);

	//The last public: (or the like) before it, if there is one.
	iLabel = -1;
	iLabelAccess = psClass->bStruct ? IDE_ACCESS_PUBLIC : IDE_ACCESS_PRIVATE;
	iDepth = 1;
	for (i = iOpen + 1; (i < iLast) && (iDepth > 0); i++)
	{
		iDepth += pcUnit->IsToken(i, "{") ? 1 : (pcUnit->IsToken(i, "}") ? -1 : 0);
		if ((iDepth != 1) || !pcUnit->IsToken(i + 1, ":") || !pcUnit->GetTokensRange(i, i + 1, &sRange))
		{
			continue;
		}
		for (j = 0; j < 3; j++)
		{
			if (pcUnit->IsToken(i, gaszIDEAccess[j]) && ((iLabel < 0) || (sRange.iLine <= iMemberLine)))
			{
				iLabel = (sRange.iLine <= iMemberLine) ? i : iLabel;
				iLabelAccess = (sRange.iLine <= iMemberLine) ? (int32)j : iLabelAccess;
			}
		}
	}

	bStart = (iLabelAccess == iAccess);
	szPrefix.Init();
	szSuffix.Init();
	if (bStart || (iLabel < 0))
	{
		if (!pcUnit->GetTokensRange((iLabel < 0) ? iOpen : iLabel, (iLabel < 0) ? iOpen : iLabel + 1, &sRange))
		{
			szSuffix.Kill();
			szPrefix.Kill();
			return false;
		}
		*puiAt = FindIDELineAfter(szText, FindIDETextOffset(szText, sRange.iEndLine, sRange.iEndColumn), &szPrefix, &szSuffix);
	}
	else
	{
		pcUnit->GetTokensRange(iLabel, iLabel, &sRange);
		*puiAt = FindIDELineBefore(szText, FindIDETextOffset(szText, sRange.iLine, sRange.iColumn), &szPrefix, &szSuffix);
	}
	pszBefore->Append(szPrefix);
	if (!bStart)
	{
		pszBefore->Append(gaszIDEAccess[iAccess])->Append(":\n");
		if (iLabel < 0)
		{
			pszAfter->Append(gaszIDEAccess[iLabelAccess])->Append(":\n");
		}
	}
	pszAfter->Append(szSuffix);
	szSuffix.Kill();
	szPrefix.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What stands in the way of the move as it is chosen, a line each.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::FindConflicts(SIDEMembersMove* psMove, CArrayChars* paszDest)
{
	CIDECodeModel*		pcModel;
	CArrayChars			aszBetween;
	CArrayChars			aszUsed;
	CArrayChars			aszSaid;
	CArrayChars			aszInTargets;
	CArrayIDEFileRanges	asRanges;
	CArrayIDELocations	asLocations;
	CArrayIDEMemberQualifiers	asQualifiers;
	SIDEMovedMember*	psMember;
	SIDEMoveClass*		psTo;
	SIDELocation*		psLocation;
	CChars				szLine;
	CChars				szKey;
	CChars				szScope;
	CChars				szClassName;
	CChars				szToName;
	size				uiChosen;
	size				uiTargets;
	size				i;
	size				j;
	uint8				uiKind;
	bool				bInside;

	pcModel = mpcContent->GetCodeModel();
	szClassName.Init();
	GetIDEScopedName(psMove->sClass.szKey.Text(), &szClassName);
	szToName.Init();
	psTo = psMove->asTargets.Get(psMove->uiTarget);
	if (psMove->bUp)
	{
		GetIDEScopedName(psTo->szKey.Text(), &szToName);
	}

	aszBetween.Init();
	aszInTargets.Init();
	asQualifiers.Init();
	FindQualifiers(psMove, &asQualifiers);
	FindLeftClasses(psMove, &aszBetween);
	if (!psMove->bUp)
	{
		//Down: the classes that will have the members: those chosen, and what derives from them.
		uiTargets = 0;
		for (i = 0; i < psMove->asTargets.NumElements(); i++)
		{
			if (psMove->asTargets.Get(i)->bChosen)
			{
				uiTargets++;
				aszInTargets.AddIfUnique(psMove->asTargets.Get(i)->szKey.Text());
				pcModel->FindClassDerived(psMove->asTargets.Get(i)->szKey.Text(), true, &aszInTargets);
			}
		}
		if (uiTargets == 0)
		{
			paszDest->Add("No class is chosen to push the members down to.");
		}
	}

	uiChosen = 0;
	for (i = 0; i < psMove->apsMembers.NumElements(); i++)
	{
		psMember = psMove->apsMembers.GetPtr(i);
		if (!psMember->bChosen)
		{
			continue;
		}
		uiChosen++;
		if (!psMember->szWhyNot.Empty())
		{
			szLine.Init();
			szLine.Append(psMember->szName)->Append(" can't be moved: ")->Append(psMember->szWhyNot)->Append(".");
			paszDest->Add(szLine.Text());
			szLine.Kill();
			continue;
		}
		if (psMember->bAbstract)
		{
			if (!psMember->bFunction || psMember->bStatic || !psMember->sDeclaration.szOwnTemplate.Empty())
			{
				szLine.Init();
				szLine.Append(psMember->szName)->Append(" can't be abstract: only a function that isn't static or a template can be.");
				paszDest->Add(szLine.Text());
				szLine.Kill();
			}
		}

		//The class, or one of the classes, it goes to has it already.
		for (j = 0; j < psMove->asTargets.NumElements(); j++)
		{
			if (psMove->bUp ? (j != psMove->uiTarget) : (!psMove->asTargets.Get(j)->bChosen || psMember->bFunction))
			{
				continue;
			}
			szKey.Init();
			AppendMemberKeyIn(psMember, psMove->asTargets.Get(j)->szKey.Text(), &szKey);
			if (pcModel->HasSymbol(szKey.Text()))
			{
				szLine.Init();
				GetIDEScopedName(psMove->asTargets.Get(j)->szKey.Text(), &szLine);
				szLine.Append(" already has ")->Append(psMember->szName)->Append(".");
				paszDest->Add(szLine.Text());
				szLine.Kill();
			}
			szKey.Kill();
		}

		aszSaid.Init();
		if (psMove->bUp && !psMember->bAbstract)
		{
			//What it uses that the class it goes to doesn't have.
			asRanges.Init();
			asRanges.Add()->Init(psMove->sClass.szFileName.Text(), psMember->sDeclared.iLine, psMember->sDeclared.iColumn, psMember->sDeclared.iEndLine, psMember->sDeclared.iEndColumn);
			if (psMember->bOutside)
			{
				asRanges.Add()->Init(psMember->szOutsideFile.Text(), psMember->sOutside.iLine, psMember->sOutside.iColumn, psMember->sOutside.iEndLine, psMember->sOutside.iEndColumn);
			}
			aszUsed.Init();
			pcModel->FindSymbolsUsedIn(&asRanges, &aszUsed);
			for (j = 0; j < aszUsed.NumElements(); j++)
			{
				szScope.Init();
				GetIDESymbolScope(aszUsed.GetText(j), &szScope);
				if (!szScope.Empty() && aszBetween.Contains(szScope.Text()) && !IsChosen(psMove, aszUsed.GetText(j), true) && !psMember->szKey.Equals(aszUsed.GetText(j)))
				{
					szLine.Init();
					szLine.Append(psMember->szName)->Append(" uses ");
					GetIDEScopedName(aszUsed.GetText(j), &szLine);
					szLine.Append(", which ")->Append(szToName)->Append(" doesn't have.");
					paszDest->Add(szLine.Text());
					szLine.Kill();
				}
				szScope.Kill();
			}
			aszUsed.Kill();
			KillIDEFileRanges(&asRanges);
		}
		if ((psMove->bUp && !psMember->bAbstract && (psMember->iAccess == IDE_ACCESS_PRIVATE)) || (!psMove->bUp && !psMember->bAbstract))
		{
			//Who uses it and won't be able to: up, the class's others once it is the base class's private; down,
			//everything but the classes it goes to.
			//In the order of their files, not the order the index happened to get them in: the list is the same each time.
			asLocations.Init();
			pcModel->GetSymbolLocations(psMember->szKey.Text(), &asLocations, &uiKind);
			for (j = 0; j < psMember->aszInside.NumElements(); j++)
			{
				//An enum's values are the class's to name too; a class's members are named through it.
				szScope.Init();
				GetIDESymbolScope(psMember->aszInside.GetText(j), &szScope);
				if (szScope.Equals(psMove->sClass.szKey.Text()))
				{
					pcModel->GetSymbolLocations(psMember->aszInside.GetText(j), &asLocations, &uiKind);
				}
				szScope.Kill();
			}
			SortIDELocations(&asLocations);
			for (j = 0; j < asLocations.NumElements(); j++)
			{
				psLocation = asLocations.Get(j);
				if (psLocation->uiRole != CPPIR_Reference)
				{
					continue;
				}
				szKey.Init();
				szScope.Init();
				if (pcModel->GetSymbolKey(psLocation->iContainer, &szKey, &uiKind))
				{
					GetIDESymbolScope(szKey.Text(), &szScope);
				}
				szLine.Init();
				if (psMove->bUp)
				{
					if (szScope.Equals(psMove->sClass.szKey.Text()) && !IsChosen(psMove, szKey.Text(), false))
					{
						szLine.Append(psMember->szName)->Append(" will be private in ")->Append(szToName)->Append(": ");
						GetIDEScopedName(szKey.Text(), &szLine);
						szLine.Append(" uses it.");
					}
				}
				else
				{
					bInside = IsChosen(psMove, szKey.Text(), false) || aszInTargets.Contains(szScope.Text()) || aszInTargets.Contains(szKey.Text()) || (psMember->bType ? IsRequalified(psMove, &asQualifiers, psLocation) : IsUsedThrough(psLocation, &aszInTargets));
					if (!bInside && !szKey.Empty())
					{
						GetIDEScopedName(szKey.Text(), &szLine);
						szLine.Append(" uses ")->Append(psMember->szName)->Append(" (")->Append(FindPathFileName(psLocation->szFileName.Text()))->Append(" line ");
						szLine.Append((int32)(psLocation->iLine + 1));
						szLine.Append("), which ")->Append(szClassName)->Append(" won't have.");
					}
					else if (!bInside)
					{
						szLine.Append(psMember->szName)->Append(" is used in ")->Append(FindPathFileName(psLocation->szFileName.Text()))->Append(" at line ");
						szLine.Append((int32)(psLocation->iLine + 1));
						szLine.Append(", and ")->Append(szClassName)->Append(" won't have it.");
					}
				}
				if (!szLine.Empty() && !aszSaid.Contains(szLine.Text()))
				{
					aszSaid.Add(szLine.Text());
					paszDest->Add(szLine.Text());
				}
				szLine.Kill();
				szScope.Kill();
				szKey.Kill();
			}
			KillIDELocations(&asLocations);
		}
		aszSaid.Kill();
	}
	if (uiChosen == 0)
	{
		paszDest->Add("No member is chosen.");
	}
	FindMemberIncludes(psMove, NULL, paszDest);
	KillRecords(&asQualifiers);
	aszInTargets.Kill();
	aszBetween.Kill();
	szToName.Kill();
	szClassName.Kill();
	KillUnits();
}


//////////////////////////////////////////////////////////////////////////
//
// Pulled up, the classes whose members the class to doesn't have: the
// class and what is between the two.  None, pushed down.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::FindLeftClasses(SIDEMembersMove* psMove, CArrayChars* paszDest)
{
	CIDECodeModel*	pcModel;
	CArrayChars		aszBases;
	CArrayChars		aszAbove;
	size			i;

	if (!psMove->bUp)
	{
		return;
	}
	pcModel = mpcContent->GetCodeModel();
	paszDest->Add(psMove->sClass.szKey.Text());
	aszBases.Init();
	pcModel->FindClassBases(psMove->sClass.szKey.Text(), true, &aszBases);
	for (i = 0; i < aszBases.NumElements(); i++)
	{
		aszAbove.Init();
		pcModel->FindClassBases(aszBases.GetText(i), true, &aszAbove);
		if (aszAbove.Contains(psMove->asTargets.Get(psMove->uiTarget)->szKey.Text()))
		{
			paszDest->AddIfUnique(aszBases.GetText(i));
		}
		aszAbove.Kill();
	}
	aszBases.Kill();
}


//The headers a file that members go to is given: the solution's, and the compiler's by the names #included ("string.h").
struct SIDEMoveIncludes
{
	CChars		szFileName;
	CArrayChars	aszHeaders;
	CArrayChars	aszSystem;
};


typedef CArrayTemplate<SIDEMoveIncludes>	CArrayIDEMoveIncludes;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SIDEMoveIncludes* GetIDEMoveIncludes(CArrayIDEMoveIncludes* pasIncludes, const char* szFileName)
{
	SIDEMoveIncludes*	psIncludes;
	size				i;

	for (i = 0; i < pasIncludes->NumElements(); i++)
	{
		if (StringInsensitiveCompare(pasIncludes->Get(i)->szFileName.Text(), szFileName) == 0)
		{
			return pasIncludes->Get(i);
		}
	}
	psIncludes = pasIncludes->Add();
	psIncludes->szFileName.Init(szFileName);
	psIncludes->aszHeaders.Init();
	psIncludes->aszSystem.Init();
	return psIncludes;
}


//////////////////////////////////////////////////////////////////////////
//
// The file a member's declaration (bDefinition false), or its definition
// outside its class, goes to with a class it is moved to.  Empty if that
// doesn't go there: down, the class has the function already; up, only the
// declaration of one that is abstract goes; or the definition stays in the
// file it is in (PlaceOutsideDefinition).
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::FindMemberTarget(SIDEMembersMove* psMove, SIDEMovedMember* psMember, SIDEMoveClass* psTo, bool bDefinition, CChars* pszDest)
{
	CChars	szKey;
	bool	bHas;

	pszDest->Clear();
	szKey.Init();
	AppendMemberKeyIn(psMember, psTo->szKey.Text(), &szKey);
	bHas = !psMove->bUp && psMember->bFunction && mpcContent->GetCodeModel()->HasSymbol(szKey.Text());
	szKey.Kill();
	if (bHas || (bDefinition && (!psMember->bOutside || (psMove->bUp && psMember->bAbstract))))
	{
		return;
	}
	if (!bDefinition || (psMember->bFunction && (psMove->sClass.bTemplate || psTo->bTemplate)))
	{
		pszDest->Set(psTo->szFileName);
		return;
	}
	FindSourceFile(psTo, pszDest);
	if (!pszDest->Empty() && (StringInsensitiveCompare(pszDest->Text(), psMember->szOutsideFile.Text()) == 0))
	{
		pszDest->Clear();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a member's declaration, or its definition outside its class, names,
// macros too: not what is moved with it, nor what the class it goes to
// won't have (paszLeft's members, which FindConflicts says), nor the class
// its definition's own name says it is of.  Makes pcNames.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::FindMemberNames(SIDEMembersMove* psMove, SIDEMovedMember* psMember, bool bDefinition, CArrayChars* paszLeft, CIDEUsedNames* pcNames)
{
	SIDEFileRange		asParts[2];
	SCPPSyntaxRange*	psRange;
	CChars				szScope;
	size				uiParts;
	size				i;
	size				j;
	bool				bSkip;

	psRange = bDefinition ? &psMember->sOutside : &psMember->sDeclared;
	uiParts = bDefinition ? 2 : 1;
	if (bDefinition)
	{
		asParts[0].Init(psMember->szOutsideFile.Text(), psRange->iLine, psRange->iColumn, psMember->sOutsideName.iLine, psMember->sOutsideName.iColumn);
		asParts[1].Init(psMember->szOutsideFile.Text(), psMember->sOutsideName.iEndLine, psMember->sOutsideName.iEndColumn, psRange->iEndLine, psRange->iEndColumn);
	}
	else
	{
		asParts[0].Init(psMove->sClass.szFileName.Text(), psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn);
	}
	pcNames->Init(mpcContent->GetCodeModel());
	for (i = 0; i < uiParts; i++)
	{
		pcNames->Find(&asParts[i]);
		pcNames->FindMacros(&asParts[i], &mpcContent->GetDocuments());
	}
	for (i = pcNames->NumNames(); i > 0; i--)
	{
		bSkip = IsChosen(psMove, pcNames->Get(i - 1)->szKey.Text(), true) || (pcNames->Get(i - 1)->szKey.Equals(psMove->sClass.szKey.Text()) && IsOnlyQualifier(psMove, asParts, uiParts));
		szScope.Init();
		GetIDESymbolScope(pcNames->Get(i - 1)->szKey.Text(), &szScope);
		for (j = 0; (j < paszLeft->NumElements()) && !bSkip; j++)
		{
			bSkip = szScope.Equals(paszLeft->GetText(j)) || (szScope.StartsWith(paszLeft->GetText(j)) && (strncmp(&szScope.Text()[paszLeft->Get(j)->Length()], "::", 2) == 0));
		}
		szScope.Kill();
		if (bSkip)
		{
			pcNames->Remove(i - 1);
		}
	}
	for (i = 0; i < uiParts; i++)
	{
		asParts[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class the members leave is named in the parts only before a
// type that moves with them, where the name is changed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::IsOnlyQualifier(SIDEMembersMove* psMove, SIDEFileRange* pasParts, size uiParts)
{
	CArrayIDEMemberQualifiers	asQualifiers;
	CArrayIDELocations			asLocations;
	size						uiNamed;
	size						i;
	size						j;
	uint8						uiKind;

	asQualifiers.Init();
	FindQualifiers(psMove, &asQualifiers);
	asLocations.Init();
	mpcContent->GetCodeModel()->GetSymbolLocations(psMove->sClass.szKey.Text(), &asLocations, &uiKind);
	uiNamed = 0;
	for (i = 0; i < uiParts; i++)
	{
		for (j = 0; j < asLocations.NumElements(); j++)
		{
			uiNamed += pasParts[i].Has(asLocations.Get(j)->szFileName.Text(), asLocations.Get(j)->iLine, asLocations.Get(j)->iColumn) ? 1 : 0;
		}
		for (j = 0; j < asQualifiers.NumElements(); j++)
		{
			uiNamed -= pasParts[i].Has(asQualifiers.Get(j)->szFileName.Text(), asQualifiers.Get(j)->iLine, asQualifiers.Get(j)->iColumn) ? 1 : 0;
		}
	}
	KillIDELocations(&asLocations);
	KillRecords(&asQualifiers);
	return uiNamed == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place a type pushed down is named at will name the class it
// goes to: the type is written with its class's name there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::IsRequalified(SIDEMembersMove* psMove, CArrayIDEMemberQualifiers* pasQualifiers, SIDELocation* psLocation)
{
	SIDEMemberQualifier*	psQualifier;
	SIDEMemberQualifier*	psNearest;
	size					i;

	//The one nearest before the place on its line.
	psNearest = NULL;
	for (i = 0; i < pasQualifiers->NumElements(); i++)
	{
		psQualifier = pasQualifiers->Get(i);
		if ((StringInsensitiveCompare(psQualifier->szFileName.Text(), psLocation->szFileName.Text()) == 0) && (psQualifier->iLine == psLocation->iLine) && (psQualifier->iColumn < psLocation->iColumn) &&
			(!psNearest || (psQualifier->iColumn > psNearest->iColumn)))
		{
			psNearest = psQualifier;
		}
	}
	return psNearest && (psNearest->iColumn + psNearest->iLength + 2 == psLocation->iColumn) && FindQualifierClass(psMove, psNearest);
}


//////////////////////////////////////////////////////////////////////////
//
// What the members name that the files they go to haven't: the headers
// that have it #included there (pcEdits, if not NULL), and what no
// #include can give a file said, a line each (paszConflicts, if not NULL).
// The classes' own files first, as the source files #include them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::FindMemberIncludes(SIDEMembersMove* psMove, CIDEFileEdits* pcEdits, CArrayChars* paszConflicts)
{
	CArrayIDEMemberQualifiers	asQualifiers;
	SIDEMemberQualifier*	psQualifier;
	SIDEMoveClass*			psClass;
	CArrayIDEMoveIncludes	asIncludes;
	SIDEMoveIncludes*		psIncludes;
	SIDEMovedMember*		psMember;
	CIncludeGraph			cGraph;
	CIDEUsedNames			cNames;
	CArrayChars				aszLeft;
	CArrayChars				aszNames;
	CArrayChars				aszFiles;
	CChars					szTarget;
	CChars					szLine;
	const char*				szFrom;
	size					uiHeaders;
	size					i;
	size					j;
	size					k;
	int						iPass;

	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	aszLeft.Init();
	FindLeftClasses(psMove, &aszLeft);
	cGraph.Init(mpcContent->GetCodeModel(), &mpcContent->GetDocuments());
	cGraph.FollowSystem();
	asIncludes.Init();
	szTarget.Init();
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (j = 0; j < psMove->asTargets.NumElements(); j++)
		{
			if (psMove->bUp ? (j != psMove->uiTarget) : !psMove->asTargets.Get(j)->bChosen)
			{
				continue;
			}
			for (i = 0; i < psMove->apsMembers.NumElements(); i++)
			{
				psMember = psMove->apsMembers.GetPtr(i);
				if (!psMember->bChosen || !psMember->szWhyNot.Empty())
				{
					continue;
				}
				FindMemberTarget(psMove, psMember, psMove->asTargets.Get(j), iPass == 1, &szTarget);
				if (szTarget.Empty())
				{
					continue;
				}
				szFrom = (iPass == 1) ? psMember->szOutsideFile.Text() : psMove->sClass.szFileName.Text();
				psIncludes = GetIDEMoveIncludes(&asIncludes, szTarget.Text());
				uiHeaders = psIncludes->aszHeaders.NumElements();
				aszNames.Init();
				aszFiles.Init();
				FindMemberNames(psMove, psMember, iPass == 1, &aszLeft, &cNames);
				cNames.FindMissing(szTarget.Text(), &cGraph, &psIncludes->aszHeaders, &aszNames, &aszFiles);
				for (k = uiHeaders; k < psIncludes->aszHeaders.NumElements(); k++)
				{
					cGraph.AddInclude(cGraph.Get(szTarget.Text()), cGraph.Get(psIncludes->aszHeaders.GetText(k)));
				}
				cNames.FindMissingSystem(szTarget.Text(), &cGraph, &psIncludes->aszSystem);
				for (k = 0; paszConflicts && (k < aszNames.NumElements()); k++)
				{
					szLine.Init(psMember->szName);
					szLine.Append(" names ")->Append(aszNames.GetText(k));
					if ((StringInsensitiveCompare(aszFiles.GetText(k), szFrom) == 0) && !IsSourceHeaderFile(szFrom))
					{
						szLine.Append(", which is ")->Append(FindPathFileName(szFrom))->Append("'s own: ")->Append(FindPathFileName(szTarget.Text()))->Append(" hasn't it.");
					}
					else
					{
						szLine.Append(", whose header, ")->Append(FindPathFileName(aszFiles.GetText(k)))->Append(", #includes ")->Append(FindPathFileName(szTarget.Text()))->Append(", so that can't #include it.");
					}
					paszConflicts->AddIfUnique(szLine.Text());
					szLine.Kill();
				}
				cNames.Kill();
				aszFiles.Kill();
				aszNames.Kill();
			}
		}
	}

	//Where a type pushed down is written with its class's name, which is another's now.
	asQualifiers.Init();
	if (!psMove->bUp)
	{
		FindQualifiers(psMove, &asQualifiers);
	}
	for (i = 0; i < asQualifiers.NumElements(); i++)
	{
		psQualifier = asQualifiers.Get(i);
		psClass = FindQualifierClass(psMove, psQualifier);
		szFrom = psQualifier->szFileName.Text();
		if (!psClass || IsMovedText(psMove, szFrom, psQualifier->iLine, psQualifier->iColumn) || (StringInsensitiveCompare(psClass->szFileName.Text(), szFrom) == 0) ||
			cGraph.Reaches(cGraph.Get(szFrom), cGraph.Get(psClass->szFileName.Text()), -1, NULL))
		{
			continue;
		}
		if (!cGraph.Reaches(cGraph.Get(psClass->szFileName.Text()), cGraph.Get(szFrom), -1, NULL))
		{
			GetIDEMoveIncludes(&asIncludes, szFrom)->aszHeaders.AddIfUnique(psClass->szFileName.Text());
		}
		else if (paszConflicts)
		{
			szLine.Init(FindPathFileName(szFrom));
			szLine.Append(" names ")->Append(psQualifier->psMember->szName)->Append(", which will be in ")->Append(FindPathFileName(psClass->szFileName.Text()));
			szLine.Append(": that #includes ")->Append(FindPathFileName(szFrom))->Append(", so it can't be #included there.");
			paszConflicts->AddIfUnique(szLine.Text());
			szLine.Kill();
		}
	}
	KillRecords(&asQualifiers);

	for (i = 0; i < asIncludes.NumElements(); i++)
	{
		psIncludes = asIncludes.Get(i);
		if (pcEdits && pcEdits->GetText(psIncludes->szFileName.Text()))
		{
			mpcContent->GetIncludes()->AddSystemIncludes(psIncludes->szFileName.Text(), pcEdits->GetText(psIncludes->szFileName.Text()), &psIncludes->aszSystem, pcEdits->GetEdits(psIncludes->szFileName.Text()));
			mpcContent->GetIncludes()->AddIncludes(psIncludes->szFileName.Text(), pcEdits->GetText(psIncludes->szFileName.Text()), &psIncludes->aszHeaders, pcEdits->GetEdits(psIncludes->szFileName.Text()));
		}
		psIncludes->aszSystem.Kill();
		psIncludes->aszHeaders.Kill();
		psIncludes->szFileName.Kill();
	}
	asIncludes.Kill();
	szTarget.Kill();
	cGraph.Kill();
	aszLeft.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The file a class's functions are defined in outside it: where one of
// them is, or its header's source file.  Nothing if there is neither.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::FindSourceFile(SIDEMoveClass* psClass, CChars* pszDest)
{
	CArrayIDELocations	asDeclared;
	CArrayIDELocations	asDefined;
	CArrayChars			aszRelated;
	CChars				szKey;
	size				i;

	szKey.Init(psClass->szKey);
	szKey.Append("::x");
	asDeclared.Init();
	asDefined.Init();
	mpcContent->GetCodeModel()->FindSiblingFunctions(szKey.Text(), psClass->szFileName.Text(), &asDeclared, &asDefined);
	for (i = 0; pszDest->Empty() && (i < asDefined.NumElements()); i++)
	{
		if ((asDefined.Get(i)->iLine >= 0) && (StringInsensitiveCompare(asDefined.Get(i)->szFileName.Text(), psClass->szFileName.Text()) != 0))
		{
			pszDest->Set(asDefined.Get(i)->szFileName);
		}
	}
	KillIDELocations(&asDefined);
	KillIDELocations(&asDeclared);
	szKey.Kill();
	if (pszDest->Empty())
	{
		aszRelated.Init();
		mpcContent->GetFileRename()->FindRelatedFiles(psClass->szFileName.Text(), &aszRelated);
		for (i = 0; i < aszRelated.NumElements(); i++)
		{
			if (IsSourceUnitFile(aszRelated.Get(i)->Text()) && pszDest->Empty())
			{
				pszDest->Set(aszRelated.GetText(i));
			}
		}
		aszRelated.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A member as it is declared in the class it goes to: its lines in its
// own class, with the comment over them.  A function defined outside,
// where either class is a class template, is written with its body
// (CIDEDefinitions::AppendBodyInClass): there it needs no template<...>
// and no class's name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::AppendDeclarationText(SIDEMembersMove* psMove, SIDEMovedMember* psMember, SIDEMoveClass* psTo, CIDEFileEdits* pcEdits, CChars* pszDest)
{
	CChars		szBody;
	CChars		szOutside;
	CChars		szIndent;
	CChars		szAfter;
	const char*	szOverride;
	const char*	szText;
	const char*	szOutsideText;
	size		uiStart;
	size		uiLineStart;
	size		uiEnd;
	size		uiAfter;
	size		i;

	szText = pcEdits->GetText(psMove->sClass.szFileName.Text());
	uiStart = FindIDETextOffset(szText, psMember->sDeclared.iLine, psMember->sDeclared.iColumn);
	uiEnd = FindIDENextLine(szText, FindIDETextOffset(szText, psMember->sDeclared.iEndLine, psMember->sDeclared.iEndColumn));
	szOutsideText = (psMember->bFunction && psMember->bOutside && (psMove->sClass.bTemplate || psTo->bTemplate)) ? pcEdits->GetText(psMember->szOutsideFile.Text()) : NULL;

	//Pushed down from a class that keeps it abstract: it overrides that, and says so.
	uiAfter = psMember->bFunction ? FindIDETextOffset(szText, psMember->sDeclaration.sAfter.iEndLine, psMember->sDeclaration.sAfter.iEndColumn) : uiEnd;
	szOverride = "";
	if (psMember->bFunction && psMember->bAbstract && !psMove->bUp)
	{
		szAfter.Init();
		szAfter.AppendSubString(szText, FindIDETextOffset(szText, psMember->sDeclaration.sAfter.iLine, psMember->sDeclaration.sAfter.iColumn), uiAfter);
		szOverride = (szAfter.Contains("override") || szAfter.Contains("final")) ? "" : " override";
		szAfter.Kill();
	}
	if (!szOutsideText)
	{
		AppendRequalified(psMove, psTo, psMove->sClass.szFileName.Text(), szText, FindSourceCommentStart(szText, uiStart), uiAfter, pszDest);
		pszDest->Append(szOverride);
		pszDest->AppendSubString(szText, uiAfter, uiEnd);
		if (!pszDest->EndsWith("\n"))
		{
			pszDest->Append('\n');
		}
		return;
	}

	uiLineStart = FindIDETextOffset(szText, psMember->sDeclared.iLine, 0);
	i = SkipSourceBlanks(szText, uiLineStart);
	szIndent.Init();
	szIndent.AppendSubString(szText, uiLineStart, i);
	szBody.Init();
	szOutside.Init();
	AppendIDERangeText(szOutsideText, &psMember->sDefinition.sBody, &szBody);
	mpcContent->GetDefinitions()->AppendBodyOutside(szBody.Text(), &szOutside);
	pszDest->AppendSubString(szText, FindSourceCommentStart(szText, uiStart), uiAfter);
	pszDest->Append(szOverride);
	mpcContent->GetDefinitions()->AppendBodyInClass(szOutside.Text(), szIndent.Text(), pszDest);
	pszDest->Append('\n');
	szOutside.Kill();
	szBody.Kill();
	szIndent.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function's declaration in its class says virtual.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::IsDeclaredVirtual(SIDEMovedMember* psMember, const char* szText)
{
	CChars	szStart;
	bool	bVirtual;

	szStart.Init();
	szStart.AppendSubString(szText, FindIDETextOffset(szText, psMember->sDeclared.iLine, psMember->sDeclared.iColumn), FindIDETextOffset(szText, psMember->sDeclaration.sName.iLine, psMember->sDeclaration.sName.iColumn));
	bVirtual = szStart.Contains("virtual");
	szStart.Kill();
	return bVirtual;
}


//////////////////////////////////////////////////////////////////////////
//
// A member function's declaration in its class is marked override, after
// its parameters and what follows them ("int Fill(int iAmount) const
// override;"), unless it is marked already (or final): it has come to
// override one of a base class.  False if it isn't declared in a class of
// the solution's, or was marked.  With bMark false its override is taken
// away instead: what it overrode has gone.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::MarkOverride(const char* szFunctionKey, CIDEFileEdits* pcEdits, bool bMark)
{
	CIDECodeModel*		pcModel;
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	SIDEMoveClass		sClass;
	SIDESignatureSite	sSite;
	CIDERefactorUnit*	pcUnit;
	CChars				szScope;
	CChars				szAfter;
	const char*			szWhyNot;
	const char*			szText;
	size				uiStart;
	size				uiEnd;
	size				uiWord;
	size				i;
	uint8				uiKind;
	bool				bMarked;

	pcModel = mpcContent->GetCodeModel();
	bMarked = false;
	szScope.Init();
	GetIDESymbolScope(szFunctionKey, &szScope);
	sClass.Init();
	asLocations.Init();
	if (ReadClass(szScope.Text(), &sClass) && pcModel->GetSymbolLocations(szFunctionKey, &asLocations, &uiKind))
	{
		for (i = 0; i < asLocations.NumElements(); i++)
		{
			psLocation = asLocations.Get(i);
			if ((psLocation->uiRole == CPPIR_Reference) || (StringInsensitiveCompare(psLocation->szFileName.Text(), sClass.szFileName.Text()) != 0) ||
				(psLocation->iLine < sClass.sRange.iLine) || (psLocation->iLine > sClass.sRange.iEndLine))
			{
				continue;
			}
			pcUnit = mcUnits.Get(psLocation->szFileName.Text());
			szText = pcEdits->GetText(psLocation->szFileName.Text());
			sSite.Init();
			szWhyNot = NULL;
			if (pcUnit && szText && mpcContent->GetSignatures()->ReadSite(pcUnit, psLocation, szFunctionKey, &sSite, &szWhyNot))
			{
				FindIDERangeOffsets(szText, &sSite.sAfter, &uiStart, &uiEnd);
				szAfter.Init();
				szAfter.AppendSubString(szText, uiStart, uiEnd);
				if (bMark && !szAfter.Contains("override") && !szAfter.Contains("final"))
				{
					pcEdits->GetEdits(psLocation->szFileName.Text())->Insert(uiEnd, " override");
					bMarked = true;
				}
				uiWord = (size)szAfter.Find("override");
				if (!bMark && (uiWord < szAfter.Length()))
				{
					uiWord += uiStart;
					uiEnd = uiWord + 8;
					while ((uiWord > uiStart) && ((szText[uiWord - 1] == ' ') || (szText[uiWord - 1] == '\t')))
					{
						uiWord--;
					}
					pcEdits->GetEdits(psLocation->szFileName.Text())->Replace(uiWord, uiEnd, "");
					bMarked = true;
				}
				szAfter.Kill();
			}
			sSite.Kill();
			break;
		}
	}
	KillIDELocations(&asLocations);
	sClass.Kill();
	szScope.Kill();

	//The files parsed are as they were before the edits: they aren't kept for whoever asks next.
	KillUnits();
	return bMarked;
}


//////////////////////////////////////////////////////////////////////////
//
// A function pushed down out of its class: each class under it that has
// its own of the function overrides nothing any more, and loses its
// override, unless a class between them has the function after the move
// (its own, or the one pushed into it) or the class it leaves overrode
// one above.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::UnmarkOrphanedOverriders(SIDEMovedMember* psMember, SIDEMembersMove* psMove, CIDEFileEdits* pcEdits)
{
	CIDECodeModel*	pcModel;
	CArrayChars		aszDerived;
	CArrayChars		aszBases;
	CArrayChars		aszGetting;
	CChars			szKey;
	size			i;
	size			j;
	bool			bOverrides;

	pcModel = mpcContent->GetCodeModel();

	//Above the class: it overrode one there, which what is under it still overrides.
	aszBases.Init();
	pcModel->FindClassBases(psMove->sClass.szKey.Text(), true, &aszBases);
	bOverrides = false;
	for (i = 0; !bOverrides && (i < aszBases.NumElements()); i++)
	{
		szKey.Init();
		AppendMemberKeyIn(psMember, aszBases.GetText(i), &szKey);
		bOverrides = pcModel->HasSymbol(szKey.Text());
		szKey.Kill();
	}
	aszBases.Kill();
	if (bOverrides)
	{
		return;
	}

	//The classes it is pushed into (that have none of their own).
	aszGetting.Init();
	for (i = 0; i < psMove->asTargets.NumElements(); i++)
	{
		if (psMove->asTargets.Get(i)->bChosen)
		{
			aszGetting.Add(psMove->asTargets.Get(i)->szKey.Text());
		}
	}

	aszDerived.Init();
	pcModel->FindClassDerived(psMove->sClass.szKey.Text(), true, &aszDerived);
	for (i = 0; i < aszDerived.NumElements(); i++)
	{
		szKey.Init();
		AppendMemberKeyIn(psMember, aszDerived.GetText(i), &szKey);
		if (!pcModel->HasSymbol(szKey.Text()))
		{
			szKey.Kill();
			continue;
		}
		szKey.Kill();
		aszBases.Init();
		pcModel->FindClassBases(aszDerived.GetText(i), true, &aszBases);
		bOverrides = false;
		for (j = 0; !bOverrides && (j < aszBases.NumElements()); j++)
		{
			if (aszDerived.GetIndex(aszBases.GetText(j)) == ARRAY_ELEMENT_NOT_FOUND)
			{
				continue;
			}
			szKey.Init();
			AppendMemberKeyIn(psMember, aszBases.GetText(j), &szKey);
			bOverrides = pcModel->HasSymbol(szKey.Text()) || (aszGetting.GetIndex(aszBases.GetText(j)) != ARRAY_ELEMENT_NOT_FOUND);
			szKey.Kill();
		}
		aszBases.Kill();
		if (!bOverrides)
		{
			szKey.Init();
			AppendMemberKeyIn(psMember, aszDerived.GetText(i), &szKey);
			MarkOverride(szKey.Text(), pcEdits, false);
			szKey.Kill();
		}
	}
	aszDerived.Kill();
	aszGetting.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function is virtual in the class szBaseKey now (pulled up to it, or
// left abstract in it): what each class under it has of that function
// overrides it, and is marked override.  Not szSkipClassKey's, if it is
// given: the class the function is leaving.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::MarkOverriders(SIDEMovedMember* psMember, const char* szBaseKey, const char* szSkipClassKey, CIDEFileEdits* pcEdits)
{
	CIDECodeModel*	pcModel;
	CArrayChars		aszClasses;
	CChars			szKey;
	size			i;

	pcModel = mpcContent->GetCodeModel();
	aszClasses.Init();
	pcModel->FindClassDerived(szBaseKey, true, &aszClasses);
	for (i = 0; i < aszClasses.NumElements(); i++)
	{
		if (szSkipClassKey && aszClasses.Get(i)->Equals(szSkipClassKey))
		{
			continue;
		}
		szKey.Init();
		AppendMemberKeyIn(psMember, aszClasses.GetText(i), &szKey);
		if (pcModel->HasSymbol(szKey.Text()))
		{
			MarkOverride(szKey.Text(), pcEdits);
		}
		szKey.Kill();
	}
	aszClasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function as a class declares it abstract: its declaration's line as
// its class writes it, to its parameters and const, virtual and "=0".
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::AppendPureText(SIDEMovedMember* psMember, const char* szText, CChars* pszDest)
{
	CChars	szStart;
	size	uiStart;
	size	uiLineStart;
	size	uiName;

	uiStart = FindIDETextOffset(szText, psMember->sDeclared.iLine, psMember->sDeclared.iColumn);
	uiLineStart = FindIDETextOffset(szText, psMember->sDeclared.iLine, 0);
	uiName = FindIDETextOffset(szText, psMember->sDeclaration.sName.iLine, psMember->sDeclaration.sName.iColumn);
	szStart.Init();
	szStart.AppendSubString(szText, uiStart, uiName);
	pszDest->AppendSubString(szText, uiLineStart, uiStart);
	pszDest->Append(szStart.Contains("virtual") ? "" : "virtual ");
	pszDest->AppendSubString(szText, uiStart, FindIDETextOffset(szText, psMember->sDeclaration.sParameters.iEndLine, psMember->sDeclaration.sParameters.iEndColumn));
	pszDest->Append(')');
	pszDest->Append(psMember->sDeclaration.szQualifiers);
	pszDest->Append(" =0;\n");
	szStart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A member's definition outside its class as another class's: with the
// comment over it, and that class's name before its own.  szText is the
// text of the file it is in.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::AppendOutsideText(SIDEMembersMove* psMove, SIDEMovedMember* psMember, SIDEMoveClass* psTo, const char* szText, CChars* pszDest)
{
	size	uiStart;
	size	uiEnd;
	size	uiName;
	size	uiNameEnd;
	size	uiOwn;
	size	i;
	int		iDepth;

	FindIDERangeOffsets(szText, &psMember->sOutside, &uiStart, &uiEnd);
	i = SkipSourceBlanks(szText, uiEnd);
	uiEnd = (szText[i] == ';') ? i + 1 : uiEnd;
	FindIDERangeOffsets(szText, &psMember->sOutsideName, &uiName, &uiNameEnd);

	//Its own name: what follows the last :: that isn't in a template's angle brackets.
	uiOwn = uiName;
	iDepth = 0;
	for (i = uiName; i + 1 < uiNameEnd; i++)
	{
		iDepth += (szText[i] == '<') ? 1 : ((szText[i] == '>') ? -1 : 0);
		if ((iDepth == 0) && (szText[i] == ':') && (szText[i + 1] == ':'))
		{
			uiOwn = i + 2;
		}
		if ((i >= uiName + 8) && (strncmp(&szText[i - 8], "operator", 8) == 0))
		{
			break;
		}
	}
	AppendRequalified(psMove, psTo, psMember->szOutsideFile.Text(), szText, FindSourceCommentStart(szText, uiStart), uiName, pszDest);
	pszDest->Append(psTo->szKey);
	pszDest->Append("::");
	AppendRequalified(psMove, psTo, psMember->szOutsideFile.Text(), szText, uiOwn, uiEnd, pszDest);
	pszDest->Append('\n');
}


//A Pull Members Up or Push Members Down as it is made: its edits, and what is said of them.
struct SIDEMembersMoving
{
	SIDEMembersMove*		psMove;
	CIDEFileEdits			cEdits;
	CArrayIDEMoveInserts	asInserts;			//What goes into the classes it goes to, put in once every member is taken out.
	const char*				szText;				//The class's header's text.
	CChars					szLast;				//The last member moved, named when it is the only one.
	size					uiMoved;			//The members moved,
	size					uiTargets;			//the classes they go to,
	size					uiLabels;			//the assembly labels changed,
	size					uiLeft;				//and those left as they may be an overload's.

	void	Init(CIDEContent* pcContent, SIDEMembersMove* psMove);
	void	Kill(void);
	bool	IsTarget(size uiClass);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMembersMoving::Init(CIDEContent* pcContent, SIDEMembersMove* psMove)
{
	size	j;

	this->psMove = psMove;
	uiLabels = 0;
	uiLeft = 0;
	cEdits.Init(pcContent);
	asInserts.Init();
	szLast.Init();
	szText = cEdits.GetText(psMove->sClass.szFileName.Text());
	uiMoved = 0;
	uiTargets = 0;
	for (j = 0; j < psMove->asTargets.NumElements(); j++)
	{
		uiTargets += IsTarget(j) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEMembersMoving::Kill(void)
{
	size	i;

	for (i = 0; i < asInserts.NumElements(); i++)
	{
		asInserts.Get(i)->szText.Kill();
		asInserts.Get(i)->szFileName.Kill();
	}
	asInserts.Kill();
	szLast.Kill();
	cEdits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the members go to the class: the one chosen up, or each
// chosen down.
//
//////////////////////////////////////////////////////////////////////////
bool SIDEMembersMoving::IsTarget(size uiClass)
{
	return psMove->bUp ? (uiClass == psMove->uiTarget) : psMove->asTargets.Get(uiClass)->bChosen;
}


//////////////////////////////////////////////////////////////////////////
//
// The move made, as one undo across the files.  False if there is
// nothing to move or somewhere it goes can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::Move(SIDEMembersMove* psMove, CChars* pszStatus)
{
	SIDEMembersMoving	sMoving;
	SIDEMovedMember*	psMember;
	size				i;
	bool				bOverlap;
	bool				bResult;

	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	sMoving.Init(mpcContent, psMove);
	bResult = (sMoving.szText != NULL);
	for (i = 0; bResult && (i < psMove->apsMembers.NumElements()); i++)
	{
		psMember = psMove->apsMembers.GetPtr(i);
		if (psMember->bChosen && psMember->szWhyNot.Empty())
		{
			bResult = MoveMember(&sMoving, psMember);
		}
	}
	bResult = bResult && (sMoving.uiMoved > 0) && (sMoving.uiTargets > 0);
	bOverlap = bResult && !ApplyMembersMove(&sMoving);
	bResult = bResult && !bOverlap;
	ShowMembersMovedStatus(&sMoving, bResult, bOverlap, pszStatus);
	sMoving.Kill();
	KillUnits();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A chosen member moved: its assembly labels, into each class it goes
// to, the overrides marked and unmarked, and out of its class.  False
// if a class it goes to can't be read or has no place for it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::MoveMember(SIDEMembersMoving* psMoving, SIDEMovedMember* psMember)
{
	SIDEMembersMove*	psMove;
	CChars				szCopies;
	const char*			szOutsideText;
	size				j;
	bool				bResult;

	psMove = psMoving->psMove;
	psMoving->uiMoved++;
	psMoving->szLast.Set(psMember->szName);
	MoveMemberLabels(psMoving, psMember);
	szOutsideText = psMember->bOutside ? psMoving->cEdits.GetText(psMember->szOutsideFile.Text()) : NULL;
	szCopies.Init();

	//Into each class it goes to.
	bResult = true;
	for (j = 0; bResult && (j < psMove->asTargets.NumElements()); j++)
	{
		if (psMoving->IsTarget(j))
		{
			bResult = InsertIntoTarget(psMoving, psMember, psMove->asTargets.Get(j), szOutsideText, &szCopies);
		}
	}

	//Virtual in the base it is in now: what the classes under that have of it overrides it, and says so.  Up and
	//abstract, its own class's does too (it stays); up with its body, its own class's leaves.
	if (bResult && psMember->bFunction && (psMember->bAbstract || (psMove->bUp && IsDeclaredVirtual(psMember, psMoving->szText))))
	{
		MarkOverriders(psMember, psMove->bUp ? psMove->asTargets.Get(psMove->uiTarget)->szKey.Text() : psMove->sClass.szKey.Text(),
					   (psMove->bUp && !psMember->bAbstract) ? psMove->sClass.szKey.Text() : NULL, &psMoving->cEdits);
	}

	//Down with its body: the classes under it whose own overrides nothing now (nothing between them and the class
	//it leaves has it, and the class didn't override one above) aren't marked override.
	if (bResult && !psMove->bUp && psMember->bFunction && !psMember->bAbstract)
	{
		UnmarkOrphanedOverriders(psMember, psMove, &psMoving->cEdits);
	}

	//Out of its class, unless it goes up abstract (it stays) or stays abstract (pure).
	if (bResult && !(psMove->bUp && psMember->bAbstract))
	{
		TakeOutMember(psMoving, psMember, szOutsideText, szCopies.Text());
	}
	szCopies.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Hand written assembly's labels for it: its class is the one it goes
// to, where that is one class and its code goes with it (what only its
// declaration goes up for keeps its label).
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::MoveMemberLabels(SIDEMembersMoving* psMoving, SIDEMovedMember* psMember)
{
	SIDEMembersMove*	psMove;
	size				uiUnsure;
	size				j;

	psMove = psMoving->psMove;
	if ((psMoving->uiTargets == 1) && !psMember->bAbstract)
	{
		for (j = 0; j < psMove->asTargets.NumElements(); j++)
		{
			if (psMoving->IsTarget(j))
			{
				psMoving->uiLabels += mpcContent->GetRename()->MoveAssembly(psMember->szKey.Text(), psMove->asTargets.Get(j)->szKey.Text(), &psMoving->cEdits, &uiUnsure);
				psMoving->uiLeft += uiUnsure;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The member into a class it goes to, under its access, and its
// definition outside its class with it.  Nothing if, down, the class
// overrides it already (its own stays).  False if the class's file
// can't be read or has no place for it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::InsertIntoTarget(SIDEMembersMoving* psMoving, SIDEMovedMember* psMember, SIDEMoveClass* psTo, const char* szOutsideText, CChars* pszCopies)
{
	SIDEMembersMove*	psMove;
	CChars				szBefore;
	CChars				szAfter;
	CChars				szDeclaration;
	CChars				szKey;
	const char*			szToText;
	size				uiAt;
	bool				bField;

	psMove = psMoving->psMove;
	szKey.Init();
	AppendMemberKeyIn(psMember, psTo->szKey.Text(), &szKey);
	if (!psMove->bUp && psMember->bFunction && mpcContent->GetCodeModel()->HasSymbol(szKey.Text()))
	{
		//It overrides it already: its own stays.
		szKey.Kill();
		return true;
	}
	szKey.Kill();
	szToText = psMoving->cEdits.GetText(psTo->szFileName.Text());
	szBefore.Init();

	//A field that goes up goes after the class's last field of its access, as Introduce Field puts one; anything
	//else, and a field of a class that has none, at the end of the part with its access.
	bField = szToText && psMove->bUp && !psMember->bFunction && !psMember->bType && FindLastFieldPlace(psTo, szToText, psMember->iAccess, &uiAt);
	szAfter.Init();
	if (!szToText || (psMember->bType && !FindTypePlace(psTo, szToText, psMember->iAccess, &uiAt, &szBefore, &szAfter)) || (!psMember->bType && !bField && !FindInsertPlace(psTo, szToText, psMember->iAccess, &uiAt, &szBefore)))
	{
		szAfter.Kill();
		szBefore.Kill();
		return false;
	}
	szDeclaration.Init();
	if (psMove->bUp && psMember->bAbstract)
	{
		AppendPureText(psMember, psMoving->szText, &szDeclaration);
	}
	else
	{
		AppendDeclarationText(psMove, psMember, psTo, &psMoving->cEdits, &szDeclaration);
	}
	if (psMember->bType)
	{
		szDeclaration.Append('\n');
	}
	else
	{
		RetypeIDEDeclaration(&szDeclaration, szToText, uiAt);
		RealignIDEDeclaration(&szDeclaration, FindIDENameColumn(szToText, uiAt));
	}
	AddIDEMoveInsert(&psMoving->asInserts, psTo->szFileName.Text(), uiAt, psMember->iAccess, szBefore.Text())->Append(szDeclaration);
	if (!szAfter.Empty())
	{
		AddIDEMoveInsert(&psMoving->asInserts, psTo->szFileName.Text(), uiAt, IDE_ACCESS_REST, szAfter.Text());
	}
	szAfter.Kill();
	if (psMove->bUp)
	{
		//A class it names that the base's file declares only below the base (one that derives from it) is
		//declared ahead there too, as Add Member does.
		AddForwardDeclarations(psTo, szToText, szDeclaration.Text(), &psMoving->cEdits);
	}
	szDeclaration.Kill();
	szBefore.Kill();
	PlaceOutsideDefinition(psMoving, psMember, psTo, szOutsideText, pszCopies);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Its definition outside the class, as this class's: at the end of the
// class's source file, or, where that is its own file or there is none,
// with the copies that stay where it was.  Not for a function of a
// template (it is inline), nor one that goes up abstract.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::PlaceOutsideDefinition(SIDEMembersMoving* psMoving, SIDEMovedMember* psMember, SIDEMoveClass* psTo, const char* szOutsideText, CChars* pszCopies)
{
	SIDEMembersMove*	psMove;
	CChars*				pszInsert;
	CChars				szBlock;
	CChars				szDest;
	const char*			szDestText;
	bool				bInline;

	psMove = psMoving->psMove;
	bInline = psMember->bFunction && (psMove->sClass.bTemplate || psTo->bTemplate);
	if (szOutsideText && !bInline && !(psMove->bUp && psMember->bAbstract))
	{
		szDest.Init();
		FindSourceFile(psTo, &szDest);
		szBlock.Init();
		AppendOutsideText(psMove, psMember, psTo, szOutsideText, &szBlock);
		szDestText = szDest.Empty() ? NULL : psMoving->cEdits.GetText(szDest.Text());
		if (!szDestText || (StringInsensitiveCompare(szDest.Text(), psMember->szOutsideFile.Text()) == 0))
		{
			//It stays in its file, where it was.
			pszCopies->Append(pszCopies->Empty() ? "" : "\n\n");
			pszCopies->Append(szBlock);
		}
		else
		{
			pszInsert = AddIDEMoveInsert(&psMoving->asInserts, szDest.Text(), strlen(szDestText), -1, ((szDestText[0] != '\0') && (szDestText[strlen(szDestText) - 1] != '\n')) ? "\n" : "");
			pszInsert->Append("\n\n");
			pszInsert->Append(szBlock);
		}
		szBlock.Kill();
		szDest.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The member out of its class (a pure declaration left for an abstract
// one), and its definition outside the class out of its file, or
// replaced by the copies of it that stay there (szCopies).
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::TakeOutMember(SIDEMembersMoving* psMoving, SIDEMovedMember* psMember, const char* szOutsideText, const char* szCopies)
{
	SIDEMembersMove*	psMove;
	CChars				szDeclaration;
	const char*			szText;
	size				uiStart;
	size				uiEnd;
	size				uiAt;

	psMove = psMoving->psMove;
	szText = psMoving->szText;
	FindIDERangeOffsets(szText, &psMember->sDeclared, &uiStart, &uiEnd);
	if (psMember->bAbstract && psMember->bFunction)
	{
		szDeclaration.Init();
		AppendPureText(psMember, szText, &szDeclaration);
		psMoving->cEdits.GetEdits(psMove->sClass.szFileName.Text())->Replace(FindIDETextOffset(szText, psMember->sDeclared.iLine, 0), FindIDENextLine(szText, uiEnd), szDeclaration.Text());
		szDeclaration.Kill();
	}
	else
	{
		ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);

		//The first thing of its part, with an empty line after it: the line goes too, or the part would start
		//with it ("public:", an empty line, the functions).
		for (uiAt = uiStart; (uiAt > 0) && IsWhitespace(szText[uiAt - 1]); uiAt--)
		{
		}
		if ((uiAt > 0) && ((szText[uiAt - 1] == ':') || (szText[uiAt - 1] == '{')) && (uiStart > 0) && (szText[uiStart - 1] == '\n') &&
			((szText[uiEnd] == '\n') || ((szText[uiEnd] == '\r') && (szText[uiEnd + 1] == '\n'))))
		{
			uiEnd += (szText[uiEnd] == '\r') ? 2 : 1;
		}
		psMoving->cEdits.GetEdits(psMove->sClass.szFileName.Text())->Replace(uiStart, uiEnd, "");
	}
	if (szOutsideText)
	{
		FindIDERangeOffsets(szOutsideText, &psMember->sOutside, &uiStart, &uiEnd);
		if (szCopies[0] == '\0')
		{
			ExtendIDEDeletion(szOutsideText, &uiStart, &uiEnd, true);
			psMoving->cEdits.GetEdits(psMember->szOutsideFile.Text())->Replace(uiStart, uiEnd, "");
		}
		else
		{
			//Where it was: the copies of it that stay in this file.
			for (; (szOutsideText[uiEnd] == ' ') || (szOutsideText[uiEnd] == '\t') || (szOutsideText[uiEnd] == ';'); uiEnd++)
			{
			}
			psMoving->cEdits.GetEdits(psMember->szOutsideFile.Text())->Replace(FindSourceCommentStart(szOutsideText, uiStart), FindIDENextLine(szOutsideText, uiEnd), szCopies);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What goes into the classes put in, and every edit made, if none
// overlap.  False if they do, when nothing is changed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::ApplyMembersMove(SIDEMembersMoving* psMoving)
{
	CArrayIDEMemberQualifiers	asQualifiers;
	SIDEMemberQualifier*		psQualifier;
	SIDEMoveInsert*				psInsert;
	SIDEMoveClass*				psClass;
	CChars						szClassName;
	const char*					szText;
	size						uiAt;
	size						i;
	int							iPass;

	for (iPass = 0; iPass < 2; iPass++)
	{
		for (i = 0; i < psMoving->asInserts.NumElements(); i++)
		{
			psInsert = psMoving->asInserts.Get(i);
			if ((psInsert->iAccess == IDE_ACCESS_REST) == (iPass == 1))
			{
				psMoving->cEdits.GetEdits(psInsert->szFileName.Text())->Insert(psInsert->uiAt, psInsert->szText.Text());
			}
		}
	}

	//A type pushed down, where it is written with the name of the class it left.
	asQualifiers.Init();
	if (!psMoving->psMove->bUp)
	{
		FindQualifiers(psMoving->psMove, &asQualifiers);
	}
	for (i = 0; i < asQualifiers.NumElements(); i++)
	{
		psQualifier = asQualifiers.Get(i);
		psClass = FindQualifierClass(psMoving->psMove, psQualifier);
		szText = psMoving->cEdits.GetText(psQualifier->szFileName.Text());
		if (psClass && szText && !IsMovedText(psMoving->psMove, psQualifier->szFileName.Text(), psQualifier->iLine, psQualifier->iColumn))
		{
			szClassName.Init();
			GetIDESymbolName(psClass->szKey.Text(), &szClassName);
			uiAt = FindIDETextOffset(szText, psQualifier->iLine, psQualifier->iColumn);
			psMoving->cEdits.GetEdits(psQualifier->szFileName.Text())->Replace(uiAt, uiAt + (size)psQualifier->iLength, szClassName.Text());
			szClassName.Kill();
		}
	}
	KillRecords(&asQualifiers);
	FindMemberIncludes(psMoving->psMove, &psMoving->cEdits, NULL);
	if (psMoving->cEdits.HasOverlap())
	{
		return false;
	}
	psMoving->cEdits.Apply();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What was done said: the members, the classes they went from and to,
// and the assembly labels; or that the edits overlapped.  Nothing if
// there was nothing to move or somewhere it goes couldn't be read.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMoveMembers::ShowMembersMovedStatus(SIDEMembersMoving* psMoving, bool bResult, bool bOverlap, CChars* pszStatus)
{
	SIDEMembersMove*	psMove;
	CChars				szMessage;
	size				uiAt;
	size				j;

	psMove = psMoving->psMove;
	if (bOverlap)
	{
		szMessage.Init(psMove->bUp ? "Can't pull the members up: " : "Can't push the members down: ");
		szMessage.Append(IDE_EDITS_OVERLAP)->Append('.');
		mpcContent->ShowStatus(szMessage.Text(), pszStatus);
		szMessage.Kill();
	}
	else if (bResult)
	{
		szMessage.Init(psMove->bUp ? "Pulled " : "Pushed ");
		if (psMoving->uiMoved == 1)
		{
			szMessage.Append(psMoving->szLast);
		}
		else
		{
			szMessage.Append((uint32)psMoving->uiMoved);
			szMessage.Append(" members");
		}
		szMessage.Append(psMove->bUp ? " up from " : " down from ");
		GetIDEScopedName(psMove->sClass.szKey.Text(), &szMessage);
		szMessage.Append(" to ");
		uiAt = 0;
		for (j = 0; j < psMove->asTargets.NumElements(); j++)
		{
			if (psMoving->IsTarget(j))
			{
				szMessage.Append((uiAt > 0) ? ", " : "");
				GetIDEScopedName(psMove->asTargets.Get(j)->szKey.Text(), &szMessage);
				uiAt++;
			}
		}
		if (psMoving->uiLabels > 0)
		{
			AppendIDECount(szMessage.Append("; "), psMoving->uiLabels, " label in assembly changed", " labels in assembly changed");
		}
		if (psMoving->uiLeft > 0)
		{
			AppendIDECount(szMessage.Append("; "), psMoving->uiLeft, " label that may be an overload's left", " labels that may be an overload's left");
		}
		szMessage.Append(".");
		mpcContent->ShowStatus(szMessage.Text(), pszStatus);
		szMessage.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was found, for the checks: the class, where its members can go,
// and each member.
//
//////////////////////////////////////////////////////////////////////////
char* CIDEMoveMembers::PrintMove(SIDEMembersMove* psMove, CChars* pszDest)
{
	SIDEMovedMember*	psMember;
	size				i;

	pszDest->Append(psMove->bUp ? "Pull Members Up: " : "Push Members Down: ");
	pszDest->Append(psMove->sClass.szKey);
	if (!psMove->bMovable)
	{
		pszDest->Append(" can't be: ")->Append(psMove->szWhyNot)->Append('\n');
		return pszDest->Text();
	}
	pszDest->Append(" to");
	for (i = 0; i < psMove->asTargets.NumElements(); i++)
	{
		pszDest->Append((i > 0) ? ", " : " ");
		pszDest->Append(psMove->asTargets.Get(i)->szKey);
		pszDest->Append(psMove->asTargets.Get(i)->bTemplate ? " (template)" : "");
	}
	pszDest->Append('\n');
	for (i = 0; i < psMove->apsMembers.NumElements(); i++)
	{
		psMember = psMove->apsMembers.GetPtr(i);
		pszDest->Append("  ")->Append(gaszIDEAccess[psMember->iAccess])->Append(psMember->bFunction ? " function " : (psMember->bType ? " type " : " field "))->Append(psMember->szName);
		if (psMember->bOutside)
		{
			pszDest->Append(", defined in ")->Append(FindPathFileName(psMember->szOutsideFile.Text()));
		}
		pszDest->Append(psMember->bChosen ? ", chosen" : "");
		if (!psMember->szWhyNot.Empty())
		{
			pszDest->Append(", can't be moved: ")->Append(psMember->szWhyNot);
		}
		pszDest->Append('\n');
	}
	return pszDest->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// A class's members in a table of pDialog's: a tick (szTick heads it) for each that goes, its name with why it
// can't, and, unless szAbstract is NULL, a second tick for each function that is declared abstract.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CTable> CreateIDEMembersTable(Ptr<CDialog> pDialog, CArrayIDEMovedMembers* papsMembers, const char* szTick, const char* szAbstract)
{
	Ptr<CTable>			pMembers;
	SIDEMovedMember*	psMember;
	CChars				szLabel;
	size				i;

	pMembers = pDialog->CreateTable();
	pMembers->AddColumn(szTick, TCK_Tick, 0);
	pMembers->AddColumn("Member", TCK_Text, 1);
	if (szAbstract)
	{
		pMembers->AddColumn(szAbstract, TCK_Tick, 0);
	}
	pMembers->SetColumnEditable(IDE_MEMBERS_COLUMN_NAME, false);
	for (i = 0; i < papsMembers->NumElements(); i++)
	{
		psMember = papsMembers->GetPtr(i);
		szLabel.Init(psMember->szName);
		if (!psMember->szWhyNot.Empty())
		{
			szLabel.Append("  (")->Append(psMember->szWhyNot)->Append(")");
		}
		pMembers->AddRow();
		pMembers->SetCellTicked((int32)i, IDE_MEMBERS_COLUMN_MOVE, psMember->bChosen);
		pMembers->SetCellEditable((int32)i, IDE_MEMBERS_COLUMN_MOVE, psMember->szWhyNot.Empty());
		pMembers->SetCellText((int32)i, IDE_MEMBERS_COLUMN_NAME, szLabel.Text());
		if (szAbstract)
		{
			pMembers->SetCellTicked((int32)i, IDE_MEMBERS_COLUMN_ABSTRACT, psMember->bAbstract);
			pMembers->SetCellEditable((int32)i, IDE_MEMBERS_COLUMN_ABSTRACT, psMember->bFunction && psMember->szWhyNot.Empty());
		}
		szLabel.Kill();
	}
	pMembers->SetVisibleRows((papsMembers->NumElements() < IDE_MEMBERS_VISIBLE_ROWS) ? (int32)papsMembers->NumElements() : IDE_MEMBERS_VISIBLE_ROWS);
	pMembers->SetAlignment(CSH_Stretch, CSV_Top);
	return pMembers;
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog: where the members go (Up: one of the base classes; Down:
// the deriving classes, each ticked), and the members in a table, as
// IntelliJ's: a tick for each that is to be moved, its name, and for a
// function a tick if it is to be abstract.  A member that can't be moved
// says why after its name, and its tick can't be changed.  False if it
// is cancelled.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::ShowDialog(SIDEMembersMove* psMove)
{
	CArrayTemplatePtr<CCheckBox>	apcTargets;
	Ptr<CTable>						pMembers;
	Ptr<CComboBox>					pTarget;
	Ptr<CCheckBox>					pBox;
	SIDEMovedMember*				psMember;
	const char**					aszTargets;
	CChars							szTitle;
	size							i;
	bool							bOK;

	szTitle.Init(psMove->bUp ? "Pull Members Up from " : "Push Members Down from ");
	GetIDEScopedName(psMove->sClass.szKey.Text(), &szTitle);
	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), szTitle.Text());
	szTitle.Kill();

	apcTargets.Init();
	if (psMove->bUp)
	{
		aszTargets = (const char**)malloc(psMove->asTargets.NumElements() * sizeof(char*));
		for (i = 0; i < psMove->asTargets.NumElements(); i++)
		{
			aszTargets[i] = psMove->asTargets.Get(i)->szKey.Text();
		}
		pTarget = mpDialog->AddComboBox("To class:", aszTargets, psMove->asTargets.NumElements(), (int)psMove->uiTarget);
		free(aszTargets);
	}
	else
	{
		mpDialog->AddDivider("To classes");
		for (i = 0; i < psMove->asTargets.NumElements(); i++)
		{
			pBox = mpDialog->AddCheckBox(psMove->asTargets.Get(i)->szKey.Text(), psMove->asTargets.Get(i)->bChosen);
			apcTargets.Add(&pBox);
		}
	}
	mpDialog->AddDivider("Members");
	pMembers = CreateIDEMembersTable(mpDialog, &psMove->apsMembers, "Move", psMove->bUp ? "Make abstract" : "Keep abstract");
	if (psMove->apsMembers.NumElements() > 0)
	{
		pMembers->SelectCell(0, IDE_MEMBERS_COLUMN_MOVE);
	}
	mpDialog->AddEditor(NULL, pMembers);
	pBox = NULL;
	mpDialog->SetOKCaption("Refactor");
	bOK = mpDialog->Show(560);
	if (bOK)
	{
		if (psMove->bUp)
		{
			psMove->uiTarget = (size)pTarget->GetSelected();
		}
		for (i = 0; i < apcTargets.NumElements(); i++)
		{
			psMove->asTargets.Get(i)->bChosen = apcTargets.GetPtr(i)->IsTicked();
		}
		for (i = 0; i < psMove->apsMembers.NumElements(); i++)
		{
			psMember = psMove->apsMembers.GetPtr(i);
			psMember->bChosen = pMembers->IsCellTicked((int32)i, IDE_MEMBERS_COLUMN_MOVE);
			psMember->bAbstract = psMember->bChosen && psMember->bFunction && pMembers->IsCellTicked((int32)i, IDE_MEMBERS_COLUMN_ABSTRACT);
		}
	}
	apcTargets.Kill();
	pMembers = NULL;
	pTarget = NULL;
	mpDialog = NULL;
	return bOK;
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ's Pull Members Up (bUp) or Push Members Down for the class at
// the caret: its dialog, then, if anything stands in the way, Problems
// Detected, and then the move.  False if nothing was moved.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMoveMembers::ShowMove(bool bUp)
{
	SIDEMembersMove	sMove;
	CArrayChars		aszConflicts;
	CChars			szMessage;
	bool			bResult;

	sMove.Init();
	if (!FindMove(bUp, &sMove))
	{
		mpcContent->ShowStatus(bUp ? "There is no class at the caret to pull members up from." : "There is no class at the caret to push members down from.");
		sMove.Kill();
		return false;
	}
	if (!sMove.bMovable)
	{
		szMessage.Init();
		GetIDEScopedName(sMove.sClass.szKey.Text(), &szMessage);
		szMessage.Append(bUp ? "'s members up" : "'s members down");
		mpcContent->ShowCannot(bUp ? "pull " : "push ", szMessage.Text(), sMove.szWhyNot.Text());
		szMessage.Kill();
		sMove.Kill();
		return false;
	}
	bResult = ShowDialog(&sMove);
	if (bResult)
	{
		aszConflicts.Init();
		FindConflicts(&sMove, &aszConflicts);
		bResult = (aszConflicts.NumElements() == 0) || mpcContent->GetConflicts()->ShowConflicts(&aszConflicts);
		aszConflicts.Kill();
		bResult = bResult && Move(&sMove);
	}
	sMove.Kill();
	return bResult;
}
