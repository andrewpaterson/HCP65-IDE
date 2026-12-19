# Class explorer: the hand check (ClassExplorerPlan.txt 0d)

For each class: its ring 1 by every kind of link, by its strongest link (strong: base, overrides, value, pointer, contains; uses: its member functions' declarations; body: its member functions' bodies only), then each measure's best 8 of its ring 2.  Mark the ring 2 classes you would want to see around it.

## CSpriteMap

`CommonLibraries/Libraries/SupportLib/SpriteMap.h`; ring 1 (24):

- strong (19): CArray, CArrayTemplate, CBaseMap, CBaseObject, CBlockMap, CCircuitCanvasDraw, CCircuitPainter, CConstructable, CEmbeddedObject, CHashMapTemplate, CImage, CImageBlitter, CImageCel, CImageCelBlitterCache, CLabel, CMapFontDraw, CTextAreaLayout, Ptr, SSprite
- uses (3): CInt32Rect, CObjectReader, CObjectWriter
- body (2): CComponentView, CSubImage

Ring 2: 1408 classes.

- fan-in: CChars, CArrayChars, CArrayTemplatePtr, CKillable, CArrayInt, SInt32Vec2, CObject, CWindow
- files: CChars, CArrayChars, SInt32Vec2, CWindow, CArrayInt, SFloat32Vec3, CObject, CIDEContent
- pagerank: CChars, CMallocator, CArrayTemplatePrimitive, CArrayBlock, CArrayTemplatePtr, CKillable, CFileReader, CFileWriter
- shared: CGeometryMap, CTileLayerCel, CGlyph, CCircuitGrid, CComponentSpriteCache, CLogicimWindowContent, CMaps, CTileMap
- specificity: CImageBlitterFormat, SComponentViewType, SImageChangingDesc, _CForceVirtualSuper1, _CForceVirtualSuper2, CImageCelGroup, CImageChannelRename, CImageHeightToBumpUVs
- adamic-adar: SInt32Vec2, CGeometryMap, CTileLayerCel, CGlyph, CTileMap, CMaps, CComponentSpriteCache, CCircuitGrid
- folder: CAnimationPlayer, CBaseFontDraw, CBaseImageRowBlitter, CBaseImageRowSizingBlitter, CBone, CBox, CCamera, CCapsule

## CImage

`CommonLibraries/Libraries/SupportLib/Image.h`; ring 1 (127):

- strong (46): CBaseObject, CBoardSceneDraw, CCanvas, CChannels, CCircuitCanvasDraw, CCircuitGrid, CComponentSpriteCache, CComponentSpritePage, CConstructable, CEmbeddedObject, CEmulatorScreenDraw, CFont, CGeometryMap, CImageAccessor, CImageAccessorCreator, CImageBlitter, CImageCel, CImageCelBlitterCache, CImageCelMask, CImageCelsSource, CImageCombiner, CImageCopier, CImageDivider, CImageDraw, CImageFiller, CImageModifierStack, CImageSource, CKillable, CMaps, CMaterialImage, CMeshBake, CObject, CSceneCanvasDraw, CSceneFileLoad, CSceneFileSave, CSpriteMap, CTileGridImageSource, CTileLayerCel, CVulkanCanvasPainter, CWinHCP65Canvas, CWinHCP65WindowFactory, CWinRefCanvas, Ptr, SImageChangingDesc, SUInt32Vec2, SWinRefDrawnSource
- uses (63): CArrayInt, CArraySize, CArrayTemplate, CBaseMap, CButtonImages, CChannel, CChars, CCircuitPainter, CColourFormatHelper, CGlyph, CGlyphRasteriser, CIDEIcons, CIDEScript, CImageAccessorByte, CImageBlitterContext, CImageCelGroup, CImageCelMaskTransparent, CImageCelSource, CImageCelSourceBorders, CImageCelSourceGrid, CImageCelSourceRectangles, CImageCelSourceSingle, CImageCelSourceSubImages, CImageCelTransparent, CImageChannelAdd, CImageChannelRename, CImageChannelsSource, CImageColourConverter, CImageGreyToRGB, CImageHeightToBumpUVs, CImageHeightToNormals, CImageModifier, CImageModifierDrawBox, CImageR3G3B2A, CImageRGBToGrey, CImageRecolour, CImageResampleChannel, CImageResampler, CImageSourceMemory, CJewelImageGenerator, CNativeCanvas, CObjectReader, CPixelOpacityChannel, CPixelOpacityMask, CPixelOpacityMaskTransparentColour, CPixelOpacityTransparentColour, CScrollBarImages, CTileLayer, CTileLayerBoolean, CTileMap, CTileMapGenerator, CTrueTypeFontFactory, CTrueTypeGlyphRasteriser, CTrueTypeRasteriser, CVulkanCanvas, CVulkanRefWindow, CWinGDICanvas, CWinRefWindow, CWinRefWindowFactory, CX11Canvas, SChannel, SSizeVec2, SSmartSource
- body (18): CArrayTemplatePtr, CCelCanvasDraw, CChannelsAccessor, CChannelsAccessorCreator, CFontColours, CFontFactory, CFontFamily, CLogicimWindowContent, CObjectConverterImage, CRaster65Mesh, CRichView, CRoundedBoxCanvasDraw, CRoundedCornerCanvasDraw, CSNESControllerDraw, CTextureLevels, CVulkanWinGDIWindow, CVulkanX11Window, CWindow

