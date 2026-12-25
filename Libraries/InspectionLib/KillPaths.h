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
#ifndef __KILL_PATHS_H__
#define __KILL_PATHS_H__
#include "Inspection.h"
#include "LocalFlow.h"


class CCPPSyntaxCallExpression;
class CCPPSyntaxMemberExpression;


//A Kill defined outside its class in a unit's tokens (Class<...>::Kill(...) {...}, a header's template's, whose body
//isn't parsed), by its class's name, and whether its body is {} (CKillPathsFlow::FindKillBodies, once a unit).
struct SKillBody
{
	int64	lliClass;
	bool	bEmpty;
};


typedef CArrayTemplate<SKillBody>	CArrayKillBodies;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A local object the house's way (a class with a member function Kill, its own or a base's that isn't a template's
//parameter, its Init called) that a path leaves Init and not Killed at a
//return or the end of the function; one Killed twice on a path; one used after its Kill (one of the checks within a
//function).  A class whose Kill does nothing ({}: a rectangle's) isn't followed: leaving one Init loses nothing.  A class with
//a destructor, its own or a base's (a CObject), cleans itself up, so one left Init isn't reported.  A member
//function whose name ends in Kill (CreateAndKill; not CanKill) Kills it; Read and Load (ReadString) Init one that
//isn't Init, as they do in the house's classes.  An Init whose result is tested (if (!o.Init()) return false;) leaves
//nothing to Kill on the way it failed, nor does such a Read, tested by an if, ReturnOnFalse or AssertFalse.  A member
//function written in its class that Inits the object's members makes a Killed one ready (Open), and one that Kills
//them ends it (Close, Readies); Fake and _Init leave nothing to Kill.  A call through what o.Init() returns (sz.Init()->
//Append(x)->DumpKill()) is o's.  A local whose address is taken, or that is passed, assigned, bound or returned as a whole, is handed on: what
//is done with it after isn't followed; nor is one whose member is set after its Kill, filled by hand again.  A test's
//assert of what a Kill leaves (AssertSize(0, cList.NumElements())) isn't a use.  Review until measured.
class CKillPaths : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;
};


//The flow: three bits a local (union: on some path): Init and not Killed since, Killed since, and Init by a Read (whose
//failing leaves nothing to Kill, as an Init's does, where a Read of one already Init doesn't).
class CKillPathsFlow : public CLocalFlow
{
protected:
	int64				mlliKill;
	CArrayKillBodies*	mpasBodies;
	bool				mbAsserting;	//Walking a test's assert (IsAssert).

public:
	void	Walk(CCPPSyntax* pcNode, uint32* puiState, bool bReport) override;
	void	EndWorld(uint32* puiState) override;
	void	EdgeWorld(CCPPSyntax* pcCondition, bool bTrue, uint32* puiState) override;
	void	SetKillName(int64 lliKill, CArrayKillBodies* pasBodies);

	static	void	FindKillBodies(CCPPTokeniser* pcTokeniser, CArrayKillBodies* pasDest);

protected:
	bool	Keeps(CCPPSyntaxInitDeclarator* pcDeclarator, ELocalFlowKind eKind, CCPPSymbol* pcClass) override;
	bool	MemberCall(CCPPSyntax* pcNode, uint32* puiState, bool bReport);
	int		StartCalled(CCPPSyntax* pcExpression, bool* pbRead);
	int		ChainLocal(CCPPSyntax* pcExpression);
	void	Killed(int iLocal, CCPPSyntax* pcNode, uint32* puiState, bool bReport);
	void	SetBits(uint32* puiState, int iLocal, bool bLive, bool bKilled, bool bRead);
	int		MemberLocal(CCPPSyntaxMemberExpression* pcMember);

	static	CCPPSyntaxMemberExpression*	CalledMember(CCPPSyntaxCallExpression* pcCall);
	bool	KillDoesNothing(CCPPSymbol* pcKill);
	bool	HasDestructor(CCPPSymbol* pcClass, int iDepth);
	bool	CleansItself(size uiLocal);
	CCPPSymbol*	LocalClass(size uiLocal);
	void	Readies(CCPPSymbol* pcClass, int64 lliFunction, int iDepth, bool* pbInits, bool* pbKills);
	void	Called(int iLocal, CCPPSyntaxMemberExpression* pcMember, uint32* puiState, bool bReport);
	bool	IsFalse(CCPPSyntax* pcExpression);
	void	StartFailed(CCPPSyntax* pcExpression, uint32* puiState);
	bool	IsAssert(CCPPSyntaxCallExpression* pcCall);

	static	bool	IsKillName(const char* szName);

	static	bool	EmptyBraces(CCPPTokeniser* pcTokeniser, int iToken, int iLast);
	void	Used(int iLocal, CCPPSyntax* pcNode, uint32* puiState, bool bReport);
	void	HandedOn(int iLocal, uint32* puiState);
	void	Leaves(int iToken, const char* szWhere, uint32* puiState);
};


#endif // __KILL_PATHS_H__
