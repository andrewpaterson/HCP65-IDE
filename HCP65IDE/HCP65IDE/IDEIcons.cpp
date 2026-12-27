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
#include <math.h>
#include "BaseLib/Chars.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageColour.h"
#include "SupportLib/ImageColourConverter.h"
#include "SupportLib/VectorShapes.h"
#include "IndexLib/SourceText.h"
#include "IndexLib/WorkspaceIndex.h"
#include "IDERenameAssembly.h"
#include "IDEIcons.h"


//The badges' colours: C++'s logo blue, C's slate, a header a purple towards C++'s blue, assembly green and Markdown grey.
#define IDE_ICON_CPP_COLOUR		Set32BitColour((uint8)0x55, (uint8)0x8C, (uint8)0xD6)
#define IDE_ICON_RUN_COLOUR		Set32BitColour((uint8)0x59, (uint8)0xA8, (uint8)0x69)
#define IDE_ICON_STOP_COLOUR	Set32BitColour((uint8)0xDB, (uint8)0x58, (uint8)0x60)
#define IDE_ICON_C_COLOUR		Set32BitColour((uint8)0x6B, (uint8)0x8F, (uint8)0xB5)
#define IDE_ICON_HEADER_COLOUR	Set32BitColour((uint8)0x89, (uint8)0x7B, (uint8)0xC9)
#define IDE_ICON_ASSEMBLY_COLOUR	Set32BitColour((uint8)0x4D, (uint8)0x9C, (uint8)0x5A)
#define IDE_ICON_PAGE_COLOUR	Set32BitColour((uint8)0x7A, (uint8)0x7E, (uint8)0x85)

//The symbols' circles, by EIDESymbolType: IntelliJ's class blue, enum green, typedef teal, namespace grey, function
//pink, variable purple and macro amber.
static uint8 gauiIDESymbolColours[IST_Count][3] =
{
	{ 0x35, 0x92, 0xC4 },
	{ 0x4D, 0x9C, 0x5A },
	{ 0x3A, 0x9E, 0x9A },
	{ 0x7A, 0x7E, 0x85 },
	{ 0xC7, 0x5A, 0x8E },
	{ 0x96, 0x6C, 0xC2 },
	{ 0xB8, 0x86, 0x2E },
};


//An icon's lines: each is x1, y1, x2, y2 in the 16 x 16 icon (before, the file and symbol icons' marks were written
//as calls, the tool icons' as these).
struct SIDEIconLines
{
	const float64*	pafLines;
	size			uiNumLines;
};


#define IDE_ICON_LINES(name)	{ gaf##name, sizeof(gaf##name) / (4 * sizeof(float64)) }


//A file's badge's mark, by EIDEFileIcon: ++, C, h, A and M.
static const float64 gafBadgeCPP[] =
{
	1.5, 11.5, 5.5, 11.5,
	3.5, 9.5, 3.5, 13.5,
	6.5, 11.5, 10.5, 11.5,
	8.5, 9.5, 8.5, 13.5,
};
static const float64 gafBadgeC[] =
{
	8.5, 9.5, 5.5, 9.5,
	5.5, 9.5, 4.0, 11.0,
	4.0, 11.0, 4.0, 12.0,
	4.0, 12.0, 5.5, 13.5,
	5.5, 13.5, 8.5, 13.5,
};
static const float64 gafBadgeHeader[] =
{
	4.5, 8.5, 4.5, 14.5,
	4.5, 11.0, 6.0, 10.5,
	6.0, 10.5, 7.0, 10.5,
	7.0, 10.5, 7.5, 11.5,
	7.5, 11.5, 7.5, 14.5,
};
static const float64 gafBadgeAssembly[] =
{
	3.5, 13.5, 6.0, 9.0,
	6.0, 9.0, 8.5, 13.5,
	4.5, 12.5, 7.5, 12.5,
};
static const float64 gafBadgePage[] =
{
	3.5, 14.0, 3.5, 9.5,
	3.5, 9.5, 6.0, 12.0,
	6.0, 12.0, 8.5, 9.5,
	8.5, 9.5, 8.5, 14.0,
};
static const SIDEIconLines	gasIDEBadgeMarks[] =
{
	IDE_ICON_LINES(BadgeCPP),
	IDE_ICON_LINES(BadgeC),
	IDE_ICON_LINES(BadgeHeader),
	IDE_ICON_LINES(BadgeAssembly),
	IDE_ICON_LINES(BadgePage),
};
static_assert(sizeof(gasIDEBadgeMarks) / sizeof(SIDEIconLines) == IFI_Other, "Each EIDEFileIcon with a badge needs its mark in gasIDEBadgeMarks.");


//The badges' colours, by EIDEFileIcon.
static const ARGB32	gasIDEBadgeColours[] =
{
	IDE_ICON_CPP_COLOUR,
	IDE_ICON_C_COLOUR,
	IDE_ICON_HEADER_COLOUR,
	IDE_ICON_ASSEMBLY_COLOUR,
	IDE_ICON_PAGE_COLOUR,
};
static_assert(sizeof(gasIDEBadgeColours) / sizeof(ARGB32) == IFI_Other, "Each EIDEFileIcon with a badge needs its colour in gasIDEBadgeColours.");


