# Class explorer: the hand check (ClassExplorerPlan.txt 0d)

For each class: its ring 1, then each measure's best 8 of its ring 2.  Mark the ring 2 classes you would want to see around it.

## CSpriteMap

`CommonLibraries/Libraries/SupportLib/SpriteMap.h`; ring 1 (18): CArray, CArrayTemplate, CBlockMap, CCircuitCanvasDraw, CCircuitPainter, CHashMapTemplate, CImage, CImageBlitter, CImageCel, CImageCelBlitterCache, CInt32Rect, CLabel, CMapFontDraw, CObjectReader, CObjectWriter, CTextAreaLayout, Ptr, SSprite

Ring 2: 1052 classes.

- fan-in: CChars, CArrayTemplatePtr, CObject, CArrayInt, SInt32Vec2, CWindow, CIDEContent, CCPPSyntaxTree
- files: CChars, SInt32Vec2, CWindow, CArrayInt, CObject, CIDEContent, CComponent, CCPPSyntaxTree
- pagerank: CChars, CMallocator, CArrayTemplatePrimitive, CArrayTemplatePtr, CArrayTemplateBase, CFileReader, CFileWriter, CArrayBlock
- shared: CGeometryMap, CTileLayerCel, CCircuitGrid, CComponentSpriteCache, CTileMap, CCanvas, CFont, CImageDivider
- specificity: CImageBlitterFormat, SImageChangingDesc, SSmartSource, CImageCelGroup, CCircuitGrid, CImageCelSourceRectangles, CBaseMap, CComponentSpritePage
- adamic-adar: SInt32Vec2, CGeometryMap, CTileLayerCel, CTileMap, CComponentSpriteCache, CCircuitGrid, CMaps, CCanvas
- folder: CAnimationPlayer, CBaseFontDraw, CBaseImageRowBlitter, CBaseMap, CBone, CCamera, CColourFormatHelper, CConnection

## CImage

`CommonLibraries/Libraries/SupportLib/Image.h`; ring 1 (105): CArrayInt, CArraySize, CArrayTemplate, CBaseMap, CBoardSceneDraw, CButtonImages, CCanvas, CChannel, CChannels, CChars, CCircuitCanvasDraw, CCircuitGrid, CCircuitPainter, CColourFormatHelper, CComponentSpriteCache, CComponentSpritePage, CEmulatorScreenDraw, CFont, CGeometryMap, CGlyph, CGlyphRasteriser, CIDEIcons, CIDEScript, CImageAccessor, CImageAccessorByte, CImageAccessorCreator, CImageBlitter, CImageBlitterContext, CImageCel, CImageCelBlitterCache, CImageCelGroup, CImageCelMask, CImageCelMaskTransparent, CImageCelSource, CImageCelSourceBorders, CImageCelSourceGrid, CImageCelSourceRectangles, CImageCelSourceSingle, CImageCelSourceSubImages, CImageCelTransparent, CImageCelsSource, CImageChannelAdd, CImageChannelRename, CImageChannelsSource, CImageColourConverter, CImageCombiner, CImageCopier, CImageDivider, CImageDraw, CImageFiller, CImageGreyToRGB, CImageHeightToBumpUVs, CImageHeightToNormals, CImageModifier, CImageModifierDrawBox, CImageModifierStack, CImageR3G3B2A, CImageRGBToGrey, CImageRecolour, CImageResampleChannel, CImageResampler, CImageSource, CImageSourceMemory, CJewelImageGenerator, CMaps, CMaterialImage, CMeshBake, CNativeCanvas, CObject, CObjectReader, CPixelOpacityChannel, CPixelOpacityMask, CPixelOpacityMaskTransparentColour, CPixelOpacityTransparentColour, CSceneCanvasDraw, CSceneFileLoad, CSceneFileSave, CScrollBarImages, CSpriteMap, CTileGridImageSource, CTileLayer, CTileLayerBoolean, CTileLayerCel, CTileMap, CTileMapGenerator, CTrueTypeFontFactory, CTrueTypeGlyphRasteriser, CTrueTypeRasteriser, CVulkanCanvas, CVulkanCanvasPainter, CVulkanRefWindow, CWinGDICanvas, CWinHCP65Canvas, CWinHCP65WindowFactory, CWinRefCanvas, CWinRefWindow, CWinRefWindowFactory, CX11Canvas, Ptr, SChannel, SImageChangingDesc, SSizeVec2, SSmartSource, SUInt32Vec2, SWinRefDrawnSource

