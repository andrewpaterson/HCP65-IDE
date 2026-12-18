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
#ifndef __FLOW_CONDITIONS_H__
#define __FLOW_CONDITIONS_H__
#include "BaseLib/ArrayTemplate.h"
#include "CppCompilerLib/CPPSyntax.h"
#include "CppCompilerLib/CPPSymbol.h"


class CCPPTokeniser;
class CFlowGraph;


//What a condition's atom tests of its local: that it isn't 0 (if (b)), that it equals a value, or that it is less or
//more than one.  != and !, >= and <= are these negated.
enum EFlowAtomTest
{
	FAT_True,
	FAT_Equal,
	FAT_Less,
	FAT_More,
};


//An atom of a function's conditions: one test of one local against a literal or an enumerator, true or false until
//the local is written.
struct SFlowAtom
{
	CCPPSymbol*		pcLocal;
	EFlowAtomTest	eTest;
	CCPPSyntax*		pcValue;	//The literal or enumerator; NULL for FAT_True.
	int				iUses;		//The conditions it is in.
	bool			bFlag;		//A literal is assigned to its local somewhere: a flag.
};


typedef CArrayTemplate<SFlowAtom>	CArrayFlowAtoms;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A function's conditions, for a flow that keeps its facts apart for each value of a few of them (ESP's property
//simulation, Das, Lerner and Seigle, PLDI 2002): the state is 2^K worlds of muiWorldWords words each, world w the
//one where atom k is true when bit k of w is.  A condition's way drops the worlds it contradicts (Edge); a write to an
//atom's local forgets it, joining each pair of worlds that differ only in it, or, a literal written, moves every
//world to the atom's value (Written).  The atoms kept are tests of the locals it is given (scalars no address,
//reference or lambda reaches) that two conditions or more make, or whose local a literal is assigned to, at most
//uiMaxAtoms of them, first in the body first; a local stepped (++, +=) is a counter, not kept.
class CFlowConditions
{
protected:
	CArrayFlowAtoms		masAtoms;
	CCPPTokeniser*		mpcTokeniser;
	size				muiWorldWords;

public:
	void	Init(CFlowGraph* pcGraph, CCPPTokeniser* pcTokeniser, CArrayCPPSymbols* papcLocals, size uiMaxAtoms, size uiWorldWords);
	void	Kill(void);

	size	NumWorlds(void);
	void	Edge(CCPPSyntax* pcCondition, bool bTrue, uint32* puiState);
	void	Written(CCPPSyntax* pcElement, uint32* puiState);

protected:
	int		Evaluate(CCPPSyntax* pcCondition, size uiWorld);
	int		Match(CCPPSyntax* pcLeaf, CArrayCPPSymbols* papcLocals, SFlowAtom* psDest, bool* pbNegated);
	int		FindAtom(SFlowAtom* psAtom);
	bool	SameValue(CCPPSyntax* pcValue, CCPPSyntax* pcOther);
	int		ValueOf(CCPPSyntax* pcValue, int64* plliDest, CCPPSymbol** ppcEnumerator);
	int		AtomGiven(SFlowAtom* psAtom, CCPPSyntax* pcValue);
	void	AddLeaves(CCPPSyntax* pcCondition, CArrayCPPSymbols* papcLocals, CArrayFlowAtoms* pasDest);
	void	Write(CCPPSymbol* pcLocal, CCPPSyntax* pcValue, uint32* puiState);
	void	Forget(size uiAtom, uint32* puiState);
	void	Assign(size uiAtom, bool bValue, uint32* puiState);
	void	JoinWorld(uint32* puiDest, uint32* puiSource);
	void	ClearWorld(uint32* puiWorld);
	uint32*	GetWorld(uint32* puiState, size uiWorld);
};


#endif // __FLOW_CONDITIONS_H__
