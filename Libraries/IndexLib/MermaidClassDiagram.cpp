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
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "MermaidClassDiagram.h"


//Mermaid's words for what a strict class diagram leaves out.
static const char*	gaszMermaidLeftOut[] = { "note", "namespace", "link", "click", "callback", "style", "classDef", "cssClass", NULL };

//A relation's ends as written, in EMermaidClassEnd's order: on its left, and on its right.
static const char*	gaszMermaidFromEnds[] = { "", "<|", "*", "o", "<" };
static const char*	gaszMermaidToEnds[] = { "", "|>", "*", "o", ">" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMermaidMember::Init(void)
{
	szText.Init();
	szName.Init();
	cVisibility = 0;
	bMethod = false;
	bAbstract = false;
	bStatic = false;
	iLine = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMermaidMember::Kill(void)
{
	szName.Kill();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMermaidClass::Init(const char* szName, size uiLength, int32 iLine)
{
	this->szName.Init(szName, 0, uiLength);
	szAnnotation.Init();
	asMembers.Init();
	this->iLine = iLine;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMermaidClass::Kill(void)
{
	size	i;

	for (i = 0; i < asMembers.NumElements(); i++)
	{
		asMembers.Get(i)->Kill();
	}
	asMembers.Kill();
	szAnnotation.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMermaidClassDiagram::Init(void)
{
	meDirection = MD_TopToBottom;
	mszTitle.Init();
	masClasses.Init();
	masRelations.Init();
	mszError.Init();
	miErrorLine = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMermaidClassDiagram::Kill(void)
{
	Clear();
	mszError.Kill();
	masRelations.Kill();
	masClasses.Kill();
	mszTitle.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What was read forgotten; the error, if there was one, kept.
//
//////////////////////////////////////////////////////////////////////////
void CMermaidClassDiagram::Clear(void)
{
	size	i;

	for (i = 0; i < masClasses.NumElements(); i++)
	{
		masClasses.Get(i)->Kill();
	}
	masClasses.ReInit();
	for (i = 0; i < masRelations.NumElements(); i++)
	{
		masRelations.Get(i)->szLabel.Kill();
	}
	masRelations.ReInit();
	mszTitle.Clear();
	meDirection = MD_TopToBottom;
}


EMermaidDirection CMermaidClassDiagram::GetDirection(void) { return meDirection; }
const char* CMermaidClassDiagram::GetTitle(void) { return mszTitle.Text(); }
size CMermaidClassDiagram::NumClasses(void) { return masClasses.NumElements(); }
SMermaidClass* CMermaidClassDiagram::GetClass(size uiIndex) { return masClasses.Get(uiIndex); }
size CMermaidClassDiagram::NumRelations(void) { return masRelations.NumElements(); }
SMermaidRelation* CMermaidClassDiagram::GetRelation(size uiIndex) { return masRelations.Get(uiIndex); }
const char* CMermaidClassDiagram::GetError(void) { return mszError.Text(); }
int32 CMermaidClassDiagram::GetErrorLine(void) { return miErrorLine; }


//////////////////////////////////////////////////////////////////////////
//
// Whether a block's first line, comments and blank lines aside, is
// "classDiagram": it is one, read or not.
//
//////////////////////////////////////////////////////////////////////////
bool CMermaidClassDiagram::IsClassDiagram(CArrayChars* paszLines)
{
	CChars	szLine;
	size	i;
	bool	bIs;

	for (i = 0; i < paszLines->NumElements(); i++)
	{
		szLine.Init(paszLines->GetText(i));
		szLine.StripWhitespace();
		if (szLine.Empty() || szLine.StartsWith("%%"))
		{
			szLine.Kill();
			continue;
		}
		bIs = szLine.Equals("classDiagram");
		szLine.Kill();
		return bIs;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The class diagram in a block's lines.  False, with nothing read, if it
// isn't one or breaks a rule: GetError says what, GetErrorLine where.
//
//////////////////////////////////////////////////////////////////////////
bool CMermaidClassDiagram::Read(CArrayChars* paszLines)
{
	CChars		szLine;
	size		i;
	size		uiOpen;
	bool		bHeader;
	bool		bRead;
	int32		iOpenLine;

	Clear();
	mszError.Clear();
	miErrorLine = -1;
	bHeader = false;
	uiOpen = MAX_SIZE;
	iOpenLine = -1;
	bRead = true;
	for (i = 0; bRead && (i < paszLines->NumElements()); i++)
	{
		szLine.Init(paszLines->GetText(i));
		szLine.StripWhitespace();
		if (szLine.Empty() || szLine.StartsWith("%%"))
		{
			szLine.Kill();
			continue;
		}
		if (!bHeader)
		{
			bRead = szLine.Equals("classDiagram") || Fail((int32)i, "a class diagram starts with classDiagram");
			bHeader = true;
		}
		else if (uiOpen != MAX_SIZE)
		{
			if (szLine.Equals("}"))
			{
				uiOpen = MAX_SIZE;
			}
			else if (szLine.StartsWith("<<"))
			{
				bRead = ReadAnnotation(szLine.Text(), (int32)i, uiOpen);
			}
			else
			{
				bRead = ReadMember(szLine.Text(), (int32)i, uiOpen);
			}
		}
		else if (szLine.StartsWith("accTitle:"))
		{
			mszTitle.Set(szLine.Text() + 9);
			mszTitle.StripWhitespace();
		}
		else
		{
			bRead = ReadStatement(szLine.Text(), (int32)i, &uiOpen);
			iOpenLine = (int32)i;
		}
		szLine.Kill();
	}
	if (bRead && (uiOpen != MAX_SIZE))
	{
		bRead = Fail(iOpenLine, "the class's { has no }");
	}
	if (bRead && (masClasses.NumElements() == 0))
	{
		bRead = Fail(0, "a class diagram with no classes");
	}
	if (!bRead)
	{
		Clear();
	}
	return bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// The class diagram in szText, its lines split at line feeds.
//
//////////////////////////////////////////////////////////////////////////
bool CMermaidClassDiagram::Read(const char* szText)
{
	CArrayChars	aszLines;
	const char*	szEnd;
	bool		bRead;

	aszLines.Init();
	for (;;)
	{
		szEnd = strchr(szText, '\n');
		if (szEnd == NULL)
		{
			aszLines.Add(szText);
			break;
		}
		aszLines.Add(szText, 0, szEnd - szText);
		szText = szEnd + 1;
	}
	bRead = Read(&aszLines);
	aszLines.Kill();
	return bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// The error, on the block's line iLine: false, for Read to return.
//
//////////////////////////////////////////////////////////////////////////
bool CMermaidClassDiagram::Fail(int32 iLine, const char* szError)
{
	mszError.Set(szError);
	miErrorLine = iLine;
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A line outside a class's braces: a direction, a class, an annotation,
// a member or a relation.  *puiOpen is a class whose { it opens.
//
//////////////////////////////////////////////////////////////////////////
bool CMermaidClassDiagram::ReadStatement(const char* szLine, int32 iLine, size* puiOpen)
{
	const char*	szPos;
	size		uiLength;
	size		uiClass;

	if (StringCompare(szLine, "direction TB") == 0)
	{
		meDirection = MD_TopToBottom;
		return true;
	}
	if (StringCompare(szLine, "direction BT") == 0)
	{
		meDirection = MD_BottomToTop;
		return true;
	}
	if (StringCompare(szLine, "direction LR") == 0)
	{
		meDirection = MD_LeftToRight;
		return true;
	}
	if (StringCompare(szLine, "direction RL") == 0)
	{
		meDirection = MD_RightToLeft;
		return true;
	}
	if (StringStartsWith(szLine, "class ") || StringStartsWith(szLine, "class\t"))
	{
		return ReadClass(szLine + 6, iLine, puiOpen);
	}
	if (StringStartsWith(szLine, "<<"))
	{
		return ReadAnnotation(szLine, iLine, MAX_SIZE);
	}

	szPos = ReadName(szLine, &uiLength);
	if (uiLength == 0)
	{
		return Fail(iLine, "not a line a class diagram has: a class, a member, an annotation or a relation, starting with a class's name");
	}
	if (((*szPos == ' ') || (*szPos == '\t')) && IsStringInList(szLine, uiLength, gaszMermaidLeftOut))
	{
		return Fail(iLine, "notes, namespaces, links, clicks and styles aren't read");
	}
	if (*SkipBlanks(szPos) == ':')
	{
		uiClass = AddClass(szLine, uiLength, iLine);
		return ReadMember(SkipBlanks(SkipBlanks(szPos) + 1), iLine, uiClass);
	}
	return ReadRelation(szLine, iLine);
}


//////////////////////////////////////////////////////////////////////////
//
// "class Name", and a { opening its members if it has one.
//
//////////////////////////////////////////////////////////////////////////
bool CMermaidClassDiagram::ReadClass(const char* szLine, int32 iLine, size* puiOpen)
{
	const char*	szPos;
	size		uiLength;
	size		uiClass;

	szLine = SkipBlanks(szLine);
	szPos = ReadName(szLine, &uiLength);
	if (uiLength == 0)
	{
		return Fail(iLine, "a class's name is a C++ name");
	}
	uiClass = AddClass(szLine, uiLength, iLine);
	szPos = SkipBlanks(szPos);
	if (*szPos == '\0')
	{
		return true;
	}
	if ((*szPos == '{') && (*SkipBlanks(szPos + 1) == '\0'))
	{
		*puiOpen = uiClass;
		return true;
	}
	return Fail(iLine, "after a class's name only a { opening its members: a label, a generic class or a style isn't read");
}


//////////////////////////////////////////////////////////////////////////
//
// "<<interface>>" or "<<abstract>>", then the class's name unless it is
// in the class's braces (uiClass).
//
//////////////////////////////////////////////////////////////////////////
bool CMermaidClassDiagram::ReadAnnotation(const char* szLine, int32 iLine, size uiClass)
{
	const char*	szEnd;
	const char*	szName;
	CChars		szAnnotation;
	size		uiLength;

	szEnd = strstr(szLine, ">>");
	if (szEnd == NULL)
	{
		return Fail(iLine, "an annotation's << has no >>");
	}
	szAnnotation.Init(szLine + 2, 0, szEnd - szLine - 2);
	szAnnotation.StripWhitespace();
	if (!szAnnotation.Equals("interface") && !szAnnotation.Equals("abstract"))
	{
		szAnnotation.Kill();
		return Fail(iLine, "only <<interface>> and <<abstract>> are read");
	}
	szName = SkipBlanks(szEnd + 2);
	if (uiClass == MAX_SIZE)
	{
		if (*SkipBlanks(ReadName(szName, &uiLength)) != '\0')
		{
			uiLength = 0;
		}
		if (uiLength == 0)
		{
			szAnnotation.Kill();
			return Fail(iLine, "an annotation outside a class's braces names the class after it");
		}
		uiClass = AddClass(szName, uiLength, iLine);
	}
	else if (*szName != '\0')
	{
		szAnnotation.Kill();
		return Fail(iLine, "an annotation in a class's braces is all its line");
	}
	masClasses.Get(uiClass)->szAnnotation.Set(szAnnotation);
	szAnnotation.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A member of a class: its visibility if it has one, then a field's type
// and name, or a method's name, parameters and return type; * at its end
// makes a method abstract, $ static.
//
//////////////////////////////////////////////////////////////////////////
bool CMermaidClassDiagram::ReadMember(const char* szText, int32 iLine, size uiClass)
{
	SMermaidMember	sMember;
	const char*		szOpen;
	const char*		szClose;
	const char*		szEnd;
	const char*		szName;
	size			uiLength;

	sMember.Init();
	sMember.iLine = iLine;
	if ((*szText == '+') || (*szText == '-') || (*szText == '#') || (*szText == '~'))
	{
		sMember.cVisibility = *szText;
		szText++;
	}
	szEnd = szText + strlen(szText);
	while ((szEnd > szText) && ((szEnd[-1] == ' ') || (szEnd[-1] == '\t')))
	{
		szEnd--;
	}
	if ((szEnd > szText) && (szEnd[-1] == '$'))
	{
		sMember.bStatic = true;
		szEnd--;
	}
	else if ((szEnd > szText) && (szEnd[-1] == '*'))
	{
		sMember.bAbstract = true;
		szEnd--;
	}
	szOpen = (const char*)memchr(szText, '(', szEnd - szText);
	sMember.bMethod = szOpen != NULL;
	if (sMember.cVisibility != 0)
	{
		sMember.szText.Append(sMember.cVisibility);
	}

	if (sMember.bMethod)
	{
		szClose = szEnd;
		while ((szClose > szOpen) && (szClose[-1] != ')'))
		{
			szClose--;
		}
		szName = szText;
		ReadName(szName, &uiLength);
		if ((szClose == szOpen) || (uiLength == 0) || (szName + uiLength != szOpen))
		{
			sMember.Kill();
			return Fail(iLine, "a method is its name, its parameters in brackets, then its return type if it has one");
		}
		sMember.szName.Init(szName, 0, uiLength);
		ReadGenerics(szText, szClose - szText, &sMember.szText);
		szClose = SkipBlanks(szClose);
		if (szClose < szEnd)
		{
			sMember.szText.Append(" : ");
			ReadGenerics(szClose, szEnd - szClose, &sMember.szText);
		}
	}
	else
	{
		if (sMember.bAbstract)
		{
			sMember.Kill();
			return Fail(iLine, "only a method can be abstract");
		}
		szName = szEnd;
		while ((szName > szText) && IsAsciiNameCharacter(szName[-1]))
		{
			szName--;
		}
		ReadName(szName, &uiLength);
		if ((uiLength == 0) || (szName + uiLength != szEnd))
		{
			sMember.Kill();
			return Fail(iLine, "a field is its type and then its name");
		}
		sMember.szName.Init(szName, 0, uiLength);
		ReadGenerics(szText, szEnd - szText, &sMember.szText);
	}
	*masClasses.Get(uiClass)->asMembers.Add() = sMember;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// "A <end><line><end> B", and " : label" if it has one.
//
//////////////////////////////////////////////////////////////////////////
bool CMermaidClassDiagram::ReadRelation(const char* szLine, int32 iLine)
{
	SMermaidRelation*	psRelation;
	const char*			szPos;
	const char*			szTo;
	size				uiFromLength;
	size				uiToLength;
	size				uiFrom;
	size				uiTo;
	EMermaidClassEnd	eFromEnd;
	EMermaidClassEnd	eToEnd;
	bool				bDashed;
	int					i;

	szPos = SkipBlanks(ReadName(szLine, &uiFromLength));
	if (*szPos == '"')
	{
		return Fail(iLine, "a relation's cardinality isn't read");
	}
	eFromEnd = MCE_None;
	for (i = MCE_Arrow; i > MCE_None; i--)
	{
		if (StringStartsWith(szPos, gaszMermaidFromEnds[i]) && ((szPos[StrLen(gaszMermaidFromEnds[i])] == '-') || (szPos[StrLen(gaszMermaidFromEnds[i])] == '.')))
		{
			eFromEnd = (EMermaidClassEnd)i;
			szPos += StrLen(gaszMermaidFromEnds[i]);
			break;
		}
	}
	if (StringStartsWith(szPos, "--"))
	{
		bDashed = false;
	}
	else if (StringStartsWith(szPos, ".."))
	{
		bDashed = true;
	}
	else
	{
		return Fail(iLine, "not a line a class diagram has: a class, a member, an annotation or a relation (A <|-- B, A *-- B, A o-- B, A --> B, A ..> B, A ..|> B, A -- B, A .. B)");
	}
	szPos += 2;
	eToEnd = MCE_None;
	for (i = MCE_Arrow; i > MCE_None; i--)
	{
		if (StringStartsWith(szPos, gaszMermaidToEnds[i]))
		{
			eToEnd = (EMermaidClassEnd)i;
			szPos += StrLen(gaszMermaidToEnds[i]);
			break;
		}
	}
	if ((*szPos != ' ') && (*szPos != '\t'))
	{
		return Fail(iLine, "a relation's line is -- or .., an end on either side, then a space");
	}
	if (((eFromEnd == MCE_Triangle) && (eToEnd != MCE_None)) || ((eToEnd == MCE_Triangle) && (eFromEnd != MCE_None)))
	{
		return Fail(iLine, "a relation with a triangle has nothing at its other end");
	}
	szPos = SkipBlanks(szPos);
	if (*szPos == '"')
	{
		return Fail(iLine, "a relation's cardinality isn't read");
	}
	szTo = szPos;
	szPos = SkipBlanks(ReadName(szTo, &uiToLength));
	if (uiToLength == 0)
	{
		return Fail(iLine, "a relation's other class is a C++ name");
	}
	if ((*szPos != '\0') && (*szPos != ':'))
	{
		return Fail(iLine, "after a relation's classes only \" : \" and its label");
	}

	uiFrom = AddClass(szLine, uiFromLength, iLine);
	uiTo = AddClass(szTo, uiToLength, iLine);
	psRelation = masRelations.Add();
	psRelation->uiFrom = uiFrom;
	psRelation->uiTo = uiTo;
	psRelation->eFromEnd = eFromEnd;
	psRelation->eToEnd = eToEnd;
	psRelation->bDashed = bDashed;
	psRelation->iLine = iLine;
	psRelation->szLabel.Init((*szPos == ':') ? szPos + 1 : "");
	psRelation->szLabel.StripWhitespace();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The class named, added if it is new: its index.
//
//////////////////////////////////////////////////////////////////////////
size CMermaidClassDiagram::AddClass(const char* szName, size uiLength, int32 iLine)
{
	size	uiClass;

	uiClass = FindClass(szName, uiLength);
	if (uiClass == MAX_SIZE)
	{
		uiClass = masClasses.NumElements();
		masClasses.Add()->Init(szName, uiLength, iLine);
	}
	return uiClass;
}


//////////////////////////////////////////////////////////////////////////
//
// The class with the name, or MAX_SIZE.
//
//////////////////////////////////////////////////////////////////////////
size CMermaidClassDiagram::FindClass(const char* szName, size uiLength)
{
	size	i;

	for (i = 0; i < masClasses.NumElements(); i++)
	{
		if ((masClasses.Get(i)->szName.Length() == uiLength) && (memcmp(masClasses.Get(i)->szName.Text(), szName, uiLength) == 0))
		{
			return i;
		}
	}
	return MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// A C++ name at szPos: its length in *puiLength (0 if there is none);
// what follows it.
//
//////////////////////////////////////////////////////////////////////////
const char* CMermaidClassDiagram::ReadName(const char* szPos, size* puiLength)
{
	const char*	szEnd;

	szEnd = szPos;
	if (IsAsciiNameStart(*szEnd))
	{
		while (IsAsciiNameCharacter(*szEnd))
		{
			szEnd++;
		}
	}
	*puiLength = szEnd - szPos;
	return szEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// Text as Mermaid shows it: each ~ before a name opens a generic's
// arguments (<), any other closes them (>): Ptr~CImage~ is Ptr<CImage>.
//
//////////////////////////////////////////////////////////////////////////
void CMermaidClassDiagram::ReadGenerics(const char* szText, size uiLength, CChars* pszDest)
{
	size	i;

	for (i = 0; i < uiLength; i++)
	{
		if (szText[i] == '~')
		{
			pszDest->Append(((i + 1 < uiLength) && IsAsciiNameStart(szText[i + 1])) ? '<' : '>');
		}
		else
		{
			pszDest->Append(szText[i]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was read, a line each: the direction and title, then each class,
// its annotation and its members (m for a method or f for a field, a for
// abstract and s for static, its name and its text), then each relation.
//
//////////////////////////////////////////////////////////////////////////
void CMermaidClassDiagram::Print(CChars* pszDest)
{
	static const char*	aszDirections[] = { "TB", "BT", "LR", "RL" };
	SMermaidClass*		psClass;
	SMermaidMember*		psMember;
	SMermaidRelation*	psRelation;
	size				i;
	size				j;

	pszDest->Append("classDiagram ")->Append(aszDirections[meDirection]);
	if (!mszTitle.Empty())
	{
		pszDest->Append(" \"")->Append(mszTitle)->Append('"');
	}
	pszDest->AppendNewLine();
	for (i = 0; i < masClasses.NumElements(); i++)
	{
		psClass = masClasses.Get(i);
		pszDest->Append("class ")->Append(psClass->szName);
		if (!psClass->szAnnotation.Empty())
		{
			pszDest->Append(" <<")->Append(psClass->szAnnotation)->Append(">>");
		}
		pszDest->AppendNewLine();
		for (j = 0; j < psClass->asMembers.NumElements(); j++)
		{
			psMember = psClass->asMembers.Get(j);
			pszDest->Append("  ")->Append(psMember->bMethod ? 'm' : 'f');
			pszDest->Append(psMember->bAbstract ? "a" : "")->Append(psMember->bStatic ? "s" : "");
			pszDest->Append(' ')->Append(psMember->szName)->Append(" | ")->Append(psMember->szText)->AppendNewLine();
		}
	}
	for (i = 0; i < masRelations.NumElements(); i++)
	{
		psRelation = masRelations.Get(i);
		pszDest->Append(masClasses.Get(psRelation->uiFrom)->szName)->Append(' ');
		pszDest->Append(gaszMermaidFromEnds[psRelation->eFromEnd])->Append(psRelation->bDashed ? ".." : "--")->Append(gaszMermaidToEnds[psRelation->eToEnd]);
		pszDest->Append(' ')->Append(masClasses.Get(psRelation->uiTo)->szName);
		if (!psRelation->szLabel.Empty())
		{
			pszDest->Append(" : ")->Append(psRelation->szLabel);
		}
		pszDest->AppendNewLine();
	}
}
