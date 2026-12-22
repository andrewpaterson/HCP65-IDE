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
#ifndef __BY_VALUE_PARAMETER_H__
#define __BY_VALUE_PARAMETER_H__
#include "BaseLib/Chars.h"
#include "BodyInspection.h"
#include "ClassFields.h"


//A struct with more fields than this, passed by value, is a copy worth saying.
#define BY_VALUE_PARAMETER_MOST_FIELDS	4

//How many lines a definition's parameters are read over.
#define BY_VALUE_PARAMETER_MOST_LINES	8


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A parameter that copies what a reference would do (the plan's B1; Tran: 1.39 times as common in AI code): a CChars,
//or a struct of more than BY_VALUE_PARAMETER_MOST_FIELDS fields, passed by value, which the body never changes.  A
//CChars's copy shares its caller's buffer (it has no copy constructor), so a by-value one that is changed is worse,
//and isn't this check's.  Read from the definition's text: its parameter list, the type a word, no pointer, reference
//or template.  Changed is assigned, incremented, its address taken, a field of it assigned or a member called that
//doesn't only read (gaszByValueParameterReading).  Review.
class CByValueParameter : public CBodyInspection
{
protected:
	CClassFields	mcFields;

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	void			Start(void) override;
	void			Stop(void) override;
	void			InspectBody(void) override;
	void			InspectParameter(CChars* pszParameter, int32 iLine, int32 iColumn);
	bool			GetCopied(const char* szType, CChars* pszDest);
	bool			IsChanged(const char* szName);
	static bool		IsReadingCall(const char* szMember);
	static bool		IsQualified(const char* szText);
	static int32	FindOpen(const char* szLine, const char* szName);
};


#endif // __BY_VALUE_PARAMETER_H__

