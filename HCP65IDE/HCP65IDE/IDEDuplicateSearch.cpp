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
#include "BaseLib/Timer.h"
#include "BaseLib/FileUtil.h"
#include "IDEContent.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "IDEDuplicateSearch.h"


#define IDE_DUPLICATES_WHAT_LENGTH			60		//The most of an expression the title shows.


//The variables and parameters of a function of a unit searched, found once.
struct SIDEFunctionLocals
{
	CCPPSyntaxFunctionDefinition*	pcFunction;
	CArrayChars						aszNames;
};


typedef CArrayTemplate<SIDEFunctionLocals>	CArrayIDEFunctionLocals;


//Collects the blocks under a node (AddBlocks and SearchUnit): its own first.
class CIDEBlockFinder : public CCPPSyntaxChildVisitor
{
public:
	CArrayTemplatePtr<CCPPSyntaxCompoundStatement>	mapcBlocks;

	void	Visit(CCPPSyntax* pcChild) override
	{
		Look(pcChild);
	}

	void	Look(CCPPSyntax* pcNode)
	{
		if (pcNode->GetKind() == CPPS_CompoundStatement)
		{
			mapcBlocks.Add((CCPPSyntaxCompoundStatement*)pcNode);
		}
		pcNode->VisitFields(this);
	}
};


static int CompareIDEDuplicateGroups(const void* pv1, const void* pv2)
{
	SIDEDuplicateGroup*	ps1;
	SIDEDuplicateGroup*	ps2;

	ps1 = (SIDEDuplicateGroup*)pv1;
	ps2 = (SIDEDuplicateGroup*)pv2;
	if (ps1->bWhole != ps2->bWhole)
	{
		return ps1->bWhole ? -1 : 1;
	}
	if (ps1->uiTokens != ps2->uiTokens)
	{
		return (ps1->uiTokens > ps2->uiTokens) ? -1 : 1;
	}
	return (ps1->iFirstToken < ps2->iFirstToken) ? -1 : ((ps1->iFirstToken > ps2->iFirstToken) ? 1 : 0);
}