Ring 2: 2182 classes.

- fan-in: CArrayChars, CObjectWriter, SInt32Vec2, CCPPSyntax, CFileUtil, CComponent, CIDEContent, CInt32Rect
- files: CArrayChars, CObjectWriter, SInt32Vec2, CFileUtil, CCPPSyntax, SFloat32Vec3, CInt32Rect, CIDEContent
- pagerank: CArrayChar, CCharsBase, CMallocator, CArrayTemplatePrimitive, CArrayBlock, CFileReader, CArrayTemplateBase, CCPPSyntax
- shared: CObjectWriter, CInt32Rect, CArray, SInt32Vec2, SImageColour, CWindowTheme, CCanvasDraw, CIDEContent
- specificity: CArrayInt2D, CChannelDebugDescriptor, CChannelRGB, CChannelRGBA, CChannelRGBX, CCopyPaste, CFontCreationParameters, CImageBlitterFormat
- adamic-adar: CObjectWriter, CInt32Rect, CArray, SInt32Vec2, SImageColour, CNativeWindow, CWindowTheme, CNativeWindowFactory
- folder: CAnimationPlayer, CBaseFontDraw, CBaseImageRowBlitter, CBaseImageRowSizingBlitter, CBlockMap, CBone, CBox, CCamera

## CTrueTypeFont

`CommonLibraries/Libraries/SupportLib/TrueTypeFont.h`; ring 1 (16):

- strong (5): CDiagramFonts, CTrueTypeFace, CTrueTypeFontFactory, CTrueTypeRasteriser, CTrueTypeVariations
- uses (8): CArrayTemplate, CChars, CTrueTypeOutline, SFixed, STrueTypeAxis, STrueTypeComponent, STrueTypeGlyphMetrics, STrueTypePhantoms
- body (3): CLogicimWindowContent, CNaiveFile, STrueTypePoint

Ring 2: 1585 classes.

- fan-in: CConstructable, CBaseObject, Ptr, CArrayChars, CArrayTemplatePtr, CKillable, CEmbeddedObject, CObjectReader
- files: Ptr, CArrayChars, CObjectReader, CObjectWriter, SInt32Vec2, CFileUtil, CWindow, CArrayInt
- pagerank: CArrayChar, CCharsBase, CArrayTemplatePrimitive, CConstructable, CArrayBlock, CArrayTemplatePtr, CKillable, CArrayTemplateBase
- shared: CImage, CBaseObject, CEmbeddedObject, CFontFamily, CUTF8, CCircuitEditor, CCircuitInstanceView, CCircuitView
- specificity: CCopyPaste, CFileCompare, CUserError, SLogicimActionDesc, STrueTypeFontCharacter, STrueTypeItemVariationStore, STrueTypeNamedInstance, STrueTypePixelBounds
- adamic-adar: CUTF8, CImage, CFontFamily, CBaseObject, CEmbeddedObject, Ptr, CArrayInt, SInt32Vec2
- folder: CBone, CCamera, CColourFormatHelper, CConnection, CConnectionAnimation, CConvexHull, CCopyPaste, CCoverageRasteriser