//A symbol's letter, by EIDESymbolType: C, E, T, N, f, v and #.
static const float64 gafLetterClass[] =
{
	10.5, 5.5, 6.5, 5.5,
	6.5, 5.5, 5.5, 6.5,
	5.5, 6.5, 5.5, 9.5,
	5.5, 9.5, 6.5, 10.5,
	6.5, 10.5, 10.5, 10.5,
};
static const float64 gafLetterEnum[] =
{
	10.5, 5.5, 5.5, 5.5,
	5.5, 5.5, 5.5, 10.5,
	5.5, 10.5, 10.5, 10.5,
	5.5, 8.0, 9.5, 8.0,
};
static const float64 gafLetterTypedef[] =
{
	5.0, 5.5, 11.0, 5.5,
	8.0, 5.5, 8.0, 11.0,
};
static const float64 gafLetterNamespace[] =
{
	5.5, 11.0, 5.5, 5.0,
	5.5, 5.0, 10.5, 11.0,
	10.5, 11.0, 10.5, 5.0,
};
static const float64 gafLetterFunction[] =
{
	10.0, 5.0, 8.5, 5.0,
	8.5, 5.0, 7.5, 6.0,
	7.5, 6.0, 7.5, 11.0,
	6.0, 7.5, 10.0, 7.5,
};
static const float64 gafLetterVariable[] =
{
	5.5, 6.5, 8.0, 10.5,
	8.0, 10.5, 10.5, 6.5,
};
static const float64 gafLetterMacro[] =
{
	7.0, 5.0, 6.0, 11.0,
	10.0, 5.0, 9.0, 11.0,
	5.0, 7.0, 11.0, 7.0,
	5.0, 9.5, 10.5, 9.5,
};
static const SIDEIconLines	gasIDESymbolLetters[] =
{
	IDE_ICON_LINES(LetterClass),
	IDE_ICON_LINES(LetterEnum),
	IDE_ICON_LINES(LetterTypedef),
	IDE_ICON_LINES(LetterNamespace),
	IDE_ICON_LINES(LetterFunction),
	IDE_ICON_LINES(LetterVariable),
	IDE_ICON_LINES(LetterMacro),
};
static_assert(sizeof(gasIDESymbolLetters) / sizeof(SIDEIconLines) == IST_Count, "Each EIDESymbolType needs its letter in gasIDESymbolLetters.");


//////////////////////////////////////////////////////////////////////////
//
// The icon a file has everywhere the IDE shows one (its tab, Solution
// Explorer, the choosers, the results), by its name's extension.
//
//////////////////////////////////////////////////////////////////////////
EIDEFileIcon CIDEIcons::FindFileIcon(const char* szFileName)
{
	switch (FindSourceFileKind(szFileName))
	{
	case SFK_CPP:
		return IFI_CPP;
	case SFK_C:
		return IFI_C;
	case SFK_Header:
		return IFI_Header;
	default:
		break;
	}
	if (IsIDEAssemblyFile(szFileName))
	{
		return IFI_Assembly;
	}
	return CWorkspaceIndex::IsPageFile(szFileName) ? IFI_Page : IFI_Other;
}


//////////////////////////////////////////////////////////////////////////
//
// A page with its top right corner folded, and but for IFI_Other a
// rounded badge over its bottom left with the file's mark in white.
// Points on pixel centres keep the strokes sharp.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the icon's points, a line each.
Ptr<CImageCel> CIDEIcons::CreateFileIcon(EIDEFileIcon eIcon, Ptr<CWindowTheme> pTheme, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pImage;
	CImageDraw		cDraw;
	CVectorPath		cPath;
	SFloat64Vec2	asPage[5];
	SFloat64Vec2	asBadge[8];
	size			i;

	pImage = BeginIcon();
	cDraw.Init(&pImage);

	//The page, its fold and, for a file with no badge, two lines of text.
	asPage[0].Init(3.5, 1.5);
	asPage[1].Init(9.5, 1.5);
	asPage[2].Init(12.5, 4.5);
	asPage[3].Init(12.5, 14.5);
	asPage[4].Init(3.5, 14.5);
	cPath.Init();
	cPath.BeginPart(true);
	for (i = 0; i < 5; i++)
	{
		AddVectorStroke(&cPath, &asPage[i], &asPage[(i + 1) % 5], 0.5);
	}
	AddLine(&cPath, 9.5, 1.5, 9.5, 4.5);
	AddLine(&cPath, 9.5, 4.5, 12.5, 4.5);
	if (eIcon == IFI_Other)
	{
		AddLine(&cPath, 5.5, 8.5, 10.5, 8.5);
		AddLine(&cPath, 5.5, 11.5, 10.5, 11.5);
	}
	Fill(&cDraw, &cPath, pTheme->GetColour(TC_Icon));
	cPath.Kill();

	if (eIcon != IFI_Other)
	{
		//A rounded rectangle from (0, 7) to (12, 16), its corners cut one pixel.
		asBadge[0].Init(1.0, 7.0);
		asBadge[1].Init(11.0, 7.0);
		asBadge[2].Init(12.0, 8.0);
		asBadge[3].Init(12.0, 15.0);
		asBadge[4].Init(11.0, 16.0);
		asBadge[5].Init(1.0, 16.0);
		asBadge[6].Init(0.0, 15.0);
		asBadge[7].Init(0.0, 8.0);
		cPath.Init();
		cPath.BeginPart(true);
		cPath.AddPolygon(asBadge, 8, false);
		Fill(&cDraw, &cPath, gasIDEBadgeColours[eIcon]);
		cPath.Kill();

		cPath.Init();
		cPath.BeginPart(true);
		AddLines(&cPath, gasIDEBadgeMarks[eIcon].pafLines, gasIDEBadgeMarks[eIcon].uiNumLines);
		Fill(&cDraw, &cPath, pTheme->GetColour(TC_BrightText));
		cPath.Kill();
	}
	cDraw.Kill();
	return FinishIcon(pImage, pcFormat);
}