static int CompareIDEDuplicatePlaces(const void* pv1, const void* pv2)
{
	SIDEDuplicatePlace*	ps1;
	SIDEDuplicatePlace*	ps2;

	ps1 = (SIDEDuplicatePlace*)pv1;
	ps2 = (SIDEDuplicatePlace*)pv2;
	if (ps1->uiGroup != ps2->uiGroup)
	{
		return (ps1->uiGroup < ps2->uiGroup) ? -1 : 1;
	}
	if (ps1->uiFile != ps2->uiFile)
	{
		return (ps1->uiFile < ps2->uiFile) ? -1 : 1;
	}
	if (ps1->iLine != ps2->iLine)
	{
		return (ps1->iLine < ps2->iLine) ? -1 : 1;
	}
	return (ps1->iColumn < ps2->iColumn) ? -1 : ((ps1->iColumn > ps2->iColumn) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// paszFiles, pasGroups and pasPlaces are where what is found goes
// (CIDEDuplicates' lists: it outlives a search).
//
//////////////////////////////////////////////////////////////////////////
//noinspection MemberNotInitialised: Parse makes mcUnit and sets mbParsed, and Stop frees it.
void CIDEDuplicateSearch::Init(CIDEContent* pcContent, CArrayChars* paszFiles, CArrayIDEDuplicateGroups* pasGroups, CArrayIDEDuplicatePlaces* pasPlaces)
{
	mpcContent = pcContent;
	mpaszFiles = paszFiles;
	mpasGroups = pasGroups;
	mpasPlaces = pasPlaces;
	mszFile.Init();
	mbLiteralsFree = false;
	muiMinimumStatements = 0;
	muiMinimumTokens = 0;
	mbParsed = false;
	mcMatcher.Init(NULL, NULL, false);
	meKind = IDK_Function;
	maszFree.Init();
	maszFixed.Init();
	maiRequired.Init();
	masStatements.Init();
	maiBlockStarts.Init();
	muiSelectedFirst = 0;
	muiSelectedCount = 0;
	miFunctionFirst = -1;
	miFunctionLast = -1;
	mszWhat.Init();
	maszToSearch.Init();
	muiNextFile = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::Kill(void)
{
	Stop();
	maszToSearch.Kill();
	mszWhat.Kill();
	maiBlockStarts.Kill();
	masStatements.Kill();
	maiRequired.Kill();
	maszFixed.Kill();
	maszFree.Kill();
	mszFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The search of pcScope's files (the workspace's project files in it, C
// and C++ ones) begins, for what Parse found, with its literals free or
// not, and runs of at least uiMinimumStatements statements and
// uiMinimumTokens tokens.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::Begin(CIDEScope* pcScope, bool bLiteralsFree, size uiMinimumStatements, size uiMinimumTokens)
{
	CIDECodeModel*	pcModel;
	const char*		szFile;
	size			i;

	mbLiteralsFree = bLiteralsFree;
	muiMinimumStatements = uiMinimumStatements;
	muiMinimumTokens = uiMinimumTokens;
	mcMatcher.Init(&mcUnit, &maszFree, mbLiteralsFree);
	FindRequired();

	pcModel = mpcContent->GetCodeModel();
	maszToSearch.ReInit();
	for (i = 0; i < pcModel->NumProjectFiles(); i++)
	{
		szFile = pcModel->GetProjectFile(i);
		if ((FindSourceFileKind(szFile) != SFK_Other) && pcScope->Contains(mpcContent, szFile))
		{
			maszToSearch.Add(szFile);
		}
	}
	muiNextFile = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Files are searched until iUntil (GetDebugTickCount): false when there
// are no more (Finish).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicateSearch::SearchSome(int64 iUntil)
{
	do
	{
		if (muiNextFile >= maszToSearch.NumElements())
		{
			return false;
		}
		SearchFile(maszToSearch.GetText(muiNextFile));
		muiNextFile++;
	}
	while (GetDebugTickCount() < iUntil);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What was found is put in order: places inside others of the same
// group's go, and they are sorted.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::Finish(void)
{
	RemoveContainedPlaces();
	SortPlaces();
}


//////////////////////////////////////////////////////////////////////////
//
// What was being looked for is let go of, and what was parsed for it.
// What was found stays.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::Stop(void)
{
	if (mbParsed)
	{
		mcMatcher.Kill();
		mcUnit.Kill();
		mbParsed = false;
	}
	maszToSearch.ReInit();
	muiNextFile = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicateSearch::IsParsed(void) const { return mbParsed; }
EIDEDuplicatesKind CIDEDuplicateSearch::GetKind(void) const { return meKind; }
const char* CIDEDuplicateSearch::GetWhat(void) { return mszWhat.Text(); }
size CIDEDuplicateSearch::NumSearched(void) const { return muiNextFile; }
size CIDEDuplicateSearch::NumToSearch(void) const { return maszToSearch.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// What is looked for, from where CIDEDuplicates::TakeWhat said: the file parsed into
// mcUnit, and the statements (or the expression) with the names they
// must be written with and the function's variables and parameters,
// which they needn't.  pszWhyNot says why not if there is nothing there
// to look for.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicateSearch::Parse(const char* szFile, int32 iLine, int32 iColumn, int32 iEndLine, int32 iEndColumn, bool bLiteralsFree, CChars* pszWhyNot)
{
	CCPPSyntax*						pcNode;
	CCPPSyntaxFunctionDefinition*	pcFunction;
	int32							iFirst;
	int32							iLast;

	mszFile.Set(szFile);
	mbLiteralsFree = bLiteralsFree;
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	mcUnit.Init();
	mbParsed = true;
	if (!mcUnit.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), mszFile.Text(), false) || !mcUnit.GetTree()->GetRoot())
	{
		pszWhyNot->Set("the file isn't a project's, or can't be parsed");
		return false;
	}
	maszFree.ReInit();
	maszFixed.ReInit();
	maiRequired.ReInit();
	masStatements.ReInit();
	maiBlockStarts.ReInit();
	mszWhat.Clear();

	if ((iLine != iEndLine) || (iColumn != iEndColumn))
	{
		if (!mcUnit.FindTokensIn(iLine, iColumn, iEndLine, iEndColumn, &iFirst, &iLast))
		{
			pszWhyNot->Set("nothing of the file's is selected");
			return false;
		}
		return FindSelected(iFirst, iLast, pszWhyNot);
	}

	pcNode = mcUnit.FindNodeAt(iLine, iColumn);
	pcFunction = pcNode ? (CCPPSyntaxFunctionDefinition*)mcUnit.FindAncestor(pcNode, CPPS_FunctionDefinition) : NULL;
	if (!pcFunction || !pcFunction->mpcBody || (pcFunction->mpcBody->GetKind() != CPPS_CompoundStatement))
	{
		pszWhyNot->Set("select an expression or statements, or put the caret in a function");
		return false;
	}
	return FindFunction(pcFunction, pszWhyNot);
}


//////////////////////////////////////////////////////////////////////////
//
// The selection, the tokens iFirst to iLast: an expression, or whole
// statements of one block (as Extract Method takes them).  The function
// it is in has its variables and parameters, if it is in one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicateSearch::FindSelected(int32 iFirst, int32 iLast, CChars* pszWhyNot)
{
	CCPPSyntax*						pcStart;
	CCPPSyntax*						pcNode;
	CCPPSyntax*						pcParent;
	CCPPSyntaxCompoundStatement*	pcBlock;
	CCPPSyntaxCompoundStatement*	pcCandidate;
	CCPPSyntaxFunctionDefinition*	pcFunction;
	SIDEDuplicateStatement*			psStatement;
	SCPPSyntaxRange					sRange;
	CTextFile						cFile;
	CChars							szText;
	const char*						szFileText;
	size							uiLength;
	size							i;
	size							j;

	pcStart = mcUnit.FindNodeOfTokens(iFirst, iFirst);
	pcFunction = pcStart ? (CCPPSyntaxFunctionDefinition*)mcUnit.FindAncestor(pcStart, CPPS_FunctionDefinition) : NULL;
	if (pcFunction)
	{
		FindCPPFunctionLocals(mcUnit.GetTokeniser(), pcFunction, &maszFree);
		miFunctionFirst = pcFunction->miFirstToken;
		miFunctionLast = pcFunction->miLastToken;
	}
	else
	{
		miFunctionFirst = -1;
		miFunctionLast = -1;
	}

	//An expression.
	pcNode = mcUnit.FindNodeOfTokens(iFirst, iLast);
	while (pcNode && !mcUnit.IsExpression(pcNode) && pcNode->mpcParent && (pcNode->mpcParent->miFirstToken == iFirst) && (pcNode->mpcParent->miLastToken == iLast))
	{
		pcNode = pcNode->mpcParent;
	}
	if (pcNode && mcUnit.IsExpression(pcNode) && (pcNode->miFirstToken == iFirst) && (pcNode->miLastToken == iLast))
	{
		meKind = IDK_Expression;
		psStatement = masStatements.Add();
		psStatement->uiBlock = MAX_SIZE;
		psStatement->uiIndex = 0;
		psStatement->iFirstToken = iFirst;
		psStatement->iLastToken = iLast;
		psStatement->uiStatements = 0;
		AddFixedNames(iFirst, iLast);
		szText.Init();
		cFile.Init();
		szFileText = NULL;
		if (mcUnit.GetTokensRange(iFirst, iLast, &sRange) && mpcContent->GetDocuments()->GetFileText(mszFile.Text(), &cFile, &szFileText, &uiLength) && szFileText)
		{
			AppendIDERangeText(szFileText, &sRange, &szText);
		}
		else
		{
			mcUnit.AppendTokens(iFirst, iLast, &szText);
		}
		cFile.Kill();
		szText.Replace('\n', ' ');
		szText.Replace('\t', ' ');
		if (szText.Length() > IDE_DUPLICATES_WHAT_LENGTH)
		{
			szText.SetLength(IDE_DUPLICATES_WHAT_LENGTH);
			szText.Append("...");
		}
		mszWhat.Append('\'')->Append(szText)->Append('\'');
		szText.Kill();
		mcMatcher.Init(&mcUnit, &maszFree, mbLiteralsFree);
		return true;
	}

	//Statements of one block: the block's are block 0.
	pcBlock = NULL;
	for (pcParent = pcStart; pcParent && !pcBlock; pcParent = pcParent->mpcParent)
	{
		if (pcParent->GetKind() != CPPS_CompoundStatement)
		{
			continue;
		}
		pcCandidate = (CCPPSyntaxCompoundStatement*)pcParent;
		for (i = 0; !pcBlock && (i < pcCandidate->macpStatements.NumElements()); i++)
		{
			if (pcCandidate->macpStatements.GetPtr(i)->miFirstToken != iFirst)
			{
				continue;
			}
			for (j = i; !pcBlock && (j < pcCandidate->macpStatements.NumElements()); j++)
			{
				if (pcCandidate->macpStatements.GetPtr(j)->miLastToken == iLast)
				{
					pcBlock = pcCandidate;
					muiSelectedFirst = i;
					muiSelectedCount = j - i + 1;
				}
			}
		}
	}
	if (!pcBlock || !mcUnit.GetTokensRange(iFirst, iLast, &sRange))
	{
		pszWhyNot->Set("the selection isn't an expression, or whole statements of one block");
		return false;
	}
	meKind = IDK_Statements;
	AddBlocks(pcBlock);
	AddFixedNames(iFirst, iLast);
	mszWhat.Append("the statements at line ")->Append(sRange.iLine + 1);
	if (sRange.iEndLine > sRange.iLine)
	{
		mszWhat.Append(" to ")->Append(sRange.iEndLine + 1);
	}
	mcMatcher.Init(&mcUnit, &maszFree, mbLiteralsFree);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The function the caret is in: each of its blocks' statements, its body
// block 0, with its variables and parameters.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicateSearch::FindFunction(CCPPSyntaxFunctionDefinition* pcFunction, CChars* pszWhyNot)
{
	meKind = IDK_Function;
	FindCPPFunctionLocals(mcUnit.GetTokeniser(), pcFunction, &maszFree);
	miFunctionFirst = pcFunction->miFirstToken;
	miFunctionLast = pcFunction->miLastToken;
	AddBlocks(pcFunction->mpcBody);
	if (masStatements.NumElements() == 0)
	{
		pszWhyNot->Set("the function has no statements");
		return false;
	}
	AddFixedNames(pcFunction->mpcBody->miFirstToken, pcFunction->mpcBody->miLastToken);
	AppendFunctionName(pcFunction, &mszWhat);
	mcMatcher.Init(&mcUnit, &maszFree, mbLiteralsFree);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The blocks under pcNode (it first, if it is one), each a block of what
// is looked for with its statements.  Only the first is taken for
// selected statements: what is in them is matched as part of them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::AddBlocks(CCPPSyntax* pcNode)
{
	CIDEBlockFinder					cFinder;
	CCPPSyntaxCompoundStatement*	pcBlock;
	CCPPSyntax*						pcStatement;
	SIDEDuplicateStatement*			psStatement;
	size							uiBlocks;
	size							i;
	size							j;

	cFinder.mapcBlocks.Init();
	cFinder.Look(pcNode);
	uiBlocks = (meKind == IDK_Statements) ? 1 : cFinder.mapcBlocks.NumElements();
	for (i = 0; (i < uiBlocks) && (i < cFinder.mapcBlocks.NumElements()); i++)
	{
		pcBlock = cFinder.mapcBlocks.GetPtr(i);
		maiBlockStarts.Add((int)masStatements.NumElements());
		for (j = 0; j < pcBlock->macpStatements.NumElements(); j++)
		{
			pcStatement = pcBlock->macpStatements.GetPtr(j);
			psStatement = masStatements.Add();
			psStatement->uiBlock = maiBlockStarts.NumElements() - 1;
			psStatement->uiIndex = j;
			psStatement->iFirstToken = pcStatement->miFirstToken;
			psStatement->iLastToken = pcStatement->miLastToken;
			psStatement->uiStatements = CountCPPStatements(pcStatement);
		}
	}
	cFinder.mapcBlocks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The names the tokens iFirst to iLast are written with that aren't the
// function's own, once each: a file that has none of what a statement
// is written with can't have it written again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::AddFixedNames(int32 iFirst, int32 iLast)
{
	CIDEDuplicateMatcher	cMatcher;
	SPreprocessedToken*		psSource;
	int32					iToken;

	cMatcher.Init(&mcUnit, &maszFree, false);
	for (iToken = iFirst; iToken <= iLast; iToken++)
	{
		if (cMatcher.IsFixedIdentifier(iToken))
		{
			psSource = mcUnit.GetTokeniser()->GetSource(mcUnit.GetTokeniser()->Get((size)iToken));
			if (psSource && (maszFixed.GetIndex(psSource->szText, psSource->uiLength) == ARRAY_ELEMENT_NOT_FOUND))
			{
				maszFixed.Add(psSource->szText, 0, psSource->uiLength);
			}
		}
	}
	cMatcher.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The function's name as it is written: "CMix::Sum".
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::AppendFunctionName(CCPPSyntaxFunctionDefinition* pcFunction, CChars* pszDest)
{
	CCPPSyntaxName*	pcName;

	pcName = pcFunction->mpcDeclarator ? pcFunction->mpcDeclarator->GetName() : NULL;
	if (pcName && (pcName->miFirstToken >= 0))
	{
		mcUnit.AppendTokens(pcName->miFirstToken, pcName->miLastToken, pszDest);
	}
	else
	{
		pszDest->Append("the function");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The sets of names a file must have all of one of to have something
// looked for written in it: an expression's or the selected statements'
// names; for a function, its whole body's, and for each of its
// statements those of the smallest run from it that is big enough to be
// listed.  Any run listed starts with one of those.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::FindRequired(void)
{
	SIDEDuplicateStatement*	psFirst;
	SIDEDuplicateStatement*	psLast;
	size					uiBlock;
	size					uiCount;
	size					uiStatements;
	size					p;
	size					q;

	maiRequired.ReInit();
	if (meKind == IDK_Expression)
	{
		AddRequired(masStatements.Get(0)->iFirstToken, masStatements.Get(0)->iLastToken);
		return;
	}
	if (meKind == IDK_Statements)
	{
		AddRequired(GetStatement(0, muiSelectedFirst)->iFirstToken, GetStatement(0, muiSelectedFirst + muiSelectedCount - 1)->iLastToken);
		return;
	}

	uiCount = NumBlockStatements(0);
	if (uiCount > 0)
	{
		AddRequired(GetStatement(0, 0)->iFirstToken, GetStatement(0, uiCount - 1)->iLastToken);
	}
	for (uiBlock = 0; uiBlock < maiBlockStarts.NumElements(); uiBlock++)
	{
		uiCount = NumBlockStatements(uiBlock);
		for (p = 0; p < uiCount; p++)
		{
			psFirst = GetStatement(uiBlock, p);
			uiStatements = 0;
			for (q = p; q < uiCount; q++)
			{
				psLast = GetStatement(uiBlock, q);
				uiStatements += psLast->uiStatements;
				if ((uiStatements >= muiMinimumStatements) && ((size)(psLast->iLastToken - psFirst->iFirstToken + 1) >= muiMinimumTokens))
				{
					AddRequired(psFirst->iFirstToken, psLast->iLastToken);
					break;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A set of names a file may need all of: those the tokens iFirst to
// iLast must be written with (a name may be in it twice).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::AddRequired(int32 iFirst, int32 iLast)
{
	SPreprocessedToken*	psSource;
	size				uiName;
	int32				iToken;

	for (iToken = iFirst; iToken <= iLast; iToken++)
	{
		if (mcMatcher.IsFixedIdentifier(iToken))
		{
			psSource = mcUnit.GetTokeniser()->GetSource(mcUnit.GetTokeniser()->Get((size)iToken));
			uiName = psSource ? maszFixed.GetIndex(psSource->szText, psSource->uiLength) : ARRAY_ELEMENT_NOT_FOUND;
			if (uiName != ARRAY_ELEMENT_NOT_FOUND)
			{
				maiRequired.Add((int)uiName);
			}
		}
	}
	maiRequired.Add(-1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file's text could have something looked for written in it:
// it has every name of one of the sets (FindRequired), as text, so it may
// only seem to.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicateSearch::MightBeIn(const char* szText)
{
	CArrayInt	aiHas;
	size		i;
	int			iName;
	bool		bAll;

	aiHas.Init();
	for (i = 0; i < maszFixed.NumElements(); i++)
	{
		aiHas.Add(strstr(szText, maszFixed.GetText(i)) ? 1 : 0);
	}
	bAll = true;
	for (i = 0; i < maiRequired.NumElements(); i++)
	{
		iName = maiRequired.GetValue(i);
		if (iName < 0)
		{
			if (bAll)
			{
				aiHas.Kill();
				return true;
			}
			bAll = true;
		}
		else if (aiHas.GetValue((size)iName) == 0)
		{
			bAll = false;
		}
	}
	aiHas.Kill();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A file of the scope: its text, as its editor has it if it is open, is
// looked at first, and only if it might have something is it parsed and
// searched.  The file looked from is searched as it was parsed for what
// is looked for.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::SearchFile(const char* szFileName)
{
	CIDERefactorUnit	cUnit;
	CTextFile			cFile;
	const char*			szText;
	size				uiLength;
	bool				bMight;

	cFile.Init();
	bMight = mpcContent->GetDocuments()->GetFileText(szFileName, &cFile, &szText, &uiLength) && szText && MightBeIn(szText);
	cFile.Kill();
	if (!bMight)
	{
		return;
	}
	if (StringInsensitiveCompare(szFileName, mszFile.Text()) == 0)
	{
		SearchUnit(&mcUnit, szFileName);
		return;
	}
	cUnit.Init();
	if (cUnit.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), szFileName, false) && cUnit.GetTree()->GetRoot())
	{
		SearchUnit(&cUnit, szFileName);
	}
	cUnit.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A parsed file: its expressions, or each of its blocks (with the
// variables and parameters of the function it is in, which can stand
// for the function looked from's), is compared with what is looked for.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::SearchUnit(CIDERefactorUnit* pcUnit, const char* szFileName)
{
	CIDEBlockFinder					cFinder;
	CArrayIDEFunctionLocals			asLocals;
	SIDEFunctionLocals*				psLocals;
	CCPPSyntaxCompoundStatement*	pcBlock;
	CCPPSyntaxFunctionDefinition*	pcFunction;
	size							i;
	size							j;

	if (meKind == IDK_Expression)
	{
		SearchExpressions(pcUnit, szFileName);
		return;
	}

	cFinder.mapcBlocks.Init();
	cFinder.Look(pcUnit->GetTree()->GetRoot());
	asLocals.Init();
	for (i = 0; i < cFinder.mapcBlocks.NumElements(); i++)
	{
		pcBlock = cFinder.mapcBlocks.GetPtr(i);
		if ((pcBlock->macpStatements.NumElements() == 0) || !IsIDETokenOfFile(pcUnit, pcBlock->miFirstToken))
		{
			continue;
		}
		pcFunction = (CCPPSyntaxFunctionDefinition*)pcUnit->FindAncestor(pcBlock, CPPS_FunctionDefinition);
		psLocals = NULL;
		for (j = 0; pcFunction && !psLocals && (j < asLocals.NumElements()); j++)
		{
			if (asLocals.Get(j)->pcFunction == pcFunction)
			{
				psLocals = asLocals.Get(j);
			}
		}
		if (pcFunction && !psLocals)
		{
			psLocals = asLocals.Add();
			psLocals->pcFunction = pcFunction;
			psLocals->aszNames.Init();
			FindCPPFunctionLocals(pcUnit->GetTokeniser(), pcFunction, &psLocals->aszNames);
		}
		SearchBlock(pcUnit, szFileName, pcBlock, psLocals ? &psLocals->aszNames : NULL);
	}
	for (i = 0; i < asLocals.NumElements(); i++)
	{
		asLocals.Get(i)->aszNames.Kill();
	}
	asLocals.Kill();
	cFinder.mapcBlocks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The expressions of the unit that are as many tokens as the one looked
// for, compared with it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::SearchExpressions(CIDERefactorUnit* pcUnit, const char* szFileName)
{
	CIDEDuplicatePlaceFinder		cFinder;
	CCPPSyntax*						pcNode;
	CCPPSyntaxFunctionDefinition*	pcFunction;
	SIDEDuplicateStatement*			psExpression;
	CArrayInt						aiFirsts;
	CArrayChars						aszThere;
	CArrayChars						aszNames;
	size							i;
	int32							iTokens;
	int32							iAt;

	psExpression = masStatements.Get(0);
	iTokens = psExpression->iLastToken - psExpression->iFirstToken + 1;
	aiFirsts.Init();
	cFinder.mpcUnit = pcUnit;
	cFinder.mpaiFirsts = &aiFirsts;
	cFinder.miTokens = iTokens;
	cFinder.mbExpression = true;
	pcUnit->GetTree()->GetRoot()->VisitFields(&cFinder);
	aszNames.Init();
	for (i = 0; i < aiFirsts.NumElements(); i++)
	{
		iAt = aiFirsts.GetValue(i);
		if (!IsIDETokenOfFile(pcUnit, iAt) || IsOwnPlace(pcUnit, iAt, iAt + iTokens - 1, psExpression->iFirstToken, psExpression->iLastToken))
		{
			continue;
		}
		pcNode = pcUnit->FindNodeOfTokens(iAt, iAt);
		pcFunction = pcNode ? (CCPPSyntaxFunctionDefinition*)pcUnit->FindAncestor(pcNode, CPPS_FunctionDefinition) : NULL;
		aszThere.Init();
		if (pcFunction)
		{
			FindCPPFunctionLocals(pcUnit->GetTokeniser(), pcFunction, &aszThere);
		}
		mcMatcher.StartNames(&aszNames);
		if (mcMatcher.Match(psExpression->iFirstToken, iTokens, pcUnit, iAt, &aszThere, &aszNames))
		{
			AddPlace(pcUnit, szFileName, iAt, iAt + iTokens - 1, true, MAX_SIZE, 0, 1);
		}
		aszThere.Kill();
	}
	aszNames.Kill();
	aiFirsts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A block of the unit, compared with each block of what is looked for.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::SearchBlock(CIDERefactorUnit* pcUnit, const char* szFileName, CCPPSyntaxCompoundStatement* pcBlock, CArrayChars* paszFreeThere)
{
	size	uiBlock;

	for (uiBlock = 0; uiBlock < maiBlockStarts.NumElements(); uiBlock++)
	{
		SearchRuns(pcUnit, szFileName, pcBlock, paszFreeThere, uiBlock, (size)maiBlockStarts.GetValue(uiBlock), NumBlockStatements(uiBlock));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The runs of statements of block uiBlock (uiCount of them from
// masStatements' uiFirst) that pcBlock's statements are, from each of
// its statements on.  Selected statements are found only whole.  A
// function's are found from each of its statements, as many as are the
// same: a run already found isn't found again from its second statement,
// a place inside the function looked from is found only after the run it
// is the same as (not both ways round), and a run smaller than the
// minimums isn't listed, unless it is the function's whole body, written
// as the whole body of another.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::SearchRuns(CIDERefactorUnit* pcUnit, const char* szFileName, CCPPSyntaxCompoundStatement* pcBlock, CArrayChars* paszFreeThere, size uiBlock, size uiFirst, size uiCount)
{
	uint8*					puiCovered;
	SIDEDuplicateStatement*	psFirst;
	SIDEDuplicateStatement*	psLast;
	size					uiThere;
	size					uiStatements;
	size					uiTokens;
	size					uiRun;
	size					p;
	size					c;
	size					k;
	int32					iAtFirst;
	int32					iAtLast;
	bool					bWhole;

	uiThere = pcBlock->macpStatements.NumElements();
	if (meKind == IDK_Statements)
	{
		for (c = 0; c < uiThere; c++)
		{
			uiRun = MatchRun(pcUnit, pcBlock, c, paszFreeThere, uiFirst + muiSelectedFirst, muiSelectedCount);
			if (uiRun == muiSelectedCount)
			{
				psFirst = masStatements.Get(uiFirst + muiSelectedFirst);
				psLast = masStatements.Get(uiFirst + muiSelectedFirst + uiRun - 1);
				iAtFirst = pcBlock->macpStatements.GetPtr(c)->miFirstToken;
				iAtLast = pcBlock->macpStatements.GetPtr(c + uiRun - 1)->miLastToken;
				if (!IsOwnPlace(pcUnit, iAtFirst, iAtLast, psFirst->iFirstToken, psLast->iLastToken))
				{
					AddPlace(pcUnit, szFileName, iAtFirst, iAtLast, true, uiBlock, muiSelectedFirst, uiRun);
				}
			}
		}
		return;
	}

	puiCovered = (uint8*)calloc(uiCount * uiThere + 1, 1);
	for (p = 0; p < uiCount; p++)
	{
		for (c = 0; c < uiThere; c++)
		{
			if (puiCovered[p * uiThere + c])
			{
				continue;
			}
			uiRun = MatchRun(pcUnit, pcBlock, c, paszFreeThere, uiFirst + p, uiCount - p);
			for (k = 0; k < uiRun; k++)
			{
				puiCovered[(p + k) * uiThere + c + k] = 1;
			}
			if (uiRun == 0)
			{
				continue;
			}
			psFirst = masStatements.Get(uiFirst + p);
			psLast = masStatements.Get(uiFirst + p + uiRun - 1);
			iAtFirst = pcBlock->macpStatements.GetPtr(c)->miFirstToken;
			iAtLast = pcBlock->macpStatements.GetPtr(c + uiRun - 1)->miLastToken;
			if (IsOwnPlace(pcUnit, iAtFirst, iAtLast, psFirst->iFirstToken, psLast->iLastToken) ||
				((pcUnit == &mcUnit) && (iAtFirst >= miFunctionFirst) && (iAtFirst <= miFunctionLast) && (iAtFirst < psFirst->iFirstToken)))
			{
				continue;
			}
			bWhole = (uiBlock == 0) && (p == 0) && (uiRun == uiCount) && (c == 0) && (uiThere == uiRun) && pcBlock->mpcParent && (pcBlock->mpcParent->GetKind() == CPPS_FunctionDefinition);
			uiStatements = 0;
			for (k = 0; k < uiRun; k++)
			{
				uiStatements += masStatements.Get(uiFirst + p + k)->uiStatements;
			}
			uiTokens = (size)(psLast->iLastToken - psFirst->iFirstToken + 1);
			if (bWhole || ((uiStatements >= muiMinimumStatements) && (uiTokens >= muiMinimumTokens)))
			{
				AddPlace(pcUnit, szFileName, iAtFirst, iAtLast, bWhole, uiBlock, p, uiRun);
			}
		}
	}
	free(puiCovered);
}


//////////////////////////////////////////////////////////////////////////
//
// How many of pcBlock's statements from uiAt are, one after another, the
// statements looked for from masStatements' uiFirst, at most uiMost:
// sharing the names they give the function's variables and parameters.
//
//////////////////////////////////////////////////////////////////////////
size CIDEDuplicateSearch::MatchRun(CIDERefactorUnit* pcUnit, CCPPSyntaxCompoundStatement* pcBlock, size uiAt, CArrayChars* paszFreeThere, size uiFirst, size uiMost)
{
	CArrayChars				aszNames;
	CCPPSyntax*				pcThere;
	SIDEDuplicateStatement*	psStatement;
	size					uiRun;
	int32					iTokens;

	aszNames.Init();
	mcMatcher.StartNames(&aszNames);
	for (uiRun = 0; (uiRun < uiMost) && (uiAt + uiRun < pcBlock->macpStatements.NumElements()); uiRun++)
	{
		psStatement = masStatements.Get(uiFirst + uiRun);
		pcThere = pcBlock->macpStatements.GetPtr(uiAt + uiRun);
		iTokens = psStatement->iLastToken - psStatement->iFirstToken + 1;
		if ((pcThere->miFirstToken < 0) || (pcThere->miLastToken - pcThere->miFirstToken + 1 != iTokens) ||
			!mcMatcher.Match(psStatement->iFirstToken, iTokens, pcUnit, pcThere->miFirstToken, paszFreeThere ? paszFreeThere : &maszFixed, &aszNames))
		{
			break;
		}
	}
	aszNames.Kill();
	return uiRun;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens iFirst to iLast of pcUnit are (or overlap) the
// tokens iPatternFirst to iPatternLast of what is looked for itself.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDuplicateSearch::IsOwnPlace(CIDERefactorUnit* pcUnit, int32 iFirst, int32 iLast, int32 iPatternFirst, int32 iPatternLast)
{
	return (pcUnit == &mcUnit) && (iFirst <= iPatternLast) && (iLast >= iPatternFirst);
}


//////////////////////////////////////////////////////////////////////////
//
// A place found, the tokens iFirst to iLast of pcUnit (the file
// szFileName's own), of the group of the whole of what is looked for or
// of the run (uiCount statements from uiFirst of block uiBlock).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::AddPlace(CIDERefactorUnit* pcUnit, const char* szFileName, int32 iFirst, int32 iLast, bool bWhole, size uiBlock, size uiFirst, size uiCount)
{
	SIDEDuplicateGroup*		psGroup;
	SIDEDuplicatePlace*		psPlace;
	SIDEDuplicateStatement*	psFirst;
	SIDEDuplicateStatement*	psLast;
	SCPPSyntaxRange			sRange;
	SCPPSyntaxRange			sPattern;
	size					uiGroup;
	size					uiFile;
	size					i;

	if (!pcUnit->GetTokensRange(iFirst, iLast, &sRange))
	{
		return;
	}
	for (uiGroup = 0; uiGroup < mpasGroups->NumElements(); uiGroup++)
	{
		psGroup = mpasGroups->Get(uiGroup);
		if ((psGroup->bWhole == bWhole) && (psGroup->uiBlock == uiBlock) && (psGroup->uiFirst == uiFirst) && (psGroup->uiCount == uiCount))
		{
			break;
		}
	}
	if (uiGroup == mpasGroups->NumElements())
	{
		psFirst = (uiBlock == MAX_SIZE) ? masStatements.Get(0) : GetStatement(uiBlock, uiFirst);
		psLast = (uiBlock == MAX_SIZE) ? psFirst : GetStatement(uiBlock, uiFirst + uiCount - 1);
		psGroup = mpasGroups->Add();
		psGroup->bWhole = bWhole;
		psGroup->uiBlock = uiBlock;
		psGroup->uiFirst = uiFirst;
		psGroup->uiCount = uiCount;
		psGroup->iFirstToken = psFirst->iFirstToken;
		psGroup->iLastToken = psLast->iLastToken;
		psGroup->uiTokens = (size)(psLast->iLastToken - psFirst->iFirstToken + 1);
		psGroup->uiStatements = 0;
		for (i = 0; (uiBlock != MAX_SIZE) && (i < uiCount); i++)
		{
			psGroup->uiStatements += GetStatement(uiBlock, uiFirst + i)->uiStatements;
		}
		psGroup->iLine = 0;
		psGroup->iEndLine = 0;
		if (mcUnit.GetTokensRange(psGroup->iFirstToken, psGroup->iLastToken, &sPattern))
		{
			psGroup->iLine = sPattern.iLine;
			psGroup->iEndLine = sPattern.iEndLine;
		}
		psGroup->uiPlaces = 0;
	}

	uiFile = mpaszFiles->GetIndex(szFileName);
	if (uiFile == ARRAY_ELEMENT_NOT_FOUND)
	{
		uiFile = mpaszFiles->NumElements();
		mpaszFiles->Add(szFileName);
	}
	psPlace = mpasPlaces->Add();
	psPlace->uiGroup = uiGroup;
	psPlace->uiFile = uiFile;
	psPlace->iLine = sRange.iLine;
	psPlace->iColumn = sRange.iColumn;
	psPlace->iEndLine = sRange.iEndLine;
	psPlace->iEndColumn = sRange.iEndColumn;
}


//////////////////////////////////////////////////////////////////////////
//
// A place inside another of the same file, of a group that is (or is
// in) the other's, is the other's part written again: it isn't listed.
// The groups left with no places go.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::RemoveContainedPlaces(void)
{
	SIDEDuplicatePlace*	psPlace;
	SIDEDuplicatePlace*	psOther;
	SIDEDuplicateGroup*	psGroup;
	SIDEDuplicateGroup*	psOtherGroup;
	CArrayInt			aiNewGroups;
	size				i;
	size				j;
	bool				bInside;

	for (i = mpasPlaces->NumElements(); i > 0; i--)
	{
		psPlace = mpasPlaces->Get(i - 1);
		psGroup = mpasGroups->Get(psPlace->uiGroup);
		bInside = false;
		for (j = 0; !bInside && (j < mpasPlaces->NumElements()); j++)
		{
			psOther = mpasPlaces->Get(j);
			if ((j == i - 1) || (psOther->uiFile != psPlace->uiFile) || (psOther->uiGroup == psPlace->uiGroup))
			{
				continue;
			}
			psOtherGroup = mpasGroups->Get(psOther->uiGroup);
			bInside = (psOtherGroup->iFirstToken <= psGroup->iFirstToken) && (psOtherGroup->iLastToken >= psGroup->iLastToken) &&
					  (!ComesBeforeIDEPlace(psPlace->iLine, psPlace->iColumn, psOther->iLine, psOther->iColumn)) &&
					  (!ComesBeforeIDEPlace(psOther->iEndLine, psOther->iEndColumn, psPlace->iEndLine, psPlace->iEndColumn));
		}
		if (bInside)
		{
			mpasPlaces->RemoveAt(i - 1);
		}
	}

	for (i = 0; i < mpasGroups->NumElements(); i++)
	{
		mpasGroups->Get(i)->uiPlaces = 0;
	}
	for (i = 0; i < mpasPlaces->NumElements(); i++)
	{
		mpasGroups->Get(mpasPlaces->Get(i)->uiGroup)->uiPlaces++;
	}
	aiNewGroups.Init();
	for (i = 0, j = 0; i < mpasGroups->NumElements(); i++)
	{
		aiNewGroups.Add((mpasGroups->Get(i)->uiPlaces > 0) ? (int)j++ : -1);
	}
	for (i = mpasGroups->NumElements(); i > 0; i--)
	{
		if (mpasGroups->Get(i - 1)->uiPlaces == 0)
		{
			mpasGroups->RemoveAt(i - 1);
		}
	}
	for (i = 0; i < mpasPlaces->NumElements(); i++)
	{
		psPlace = mpasPlaces->Get(i);
		psPlace->uiGroup = (size)aiNewGroups.GetValue(psPlace->uiGroup);
	}
	aiNewGroups.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The groups in their order, the places' group numbers following them,
// and the places in theirs.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicateSearch::SortPlaces(void)
{
	CArrayIDEDuplicateGroups	asSorted;
	CArrayInt					aiNewGroups;
	SIDEDuplicatePlace*			psPlace;
	size						i;
	size						j;

	asSorted.Init();
	asSorted.Copy(mpasGroups);
	asSorted.QuickSort(CompareIDEDuplicateGroups);
	aiNewGroups.Init();
	for (i = 0; i < mpasGroups->NumElements(); i++)
	{
		for (j = 0; j < asSorted.NumElements(); j++)
		{
			if (memcmp(mpasGroups->Get(i), asSorted.Get(j), sizeof(SIDEDuplicateGroup)) == 0)
			{
				break;
			}
		}
		aiNewGroups.Add((int)j);
	}
	for (i = 0; i < mpasPlaces->NumElements(); i++)
	{
		psPlace = mpasPlaces->Get(i);
		psPlace->uiGroup = (size)aiNewGroups.GetValue(psPlace->uiGroup);
	}
	aiNewGroups.Kill();
	mpasGroups->ReInit();
	mpasGroups->Copy(&asSorted);
	asSorted.Kill();
	mpasPlaces->QuickSort(CompareIDEDuplicatePlaces);
}


//////////////////////////////////////////////////////////////////////////
//
// Statement uiIndex of block uiBlock of what is looked for.
//
//////////////////////////////////////////////////////////////////////////
SIDEDuplicateStatement* CIDEDuplicateSearch::GetStatement(size uiBlock, size uiIndex)
{
	return masStatements.Get((size)maiBlockStarts.GetValue(uiBlock) + uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// How many statements block uiBlock of what is looked for has.
//
//////////////////////////////////////////////////////////////////////////
size CIDEDuplicateSearch::NumBlockStatements(size uiBlock)
{
	size	uiEnd;

	uiEnd = (uiBlock + 1 < maiBlockStarts.NumElements()) ? (size)maiBlockStarts.GetValue(uiBlock + 1) : masStatements.NumElements();
	return uiEnd - (size)maiBlockStarts.GetValue(uiBlock);
}