## CGraphLayout

`CommonLibraries/Libraries/SupportLib/GraphLayout.h`; ring 1 (9):

- strong (7): CArrayInt, CArrayTemplate, CRichFlowchart, SGraphLayoutEdge, SGraphLayoutNode, SGraphLayoutSegment, SInt32Vec2
- uses (0): (none)
- body (2): CDiagramLayout, CSculptNodes

Ring 2: 841 classes.

- fan-in: CChars, CConstructable, CBaseObject, Ptr, CArrayTemplatePtr, CEmbeddedObject, CObjectReader, CObjectWriter
- files: CChars, Ptr, CObjectReader, CObjectWriter, CWindow, CImage, CInt32Rect, CImageCel
- pagerank: CChars, CCharsBase, CArrayTemplatePrimitive, CConstructable, CArrayBlock, CArrayTemplatePtr, CArrayTemplateBase, CBaseObject
- shared: CBaseObject, CGridContainer, CRichFlowchartDraw, CRichView, CWindow, CChars, CComponent, CContainer
- specificity: CArrayInt2D, SDiagramRow, SKicadSchemSplitterEndOrder, SDiagramLine, SKicadSchemKnotSums, CDefineArguments, CLineBucket, CPositionColumn
- adamic-adar: CBaseObject, CWindow, CGridContainer, CRichFlowchartDraw, CRichView, CChars, CContainer, CDiagram
- folder: CConnectionAnimation, CConvexHull, CDiagram, CDiagramFonts, CFontColours, CFontFamily, CFontImportParameters, CGeometryMap

## CRichFlowchart

`CommonLibraries/Libraries/WindowLib/RichFlowchart.h`; ring 1 (22):

- strong (12): CArrayInt, CBaseObject, CCanvas, CComponent, CConstructable, CContainer, CEmbeddedObject, CFontFamily, CGraphLayout, CRichFlowchartDraw, CWindowTheme, Ptr
- uses (5): CGridContainer, CObjectReader, CObjectWriter, CWindow, SInt32Vec2
- body (5): CArrayTemplate, CChars, CRichView, CTextArea, SRichFlowchartBox

Ring 2: 2131 classes.

- fan-in: CArrayChars, CArrayTemplatePtr, CKillable, CCPPSyntax, CObject, CImageCel, CFileUtil, CIDEContent
- files: CArrayChars, CFileUtil, CCPPSyntax, CImage, SFloat32Vec3, CInt32Rect, CImageCel, CObject
- pagerank: CArrayChar, CCharsBase, CMallocator, CArrayTemplatePrimitive, CArrayBlock, CArrayTemplatePtr, CKillable, CFileReader
- shared: CCodeEditor, CDiffView, CIDEEditorTab, CLogicimWindowContent, CTreeContainer, CIDEBuildPane, CIDEClaudePane, CIDEDebugView
- specificity: CArrayInt2D, CCopyPaste, CUserError, SFontFamilySize, SGraphLayoutEdge, SGraphLayoutNode, SGraphLayoutSegment, SKicadSchemSplitterEndOrder
- adamic-adar: CCodeEditor, CDiffView, CIDEEditorTab, CTreeContainer, CLogicimWindowContent, CIDEClaudePane, CIDEFindBar, CIDEBuildPane
- folder: CAutoHideFlyout, CAutoHideStrip, CAutoHideTab, CBandsCanvasDraw, CBarContainer, CBorderLayoutHelper, CButton, CButtonBar

## CTextArea

`CommonLibraries/Libraries/WindowLib/TextArea.h`; ring 1 (109):

