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
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "ClassFields.h"


//////////////////////////////////////////////////////////////////////////
//
// The index's fields, linked by their classes, the first of each class
// lowest in the index.
//
//////////////////////////////////////////////////////////////////////////
void CClassFields::Init(CCPPIndex* pcIndex)
{
	CCPPIndexSymbol*	pcSymbol;
	CChars				szClass;
	int					iScope;
	size				i;

	mcFirstFields.Init();
	maiNextFields.Init();
	maiNextFields.Resize(pcIndex->NumSymbols());
	for (i = pcIndex->NumSymbols(); i > 0; i--)
	{
		maiNextFields.SetValue(i - 1, -1);
		pcSymbol = pcIndex->GetSymbol(i - 1);
		iScope = (int)pcSymbol->mszKey.FindFromEnd("::");
		if ((pcSymbol->meKind != CPPSK_Field) || (iScope <= 0))
		{
			continue;
		}
		szClass.Init(pcSymbol->mszKey.Text(), 0, (size)iScope);
		maiNextFields.SetValue(i - 1, GetFirst(szClass.Text()));
		mcFirstFields.Put(szClass.Text(), (int)(i - 1));
		szClass.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClassFields::Kill(void)
{
	maiNextFields.Kill();
	mcFirstFields.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first field of the class keyed szClass, -1 if it has none.
//
//////////////////////////////////////////////////////////////////////////
int CClassFields::GetFirst(const char* szClass)
{
	return mcFirstFields.Get(szClass, -1);
}


//////////////////////////////////////////////////////////////////////////
//
// The field after iField in its class, -1 after the last.
//
//////////////////////////////////////////////////////////////////////////
int CClassFields::GetNext(int iField)
{
	return maiNextFields.GetValue((size)iField);
}


//////////////////////////////////////////////////////////////////////////
//
// How many fields the class keyed szClass has.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: a count along one linked list; CJSONDocument::NumChildren counts along another, of other nodes.
size CClassFields::Count(const char* szClass)
{
	size	uiCount;
	int		iField;

	uiCount = 0;
	for (iField = GetFirst(szClass); iField >= 0; iField = GetNext(iField))
	{
		uiCount++;
	}
	return uiCount;
}

