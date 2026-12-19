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
#ifndef __MERMAID_CLASS_DIAGRAM_H__
#define __MERMAID_CLASS_DIAGRAM_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Chars.h"
#include "MermaidFlowchart.h"


//What is at one end of a class diagram's relation.
enum EMermaidClassEnd
{
	MCE_None,
	MCE_Triangle,		//<| or |>: inheritance, or realisation dashed.
	MCE_Diamond,		//*: composition.
	MCE_HollowDiamond,	//o: aggregation.
	MCE_Arrow,			//< or >: an association, or a dependency dashed.
};


//A field or a method of a class, as its line has it.
struct SMermaidMember
{
	CChars	szText;			//As Mermaid shows it: its visibility, a generic's ~ made < and >, a method's return type after " : ".
	CChars	szName;			//The field's or method's name: the field's last word, the method's before its bracket.
	char	cVisibility;	//+ - # ~, or 0.
	bool	bMethod;		//It has brackets.
	bool	bAbstract;		//Ends with *.
	bool	bStatic;		//Ends with $.
	int32	iLine;			//Its line in the block, from 0.

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplate<SMermaidMember>	CArrayMermaidMembers;


struct SMermaidClass
{
	CChars					szName;
	CChars					szAnnotation;	//"interface" or "abstract"; empty if none.
	CArrayMermaidMembers	asMembers;
	int32					iLine;			//Where it is first named.

	void	Init(const char* szName, size uiLength, int32 iLine);
	void	Kill(void);
};


struct SMermaidRelation
{
	size				uiFrom;		//The class on its left.
	size				uiTo;		//The class on its right.
	EMermaidClassEnd	eFromEnd;
	EMermaidClassEnd	eToEnd;
	bool				bDashed;
	CChars				szLabel;
	int32				iLine;
};


typedef CArrayTemplate<SMermaidClass>		CArrayMermaidClasses;
typedef CArrayTemplate<SMermaidRelation>	CArrayMermaidRelations;


//A mermaid class diagram, strict: "classDiagram"; then "direction" and TB, BT, LR or RL; "class Name", with its
//members between { and } if it has any; "Name : member"; "<<interface>> Name" or "<<abstract>> Name", or the same in
//its braces; relations "A <end><line><end> B", the line -- or .., the ends <| or |>, *, o, < or > or none, a label
//after " : "; accTitle:; and %% comments.  A member is "+Type name" or "+name(parameters) Type", its visibility
//optional, a generic written Ptr~CImage~, a * at its end making it abstract and a $ static.  Anything else, notes,
//namespaces, cardinality and other annotations among it, is an error: its line and what is wrong (GetError).
//Design page: Docs/ide/design/code-model.md
class CMermaidClassDiagram
{
protected:
	EMermaidDirection		meDirection;
	CChars					mszTitle;
	CArrayMermaidClasses	masClasses;
	CArrayMermaidRelations	masRelations;
	CChars					mszError;
	int32					miErrorLine;	//The block's line, from 0; -1 if none.

public:
	void				Init(void);
	void				Kill(void);

	bool				Read(CArrayChars* paszLines);
	bool				Read(const char* szText);

	EMermaidDirection	GetDirection(void);
	const char*			GetTitle(void);
	size				NumClasses(void);
	SMermaidClass*		GetClass(size uiIndex);
	size				NumRelations(void);
	SMermaidRelation*	GetRelation(size uiIndex);
	size				FindClass(const char* szName, size uiLength);
	const char*			GetError(void);
	int32				GetErrorLine(void);
	void				Print(CChars* pszDest);

	static bool			IsClassDiagram(CArrayChars* paszLines);
	static void			ReadGenerics(const char* szText, size uiLength, CChars* pszDest);

protected:
	void				Clear(void);
	bool				Fail(int32 iLine, const char* szError);
	bool				ReadStatement(const char* szLine, int32 iLine, size* puiOpen);
	bool				ReadClass(const char* szLine, int32 iLine, size* puiOpen);
	bool				ReadAnnotation(const char* szLine, int32 iLine, size uiClass);
	bool				ReadMember(const char* szText, int32 iLine, size uiClass);
	bool				ReadRelation(const char* szLine, int32 iLine);
	size				AddClass(const char* szName, size uiLength, int32 iLine);
	const char*			ReadName(const char* szPos, size* puiLength);
};


#endif // __MERMAID_CLASS_DIAGRAM_H__
