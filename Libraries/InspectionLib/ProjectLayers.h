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
#ifndef __PROJECT_LAYERS_H__
#define __PROJECT_LAYERS_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"


class CAnalysis;
class CWorkspaceIndex;


//Every #include from one project's file of another project's (CProjectLayers' edges): the first, and how many.
struct SLayerEdge
{
	size	uiFrom;			//The projects, as the workspace numbers them.
	size	uiTo;
	size	uiCount;		//Its #includes.
	CChars	szFile;			//The first: the file that writes it,
	int32	iLine;			//where,
	int32	iColumn;
	CChars	szIncluded;		//and the file it finds.
};


typedef CArrayTemplate<SLayerEdge>	CArrayLayerEdges;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The workspace's projects' layers, as their files' #includes make them (no library's project references another):
//which project #includes which's files, and which it reaches through any others.  Shared by the checks that ask
//(CAnalysis::GetProjectLayers).
class CProjectLayers
{
protected:
	CAnalysis*			mpcAnalysis;
	CWorkspaceIndex*	mpcWorkspace;
	CArrayLayerEdges	masEdges;
	CArrayInt			maiReached;		//For each project, whether it reaches each project (itself too).

public:
	void			Init(CAnalysis* pcAnalysis);
	void			Kill(void);
	size			NumEdges(void);
	SLayerEdge*		GetEdge(size uiEdge);
	bool			Reaches(size uiFrom, size uiTo);
	bool			CanUse(const char* szUser, const char* szUsed);

protected:
	void			FindEdges(void);
	SLayerEdge*		FindEdge(size uiFrom, size uiTo);
	void			FindReached(void);
};


#endif // __PROJECT_LAYERS_H__