- strong (41): CArrayTemplate, CBaseObject, CCanvas, CCodeEditor, CComponent, CComponentEvent, CComponentValueEvent, CConstructable, CEmbeddedObject, CGeometryMap, CIDEBuildPane, CIDEClaudePane, CIDEDebugView, CIDEEditorTab, CIDEMarkdownPreview, CIDENewProjectDialog, CIDEOutputMenu, CIDEStickyLines, CInfoPopup, CLineZone, CMaps, CPasteHistoryDialog, CRevealingUndo, CRevealingUndoHost, CTextAreaBands, CTextAreaLayout, CTextAreaOccurrences, CTextAreaShapes, CTextBackgrounds, CTextDocument, CTextDoubleClickPresser, CTextEditing, CTextEditingInput, CTextEditingView, CTextEnterPresser, CTextLinkPresser, CTextUndoPresser, Ptr, SRichViewArea, STextRange, STextUndoChange
- uses (33): CArrayChars, CChars, CCodePreview, CFindInFilesSearcher, CFont, CFontColours, CFontFamily, CIDEBreakpoints, CIDECaretUsages, CIDECompletion, CIDEDocuments, CIDEEdit, CIDEFileEdits, CIDEFindInFiles, CIDEMessageOutput, CIDENavigator, CIDEScript, CIDETextEdits, CIDETodo, CInt32Rect, CObjectReader, CObjectWriter, CRichView, CTextDocumentListener, CTextSelectionRanges, CWindow, CWindowTheme, SInt32Vec2, STextAreaBackground, STextLayoutGap, STextOccurrenceRange, STextStyle, STextStyleOverride
- body (35): CDiffView, CIDEAskClaude, CIDEChangeSignature, CIDEContextActions, CIDEConvertMacro, CIDEDebugWindows, CIDEDuplicates, CIDEExtractMethod, CIDEFileLines, CIDEFileRename, CIDEFileTemplatesPage, CIDEFind, CIDEFindBar, CIDEFindWindow, CIDEFindingFixes, CIDEGitStatus, CIDEIntroduceTypedef, CIDEIntroduceVariable, CIDELightTyper, CIDELinkInfo, CIDEMarks, CIDENavigationHistory, CIDEParameterInfo, CIDEQuickDocumentation, CIDEReformat, CIDERename, CIDESafeDelete, CIDESettings, CIDESignatures, CIDETemplateInterface, CIDETemplateParameter, CMapsCanvasDraw, CRichFlowchart, STextBox, STextLayoutLine

Ring 2: 2117 classes.

- fan-in: CArrayTemplatePtr, CKillable, CArrayInt, CCPPSyntax, CObject, CImageCel, CFileUtil, CIDEContent
- files: CFileUtil, CArrayInt, CCPPSyntax, CImage, SFloat32Vec3, CImageCel, CObject, CIDEContent
- pagerank: CArrayChar, CCharsBase, CMallocator, CArrayTemplatePrimitive, CArrayBlock, CArrayTemplatePtr, CKillable, CFileReader
- shared: CIDEContent, CIDEFeature, CImageCel, CCommandSet, CMenuContainer, CTextField, CLabel, CScrollPane
- specificity: CCopyPaste, CUserError, SCodeEditorChangeBar, SCodeEditorGlyph, SDiffViewColours, SDiffViewScrolls, SFontFamilySize, SIDEAssemblyEdit
- adamic-adar: CIDEContent, CIDEFeature, CImageCel, CCommandSet, CMenuContainer, CTextField, SIDELocation, CLabel
- folder: CAutoHideFlyout, CAutoHideStrip, CAutoHideTab, CBandsCanvasDraw, CBarContainer, CBorderLayoutHelper, CButton, CButtonBar

## CCPPIndex

`CommonLibraries/Libraries/CppCompilerLib/CPPIndex.h`; ring 1 (123):