Ring 2: 1775 classes.

- fan-in: CArrayTemplatePtr, CArrayChars, CObjectWriter, CCPPSyntax, SInt32Vec2, CWindow, CIDEContent, CArray
- files: CArrayChars, CObjectWriter, SInt32Vec2, CFileUtil, CWindow, CCPPSyntax, SFloat32Vec3, CInt32Rect
- pagerank: CArrayChar, CCharsBase, CMallocator, CArrayTemplatePrimitive, CArrayTemplatePtr, CArrayTemplateBase, CFileReader, CArrayBlock
- shared: CObjectWriter, CInt32Rect, CArray, SInt32Vec2, SImageColour, CNativeWindowFactory, CWindow, CWindowTheme
- specificity: CArrayInt2D, CChannelDebugDescriptor, CChannelPadder, CChannelRGB, CChannelRGBA, CChannelRGBX, CCopyPaste, CFileCompare
- adamic-adar: CObjectWriter, CInt32Rect, CArray, SImageColour, SInt32Vec2, CNativeWindowFactory, CImageColour, CWindow
- folder: CAnimationPlayer, CBaseFontDraw, CBaseImageRowBlitter, CBaseImageRowSizingBlitter, CBlockMap, CBone, CCamera, CChannelRGB

## CTrueTypeFont

`CommonLibraries/Libraries/SupportLib/TrueTypeFont.h`; ring 1 (12): CArrayTemplate, CChars, CTrueTypeFace, CTrueTypeFontFactory, CTrueTypeOutline, CTrueTypeRasteriser, CTrueTypeVariations, SFixed, STrueTypeAxis, STrueTypeComponent, STrueTypeGlyphMetrics, STrueTypePhantoms

Ring 2: 1352 classes.

- fan-in: Ptr, CArrayTemplatePtr, CObjectReader, CArrayChars, CObjectWriter, CCPPSyntax, CObject, CArrayInt
- files: Ptr, CArrayChars, CObjectReader, CObjectWriter, SInt32Vec2, CFileUtil, CWindow, CArrayInt
- pagerank: CArrayChar, CCharsBase, CArrayTemplatePrimitive, CArrayTemplatePtr, CArrayTemplateBase, CArrayBlock, CKillable, CObject
- shared: CImage, CFontFamily, CActiveInputChordCriteria, CAnalysis, CArrayBlockSorted, CAsm65Executable, CAsm65FrameCheck, CAsm65Image
- specificity: CCopyPaste, CFileCompare, CFilePathBuilder, CIndexTreeHelper, CUserError, SAsmProfileReportLine, SIDEAssemblyEdit, SIDEOrderedInclude
- adamic-adar: CImage, STrueTypePoint, CCoverageRasteriser, Ptr, CFontFamily, CObject, CArrayInt, STrueTypeItemVariationStore
- folder: CBone, CCamera, CConnection, CConnectionAnimation, CConvexHull, CCopyPaste, CCoverageRasteriser, CFontColours

## CGraphLayout

`CommonLibraries/Libraries/SupportLib/GraphLayout.h`; ring 1 (7): CArrayInt, CArrayTemplate, CRichFlowchart, SGraphLayoutEdge, SGraphLayoutNode, SGraphLayoutSegment, SInt32Vec2

Ring 2: 728 classes.

- fan-in: CChars, Ptr, CArrayTemplatePtr, CObjectReader, CObjectWriter, CObject, CWindow, CCPPSyntaxTree
- files: CChars, Ptr, CObjectReader, CObjectWriter, CWindow, CImage, CInt32Rect, CImageCel
- pagerank: CChars, CCharsBase, CArrayTemplatePrimitive, CArrayTemplatePtr, CArrayTemplateBase, CArrayBlock, CObject, Ptr
- shared: CGridContainer, CRichFlowchartDraw, CIDEBookmarks, CIDECompletion, CKicadSchemLogicimPlacer, CRasteriser, CTraceAutoConnector, CTreeContainer
- specificity: CArrayInt2D, SKicadSchemKnotSums, SKicadSchemSplitterEndOrder, STraceAutoLengthOrder, CRichFlowchartDraw, CDefineArguments, CGridCell, CHeaderNameMapStack
- adamic-adar: CGridContainer, CRichFlowchartDraw, CWindow, CCanvas, CContainer, CFontFamily, CIDEBookmarks, CIDECompletion
- folder: CConnectionAnimation, CConvexHull, CFontColours, CFontFamily, CFontImportParameters, CGeometryMap, CGlyphListFontDraw, CImage

