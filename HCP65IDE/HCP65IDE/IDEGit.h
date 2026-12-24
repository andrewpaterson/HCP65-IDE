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
#ifndef __IDE_GIT_H__
#define __IDE_GIT_H__
#include "SupportLib/FontColours.h"
#include "WindowLib/TreeContainer.h"
#include "GitLib/GitChanges.h"
#include "GitLib/GitRepository.h"
#include "GitLib/GitStatus.h"


class CIDEContent;


Ptr<CFont> GetGitStateFont(Ptr<CFontColours> pColours, EGitFileState eState);
ARGB32     GetGitStateColour(EGitFileState eState);
int32      AddIDEChangeNode(CIDEContent* pcContent, Ptr<CTreeContainer> pTree, int32 iParent, SGitChange* psChange, int64 iData);
void       GetIDEChangePath(CGitRepository* pcRepository, const char* szPath, CChars* pszDest);


#endif // __IDE_GIT_H__