//The tool icons' lines, by EIDEToolIcon: each line is x1, y1, x2, y2 in the 16 x 16 icon.
static const float64 gafRerun[] =
{
	11.21, 4.17, 12.53, 5.89,
	12.53, 5.89, 13.0, 8.0,
	13.0, 8.0, 12.53, 10.11,
	12.53, 10.11, 11.21, 11.83,
	11.21, 11.83, 9.29, 12.83,
	9.29, 12.83, 7.13, 12.92,
	7.13, 12.92, 5.13, 12.1,
	5.13, 12.1, 3.67, 10.5,
	3.67, 10.5, 3.02, 8.44,
	3.02, 8.44, 3.3, 6.29,
	3.3, 6.29, 4.46, 4.46,
	4.46, 4.46, 6.29, 3.3,
	11.2, 1.2, 11.2, 4.2,
	11.2, 4.2, 8.2, 4.2,
};
static const float64 gafPrevious[] =
{
	8.0, 13.0, 8.0, 3.0,
	4.0, 7.0, 8.0, 3.0,
	8.0, 3.0, 12.0, 7.0,
};
static const float64 gafNext[] =
{
	8.0, 3.0, 8.0, 13.0,
	4.0, 9.0, 8.0, 13.0,
	8.0, 13.0, 12.0, 9.0,
};
static const float64 gafExpandAll[] =
{
	4.0, 6.0, 8.0, 2.5,
	8.0, 2.5, 12.0, 6.0,
	4.0, 10.0, 8.0, 13.5,
	8.0, 13.5, 12.0, 10.0,
};
static const float64 gafCollapseAll[] =
{
	4.0, 2.5, 8.0, 6.0,
	8.0, 6.0, 12.0, 2.5,
	4.0, 13.5, 8.0, 10.0,
	8.0, 10.0, 12.0, 13.5,
};
static const float64 gafGroupByType[] =
{
	4.5, 3.0, 2.5, 3.0,
	2.5, 3.0, 2.5, 13.0,
	2.5, 13.0, 4.5, 13.0,
	7.0, 4.5, 13.0, 4.5,
	10.0, 4.5, 10.0, 11.5,
};
static const float64 gafGroupBySeverity[] =
{
	4.5, 3.0, 2.5, 3.0,
	2.5, 3.0, 2.5, 13.0,
	2.5, 13.0, 4.5, 13.0,
	10.0, 3.5, 10.0, 9.0,
	10.0, 11.0, 10.0, 12.5,
};
static const float64 gafGroupByDirectory[] =
{
	4.5, 3.0, 2.5, 3.0,
	2.5, 3.0, 2.5, 13.0,
	2.5, 13.0, 4.5, 13.0,
	6.5, 5.0, 9.0, 5.0,
	9.0, 5.0, 10.0, 6.5,
	10.0, 6.5, 14.0, 6.5,
	14.0, 6.5, 14.0, 11.5,
	14.0, 11.5, 6.5, 11.5,
	6.5, 11.5, 6.5, 5.0,
};
static const float64 gafGroupByProject[] =
{
	4.5, 3.0, 2.5, 3.0,
	2.5, 3.0, 2.5, 13.0,
	2.5, 13.0, 4.5, 13.0,
	7.5, 11.5, 7.5, 4.5,
	7.5, 4.5, 11.5, 4.5,
	11.5, 4.5, 12.5, 5.5,
	12.5, 5.5, 12.5, 7.0,
	12.5, 7.0, 11.5, 8.0,
	11.5, 8.0, 7.5, 8.0,
};
static const float64 gafGroupByClass[] =
{
	4.5, 3.0, 2.5, 3.0,
	2.5, 3.0, 2.5, 13.0,
	2.5, 13.0, 4.5, 13.0,
	12.5, 5.5, 11.5, 4.5,
	11.5, 4.5, 8.5, 4.5,
	8.5, 4.5, 7.5, 5.5,
	7.5, 5.5, 7.5, 10.5,
	7.5, 10.5, 8.5, 11.5,
	8.5, 11.5, 11.5, 11.5,
	11.5, 11.5, 12.5, 10.5,
};
static const float64 gafPreview[] =
{
	2.5, 3.5, 13.5, 3.5,
	13.5, 3.5, 13.5, 12.5,
	13.5, 12.5, 2.5, 12.5,
	2.5, 12.5, 2.5, 3.5,
	7.0, 3.5, 7.0, 12.5,
	9.0, 6.0, 11.5, 6.0,
	9.0, 8.0, 11.5, 8.0,
	9.0, 10.0, 11.5, 10.0,
};
static const float64 gafEditorOnly[] =
{
	2.5, 3.5, 13.5, 3.5,
	13.5, 3.5, 13.5, 12.5,
	13.5, 12.5, 2.5, 12.5,
	2.5, 12.5, 2.5, 3.5,
	4.5, 6.0, 11.5, 6.0,
	4.5, 8.0, 9.5, 8.0,
	4.5, 10.0, 11.5, 10.0,
};
static const float64 gafEditorAndPreview[] =
{
	2.5, 3.5, 13.5, 3.5,
	13.5, 3.5, 13.5, 12.5,
	13.5, 12.5, 2.5, 12.5,
	2.5, 12.5, 2.5, 3.5,
	8.0, 3.5, 8.0, 12.5,
	4.0, 6.0, 6.5, 6.0,
	4.0, 8.0, 6.5, 8.0,
	4.0, 10.0, 6.5, 10.0,
	9.5, 10.5, 10.75, 8.0,
	10.75, 8.0, 12.0, 10.5,
};
static const float64 gafPreviewOnly[] =
{
	2.5, 3.5, 13.5, 3.5,
	13.5, 3.5, 13.5, 12.5,
	13.5, 12.5, 2.5, 12.5,
	2.5, 12.5, 2.5, 3.5,
	4.5, 10.5, 7.0, 7.0,
	7.0, 7.0, 9.0, 9.5,
	9.0, 9.5, 10.0, 8.5,
	10.0, 8.5, 11.5, 10.5,
	10.5, 5.5, 11.0, 5.5,
};
static const float64 gafBack[] =
{
	13.0, 8.0, 3.0, 8.0,
	3.0, 8.0, 7.0, 4.0,
	3.0, 8.0, 7.0, 12.0,
};
static const float64 gafForward[] =
{
	3.0, 8.0, 13.0, 8.0,
	13.0, 8.0, 9.0, 4.0,
	13.0, 8.0, 9.0, 12.0,
};
static const float64 gafSingleClick[] =
{
	4.5, 2.5, 4.5, 12.5,
	4.5, 12.5, 7.0, 10.0,
	7.0, 10.0, 9.0, 13.5,
	4.5, 2.5, 11.5, 9.5,
	11.5, 9.5, 7.5, 9.8,
};
static const float64 gafReadAccess[] =
{
	5.5, 12.5, 5.5, 3.5,
	5.5, 3.5, 9.5, 3.5,
	9.5, 3.5, 10.5, 4.5,
	10.5, 4.5, 10.5, 7.0,
	10.5, 7.0, 9.5, 8.0,
	9.5, 8.0, 5.5, 8.0,
	8.0, 8.0, 10.5, 12.5,
};
static const float64 gafWriteAccess[] =
{
	2.5, 3.5, 5.0, 12.5,
	5.0, 12.5, 8.0, 6.5,
	8.0, 6.5, 11.0, 12.5,
	11.0, 12.5, 13.5, 3.5,
};
static const float64 gafPin[] =
{
	5.0, 2.5, 11.0, 2.5,
	6.0, 2.5, 6.0, 8.0,
	10.0, 2.5, 10.0, 8.0,
	3.5, 8.0, 12.5, 8.0,
	8.0, 8.0, 8.0, 13.5,
};
static const float64 gafSettings[] =
{
	11.0, 8.0, 10.43, 9.76,
	10.43, 9.76, 8.93, 10.85,
	8.93, 10.85, 7.07, 10.85,
	7.07, 10.85, 5.57, 9.76,
	5.57, 9.76, 5.0, 8.0,
	5.0, 8.0, 5.57, 6.24,
	5.57, 6.24, 7.07, 5.15,
	7.07, 5.15, 8.93, 5.15,
	8.93, 5.15, 10.43, 6.24,
	10.43, 6.24, 11.0, 8.0,
	8.0, 2.0, 8.0, 3.5,
	8.0, 12.5, 8.0, 14.0,
	2.0, 8.0, 3.5, 8.0,
	12.5, 8.0, 14.0, 8.0,
	3.8, 3.8, 4.9, 4.9,
	11.1, 11.1, 12.2, 12.2,
	3.8, 12.2, 4.9, 11.1,
	11.1, 4.9, 12.2, 3.8,
};
static const float64 gafReplace[] =
{
	2.5, 8.0, 13.0, 8.0,
	9.5, 4.5, 13.0, 8.0,
	9.5, 11.5, 13.0, 8.0,
};
static const float64 gafReplaceAll[] =
{
	2.5, 5.0, 13.0, 5.0,
	10.5, 2.5, 13.0, 5.0,
	10.5, 7.5, 13.0, 5.0,
	2.5, 11.0, 13.0, 11.0,
	10.5, 8.5, 13.0, 11.0,
	10.5, 13.5, 13.0, 11.0,
};
static const float64 gafClassHierarchy[] =
{
	8.0, 2.5, 8.0, 7.5,
	3.5, 7.5, 12.5, 7.5,
	3.5, 7.5, 3.5, 12.5,
	12.5, 7.5, 12.5, 12.5,
	6.0, 2.5, 10.0, 2.5,
	1.5, 12.5, 5.5, 12.5,
	10.5, 12.5, 14.5, 12.5,
};
static const float64 gafSupertypes[] =
{
	8.0, 13.5, 8.0, 5.0,
	8.0, 5.0, 4.5, 8.5,
	8.0, 5.0, 11.5, 8.5,
	3.5, 2.5, 12.5, 2.5,
};
static const float64 gafSubtypes[] =
{
	8.0, 2.5, 8.0, 11.0,
	8.0, 11.0, 4.5, 7.5,
	8.0, 11.0, 11.5, 7.5,
	3.5, 13.5, 12.5, 13.5,
};
static const float64 gafCallers[] =
{
	13.5, 8.0, 5.0, 8.0,
	5.0, 8.0, 8.5, 4.5,
	5.0, 8.0, 8.5, 11.5,
	2.5, 3.5, 2.5, 12.5,
};
static const float64 gafCallees[] =
{
	5.0, 8.0, 13.5, 8.0,
	13.5, 8.0, 10.0, 4.5,
	13.5, 8.0, 10.0, 11.5,
	2.5, 3.5, 2.5, 12.5,
};
static const float64 gafAutoscroll[] =
{
	7.0, 3.0, 13.5, 3.0,
	13.5, 3.0, 13.5, 13.0,
	13.5, 13.0, 7.0, 13.0,
	2.0, 8.0, 10.0, 8.0,
	10.0, 8.0, 7.5, 5.5,
	10.0, 8.0, 7.5, 10.5,
};
static const float64 gafApplyFix[] =
{
	6.0, 2.5, 10.0, 2.5,
	10.0, 2.5, 12.0, 4.5,
	12.0, 4.5, 12.0, 7.0,
	12.0, 7.0, 10.0, 10.0,
	10.0, 10.0, 6.0, 10.0,
	6.0, 10.0, 4.0, 7.0,
	4.0, 7.0, 4.0, 4.5,
	4.0, 4.5, 6.0, 2.5,
	6.0, 12.0, 10.0, 12.0,
	7.0, 14.0, 9.0, 14.0,
};
static const float64 gafFilter[] =
{
	2.5, 3.0, 13.5, 3.0,
	13.5, 3.0, 9.5, 8.0,
	9.5, 8.0, 9.5, 11.5,
	9.5, 11.5, 6.5, 13.5,
	6.5, 13.5, 6.5, 8.0,
	6.5, 8.0, 2.5, 3.0,
};
static const float64 gafExport[] =
{
	3.0, 13.0, 13.0, 13.0,
	3.0, 13.0, 3.0, 9.5,
	13.0, 13.0, 13.0, 9.5,
	8.0, 10.0, 8.0, 2.5,
	8.0, 2.5, 5.0, 5.5,
	8.0, 2.5, 11.0, 5.5,
};


