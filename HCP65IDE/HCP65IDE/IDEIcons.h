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
#ifndef __IDE_ICONS_H__
#define __IDE_ICONS_H__
#include "SupportLib/ImageCel.h"
#include "SupportLib/ColourFormat.h"
#include "SupportLib/ImageDraw.h"
#include "SupportLib/VectorPath.h"
#include "WindowLib/WindowTheme.h"
#include "IDEText.h"




//The kinds of file that have an icon of their own (CIDEIcons::FindFileIcon): ESourceFileKind's, then what the IDE knows
//of the others.
enum EIDEFileIcon
{
	IFI_CPP,		//++
	IFI_C,			//C
	IFI_Header,		//h
	IFI_Assembly,	//A
	IFI_Page,		//M, a Markdown page.
	IFI_Other,		//Lines of text and no badge.

	IFI_Count
};


//The kinds of C++ symbol (and macro) Go to Class and Go to Symbol show, each its letter in a coloured circle as CLion's.
enum EIDESymbolType
{
	IST_Class,		//C
	IST_Enum,		//E
	IST_Typedef,	//T
	IST_Namespace,	//N
	IST_Function,	//f
	IST_Variable,	//v, a variable, field or enumerator.
	IST_Macro,		//#

	IST_Count
};


//A tool window's toolbar's icons (CIDEResultsPane's), each a few lines.
enum EIDEToolIcon
{
	ITI_Rerun,			//An arrow round a circle.
	ITI_Previous,		//An arrow up.
	ITI_Next,			//An arrow down.
	ITI_ExpandAll,		//Arrow heads up and down, apart.
	ITI_CollapseAll,	//Arrow heads down and up, together.
	ITI_GroupByType,	//A bracket and a T.
	ITI_GroupByProject,	//A bracket and a P.
	ITI_GroupByClass,	//A bracket and a C.
	ITI_Preview,		//A pane with lines of text in its right half.
	ITI_SingleClick,	//A pointer.
	ITI_ReadAccess,		//An R.
	ITI_WriteAccess,	//A W.
	ITI_Pin,			//A pin.
	ITI_Settings,		//A cog.
	ITI_Replace,		//An arrow to the right.
	ITI_ReplaceAll,		//Two arrows to the right.
	ITI_ClassHierarchy,	//A box over two boxes, joined.
	ITI_Supertypes,		//An arrow up to a bar.
	ITI_Subtypes,		//An arrow down to a bar.
	ITI_Callers,		//An arrow in from the right to a bar.
	ITI_Callees,		//An arrow out to the right from a bar.
	ITI_Autoscroll,		//An arrow into a box.
	ITI_Export,			//An arrow up out of a tray.
	ITI_EditorOnly,		//A pane of lines of text.
	ITI_EditorAndPreview,	//A pane split down the middle: lines of text, and a hill.
	ITI_PreviewOnly,	//A pane with a hill and a sun in it.
	ITI_Back,			//An arrow to the left.
	ITI_Forward,		//An arrow to the right, short and pointed as Back's.
	ITI_ApplyFix,		//A bulb.
	ITI_Filter,			//A funnel.
	ITI_GroupBySeverity,	//A bracket and an exclamation mark.
	ITI_GroupByDirectory,	//A bracket and a folder.
	ITI_Rollback,		//An arrow turned back to the left.
	ITI_ShowDiff,		//Two arrows, right over left.
	ITI_Stop,			//A square.
	ITI_Count
};


//The main toolbar's buttons' icons, filled and coloured as IntelliJ IDEA's are (but drawn here).
enum EIDERunIcon
{
	IRI_Run,		//A green triangle pointing right: Start Without Debugging.
	IRI_Debug,		//A grey bug with a green triangle: Start Debugging.
	IRI_Profile,	//A grey stopwatch with a green triangle: Profile.
	IRI_Stop,		//A red square: Run while its tool runs (Stop Running).
	IRI_Count
};


//The IDE's 16 x 16 icons of the kinds of file: an outlined page, as the Jewel icons are, with a coloured badge on
//its bottom left that says what the file is: ++ for C++, C for C, h for a header, A for assembly and M for Markdown.
//And a tool window's toolbar's icons, drawn in one colour (the theme's icon colour, or its dim text's for a button that
//can't be used).  And the gutter's override marks, as IntelliJ IDEA's: a ringed O and an arrow beside it.
class CIDEIcons
{
public:
	static EIDEFileIcon		FindFileIcon(const char* szFileName);
	static Ptr<CImageCel>	CreateFileIcon(EIDEFileIcon eIcon, Ptr<CWindowTheme> pTheme, CColourFormatHelper* pcFormat);
	static Ptr<CImageCel>	CreateSymbolIcon(EIDESymbolType eType, Ptr<CWindowTheme> pTheme, CColourFormatHelper* pcFormat);
	static Ptr<CImageCel>	CreateToolIcon(EIDEToolIcon eIcon, ARGB32 sColour, CColourFormatHelper* pcFormat);
	static Ptr<CImageCel>	CreateProblemIcon(bool bWarning, Ptr<CWindowTheme> pTheme, CColourFormatHelper* pcFormat);
	static Ptr<CImageCel>	CreateReviewIcon(Ptr<CWindowTheme> pTheme, CColourFormatHelper* pcFormat);
	static Ptr<CImageCel>	CreateRunIcon(EIDERunIcon eIcon, ARGB32 sGrey, CColourFormatHelper* pcFormat);
	static Ptr<CImageCel>	CreateOverrideIcon(bool bUp, bool bDown, Ptr<CWindowTheme> pTheme, CColourFormatHelper* pcFormat);

protected:
	static void				Fill(CImageDraw* pcDraw, CVectorPath* pcPath, ARGB32 sColour);
	static void				AddLine(CVectorPath* pcPath, float64 fX1, float64 fY1, float64 fX2, float64 fY2);
	static void				AddLines(CVectorPath* pcPath, const float64* pafLines, size uiNumLines);
	static void				AddCircle(CVectorPath* pcPath, float64 fX, float64 fY, float64 fRadius);
	static void				AddArrows(CVectorPath* pcPath, bool bUp, bool bDown, float64 fRadius);
	static Ptr<CImage>		BeginIcon(void);
	static Ptr<CImageCel>	FinishIcon(Ptr<CImage> pImage, CColourFormatHelper* pcFormat);
};


#endif // __IDE_ICONS_H__

