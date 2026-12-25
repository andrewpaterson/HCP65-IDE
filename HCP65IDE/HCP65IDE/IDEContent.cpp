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
#include <stdarg.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "SupportLib/ImageColour.h"
#include "SupportLib/ImageColourConverter.h"
#include "SupportLib/TrueTypeFont.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/Label.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/JewelImageGenerator.h"
#include "WindowLib/ToolTips.h"
#include "IDEGit.h"
#include "IDEText.h"
#include "IDEContent.h"
#include "IDERenameAssembly.h"


#define IDE_FONT_CHARACTERS		" !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~"
#define IDE_EXPLORER_WIDTH		320
#define IDE_BOLD_WEIGHT			700.0f	//Inter's bold.
#define IDE_PREVIEW_FONT_SIZE	14		//A page's preview's text, in pixels.
//The preview's characters: the code's, and the punctuation and symbols the pages use (a missing one isn't drawn).
#define IDE_PREVIEW_FONT_CHARACTERS	IDE_FONT_CHARACTERS "\xE2\x80\xA2\xE2\x97\xA6\xE2\x80\x93\xE2\x80\x94\xE2\x80\x98\xE2\x80\x99\xE2\x80\x9C\xE2\x80\x9D\xE2\x80\xA6\xC3\x97\xE2\x86\x92\xE2\x86\x90\xE2\x89\xA4\xE2\x89\xA5\xE2\x89\xA0\xC2\xB0\xC2\xB1\xC3\xA9"
#define IDE_BOTTOM_HEIGHT		180
#define IDE_STATUS_SHOWN		10000	//How long (ms) a status message stays.
#define IDE_PROGRESS_POLL		250		//How often (ms) the indexing's progress is shown while it lasts.


//Visual Studio's dark theme colours for C++, by ECPPHighlight.
struct SIDEHighlightColour
{
	uint8	r;
	uint8	g;
	uint8	b;
};


SIDEHighlightColour gasHighlightColours[] =
{
	{ 0x57, 0xA6, 0x4A },	//CPPH_Comment
	{ 0x6B, 0x6B, 0x6B },	//CPPH_Inactive
	{ 0x9B, 0x9B, 0x9B },	//CPPH_Directive
	{ 0xBE, 0xB7, 0xFF },	//CPPH_Macro
	{ 0x56, 0x9C, 0xD6 },	//CPPH_Keyword
	{ 0xB4, 0xB4, 0xB4 },	//CPPH_Operator
	{ 0xB5, 0xCE, 0xA8 },	//CPPH_Number
	{ 0xD6, 0x9D, 0x85 },	//CPPH_Character
	{ 0xD6, 0x9D, 0x85 },	//CPPH_String
	{ 0xC8, 0xC8, 0xC8 },	//CPPH_Namespace
	{ 0x4E, 0xC9, 0xB0 },	//CPPH_Class
	{ 0xB8, 0xD7, 0xA3 },	//CPPH_Enum
	{ 0x4E, 0xC9, 0xB0 },	//CPPH_Typedef
	{ 0xB8, 0xD7, 0xA3 },	//CPPH_TypeParameter
	{ 0x56, 0x9C, 0xD6 },	//CPPH_BuiltinType
	{ 0xDC, 0xDC, 0xAA },	//CPPH_Function
	{ 0x9C, 0xDC, 0xFE },	//CPPH_Variable
	{ 0xDA, 0xDA, 0xDA },	//CPPH_Field
	{ 0x9A, 0x9A, 0x9A },	//CPPH_Parameter
	{ 0xB8, 0xD7, 0xA3 },	//CPPH_Enumerator
	{ 0xC8, 0xC8, 0xC8 },	//CPPH_Label
	{ 0xDA, 0xDA, 0xDA },	//CPPH_Member
	{ 0xDC, 0xDC, 0xDC },	//CPPH_Unresolved
	{ 0xDC, 0xDC, 0xDC },	//CPPH_Identifier
};