## CRichFlowchart

`CommonLibraries/Libraries/WindowLib/RichFlowchart.h`; ring 1 (13): CArrayInt, CCanvas, CContainer, CFontFamily, CGraphLayout, CGridContainer, CObjectReader, CObjectWriter, CRichFlowchartDraw, CWindow, CWindowTheme, Ptr, SInt32Vec2

Ring 2: 768 classes.

- fan-in: CChars, CArrayTemplate, CObject, CIDEContent, CArray, CImage, CIDEFeature, CComponent
- files: CChars, CArrayTemplate, CImage, CInt32Rect, CImageCel, CObject, CIDEContent, CComponent
- pagerank: CChars, CArrayTemplate, CCharsBase, CArrayTemplatePrimitive, CFileReader, CFileWriter, CPointer, CObject
- shared: CCodeEditor, CComponent, CDiffView, CRichView, CTable, CTreeTable, CChooserPopup, CHCP65EmulatorApp
- specificity: CArrayInt2D, CGridCell, SFontFamilySize, SGraphLayoutNode, SGraphLayoutSegment, SKicadSchemSplitterEndOrder, STraceAutoLengthOrder, CButtonBar
- adamic-adar: CCodeEditor, CComponent, CDiffView, CRichView, CTable, CTreeTable, CArrayTemplate, CTextArea
- folder: CAutoHideFlyout, CAutoHideStrip, CAutoHideTab, CBandsCanvasDraw, CBarContainer, CBorderLayoutHelper, CButton, CButtonBar

## CTextArea

`CommonLibraries/Libraries/WindowLib/TextArea.h`; ring 1 (70): CArrayChars, CArrayTemplate, CCanvas, CChars, CCodeEditor, CCodePreview, CComponentEvent, CComponentValueEvent, CFindInFilesSearcher, CFont, CFontColours, CFontFamily, CGeometryMap, CIDEBreakpoints, CIDEBuildPane, CIDECaretUsages, CIDEClaudePane, CIDECompletion, CIDEDebugView, CIDEDocuments, CIDEEdit, CIDEEditorTab, CIDEFileEdits, CIDEFindInFiles, CIDEMarkdownPreview, CIDEMessageOutput, CIDENavigator, CIDENewProjectDialog, CIDEOutputMenu, CIDEScript, CIDEStickyLines, CIDETextEdits, CIDETodo, CInfoPopup, CInt32Rect, CLineZone, CMaps, CObjectReader, CObjectWriter, CPasteHistoryDialog, CRevealingUndo, CRevealingUndoHost, CRichView, CTextAreaBands, CTextAreaLayout, CTextAreaOccurrences, CTextAreaShapes, CTextBackgrounds, CTextDocument, CTextDocumentListener, CTextDoubleClickPresser, CTextEditing, CTextEditingInput, CTextEditingView, CTextEnterPresser, CTextLinkPresser, CTextSelectionRanges, CTextUndoPresser, CWindow, CWindowTheme, Ptr, SInt32Vec2, SRichViewArea, STextAreaBackground, STextLayoutGap, STextOccurrenceRange, STextRange, STextStyle, STextStyleOverride, STextUndoChange

Ring 2: 1771 classes.

- fan-in: CArrayTemplatePtr, CCPPSyntax, CObject, CArrayInt, CIDEContent, CArray, CMarkupTag, CCPPSyntaxTree
- files: CFileUtil, CArrayInt, CCPPSyntax, CImage, SFloat32Vec3, CImageCel, CObject, CIDEContent
- pagerank: CArrayChar, CCharsBase, CMallocator, CArrayTemplatePrimitive, CArrayTemplatePtr, CArrayTemplateBase, CFileReader, CFileWriter
- shared: CIDEContent, CComponent, CScrollPane, CIDEFeature, CTextField, CGridContainer, CObject, CLabel
- specificity: CBuildCard, CCharsHelper, CCopyPaste, CFileCompare, CFilePathBuilder, CFileUtil, CIndexTreeHelper, CJewelTheme
- adamic-adar: CIDEContent, CIDEFeature, CComponent, CScrollPane, CTextField, CObject, CGridContainer, CMenuContainer
- folder: CAutoHideFlyout, CAutoHideStrip, CAutoHideTab, CBandsCanvasDraw, CBarContainer, CBorderLayoutHelper, CButton, CButtonBar