- strong (36): CAnalysis, CArrayTemplate, CArrayTemplatePtr, CBaseKnowsDerived, CBodyInspection, CCPPIndexBodies, CCPPIndexSymbol, CCallOutcomes, CClassQuery, CClassRelations, CConstantParameter, CDataClump, CDeadOption, CHashMapLongTemplate, CHashSetString, CHelperBypassed, CInconsistentDeclarationParameterName, CLifecycleInspection, CLookupDowncast, CNameVariantPair, CNearDuplicates, COptionalCollaborator, CStaleCommentName, CSymbolInspection, CThreadModel, CUnusedEnumerator, CUnusedField, CUnusedResult, CValueTests, CVirtualNearMiss, CWorkspaceIndex, SCPPIndexBaseLink, SCPPIndexFinding, SCPPIndexSuppression, SCPPIndexThreadMark, SCPPIndexVirtual
- uses (36): CArrayInt, CCPPIndexUnit, CCPPIndexUnitChecks, CCPPIndexedFiles, CCPPSemanticPass, CCPPSymbol, CCPPSymbolKey, CCPPSyntax, CCPPSyntaxDeclarator, CCPPSyntaxLinkageSpecification, CCPPSyntaxTree, CCPPTokeniser, CChars, CClassFields, CDeadCluster, CFacilityCopy, CHiddenArgumentMember, CLockConsistency, CLongParameterList, CSingleImplementation, CSourceFile, CSourceLines, CSymbolTable, CTemplateOneInstantiation, CUnguardedParameter, CUnusedFunction, CUnusedLocal, CUnusedParameter, CUnusedStaticFunction, SCPPIndexLocation, SCPPIndexToken, SCPPResolvedName, SCPPTokenSymbol, SCPPUsageContext, SMacroExpansion, SPreprocessedToken
- body (51): CArrayInt64, CCPPBodyBlocksFinder, CCPPIndexContainerChildren, CCPPIndexHierarchyChildren, CCPPIndexNameChildren, CCPPIndexSuppressedChildren, CCPPIndexUsageChildren, CCPPScope, CCPPSyntaxBinaryExpression, CCPPSyntaxCallExpression, CCPPSyntaxClassSpecifier, CCPPSyntaxEnumSpecifier, CCPPSyntaxExpression, CCPPSyntaxForStatement, CCPPSyntaxFunctionDefinition, CCPPSyntaxIdExpression, CCPPSyntaxInitDeclarator, CCPPSyntaxMemberExpression, CCPPSyntaxMemberInitializer, CCPPSyntaxName, CCPPSyntaxParenthesisedExpression, CCPPSyntaxSimpleDeclaration, CCPPSyntaxTypeParameter, CCPPSyntaxUnaryExpression, CCPPToken, CClassBodies, CCloneInconsistency, CConstantResult, CEnumFactScatter, CFeatureEnvy, CFileUtil, CForwardingFunction, CIncludeHygiene, CNearDuplicate, CNeverOverriddenVirtual, CPlanReference, CPreprocessedTokens, CRedundantDeclaration, CRepeatedExpression, CRepeatedPattern, CShadowedName, CSharedPool, CSwappedArguments, CThreadRoleInspection, CUnitInspections, CUnreachableCode, CUnusedLibraryFunction, CUnusedPrivateMember, SCPPIndexEntry, SMacroPlace, SPPComment

Ring 2: 1700 classes.

- fan-in: CBaseObject, CArrayChars, CKillable, CEmbeddedObject, CObjectReader, SInt32Vec2, CObject, CWindow
- files: CArrayChars, CObjectReader, SInt32Vec2, CWindow, CImage, SFloat32Vec3, CImageCel, CObject
- pagerank: CArrayChar, CCharsBase, CMallocator, CArrayTemplatePrimitive, CArrayBlock, CKillable, CArrayTemplateBase, CBaseObject
- shared: CInspection, CCPPParser, CMapStringInt, SCPPIndexBody, CCPP65IRFrontEnd, CCPPInstantiator, CArrayChars, CIDERefactorUnit
- specificity: CArrayInt2D, CCopyPaste, CUserError, SCPPScopeUsedFunction, SCallOutcomePlace, SClassQueryField, SClassQueryMatch, SClassRelation
- adamic-adar: CInspection, CMapStringInt, SCPPIndexBody, CCPPParser, CArrayChars, CCPP65IRFrontEnd, CTextNavigation, CCPPInstantiator
- folder: CASCIIIndex, CCPP65Assembly, CCPP65DebugWriter, CCPP65IRCleanups, CCPP65IRFrontEnd, CCPP65TypeChecker, CCPP65Types, CCPP65UnitWorkspace

