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
#include "SupportLib/DiagramRingLayout.h"
#include "WindowLib/Window.h"
#include "WindowLib/RichView.h"
#include "IDEContent.h"
#include "IDEClassDiagram.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::Init(CIDEContent* pcContent)
{
	Ptr<CCommand>	pCommand;

	PreInit();
	mpcContent = pcContent;
	meSide = CRS_Out;
	maszCentres.Init();
	muiCentre = 0;
	mbPressed = false;
	mbMoving = false;
	msShownSize.Init(0, 0);
	msOpenedAt.Init(0, 0);
	msDragPointer.Init(0, 0);
	msDragPosition.Init(0, 0);

	//The context menu, its keys the diagram's own actions.
	OTMallocHeld<CCommandSet>(mpMenuCommands);
	CreateMenu(mpMenu);
	pCommand = mpMenuCommands->Add("ClassDiagram.JumpToSource", "Jump to Source", "F4", Ptr<CImageCel>(), this, &CIDEClassDiagram::JumpToSourceCommand);
	pCommand->SetEnabledCheck(this, &CIDEClassDiagram::HasSelectedClass);
	mpMenu->AddItem(pCommand);
	pCommand = mpMenuCommands->Add("ClassDiagram.MakeCentre", "Make Centre", "Enter", Ptr<CImageCel>(), this, &CIDEClassDiagram::MakeCentreCommand);
	pCommand->SetEnabledCheck(this, &CIDEClassDiagram::HasSelectedClass);
	mpMenu->AddItem(pCommand);

	//The toolbar's: their keys are Navigate's Back and Forward, which the popup takes (CommandAction).
	pCommand = mpMenuCommands->Add("ClassDiagram.Back", "Back", "", pcContent->GetToolIcon(ITI_Back), this, &CIDEClassDiagram::BackCommand);
	pCommand->SetEnabledCheck(this, &CIDEClassDiagram::CanGoBack);
	pCommand = mpMenuCommands->Add("ClassDiagram.Forward", "Forward", "", pcContent->GetToolIcon(ITI_Forward), this, &CIDEClassDiagram::ForwardCommand);
	pCommand->SetEnabledCheck(this, &CIDEClassDiagram::CanGoForward);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpFrame);
	M_Pointer(mpTitleBar);
	M_Pointer(mpPane);
	M_Pointer(mpToolbar);
	M_Pointer(mpDiagram);
	M_Pointer(mpPopup);
	M_Pointer(mpTab);
	M_Pointer(mpMenuCommands);
	M_Pointer(mpMenu);
	U_Enum(meSide);
	U_Unknown(CArrayChars, maszCentres);
	U_Size(muiCentre);
	U_Bool(mbPressed);
	U_Bool(mbMoving);
	U_Data(SInt32Vec2, msShownSize);
	U_Data(SInt32Vec2, msOpenedAt);
	U_Data(SInt32Vec2, msDragPointer);
	U_Data(SInt32Vec2, msDragPosition);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// stops listening to the popup, its title bar and the window's focus if
// one is still open.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::Free(void)
{
	StopListening();
	maszCentres.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Navigate's, with the keys of IntelliJ IDEA's Show Diagram Popup (Uses)
// and the key beside it for the other side (Users).
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Navigate.ClassUsesDiagram", "Show Class Uses Diagram", "Control+Alt+Shift+U", Ptr<CImageCel>(), this, &CIDEClassDiagram::ShowUsesDiagram)->SetEnabledCheck(this, &CIDEClassDiagram::CanShow);
	pCommands->Add("Navigate.ClassUsersDiagram", "Show Class Users Diagram", "Control+Alt+Shift+I", Ptr<CImageCel>(), this, &CIDEClassDiagram::ShowUsersDiagram)->SetEnabledCheck(this, &CIDEClassDiagram::CanShow);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::AddNavigateItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Navigate.ClassUsesDiagram"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Navigate.ClassUsersDiagram"));
}


void CIDEClassDiagram::AddEditorItems(Ptr<CMenuContainer> pMenu) { AddNavigateItems(pMenu); }
bool CIDEClassDiagram::CanShow(void) { return HasActiveTab(); }
bool CIDEClassDiagram::ShowUsesDiagram(void) { return Show(CRS_Out); }
bool CIDEClassDiagram::ShowUsersDiagram(void) { return Show(CRS_In); }
bool CIDEClassDiagram::IsShown(void) { return mpPopup.IsNotNull(); }
bool CIDEClassDiagram::HasSelectedClass(void) { return GetSelectedKey() != NULL; }
void CIDEClassDiagram::JumpToSourceCommand(void) { JumpToSource(); }
void CIDEClassDiagram::MakeCentreCommand(void) { MakeCentre(); }
void CIDEClassDiagram::BackCommand(void) { Back(); }
void CIDEClassDiagram::ForwardCommand(void) { Forward(); }
bool CIDEClassDiagram::CanGoBack(void) { return mpPopup.IsNotNull() && (muiCentre > 0); }
bool CIDEClassDiagram::CanGoForward(void) { return mpPopup.IsNotNull() && (muiCentre + 1 < maszCentres.NumElements()); }
Ptr<CToolbar> CIDEClassDiagram::GetToolbar(void) { return mpToolbar; }


