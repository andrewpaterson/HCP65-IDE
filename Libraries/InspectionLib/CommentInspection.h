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
#ifndef __COMMENT_INSPECTION_H__
#define __COMMENT_INSPECTION_H__
#include "BaseLib/PrimitiveTypes.h"
#include "Inspection.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A check that reads a file's comments, which the index doesn't keep: InspectFileComments reads the file's lines and
//gives InspectComment each // comment's text and each block comment's text on each of its lines, not a string's or
//a character's that looks like one.
class CCommentInspection : public CInspection
{
protected:
			bool	InspectFileComments(const char* szFileName);
	virtual	void	InspectComment(const char* szFileName, int32 iLine, int32 iColumn, const char* szComment, size uiLength) = 0;
};


#endif // __COMMENT_INSPECTION_H__

