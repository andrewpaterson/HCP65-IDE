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
#ifndef __FEATURE_ENVY_H__
#define __FEATURE_ENVY_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/HashSetString.h"
#include "ClassInspection.h"
#include "ClassFields.h"


#define FEATURE_ENVY_FEWEST_FOREIGN	5	//The fewest fields of one other object a function uses (Marinescu's ATFD, "few").
#define FEATURE_ENVY_MOST_PROVIDERS	3	//The most other objects whose fields it uses (FDP, "few").


//The fields a body uses: its class's, and each other object's by the name it is reached through.
struct SFeatureEnvyUses
{
	CArrayInt	aiOwn;			//Each of its class's fields used, by token.
	CArrayInt	aiProviders;	//Each other object's name, by token, with the field of it used: a pair for each
	CArrayInt	aiForeign;		//field, in step.

	void	Init(void);
	void	Kill(void);
	size	CountProvided(int32 iProvider);
	size	CountProviders(void);
};


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A member function that uses FEATURE_ENVY_FEWEST_FOREIGN or more fields of one other object, under a third of its
//field uses its own class's, and no more than FEATURE_ENVY_MOST_PROVIDERS other objects' (Lanza and Marinescu's
//Feature Envy, 2006): the work belongs to the other object's class.  Fields are the house's (mszName), so a struct's
//plain members (psBody->iLine) aren't counted: the house reads structs as data.  Review.
class CFeatureEnvy : public CClassInspection
{
protected:
	CClassFields		mcFields;

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	void			Start(void) override;
	void			Stop(void) override;
	void			InspectClass(SClassBodies* psClass) override;
	void			FindUses(SCPPIndexBody* psBody, CHashSetString<>* pcOwnNames, SFeatureEnvyUses* psDest);
	void			Report(SClassBodies* psClass, SCPPIndexBody* psBody, SFeatureEnvyUses* psUses);
	void			AddOwnNames(SClassBodies* psClass, CHashSetString<>* pcDest);
};


#endif // __FEATURE_ENVY_H__