//////////////////////////////////////////////////////////////////////////
//
// The popup, of one side of the diagram of the class at the caret (as
// Type Hierarchy finds it), over the active editor; one open already
// shows it where it is, its centres starting again.  False, the status
// line saying why and an open popup left as it was, if there is no
// class at the caret, or it isn't one of the solution's own files'.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEClassDiagram::Show(EClassRingSide eSide)
{
	CChars			szKey;
	CChars			szStatus;
	bool			bResult;
	CArrayChars		aszCentres;
	size			uiCentre;
	EClassRingSide	eBefore;

	if (!HasActiveTab())
	{
		return false;
	}
	if (mpcContent->GetDiagramFonts() == NULL)
	{
		mpcContent->ShowStatus("The diagram fonts didn't load, so there is no class diagram.");
		return false;
	}
	szKey.Init();
	if (!mpcContent->GetHierarchy()->FindCaretClass(&szKey))
	{
		szKey.Kill();
		mpcContent->ShowStatus("There is no class at the caret to show the diagram of.");
		return false;
	}

	//What an open popup shows, put back if the caret's class has no diagram.
	aszCentres.Init();
	aszCentres.Copy(&maszCentres);
	uiCentre = muiCentre;
	eBefore = meSide;

	meSide = eSide;
	maszCentres.ReInit();
	maszCentres.Add(szKey.Text());
	muiCentre = 0;
	if (mpPopup.IsNull())
	{
		mpTab = mpcContent->GetDocuments()->GetActiveTab();
	}
	bResult = ShowCentre(NULL);
	if (!bResult)
	{
		szStatus.Init(szKey.Text());
		szStatus.Append(" isn't a class of the solution's own files.");
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
		if (mpPopup.IsNull())
		{
			Forget();
		}
		else
		{
			maszCentres.ReInit();
			maszCentres.Copy(&aszCentres);
			muiCentre = uiCentre;
			meSide = eBefore;
		}
	}
	aszCentres.Kill();
	szKey.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The diagram of the centre muiCentre, in the popup (opened if it isn't),
// the box of szSelect selected if it has one, else the centre.  False,
// what was shown kept, if the class has no diagram.  The diagram
// component is kept while the popup is open and only its diagram
// replaced: the window would otherwise press a component no longer in
// the popup until the pointer moved, and close it.  The open popup's
// diagram slides to the new one: the boxes in both move to their new
// places and the rest fade (CRichDiagram::StartSlide).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEClassDiagram::ShowCentre(const char* szSelect)
{
	CDiagram			cBuilt;
	Ptr<CWindow>		pWindow;
	SInt32Vec2			sSize;
	SInt32Vec2			sRoom;
	size				uiBox;

	if (mpTab.IsNull())
	{
		return false;
	}
	cBuilt.Init();
	if (!BuildDiagram(maszCentres.GetText(muiCentre), &cBuilt))
	{
		cBuilt.Kill();
		return false;
	}
	pWindow = mpTab->GetCodeEditor()->GetWindow();
	if (mpDiagram.IsNull())
	{
		CreateDiagram(pWindow);
	}
	if (mpPopup.IsNotNull())
	{
		mpDiagram->StartSlide();
	}
	mpDiagram->GetDiagram()->Kill();
	mpDiagram->GetDiagram()->Init();
	mpDiagram->GetDiagram()->Copy(&cBuilt);
	cBuilt.Kill();
	mpDiagram->Placed();
	mbPressed = false;

	//Selected: the class asked for, else the centre.
	uiBox = MAX_SIZE;
	if (szSelect != NULL)
	{
		uiBox = mpDiagram->GetDiagram()->FindBox(szSelect);
	}
	if (uiBox == MAX_SIZE)
	{
		uiBox = mpDiagram->GetDiagram()->FindBox(maszCentres.GetText(muiCentre));
	}
	Select((uiBox == MAX_SIZE) ? -1 : (int32)uiBox);

	//As big as the biggest diagram it has shown, so it doesn't jump about as it is navigated, but no bigger than the
	//window leaves room for: scrolled then.
	sSize = mpDiagram->GetDraw()->GetPixelSize();
	sSize.x = (sSize.x > msShownSize.x) ? sSize.x : msShownSize.x;
	sSize.y = (sSize.y > msShownSize.y) ? sSize.y : msShownSize.y;
	sRoom = pWindow->GetContainer()->GetActualSize();
	sRoom.x -= 2 * IDE_CLASS_DIAGRAM_MARGIN;
	sRoom.y -= 2 * IDE_CLASS_DIAGRAM_MARGIN + mpTitleBar->GetDesiredSize().y + mpToolbar->GetDesiredSize().y;
	if ((sRoom.x > 0) && (sSize.x > sRoom.x))
	{
		sSize.x = sRoom.x;
	}
	if ((sRoom.y > 0) && (sSize.y > sRoom.y))
	{
		sSize.y = sRoom.y;
	}
	msShownSize = sSize;
	mpPane->SetDesiredSize(sSize.x, sSize.y);
	mpFrame->SetDesiredSize(sSize.x, sSize.y + mpTitleBar->GetDesiredSize().y + mpToolbar->GetDesiredSize().y);
	mpPane->SetScrollPosition(0, 0);
	mpTitleBar->SetTitle(GetTitle());
	mpToolbar->Refresh();
	if (mpPopup.IsNull())
	{
		Open();
	}
	else
	{
		mpPopup->InvalidateLayout();
	}
	pWindow->GetFocus()->SetFocus(mpDiagram);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The popup's content: a diagram in the theme's colours, measured with
// the website's fonts at the preview's size, taking the presses and keys,
// in a scroll pane between a title bar and a toolbar.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::CreateDiagram(Ptr<CWindow> pWindow)
{
	SRichViewColours	sView;
	SRichDiagramColours	sColours;

	sView.Init(mpcContent->GetTheme());
	sColours.sBackground = sView.sBackground;
	sColours.sText = sView.sText;
	sColours.sBox = sView.sDiagramBox;
	sColours.sBorder = sView.sDiagramBorder;
	sColours.sLine = sView.sDiagramLine;
	sColours.sCentre = sView.sDiagramCentre;
	sColours.sMinor = sView.sDiagramMinor;
	sColours.sFolded = sView.sDiagramFolded;
	OTMallocHeld<CRichDiagram>(mpDiagram, pWindow, mpcContent->GetDiagramFonts(), GD_TopToBottom, false, &sColours, mpcContent->GetPreviewFamily()->GetDefaultPixelSize());
	mpDiagram->SetAlignment(CSH_Center, CSV_Center);
	mpDiagram->SetCanGetFocus(true);
	mpDiagram->SetHoverColour(mpcContent->GetTheme()->GetColour(TC_Accent));
	mpDiagram->SetPadding(IDE_CLASS_DIAGRAM_PADDING);
	mpDiagram->SetSlideTime(IDE_CLASS_DIAGRAM_SLIDE);
	mpDiagram->AddInputAction(CIC_ActivateComponent, this, &CIDEClassDiagram::PressAction);
	mpDiagram->AddInputAction(CIC_ExecuteComponent, this, &CIDEClassDiagram::ReleaseAction);
	mpDiagram->AddInputAction(CIC_ContextMenu, this, &CIDEClassDiagram::ContextMenuAction);
	mpDiagram->AddInputAction(CIC_JumpToSource, this, &CIDEClassDiagram::JumpAction);
	mpDiagram->AddInputAction(CIC_Enter, this, &CIDEClassDiagram::EnterAction);
	mpDiagram->AddInputAction(CIC_Command, this, &CIDEClassDiagram::CommandAction);
	mpDiagram->SetContextMenu(mpMenu);
	OTMallocHeld<CScrollPane>(mpPane, pWindow, mpcContent->GetTheme());
	mpPane->SetContent(mpDiagram);

	//A tool window's title bar, with only its cross, over the diagram: it moves the popup.
	OTMallocHeld<CDockTitleBar>(mpTitleBar, pWindow, mpcContent->GetDock(), GetTitle(), false, false, true);
	mpTitleBar->GetDragEvent()->Add(this, &CIDEClassDiagram::TitleDragged);
	mpTitleBar->GetButtonEvent(DTB_Close)->Add(this, &CIDEClassDiagram::ClosePressed);
	//Back and Forward as two small arrows at the bottom right, dimmed when there is no centre to go to.
	OTMallocHeld<CToolbar>(mpToolbar, pWindow, mpcContent->GetTheme(), false);
	mpToolbar->SetAlignment(CSH_Stretch, CSV_Center);
	mpToolbar->AddStretch();
	mpToolbar->AddCommand(mpMenuCommands->Find("ClassDiagram.Back"), mpcContent->GetToolIcon(ITI_Back, true));
	mpToolbar->AddCommand(mpMenuCommands->Find("ClassDiagram.Forward"), mpcContent->GetToolIcon(ITI_Forward, true));
	mpToolbar->GetCommandButton(0)->AddInputAction(CIC_ExecuteComponent, this, &CIDEClassDiagram::ReturnKeys);
	mpToolbar->GetCommandButton(1)->AddInputAction(CIC_ExecuteComponent, this, &CIDEClassDiagram::ReturnKeys);
	mpTitleBar->AddInputAction(CIC_ExecuteComponent, this, &CIDEClassDiagram::ReturnKeys);

	OTMallocHeld<CGridContainer>(mpFrame, pWindow);
	mpFrame->AddComponent(mpTitleBar, 0, 0, 1, 1, 1, 0);
	mpFrame->AddComponent(mpPane, 0, 1, 1, 1, 1, 1);
	mpFrame->AddComponent(mpToolbar, 0, 2, 1, 1, 1, 0);
	mpFrame->AddInputAction(CIC_ContDragSelect, this, &CIDEClassDiagram::FrameDragged);
	mpFrame->AddInputAction(CIC_StopDragSelect, this, &CIDEClassDiagram::FrameDropped);
}


//////////////////////////////////////////////////////////////////////////
//
// The side of the diagram of szKey shown, built by the code model and
// laid out as the website's class pages are, in pcDest.  False if szKey
// is no class of the solutions' own files, or it can't be laid out.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEClassDiagram::BuildDiagram(const char* szKey, CDiagram* pcDest)
{
	CDiagramRingLayout	cLayout;
	bool				bLaidOut;

	if (!mpcContent->GetCodeModel()->BuildClassDiagram(szKey, meSide, mpcContent->GetDiagramFonts(), pcDest))
	{
		return false;
	}
	cLayout.Init();
	bLaidOut = cLayout.Layout(pcDest, mpcContent->GetDiagramFonts());
	cLayout.Kill();
	return bLaidOut;
}


//////////////////////////////////////////////////////////////////////////
//
// The popup opened, centred over the editor, a popup's border round its
// title bar and the diagram's background.  It stays open until it is
// closed (its cross, Escape in it, Close), and its title bar shows
// whether it has the keys.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::Open(void)
{
	Ptr<CWindow>		pWindow;
	Ptr<CScrollPane>	pEditorPane;
	SInsets				sInsets;
	SInt32Vec2			sSize;
	SInt32Vec2			sPosition;
	SRichViewColours	sView;

	pWindow = mpTab->GetCodeEditor()->GetWindow();
	pEditorPane = mpTab->GetPane();
	sInsets.Init(1, 1);
	sSize = mpFrame->GetDesiredSize();
	sSize.x += sInsets.GetLeftAndRight();
	sSize.y += sInsets.GetTopAndBottom();
	sPosition.x = pEditorPane->GetPosition().x + (pEditorPane->GetActualSize().x - sSize.x) / 2;
	sPosition.y = pEditorPane->GetPosition().y + (pEditorPane->GetActualSize().y - sSize.y) / 2;
	if (sPosition.x < 0)
	{
		sPosition.x = 0;
	}
	if (sPosition.y < 0)
	{
		sPosition.y = 0;
	}
	msOpenedAt = sPosition;
	mpPopup = pWindow->OpenPopup(mpFrame, sPosition, mpTab->GetCodeEditor());
	sView.Init(mpcContent->GetTheme());
	mpPopup->SetLook(sView.sBackground, mpcContent->GetTheme()->GetColour(TC_Separator), &sInsets);
	mpPopup->SetOwnerPressKeepsOpen(false);
	mpPopup->SetStaysOpen(true);
	mpPopup->GetClosedEvent()->Add(this, &CIDEClassDiagram::PopupClosed);
	pWindow->GetFocus()->GetFocusChangeEvent()->Add(this, &CIDEClassDiagram::FocusChanged);
	pWindow->GetFocus()->GetPressEvent()->Add(this, &CIDEClassDiagram::Pressed);
}


//////////////////////////////////////////////////////////////////////////
//
// The popup closed, if it is open.  False if it wasn't.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEClassDiagram::Close(void)
{
	bool	bOpen;

	bOpen = mpPopup.IsNotNull();
	if (bOpen)
	{
		//Its closed event forgets it.
		mpFrame->GetWindow()->ClosePopup(mpFrame);
	}
	Forget();
	return bOpen;
}


//////////////////////////////////////////////////////////////////////////
//
// The popup is gone however it closed (its cross, Escape, a dialog, or
// Close): what it showed goes, and its centres and size with it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::Forget(void)
{
	StopListening();
	mpPopup = NULL;
	mpFrame = NULL;
	mpTitleBar = NULL;
	mpPane = NULL;
	mpToolbar = NULL;
	mpDiagram = NULL;
	mpTab = NULL;
	maszCentres.ReInit();
	muiCentre = 0;
	mbPressed = false;
	mbMoving = false;
	msShownSize.Init(0, 0);
}


void CIDEClassDiagram::PopupClosed(void) { Forget(); }
void CIDEClassDiagram::ClosePressed(void) { Close(); }


//////////////////////////////////////////////////////////////////////////
//
// The popup's closed event, its title bar's and the window's focus
// change and press events stop calling it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::StopListening(void)
{
	if (mpPopup.IsNotNull())
	{
		mpPopup->GetClosedEvent()->Remove(this);
	}
	if (mpTitleBar.IsNotNull())
	{
		mpTitleBar->RemoveListener(this);
	}
	if (mpFrame.IsNotNull() && mpFrame->GetWindow().IsNotNull())
	{
		mpFrame->GetWindow()->GetFocus()->GetFocusChangeEvent()->Remove(this);
		mpFrame->GetWindow()->GetFocus()->GetPressEvent()->Remove(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The title, the caption of the command of the side shown.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEClassDiagram::GetTitle(void)
{
	return (meSide == CRS_Out) ? "Show Class Uses Diagram" : "Show Class Users Diagram";
}


//////////////////////////////////////////////////////////////////////////
//
// The title bar was pulled: the rest of the drag is the frame's, which
// moves the popup by as far as the pointer has gone since.  The diagram
// is given the keys, as the release that ends a drag goes to whatever
// has them (ReleaseAction stops it).
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::TitleDragged(void)
{
	Ptr<CFocus>	pFocus;

	if (mpPopup.IsNull())
	{
		return;
	}
	pFocus = mpFrame->GetWindow()->GetFocus();
	msDragPointer = pFocus->GetPointer();
	msDragPosition = mpPopup->GetPosition();
	pFocus->SetFocus(mpDiagram);
	pFocus->HandOverDrag(mpFrame);
	mbMoving = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The title bar's drag went on: x and y are the frame's, which moves, so
// the pointer is read in the window's space instead.  The window keeps
// the popup inside it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::FrameDragged(int, int)
{
	SInt32Vec2	sPointer;

	if (mpPopup.IsNull())
	{
		return;
	}
	sPointer = mpFrame->GetWindow()->GetFocus()->GetPointer();
	mpPopup->SetOpenPosition(SInt32Vec2(msDragPosition.x + sPointer.x - msDragPointer.x, msDragPosition.y + sPointer.y - msDragPointer.y));
}


//////////////////////////////////////////////////////////////////////////
//
// The title bar's drag is over, however it ended.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::FrameDropped(int, int) { mbMoving = false; }


//////////////////////////////////////////////////////////////////////////
//
// A press in the popup that left nothing with the keys gives them to the
// diagram.  A press gives them to the nearest component under the
// pointer that can take them (CFocus::Request): the pane round a small
// diagram, and the toolbar's strip, can't.  The title bar and the arrows
// take them so their release reaches them, and give them back after it
// (ReturnKeys).
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::Pressed(void)
{
	Ptr<CFocus>		pFocus;
	Ptr<CComponent>	pOver;

	if (mpFrame.IsNull() || mpDiagram.IsNull())
	{
		return;
	}
	pFocus = mpFrame->GetWindow()->GetFocus();
	pOver = pFocus->GetMouseOverComponent();
	if (pOver.IsNotNull() && pOver->IsWithin(mpFrame) && pFocus->GetFocussedComponent().IsNull())
	{
		pFocus->SetFocus(mpDiagram);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The title bar or an arrow was released, its own release action done
// (a component's actions are called in the order added): the diagram
// has the keys again, unless that closed the popup.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::ReturnKeys(int, int)
{
	if (mpDiagram.IsNotNull())
	{
		mpDiagram->GetWindow()->GetFocus()->SetFocus(mpDiagram);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The title bar is drawn active while the keys are the popup's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::FocusChanged(void)
{
	Ptr<CComponent>	pFocussed;

	if (mpTitleBar.IsNull())
	{
		return;
	}
	pFocussed = mpFrame->GetWindow()->GetFocus()->GetFocussedComponent();
	mpTitleBar->SetActive(pFocussed.IsNotNull() && pFocussed->IsWithin(mpFrame));
}


//////////////////////////////////////////////////////////////////////////
//
// The box iBox drawn as selected, -1 for none.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::Select(int32 iBox)
{
	if (mpDiagram.IsNotNull())
	{
		mpDiagram->Select(iBox, mpcContent->GetTheme()->GetColour(TC_BrightText));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The class of the selected box, by its key; NULL if no box is selected
// or it stands for no class.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEClassDiagram::GetSelectedKey(void)
{
	if (mpDiagram.IsNull())
	{
		return NULL;
	}
	return GetBoxKey(mpDiagram->GetDraw()->GetSelected());
}


//////////////////////////////////////////////////////////////////////////
//
// The class a jump opens: the one under the pointer, else the selected
// one.  NULL if there is neither.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEClassDiagram::GetJumpKey(void)
{
	const char*	szKey;

	if (mpDiagram.IsNull())
	{
		return NULL;
	}
	szKey = GetBoxKey(mpDiagram->GetDraw()->GetHovered());
	return (szKey != NULL) ? szKey : GetSelectedKey();
}


//////////////////////////////////////////////////////////////////////////
//
// The class of box iBox, NULL for -1 or a box with no class.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEClassDiagram::GetBoxKey(int32 iBox)
{
	SDiagramBox*	psBox;

	if ((iBox < 0) || ((size)iBox >= mpDiagram->GetDiagram()->NumBoxes()))
	{
		return NULL;
	}
	psBox = mpDiagram->GetDiagram()->GetBox((size)iBox);
	return psBox->szSymbol.Empty() ? NULL : psBox->szSymbol.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The box of the class szKey selected, as a press on it does.  False if
// the diagram shown has none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEClassDiagram::SelectBox(const char* szKey)
{
	size	uiBox;

	if (mpDiagram.IsNull())
	{
		return false;
	}
	uiBox = mpDiagram->GetDiagram()->FindBox(szKey);
	if (uiBox == MAX_SIZE)
	{
		return false;
	}
	Select((int32)uiBox);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The box under a point of the diagram, from its top left; -1 for none.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEClassDiagram::FindBoxAt(int x, int y)
{
	SDiagramHit	sHit;

	if (mpDiagram.IsNull() || !mpDiagram->GetDraw()->HitTest(SInt32Vec2(x, y), &sHit))
	{
		return -1;
	}
	if ((sHit.eKind == DHK_Box) || (sHit.eKind == DHK_Text))
	{
		return (int32)sHit.uiBox;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The declaration opened of the class under the pointer, else of the
// selected class, the popup staying open with the keys, so the diagram
// can go on being explored.  False if there is neither or its
// declaration isn't known.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEClassDiagram::JumpToSource(void)
{
	CArrayIDETargets	asTargets;
	SIDELocation		sLocation;
	bool				bResult;

	if (GetJumpKey() == NULL)
	{
		return false;
	}
	asTargets.Init();
	bResult = mpcContent->GetCodeModel()->FindTarget(GetJumpKey(), &asTargets) && (asTargets.NumElements() > 0);
	if (bResult)
	{
		sLocation.Init(&asTargets.Get(0)->sLocation);
		bResult = mpcContent->GetDocuments()->OpenLocation(&sLocation, false);
		sLocation.Kill();
		if (mpDiagram.IsNotNull())
		{
			mpDiagram->GetWindow()->GetFocus()->SetFocus(mpDiagram);
		}
	}
	KillIDETargets(&asTargets);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The selected class made the centre, on the same side: the centres
// after the one shown (gone back from) are forgotten, as a browser's
// are.  False if no class is selected or it is the centre already.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEClassDiagram::MakeCentre(void)
{
	CChars	szKey;
	CChars	szBefore;
	bool	bResult;

	if ((GetSelectedKey() == NULL) || (StringCompare(GetSelectedKey(), maszCentres.GetText(muiCentre)) == 0))
	{
		return false;
	}
	szKey.Init(GetSelectedKey());
	szBefore.Init(maszCentres.GetText(muiCentre));
	while (maszCentres.NumElements() > muiCentre + 1)
	{
		maszCentres.RemoveTail();
	}
	maszCentres.Add(szKey.Text());
	muiCentre++;
	bResult = ShowCentre(NULL);
	if (!bResult)
	{
		maszCentres.RemoveTail();
		muiCentre--;
		SelectBox(szBefore.Text());
	}
	szBefore.Kill();
	szKey.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The centre before the one shown, its box of the class gone back from
// selected.  False if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEClassDiagram::Back(void)
{
	CChars	szFrom;
	bool	bResult;

	if (mpPopup.IsNull() || (muiCentre == 0))
	{
		return false;
	}
	szFrom.Init(maszCentres.GetText(muiCentre));
	muiCentre--;
	bResult = ShowCentre(szFrom.Text());
	szFrom.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The centre gone back from.  False if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEClassDiagram::Forward(void)
{
	if (mpPopup.IsNull() || (muiCentre + 1 >= maszCentres.NumElements()))
	{
		return false;
	}
	muiCentre++;
	return ShowCentre(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The popup shows eSide of the class it shows, the selected class kept
// selected if that side has it too; later centres are on that side.  The
// centres it has shown are kept.  False if it already shows that side,
// or the class has no diagram of it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEClassDiagram::ShowSide(EClassRingSide eSide)
{
	CChars			szSelected;
	EClassRingSide	eBefore;
	bool			bResult;

	if (mpPopup.IsNull() || (meSide == eSide))
	{
		return false;
	}
	szSelected.Init((GetSelectedKey() != NULL) ? GetSelectedKey() : "");
	eBefore = meSide;
	meSide = eSide;
	bResult = ShowCentre(szSelected.Empty() ? NULL : szSelected.Text());
	if (!bResult)
	{
		meSide = eBefore;
	}
	szSelected.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A press selects the box under it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::PressAction(int x, int y)
{
	int32	iBox;

	iBox = FindBoxAt(x, y);
	mbPressed = iBox >= 0;
	if (mbPressed)
	{
		Select(iBox);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A release on the box pressed makes its class the centre: a click.  A
// release ending the title bar's drag stops it, as nothing else does: a
// release is only a click to what has the keys.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::ReleaseAction(int x, int y)
{
	int32	iBox;

	if (mbMoving)
	{
		mbMoving = false;
		mpDiagram->GetWindow()->GetFocus()->StopDrag(FD_Select);
		return;
	}
	if (!mbPressed || mpDiagram.IsNull())
	{
		return;
	}
	mbPressed = false;
	iBox = FindBoxAt(x, y);
	if ((iBox >= 0) && (iBox == mpDiagram->GetDraw()->GetSelected()))
	{
		MakeCentre();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The right button selects the box under it, if there is one, and goes on
// to open the context menu.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::ContextMenuAction(SComponentInputEvent* psEvent)
{
	int32	iBox;

	iBox = FindBoxAt(psEvent->x, psEvent->y);
	if (iBox >= 0)
	{
		Select(iBox);
	}
	psEvent->bPass = true;
}


void CIDEClassDiagram::JumpAction(SComponentInputEvent* psEvent) { JumpToSource(); }
void CIDEClassDiagram::EnterAction(SComponentInputEvent* psEvent) { MakeCentre(); }


//////////////////////////////////////////////////////////////////////////
//
// The keys of Go to Source, Back and Forward, whatever the keymap binds
// them to, are the popup's while it has the focus: they jump to the
// selected class's source and step through its centres.  The two diagram
// commands' keys switch to their side of the class shown.  Any other
// command's keys go on to run it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::CommandAction(SComponentInputEvent* psEvent)
{
	Ptr<CCommand>	pCommand;
	const char*		szName;

	pCommand = mpcContent->GetCommands()->FindKeys(psEvent->szName, psEvent->szContext);
	szName = pCommand.IsNotNull() ? pCommand->GetName() : "";
	if (StringCompare(szName, "Navigate.GoToSource") == 0)
	{
		JumpToSource();
	}
	else if (StringCompare(szName, "Navigate.Back") == 0)
	{
		Back();
	}
	else if (StringCompare(szName, "Navigate.Forward") == 0)
	{
		Forward();
	}
	else if (StringCompare(szName, "Navigate.ClassUsesDiagram") == 0)
	{
		ShowSide(CRS_Out);
	}
	else if (StringCompare(szName, "Navigate.ClassUsersDiagram") == 0)
	{
		ShowSide(CRS_In);
	}
	else
	{
		psEvent->bPass = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of the box of the class szKey, in the window's pixels, as
// the window was last laid out: where the checks press it.  False if the
// popup shows no box of it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEClassDiagram::FindBoxPoint(const char* szKey, int32* px, int32* py)
{
	size			uiBox;
	SDiagramBox*	psBox;
	SInt32Vec2		sPixels;

	if (mpDiagram.IsNull())
	{
		return false;
	}
	uiBox = mpDiagram->GetDiagram()->FindBox(szKey);
	if (uiBox == MAX_SIZE)
	{
		return false;
	}
	psBox = mpDiagram->GetDiagram()->GetBox(uiBox);
	sPixels = mpDiagram->GetDraw()->ToPixels(SInt32Vec2(psBox->sPosition.x + psBox->sSize.x / 2, psBox->sPosition.y + psBox->sSize.y / 2));
	*px = mpDiagram->GetPosition().x + sPixels.x;
	*py = mpDiagram->GetPosition().y + sPixels.y;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A point on the title bar, off its title and cross, in the window, for
// the checks to drag.  False if the popup isn't open.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEClassDiagram::FindTitlePoint(int32* px, int32* py)
{
	Ptr<CIconComponent>	pClose;

	if (mpTitleBar.IsNull())
	{
		return false;
	}
	pClose = mpTitleBar->GetButton(DTB_Close);
	*px = pClose->GetPosition().x - 20;
	*py = mpTitleBar->GetPosition().y + mpTitleBar->GetActualSize().y / 2;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of the title bar's cross, in the window.  False if the popup
// isn't open.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEClassDiagram::FindClosePoint(int32* px, int32* py)
{
	Ptr<CIconComponent>	pClose;

	if (mpTitleBar.IsNull())
	{
		return false;
	}
	pClose = mpTitleBar->GetButton(DTB_Close);
	*px = pClose->GetPosition().x + pClose->GetActualSize().x / 2;
	*py = pClose->GetPosition().y + pClose->GetActualSize().y / 2;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What the popup shows, for the checks: its title, how far it has been
// moved, whether the pane is bigger than the diagram (one smaller than a
// diagram shown before it), its toolbar's buttons, whether it has the
// keys, its side and centre, the centres it has
// shown, the selected class and the one under the pointer, and each
// box's class and ring.
//
//////////////////////////////////////////////////////////////////////////
void CIDEClassDiagram::Print(CChars* pszDest)
{
	CDiagram*		pcDiagram;
	SDiagramBox*	psBox;
	size			i;
	int32			iHovered;
	SInt32Vec2		sSize;

	if (mpPopup.IsNull() || mpDiagram.IsNull())
	{
		pszDest->Append("Class diagram: closed\n");
		return;
	}
	pcDiagram = mpDiagram->GetDiagram();
	sSize = mpDiagram->GetDraw()->GetPixelSize();
	pszDest->Append("Title: ");
	pszDest->Append(mpTitleBar->GetTitle());
	pszDest->AppendNewLine();
	pszDest->Append("Moved: ");
	pszDest->Append(mpPopup->GetPosition().x - msOpenedAt.x);
	pszDest->Append(", ");
	pszDest->Append(mpPopup->GetPosition().y - msOpenedAt.y);
	pszDest->AppendNewLine();
	pszDest->Append("Pane bigger than the diagram: ");
	pszDest->Append(((msShownSize.x > sSize.x) || (msShownSize.y > sSize.y)) ? "yes" : "no");
	pszDest->AppendNewLine();
	pszDest->Append("Toolbar:");
	for (i = 0; i < mpToolbar->NumCommandButtons(); i++)
	{
		pszDest->Append(' ');
		pszDest->Append(mpToolbar->GetCommandButton(i)->GetCommand()->GetCaption());
		if (mpToolbar->IsShownDisabled(i))
		{
			pszDest->Append("(disabled)");
		}
	}
	pszDest->AppendNewLine();
	pszDest->Append("Has the keys: ");
	pszDest->Append((mpDiagram->GetWindow()->GetFocus()->GetFocussedComponent() == mpDiagram) ? "yes" : "no");
	pszDest->AppendNewLine();
	pszDest->Append("Class diagram: ");
	pszDest->Append((meSide == CRS_Out) ? "uses of " : "users of ");
	pszDest->Append(maszCentres.GetText(muiCentre));
	pszDest->AppendNewLine();
	pszDest->Append("Centres:");
	for (i = 0; i < maszCentres.NumElements(); i++)
	{
		pszDest->Append((i == muiCentre) ? " [" : " ");
		pszDest->Append(maszCentres.GetText(i));
		if (i == muiCentre)
		{
			pszDest->Append(']');
		}
	}
	pszDest->AppendNewLine();
	pszDest->Append("Selected: ");
	pszDest->Append((GetSelectedKey() != NULL) ? GetSelectedKey() : "(none)");
	pszDest->AppendNewLine();
	pszDest->Append("Hovered: ");
	iHovered = mpDiagram->GetDraw()->GetHovered();
	if ((iHovered >= 0) && ((size)iHovered < pcDiagram->NumBoxes()) && !pcDiagram->GetBox((size)iHovered)->szSymbol.Empty())
	{
		pszDest->Append(pcDiagram->GetBox((size)iHovered)->szSymbol.Text());
	}
	else
	{
		pszDest->Append("(none)");
	}
	pszDest->AppendNewLine();
	for (i = 0; i < pcDiagram->NumBoxes(); i++)
	{
		psBox = pcDiagram->GetBox(i);
		if (!psBox->szSymbol.Empty())
		{
			pszDest->Append("  Ring ");
			pszDest->Append((int32)psBox->uiRing);
			pszDest->Append(": ");
			pszDest->Append(psBox->szSymbol.Text());
			pszDest->AppendNewLine();
		}
	}
}

