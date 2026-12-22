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
#ifndef __DEAD_STORE_H__
#define __DEAD_STORE_H__
#include "Inspection.h"
#include "LocalFlow.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A value stored to a local that no path reads: every path from the store sets the local again or leaves the function
//first (one of the checks within a function; Liu's dead code).  A scalar local's = and initialiser only; a
//literal stored (a reset to 0, NULL or false) isn't reported, nor is a local whose address is taken, that is passed to
//a reference that may set it, or that a lambda names.  A Warning (ruled 2026-12-18): 7 of 7 sampled were real.
class CDeadStore : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;
};


//A store found in an element (CDeadStoreFlow::Transfer): the local, the node storing it and the value stored.
struct SDeadStoreSet
{
	int				iLocal;
	CCPPSyntax*		pcNode;
	CCPPSyntax*		pcValue;
};


typedef CArrayTemplate<SDeadStoreSet>	CArrayDeadStoreSets;


//The flow: liveness, backward, a bit a local (union: read on some path from here).
class CDeadStoreFlow : public CLocalFlow
{
protected:
	CArrayDeadStoreSets		masSets;		//An element's stores and reads, found before they are applied.
	CArrayInt				maiReads;		//Each read's local and token, in pairs.
	CArrayInt				maiEscaped;		//Each local: 1 if it is aliased (its address, a reference, a lambda).

public:
	void	Init(CFlowGraph* pcGraph, SLocalFlowUnit* psUnit);
	void	Kill(void) override;
	void	Transfer(CCPPSyntax* pcElement, uint32* puiState, bool bReport) override;
	//noinspection DataClump: a node, the state it changes and whether to report are the flows' transfer, as CFlowAnalysis::Transfer gives them to each check.
	void	Walk(CCPPSyntax* pcNode, uint32* puiState, bool bReport) override;

protected:
	bool	Keeps(CCPPSyntaxInitDeclarator* pcDeclarator, ELocalFlowKind eKind, CCPPSymbol* pcClass) override;
	void	FindEscaped(CCPPSyntax* pcNode);
	bool	ReadOutside(int iLocal, CCPPSyntax* pcValue);
	bool	IsLiteral(CCPPSyntax* pcValue);
};


#endif // __DEAD_STORE_H__
