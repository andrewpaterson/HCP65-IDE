/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/TextNavigation.h"
#include "SupportLib/DiagramRingLayout.h"
#include "SupportLib/DiagramSVG.h"
#include "SupportLib/SVGWriter.h"
#include "ClassQuery.h"
#include "MethodCallers.h"
#include "PageDiagrams.h"
#include "SourceText.h"
#include "ClassPages.h"


#define CLASS_PAGES_DESIGN		"Design page: "


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClassPages::Init(CClassRelations* pcRelations, CDiagramFonts* pcFonts)
{
	mpcRelations = pcRelations;
	mcRings.Init(pcRelations);
	mpcFonts = pcFonts;
	maszPages.Init();
	maszHeaders.Init();
	masClasses.Init();
	maszTexts.Init();
	muiWritten = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClassPages::Kill(void)
{
	size	i;

	for (i = 0; i < masClasses.NumElements(); i++)
	{
		masClasses.Get(i)->szLibrary.Kill();
	}
	masClasses.Kill();
	maszTexts.Kill();
	maszHeaders.Kill();
	maszPages.Kill();
	mcRings.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The classes each description's header declares (its .md becomes its
// .h), which are pages and which helpers.  A description whose header
// the index hasn't, or which declares no class, is an error in pszErrors
// ("<page>:1:1: error: ...").  Returns how many classes were found.
//
//////////////////////////////////////////////////////////////////////////
size CClassPages::Find(CArrayChars* paszPages, CChars* pszErrors)
{
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		szHeader;
	CChars		szLibrary;
	const char*	szPage;
	size		uiFirst;
	size		i;

	for (i = 0; i < paszPages->NumElements(); i++)
	{
		szPage = paszPages->GetText(i);
		maszPages.Add(szPage);
		szHeader.Init(szPage);
		cFileUtil.FullPath(&szHeader);
		cFileUtil.RemoveExtension(&szHeader);
		szHeader.Append(".h");
		maszHeaders.Add(szHeader.Text());
		cFile.Init();
		maszTexts.Add(cFile.Read(szHeader.Text()) ? cFile.Text() : "");
		cFile.Kill();
		szHeader.Kill();

		szLibrary.Init(szPage);
		cFileUtil.FullPath(&szLibrary);
		cFileUtil.RemoveLastFromPath(&szLibrary);
		cFileUtil.RemovePath(&szLibrary);
		szLibrary.LowerCase();
		uiFirst = masClasses.NumElements();
		AddHeaderClasses(i, szLibrary.Text());
		szLibrary.Kill();
		if (masClasses.NumElements() == uiFirst)
		{
			pszErrors->Append(szPage);
			pszErrors->Append(":1:1: error: its header, ");
			pszErrors->Append(maszHeaders.GetText(i));
			pszErrors->Append(", declares no class the solutions index.\n");
		}
		FindHelpers(uiFirst);
	}
	return masClasses.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The classes the page's header declares, in the order it declares them.
// Nested classes and templates are left out: a page is a class's name.
//
//////////////////////////////////////////////////////////////////////////
void CClassPages::AddHeaderClasses(size uiPage, const char* szLibrary)
{
	SClassRelationClass*	psClass;
	SClassPageClass*		psPage;
	CCPPIndex*				pcIndex;
	const char*				szKey;
	size					uiFirst;
	size					i;
	size					j;

	pcIndex = mpcRelations->GetIndex();
	uiFirst = masClasses.NumElements();
	for (i = 0; i < mpcRelations->NumClasses(); i++)
	{
		psClass = mpcRelations->GetClass(i);
		szKey = mpcRelations->GetClassKey(i);
		if (psClass->bTest || (strchr(szKey, ':') != NULL) || (strchr(szKey, '<') != NULL) ||
			(StringCompare(pcIndex->GetFileName(psClass->uiFile), maszHeaders.GetText(uiPage)) != 0))
		{
			continue;
		}
		for (j = uiFirst; (j < masClasses.NumElements()) && (mpcRelations->GetClass(masClasses.Get(j)->iClass)->iLine < psClass->iLine); j++)
		{
		}
		psPage = masClasses.InsertAt(j);
		psPage->iClass = (int32)i;
		psPage->iMain = -1;
		psPage->uiPage = uiPage;
		psPage->szLibrary.Init(szLibrary);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A class used only by classes its own header declares is a helper of
// the first of them that isn't a helper itself: a section of its page.
// A class something derives from is never one.
//
//////////////////////////////////////////////////////////////////////////
void CClassPages::FindHelpers(size uiFirst)
{
	SClassRelation*	psRelation;
	CArrayInt		aiUsers;
	size			i;
	size			j;
	int32			iUser;
	int32			iMain;
	bool			bHelper;

	for (i = uiFirst; i < masClasses.NumElements(); i++)
	{
		aiUsers.Init();
		bHelper = true;
		for (j = 0; bHelper && (j < mpcRelations->NumRelations()); j++)
		{
			psRelation = mpcRelations->GetRelation(j);
			if ((psRelation->iTo != masClasses.Get(i)->iClass) || (psRelation->iFrom == psRelation->iTo) || mpcRelations->GetClass(psRelation->iFrom)->bTest)
			{
				continue;
			}
			iUser = FindClass(mpcRelations->GetClassKey(psRelation->iFrom));
			bHelper = (psRelation->uiKind != CRK_Base) && (iUser >= (int32)uiFirst) && (masClasses.Get(iUser)->uiPage == masClasses.Get(i)->uiPage);
			if (bHelper && (aiUsers.Find(iUser) == ARRAY_ELEMENT_NOT_FOUND))
			{
				aiUsers.Add(iUser);
			}
		}
		if (bHelper && (aiUsers.NumElements() > 0))
		{
			iMain = -1;
			for (j = 0; j < aiUsers.NumElements(); j++)
			{
				iUser = aiUsers.GetValue(j);
				if ((masClasses.Get(iUser)->iMain < 0) && ((iMain < 0) || (iUser < iMain)))
				{
					iMain = iUser;
				}
			}
			masClasses.Get(i)->iMain = iMain;
		}
		aiUsers.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the pages are made from, one fact a line, its fields separated by
// tabs, the files relative to szRoot when they are under it:
//   page <description> <library> <class> <header> <line>
//   helper <class> <main class> <header> <line>
//   comment <class> <a line of its header comment>
//   design <class> <its design page, as its //Design page: line names it>
//   member <class> <access> <field|function> <header> <line> <its declaration> <callers>
//   override <class> <its function's line> <a class it derives from> <the line of the function there it overrides>
//   ancestors <class> <each class it derives from, nearest first, a field each>
// a function's callers how many other classes call it (CountOtherCallerClasses), - for a field
// or one of the house's methods (IsHouseMethod); a function's overrides are each virtual function
// it overrides, nearest first (GatherOverridden).  Then each class they derive from that isn't
// described, once, and its members, for the members a page inherits (PrintBases):
//   base <class> <header> <line>
//   member ... as above, its callers -
// Then each class they derive from that is an everyday class, once, by its
// group (CClassRings::FindGroup), so a page can fold what it inherits from
// it (PrintEveryday):
//   everyday <class> <group>
// Returns how many classes.
//
//////////////////////////////////////////////////////////////////////////
size CClassPages::Print(const char* szRoot, CChars* pszDest)
{
	SClassPageClass*		psPage;
	SClassRelationClass*	psClass;
	CArrayChars				aszComment;
	CArrayInt				aiBases;
	CArrayInt				aiEveryday;
	CChars					szComment;
	const char*				szLine;
	size					i;
	size					j;

	aiBases.Init();
	aiEveryday.Init();
	for (i = 0; i < masClasses.NumElements(); i++)
	{
		psPage = masClasses.Get(i);
		psClass = mpcRelations->GetClass(psPage->iClass);
		if (psPage->iMain < 0)
		{
			pszDest->Append("page\t");
			AppendField(pszDest, Shown(maszPages.GetText(psPage->uiPage), szRoot));
			AppendField(pszDest, psPage->szLibrary.Text());
		}
		else
		{
			pszDest->Append("helper\t");
		}
		AppendField(pszDest, GetKey(i));
		if (psPage->iMain >= 0)
		{
			AppendField(pszDest, GetKey(psPage->iMain));
		}
		AppendField(pszDest, Shown(GetHeader(i), szRoot));
		pszDest->Append(psClass->iLine + 1);
		pszDest->AppendNewLine();

		szComment.Init();
		CClassQuery::ReadComment(maszTexts.GetText(psPage->uiPage), psClass->iLine, &szComment);
		aszComment.Init();
		if (!szComment.Empty())
		{
			szComment.Split(&aszComment, '\n');
		}
		for (j = 0; j < aszComment.NumElements(); j++)
		{
			szLine = aszComment.GetText(j);
			if (StringStartsWith(szLine, CLASS_PAGES_DESIGN))
			{
				pszDest->Append("design\t");
				AppendField(pszDest, GetKey(i));
				pszDest->Append(&szLine[strlen(CLASS_PAGES_DESIGN)]);
			}
			else
			{
				pszDest->Append("comment\t");
				AppendField(pszDest, GetKey(i));
				pszDest->Append(szLine);
			}
			pszDest->AppendNewLine();
		}
		aszComment.Kill();
		szComment.Kill();
		PrintMembers(psPage->iClass, maszHeaders.GetText(psPage->uiPage), maszTexts.GetText(psPage->uiPage), true, szRoot, pszDest);
		PrintAncestors(i, &aiBases, &aiEveryday, pszDest);
	}
	PrintBases(&aiBases, szRoot, pszDest);
	PrintEveryday(&aiEveryday, pszDest);
	aiEveryday.Kill();
	aiBases.Kill();
	return masClasses.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The class's fields and member functions its header declares, in the
// order it declares them, one "member" line each (Print); a line
// declaring more than one is printed once, and those a macro declares
// (CONSTRUCTABLE's) aren't.  A described class's function's last field
// is how many other classes call it, and the functions it overrides
// follow it; a base's are -.  iClass is the class's place in
// CClassRelations' classes, szHeader its header as the index names it and
// szText that header's text.
//
//////////////////////////////////////////////////////////////////////////
void CClassPages::PrintMembers(int32 iClass, const char* szHeader, const char* szText, bool bDescribed, const char* szRoot, CChars* pszDest)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcMember;
	SCPPIndexLocation*	psLocation;
	CArrayInt			aiMembers;
	CArrayInt			aiLines;
	CArrayInt			aiOrder;
	CChars				szDeclaration;
	const char*			szKey;
	size				uiFields;
	size				i;
	size				j;
	int32				iClassLine;
	int32				iMember;
	bool				bField;

	pcIndex = mpcRelations->GetIndex();
	szKey = mpcRelations->GetClassKey(iClass);
	iClassLine = mpcRelations->GetClass(iClass)->iLine;
	aiMembers.Init();
	uiFields = mpcRelations->GetFields(iClass, &aiMembers);
	mpcRelations->GetFunctions(iClass, &aiMembers);
	aiLines.Init();
	aiOrder.Init();
	for (i = 0; i < aiMembers.NumElements(); i++)
	{
		pcMember = pcIndex->GetSymbol(aiMembers.GetValue(i));
		psLocation = pcMember->GetDeclaration();
		if (psLocation == NULL)
		{
			psLocation = pcMember->GetDefinition();		//Defined in its class, it has no declaration of its own.
		}
		if ((psLocation == NULL) || ((psLocation->uiFlags & CPPIF_MACRO) != 0) || (StringCompare(pcIndex->GetFileName(psLocation->uiFile), szHeader) != 0) || (aiLines.Find(psLocation->iLine) != ARRAY_ELEMENT_NOT_FOUND))
		{
			continue;
		}
		for (j = 0; (j < aiLines.NumElements()) && (aiLines.GetValue(j) < psLocation->iLine); j++)
		{
		}
		aiLines.InsertAt(psLocation->iLine, (int)j);
		aiOrder.InsertAt((int)i, (int)j);
	}
	for (i = 0; i < aiOrder.NumElements(); i++)
	{
		szDeclaration.Init();
		ReadDeclaration(szText, aiLines.GetValue(i), &szDeclaration);
		bField = (size)aiOrder.GetValue(i) < uiFields;
		pszDest->Append("member\t");
		AppendField(pszDest, szKey);
		pszDest->Append(FindMemberAccess(szText, iClassLine, aiLines.GetValue(i)));
		pszDest->Append(bField ? "\tfield\t" : "\tfunction\t");
		AppendField(pszDest, Shown(szHeader, szRoot));
		pszDest->Append(aiLines.GetValue(i) + 1);
		pszDest->Append('\t');
		AppendField(pszDest, szDeclaration.Text());
		iMember = aiMembers.GetValue(aiOrder.GetValue(i));
		if (!bDescribed || bField || IsHouseMethod(pcIndex->GetSymbol(iMember)->mszKey.Text()))
		{
			pszDest->Append('-');
		}
		else
		{
			pszDest->Append((int)CountOtherCallerClasses(pcIndex, iMember));
		}
		pszDest->AppendNewLine();
		if (bDescribed && !bField)
		{
			PrintOverridden(szKey, iMember, aiLines.GetValue(i), pszDest);
		}
		szDeclaration.Kill();
	}
	aiOrder.Kill();
	aiLines.Kill();
	aiMembers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An "override" line for each virtual function of a class above it that
// the function (declared on line iLine, from 0) overrides, nearest first:
// the class above and the line (from 1) the function there is declared
// on, as its "member" line gives it.
//
//////////////////////////////////////////////////////////////////////////
void CClassPages::PrintOverridden(const char* szKey, int32 iFunction, int32 iLine, CChars* pszDest)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcOverridden;
	SCPPIndexLocation*	psLocation;
	CArrayInt			aiOverridden;
	size				i;
	int32				iClass;

	pcIndex = mpcRelations->GetIndex();
	aiOverridden.Init();
	GatherOverridden(pcIndex, iFunction, &aiOverridden);
	for (i = 1; i < aiOverridden.NumElements(); i++)
	{
		pcOverridden = pcIndex->GetSymbol(aiOverridden.GetValue(i));
		psLocation = pcOverridden->GetDeclarationOrDefinition();
		iClass = FindMethodClass(pcIndex, aiOverridden.GetValue(i));
		if ((psLocation == NULL) || (iClass < 0))
		{
			continue;
		}
		pszDest->Append("override\t");
		AppendField(pszDest, szKey);
		pszDest->Append(iLine + 1);
		pszDest->Append('\t');
		AppendField(pszDest, pcIndex->GetSymbol(iClass)->mszKey.Text());
		pszDest->Append(psLocation->iLine + 1);
		pszDest->AppendNewLine();
	}
	aiOverridden.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The "ancestors" line of the class (by its place in masClasses): every
// class it derives from, nearest first.  Those no description describes
// are added to paiBases (by their place in CClassRelations' classes), for
// PrintBases, and the everyday ones to paiEveryday, for PrintEveryday.
//
//////////////////////////////////////////////////////////////////////////
void CClassPages::PrintAncestors(size uiClass, CArrayInt* paiBases, CArrayInt* paiEveryday, CChars* pszDest)
{
	CCPPIndex*			pcIndex;
	CArrayInt			aiAncestors;
	CArrayInt*			paiDirect;
	const char*			szAncestor;
	size				i;
	size				j;
	int32				iBase;

	pcIndex = mpcRelations->GetIndex();
	aiAncestors.Init();
	aiAncestors.Add(mpcRelations->GetClass(masClasses.Get(uiClass)->iClass)->iSymbol);
	for (i = 0; i < aiAncestors.NumElements(); i++)
	{
		paiDirect = &pcIndex->GetSymbol(aiAncestors.GetValue(i))->maiBases;
		for (j = 0; j < paiDirect->NumElements(); j++)
		{
			aiAncestors.AddIfUnique(paiDirect->GetValue(j));
		}
	}
	if (aiAncestors.NumElements() > 1)
	{
		pszDest->Append("ancestors\t");
		pszDest->Append(GetKey(uiClass));
		for (i = 1; i < aiAncestors.NumElements(); i++)
		{
			szAncestor = pcIndex->GetSymbol(aiAncestors.GetValue(i))->mszKey.Text();
			pszDest->Append('\t');
			pszDest->Append(szAncestor);
			iBase = mpcRelations->FindClass(szAncestor);
			if ((iBase >= 0) && (FindClass(szAncestor) < 0))
			{
				paiBases->AddIfUnique(iBase);
			}
			if ((iBase >= 0) && (GetGroup(iBase) != CRG_None))
			{
				paiEveryday->AddIfUnique(iBase);
			}
		}
		pszDest->AppendNewLine();
	}
	aiAncestors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each class a described one derives from that isn't described itself: a
// "base" line, then its members (PrintMembers), so a page lists what it
// inherits from it.  One whose header can't be read has no members.
//
//////////////////////////////////////////////////////////////////////////
void CClassPages::PrintBases(CArrayInt* paiBases, const char* szRoot, CChars* pszDest)
{
	SClassRelationClass*	psClass;
	const char*				szHeader;
	const char*				szText;
	size					i;
	int32					iBase;

	for (i = 0; i < paiBases->NumElements(); i++)
	{
		iBase = paiBases->GetValue(i);
		psClass = mpcRelations->GetClass(iBase);
		szHeader = mpcRelations->GetIndex()->GetFileName(psClass->uiFile);
		pszDest->Append("base\t");
		AppendField(pszDest, mpcRelations->GetClassKey(iBase));
		AppendField(pszDest, Shown(szHeader, szRoot));
		pszDest->Append(psClass->iLine + 1);
		pszDest->AppendNewLine();
		szText = mpcRelations->GetFileText(psClass->uiFile);
		if (szText != NULL)
		{
			PrintMembers(iBase, szHeader, szText, false, szRoot, pszDest);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An "everyday" line for each class in paiEveryday (by its place in
// CClassRelations' classes): its key and its everyday group.
//
//////////////////////////////////////////////////////////////////////////
void CClassPages::PrintEveryday(CArrayInt* paiEveryday, CChars* pszDest)
{
	size	i;
	int32	iClass;

	for (i = 0; i < paiEveryday->NumElements(); i++)
	{
		iClass = paiEveryday->GetValue(i);
		pszDest->Append("everyday\t");
		AppendField(pszDest, mpcRelations->GetClassKey(iClass));
		pszDest->Append(CClassRings::GetGroupName(GetGroup(iClass)));
		pszDest->AppendNewLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A class's everyday group (CClassRings::FindGroup), by its place in
// CClassRelations' classes.
//
//////////////////////////////////////////////////////////////////////////
EClassRingGroup CClassPages::GetGroup(int32 iClass)
{
	return CClassRings::FindGroup(mpcRelations->GetClassKey(iClass), mpcRelations->GetClassFileName((size)iClass));
}


//////////////////////////////////////////////////////////////////////////
//
// The declaration starting on line iLine (from 0): its text up to its ;
// or its body's {, over a few lines at most, without comments, each run
// of blanks one space.
//
//////////////////////////////////////////////////////////////////////////
void CClassPages::ReadDeclaration(const char* szText, int32 iLine, CChars* pszDest)
{
	size	uiAt;
	size	uiLines;
	char	c;

	uiAt = FindMemberLineText(szText, iLine);
	uiLines = 0;
	while ((szText[uiAt] != '\0') && (szText[uiAt] != ';') && (szText[uiAt] != '{') && (uiLines < 4))
	{
		c = szText[uiAt];
		if ((c == '/') && (szText[uiAt + 1] == '/'))
		{
			while ((szText[uiAt] != '\n') && (szText[uiAt] != '\0'))
			{
				uiAt++;
			}
			continue;
		}
		if (c == '\n')
		{
			uiLines++;
		}
		if (CTextNavigation::IsWhitespace(c))
		{
			if (!pszDest->Empty() && (pszDest->GetChar(pszDest->Length() - 1) != ' '))
			{
				pszDest->Append(' ');
			}
		}
		else
		{
			pszDest->Append(c);
		}
		uiAt++;
	}
	pszDest->StripWhitespace();
}


//////////////////////////////////////////////////////////////////////////
//
// Each page's two ring diagrams (CClassRings, with their keys) laid out
// and written to szFolder as <class>-out.svg and <class>-in.svg, only
// when they change; each one written is named in paszWritten.  A side
// with nothing on it has no diagram.  Returns how many were drawn.
//
//////////////////////////////////////////////////////////////////////////
size CClassPages::Draw(const char* szFolder, CArrayChars* paszWritten)
{
	SClassPageClass*	psPage;
	CDiagram			cDiagram;
	CDiagramRingLayout	cLayout;
	CSVGWriter			cWriter;
	CChars				szName;
	CChars				szTitle;
	size				uiDrawn;
	size				i;
	int					iSide;
	static const char*	aszSides[] = { "-out", "-in" };
	static const char*	aszTitles[] = { ": what it derives from, holds and uses", ": what derives from, holds and uses it" };

	uiDrawn = 0;
	for (i = 0; i < masClasses.NumElements(); i++)
	{
		psPage = masClasses.Get(i);
		if (psPage->iMain >= 0)
		{
			continue;
		}
		for (iSide = 0; iSide < 2; iSide++)
		{
			cDiagram.Init();
			if (mcRings.Build(psPage->iClass, (iSide == 0) ? CRS_Out : CRS_In, true, mpcFonts, &cDiagram) && (cDiagram.NumBoxes() > 1))
			{
				cLayout.Init();
				if (cLayout.Layout(&cDiagram, mpcFonts))
				{
					LinkBoxes(&cDiagram, i);
					szTitle.Init(GetKey(i));
					szTitle.Append(aszTitles[iSide]);
					cWriter.Init(DIAGRAM_UNITS_PER_EM);
					WriteDiagramSVG(&cDiagram, mpcFonts, szTitle.Text(), &cWriter);
					szName.Init(GetKey(i));
					szName.Append(aszSides[iSide]);
					paszWritten->Add(szName.Text());
					if (CPageDiagrams::WriteIfChanged(szFolder, szName.Text(), cWriter.GetText()))
					{
						muiWritten++;
					}
					szName.Kill();
					cWriter.Kill();
					szTitle.Kill();
					uiDrawn++;
				}
				cLayout.Kill();
			}
			cDiagram.Kill();
		}
	}
	return uiDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
// Each box but the centre's links to its class's page, if it has one (a
// helper's to its section of its main class's page).
//
//////////////////////////////////////////////////////////////////////////
void CClassPages::LinkBoxes(CDiagram* pcDiagram, size uiCentre)
{
	SDiagramBox*	psBox;
	size			i;
	int32			iClass;

	for (i = 0; i < pcDiagram->NumBoxes(); i++)
	{
		psBox = pcDiagram->GetBox(i);
		iClass = FindClass(psBox->szSymbol.Text());
		if ((iClass >= 0) && ((size)iClass != uiCentre))
		{
			AppendLink((size)iClass, &psBox->szLink);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The class's page from another class's page: ../../../<library>/classes/
// <class>/, a helper's its main class's with #<helper> after it (its
// heading's anchor).
//
//////////////////////////////////////////////////////////////////////////
void CClassPages::AppendLink(size uiClass, CChars* pszDest)
{
	SClassPageClass*	psPage;
	CChars				szAnchor;

	psPage = masClasses.Get(uiClass);
	pszDest->Append("../../../");
	pszDest->Append(psPage->szLibrary);
	pszDest->Append("/classes/");
	if (psPage->iMain >= 0)
	{
		pszDest->Append(GetKey(psPage->iMain));
		pszDest->Append("/#");
		szAnchor.Init(GetKey(uiClass));
		szAnchor.LowerCase();
		pszDest->Append(szAnchor);
		szAnchor.Kill();
	}
	else
	{
		pszDest->Append(GetKey(uiClass));
		pszDest->Append('/');
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CClassPages::NumClasses(void) const { return masClasses.NumElements(); }
SClassPageClass* CClassPages::GetClass(size uiIndex) { return masClasses.Get(uiIndex); }
const char* CClassPages::GetKey(size uiClass) { return mpcRelations->GetClassKey(masClasses.Get(uiClass)->iClass); }
const char* CClassPages::GetHeader(size uiClass) { return maszHeaders.GetText(masClasses.Get(uiClass)->uiPage); }
size CClassPages::NumWritten(void) const { return muiWritten; }


//////////////////////////////////////////////////////////////////////////
//
// The class's place in the pages' classes, -1 if no description has it.
//
//////////////////////////////////////////////////////////////////////////
int32 CClassPages::FindClass(const char* szKey)
{
	size	i;

	for (i = 0; i < masClasses.NumElements(); i++)
	{
		if (StringCompare(GetKey(i), szKey) == 0)
		{
			return (int32)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A field of a printed line: its text and the tab after it.
//
//////////////////////////////////////////////////////////////////////////
void CClassPages::AppendField(CChars* pszDest, const char* szText)
{
	pszDest->Append(szText);
	pszDest->Append('\t');
}


//////////////////////////////////////////////////////////////////////////
//
// The file as it is printed: after szRoot and its separator if it is
// under it, else whole.
//
//////////////////////////////////////////////////////////////////////////
const char* CClassPages::Shown(const char* szFile, const char* szRoot)
{
	size	uiLength;

	if (szRoot == NULL)
	{
		return szFile;
	}
	uiLength = strlen(szRoot);
	if ((uiLength > 0) && (strncmp(szFile, szRoot, uiLength) == 0) && IsPathSeparator(szFile[uiLength]))
	{
		return &szFile[uiLength + 1];
	}
	return szFile;
}