static const float64 gafRollback[] =
{
	3.0, 6.0, 10.0, 6.0,
	10.0, 6.0, 12.5, 7.5,
	12.5, 7.5, 13.0, 9.5,
	13.0, 9.5, 12.0, 11.5,
	12.0, 11.5, 10.0, 12.5,
	10.0, 12.5, 6.0, 12.5,
	3.0, 6.0, 6.0, 3.0,
	3.0, 6.0, 6.0, 9.0,
};
static const float64 gafShowDiff[] =
{
	2.5, 5.0, 13.0, 5.0,
	10.5, 2.5, 13.0, 5.0,
	10.5, 7.5, 13.0, 5.0,
	3.0, 11.0, 13.5, 11.0,
	5.5, 8.5, 3.0, 11.0,
	5.5, 13.5, 3.0, 11.0,
};
static const float64 gafStop[] =
{
	4.5, 4.5, 11.5, 4.5,
	11.5, 4.5, 11.5, 11.5,
	11.5, 11.5, 4.5, 11.5,
	4.5, 11.5, 4.5, 4.5,
};
static const SIDEIconLines	gasIDEToolIcons[] =
{
	IDE_ICON_LINES(Rerun),
	IDE_ICON_LINES(Previous),
	IDE_ICON_LINES(Next),
	IDE_ICON_LINES(ExpandAll),
	IDE_ICON_LINES(CollapseAll),
	IDE_ICON_LINES(GroupByType),
	IDE_ICON_LINES(GroupByProject),
	IDE_ICON_LINES(GroupByClass),
	IDE_ICON_LINES(Preview),
	IDE_ICON_LINES(SingleClick),
	IDE_ICON_LINES(ReadAccess),
	IDE_ICON_LINES(WriteAccess),
	IDE_ICON_LINES(Pin),
	IDE_ICON_LINES(Settings),
	IDE_ICON_LINES(Replace),
	IDE_ICON_LINES(ReplaceAll),
	IDE_ICON_LINES(ClassHierarchy),
	IDE_ICON_LINES(Supertypes),
	IDE_ICON_LINES(Subtypes),
	IDE_ICON_LINES(Callers),
	IDE_ICON_LINES(Callees),
	IDE_ICON_LINES(Autoscroll),
	IDE_ICON_LINES(Export),
	IDE_ICON_LINES(EditorOnly),
	IDE_ICON_LINES(EditorAndPreview),
	IDE_ICON_LINES(PreviewOnly),
	IDE_ICON_LINES(Back),
	IDE_ICON_LINES(Forward),
	IDE_ICON_LINES(ApplyFix),
	IDE_ICON_LINES(Filter),
	IDE_ICON_LINES(GroupBySeverity),
	IDE_ICON_LINES(GroupByDirectory),
	IDE_ICON_LINES(Rollback),
	IDE_ICON_LINES(ShowDiff),
	IDE_ICON_LINES(Stop),
};
static_assert(sizeof(gasIDEToolIcons) / sizeof(SIDEIconLines) == ITI_Count, "Each EIDEToolIcon needs its lines in gasIDEToolIcons.");