## CWorkspaceIndex

`HCP65-IDE/Libraries/IndexLib/WorkspaceIndex.h`; ring 1 (69):

- strong (26): CAnalysis, CArrayChars, CArrayTemplatePtr, CBuildWorkspace, CCPP65UnitWorkspace, CCPPIndex, CCPPIndexUnitChecks, CChars, CDocsSite, CHCP65Index, CHashMapString, CHashSetString, CIDECodeModel, CIncludeGraph, CIncludeHygiene, CLayerViolation, CMutex, CPPHeaderCache, CProject, CSharedMutex, CSymbolTable, CWorkerThreadJobs, CWorkspaceIndexedFiles, SArrayNaturalSize, SWorkspaceIndexJob, SWorkspacePage
- uses (21): CArrayTemplate, CBuildConfiguration, CBuildWorkspaceSolution, CCPPCompileOptions, CCPPIndexSymbol, CCPPIndexUnit, CCPPIndexedFiles, CClassQuery, CClassRelations, CConfig, CPageExamples, CParsedUnit, CReferenceResolver, CTranslationUnit, CVcxConfiguration, CWrittenNames, SPageReference, SSymbolTableEntry, SWorkspaceInclude, SWorkspaceNeed, SWorkspaceResolvers
- body (22): CArrayInt, CCPPParser, CCPPSemanticPass, CFileUtil, CHeaderFile, CHeaderIncludeCycle, CIDEEditedFiles, CIDEMarkdownPreviews, CIDENavigator, CLibrary, CPlanReference, CSourceFile, CTextFile, CVcxItem, CVcxProject, CVcxSolution, CVcxSolutionProject, CVcxSolutionProjectConfiguration, SBuildWorkspaceProject, SCPPIndexLocation, SIncludeDirective, SSolutionSettings

Ring 2: 1750 classes.

- fan-in: CConstructable, CBaseObject, Ptr, CKillable, CEmbeddedObject, CObjectReader, SInt32Vec2, CCPPSyntax
- files: Ptr, CObjectReader, SInt32Vec2, CWindow, CCPPSyntax, CImage, SFloat32Vec3, CInt32Rect
- pagerank: CArrayChar, CCharsBase, CMallocator, CArrayTemplatePrimitive, CConstructable, CArrayBlock, CKillable, CArrayTemplateBase
- shared: CBuild, CHCP65Build, CIDEBuilding, CCPP65Builder, CCPPBuild, CIDEFileRename, CIDEIncludes, CIDEScript
- specificity: CArrayInt2D, CBuildConfigurations, CCopyPaste, CUserError, CVcxProjectReference, CVcxSolutionLines, SCPPEnumFirst, SCPPIndexBaseLink
- adamic-adar: CHCP65Build, CBuild, CIDEIncludes, CIDEBuilding, CCPP65Builder, CMarkdownParser, CBuildOptionEdits, CCPPBuild
- folder: CDiskFileTexts, CMarkdownBlock, CMarkdownDocument, CMarkdownHighlighter, CMarkdownParser, CMarkdownSpans, CMermaidFlowchart, CPageDiagrams

## CIDECodeModel

`HCP65-IDE/HCP65IDE/HCP65IDE/IDECodeModel.h`; ring 1 (86):

