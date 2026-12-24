/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela GitLib

Codaphela GitLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela GitLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela GitLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __GIT_GRAPH_H__
#define __GIT_GRAPH_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArraySize.h"
#include "BaseLib/ArrayUint32.h"


//Where a line of a commit's row goes.
enum EGitGraphLine
{
	GGL_Past,		//Down its lane, from the row's top to its bottom: from a commit above to one below.
	GGL_In,			//From its lane at the top to the commit: a child's line to it.
	GGL_Out,		//From the commit to its lane at the bottom: the line to one of its parents.
};


struct SGitGraphLine
{
	EGitGraphLine	eKind;
	uint32			uiLane;		//From 0 at the left.
	uint32			uiColour;	//A number for each branch's line, to be shown in one of the drawer's colours.
};


//The lines between a log's commits, as a graph beside them draws: each commit's lane, and what goes through its row.  It
//is given the commits as the log lists them, none before one made from it (Add), and only works a row out from those
//above, so it can be drawn while the log is being read.
//
//A lane is kept by the commit a line in it is going to.  A commit is in the first lane going to it, where the others
//going to it join it; its first parent goes on in its lane and each other parent in the lane already going to it, or
//else in the first one free.  A commit no line goes to, a branch's last, is in the first one free.
class CGitGraph
{
protected:
	CArrayChars						maszLanes;		//The hash each lane is going to, "" for a free one.
	CArrayUint32					mauiColours;	//Each lane's line's.
	uint32							muiNextColour;
	CArrayTemplate<SGitGraphLine>		masLines;		//Every row's.
	CArraySize						mauiRowStarts;	//Where each row's lines start in them.
	CArrayUint32					mauiRowLanes;	//The lane each row's commit is in.
	CArrayUint32					mauiRowColours;
	CArrayUint32					mauiRowWidths;	//How many lanes across each row is.

public:
	void			Init(void);
	void			Kill(void);
	void			Clear(void);

	void			Add(const char* szHash, const char* szParents);

	size			NumRows(void) const;
	uint32			GetLane(size uiRow);
	uint32			GetColour(size uiRow);
	uint32			GetWidth(size uiRow);
	size			NumLines(size uiRow);
	SGitGraphLine*	GetLine(size uiRow, size uiLine);

protected:
	size			FindLane(const char* szHash);
	void			AddLine(EGitGraphLine eKind, size uiLane);
};


#endif // __GIT_GRAPH_H__

