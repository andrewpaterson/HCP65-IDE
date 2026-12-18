/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InspectionLib

Codaphela InspectionLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InspectionLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InspectionLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __LOCAL_FLOW_H__
#define __LOCAL_FLOW_H__
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "FlowAnalysis.h"


class CCPPSemanticPass;
class CCPPIndexUnit;
class CCPPIndexedFiles;
class CCPPSyntaxInitDeclarator;
class CCPPSyntaxName;
struct SCPPResolvedName;
class CCPPSyntaxParameter;
class CCPPSyntaxFunctionDefinition;
class CCPPSyntaxDeclSpecifiers;
class CCPPSyntaxDeclarator;


//What a local is, read from its declaration (CLocalFlow::DeclaredKind).
enum ELocalFlowKind
{
	LFK_Unknown,		//A template's parameter, decltype, a function, a nested declarator.
	LFK_Scalar,			//An integer, an enum, a float, a pointer.
	LFK_Class,
	LFK_Array,
	LFK_Reference,
};


//The unit a function's flows are of: its tokens, its semantic pass (what its names resolved to) and the index's record
//of it, which their findings go in (CUnitInspections::CheckFunction).
struct SLocalFlowUnit
{
	CCPPTokeniser*		pcTokeniser;
	CCPPSemanticPass*	pcPass;
	CCPPIndexUnit*		pcDest;
};


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A flow analysis of a function's locals (UninitialisedLocal's, KillPaths'): the variables its body declares that the
//check keeps (Keeps), found by their symbols, as the parser resolved each name.  What a local is (DeclaredKind) is read
//from its declaration, typedefs followed, as the index's check isn't kept and its types are gone by the time the unit
//is gathered (CCPPSemanticPass::Check's bKeep, which would type every expression).  Each element's expression walked in
//the order it runs (Walk, whose default walks the node's children), but for the operands that aren't run (sizeof,
//decltype, typeid, noexcept, a lambda's body).  A finding is kept in the index (CCPPIndexUnit::AddFinding), once a
//token.
class CLocalFlow : public CFlowAnalysis
{
protected:
	CCPPTokeniser*			mpcTokeniser;
	CCPPSemanticPass*		mpcPass;
	CCPPIndexUnit*			mpcDest;
	const char*				mszCheck;
	CArrayCPPSymbols		mapcLocals;		//The locals kept, a bit or more each.
	CArrayInt				maiReported;	//The tokens a finding was kept at.

public:
			void		Init(CFlowGraph* pcGraph, SLocalFlowUnit* psUnit, const char* szCheck, size uiBitsALocal, bool bMay, bool bBackward = false);
			void		Kill(void) override;
			size		NumLocals(void);
			void		Transfer(CCPPSyntax* pcElement, uint32* puiState, bool bReport) override;
			void		Entry(uint32* puiState) override;
	virtual	void		Walk(CCPPSyntax* pcNode, uint32* puiState, bool bReport);
			void		WalkChildren(CCPPSyntax* pcNode, uint32* puiState, bool bReport);

protected:
	virtual	bool		Keeps(CCPPSyntaxInitDeclarator* pcDeclarator, ELocalFlowKind eKind, CCPPSymbol* pcClass) =0;
	virtual	bool		KeepsParameter(CCPPSyntaxParameter* pcParameter, size uiIndex, ELocalFlowKind eKind);
			int			FindLocal(CCPPSyntax* pcExpression);
			int			DeclaredLocal(CCPPSyntaxInitDeclarator* pcDeclarator);
			void		LocalName(size uiLocal, CChars* pszDest);
			void		TokenText(int iToken, CChars* pszDest);
			void		Found(int iToken, const char* szMessage);
			void		FoundLocal(size uiLocal, int iToken, const char* szBefore, const char* szAfter);
			void		FindLocals(CCPPSyntax* pcBody);
			void		FindParameters(CCPPSyntaxFunctionDefinition* pcFunction);
			bool		ArgumentSets(CCPPSyntax* pcCall, size uiArgument);

	static	CCPPSymbol*		NameSymbol(CCPPSyntax* pcExpression);
	static	void			AppendTokenText(CCPPTokeniser* pcTokeniser, int iToken, CChars* pszDest);
	static	SCPPResolvedName*	ResolveCall(CCPPSemanticPass* pcPass, CCPPSyntax* pcCall);
	static	CCPPSymbol*		ComponentSymbol(CCPPSyntaxName* pcName, bool bQualified);
	static	CCPPSymbol*		TypeSymbol(CCPPSyntax* pcType);
	static	ELocalFlowKind	DeclaredKind(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSymbol** ppcClass, int iDepth);
};


#endif // __LOCAL_FLOW_H__
