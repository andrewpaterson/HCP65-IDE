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
#ifndef __IDE_SIGNATURES_H__
#define __IDE_SIGNATURES_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "CppCompilerLib/CPPHighlighter.h"
#include "IDECodeModel.h"
#include "IDERefactorUnit.h"


class CIDEContent;


//A parameter as one declaration or definition of the function writes it.  Ranges are lines and columns from 0 in
//its file, ends exclusive, as the syntax tree gives them.
struct SIDEWrittenParameter
{
	SCPPSyntaxRange	sAll;		//All of it, its default value too.
	SCPPSyntaxRange	sName;		//Its name; empty (its end is its start) where it has none.
	SCPPSyntaxRange	sDefault;	//From its = to the end of its default value; empty if it has none.
	bool			bName;
	bool			bDefault;
	CChars			szKey;		//Its symbol's key in the index, empty if it has no name: its uses in the body are found by it.
};


typedef CArrayTemplate<SIDEWrittenParameter>	CArrayIDEWrittenParameters;
typedef CArrayTemplate<SCPPSyntaxRange>			CArrayIDESyntaxRanges;


#define IDE_RETURN_PLAIN	0	//What it returns does nothing (a name, a literal, a comparison): it goes.
#define IDE_RETURN_EFFECTS	1	//It does something (a call, an assignment): it stays, as a statement.
#define IDE_RETURN_AND		2	//"return a && F();", a doing nothing and F() something: "if (a) { F(); }".
#define IDE_RETURN_OR		3	//"return a || F();": "if (!(a)) { F(); }".


//A return statement of a definition's body that returns something (not a lambda's in it, nor a local class's
//function's): Change Signature writes it again where the function is to return nothing.
struct SIDESignatureReturn
{
	SCPPSyntaxRange	sStatement;	//From its "return" to after its ;.
	SCPPSyntaxRange	sValue;		//What it returns.
	SCPPSyntaxRange	sLeft;		//IDE_RETURN_AND's and IDE_RETURN_OR's a,
	SCPPSyntaxRange	sRight;		//and F().
	uint8			uiShape;	//IDE_RETURN_...
	bool			bLast;		//It is its body's last statement: no "return;" need follow.
	bool			bInBlock;	//It is a statement of a { }, not all of what an if, an else or a loop runs.
	bool			bLeftBracketed;	//IDE_RETURN_AND's and IDE_RETURN_OR's a is written in brackets: "(i > 0) && F()".
};


typedef CArrayTemplate<SIDESignatureReturn>		CArrayIDESignatureReturns;


//A declaration or a definition of the function, or of one changed with it (an override, a member of its family).
struct SIDESignatureSite
{
	CChars						szFileName;
	CChars						szKey;			//The symbol it declares.
	int32						iLine;			//Of the function's name in it, from 0.
	int32						iColumn;
	SCPPSyntaxRange				sParameters;	//From after its parameters' ( to its ).
	SCPPSyntaxRange				sReturn;		//What it returns, as it writes it: from its type to its name ("const char*	").
	bool						bReturn;		//It writes one (a constructor doesn't).
	bool						bDefinition;
	bool						bFirst;			//It is where its symbol is first declared: a new default value is written here.
	CChars						szLabel;		//Where it is first declared: the label hand written assembly names its symbol by, as it was.
	size						uiNewName;		//Where its name is in its file's text once the change is made.

	//The rest of what it writes, for making a declaration or a definition from another (CIDEDefinitions).
	SCPPSyntaxRange				sAll;			//All of it: the declaration with its ; or the definition, with a template<...> of its own.
	SCPPSyntaxRange				sName;			//Its name as it writes it: "Init", "CFoo::Init".
	SCPPSyntaxRange				sAfter;			//From its parameters' ) to the end of what follows them (const, override).
	SCPPSyntaxRange				sBody;			//A definition's body, from its { to its }.
	bool						bBody;
	bool						bInClass;		//It is written in its class.
	bool						bPure;			//= 0.
	CChars						szOwnName;		//Its own name: "Init", "operator==", "~CFoo".
	CChars						szQualifiers;	//What follows its parameters that a definition outside its class writes too: " const".
	CChars						szOwnTemplate;	//Its own template<...>, if it has one: a function template's, or a class template's member's outside it.
	CChars						szClassQualifier;	//In its class: what its name is written after outside it, "NS::CFoo::", "CBox<M, I>::".
	CChars						szClassTemplate;	//...and the template<...> a class template's member is written under there; empty if it isn't one's.
	CArrayIDEWrittenParameters	asParameters;
	CArrayIDESignatureReturns	asReturns;		//A definition's body's returns of something.
	bool						bReturnsRead;	//All of them could be read: none is made by a macro.
	int32						iUnreadReturn;	//The line of the first that couldn't, from 0.

	void	Init(void);
	void	Kill(void);
};


