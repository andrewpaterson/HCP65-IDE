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
#include <stdlib.h>
#include <stdio.h>
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "WinRefLib/WinRefInput.h"
#include "VulkanWindowLib/VulkanRefWindowFactory.h"
#include "IDEMain.h"


//The reference screen: a common developer's.  The main window's size comes from the layout; this is for one without.
#define IDE_REF_SCREEN_WIDTH	2560
#define IDE_REF_SCREEN_HEIGHT	1440
#define IDE_REF_WINDOW_WIDTH	800
#define IDE_REF_WINDOW_HEIGHT	600


//////////////////////////////////////////////////////////////////////////
//
// The reference screen's options, from the environment:
//
// HCP65_IDE_VERIFY_PRESENT checks every present: what a window shows
// after it must be what it drew ("A present of" is logged if not).
// HCP65_IDE_PRESENT_HASH=file hashes every present to the file, a line
// each, of what was presented, or of all the screen with
// HCP65_IDE_PRESENT_HASH_AREA=screen.
// HCP65_IDE_FRAMES=directory saves the windows' frames there as PNGs,
// every one or every HCP65_IDE_FRAME_INTERVAL'th.
// HCP65_IDE_CONTINUOUS ticks and paints as fast as it can rather than
// sleeping until something is due.
// HCP65_IDE_VULKAN draws the windows' canvases on a Vulkan device
// (CVulkanRefWindowFactory): the run fails if there's none.
//
//////////////////////////////////////////////////////////////////////////
static bool SetUpReferenceScreen(CWinRefWindowFactory* pcFactory)
{
	CInt32Rect		cScreen;
	const char*		szHashArea;
	EWinRefHashArea	eHashArea;

	cScreen.Init(0, 0, IDE_REF_SCREEN_WIDTH, IDE_REF_SCREEN_HEIGHT);
	pcFactory->SetScreenArea(&cScreen);
	pcFactory->SetWaitForEvents(getenv("HCP65_IDE_CONTINUOUS") == NULL);
	pcFactory->SetCheckPresents(getenv("HCP65_IDE_VERIFY_PRESENT") != NULL);
	if (getenv("HCP65_IDE_FRAME_INTERVAL") != NULL)
	{
		pcFactory->SetFrameInterval((uint32)atoi(getenv("HCP65_IDE_FRAME_INTERVAL")));
	}
	if (getenv("HCP65_IDE_PRESENT_HASH") != NULL)
	{
		szHashArea = getenv("HCP65_IDE_PRESENT_HASH_AREA");
		eHashArea = ((szHashArea != NULL) && (StringCompare(szHashArea, "screen") == 0)) ? WRHA_Screen : WRHA_Presented;
		return pcFactory->SetHashPresents(getenv("HCP65_IDE_PRESENT_HASH"), eHashArea);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The reference screen's factory: its canvases in memory, or on a Vulkan
// device with HCP65_IDE_VULKAN.  NULL, with an error, if that was asked
// for and there's no device.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CWinRefWindowFactory> CreateReferenceFactory(void)
{
	Ptr<CVulkanRefWindowFactory>	pVulkanFactory;

	if (getenv("HCP65_IDE_VULKAN") == NULL)
	{
		return OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, IDE_REF_WINDOW_WIDTH, IDE_REF_WINDOW_HEIGHT, getenv("HCP65_IDE_FRAMES"));
	}
	pVulkanFactory = OMalloc<CVulkanRefWindowFactory>(&gcMemoryAllocator, IDE_REF_WINDOW_WIDTH, IDE_REF_WINDOW_HEIGHT, getenv("HCP65_IDE_FRAMES"));
	if (pVulkanFactory->IsReady())
	{
		return pVulkanFactory;
	}
	gcLogger.Error2(__METHOD__, " HCP65_IDE_VULKAN is set but there's no Vulkan device.", NULL);
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The heap pointers removed inside objects not attached to the root
// while the IDE ran, and by the class of the object, if there were any:
// objects are built attached (CommonLibraries' WindowLib
// RootedBuildPlan.txt), and the checks fail on this line.
//
//////////////////////////////////////////////////////////////////////////
static void PrintUnrootedRemovals(void)
{
	SMapIterator	sIter;
	char*			szClass;
	int32*			piCount;
	bool			bMore;
	CMapStringInt*	pcClasses;

	if (gcObjects.NumUnrootedRemovals() == 0)
	{
		return;
	}
	printf("Unrooted removals: %d, objects walked %d\n", (int)gcObjects.NumUnrootedRemovals(), (int)gcObjects.NumUnrootedWalked());
	pcClasses = gcObjects.GetUnrootedClasses();
	bMore = pcClasses->StartIteration(&sIter, (void**)&szClass, NULL, (void**)&piCount, NULL);
	while (bMore)
	{
		printf("  %d %s\n", (int)*piCount, szClass);
		bMore = pcClasses->Iterate(&sIter, (void**)&szClass, NULL, (void**)&piCount, NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE on the reference screen, drawn into memory with nothing on any
// display, for the checks (Checks/IDEChecks.py) to script.  It takes the
// same arguments and HCP65_IDE_* variables as on screen, and is run from
// the HCP65IDE directory the same way.  Nothing outside it can press a
// key or move the pointer.
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	bool		bResult;
	CArrayChars	aszSolutions;
	int			i;

	StartIDE();
	gcObjects.SetCountUnrooted(true);

	aszSolutions.Init();
	for (i = 1; i < argc; i++)
	{
		aszSolutions.Add(argv[i]);
	}

	{
		Ptr<CWinRefWindowFactory>	pNativeFactory;
		CWinRefInput				cRefInput;

		//Rooted while the IDE runs.  Its windows hold it too, so it's freed after the last of them.
		pNativeFactory = CreateReferenceFactory();
		bResult = pNativeFactory.IsNotNull();
		if (bResult)
		{
			ORoot()->Add(pNativeFactory);
			bResult = SetUpReferenceScreen(&pNativeFactory);
			if (bResult)
			{
				cRefInput.Init();
				bResult = RunIDE(&pNativeFactory, &cRefInput, &aszSolutions);
				cRefInput.Kill();
			}
			if (pNativeFactory->NumPixelsMisuses() > 0)
			{
				//Something drew on a canvas, or read it, while its pixels were lent (CCanvas::BeginPixels).
				bResult = gcLogger.Error2(__METHOD__, " Canvases were drawn on while their pixels were lent [", IntToString(pNativeFactory->NumPixelsMisuses()), "] times.", NULL);
			}
			if (pNativeFactory->NumMissedChanges() > 0)
			{
				//An image was drawn again with other pixels but the same change stamp (CImage::Changed).
				bResult = gcLogger.Error2(__METHOD__, " Images were drawn changed but not stamped [", IntToString(pNativeFactory->NumMissedChanges()), "] times.", NULL);
			}
			ORoot()->Remove(pNativeFactory);
			pNativeFactory = NULL;
		}
	}

	PrintUnrootedRemovals();
	gcObjects.SetCountUnrooted(false);
	aszSolutions.Kill();
	return StopIDE(bResult);
}