## CCPPIndex

`CommonLibraries/Libraries/CppCompilerLib/CPPIndex.h`; ring 1 (72): CAnalysis, CArrayInt, CArrayTemplate, CArrayTemplatePtr, CBaseKnowsDerived, CBodyInspection, CCPPIndexBodies, CCPPIndexSymbol, CCPPIndexUnit, CCPPIndexUnitChecks, CCPPIndexedFiles, CCPPSemanticPass, CCPPSymbol, CCPPSymbolKey, CCPPSyntax, CCPPSyntaxDeclarator, CCPPSyntaxLinkageSpecification, CCPPSyntaxTree, CCPPTokeniser, CCallOutcomes, CChars, CClassFields, CClassQuery, CClassRelations, CConstantParameter, CDataClump, CDeadCluster, CDeadOption, CFacilityCopy, CHashMapLongTemplate, CHashSetString, CHelperBypassed, CHiddenArgumentMember, CInconsistentDeclarationParameterName, CLifecycleInspection, CLockConsistency, CLongParameterList, CLookupDowncast, CNameVariantPair, CNearDuplicates, COptionalCollaborator, CSingleImplementation, CSourceFile, CSourceLines, CStaleCommentName, CSymbolInspection, CSymbolTable, CTemplateOneInstantiation, CThreadModel, CUnguardedParameter, CUnusedEnumerator, CUnusedField, CUnusedFunction, CUnusedLocal, CUnusedParameter, CUnusedResult, CUnusedStaticFunction, CValueTests, CVirtualNearMiss, CWorkspaceIndex, SCPPIndexBaseLink, SCPPIndexFinding, SCPPIndexLocation, SCPPIndexSuppression, SCPPIndexThreadMark, SCPPIndexToken, SCPPIndexVirtual, SCPPResolvedName, SCPPTokenSymbol, SCPPUsageContext, SMacroExpansion, SPreprocessedToken

Ring 2: 1561 classes.

- fan-in: CArrayChars, CObject, SInt32Vec2, CWindow, CIDEContent, CMarkupTag, SFloat32Vec3, CImage
- files: CArrayChars, SInt32Vec2, CFileUtil, CWindow, CImage, SFloat32Vec3, CImageCel, CObject
- pagerank: CArrayChar, CCharsBase, CMallocator, CArrayTemplatePrimitive, CArrayTemplateBase, CArrayBlock, CKillable, CObject
- shared: CInspection, CMapStringInt, SCPPIndexBody, CArrayChars, CCPPParser, CCPPUnit, CIDECodeModel, CLocalFlow
- specificity: CArrayInt2D, CByValueParameter, CClassFieldsMissing, CCopyPaste, CFieldNeverWrittenAfterInit, CFileCompare, CFilePathBuilder, CHouseCalls
- adamic-adar: CInspection, CMapStringInt, SCPPIndexBody, CArrayChars, CLocalFlow, CUnitInspections, CCPPUnit, CIDECodeModel
- folder: CASCIIIndex, CCPP65Assembly, CCPP65DebugWriter, CCPP65IRCleanups, CCPP65IRFrontEnd, CCPP65TypeChecker, CCPP65Types, CCPP65UnitWorkspace

## CWorkspaceIndex

`HCP65-IDE/Libraries/IndexLib/WorkspaceIndex.h`; ring 1 (47): CAnalysis, CArrayChars, CArrayTemplate, CArrayTemplatePtr, CBuildConfiguration, CBuildWorkspace, CBuildWorkspaceSolution, CCPP65UnitWorkspace, CCPPCompileOptions, CCPPIndex, CCPPIndexSymbol, CCPPIndexUnit, CCPPIndexUnitChecks, CCPPIndexedFiles, CChars, CClassQuery, CClassRelations, CConfig, CDocsSite, CHCP65Index, CHashMapString, CHashSetString, CIDECodeModel, CIncludeGraph, CIncludeHygiene, CLayerViolation, CMutex, CPPHeaderCache, CPageExamples, CParsedUnit, CProject, CReferenceResolver, CSharedMutex, CSymbolTable, CTranslationUnit, CVcxConfiguration, CWorkerThreadJobs, CWorkspaceIndexedFiles, CWrittenNames, SArrayNaturalSize, SPageReference, SSymbolTableEntry, SWorkspaceInclude, SWorkspaceIndexJob, SWorkspaceNeed, SWorkspacePage, SWorkspaceResolvers

