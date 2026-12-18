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
#ifndef __CLASS_RELATIONS_H__
#define __CLASS_RELATIONS_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/HashMapPrimitiveTemplate.h"


//How one class is linked to another (CClassRelations).
enum EClassRelationKind
{
	CRK_Base,		//It derives from the other.
	CRK_Value,		//A field holds one by value.
	CRK_Pointer,	//A field points at one: X*, X& or Ptr<X>.
	CRK_Contains,	//A field is a template of it, CArrayTemplate<X>, written out or through a typedef.
	CRK_Uses,		//A member function's declaration in the class takes or returns one.

	CRK_NumKinds
};


//A class of the workspace's files (not the system headers'): its symbol, where it is defined, and whether that is a
//test's file (IsClassRelationTestFile).
struct SClassRelationClass
{
	int32	iSymbol;
	uint32	uiFile;
	int32	iLine;		//0 based.
	bool	bTest;
};


//One class linked to another, by one kind, and how many places say so.
struct SClassRelation
{
	int32	iFrom;		//The classes, by their place in CClassRelations' classes.
	int32	iTo;
	int32	iCount;
	uint8	uiKind;		//EClassRelationKind.
};


typedef CArrayTemplate<SClassRelationClass>	CArrayClassRelationClasses;
typedef CArrayTemplate<SClassRelation>		CArrayClassRelations;
typedef CArrayTemplate<CArrayInt>			CArrayClassRelationLines;


class CWorkspaceIndex;
class CCPPIndex;
struct SCPPIndexLocation;


//Every class-to-class link of the indexed solutions' own classes, with its kind: what a class diagram around a
//class (the IDE's class explorer, the website's class pages) chooses the neighbours it draws from.  Read from the index's places: a
//class named as a field's type, or in a template argument on a field's line, is held (by value, by pointer or in a
//template); named by a member function's declaration in the class body, used; and a typedef naming classes passes
//them on to the fields and declarations that name it (one typedef deep).  A template's specialisations, keyed
//with <>, are left out, as are links of a class to itself.
class CClassRelations
{
protected:
	CCPPIndex*					mpcIndex;
	CArrayClassRelationClasses	masClasses;
	CArrayClassRelations		masRelations;
	CArrayInt					maiClassOf;		//A symbol of the index to its place in masClasses, -1 if it isn't one.
	CHashMapLongTemplate<int32>	mcRelationOf;	//GetRelationKey to the relation's place in masRelations.
	CHashMapLongTemplate<int32>	mcFieldLines;	//A field's line (file << 32 | line) to its class's place in masClasses.
	CHashMapLongTemplate<int32>	mcTypedefLines;	//A typedef's line to its symbol.
	CArrayClassRelationLines	maaiTypedefTargets;	//Each typedef's targets, each its class's place << 3 | its EClassRelationKind.
	CHashMapIntTemplate<int32>	mcTypedefTargetsOf;	//A typedef's symbol to its targets' place in maaiTypedefTargets.
	CArrayChars					maszTexts;		//The files read, each by its place in maiTextOf.
	CArrayClassRelationLines	maaiLines;		//Each text's lines' starts.
	CArrayInt					maiTextOf;		//A file of the index to its text, -1 if it isn't read, -2 if it can't be.

public:
	void			Init(void);
	void			Kill(void);

	size			Run(CWorkspaceIndex* pcWorkspace);
	size			NumClasses(void) const;
	SClassRelationClass*	GetClass(size uiIndex);
	const char*		GetClassKey(size uiIndex);
	int32			FindClass(const char* szKey);
	size			NumRelations(void) const;
	SClassRelation*	GetRelation(size uiIndex);
	int32			GetCount(int32 iFrom, int32 iTo, EClassRelationKind eKind);
	void			Print(CChars* pszDest, const char* szRoot);

	static const char*	GetKindName(int iKind);

protected:
	void			FindClasses(CWorkspaceIndex* pcWorkspace);
	void			FindLines(void);
	void			FindTypedefTargets(void);
	void			FindLinks(void);
	void			AddLink(int32 iFrom, int32 iTo, EClassRelationKind eKind);
	void			AddTypedefLinks(int32 iFrom, int32 iTypedef, EClassRelationKind eUsed);
	EClassRelationKind	FindHeldKind(SCPPIndexLocation* psLocation, uint8 uiUsage);
	const char*		GetText(uint32 uiFile, int32 iLine, size* puiLineStart);
	static int64	GetLineKey(uint32 uiFile, int32 iLine);
	static int64	GetRelationKey(int32 iFrom, int32 iTo, int iKind);
};


bool IsClassRelationTestFile(const char* szFileName, const char* szSolutionFile);


#endif // __CLASS_RELATIONS_H__