//A call of the function (or of one changed with it).
struct SIDESignatureCall
{
	CChars					szFileName;
	int32					iLine;			//Of the function's name in it, from 0.
	int32					iColumn;
	SCPPSyntaxRange			sArguments;		//From after its arguments' ( to its ).
	CArrayIDESyntaxRanges	asArguments;
	CArrayInt				aiEffects;		//Whether each argument does something (a call, an assignment, ++, new): taking it out takes that out.
	bool					bValueUsed;		//What it returns is used: it isn't a statement by itself.
	bool					bBare;			//An object made with no brackets ("CBox cBox;", "new CBox"): sArguments is the empty place
											//they would go, and arguments it is given are written in ( ).

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplatePtr<SIDESignatureSite>	CArrayIDESignatureSites;
typedef CArrayTemplatePtr<SIDESignatureCall>	CArrayIDESignatureCalls;


//What Change Signature found for the function at the caret: every place it is declared, defined and called, and
//where it is named without being called.
struct SIDESignature
{
	CChars					szKey;
	CChars					szName;			//With its scopes: "CFoo::Init".
	bool					bChangeable;
	CChars					szWhyNot;
	size					uiOverrides;	//The functions changed with it: what overrides it and what it overrides,
	size					uiFamily;		//and what a template's body calls with it by one name (Refactorings.txt, T2).
	CChars					szFamily;
	CArrayIDESignatureSites	apsSites;		//The first is the declaration the dialog shows.
	CArrayIDESignatureCalls	apsCalls;
	CArrayIDELocations		asOtherUses;	//Where it is named but not called: its address taken, a pointer to it; and a
											//documentation page's reference to it (its uiUsage is CPPUT_Documentation).
	CArrayChars				aszOldTypes;	//The first declaration's parameters, for showing: each one's type,
	CArrayChars				aszOldNames;	//its name,
	CArrayChars				aszOldDefaults;	//and its default value.
	CChars					szOldReturn;	//What the first declaration says it returns, empty if it says nothing (a constructor).
	CChars					szOldName;		//Its name alone: "Init".
	CArrayChars				aszOverloads;	//The functions of its name in its scope, by their keys (its own too).
	int32					iCaretParameter;	//The parameter or argument the caret was in, when the function was found from inside its parentheses; else -1.

	void	Init(void);
	void	Kill(void);
};


//A function's signature as the code has it (FindSignature): every declaration and definition of it and of the
//functions changed with it (what overrides it, what it overrides, a template's family of one name), every call, and
//where it is named without being called, each as it writes its parameters, arguments and what it returns.  Change
//Signature changes what it finds; Convert Member, Introduce Parameter, the definitions' Generate and Move and the
//others read it, and a declaration or definition of their own (ReadSite).
class CIDESignatures : public CIDEFeature
{
CONSTRUCTABLE(CIDESignatures);
DESTRUCTABLE(CIDESignatures);
protected:
	CIDERefactorUnits	mcUnits;  //The files parsed for the signature being found.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	bool	FindSignature(SIDESignature* psDest, const char* szFileName = NULL, int iAtLine = -1, int iAtColumn = -1);
	bool	ReadSite(CIDERefactorUnit* pcUnit, SIDELocation* psLocation, const char* szKey, SIDESignatureSite* psSite, const char** pszWhyNot);
	char*	PrintSignature(SIDESignature* psSignature, CChars* pszDest);

protected:
	bool	AddSite(SIDESignature* psSignature, SIDELocation* psLocation, const char* szKey, const char** pszWhyNot);
	bool	AddCall(SIDESignature* psSignature, SIDELocation* psLocation);
	void	AddConstructions(SIDESignature* psSignature);
	void	AddConstruction(SIDESignature* psSignature, SIDELocation* psLocation);
	bool	AddInitializer(SIDESignature* psSignature, CIDERefactorUnit* pcUnit, CCPPSyntax* pcInitializer, const char* szFileName, SIDELocation* psWhere);
	void	AddUnreadConstruction(SIDESignature* psSignature, SIDELocation* psWhere);
	bool	AddBareObject(SIDESignature* psSignature, CIDERefactorUnit* pcUnit, int32 iLastToken, const char* szFileName);
	bool	TakesArguments(SIDESignature* psSignature, size uiArguments);
	bool	FindParenthesesName(int* piLine, int* piColumn, int32* piParameter);
	void	FindOldParameters(SIDESignature* psSignature);
	CCPPSyntaxDeclarator*	FindSiteDeclarator(CIDERefactorUnit* pcUnit, SIDELocation* psLocation);
	bool	ReadSiteParentheses(CIDERefactorUnit* pcUnit, SIDELocation* psLocation, const char* szKey, CCPPSyntaxFunctionSuffix* pcSuffix, SIDESignatureSite* psSite);
	bool	ReadSiteOuter(CIDERefactorUnit* pcUnit, CCPPSyntaxDeclarator* pcDeclarator, SIDESignatureSite* psSite, CCPPSyntaxClassSpecifier** ppcClass);
	void	ReadSiteReturns(CIDERefactorUnit* pcUnit, CCPPSyntax* pcBody, SIDESignatureSite* psSite);
	void	ReadClassQualifier(CIDERefactorUnit* pcUnit, CCPPSyntaxClassSpecifier* pcClass, SIDESignatureSite* psSite);
	void	ReadSiteReturn(CIDERefactorUnit* pcUnit, CCPPSyntaxDeclarator* pcDeclarator, SIDESignatureSite* psSite);
	bool	ReadWrittenParameters(CIDERefactorUnit* pcUnit, SIDELocation* psLocation, CCPPSyntaxFunctionSuffix* pcSuffix, SIDESignatureSite* psSite, const char** pszWhyNot);
};


void AppendIDERangeText(const char* szText, SCPPSyntaxRange* psRange, CChars* pszDest);
void AppendIDEPlace(const char* szFileName, int32 iLine, CChars* pszDest);


#endif // __IDE_SIGNATURES_H__