Ring 2: 1545 classes.

- fan-in: CCPPSyntax, CObject, CArrayInt, SInt32Vec2, CWindow, CIDEContent, CMarkupTag, CCPPSyntaxTree
- files: SInt32Vec2, CFileUtil, CWindow, CArrayInt, CCPPSyntax, CImage, SFloat32Vec3, CImageCel
- pagerank: CArrayChar, CCharsBase, CMallocator, CArrayTemplatePrimitive, CArrayTemplateBase, CArrayBlock, CKillable, CObject
- shared: CArrayInt, CSourceFile, CCPPUnitSchedule, SCPPIndexLocation, CCPP65Builder, CCPPIndexBodies, CCPPSemanticPass, CDataClump
- specificity: CBuildCard, CCharsHelper, CCopyPaste, CFileCompare, CFilePathBuilder, CFileUtil, CIndexTreeHelper, CUserError
- adamic-adar: CArrayInt, CSourceFile, SCPPIndexLocation, CCPPUnitSchedule, CCPPSemanticPass, CCPPIndexBodies, CCPPTarget, CCPP65Builder
- folder: CMarkdownBlock, CMarkdownDocument, CMarkdownHighlighter, CMarkdownParser, CMarkdownSpans, CMermaidFlowchart, CWorkspaceFileTexts, SClassQueryField

## CIDECodeModel

`HCP65-IDE/HCP65IDE/HCP65IDE/IDECodeModel.h`; ring 1 (36): CAnalysis, CArrayChars, CArrayInt, CArrayTemplate, CArrayTemplatePtr, CBuildWorkspace, CCPP65UnitWorkspace, CCPPIndexSymbol, CCPPIndexUnit, CChars, CConditionVariable, CGoToItems, CIDEContent, CIDERefactorUnit, CMarkdownDocument, CMutex, CNameMatcher, CParsedUnit, CSourceFile, CWorkerThreadJobs, CWorkspaceFileTexts, CWorkspaceIndex, SCPPHighlight, SCPPIndexLocation, SCPPSyntaxRange, SIDECallRelation, SIDEEditedFile, SIDEEditsWork, SIDEFileRange, SIDELocation, SIDERenameTarget, SIDEScopeQuery, SIDEScopeSymbol, SIDETarget, SIDETypeQuestion, SPageReference

Ring 2: 1609 classes.

- fan-in: Ptr, CObjectReader, CObjectWriter, CCPPSyntax, CObject, SInt32Vec2, CWindow, CArray
- files: Ptr, CObjectReader, CObjectWriter, SInt32Vec2, CFileUtil, CWindow, CCPPSyntax, CImage
- pagerank: CArrayChar, CCharsBase, CMallocator, CArrayTemplatePrimitive, CArrayTemplateBase, CArrayBlock, CKillable, CObject
- shared: CCPPIndex, CIDEMoveClass, CDataClump, CIDEInlineFunction, CIDENavigator, CIDETemplateParameter, CIncludeGraph, CCPPHighlighter
- specificity: CArrayInt2D, CBuildCard, CCharsHelper, CCopyPaste, CFileCompare, CFilePathBuilder, CFileUtil, CHCP65Index
- adamic-adar: CIDEMoveClass, CCPPIndex, CIDENavigator, CIDEInlineFunction, CCPPUnitSchedule, CCPPHighlighter, CIncludeGraph, CIDEHierarchy
- folder: CIDEAnalysisTexts, CIDEApp, CIDEAskClaude, CIDEBlockFinder, CIDEBookmarks, CIDEBreadcrumbs, CIDEBreakpoints, CIDEBuildConfigurationsDialog

## CBuildWorkspace

`HCP65-IDE/Libraries/BuildLib/BuildWorkspace.h`; ring 1 (17): CArrayChars, CArrayInt, CArrayTemplate, CBuildCommandLine, CBuildConfiguration, CBuildWorkspaceSolution, CChars, CIDECodeModel, CIDEContent, CIDERunConfigurationsDialog, CRunConfiguration, CSolutionExplorer, CVcxSolution, CVcxSolutionProject, CWorkspaceBuild, CWorkspaceIndex, SBuildWorkspaceProject

Ring 2: 1470 classes.

