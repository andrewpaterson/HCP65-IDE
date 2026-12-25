/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ClaudeLib

Codaphela ClaudeLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ClaudeLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ClaudeLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __INDEX_ANSWER_H__
#define __INDEX_ANSWER_H__
#include "BaseLib/Chars.h"


//How much of an answer the model is given: more than this is left out, and the answer says so.
#define INDEX_ANSWER_PLACES	200
#define INDEX_ANSWER_LENGTH	24000

//How much of a line of code.
#define INDEX_ANSWER_CODE	160


//The text a call of one of the index's tools is answered with: lines, and places in files, those of one file under its
//name.  Past INDEX_ANSWER_PLACES places or INDEX_ANSWER_LENGTH characters a place is only counted.
//
//	/home/me/Code/Shape.cpp
//	  19: CShape::Move(int,int) call: Draw();
class CIndexAnswer
{
protected:
	CChars	mszText;
	CChars	mszFile;		//The file whose places are being added, empty for none.
	size	muiPlaces;		//Places and items added.
	size	muiLeftOut;		//And those there was no room for.
	bool	mbError;

public:
	void		Init(void);
	void		Kill(void);

	void		SetError(const char* szText);
	void		AddLine(const char* szLine);
	bool		AddItem(const char* szLine);
	bool		AddPlace(const char* szFile, int32 iLine, const char* szWhat, const char* szCode);
	void		AddLeftOut(size uiPlaces);
	void		AddCut(const char* szHow);

	const char*	GetText(void);
	size		GetLength(void) const;
	bool		IsError(void) const;
	size		NumPlaces(void) const;
	size		NumLeftOut(void) const;

protected:
	bool		HasRoom(size uiLength);
	void		AppendCode(CChars* pszDest, const char* szCode);
};


#endif // __INDEX_ANSWER_H__