- strong (11): CAnalysis, CArrayTemplatePtr, CConditionVariable, CIDEContent, CIDERefactorUnit, CMutex, CWorkerThreadJobs, CWorkspaceIndex, SIDEEditedFile, SIDEEditsWork, SIDETypeQuestion
- uses (25): CArrayChars, CArrayInt, CArrayTemplate, CBuildWorkspace, CCPP65UnitWorkspace, CCPPIndexSymbol, CCPPIndexUnit, CChars, CGoToItems, CMarkdownDocument, CNameMatcher, CParsedUnit, CSourceFile, CWorkspaceFileTexts, SCPPHighlight, SCPPIndexLocation, SCPPSyntaxRange, SIDECallRelation, SIDEFileRange, SIDELocation, SIDERenameTarget, SIDEScopeQuery, SIDEScopeSymbol, SIDETarget, SPageReference
- body (50): CCPPHighlighter, CFileUtil, CHashSetString, CIDEChangeSignature, CIDEContextActions, CIDEConvertEnum, CIDEConvertMacro, CIDEConvertMember, CIDEConvertPointer, CIDEDefinitions, CIDEDuplicateSearch, CIDEEncapsulateField, CIDEExtractClass, CIDEExtractMethod, CIDEFeature, CIDEFileEdits, CIDEFileRename, CIDEIncludes, CIDEIndexing, CIDEInlineFunction, CIDEInlineVariable, CIDEIntroduceTypedef, CIDEIntroduceVariable, CIDEMarks, CIDEMemberQualifier, CIDEMoveClass, CIDEMoveMembers, CIDEMoveNamespace, CIDENavigator, CIDERename, CIDERenameAssembly, CIDESafeDelete, CIDEScope, CIDESignatures, CIDETemplateInterface, CIDETemplateParameter, CMarkdownHighlighter, CMarkdownParser, CReferenceResolver, CTextFile, CVcxProject, SIDESiblingFunction, SIDEUsingFunction, SIncludeDirective, SMarkdownLinkTarget, SNameMatch, SPreprocessedToken, SProjectProperties, SUnitProblem, SWorkspaceIndexJob

Ring 2: 1738 classes.

- fan-in: CConstructable, CBaseObject, Ptr, CKillable, CEmbeddedObject, CObjectReader, CObjectWriter, SInt32Vec2
- files: Ptr, CObjectReader, CObjectWriter, SInt32Vec2, CWindow, CCPPSyntax, CImage, SFloat32Vec3
- pagerank: CArrayChar, CCharsBase, CMallocator, CArrayTemplatePrimitive, CConstructable, CArrayBlock, CKillable, CArrayTemplateBase
- shared: CBaseObject, Ptr, CConstructable, CCommandSet, CCPPSyntax, CImageCel, CIDEEditorTab, CMenuContainer
- specificity: CArrayInt2D, CCopyPaste, CDiskFileTexts, CIDERefactorUnits, CUserError, CVcxProjectReference, CVcxSolutionLines, SBuildWorkspaceProject
- adamic-adar: Ptr, CBaseObject, CConstructable, CCommandSet, CCPPSyntax, CImageCel, CMenuContainer, CIDEEditorTab
- folder: CIDEAnalysisTexts, CIDEApp, CIDEAskClaude, CIDEBlockFinder, CIDEBookmarks, CIDEBreadcrumbs, CIDEBreakpoints, CIDEBuildConfigurationsDialog

## CBuildWorkspace

`HCP65-IDE/Libraries/BuildLib/BuildWorkspace.h`; ring 1 (39):

- strong (11): CArrayChars, CArrayTemplate, CBuildCommandLine, CBuildWorkspaceSolution, CChars, CIDEContent, CRunConfiguration, CSolutionExplorer, CWorkspaceBuild, CWorkspaceIndex, SBuildWorkspaceProject
- uses (6): CArrayInt, CBuildConfiguration, CIDECodeModel, CIDERunConfigurationsDialog, CVcxSolution, CVcxSolutionProject
- body (22): CAsm65Image, CBuild, CBuildCard, CBuildConfigurations, CFileUtil, CIDEAskClaude, CIDEBuilding, CIDEConfigurations, CIDEFileRename, CIDEMoveClass, CIDENewFile, CIDEPaths, CIDEScope, CIDEScript, CIDESolutionPage, CIDESolutions, CMarkupTag, CTextFile, CVcxProject, CXMLFile, CXMLWriter, STagIterator

Ring 2: 1684 classes.

