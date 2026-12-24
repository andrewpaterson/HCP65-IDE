/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __IDE_GIT_GRAPH_DRAW_H__
#define __IDE_GIT_GRAPH_DRAW_H__
#include "WindowLib/TreeRowDraw.h"
#include "GitLib/GitGraph.h"


//The lines between the log's commits, drawn before their subjects as IntelliJ IDEA draws them: a dot for each commit in
//its lane, and each branch's line in a colour of its own.  Node i is the graph's row i; a node past its last has none.
class CIDEGitGraphDraw : public CTreeRowDraw
{
CONSTRUCTABLE(CIDEGitGraphDraw);
DESTRUCTABLE(CIDEGitGraphDraw);
protected:
	CGitGraph	mcGraph;

public:
	void		Init(void);
	void		Class(void) override;
	void		Free(void) override;

	CGitGraph*	GetGraph(void);
	int32		GetRowDrawWidth(int32 iNode) override;
	void		DrawRow(int32 iNode, CImageDraw* pcDraw, SInt32Vec2 sOrigin, int32 iHeight) override;

protected:
	void		SetLineColour(CImageDraw* pcDraw, uint32 uiColour);
};


#endif // __IDE_GIT_GRAPH_DRAW_H__