- fan-in: Ptr, CArrayTemplatePtr, CObjectReader, CObjectWriter, CCPPSyntax, CObject, SInt32Vec2, CWindow
- files: Ptr, CObjectReader, CObjectWriter, SInt32Vec2, CFileUtil, CWindow, CCPPSyntax, CImage
- pagerank: CArrayChar, CCharsBase, CMallocator, CArrayTemplatePrimitive, CArrayTemplatePtr, CArrayTemplateBase, CArrayBlock, CKillable
- shared: CAnalysis, CBuildConfigurations, CIDEBuilding, CIDEDebugging, CVcxProject, CBuild, CCPPIndexSymbol, CClassQuery
- specificity: CArrayInt2D, CBuildCard, CBuildConfigurations, CCharsHelper, CCopyPaste, CFileCompare, CFilePathBuilder, CFileUtil
- adamic-adar: CIDEBuilding, CIDEDebugging, CBuildConfigurations, CVcxProject, CWorkspaceBuildListener, CIDEConfigurations, CSolutionBuild, CAnalysis
- folder: CBuild, CBuildCard, CBuildConfigurationOptionEdits, CBuildConfigurations, CBuildOptionEdit, CBuildOptionEdits, CBuildPlain, CBuildProjectOptionEdits

## CMarkdownDocument

`HCP65-IDE/Libraries/IndexLib/MarkdownDocument.h`; ring 1 (9): CArrayTemplate, CChars, CIDECodeModel, CIDEMarkdownPreview, CMarkdownBlock, CMarkdownParser, SIDEEditedFile, SMarkdownError, SMarkdownLinkTarget

Ring 2: 1350 classes.

- fan-in: Ptr, CArrayTemplatePtr, CArrayChars, CCPPSyntax, CObject, CArrayInt, SInt32Vec2, CWindow
- files: Ptr, CArrayChars, SInt32Vec2, CFileUtil, CWindow, CArrayInt, CCPPSyntax, CImage
- pagerank: CArrayChar, CCharsBase, CArrayTemplatePrimitive, CArrayTemplatePtr, CArrayTemplateBase, CArrayBlock, CKillable, CObject
- shared: CArrayChars, CAnalysis, CArrayTemplatePtr, CBuildWorkspace, CCPPIndexSymbol, CComponent, CDocsSite, CIDEContent
- specificity: CCopyPaste, CFileCompare, CFilePathBuilder, CIndexTreeHelper, CUserError, SAsmProfileReportLine, SIDEAssemblyEdit, SIDEOrderedInclude
- adamic-adar: CArrayChars, CIDEMarkdownPreviews, CArrayTemplatePtr, SSymbolTableEntry, CDocsSite, CMermaidFlowchart, CReferenceResolver, CIDEContent
- folder: CClassQuery, CClassRelations, CDocsSite, CIncludeGraph, CMarkdownHighlighter, CMarkdownSpans, CMermaidFlowchart, CPageExamples

## CW65C816

`CommonLibraries/Libraries/MicroprocessorLib/W65C816.h`; ring 1 (9): CFastW65C816, CTimeline, CW65BusCycle, CW65C816Chip, CW65C816Meta, CW65C816Pins, CW65CCore, CW65DataOperation, CW65Instruction

Ring 2: 171 classes.

- fan-in: CChars, Ptr, CArrayTemplatePtr, CMarkupTag, CXMLWriter, CSubcircuitSimulation, CUnknown, CLogicPort
- files: CChars, Ptr, CMarkupTag, CXMLWriter, CArrayTemplatePtr, CUnknown, CLogicPort, CSubcircuitSimulation
- pagerank: CChars, CArrayTemplatePtr, Ptr, CUnknown, CMarkupTag, CW65Operation, CArrayTemplateEmbeddedPtr, CEvent
- shared: CChars, CW65C02, CW65CMeta, CW65CPins, CW65Operation, STraceValue, CAsm65Memory, CAsmW65C816Lockstep
- specificity: CW65BCDResult, STimelineData, CW65C02, CW65InternalFirst, CW65InternalOperation, CW65ReadAbsoluteAddressBank, CW65ReadAbsoluteAddressHigh, CW65ReadAbsoluteAddressLow
- adamic-adar: CChars, CW65C02, CW65CMeta, STraceValue, CW65CPins, CW65Operation, CAsm65Memory, CAsmW65C816Lockstep
- folder: C65C64, C65C64Chip, C65C64Meta, C65C64Pins, CAdder, CAnalogComparator, CAnalogComparatorInPort, CAnalogInPort