//////////////////////////////////////////////////////////////////////////
//
// A tool window's toolbar's icon, its lines in sColour.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CIDEIcons::CreateToolIcon(EIDEToolIcon eIcon, ARGB32 sColour, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pImage;
	CImageDraw		cDraw;
	CVectorPath		cPath;

	pImage = BeginIcon();
	cDraw.Init(&pImage);
	cPath.Init();
	cPath.BeginPart(true);
	AddLines(&cPath, gasIDEToolIcons[eIcon].pafLines, gasIDEToolIcons[eIcon].uiNumLines);
	Fill(&cDraw, &cPath, sColour);
	cPath.Kill();
	cDraw.Kill();
	return FinishIcon(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// The main toolbar's icons: Run a green triangle and Stop a red square.
// Debug a bug (a body, a head, three legs a side and two feelers) and
// Profile a stopwatch (a ring, its button and a hand), both in sGrey and
// each with a small green Run triangle in its bottom right corner; what
// of the bug or the watch would touch the triangle is left out.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the icon's points, a line each.
Ptr<CImageCel> CIDEIcons::CreateRunIcon(EIDERunIcon eIcon, ARGB32 sGrey, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pImage;
	CImageDraw		cDraw;
	CVectorPath		cPath;
	SFloat64Vec2	asShape[4];
	float64			fAngle;
	float64			fNext;
	float64			x1;
	float64			y1;
	float64			x2;
	float64			y2;
	size			i;

	pImage = BeginIcon();
	cDraw.Init(&pImage);
	cPath.Init();
	cPath.BeginPart(true);
	if (eIcon == IRI_Run)
	{
		asShape[0].Init(4.0, 2.5);
		asShape[1].Init(13.5, 8.0);
		asShape[2].Init(4.0, 13.5);
		cPath.AddPolygon(asShape, 3, false);
		Fill(&cDraw, &cPath, IDE_ICON_RUN_COLOUR);
	}
	else if (eIcon == IRI_Stop)
	{
		asShape[0].Init(3.0, 3.0);
		asShape[1].Init(13.0, 3.0);
		asShape[2].Init(13.0, 13.0);
		asShape[3].Init(3.0, 13.0);
		cPath.AddPolygon(asShape, 4, false);
		Fill(&cDraw, &cPath, IDE_ICON_STOP_COLOUR);
	}
	else
	{
		if (eIcon == IRI_Debug)
		{
			//The bottom right leg is under the triangle.
			AddCircle(&cPath, 6.5, 7.9, 3.0);
			AddCircle(&cPath, 6.5, 3.4, 1.6);
			AddLine(&cPath, 3.7, 6.3, 1.3, 4.9);
			AddLine(&cPath, 3.4, 8.3, 0.9, 8.3);
			AddLine(&cPath, 3.9, 10.1, 1.8, 11.9);
			AddLine(&cPath, 9.3, 6.3, 11.7, 4.9);
			AddLine(&cPath, 9.6, 8.1, 12.0, 8.1);
			AddLine(&cPath, 5.7, 2.1, 4.6, 0.8);
			AddLine(&cPath, 7.3, 2.1, 8.4, 0.8);
		}
		else
		{
			//The ring's segments near the triangle are left out.
			for (i = 0; i < 24; i++)
			{
				fAngle = (float64)i * 2.0 * 3.14159265358979 / 24.0;
				fNext = (float64)(i + 1) * 2.0 * 3.14159265358979 / 24.0;
				x1 = 6.5 + 4.8 * cos(fAngle);
				y1 = 8.0 + 4.8 * sin(fAngle);
				x2 = 6.5 + 4.8 * cos(fNext);
				y2 = 8.0 + 4.8 * sin(fNext);
				if (((x1 > 9.0) && (y1 > 8.5)) || ((x2 > 9.0) && (y2 > 8.5)))
				{
					continue;
				}
				AddLine(&cPath, x1, y1, x2, y2);
			}
			AddLine(&cPath, 6.5, 1.2, 6.5, 3.2);
			AddLine(&cPath, 4.7, 1.2, 8.3, 1.2);
			AddLine(&cPath, 6.5, 8.0, 8.6, 5.9);
			AddCircle(&cPath, 6.5, 8.0, 0.9);
		}
		Fill(&cDraw, &cPath, sGrey);
		cPath.Kill();

		cPath.Init();
		cPath.BeginPart(true);
		asShape[0].Init(10.0, 9.5);
		asShape[1].Init(15.5, 12.5);
		asShape[2].Init(10.0, 15.5);
		cPath.AddPolygon(asShape, 3, false);
		Fill(&cDraw, &cPath, IDE_ICON_RUN_COLOUR);
	}
	cPath.Kill();
	cDraw.Kill();
	return FinishIcon(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIcons::Fill(CImageDraw* pcDraw, CVectorPath* pcPath, ARGB32 sColour)
{

	pcDraw->SetColour(sColour);
	pcDraw->DrawPath(pcPath);
}


//////////////////////////////////////////////////////////////////////////
//
// A one pixel wide stroke.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIcons::AddLine(CVectorPath* pcPath, float64 fX1, float64 fY1, float64 fX2, float64 fY2)
{
	SFloat64Vec2	sStart;
	SFloat64Vec2	sEnd;

	sStart.Init(fX1, fY1);
	sEnd.Init(fX2, fY2);
	AddVectorStroke(pcPath, &sStart, &sEnd, 0.5);
}


//////////////////////////////////////////////////////////////////////////
//
// Lines, each x1, y1, x2, y2 in pafLines.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIcons::AddLines(CVectorPath* pcPath, const float64* pafLines, size uiNumLines)
{
	size	i;

	for (i = 0; i < uiNumLines; i++)
	{
		AddLine(pcPath, pafLines[i * 4], pafLines[i * 4 + 1], pafLines[i * 4 + 2], pafLines[i * 4 + 3]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A filled circle, as a polygon of 24 sides.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIcons::AddCircle(CVectorPath* pcPath, float64 fX, float64 fY, float64 fRadius)
{
	SFloat64Vec2	asCircle[24];
	size			i;
	float64			fAngle;

	for (i = 0; i < 24; i++)
	{
		fAngle = (float64)i * 2.0 * 3.14159265358979 / 24.0;
		asCircle[i].Init(fX + fRadius * cos(fAngle), fY + fRadius * sin(fAngle));
	}
	pcPath->AddPolygon(asCircle, 24, false);
}


//////////////////////////////////////////////////////////////////////////
//
// The override mark's arrows, strokes fRadius thick each side of their
// lines, on IntelliJ IDEA's 14 pixel grid moved a pixel in: up from the
// middle on the right, and down from it, each with a head.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIcons::AddArrows(CVectorPath* pcPath, bool bUp, bool bDown, float64 fRadius)
{
	SFloat64Vec2	sStart;
	SFloat64Vec2	sEnd;
	SFloat64Vec2	sHead;
	float64			fTip;
	float64			fBack;
	size			i;

	for (i = 0; i < 2; i++)
	{
		if ((i == 0) ? !bUp : !bDown)
		{
			continue;
		}
		fTip = (i == 0) ? 1.5 : 14.5;
		fBack = (i == 0) ? 3.5 : 12.5;
		sStart.Init(12.5, fTip);
		sEnd.Init(12.5, (i == 0) ? ((bDown) ? 8.0 : 8.5) : ((bUp) ? 8.0 : 7.5));
		AddVectorStroke(pcPath, &sStart, &sEnd, fRadius);
		sHead.Init(10.5, fBack);
		AddVectorStroke(pcPath, &sStart, &sHead, fRadius);
		sHead.Init(14.5, fBack);
		AddVectorStroke(pcPath, &sStart, &sHead, fRadius);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An override mark's 16 x 16 icon, as IntelliJ IDEA's gutter's: a ringed
// O, the accent's for one that overrides (bUp) and the success colour's
// for one that is only overridden (bDown), its inside a tint of that, and
// an arrow on its right, up in the failure red for overriding, down in
// the icon grey for overridden, or both.  The ring is cut away a pixel
// round the arrows, as IntelliJ's is.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CIDEIcons::CreateOverrideIcon(bool bUp, bool bDown, Ptr<CWindowTheme> pTheme, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pImage;
	CImageDraw		cDraw;
	CVectorPath		cPath;
	SFloat64Vec2	sCentre;
	ARGB32			sRing;

	sRing = pTheme->GetColour(bUp ? TC_Accent : TC_Success);
	pImage = BeginIcon();
	cDraw.Init(&pImage);
	sCentre.Init(6.5, 8.0);

	cPath.Init();
	cPath.BeginPart(true);
	cPath.AddCircle(&sCentre, 4.5, false);
	Fill(&cDraw, &cPath, Weight32BitColours(sRing, pTheme->GetColour(TC_Gutter), 0.18f));
	cPath.Kill();

	cPath.Init();
	cPath.BeginPart(true);
	cPath.AddCircle(&sCentre, 5.5, false);
	cPath.AddCircle(&sCentre, 4.5, true);
	cPath.AddCircle(&sCentre, 3.0, false);
	cPath.AddCircle(&sCentre, 2.0, true);
	cPath.BeginPart(false);
	AddArrows(&cPath, bUp, bDown, 1.5);
	Fill(&cDraw, &cPath, sRing);
	cPath.Kill();

	if (bUp)
	{
		cPath.Init();
		cPath.BeginPart(true);
		AddArrows(&cPath, true, false, 0.5);
		Fill(&cDraw, &cPath, pTheme->GetColour(TC_Failure));
		cPath.Kill();
	}
	if (bDown)
	{
		cPath.Init();
		cPath.BeginPart(true);
		AddArrows(&cPath, false, true, 0.5);
		Fill(&cDraw, &cPath, pTheme->GetColour(TC_Icon));
		cPath.Kill();
	}
	cDraw.Kill();
	return FinishIcon(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// A 16 x 16 icon's image, clear, to draw on (before, each icon made its
// own).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CIDEIcons::BeginIcon(void)
{
	Ptr<CImage>		pImage;

	pImage = OTMalloc<CImage>(16, 16, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	pImage->Black();
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
// A drawn icon in the window's colour order, as a cel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CIDEIcons::FinishIcon(Ptr<CImage> pImage, CColourFormatHelper* pcFormat)
{
	pImage = CImageColourConverter::ConvertColour(LT_Transient, pImage, pcFormat->meOrder);
	return OTMalloc<CImageCel>(pImage);
}


//////////////////////////////////////////////////////////////////////////
//
// A problem's 16 x 16 icon, as IntelliJ IDEA's: an error a red circle, a
// warning an amber triangle, each with an exclamation mark.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CIDEIcons::CreateProblemIcon(bool bWarning, Ptr<CWindowTheme> pTheme, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pImage;
	CImageDraw		cDraw;
	CVectorPath		cPath;
	SFloat64Vec2	asShape[3];

	pImage = BeginIcon();
	cDraw.Init(&pImage);

	cPath.Init();
	cPath.BeginPart(true);
	if (bWarning)
	{
		asShape[0].Init(8.0, 1.0);
		asShape[1].Init(15.0, 14.5);
		asShape[2].Init(1.0, 14.5);
		cPath.AddPolygon(asShape, 3, false);
	}
	else
	{
		AddCircle(&cPath, 8.0, 8.0, 7.0);
	}
	Fill(&cDraw, &cPath, pTheme->GetColour(bWarning ? TC_Warning : TC_Failure));
	cPath.Kill();

	cPath.Init();
	cPath.BeginPart(true);
	AddLine(&cPath, 8.0, bWarning ? 5.5 : 4.0, 8.0, bWarning ? 10.0 : 9.0);
	AddLine(&cPath, 8.0, bWarning ? 12.0 : 11.5, 8.0, bWarning ? 12.5 : 12.0);
	Fill(&cDraw, &cPath, bWarning ? pTheme->GetColour(TC_Panel) : pTheme->GetColour(TC_BrightText));
	cPath.Kill();
	cDraw.Kill();
	return FinishIcon(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// A finding for review: a ring in the warnings' colour with a question
// mark in it, as a warning's triangle has an exclamation mark.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the icon's points, a line each.
Ptr<CImageCel> CIDEIcons::CreateReviewIcon(Ptr<CWindowTheme> pTheme, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pImage;
	CImageDraw		cDraw;
	CVectorPath		cPath;

	pImage = BeginIcon();
	cDraw.Init(&pImage);

	//A disc with another of the panel's colour in it.
	cPath.Init();
	cPath.BeginPart(true);
	AddCircle(&cPath, 8.0, 8.0, 7.0);
	Fill(&cDraw, &cPath, pTheme->GetColour(TC_Warning));
	cPath.Kill();
	cPath.Init();
	cPath.BeginPart(true);
	AddCircle(&cPath, 8.0, 8.0, 5.5);
	Fill(&cDraw, &cPath, pTheme->GetColour(TC_Panel));
	cPath.Kill();

	cPath.Init();
	cPath.BeginPart(true);
	AddLine(&cPath, 6.0, 6.3, 6.9, 5.0);
	AddLine(&cPath, 6.9, 5.0, 9.1, 5.0);
	AddLine(&cPath, 9.1, 5.0, 10.0, 6.3);
	AddLine(&cPath, 10.0, 6.3, 8.0, 8.2);
	AddLine(&cPath, 8.0, 8.2, 8.0, 9.2);
	AddLine(&cPath, 8.0, 11.2, 8.0, 11.5);
	Fill(&cDraw, &cPath, pTheme->GetColour(TC_Warning));
	cPath.Kill();
	cDraw.Kill();
	return FinishIcon(pImage, pcFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// A circle of the kind's colour with its letter in white.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CIDEIcons::CreateSymbolIcon(EIDESymbolType eType, Ptr<CWindowTheme> pTheme, CColourFormatHelper* pcFormat)
{
	Ptr<CImage>		pImage;
	CImageDraw		cDraw;
	CVectorPath		cPath;

	pImage = BeginIcon();
	cDraw.Init(&pImage);

	cPath.Init();
	cPath.BeginPart(true);
	AddCircle(&cPath, 8.0, 8.0, 7.0);
	Fill(&cDraw, &cPath, Set32BitColour(gauiIDESymbolColours[eType][0], gauiIDESymbolColours[eType][1], gauiIDESymbolColours[eType][2]));
	cPath.Kill();

	cPath.Init();
	cPath.BeginPart(true);
	AddLines(&cPath, gasIDESymbolLetters[eType].pafLines, gasIDESymbolLetters[eType].uiNumLines);
	Fill(&cDraw, &cPath, pTheme->GetColour(TC_BrightText));
	cPath.Kill();
	cDraw.Kill();
	return FinishIcon(pImage, pcFormat);
}