//////////////////////////////////////////////////////////////////////////
//
// How the editor colours a name of a symbol of the kind, as the
// highlighter does (CCPPHighlighter::GetIdentifierKind), for what knows
// the symbol from the index rather than a parse: a results row.
//
//////////////////////////////////////////////////////////////////////////
ECPPHighlight GetIDESymbolHighlight(ECPPSymbolKind eKind)
{
	switch (eKind)
	{
	case CPPSK_Namespace:			return CPPH_Namespace;
	case CPPSK_Class:
	case CPPSK_ClassTemplate:		return CPPH_Class;
	case CPPSK_Enum:				return CPPH_Enum;
	case CPPSK_Typedef:
	case CPPSK_AliasTemplate:		return CPPH_Typedef;
	case CPPSK_TypeParameter:
	case CPPSK_TemplateTemplateParameter:	return CPPH_TypeParameter;
	case CPPSK_BuiltinType:			return CPPH_BuiltinType;
	case CPPSK_Function:
	case CPPSK_FunctionTemplate:	return CPPH_Function;
	case CPPSK_Variable:
	case CPPSK_VariableTemplate:	return CPPH_Variable;
	case CPPSK_Field:				return CPPH_Field;
	case CPPSK_Parameter:
	case CPPSK_ValueParameter:		return CPPH_Parameter;
	case CPPSK_Enumerator:			return CPPH_Enumerator;
	case CPPSK_Label:				return CPPH_Label;
	case CPPSK_Macro:				return CPPH_Macro;
	}
	return CPPH_Identifier;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetHighlightColour(ECPPHighlight eKind)
{
	SIDEHighlightColour*	psColour;

	if ((size)eKind >= sizeof(gasHighlightColours) / sizeof(SIDEHighlightColour))
	{
		eKind = CPPH_Identifier;
	}
	psColour = &gasHighlightColours[eKind];
	return Set32BitColour(psColour->r, psColour->g, psColour->b);
}


//////////////////////////////////////////////////////////////////////////
//
// A white font of szFontFilename's printable ASCII characters, upright or
// turned clockwise (for text read down a tool window's auto hide tab).  A
// variable font is fWeight (700 is bold), its default weight if 0.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CFont> GenerateIDEFont(const char* szFontFilename, const char* szName, float32 fPixelSize, EColourOrder eOrder, EFontTurn eTurn, float32 fWeight)
{
	CTrueTypeFont			cTrueTypeFont;
	CTrueTypeFontFactory	cFactory;
	CImageColourRGB			cColour;
	Ptr<CFontDescription>	pDescription;
	Ptr<CImage>				pImage;
	Ptr<CFont>				pFont;

	cTrueTypeFont.Init();
	if (!cTrueTypeFont.Load((char*)szFontFilename))
	{
		cTrueTypeFont.Kill();
		gcLogger.Error2(__METHOD__, " Could not load font [", szFontFilename, "].", NULL);
		return NULL;
	}
	if ((fWeight > 0.0f) && !cTrueTypeFont.SetAxis("wght", fWeight))
	{
		cTrueTypeFont.Kill();
		gcLogger.Error2(__METHOD__, " Font [", szFontFilename, "] has no weight axis.", NULL);
		return NULL;
	}

	cColour.Init(1.0f, 1.0f, 1.0f);
	cFactory.Init(&cTrueTypeFont, fPixelSize, eTurn);
	pDescription = cFactory.Describe((char*)szName, (char*)IDE_FONT_CHARACTERS);
	pImage = cFactory.Rasterise(pDescription, &cColour);
	if (pImage.IsNotNull())
	{
		if (pImage->GetColourOrder() != eOrder)
		{
			pImage = CImageColourConverter::ConvertColour(LT_Transient, pImage, eOrder);
		}
		pFont = OTMalloc<CFont>(pDescription, pImage);
	}
	cFactory.Kill();
	cTrueTypeFont.Kill();

	if (pFont.IsNull())
	{
		gcLogger.Error2(__METHOD__, " Could not make a font from [", szFontFilename, "].", NULL);
	}
	return pFont;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing: Setup makes the widgets.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::Init(void)
{
	PreInit();

	mcWorkspace.Init();
	mcCodeModel.Init(&mcWorkspace);
	mcFileTemplates.Init();
	mcDiagramFonts.Init();
	mbDiagramFonts = false;
	memset(&msDialogLook, 0, sizeof(msDialogLook));
	maFileIcons.Init();
	maSymbolIcons.Init();
	maProblemIcons.Init();
	maOverrideIcons.Init();
	maToolIcons.Init();
	mpMatchFont = NULL;
	mbKeepSettings = true;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	M_Pointer(mpWindow);
	M_Pointer(mpWhite);
	M_Pointer(mpTurnedWhite);
	M_Pointer(mpTurnedColours);
	M_Pointer(mpFontColours);
	M_Pointer(mpBoldWhite);
	M_Pointer(mpBoldColours);
	M_Pointer(mpTheme);
	M_Pointer(mpCodeFamily);
	M_Pointer(mpPreviewFamily);
	M_Pointer(mpDimFont);
	U_Pointer(msDialogLook.pcTheme);
	U_Pointer(msDialogLook.pcDimFont);
	U_Pointer(msDialogLook.pcWatcher);
	M_Pointer(mpMenuBar);
	M_Pointer(mpCommands);
	M_Pointer(mpViewMenu);
	M_Pointer(mpDock);
	M_Pointer(mpFolderIcon);
	M_Pointer(mpFileIcon);
	M_Embedded(maFileIcons);
	M_Embedded(maSymbolIcons);
	M_Embedded(maProblemIcons);
	M_Embedded(maOverrideIcons);
	M_Embedded(maToolIcons);
	M_Pointer(mpMatchFont);
	M_Pointer(mpScript);
	M_Pointer(mpCloseGuard);
	M_Pointer(mpEdit);
	M_Pointer(mpNavigator);
	M_Pointer(mpStructure);
	M_Pointer(mpRename);
	M_Pointer(mpFileRename);
	M_Pointer(mpSafeDelete);
	M_Pointer(mpIntroduceVariable);
	M_Pointer(mpSignatures);
	M_Pointer(mpRenameAssembly);
	M_Pointer(mpChangeSignature);
	M_Pointer(mpConflicts);
	M_Pointer(mpDefinitions);
	M_Pointer(mpMoveMembers);
	M_Pointer(mpMoveClass);
	M_Pointer(mpNewFile);
	M_Pointer(mpNewProject);
	M_Pointer(mpMoveNamespace);
	M_Pointer(mpInlineVariable);
	M_Pointer(mpIntroduceTypedef);
	M_Pointer(mpSolutionFileChooser);
	M_Pointer(mpExtractMethod);
	M_Pointer(mpInlineFunction);
	M_Pointer(mpMergeDuplicates);
	M_Pointer(mpExtractClass);
	M_Pointer(mpEncapsulateField);
	M_Pointer(mpIncludes);
	M_Pointer(mpConvertMacro);
	M_Pointer(mpConvertPointer);
	M_Pointer(mpRemoveVariable);
	M_Pointer(mpConvertEnum);
	M_Pointer(mpTemplateInterface);
	M_Pointer(mpMemberQualifier);
	M_Pointer(mpConvertMember);
	M_Pointer(mpContextActions);
	M_Pointer(mpTemplateParameter);
	M_Pointer(mpUsages);
	M_Pointer(mpFindInFiles);
	M_Pointer(mpFindWindow);
	M_Pointer(mpFind);
	M_Pointer(mpUserFile);
	M_Pointer(mpBookmarks);
	M_Pointer(mpBreakpointsWindow);
	M_Pointer(mpMarks);
	M_Pointer(mpRecent);
	M_Pointer(mpSwitcher);
	M_Pointer(mpLinkInfo);
	M_Pointer(mpParameterInfo);
	M_Pointer(mpQuickDefinition);
	M_Pointer(mpQuickDocumentation);
	M_Pointer(mpEditorSettings);
	M_Pointer(mpPaths);
	M_Pointer(mpCompletion);
	M_Pointer(mpHierarchy);
	M_Pointer(mpClassDiagram);
	M_Pointer(mpToolWindows);
	M_Pointer(mpDuplicates);
	M_Pointer(mpReformat);
	M_Pointer(mpOccurrences);
	M_Pointer(mpNavigationHistory);
	M_Pointer(mpCaretUsages);
	M_Pointer(mpPasteHistory);
	M_Pointer(mpIndexing);
	M_Pointer(mpProblems);
	M_Pointer(mpInspectionResults);
	M_Pointer(mpTodo);
	M_Pointer(mpProfiler);
	M_Pointer(mpDocuments);
	M_Pointer(mpDocumentAnchors);
	M_Pointer(mpMarkdownPreviews);
	M_Pointer(mpEditedFiles);
	M_Pointer(mpSolutions);
	M_Pointer(mpBuilding);
	M_Pointer(mpBuildConfigurations);
	M_Pointer(mpRunning);
	M_Pointer(mpSettings);
	M_Pointer(mpBreakpoints);
	M_Pointer(mpDebugging);
	M_Pointer(mpGitStatus);
	M_Pointer(mpExternalChanges);
	M_Pointer(mpDiffs);
	M_Pointer(mpAnnotate);
	M_Pointer(mpGitCommands);
	M_Pointer(mpGitWindow);
	M_Pointer(mpGitLog);
	M_Pointer(mpGitBranches);
	M_Pointer(mpGitLogCommands);
	M_Pointer(mpGitPush);
	M_Pointer(mpGitUpdate);
	M_Pointer(mpGitConflicts);
	M_Pointer(mpMergeTool);
	M_Pointer(mpGitHistory);
	M_Pointer(mpCommit);
	M_Pointer(mpAskClaude);
	M_Pointer(mpIndexServer);
	M_Pointer(mpEditorMenu);
	U_Unknown(CBuildWorkspace, mcWorkspace);
	U_Unknown(CIDECodeModel, mcCodeModel);
	U_Unknown(CIDEFileTemplates, mcFileTemplates);
	U_Unknown(CDiagramFonts, mcDiagramFonts);
	U_Bool(mbDiagramFonts);
	M_Pointer(mpStatusBar);
	M_Pointer(mpProgressLabel);
	U_Bool(mbKeepSettings);
}


//////////////////////////////////////////////////////////////////////////
//
// The widgets, fonts and theme are freed with the content's pointers.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::Free(void)
{
	size	i;

	//An object's memory is freed without its destructor running so the content and its listeners take themselves off
	//the widgets still here.
	if (mpViewMenu.IsNotNull())
	{
		mpViewMenu->GetOpeningEvent()->Remove(this);
		mpViewMenu->GetItemClickEvent()->Remove(this);
	}
	for (i = 0; mpDocuments.IsNotNull() && (i < mpDocuments->NumTabs()); i++)
	{
		if (mpDocuments->GetTab(i).IsNotNull() && mpDocuments->GetTab(i)->GetEditor().IsNotNull())
		{
			mpDocuments->GetTab(i)->GetEditor()->GetUndoEvent()->Remove(&mpEdit);
			mpDocuments->GetTab(i)->GetEditor()->GetUndoEvent()->Remove(&mpBreakpoints);
		}
	}
	if (mpDock.IsNotNull())
	{
		mpDock->SetListener(NULL);
	}
	if (mpWindow.IsNotNull())
	{
		mpWindow->GetActivationEvent()->Remove(&mpGitStatus);
		mpWindow->GetActivationEvent()->Remove(&mpExternalChanges);
		mpWindow->GetActivationEvent()->Remove(&mpIndexServer);
		mpWindow->ClearCloseApprover();
		mpWindow->SetCommands(NULL);  //Their functions are the content's parts'.
		mpWindow->SetToolTips(NULL);
		//The parts' posted calls: those that post on the window (a refactoring's command is posted on itself, and takes
		//its run back as it goes; a dialog posts on its own window).
		mpWindow->CancelPosted(&mpCloseGuard);
		if (mpBuilding.IsNotNull())
		{
			mpWindow->CancelPosted(&mpBuilding->GetFixes());
		}
		mpWindow->CancelPosted(&mpExternalChanges);
		mpWindow->CancelPosted(&mpRecent);
		mpWindow->CancelPosted(&mpSwitcher);
		mpWindow->CancelPosted(&mpHierarchy);
		mpWindow->CancelPosted(&mpNavigator);
		mpWindow->CancelPosted(&mpFindInFiles);
		mpWindow->CancelPosted(&mpDuplicates);
		mpWindow->CancelPosted(&mpUsages);
		mpWindow->CancelPosted(&mpRename);
		mpWindow->CancelPosted(&mpFileRename);
		mpWindow->CancelPosted(&mpIntroduceVariable);
		mpWindow->CancelPosted(&mpSolutions);
		mpWindow->CancelPosted(&mpBuildConfigurations);
		mpWindow->CancelPosted(&mpBuilding);
		mpWindow->CancelPosted(&mpNewFile);
		mpWindow->CancelPosted(&mpNewProject);
		mpWindow->CancelPosted(&mpDebugging);
	}

	//A build still running is stopped (an HCP65 build is waited for) before the solution it builds goes, and an analysis
	//running is cancelled and waited for before the code model whose thread runs it goes.
	if (mpBuilding.IsNotNull())
	{
		mpBuilding->StopBuild();
		mpBuilding->KillAnalysis();
	}
	//What git is doing is let finish, before its repositories go.
	if (mpGitCommands.IsNotNull())
	{
		mpGitCommands->StopAll();
	}
	//The edits thread finishes what completion asked of it before the code model that has the thread goes.
	if (mpCompletion.IsNotNull())
	{
		mpCompletion->Detach();
	}

	//The results windows' and the choosers' previews let go of the documents before anything goes, as
	//IDEResultsPane.h asks: nothing is given to them after this tick, but the rule holds where it does matter, a pane
	//let go of while the IDE runs.
	if (mpDocuments.IsNotNull())
	{
		mpUsages->Detach();
		mpFindInFiles->Detach();
		mpFindWindow->Detach();
		mpHierarchy->Detach();
		mpBookmarks->Detach();
		mpBreakpointsWindow->Detach();
		mpDuplicates->Detach();
		mpNavigator->Detach();
		mpQuickDefinition->Detach();
		mpRecent->Detach();
		mpSwitcher->Detach();
	}
	mcFileTemplates.Kill();
	mcDiagramFonts.Kill();
	mcCodeModel.Kill();
	mcWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The window's widgets.  Free still frees whatever was made when this
// fails.  szUIFont is the font of the menus, Solution Explorer and so on,
// szUIItalicFont its italic (a page's preview uses it), and szCodeFont the
// fixed width font files are edited in.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEContent::Setup(Ptr<CWindow> pWindow, const char* szUIFont, const char* szUIItalicFont, const char* szCodeFont)
{
	Ptr<CGridContainer>	pMain;
	SDockPlace			sPlace;
	Ptr<CToolbar>		pToolbar;
	CColourFormatHelper	cFormat;
	size				i;

	mpWindow = pWindow;

	mpWhite = GenerateIDEFont(szUIFont, "Inter 13px", 13.0f, pWindow->GetColourOrder());
	if (mpWhite.IsNull())
	{
		return false;
	}
	OTMallocHeld<CFontColours>(mpFontColours, mpWhite);
	mpBoldWhite = GenerateIDEFont(szUIFont, "Inter 13px Bold", 13.0f, pWindow->GetColourOrder(), FT_Upright, IDE_BOLD_WEIGHT);
	if (mpBoldWhite.IsNotNull())
	{
		OTMallocHeld<CFontColours>(mpBoldColours, mpBoldWhite);
	}
	mpTheme = CJewelTheme::CreateDarkTheme(pWindow, mpFontColours);
	pWindow->GetColourFormat(&cFormat);

	//The dialogs share the window's theme: they have the same colour format.
	mpDimFont = mpFontColours->GetFont(mpTheme->GetColour(TC_DimText));
	//Before any menu is made: an item disabled as it is added takes the dim font then (the results panes' menus).
	mpTheme->GetMenuStyle()->SetDimFont(mpDimFont);
	msDialogLook.Init(&mpTheme, &mpDimFont);
	mpFolderIcon = CJewelImageGenerator::CreateFolder(mpTheme->GetColour(TC_Icon), &cFormat);
	mpFileIcon = CJewelImageGenerator::CreateFile(mpTheme->GetColour(TC_Icon), &cFormat);

	OTMallocHeld<CFontFamily>(mpCodeFamily, "JetBrains Mono", IDE_FONT_CHARACTERS, (float32)IDE_CODE_FONT_SIZE, pWindow->GetColourOrder());
	if (!mpCodeFamily->SetFace(FS_Regular, szCodeFont))
	{
		return gcLogger.Error2(__METHOD__, " Could not load the code font [", szCodeFont, "].", NULL);
	}

	//A page's preview: the interface's font and its italic.
	OTMallocHeld<CFontFamily>(mpPreviewFamily, "Inter", IDE_PREVIEW_FONT_CHARACTERS, (float32)IDE_PREVIEW_FONT_SIZE, pWindow->GetColourOrder());
	if (!mpPreviewFamily->SetFace(FS_Regular, szUIFont) || !mpPreviewFamily->SetFace(FS_Bold, szUIFont, IDE_BOLD_WEIGHT) ||
		!mpPreviewFamily->SetFace(FS_Italic, szUIItalicFont) || !mpPreviewFamily->SetFace(FS_BoldItalic, szUIItalicFont, IDE_BOLD_WEIGHT))
	{
		return gcLogger.Error2(__METHOD__, " Could not load the preview's font [", szUIFont, "] or [", szUIItalicFont, "].", NULL);
	}
	LoadDiagramFonts(szUIFont);

	//The docking: the open files in the document well, the tool windows around it, see CDockManager.
	mpTurnedWhite = GenerateIDEFont(szUIFont, "Inter 13px Turned", 13.0f, pWindow->GetColourOrder(), FT_Clockwise);
	if (mpTurnedWhite.IsNotNull())
	{
		OTMallocHeld<CFontColours>(mpTurnedColours, mpTurnedWhite);
		OTMallocHeld<CDockManager>(mpDock, pWindow, mpTheme, mpTurnedColours->GetFont(mpTheme->GetColour(TC_Text)));
	}
	else
	{
		OTMallocHeld<CDockManager>(mpDock, pWindow, mpTheme, Ptr<CFont>());
	}
	mpDock->SetListener(this);
	for (i = 0; i < SFK_Count; i++)
	{
		maFileIcons.Add(CIDEIcons::CreateFileIcon((ESourceFileKind)i, mpTheme, &cFormat));
	}
	for (i = 0; i < IST_Count; i++)
	{
		maSymbolIcons.Add(CIDEIcons::CreateSymbolIcon((EIDESymbolType)i, mpTheme, &cFormat));
	}
	maProblemIcons.Add(CIDEIcons::CreateProblemIcon(false, mpTheme, &cFormat));
	maProblemIcons.Add(CIDEIcons::CreateProblemIcon(true, mpTheme, &cFormat));
	maProblemIcons.Add(CIDEIcons::CreateReviewIcon(mpTheme, &cFormat));
	maOverrideIcons.Add(CIDEIcons::CreateOverrideIcon(true, false, mpTheme, &cFormat));
	maOverrideIcons.Add(CIDEIcons::CreateOverrideIcon(false, true, mpTheme, &cFormat));
	maOverrideIcons.Add(CIDEIcons::CreateOverrideIcon(true, true, mpTheme, &cFormat));
	for (i = 0; i < 2 * ITI_Count; i++)
	{
		maToolIcons.Add(CIDEIcons::CreateToolIcon((EIDEToolIcon)(i % ITI_Count), mpTheme->GetColour((i < ITI_Count) ? TC_Icon : TC_DimText), &cFormat));
	}
	//Go to's matched characters are bold, if there's a bold font.
	mpMatchFont = (mpBoldColours.IsNotNull() ? mpBoldColours : mpFontColours)->GetFont(mpTheme->GetColour(TC_BrightText));

	//The features split out of the content, before the panes and menus they make.
	OTMallocHeld<CIDEScript>(mpScript, this);
	msDialogLook.pcWatcher = &mpScript;  //Every dialog the IDE shows is the script's to watch for a check.
	OTMallocHeld<CIDECloseGuard>(mpCloseGuard, this);
	OTMallocHeld<CIDEEdit>(mpEdit, this);
	OTMallocHeld<CIDENavigator>(mpNavigator, this);
	OTMallocHeld<CIDEStructure>(mpStructure, this);
	OTMallocHeld<CIDERename>(mpRename, this);
	OTMallocHeld<CIDEFileRename>(mpFileRename, this);
	OTMallocHeld<CIDESafeDelete>(mpSafeDelete, this);
	OTMallocHeld<CIDEIntroduceVariable>(mpIntroduceVariable, this);
	OTMallocHeld<CIDESignatures>(mpSignatures, this);
	OTMallocHeld<CIDERenameAssembly>(mpRenameAssembly, this);
	OTMallocHeld<CIDEChangeSignature>(mpChangeSignature, this);
	OTMallocHeld<CIDEConflicts>(mpConflicts, this);
	OTMallocHeld<CIDEDefinitions>(mpDefinitions, this);
	OTMallocHeld<CIDEMoveMembers>(mpMoveMembers, this);
	OTMallocHeld<CIDEMoveClass>(mpMoveClass, this);
	OTMallocHeld<CIDENewFile>(mpNewFile, this);
	OTMallocHeld<CIDENewProject>(mpNewProject, this);
	OTMallocHeld<CIDEMoveNamespace>(mpMoveNamespace, this);
	OTMallocHeld<CIDEInlineVariable>(mpInlineVariable, this);
	OTMallocHeld<CIDEIntroduceTypedef>(mpIntroduceTypedef, this);
	OTMallocHeld<CIDESolutionFileChooser>(mpSolutionFileChooser, this);
	OTMallocHeld<CIDEExtractMethod>(mpExtractMethod, this);
	OTMallocHeld<CIDEInlineFunction>(mpInlineFunction, this);
	OTMallocHeld<CIDEMergeDuplicates>(mpMergeDuplicates, this);
	OTMallocHeld<CIDEExtractClass>(mpExtractClass, this);
	OTMallocHeld<CIDEEncapsulateField>(mpEncapsulateField, this);
	OTMallocHeld<CIDEIncludes>(mpIncludes, this);
	OTMallocHeld<CIDEConvertMacro>(mpConvertMacro, this);
	OTMallocHeld<CIDEConvertPointer>(mpConvertPointer, this);
	OTMallocHeld<CIDERemoveVariable>(mpRemoveVariable, this);
	OTMallocHeld<CIDEConvertEnum>(mpConvertEnum, this);
	OTMallocHeld<CIDETemplateInterface>(mpTemplateInterface, this);
	OTMallocHeld<CIDEMemberQualifier>(mpMemberQualifier, this);
	OTMallocHeld<CIDEConvertMember>(mpConvertMember, this);
	OTMallocHeld<CIDETemplateParameter>(mpTemplateParameter, this);
	OTMallocHeld<CIDEContextActions>(mpContextActions, this);
	OTMallocHeld<CIDEUsages>(mpUsages, this);
	OTMallocHeld<CIDEFindInFiles>(mpFindInFiles, this);
	OTMallocHeld<CIDEFindWindow>(mpFindWindow, this);
	OTMallocHeld<CIDEFind>(mpFind, this);
	OTMallocHeld<CIDEUserFile>(mpUserFile, this);
	OTMallocHeld<CIDEBookmarks>(mpBookmarks, this);
	OTMallocHeld<CIDEBreakpointsWindow>(mpBreakpointsWindow, this);
	OTMallocHeld<CIDEMarks>(mpMarks, this);
	OTMallocHeld<CIDERecent>(mpRecent, this);
	OTMallocHeld<CIDESwitcher>(mpSwitcher, this);
	OTMallocHeld<CIDELinkInfo>(mpLinkInfo, this);
	OTMallocHeld<CIDEParameterInfo>(mpParameterInfo, this);
	OTMallocHeld<CIDEQuickDefinition>(mpQuickDefinition, this);
	OTMallocHeld<CIDEQuickDocumentation>(mpQuickDocumentation, this);
	OTMallocHeld<CIDEEditorSettings>(mpEditorSettings, this);
	OTMallocHeld<CIDEPaths>(mpPaths, this);
	mcFileTemplates.SetPaths(&mpPaths);
	OTMallocHeld<CIDECompletion>(mpCompletion, this);
	OTMallocHeld<CIDEHierarchy>(mpHierarchy, this);
	OTMallocHeld<CIDEClassDiagram>(mpClassDiagram, this);
	OTMallocHeld<CIDEToolWindows>(mpToolWindows, this);
	OTMallocHeld<CIDEDuplicates>(mpDuplicates, this);
	OTMallocHeld<CIDEReformat>(mpReformat, this);
	OTMallocHeld<CIDEOccurrences>(mpOccurrences, this);
	OTMallocHeld<CIDENavigationHistory>(mpNavigationHistory, this);
	OTMallocHeld<CIDECaretUsages>(mpCaretUsages, this);
	OTMallocHeld<CIDEPasteHistory>(mpPasteHistory, this);
	OTMallocHeld<CIDEIndexing>(mpIndexing, this);
	OTMallocHeld<CIDEProblems>(mpProblems, this);
	OTMallocHeld<CIDEInspectionResults>(mpInspectionResults, this);
	OTMallocHeld<CIDETodo>(mpTodo, this);
	OTMallocHeld<CIDEProfiler>(mpProfiler, this);
	OTMallocHeld<CIDEDocumentAnchors>(mpDocumentAnchors, this);
	OTMallocHeld<CIDEMarkdownPreviews>(mpMarkdownPreviews, this);
	OTMallocHeld<CIDEEditedFiles>(mpEditedFiles, this);
	OTMallocHeld<CIDEDocuments>(mpDocuments, this);
	OTMallocHeld<CIDESolutions>(mpSolutions, this);
	OTMallocHeld<CIDEBuilding>(mpBuilding, this);
	OTMallocHeld<CIDEConfigurations>(mpBuildConfigurations, this);
	OTMallocHeld<CIDERunning>(mpRunning, this);
	OTMallocHeld<CIDESettings>(mpSettings, this);
	OTMallocHeld<CIDEBreakpoints>(mpBreakpoints, this);
	OTMallocHeld<CIDEDebugging>(mpDebugging, this);

	//What is kept in the workspace's per-user file, in the order it is written.
	mpUserFile->AddPart(&mpBreakpoints);
	mpUserFile->AddPart(&mpDebugging);
	mpUserFile->AddPart(&mpBookmarks);
	mpUserFile->AddPart(&mpRecent);
	mpUserFile->AddPart(&mpNavigator);
	mpUserFile->AddPart(&mpMarkdownPreviews);
	OTMallocHeld<CIDEGitStatus>(mpGitStatus, this);
	OTMallocHeld<CIDEExternalChanges>(mpExternalChanges, this);
	OTMallocHeld<CIDEDiffs>(mpDiffs, this);
	OTMallocHeld<CIDEAnnotate>(mpAnnotate, this);
	OTMallocHeld<CIDEGitCommands>(mpGitCommands, this);
	OTMallocHeld<CIDEGitWindow>(mpGitWindow, this);
	OTMallocHeld<CIDEGitLog>(mpGitLog, this);
	OTMallocHeld<CIDEGitBranches>(mpGitBranches, this);
	OTMallocHeld<CIDEGitLogCommands>(mpGitLogCommands, this);
	OTMallocHeld<CIDEGitPush>(mpGitPush, this);
	OTMallocHeld<CIDEGitUpdate>(mpGitUpdate, this);
	OTMallocHeld<CIDEGitConflicts>(mpGitConflicts, this);
	OTMallocHeld<CIDEMergeTool>(mpMergeTool, this);
	OTMallocHeld<CIDEGitHistory>(mpGitHistory, this);
	OTMallocHeld<CIDECommit>(mpCommit, this);
	mpUserFile->AddPart(&mpCommit);
	OTMallocHeld<CIDEAskClaude>(mpAskClaude, this);
	OTMallocHeld<CIDEIndexServer>(mpIndexServer, this);

	//What the keys, menus and toolbar run (see CCommandSet), before the menus and toolbar are made from them.
	OTMallocHeld<CCommandSet>(mpCommands);
	pWindow->SetCommands(mpCommands);
	mpCommands->SetPostWindow(pWindow);  //A command that shows a dialog runs at the window's next tick (AddPosted).
	AddCommands();

	//Solution Explorer on the left.
	sPlace.BesideWell(DS_Left, IDE_EXPLORER_WIDTH);
	mpSolutions->CreateExplorerPane(&sPlace);

	//With it, as IntelliJ IDEA has Structure with Project: the active file's outline.
	sPlace.WithPane(IDE_EXPLORER_ID);
	mpStructure->CreatePane(&sPlace);
	mpCommit->CreatePane(&sPlace);
	mpDock->Show(mpSolutions->GetExplorerTool());

	//Under the well, tabbed together: what Find Usages (and Find All References) found, what the build wrote, how the
	//index is getting on, what the run configuration's tool wrote, the debugger's view and Claude.
	sPlace.BesideWell(DS_Bottom, IDE_BOTTOM_HEIGHT);
	mpUsages->CreatePane(&sPlace);

	sPlace.WithPane(IDE_USAGES_ID);
	mpFindWindow->CreatePane(&sPlace);
	mpDuplicates->CreatePane(&sPlace);
	mpBookmarks->CreatePane(&sPlace);
	mpBreakpointsWindow->CreatePane(&sPlace);
	mpHierarchy->CreatePane(&sPlace);
	mpBuilding->CreatePane(&sPlace);
	mpIndexing->CreatePane(&sPlace);
	mpProblems->CreatePane(&sPlace);
	mpInspectionResults->CreatePane();
	mpTodo->CreatePane(&sPlace);
	mpRunning->CreatePane(&sPlace);

	mpDebugging->CreatePane(&sPlace);
	mpProfiler->CreatePane(&sPlace);
	mpAskClaude->CreatePane(&sPlace);
	mpGitWindow->CreatePane(&sPlace);
	mpGitLog->CreateTab();
	mpGitCommands->CreateConsole();
	mpGitHistory->ListenToTabs();
	mpDock->Show(mpUsages->GetTool());

	//The toolbar: the configuration and the platform, as Visual Studio has them, then Run, Debug and Profile, as
	//IntelliJ IDEA has them.
	pToolbar = OTMalloc<CToolbar>(pWindow, mpTheme, false);
	pToolbar->Append(mpBuildConfigurations->CreateConfigurationBox());
	pToolbar->Append(mpBuildConfigurations->CreatePlatformBox());
	mpRunning->CreateStartButton(pToolbar);
	mpDebugging->CreateDebugButton(pToolbar);
	mpDebugging->CreateProfileButton(pToolbar);

	//The branch checked out, at the toolbar's right, as IntelliJ IDEA shows it.
	pToolbar->AddStretch();
	pToolbar->Append(mpGitStatus->CreateBranchButton());

	pMain = OTMalloc<CGridContainer>(pWindow);
	pMain->AddComponent(CreateMenuBar(), 0, 0, 1, 1, 1, 0);
	CreateEditorMenu();
	mpBookmarks->CreateGutterMenu();
	pWindow->SetTextMenu(mpTheme);  //Cut, Copy, Paste and Select All on text without a menu of its own: Build's, Indexing's.
	pMain->AddComponent(pToolbar, 0, 1, 1, 1, 1, 0);
	pMain->AddComponent(mpDock->GetArea(), 0, 2, 1, 1, 1, 1);

	//The status line along the bottom, as IntelliJ IDEA's: messages, and the progress on the right.
	OTMallocHeld<CStatusBar>(mpStatusBar, pWindow, mpTheme, mpFontColours->GetFont(mpTheme->GetColour(TC_Icon)));
	mpStatusBar->AddMessageField();
	mpProgressLabel = mpStatusBar->AddField(-1);
	pMain->AddComponent(mpStatusBar, 0, 3, 1, 1, 1, 0);
	mpSettings->AddZoomWheel(pMain);
	pWindow->SetContainer(pMain);
	pWindow->SetToolTips(OTMalloc<CToolTips>(pWindow, mpTheme));
	pWindow->GetActivationEvent()->Add(&mpGitStatus, &CIDEGitStatus::WindowActivated);
	pWindow->GetActivationEvent()->Add(&mpExternalChanges, &CIDEExternalChanges::WindowActivated);
	pWindow->GetActivationEvent()->Add(&mpIndexServer, &CIDEIndexServer::WindowActivated);

	//The close button asks to save changes first.
	pWindow->SetCloseApprover(&mpCloseGuard, &CIDECloseGuard::RequestExit);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// File, with Open Project/Solution, Add Solution, Close Solution, Recent
// Solutions, Clear Recent Solutions, Save, Save All, Compare with File,
// Settings and Exit;
// View, showing the tool windows; Git, with Compare with HEAD, a branch
// or a revision, and Annotate with Git Blame; Build; Debug; and Window, with Reset Window Layout and Close
// All Documents, as in Visual Studio.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuBar> CIDEContent::CreateMenuBar(void)
{
	Ptr<CMenuContainer>	pFile;
	Ptr<CMenuContainer>	pWindowMenu;
	Ptr<CMenuContainer>	pGitMenu;

	OTMallocHeld<CMenuBar>(mpMenuBar, mpWindow, mpTheme);
	pFile = mpMenuBar->CreateMenu("File");
	mpSolutions->AddFileItems(pFile);
	mpDocuments->AddFileItems(pFile);
	mpExternalChanges->AddFileItems(pFile);
	mpDiffs->AddFileItems(pFile);
	pFile->AddSeparator();
	pFile->AddItem(mpCommands->Find("File.Settings"));
	pFile->AddSeparator();
	pFile->AddItem(mpCommands->Find("File.Exit"));

	OTMallocHeld<CMenuContainer>(mpViewMenu, mpWindow, mpTheme);
	mpViewMenu->GetOpeningEvent()->Add(this, &CIDEContent::ViewMenuOpening);
	mpViewMenu->GetItemClickEvent()->Add(this, &CIDEContent::ViewItemClicked);

	mpMenuBar->AddMenu("Edit", mpEdit->CreateEditMenu());
	mpMenuBar->AddMenu("Navigate", mpNavigator->CreateNavigateMenu());
	mpMenuBar->AddMenu("View", mpViewMenu);
	OTMallocHeld<CMenuContainer>(pGitMenu, mpWindow, mpTheme);
	mpCommit->AddGitItems(pGitMenu);
	pGitMenu->AddSeparator();
	pGitMenu->AddItem(mpCommands->Find("Git.Branches"));
	pGitMenu->AddSeparator();
	mpGitPush->AddGitItems(pGitMenu);
	mpGitUpdate->AddGitItems(pGitMenu);
	pGitMenu->AddSeparator();
	mpGitConflicts->AddGitItems(pGitMenu);
	pGitMenu->AddSeparator();
	mpDiffs->AddGitItems(pGitMenu);
	mpAnnotate->AddGitItems(pGitMenu);
	pGitMenu->AddSeparator();
	AddMenuCommands(pGitMenu, "Git.ShowHistory", "Git.ShowLog", "Git.Cancel", NULL);
	mpMenuBar->AddMenu("Git", pGitMenu);
	mpBuilding->AddBuildItems(mpMenuBar->CreateMenu("Build"));
	mpMenuBar->AddMenu("Debug", mpDebugging->CreateDebugMenu());
	pWindowMenu = mpMenuBar->CreateMenu("Window");
	pWindowMenu->AddItem(mpCommands->Find("Window.ResetLayout"));
	mpDocuments->AddWindowItems(pWindowMenu);
	pWindowMenu->AddSeparator();
	mpSwitcher->AddWindowItems(pWindowMenu);
	mpRecent->AddWindowItems(pWindowMenu);
	mpMenuBar->SetAlignment(CSH_Stretch, CSV_Stretch);
	return mpMenuBar;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::Exit(void)
{
	//As the window's close button: the window stops, and the application saves what it keeps as it ends.  Files
	//with changes are asked about first.
	if (mpCloseGuard->RequestExit())
	{
		mpWindow->Stop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An item in pMenu for each of the commands named, in their order, a NULL
// after the last.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::AddMenuCommands(Ptr<CMenuContainer> pMenu, const char* szCommand, ...)
{
	va_list	vaMarker;

	va_start(vaMarker, szCommand);
	while (szCommand != NULL)
	{
		pMenu->AddItem(mpCommands->Find(szCommand));
		szCommand = va_arg(vaMarker, const char*);
	}
	va_end(vaMarker);
}


void CIDEContent::ResetLayout(void) { mpDock->ResetLayout(); }


//////////////////////////////////////////////////////////////////////////
//
// View: an item for each tool window, as the dock has them, which shows it
// and has beside it the keys that do (see CIDEToolWindows).
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::ViewMenuOpening(CMenuContainer* pcMenu)
{
	size			i;
	Ptr<CDockPane>	pPane;
	Ptr<CMenuItem>	pItem;
	const char*		szKeys;

	mpViewMenu->RemoveAllItems();
	for (i = 0; i < mpDock->NumPanes(); i++)
	{
		pPane = mpDock->GetPane(i);
		if (pPane->GetKind() == DPK_Tool)
		{
			pItem = mpViewMenu->AddItem(pPane->GetTitle());
			pItem->SetTag((int32)i);
			szKeys = mpToolWindows->GetPaneKeys(pPane->GetID());
			if (szKeys)
			{
				pItem->SetShortcut(szKeys);
			}
		}
	}
	mpToolWindows->AddViewItems(mpViewMenu);
	mpViewMenu->AddSeparator();
	AddMenuCommands(mpViewMenu, "View.QuickDefinition", "View.ParameterInfo", "View.TypeInfo", "View.QuickDocumentation", NULL);
	mpMarkdownPreviews->AddViewItems(mpViewMenu);
	mpSettings->AddViewItems(mpViewMenu);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::ViewItemClicked(CMenuItem* pcItem)
{
	if ((pcItem->GetTag() >= 0) && ((size)pcItem->GetTag() < mpDock->NumPanes()))
	{
		mpDock->Activate(mpDock->GetPane((size)pcItem->GetTag()));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's commands, with Visual Studio's and IntelliJ IDEA's keys: Go to
// Definition (F12) and Find All References (Shift+F12) here, and each
// feature's own (Save, Go to Class, Rename, Find Usages, Build, the
// debugger's ...).  The keys work from anywhere in the window.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::AddCommands(void)
{
	mpCommands->Add("Navigate.GoToDefinition", "Go to Definition", "F12", Ptr<CImageCel>(), this, &CIDEContent::GoToDefinition);
	mpCommands->Add("Navigate.FindReferences", "Find All References", "Shift+F12", Ptr<CImageCel>(), this, &CIDEContent::FindReferences);
	mpEdit->AddCommands(mpCommands);

	//File's in its menu's order, as the Keymap lists them in the order they're added.
	mpSolutions->AddCommands(mpCommands);
	mpDocuments->AddCommands(mpCommands);
	mpExternalChanges->AddCommands(mpCommands);
	mpDiffs->AddCommands(mpCommands);
	mpAnnotate->AddCommands(mpCommands);
	mpCommit->AddCommands(mpCommands);
	mpGitLog->AddCommands(mpCommands);
	mpGitBranches->AddCommands(mpCommands);
	mpGitPush->AddCommands(mpCommands);
	mpGitUpdate->AddCommands(mpCommands);
	mpGitConflicts->AddCommands(mpCommands);
	mpGitHistory->AddCommands(mpCommands);
	mpGitCommands->AddCommands(mpCommands);
	mpSettings->AddCommands(mpCommands);
	mpCommands->Add("File.Exit", "Exit", "", Ptr<CImageCel>(), this, &CIDEContent::Exit);
	mpCommands->Add("Window.ResetLayout", "Reset Window Layout", "", Ptr<CImageCel>(), this, &CIDEContent::ResetLayout);

	mpNavigator->AddCommands(mpCommands);
	mpStructure->AddCommands(mpCommands);
	mpBookmarks->AddCommands(mpCommands);
	mpBreakpointsWindow->AddCommands(mpCommands);
	mpProblems->AddCommands(mpCommands);
	mpMarks->AddCommands(mpCommands);
	mpRecent->AddCommands(mpCommands);
	mpQuickDefinition->AddCommands(mpCommands);
	mpParameterInfo->AddCommands(mpCommands);
	mpQuickDocumentation->AddCommands(mpCommands);
	mpMarkdownPreviews->AddCommands(mpCommands);
	mpCompletion->AddCommands(mpCommands);
	mpHierarchy->AddCommands(mpCommands);
	mpClassDiagram->AddCommands(mpCommands);
	mpToolWindows->AddCommands(mpCommands);
	mpRename->AddCommands(mpCommands);
	mpFileRename->AddCommands(mpCommands);
	mpSafeDelete->AddCommands(mpCommands);
	mpIntroduceVariable->AddCommands(mpCommands);
	mpChangeSignature->AddCommands(mpCommands);
	mpDefinitions->AddCommands(mpCommands);
	mpMoveMembers->AddCommands(mpCommands);
	mpMoveClass->AddCommands(mpCommands);
	mpNewFile->AddCommands(mpCommands);
	mpNewProject->AddCommands(mpCommands);
	mpMoveNamespace->AddCommands(mpCommands);
	mpInlineVariable->AddCommands(mpCommands);
	mpIntroduceTypedef->AddCommands(mpCommands);
	mpExtractMethod->AddCommands(mpCommands);
	mpMergeDuplicates->AddCommands(mpCommands);
	mpExtractClass->AddCommands(mpCommands);
	mpEncapsulateField->AddCommands(mpCommands);
	mpIncludes->AddCommands(mpCommands);
	mpConvertMacro->AddCommands(mpCommands);
	mpConvertPointer->AddCommands(mpCommands);
	mpRemoveVariable->AddCommands(mpCommands);
	mpConvertEnum->AddCommands(mpCommands);
	mpTemplateInterface->AddCommands(mpCommands);
	mpMemberQualifier->AddCommands(mpCommands);
	mpConvertMember->AddCommands(mpCommands);
	mpTemplateParameter->AddCommands(mpCommands);
	mpContextActions->AddCommands(mpCommands);
	mpUsages->AddCommands(mpCommands);
	mpFind->AddCommands(mpCommands);
	mpFindInFiles->AddCommands(mpCommands);
	mpDuplicates->AddCommands(mpCommands);
	mpReformat->AddCommands(mpCommands);
	mpOccurrences->AddCommands(mpCommands);
	mpNavigationHistory->AddCommands(mpCommands);
	mpBuilding->AddCommands(mpCommands);
	mpBuildConfigurations->AddCommands(mpCommands);
	mpRunning->AddCommands(mpCommands);
	mpDebugging->AddCommands(mpCommands);
	mpAskClaude->AddCommands(mpCommands);
}


//////////////////////////////////////////////////////////////////////////
//
// Opens where what is named at the caret (CIDEDocuments::FindSymbolPlace)
// is defined (or declared, if no file indexed so far defines it) with the
// caret on its name.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEContent::GoToDefinition(void)
{
	int				iLine;
	int				iColumn;
	uint8			uiRole;
	SIDELocation	sLocation;
	CChars			szName;
	bool			bResult;

	if (mpDocuments->GetActiveTab().IsNull())
	{
		return false;
	}
	mpEditedFiles->UpdateEditedTabsNow();
	if (!mpDocuments->FindSymbolPlace(&iLine, &iColumn, &uiRole) || !mcCodeModel.FindDefinition(mpDocuments->GetActiveTab()->GetFileName(), iLine, iColumn, &sLocation))
	{
		//Not a symbol of the index's: a macro's name goes to its #define.
		szName.Init();
		if (!mpConvertMacro->FindDefineAtCaret(&szName, &sLocation))
		{
			szName.Kill();
			ShowStatus("No definition found at the caret.");
			return false;
		}
		szName.Kill();
	}
	bResult = mpDocuments->OpenLocation(&sLocation);
	sLocation.szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Visual Studio's Find All References (Shift+F12): Find Usages with the
// declarations and definition of what is named at the caret.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEContent::FindReferences(void)
{
	return mpUsages->FindUsages(true);
}


//////////////////////////////////////////////////////////////////////////
//
// The status line says szText for a while (IDE_STATUS_SHOWN), or until
// something else is said.  A scripted run (checking the IDE) prints it
// too.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::ShowStatus(const char* szText)
{
	mpStatusBar->ShowMessage(szText, IDE_STATUS_SHOWN, GetDebugTickCount());
	if (!mbKeepSettings)
	{
		printf("Status: %s\n", szText);
		fflush(stdout);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a refactoring did, or why it didn't: into pszStatus if it is given
// (the script's, which prints it), else on the status line.  Every
// refactoring says it so (there were 31 copies of these lines).
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::ShowStatus(const char* szText, CChars* pszStatus)
{
	if (pszStatus)
	{
		pszStatus->Set(szText);
	}
	else
	{
		ShowStatus(szText);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Why a refactoring didn't (AppendIDECannot's "Can't inline gi: it is
// assigned to."), shown as ShowStatus shows it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::ShowCannot(const char* szDoing, const char* szName, const char* szWhyNot, CChars* pszStatus)
{
	CChars	szMessage;

	szMessage.Init();
	AppendIDECannot(&szMessage, szDoing, szName, szWhyNot);
	ShowStatus(szMessage.Text(), pszStatus);
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// As ShowStatus, but after what pszStatus has: Rename File's, which a
// class's Rename gives its own status first.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::AppendStatus(const char* szText, CChars* pszStatus)
{
	if (pszStatus)
	{
		pszStatus->Append(szText);
	}
	else
	{
		ShowStatus(szText);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEContent::GetStatus(void) { return mpStatusBar->GetMessage(); }


//////////////////////////////////////////////////////////////////////////
//
// The status message is cleared once it has been shown a while, and what
// git is doing and the indexing's progress are shown on the right while
// they last.  How many
// milliseconds until it changes next, -1 if it won't by itself.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEContent::UpdateStatusLine(int64 iNow)
{
	int64	iWait;
	size	uiIndexed;
	size	uiToIndex;
	CChars	szProgress;

	iWait = mpStatusBar->UpdateMessage(iNow);

	mcCodeModel.GetIndexingProgress(&uiIndexed, &uiToIndex);
	szProgress.Init();
	mpGitCommands->AppendProgress(&szProgress);
	if (uiIndexed < uiToIndex)
	{
		szProgress.Append(szProgress.Empty() ? "" : "  ");
		szProgress.Append("Indexing ");
		szProgress.Append((uint32)uiIndexed);
		szProgress.Append(" of ");
		szProgress.Append((uint32)uiToIndex);
		szProgress.Append(" files");
		iWait = ((iWait < 0) || (iWait > IDE_PROGRESS_POLL)) ? IDE_PROGRESS_POLL : iWait;
	}
	if (!szProgress.Equals(mpProgressLabel->GetText()))
	{
		mpProgressLabel->SetText(szProgress.Text());
	}
	szProgress.Kill();

	//The Indexing tab follows it too, and is looked at again until it has shown the end.
	if (mpIndexing->Update())
	{
		iWait = ((iWait < 0) || (iWait > IDE_PROGRESS_POLL)) ? IDE_PROGRESS_POLL : iWait;
	}

	//The Problems tab follows the active editor's check and the last build.
	if (mpProblems->Update())
	{
		iWait = ((iWait < 0) || (iWait > IDE_PROGRESS_POLL)) ? IDE_PROGRESS_POLL : iWait;
	}

	//The TODO tab follows the active editor's text, and searches the workspace a little at a time.
	if (mpTodo->Update())
	{
		iWait = ((iWait < 0) || (iWait > IDE_PROGRESS_POLL)) ? IDE_PROGRESS_POLL : iWait;
	}

	//While the Profiler is open each editor has its lines' cycles in its gutter.
	mpProfiler->Update();
	return iWait;
}


//////////////////////////////////////////////////////////////////////////
//
// Each window tick: a tab whose text has been left alone for a moment
// after an edit is highlighted and indexed again, from its text, on the
// code model's edits thread.  The window ticks again when the next one
// might be due.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::Tick(Ptr<CWindow> pWindow)
{
	CIDEResultsWindow*	apcWindows[IDE_NUM_RESULTS_WINDOWS];
	size				uiWindows;
	size				i;
	Ptr<CIDEEditorTab>	pTab;
	int64				iNow;
	int64				iSoonest;

	mpBuilding->PollBuild(pWindow);
	mpBuilding->PollAnalysis(pWindow);
	mpRunning->PollRun(pWindow);
	mpDebugging->PollDebugger(pWindow);
	mpAskClaude->PollClaude(pWindow);
	mpAskClaude->ScrollToEnd();

	//The platform's clock: the window's total time only counts the time it spent updating.
	iNow = GetDebugTickCount();
	iSoonest = mpGitCommands->PollGitCommands();
	iSoonest = ChooseIDESoonerWait(iSoonest, mpGitStatus->PollGit(iNow));
	iSoonest = ChooseIDESoonerWait(iSoonest, mpCommit->PollCommit());
	iSoonest = ChooseIDESoonerWait(iSoonest, mpGitLog->PollLog(iNow));
	iSoonest = ChooseIDESoonerWait(iSoonest, mpGitHistory->PollHistories());
	iSoonest = ChooseIDESoonerWait(iSoonest, mpDiffs->PollDiffs(iNow));
	iSoonest = ChooseIDESoonerWait(iSoonest, mpAnnotate->PollAnnotations());
	iSoonest = ChooseIDESoonerWait(iSoonest, mpExternalChanges->PollExternalChanges());
	for (i = 0; i < mpDocuments->NumTabs(); i++)
	{
		pTab = mpDocuments->GetTab(i);
		if (pTab->NeedsChangeBars())
		{
			mpGitStatus->UpdateChangeBars(pTab);
		}
		pTab->ShowModified();
	}
	//A page's preview does what waited for it to be laid out (laid out since the last tick) before it is given more.
	mpMarkdownPreviews->Poll();
	iSoonest = ChooseIDESoonerWait(iSoonest, mpEditedFiles->UpdateEditedTabs(iNow));
	iSoonest = ChooseIDESoonerWait(iSoonest, mpIndexServer->Poll(iNow));
	iSoonest = ChooseIDESoonerWait(iSoonest, mpMarkdownPreviews->GetWait());
	iSoonest = ChooseIDESoonerWait(iSoonest, UpdateStatusLine(iNow));

	//Each editor's breadcrumbs and sticky lines follow its caret, its scrolling and its outline.
	mpStructure->Poll();

	//An open Find bar searches again after its file is edited.
	mpFind->Poll();

	//The active editor's changed lines' marks, kept usages and override marks keep up with it.
	mpMarks->Poll();

	//The name Control is held over, the popup over the caret's line, Quick Documentation, and the tool tip of the
	//name the pointer rests on, which is due a while after the pointer stops.
	mpLinkInfo->Poll();
	mpParameterInfo->Poll();
	iSoonest = ChooseIDESoonerWait(iSoonest, mpQuickDocumentation->Poll(iNow));

	//Completion's list follows what is typed, opens by itself after "." "->" and "::", and takes what the edits
	//thread's parse says when that comes.
	iSoonest = ChooseIDESoonerWait(iSoonest, mpCompletion->Poll());

	//The tool window that has the keys is the one Jump to Last Tool Window goes back to.
	mpToolWindows->Poll();

	//Autoscroll from Source: the results windows follow the active editor's caret.
	mpOccurrences->Poll();

	//A caret moved far from where it stayed is a place to come back to.
	iSoonest = ChooseIDESoonerWait(iSoonest, mpNavigationHistory->Poll(iNow));

	//The symbol at a caret that stays put has its usages in the file highlighted.
	iSoonest = ChooseIDESoonerWait(iSoonest, mpCaretUsages->Poll(iNow));

	//The results windows' places are shown as they are now once the edits that moved them have stopped; Bookmarks' are
	//listed and written then; Find Duplicates searches a little at each tick.
	uiWindows = GetResultsWindows(apcWindows);
	for (i = 0; i < uiWindows; i++)
	{
		iSoonest = ChooseIDESoonerWait(iSoonest, apcWindows[i]->Poll(iNow));
	}

	//The recent files are written with the user's file a while after they change.
	iSoonest = ChooseIDESoonerWait(iSoonest, mpRecent->Poll(iNow));

	//The user's file is written once its parts' changes have stopped.
	iSoonest = ChooseIDESoonerWait(iSoonest, mpUserFile->Poll(iNow));

	if (iSoonest >= 0)
	{
		pWindow->RequestTick((uint32)iSoonest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The document shown in front changed: an editor's or a diff's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::DocumentSelected(CDockPane* pcPane)
{
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CIDEDiffTab>	pDiff;

	if (pcPane == NULL)
	{
		return;
	}
	pTab = mpDocuments->FindTab(pcPane);
	pDiff = mpDiffs->FindDiffTab(pcPane);
	if (pTab.IsNull() && pDiff.IsNull())
	{
		return;
	}
	mpDocuments->SetActiveTab(pTab);
	mpDiffs->SetActiveDiff(pDiff);
	mpGitStatus->ShowBranch();
}


//////////////////////////////////////////////////////////////////////////
//
// A file's tab with changes not saved ('*'), kept by Close Unmodified.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEContent::PaneClosing(CDockPane* pcPane)
{
	return mpCloseGuard->PaneClosing(pcPane);
}


//////////////////////////////////////////////////////////////////////////
//
// The documents' tab menu gets Copy Path, Select in Solution Explorer and
// Rename File.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::DocumentMenuCreated(Ptr<CMenuContainer> pMenu)
{
	mpDocuments->AddDocumentItems(pMenu);
	mpFileRename->AddDocumentItems(pMenu);
}


//////////////////////////////////////////////////////////////////////////
//
// A file's tab with changes not saved ('*'), kept by Close Unmodified.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEContent::IsPaneModified(CDockPane* pcPane)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = mpDocuments->FindTab(pcPane);
	return pTab.IsNotNull() && pTab->IsModified();
}


//////////////////////////////////////////////////////////////////////////
//
// A document was closed: its file, or its diff, is let go.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::PaneClosed(CDockPane* pcPane)
{
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CIDEDiffTab>	pDiff;

	pDiff = mpDiffs->FindDiffTab(pcPane);
	if (pDiff.IsNotNull())
	{
		mpDiffs->RemoveDiff(pDiff);
		return;
	}

	pTab = mpDocuments->FindTab(pcPane);
	if (pTab.IsNull())
	{
		return;
	}

	if (mpDocuments->GetActiveTab() == pTab)
	{
		mpDocuments->SetActiveTab(NULL);
	}
	mpGitStatus->TabClosing(pTab);
	mpAnnotate->TabClosing(pTab);
	pTab->GetCodeEditor()->GetAnnotationClickEvent()->Remove(&mpAnnotate);
	mpExternalChanges->HeldFilesChanged(false);
	pTab->GetCodeEditor()->GetChangeBarClickEvent()->Remove(&mpGitStatus);
	pTab->GetCodeEditor()->GetGlyphClickEvent()->Remove(&mpBreakpoints);
	pTab->GetCodeEditor()->GetIconClickEvent()->Remove(&mpBookmarks);
	pTab->GetCodeEditor()->GetIconClickEvent()->Remove(&mpMarks);
	mpMarks->TabClosed(pTab);
	mpLinkInfo->TabClosed(pTab);
	mpParameterInfo->TabClosed(pTab);
	mpQuickDocumentation->TabClosed(pTab);
	mpMarkdownPreviews->TabClosed(pTab);
	mpCompletion->TabClosed(pTab);
	mpRecent->FileClosed(pTab);
	pTab->GetEditor()->GetUndoEvent()->Remove(&mpEdit);
	pTab->GetEditor()->GetUndoEvent()->Remove(&mpBreakpoints);
	pTab->GetEditor()->GetUndoEvent()->Remove(&mpInspectionResults);
	mpInspectionResults->FileClosed(pTab->GetFileName());
	pTab->GetEditor()->GetLinkEvent()->Remove(&mpNavigator);
	mpEdit->FileClosed(pTab->GetFileName());
	if (pTab->IsModified())
	{
		mpDocumentAnchors->RestorePlaces(pTab);
		mpEditedFiles->ReindexDiscarded(pTab);
	}
	mpDocuments->RemoveTab(pTab);
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's own part of the layout file: what Hide All Tool Windows hid.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::LayoutWriting(CXMLWriter* pcWriter)
{
	mpToolWindows->WriteHidden(pcWriter);
}


void CIDEContent::LayoutRead(CMarkupTag* pcRoot)
{
	mpToolWindows->ReadHidden(pcRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A layout read names a document that isn't open: its file is opened
// again, if it is still there.  Diffs aren't.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CDockPane> CIDEContent::CreatePane(const char* szID)
{
	CFileUtil			cFileUtil;
	const char*			szFileName;
	Ptr<CIDEEditorTab>	pTab;

	if (strncmp(szID, IDE_DOCUMENT_PREFIX, strlen(IDE_DOCUMENT_PREFIX)) != 0)
	{
		return NULL;
	}
	szFileName = &szID[strlen(IDE_DOCUMENT_PREFIX)];
	if (!cFileUtil.Exists(szFileName))
	{
		return NULL;
	}
	pTab = mpDocuments->OpenFileTab(szFileName, false);
	if (pTab.IsNull())
	{
		return NULL;
	}
	return pTab->GetDockPane();
}


//////////////////////////////////////////////////////////////////////////
//
// <workspace>.layout.user beside the workspace file, or the solution or
// project if there isn't one.  False if no solution is open.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEContent::GetLayoutFileName(CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Init();
	if (!mpSolutions->GetSettingsBaseFile(pszDest))
	{
		pszDest->Kill();
		return false;
	}
	cFileUtil.RemoveExtension(pszDest);
	pszDest->Append(IDE_LAYOUT_EXTENSION);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the windows' layout, with the files open, beside the solution.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEContent::SaveLayout(void)
{
	CChars	szFileName;
	bool	bResult;

	if (!mbKeepSettings || !mpSolutions->IsSolutionOpen() || !GetLayoutFileName(&szFileName))
	{
		return false;
	}
	bResult = mpDock->SaveLayout(szFileName.Text());
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads the windows' layout kept beside the solution, opening the files
// it names; the active one's editor has the focus.  False if there isn't
// one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEContent::LoadLayout(void)
{
	CChars	szFileName;
	bool	bResult;

	if (!GetLayoutFileName(&szFileName))
	{
		return false;
	}
	bResult = mpDock->LoadLayout(szFileName.Text());
	szFileName.Kill();
	if (bResult)
	{
		DocumentSelected(&mpDock->GetActiveDocument());
		if (mpDocuments->GetActiveTab().IsNull() && mpDiffs->GetActiveDiff().IsNull() && (mpDocuments->NumTabs() > 0))
		{
			mpDocuments->SetActiveTab(mpDocuments->GetTab(mpDocuments->NumTabs() - 1));
		}

		//As IntelliJ's, the open editor has the keys, its caret shown.
		mpDocuments->FocusActiveEditor();
	}
	return bResult;
}


Ptr<CDockManager> CIDEContent::GetDock(void) const { return mpDock; }


CIDECodeModel* CIDEContent::GetCodeModel(void) { return &mcCodeModel; }
CIDEFileTemplates* CIDEContent::GetFileTemplates(void) { return &mcFileTemplates; }
Ptr<CIDEScript> CIDEContent::GetScript(void) const { return mpScript; }
CSolutionExplorer* CIDEContent::GetExplorer(void) { return &mpSolutions->GetExplorer(); }


//////////////////////////////////////////////////////////////////////////
//
// The editors' context menu, as IntelliJ's: Go to Source (Control+B, an
// #include's file or a definition), Find Usages (Alt+F7), Show Class
// Uses and Users Diagram (Control+Alt+Shift+U and I), Rename (Shift+F6)
// and Refactor, each added (and enabled as it opens) by the
// class that does it, Toggle Bookmark, the debugger's Toggle Breakpoint,
// Add Watch and QuickWatch, then Cut, Copy, Paste and Paste from History,
// Compare with Clipboard and Ask Claude.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuContainer> CIDEContent::CreateEditorMenu(void)
{
	OTMallocHeld<CMenuContainer>(mpEditorMenu, mpWindow, mpTheme);
	mpNavigator->AddEditorItems(mpEditorMenu);
	mpUsages->AddEditorItems(mpEditorMenu);
	mpClassDiagram->AddEditorItems(mpEditorMenu);
	mpEditorMenu->AddSeparator();
	mpRename->AddEditorItems(mpEditorMenu);
	mpEditorMenu->AddSeparator();
	mpBookmarks->AddEditorItems(mpEditorMenu);
	mpDebugging->AddEditorItems(mpEditorMenu);
	mpEditorMenu->AddSeparator();
	AddMenuCommands(mpEditorMenu, "Edit.Cut", "Edit.Copy", "Edit.Paste", "Edit.PasteFromHistory", NULL);
	mpEditorMenu->AddSeparator();
	mpDiffs->AddEditorItems(mpEditorMenu);
	mpAskClaude->AddEditorItems(mpEditorMenu);
	return mpEditorMenu;
}


//////////////////////////////////////////////////////////////////////////
//
// Without bKeep the window layout and the open solution aren't saved for
// the next time: the IDE is being scripted to check it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::SetKeepSettings(bool bKeep) { mbKeepSettings = bKeep; }
Ptr<CIDEAskClaude> CIDEContent::GetAskClaude(void) const { return mpAskClaude; }
Ptr<CIDEIndexServer> CIDEContent::GetIndexServer(void) const { return mpIndexServer; }
Ptr<CIDEDiffs> CIDEContent::GetDiffs(void) const { return mpDiffs; }
Ptr<CIDEAnnotate> CIDEContent::GetAnnotate(void) const { return mpAnnotate; }
Ptr<CIDEGitCommands> CIDEContent::GetGitCommands(void) const { return mpGitCommands; }
Ptr<CIDEGitWindow> CIDEContent::GetGitWindow(void) const { return mpGitWindow; }
Ptr<CIDEGitLog> CIDEContent::GetGitLog(void) const { return mpGitLog; }
Ptr<CIDEGitBranches> CIDEContent::GetGitBranches(void) const { return mpGitBranches; }
Ptr<CIDEGitLogCommands> CIDEContent::GetGitLogCommands(void) const { return mpGitLogCommands; }
Ptr<CIDEGitPush> CIDEContent::GetGitPush(void) const { return mpGitPush; }
Ptr<CIDEGitUpdate> CIDEContent::GetGitUpdate(void) const { return mpGitUpdate; }
Ptr<CIDEGitConflicts> CIDEContent::GetGitConflicts(void) const { return mpGitConflicts; }
Ptr<CIDEMergeTool> CIDEContent::GetMergeTool(void) const { return mpMergeTool; }
Ptr<CIDEGitHistory> CIDEContent::GetGitHistory(void) const { return mpGitHistory; }
Ptr<CIDECommit> CIDEContent::GetCommit(void) const { return mpCommit; }


Ptr<CIDEGitStatus> CIDEContent::GetGitStatus(void) const { return mpGitStatus; }
Ptr<CIDEExternalChanges> CIDEContent::GetExternalChanges(void) const { return mpExternalChanges; }


Ptr<CIDEDebugging> CIDEContent::GetDebugging(void) const { return mpDebugging; }
Ptr<CIDEBreakpoints> CIDEContent::GetBreakpoints(void) const { return mpBreakpoints; }
Ptr<CIDEConfigurations> CIDEContent::GetBuildConfigurations(void) const { return mpBuildConfigurations; }
Ptr<CIDERunning> CIDEContent::GetRunning(void) const { return mpRunning; }
Ptr<CIDESettings> CIDEContent::GetSettings(void) const { return mpSettings; }
Ptr<CStatusBar> CIDEContent::GetStatusBar(void) const { return mpStatusBar; }
Ptr<CIDEBuilding> CIDEContent::GetBuilding(void) const { return mpBuilding; }
Ptr<CIDESolutions> CIDEContent::GetSolutions(void) const { return mpSolutions; }
Ptr<CIDEDocuments> CIDEContent::GetDocuments(void) const { return mpDocuments; }
Ptr<CIDEDocumentAnchors> CIDEContent::GetDocumentAnchors(void) const { return mpDocumentAnchors; }
Ptr<CIDEMarkdownPreviews> CIDEContent::GetMarkdownPreviews(void) const { return mpMarkdownPreviews; }
Ptr<CIDEEditedFiles> CIDEContent::GetEditedFiles(void) const { return mpEditedFiles; }


//////////////////////////////////////////////////////////////////////////
//
// What the classes the content holds share.
//
//////////////////////////////////////////////////////////////////////////
CBuildWorkspace* CIDEContent::GetWorkspace(void) { return &mcWorkspace; }
bool CIDEContent::IsKeepingSettings(void) const { return mbKeepSettings; }
Ptr<CWindow> CIDEContent::GetWindow(void) const { return mpWindow; }
Ptr<CWindowTheme> CIDEContent::GetTheme(void) const { return mpTheme; }
SDialogLook* CIDEContent::GetDialogLook(void) { return &msDialogLook; }
Ptr<CIDEPasteHistory> CIDEContent::GetPasteHistory(void) const { return mpPasteHistory; }
Ptr<CFontColours> CIDEContent::GetFontColours(void) const { return mpFontColours; }
Ptr<CFontColours> CIDEContent::GetBoldColours(void) const { return mpBoldColours; }
Ptr<CFontFamily> CIDEContent::GetCodeFamily(void) const { return mpCodeFamily; }
Ptr<CFontFamily> CIDEContent::GetPreviewFamily(void) const { return mpPreviewFamily; }
CDiagramFonts* CIDEContent::GetDiagramFonts(void) { return mbDiagramFonts ? &mcDiagramFonts : NULL; }


//////////////////////////////////////////////////////////////////////////
//
// The website's diagram fonts (Inter and JetBrains Mono NL), from the
// folder the interface's font is in.  Without them a page's preview shows
// its diagrams' source: a warning, not a failure.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::LoadDiagramFonts(const char* szUIFont)
{
	CFileUtil	cFileUtil;
	CChars		szFolder;
	CChars		szFile;

	szFolder.Init();
	szFile.Init();
	cFileUtil.SplitPath(szUIFont, &szFile, &szFolder);
	if (szFolder.Empty())
	{
		szFolder.Append(".");
	}
	mbDiagramFonts = mcDiagramFonts.LoadFolder(szFolder.Text());
	if (!mbDiagramFonts)
	{
		gcLogger.Warning2(__METHOD__, " Could not load the diagrams' fonts from [", szFolder.Text(), "]: a page's preview shows its diagrams' source.", NULL);
	}
	szFile.Kill();
	szFolder.Kill();
}
Ptr<CFont> CIDEContent::GetDimFont(void) const { return mpDimFont; }
Ptr<CFont> CIDEContent::GetMatchFont(void) const { return mpMatchFont; }
Ptr<CImageCel> CIDEContent::GetFolderIcon(void) const { return mpFolderIcon; }
Ptr<CImageCel> CIDEContent::GetFileIcon(void) const { return mpFileIcon; }
size CIDEContent::NumFileTypeIcons(void) { return maFileIcons.NumElements(); }
Ptr<CImageCel> CIDEContent::GetFileTypeIcon(size uiType) { return maFileIcons.Get(uiType); }
Ptr<CImageCel> CIDEContent::GetSymbolIcon(size uiType) { return maSymbolIcons.Get(uiType); }
Ptr<CImageCel> CIDEContent::GetToolIcon(size uiIcon, bool bDim) { return maToolIcons.Get(uiIcon + (bDim ? (size)ITI_Count : 0)); }
Ptr<CMenuBar> CIDEContent::GetMenuBar(void) const { return mpMenuBar; }
Ptr<CCommandSet> CIDEContent::GetCommands(void) const { return mpCommands; }
Ptr<CMenuContainer> CIDEContent::GetEditorMenu(void) const { return mpEditorMenu; }
Ptr<CIDENavigator> CIDEContent::GetNavigator(void) const { return mpNavigator; }
Ptr<CIDEStructure> CIDEContent::GetStructure(void) const { return mpStructure; }
Ptr<CIDEEdit> CIDEContent::GetEdit(void) const { return mpEdit; }
Ptr<CIDEUsages> CIDEContent::GetUsages(void) const { return mpUsages; }
Ptr<CIDEFindInFiles> CIDEContent::GetFindInFiles(void) const { return mpFindInFiles; }
Ptr<CIDEFindWindow> CIDEContent::GetFindWindow(void) const { return mpFindWindow; }
Ptr<CIDEFind> CIDEContent::GetFind(void) const { return mpFind; }
Ptr<CIDEUserFile> CIDEContent::GetUserFile(void) const { return mpUserFile; }
Ptr<CIDEBookmarks> CIDEContent::GetBookmarks(void) const { return mpBookmarks; }
Ptr<CIDEMarks> CIDEContent::GetMarks(void) const { return mpMarks; }
Ptr<CIDEToolWindows> CIDEContent::GetToolWindows(void) const { return mpToolWindows; }
Ptr<CIDERecent> CIDEContent::GetRecent(void) const { return mpRecent; }
Ptr<CIDESwitcher> CIDEContent::GetSwitcher(void) const { return mpSwitcher; }
Ptr<CIDELinkInfo> CIDEContent::GetLinkInfo(void) const { return mpLinkInfo; }
Ptr<CIDEParameterInfo> CIDEContent::GetParameterInfo(void) const { return mpParameterInfo; }
Ptr<CIDEQuickDocumentation> CIDEContent::GetQuickDocumentation(void) const { return mpQuickDocumentation; }
Ptr<CIDEEditorSettings> CIDEContent::GetEditorSettings(void) const { return mpEditorSettings; }
Ptr<CIDEPaths> CIDEContent::GetPaths(void) const { return mpPaths; }


//////////////////////////////////////////////////////////////////////////
//
// Escape in an editor: the tool tip, Quick Documentation and the popup
// over the caret's line go; with none of them shown the key goes on to
// the editor.
//
//////////////////////////////////////////////////////////////////////////
void CIDEContent::QuickInfoEscapeAction(SComponentInputEvent* psEvent)
{
	bool	bHidden;

	bHidden = mpQuickDocumentation->HideTip();
	bHidden |= mpQuickDocumentation->HideDocumentation();
	bHidden |= mpParameterInfo->HideInfo();
	if (!bHidden)
	{
		psEvent->bPass = true;
	}
}
Ptr<CIDECompletion> CIDEContent::GetCompletion(void) const { return mpCompletion; }
Ptr<CIDEHierarchy> CIDEContent::GetHierarchy(void) const { return mpHierarchy; }
Ptr<CIDEClassDiagram> CIDEContent::GetClassDiagram(void) const { return mpClassDiagram; }
Ptr<CIDEDuplicates> CIDEContent::GetDuplicates(void) const { return mpDuplicates; }
Ptr<CIDEReformat> CIDEContent::GetReformat(void) const { return mpReformat; }
Ptr<CIDENavigationHistory> CIDEContent::GetNavigationHistory(void) const { return mpNavigationHistory; }
Ptr<CIDEIndexing> CIDEContent::GetIndexing(void) const { return mpIndexing; }
Ptr<CIDEProblems> CIDEContent::GetProblems(void) const { return mpProblems; }
Ptr<CIDEInspectionResults> CIDEContent::GetInspectionResults(void) const { return mpInspectionResults; }
Ptr<CIDETodo> CIDEContent::GetTodo(void) const { return mpTodo; }
Ptr<CIDEProfiler> CIDEContent::GetProfiler(void) const { return mpProfiler; }


//////////////////////////////////////////////////////////////////////////
//
// The results tool windows, IDE_NUM_RESULTS_WINDOWS of them, in apcDest:
// what is asked of them all is asked of each of these (before, each was
// wired by hand into lists that disagreed).
// How many.
//
//////////////////////////////////////////////////////////////////////////
size CIDEContent::GetResultsWindows(CIDEResultsWindow** apcDest)
{
	apcDest[0] = &mpUsages;
	apcDest[1] = &mpFindWindow;
	apcDest[2] = &mpDuplicates;
	apcDest[3] = &mpHierarchy;
	apcDest[4] = &mpBookmarks;
	apcDest[5] = &mpProblems;
	apcDest[6] = &mpTodo;
	apcDest[7] = &mpBreakpointsWindow;
	apcDest[8] = &mpInspectionResults;
	return IDE_NUM_RESULTS_WINDOWS;
}
Ptr<CImageCel> CIDEContent::GetProblemIcon(bool bWarning) { return maProblemIcons.Get(bWarning ? 1 : 0); }
Ptr<CImageCel> CIDEContent::GetInspectionIcon(EInspectionTier eTier) { return maProblemIcons.Get((eTier == IT_Warning) ? 1 : 2); }
Ptr<CImageCel> CIDEContent::GetOverrideIcon(bool bUp, bool bDown) { return maOverrideIcons.Get((bUp && bDown) ? 2 : (bUp ? 0 : 1)); }
Ptr<CIDERename> CIDEContent::GetRename(void) const { return mpRename; }
Ptr<CIDEFileRename> CIDEContent::GetFileRename(void) const { return mpFileRename; }
Ptr<CIDESafeDelete> CIDEContent::GetSafeDelete(void) const { return mpSafeDelete; }
Ptr<CIDEIntroduceVariable> CIDEContent::GetIntroduceVariable(void) const { return mpIntroduceVariable; }
Ptr<CIDESignatures> CIDEContent::GetSignatures(void) const { return mpSignatures; }
Ptr<CIDERenameAssembly> CIDEContent::GetRenameAssembly(void) const { return mpRenameAssembly; }
Ptr<CIDEChangeSignature> CIDEContent::GetChangeSignature(void) const { return mpChangeSignature; }
Ptr<CIDEConflicts> CIDEContent::GetConflicts(void) const { return mpConflicts; }
Ptr<CIDEDefinitions> CIDEContent::GetDefinitions(void) const { return mpDefinitions; }
Ptr<CIDEMoveMembers> CIDEContent::GetMoveMembers(void) const { return mpMoveMembers; }
Ptr<CIDEMoveClass> CIDEContent::GetMoveClass(void) const { return mpMoveClass; }
Ptr<CIDENewFile> CIDEContent::GetNewFile(void) const { return mpNewFile; }
Ptr<CIDENewProject> CIDEContent::GetNewProject(void) const { return mpNewProject; }
Ptr<CIDEMoveNamespace> CIDEContent::GetMoveNamespace(void) const { return mpMoveNamespace; }
Ptr<CIDEInlineVariable> CIDEContent::GetInlineVariable(void) const { return mpInlineVariable; }
Ptr<CIDEIntroduceTypedef> CIDEContent::GetIntroduceTypedef(void) const { return mpIntroduceTypedef; }
Ptr<CIDESolutionFileChooser> CIDEContent::GetSolutionFileChooser(void) const { return mpSolutionFileChooser; }
Ptr<CIDEExtractMethod> CIDEContent::GetExtractMethod(void) const { return mpExtractMethod; }
Ptr<CIDEInlineFunction> CIDEContent::GetInlineFunction(void) const { return mpInlineFunction; }
Ptr<CIDEMergeDuplicates> CIDEContent::GetMergeDuplicates(void) const { return mpMergeDuplicates; }
Ptr<CIDEExtractClass> CIDEContent::GetExtractClass(void) const { return mpExtractClass; }
Ptr<CIDEEncapsulateField> CIDEContent::GetEncapsulateField(void) const { return mpEncapsulateField; }
Ptr<CIDEIncludes> CIDEContent::GetIncludes(void) const { return mpIncludes; }
Ptr<CIDEConvertMacro> CIDEContent::GetConvertMacro(void) const { return mpConvertMacro; }
Ptr<CIDEConvertPointer> CIDEContent::GetConvertPointer(void) const { return mpConvertPointer; }
Ptr<CIDERemoveVariable> CIDEContent::GetRemoveVariable(void) const { return mpRemoveVariable; }
Ptr<CIDEConvertEnum> CIDEContent::GetConvertEnum(void) const { return mpConvertEnum; }
Ptr<CIDETemplateInterface> CIDEContent::GetTemplateInterface(void) const { return mpTemplateInterface; }
Ptr<CIDEMemberQualifier> CIDEContent::GetMemberQualifier(void) const { return mpMemberQualifier; }
Ptr<CIDEConvertMember> CIDEContent::GetConvertMember(void) const { return mpConvertMember; }
Ptr<CIDEContextActions> CIDEContent::GetContextActions(void) const { return mpContextActions; }
Ptr<CIDETemplateParameter> CIDEContent::GetTemplateParameter(void) const { return mpTemplateParameter; }
Ptr<CIDECloseGuard> CIDEContent::GetCloseGuard(void) const { return mpCloseGuard; }
