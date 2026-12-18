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
#include "FlowConditions.h"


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


//What CLocalFlow::RunWorlds gives each world a path is in.
enum ELocalFlowWorldStep
{
	LFWS_Walk,
	LFWS_Edge,
	LFWS_End
};


//The conditions a flow that asks for them keeps its facts apart for (CFlowConditions): 2^3 worlds.
#define LOCAL_FLOW_CONDITIONS	3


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
//token.  A may flow can keep its facts apart for each value of a few conditions (Init's uiConditions, CFlowConditions):
//its state is then worlds of muiWorldWords words, each the check's bits and a bit for whether a path is in it, and the
//check's Walk, EntryWorld, EdgeWorld and EndWorld are given each world a path is in, as though it were the state.
class CLocalFlow : public CFlowAnalysis
{
protected:
	CCPPTokeniser*			mpcTokeniser;
	CCPPSemanticPass*		mpcPass;
	CCPPIndexUnit*			mpcDest;
	const char*				mszCheck;
	CArrayCPPSymbols		mapcLocals;		//The locals kept, a bit or more each.
	CArrayInt				maiReported;	//The tokens a finding was kept at.
	CFlowConditions			mcConditions;
	CArrayCPPSymbols		mapcConditionLocals;	//The scalars a condition may test: nothing else reaches them.
	size					muiWorldWords;
	size					muiReachBit;	//In each world, after the check's bits: a path is in it.

public:
			void		Init(CFlowGraph* pcGraph, SLocalFlowUnit* psUnit, const char* szCheck, size uiBitsALocal, bool bMay, bool bBackward = false, size uiConditions = 0);
			void		Kill(void) override;
			size		NumLocals(void);
			void		Transfer(CCPPSyntax* pcElement, uint32* puiState, bool bReport) override;
			void		Entry(uint32* puiState) override;
			void		Edge(CCPPSyntax* pcCondition, bool bTrue, uint32* puiState) override;
			void		End(uint32* puiState) override;
	virtual	void		EntryWorld(uint32* puiState);
	virtual	void		EdgeWorld(CCPPSyntax* pcCondition, bool bTrue, uint32* puiState);
	virtual	void		EndWorld(uint32* puiState);
	virtual	void		Walk(CCPPSyntax* pcNode, uint32* puiState, bool bReport);
			void		WalkChildren(CCPPSyntax* pcNode, uint32* puiState, bool bReport);

	static	void		AppendTokenText(CCPPTokeniser* pcTokeniser, int iToken, CChars* pszDest);
	static	CCPPSymbol*	NameSymbol(CCPPSyntax* pcExpression);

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
			void		FindConditionLocals(CCPPSyntax* pcBody);
			uint32*		GetWorld(uint32* puiState, size uiWorld);
			void		RunWorlds(ELocalFlowWorldStep eStep, CCPPSyntax* pcNode, bool bFlag, uint32* puiState);
			bool		ArgumentSets(CCPPSyntax* pcCall, size uiArgument);

	static	SCPPResolvedName*	ResolveCall(CCPPSemanticPass* pcPass, CCPPSyntax* pcCall);
	static	CCPPSymbol*		ComponentSymbol(CCPPSyntaxName* pcName, bool bQualified);
	static	CCPPSymbol*		TypeSymbol(CCPPSyntax* pcType);
	static	ELocalFlowKind	DeclaredKind(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSymbol** ppcClass, int iDepth);
};


#endif // __LOCAL_FLOW_H__
