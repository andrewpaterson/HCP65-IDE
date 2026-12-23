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
#ifndef __IDE_USED_NAMES_H__
#define __IDE_USED_NAMES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "IDECodeModel.h"


class CIncludeGraph;


//A thing a piece of code names, and each place that declares or defines it.
struct SIDEUsedName
{
	CChars				szKey;		//A macro's is "#" and its name.
	uint8				uiKind;		//ECPPSymbolKind.
	CArrayIDELocations	asDeclared;
	int32				iAccess;	//What its class gives it, IDE_ACCESS_, once it is asked for; -1.
	int32				iInherited;	//...and what the class the code is of inherits it with, if that is another.

	void	Init(const char* szSymbol);
	void	Kill(void);
};


typedef CArrayTemplate<SIDEUsedName>	CArrayIDEUsedNames;


//What a piece of code names that is declared outside it, from the index: what a refactoring that writes the code in
//another file (Move Class's functions, Inline Function's bodies) has to see that the file has.  Not a function's own
//parameters and locals.
//
//FindMissing says what a file lacks of it: the solution's headers to #include, each of which nothing the file
//#includes reaches; and the names no #include can give it.  A thing that isn't the solution's (printf) is in neither:
//FindMissingSystem says which of the <> #includes that the code's own file has bring one.  FindLater says what the code's own file declares only further down than a
//place in it.
//Design page: Docs/ide/design/refactoring.md
class CIDEUsedNames
{
protected:
	CIDECodeModel*		mpcModel;
	CArrayIDEUsedNames	masNames;
	CChars				mszFileName;	//The file the code is in.

public:
	void			Init(CIDECodeModel* pcModel);
	void			Kill(void);

	void			Find(SIDEFileRange* psRange);
	void			FindMacros(SIDEFileRange* psRange, CWorkspaceFileTexts* pcTexts);
	void			AddFunction(const char* szKey, const char* szFileName);
	void			Remove(size uiIndex);
	size			NumNames(void) const;
	SIDEUsedName*	Get(size uiIndex);
	bool			IsSolutionHeader(const char* szFileName);
	void			FindMissing(const char* szFileName, CIncludeGraph* pcGraph, CArrayChars* paszHeaders, CArrayChars* paszNames, CArrayChars* paszNamesFiles);
	void			FindMissingSystem(const char* szFileName, CIncludeGraph* pcGraph, CArrayChars* paszIncludes);
	void			FindLater(int32 iLine, const char* szInClass, CIncludeGraph* pcGraph, CArrayChars* paszNames);

protected:
	void			AddNames(CArrayChars* paszKeys, SIDEFileRange* psRange);
	static void		RemoveMembers(CArrayChars* paszNames, CArrayChars* paszNamesFiles, size uiFirst);
	static void		FindSystemIncludes(int iFile, CIncludeGraph* pcGraph, CArrayInt* paiSystem, CArrayChars* paszSystem);
	static int32	FindMacroEndLine(const char* szText, int32 iLine);
	SIDELocation*	FindOwn(SIDEUsedName* psName, const char* szFileName);
	bool			IsHeaderNeeded(SIDEUsedName* psName, int iFile, CIncludeGraph* pcGraph, const char** pszHeader, bool* pbCircular);
};


#endif // __IDE_USED_NAMES_H__