- fan-in: CConstructable, CBaseObject, Ptr, CArrayTemplatePtr, CKillable, CEmbeddedObject, CObjectReader, CObjectWriter
- files: Ptr, CObjectReader, CObjectWriter, SInt32Vec2, CWindow, CCPPSyntax, CImage, SFloat32Vec3
- pagerank: CArrayChar, CCharsBase, CMallocator, CArrayTemplatePrimitive, CConstructable, CArrayBlock, CArrayTemplatePtr, CKillable
- shared: CBaseObject, CCommandSet, CIDEFeature, CConstructable, Ptr, CIDEDebugging, CIDEEditorTab, CIDEFileTemplates
- specificity: CArrayInt2D, CCopyPaste, CUserError, CVcxFilter, CVcxProjectReference, CVcxSolutionLines, CWorkspaceBuildListener, SIDEFileEdit
- adamic-adar: CBaseObject, CIDEFeature, CConstructable, CCommandSet, Ptr, CIDEDebugging, CIDEEditorTab, CIDEFileTemplates
- folder: CBuildConfigurationOptionEdits, CBuildOptionEdit, CBuildOptionEdits, CBuildPlain, CBuildProjectOptionEdits, CCommandBuild, CGCCBuild, CHCP65Build

## CMarkdownDocument

`HCP65-IDE/Libraries/IndexLib/MarkdownDocument.h`; ring 1 (13):

- strong (8): CArrayTemplate, CChars, CIDEMarkdownPreview, CMarkdownBlock, CMarkdownParser, SIDEEditedFile, SMarkdownError, SMarkdownLinkTarget
- uses (1): CIDECodeModel
- body (4): CIDEMarkdownPreviews, CIDEScript, CPageDiagrams, SMarkdownRun

Ring 2: 1573 classes.

- fan-in: CConstructable, CBaseObject, Ptr, CArrayChars, CArrayTemplatePtr, CKillable, CEmbeddedObject, CObjectReader
- files: Ptr, CArrayChars, CObjectReader, SInt32Vec2, CFileUtil, CWindow, CArrayInt, CCPPSyntax
- pagerank: CArrayChar, CCharsBase, CArrayTemplatePrimitive, CConstructable, CArrayBlock, CArrayTemplatePtr, CKillable, CArrayTemplateBase
- shared: CArrayChars, CMermaidFlowchart, CTextFile, CBaseObject, CFileUtil, CIDEContent, CIDEEditorTab, CIDEFeature
- specificity: CCopyPaste, CUserError, SIDEScriptVariables, SMarkdownDelimiter, SMarkdownLine, SVcxSolutionRow, SMermaidNode, CMermaidFlowchart
- adamic-adar: CArrayChars, CMermaidFlowchart, CTextFile, CFileUtil, CIDEContent, CBaseObject, CIDEEditorTab, CIDEFeature
- folder: CClassQuery, CClassRelations, CDocsSite, CIncludeGraph, CMarkdownHighlighter, CMarkdownSpans, CMermaidFlowchart, CPageExamples

## CW65C816

`CommonLibraries/Libraries/MicroprocessorLib/W65C816.h`; ring 1 (12):

- strong (4): CW65C816Chip, CW65C816Meta, CW65C816Pins, CW65CCore
- uses (5): CFastW65C816, CTimeline, CW65BusCycle, CW65DataOperation, CW65Instruction
- body (3): CAsmW65C816Lockstep, CW65C816InstructionFactory, CW65C816View

Ring 2: 189 classes.

- fan-in: CChars, CConstructable, CBaseObject, Ptr, CArrayTemplatePtr, CKillable, CMarkupTag, CXMLWriter
- files: CChars, Ptr, CMarkupTag, CXMLWriter, CArrayTemplatePtr, CBaseObject, CUnknown, CLogicPort
- pagerank: CChars, CConstructable, CArrayTemplatePtr, CKillable, CBaseObject, Ptr, CUnknown, CMarkupTag
- shared: CChars, CW65C02, CW65CMeta, CAsm65Memory, CCircuitComponent, CConstructable, CIntegratedCircuit, CSubcircuitSimulation
- specificity: CW65BCDResult, STimelineData, CW65COPVector, CW65C02, CW65InstructionCycles, CW65CMeta, CW65AbortVector, CW65BRKVector
- adamic-adar: CChars, CW65CMeta, CW65C02, CAsm65Memory, CW65InstructionCycles, STraceValue, CConstructable, CW65CPins
- folder: C65C64, C65C64Chip, C65C64Meta, C65C64Pins, CAdder, CAnalogComparator, CAnalogComparatorInPort, CAnalogInPort
