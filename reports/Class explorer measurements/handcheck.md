# Class explorer: the hand check (ClassExplorerPlan.txt 0d)

For each class: its ring 1 by its strongest link (strong: base, overrides, value, pointer, contains; uses: its member functions' declarations; body: its member functions' bodies only), then the best 12 of its ring 2 by importance: Adamic-Adar, each path weighted by its two links' strengths (strong 1, uses 0.5, body 0.25), a hub (50 or more classes link to it) counting 50 / its fan-in, and the everyday types (geometric, collections, CChars, Ptr) counting 0.1, as a pick and on the way to one.  Mark the ring 2 classes you would want to see around it.

## CSpriteMap

`CommonLibraries/Libraries/SupportLib/SpriteMap.h`; ring 1 (24):

- strong (19): CArray, CArrayTemplate, CBaseMap, CBaseObject, CBlockMap, CCircuitCanvasDraw, CCircuitPainter, CConstructable, CEmbeddedObject, CHashMapTemplate, CImage, CImageBlitter, CImageCel, CImageCelBlitterCache, CLabel, CMapFontDraw, CTextAreaLayout, Ptr, SSprite
- uses (3): CInt32Rect, CObjectReader, CObjectWriter
- body (2): CComponentView, CSubImage

Ring 2: 1408 classes.

| Class | Importance | What contributed |
|---|---|---|
| CGeometryMap | 1.85 | CBaseMap 0.38; CMapFontDraw 0.38; CCircuitCanvasDraw 0.30; 14 more 0.79 |
| CObject | 1.50 | CBaseMap 0.38; CImageCelBlitterCache 0.33; CImageBlitter 0.28; 7 more 0.50 |
| CTileMap | 1.24 | CBlockMap 0.42; CBaseMap 0.38; CImageCelBlitterCache 0.17; 10 more 0.28 |
| CMaps | 1.19 | CBaseMap 0.38; CImageCelBlitterCache 0.33; CLabel 0.19; 10 more 0.29 |
| CTileLayerCel | 0.92 | CImageCelBlitterCache 0.33; CImageBlitter 0.28; CImage 0.10; 12 more 0.21 |
| CComponentSpriteCache | 0.78 | CCircuitCanvasDraw 0.30; CCircuitPainter 0.27; CImage 0.10; 10 more 0.12 |
| CCircuitGrid | 0.68 | CCircuitCanvasDraw 0.30; CCircuitPainter 0.13; CImage 0.10; 10 more 0.15 |
| CImageBlitterDestination | 0.62 | CImageCelBlitterCache 0.33; CImageBlitter 0.28 |
| CLogicimComponentChooser | 0.61 | CCircuitCanvasDraw 0.30; CLabel 0.19; CComponentView 0.05; 7 more 0.08 |
| CGlyph | 0.61 | CMapFontDraw 0.19; CTextAreaLayout 0.07; CCircuitPainter 0.07; 11 more 0.28 |
| CCircuitViewport | 0.59 | CCircuitCanvasDraw 0.30; CCircuitPainter 0.27; CComponentView 0.03 |
| CTextAreaTiles | 0.55 | CTextAreaLayout 0.28; CMapFontDraw 0.19; CEmbeddedObject 0.03; 6 more 0.04 |

## CImage

`CommonLibraries/Libraries/SupportLib/Image.h`; ring 1 (127):

- strong (46): CBaseObject, CBoardSceneDraw, CCanvas, CChannels, CCircuitCanvasDraw, CCircuitGrid, CComponentSpriteCache, CComponentSpritePage, CConstructable, CEmbeddedObject, CEmulatorScreenDraw, CFont, CGeometryMap, CImageAccessor, CImageAccessorCreator, CImageBlitter, CImageCel, CImageCelBlitterCache, CImageCelMask, CImageCelsSource, CImageCombiner, CImageCopier, CImageDivider, CImageDraw, CImageFiller, CImageModifierStack, CImageSource, CKillable, CMaps, CMaterialImage, CMeshBake, CObject, CSceneCanvasDraw, CSceneFileLoad, CSceneFileSave, CSpriteMap, CTileGridImageSource, CTileLayerCel, CVulkanCanvasPainter, CWinHCP65Canvas, CWinHCP65WindowFactory, CWinRefCanvas, Ptr, SImageChangingDesc, SUInt32Vec2, SWinRefDrawnSource
- uses (63): CArrayInt, CArraySize, CArrayTemplate, CBaseMap, CButtonImages, CChannel, CChars, CCircuitPainter, CColourFormatHelper, CGlyph, CGlyphRasteriser, CIDEIcons, CIDEScript, CImageAccessorByte, CImageBlitterContext, CImageCelGroup, CImageCelMaskTransparent, CImageCelSource, CImageCelSourceBorders, CImageCelSourceGrid, CImageCelSourceRectangles, CImageCelSourceSingle, CImageCelSourceSubImages, CImageCelTransparent, CImageChannelAdd, CImageChannelRename, CImageChannelsSource, CImageColourConverter, CImageGreyToRGB, CImageHeightToBumpUVs, CImageHeightToNormals, CImageModifier, CImageModifierDrawBox, CImageR3G3B2A, CImageRGBToGrey, CImageRecolour, CImageResampleChannel, CImageResampler, CImageSourceMemory, CJewelImageGenerator, CNativeCanvas, CObjectReader, CPixelOpacityChannel, CPixelOpacityMask, CPixelOpacityMaskTransparentColour, CPixelOpacityTransparentColour, CScrollBarImages, CTileLayer, CTileLayerBoolean, CTileMap, CTileMapGenerator, CTrueTypeFontFactory, CTrueTypeGlyphRasteriser, CTrueTypeRasteriser, CVulkanCanvas, CVulkanRefWindow, CWinGDICanvas, CWinRefWindow, CWinRefWindowFactory, CX11Canvas, SChannel, SSizeVec2, SSmartSource
- body (18): CArrayTemplatePtr, CCelCanvasDraw, CChannelsAccessor, CChannelsAccessorCreator, CFontColours, CFontFactory, CFontFamily, CLogicimWindowContent, CObjectConverterImage, CRaster65Mesh, CRichView, CRoundedBoxCanvasDraw, CRoundedCornerCanvasDraw, CSNESControllerDraw, CTextureLevels, CVulkanWinGDIWindow, CVulkanX11Window, CWindow

Ring 2: 2182 classes.

| Class | Importance | What contributed |
|---|---|---|
| CObjectWriter | 4.94 | CImageModifierStack 0.21; CComponentSpritePage 0.20; CImageSource 0.19; 44 more 4.34 |
| SImageColour | 2.64 | CImageDivider 0.30; CImageDraw 0.30; CPixelOpacityTransparentColour 0.23; 16 more 1.81 |
| CCanvasDraw | 1.77 | CEmulatorScreenDraw 0.36; CCircuitCanvasDraw 0.30; CBoardSceneDraw 0.27; 13 more 0.84 |
| CImageCanvasDraw | 1.43 | CEmulatorScreenDraw 0.36; CBoardSceneDraw 0.27; CSceneCanvasDraw 0.26; 12 more 0.54 |
| CLabel | 1.40 | CMaps 0.32; CSpriteMap 0.31; CSceneCanvasDraw 0.26; 11 more 0.51 |
| CNativeWindowFactory | 1.34 | CWinHCP65WindowFactory 0.31; CWinRefCanvas 0.18; CWinRefWindowFactory 0.16; 12 more 0.69 |
| CWindowTheme | 1.28 | CFont 0.21; CScrollBarImages 0.18; CButtonImages 0.17; 14 more 0.72 |
| CImageBlitterDestination | 1.19 | CImageCelBlitterCache 0.33; CWinHCP65WindowFactory 0.31; CImageBlitter 0.28; 2 more 0.26 |
| CMaterial | 1.18 | CMaterialImage 0.39; CSceneFileSave 0.31; CSceneFileLoad 0.30; 6 more 0.18 |
| CUnknown | 1.18 | CImageCopier 0.31; CImageAccessor 0.28; CImageChannelsSource 0.24; 7 more 0.35 |
| CMeshEditor | 1.13 | CSceneFileSave 0.31; CSceneFileLoad 0.30; CBoardSceneDraw 0.27; 9 more 0.25 |
| CNativeWindow | 1.10 | CVulkanRefWindow 0.24; CWinRefWindow 0.18; CWinHCP65WindowFactory 0.15; 11 more 0.53 |

## CTrueTypeFont

`CommonLibraries/Libraries/SupportLib/TrueTypeFont.h`; ring 1 (16):

- strong (5): CDiagramFonts, CTrueTypeFace, CTrueTypeFontFactory, CTrueTypeRasteriser, CTrueTypeVariations
- uses (8): CArrayTemplate, CChars, CTrueTypeOutline, SFixed, STrueTypeAxis, STrueTypeComponent, STrueTypeGlyphMetrics, STrueTypePhantoms
- body (3): CLogicimWindowContent, CNaiveFile, STrueTypePoint

Ring 2: 1585 classes.

| Class | Importance | What contributed |
|---|---|---|
| CCoverageRasteriser | 0.56 | CTrueTypeRasteriser 0.37; SFixed 0.19 |
| CTrueTypeGlyphRasteriser | 0.53 | CTrueTypeFace 0.43; CTrueTypeRasteriser 0.09 |
| CFontFamily | 0.52 | CTrueTypeFace 0.43; CTrueTypeFontFactory 0.09; CArrayTemplate (everyday) 0.00; 1 more 0.00 |
| CEmbeddedObject | 0.49 | CTrueTypeFace 0.43; CLogicimWindowContent 0.05; CArrayTemplate (everyday) 0.00; 1 more 0.00 |
| CObject | 0.49 | CTrueTypeFace 0.43; CLogicimWindowContent 0.05; CArrayTemplate (everyday) 0.00 |
| CBaseObject | 0.49 | CTrueTypeFace 0.43; CLogicimWindowContent 0.05; CArrayTemplate (everyday) 0.00; 1 more 0.00 |
| CConstructable | 0.49 | CTrueTypeFace 0.43; CLogicimWindowContent 0.05 |
| CDiagramLayout | 0.46 | CDiagramFonts 0.46; CArrayTemplate (everyday) 0.00 |
| STrueTypeItemVariationStore | 0.46 | CTrueTypeVariations 0.46; CArrayTemplate (everyday) 0.00 |
| CPageDiagrams | 0.46 | CDiagramFonts 0.46; CChars (everyday) 0.00 |
| STrueTypeNamedInstance | 0.46 | CTrueTypeVariations 0.46 |
| CImage | 0.37 | CTrueTypeRasteriser 0.18; CTrueTypeFontFactory 0.17; CLogicimWindowContent 0.01; 2 more 0.00 |

## CGraphLayout

`CommonLibraries/Libraries/SupportLib/GraphLayout.h`; ring 1 (9):

- strong (7): CArrayInt, CArrayTemplate, CRichFlowchart, SGraphLayoutEdge, SGraphLayoutNode, SGraphLayoutSegment, SInt32Vec2
- uses (0): (none)
- body (2): CDiagramLayout, CSculptNodes

Ring 2: 841 classes.

| Class | Importance | What contributed |
|---|---|---|
| CBaseObject | 0.40 | CRichFlowchart 0.32; CSculptNodes 0.07; SInt32Vec2 (everyday) 0.00; 1 more 0.00 |
| CConstructable | 0.39 | CRichFlowchart 0.32; CSculptNodes 0.07 |
| CContainer | 0.35 | CRichFlowchart 0.32; CSculptNodes 0.02; SInt32Vec2 (everyday) 0.00 |
| CWindowTheme | 0.34 | CRichFlowchart 0.32; CSculptNodes 0.02 |
| CRichFlowchartDraw | 0.33 | CRichFlowchart 0.32; SInt32Vec2 (everyday) 0.00; CArrayInt (everyday) 0.00; 1 more 0.00 |
| CComponent | 0.33 | CRichFlowchart 0.32; SInt32Vec2 (everyday) 0.00; CArrayTemplate (everyday) 0.00 |
| CCanvas | 0.33 | CRichFlowchart 0.32; SInt32Vec2 (everyday) 0.00 |
| CFontFamily | 0.32 | CRichFlowchart 0.32; CArrayTemplate (everyday) 0.00 |
| CEmbeddedObject | 0.32 | CRichFlowchart 0.32; CArrayTemplate (everyday) 0.00 |
| CWindow | 0.18 | CRichFlowchart 0.16; CSculptNodes 0.02; SInt32Vec2 (everyday) 0.00; 1 more 0.00 |
| CGridContainer | 0.17 | CRichFlowchart 0.16; CArrayInt (everyday) 0.00; SInt32Vec2 (everyday) 0.00; 1 more 0.00 |
| CObjectReader | 0.16 | CRichFlowchart 0.16 |

## CRichFlowchart

`CommonLibraries/Libraries/WindowLib/RichFlowchart.h`; ring 1 (22):

- strong (12): CArrayInt, CBaseObject, CCanvas, CComponent, CConstructable, CContainer, CEmbeddedObject, CFontFamily, CGraphLayout, CRichFlowchartDraw, CWindowTheme, Ptr
- uses (5): CGridContainer, CObjectReader, CObjectWriter, CWindow, SInt32Vec2
- body (5): CArrayTemplate, CChars, CRichView, CTextArea, SRichFlowchartBox

Ring 2: 2131 classes.

| Class | Importance | What contributed |
|---|---|---|
| CCodeEditor | 0.83 | CContainer 0.28; CFontFamily 0.13; CCanvas 0.13; 13 more 0.29 |
| CTreeTable | 0.72 | CContainer 0.28; CWindowTheme 0.14; CCanvas 0.13; 11 more 0.18 |
| CTable | 0.72 | CContainer 0.28; CWindowTheme 0.14; CCanvas 0.13; 10 more 0.18 |
| CNodeEditor | 0.67 | CContainer 0.28; CWindowTheme 0.14; CCanvas 0.13; 7 more 0.12 |
| CTreeContainer | 0.62 | CContainer 0.28; CWindowTheme 0.14; CComponent 0.08; 12 more 0.12 |
| CDiffView | 0.61 | CFontFamily 0.13; CCanvas 0.13; CGridContainer 0.09; 13 more 0.25 |
| CScrollPane | 0.59 | CContainer 0.28; CComponent 0.08; CWindowTheme 0.07; 9 more 0.16 |
| CTreeRow | 0.59 | CContainer 0.28; CCanvas 0.13; CComponent 0.08; 9 more 0.09 |
| CAutoHideFlyout | 0.58 | CContainer 0.28; CCanvas 0.13; CComponent 0.08; 8 more 0.09 |
| CAutoHideStrip | 0.58 | CContainer 0.28; CCanvas 0.13; CComponent 0.08; 8 more 0.09 |
| CAutoHideTab | 0.58 | CContainer 0.28; CCanvas 0.13; CComponent 0.08; 8 more 0.09 |
| CDockArea | 0.58 | CContainer 0.28; CCanvas 0.13; CComponent 0.08; 8 more 0.09 |

## CTextArea

`CommonLibraries/Libraries/WindowLib/TextArea.h`; ring 1 (109):

- strong (41): CArrayTemplate, CBaseObject, CCanvas, CCodeEditor, CComponent, CComponentEvent, CComponentValueEvent, CConstructable, CEmbeddedObject, CGeometryMap, CIDEBuildPane, CIDEClaudePane, CIDEDebugView, CIDEEditorTab, CIDEMarkdownPreview, CIDENewProjectDialog, CIDEOutputMenu, CIDEStickyLines, CInfoPopup, CLineZone, CMaps, CPasteHistoryDialog, CRevealingUndo, CRevealingUndoHost, CTextAreaBands, CTextAreaLayout, CTextAreaOccurrences, CTextAreaShapes, CTextBackgrounds, CTextDocument, CTextDoubleClickPresser, CTextEditing, CTextEditingInput, CTextEditingView, CTextEnterPresser, CTextLinkPresser, CTextUndoPresser, Ptr, SRichViewArea, STextRange, STextUndoChange
- uses (33): CArrayChars, CChars, CCodePreview, CFindInFilesSearcher, CFont, CFontColours, CFontFamily, CIDEBreakpoints, CIDECaretUsages, CIDECompletion, CIDEDocuments, CIDEEdit, CIDEFileEdits, CIDEFindInFiles, CIDEMessageOutput, CIDENavigator, CIDEScript, CIDETextEdits, CIDETodo, CInt32Rect, CObjectReader, CObjectWriter, CRichView, CTextDocumentListener, CTextSelectionRanges, CWindow, CWindowTheme, SInt32Vec2, STextAreaBackground, STextLayoutGap, STextOccurrenceRange, STextStyle, STextStyleOverride
- body (35): CDiffView, CIDEAskClaude, CIDEChangeSignature, CIDEContextActions, CIDEConvertMacro, CIDEDebugWindows, CIDEDuplicates, CIDEExtractMethod, CIDEFileLines, CIDEFileRename, CIDEFileTemplatesPage, CIDEFind, CIDEFindBar, CIDEFindWindow, CIDEFindingFixes, CIDEGitStatus, CIDEIntroduceTypedef, CIDEIntroduceVariable, CIDELightTyper, CIDELinkInfo, CIDEMarks, CIDENavigationHistory, CIDEParameterInfo, CIDEQuickDocumentation, CIDEReformat, CIDERename, CIDESafeDelete, CIDESettings, CIDESignatures, CIDETemplateInterface, CIDETemplateParameter, CMapsCanvasDraw, CRichFlowchart, STextBox, STextLayoutLine

Ring 2: 2117 classes.

| Class | Importance | What contributed |
|---|---|---|
| CIDEContent | 4.90 | CIDEMarkdownPreview 0.27; CIDECaretUsages 0.22; CIDEOutputMenu 0.19; 53 more 4.22 |
| CIDEFeature | 4.36 | CIDEOutputMenu 0.38; CIDEStickyLines 0.34; CIDECaretUsages 0.22; 46 more 3.42 |
| CTextField | 3.56 | CTextEditingView 0.56; CTextDocument 0.36; CTextEditing 0.35; 31 more 2.29 |
| CObject | 3.50 | CIDEDebugView 0.33; CInfoPopup 0.32; CIDEClaudePane 0.32; 16 more 2.53 |
| CScrollPane | 3.27 | CComponentValueEvent 0.43; CIDEDebugView 0.33; CIDEClaudePane 0.32; 25 more 2.19 |
| CGridContainer | 2.99 | CIDEStickyLines 0.34; CLineZone 0.33; CIDEDebugView 0.33; 24 more 1.98 |
| CLabel | 2.87 | CLineZone 0.33; CIDEClaudePane 0.32; CMaps 0.32; 27 more 1.90 |
| CMenuContainer | 2.24 | CIDEOutputMenu 0.38; CComponentEvent 0.27; CIDEEdit 0.17; 35 more 1.41 |
| CLogicimWindowContent | 2.08 | CRevealingUndo 0.62; CRevealingUndoHost 0.62; CPasteHistoryDialog 0.30; 16 more 0.53 |
| CCommandSet | 1.98 | CIDEOutputMenu 0.38; CIDEMarkdownPreview 0.27; CIDEEdit 0.09; 35 more 1.24 |
| CDialog | 1.85 | CPasteHistoryDialog 0.30; CIDENewProjectDialog 0.29; CIDEBreakpoints 0.15; 23 more 1.12 |
| CButton | 1.83 | CLineZone 0.33; CIDEClaudePane 0.32; CIDENewProjectDialog 0.29; 18 more 0.89 |

## CCPPIndex

`CommonLibraries/Libraries/CppCompilerLib/CPPIndex.h`; ring 1 (123):

- strong (36): CAnalysis, CArrayTemplate, CArrayTemplatePtr, CBaseKnowsDerived, CBodyInspection, CCPPIndexBodies, CCPPIndexSymbol, CCallOutcomes, CClassQuery, CClassRelations, CConstantParameter, CDataClump, CDeadOption, CHashMapLongTemplate, CHashSetString, CHelperBypassed, CInconsistentDeclarationParameterName, CLifecycleInspection, CLookupDowncast, CNameVariantPair, CNearDuplicates, COptionalCollaborator, CStaleCommentName, CSymbolInspection, CThreadModel, CUnusedEnumerator, CUnusedField, CUnusedResult, CValueTests, CVirtualNearMiss, CWorkspaceIndex, SCPPIndexBaseLink, SCPPIndexFinding, SCPPIndexSuppression, SCPPIndexThreadMark, SCPPIndexVirtual
- uses (36): CArrayInt, CCPPIndexUnit, CCPPIndexUnitChecks, CCPPIndexedFiles, CCPPSemanticPass, CCPPSymbol, CCPPSymbolKey, CCPPSyntax, CCPPSyntaxDeclarator, CCPPSyntaxLinkageSpecification, CCPPSyntaxTree, CCPPTokeniser, CChars, CClassFields, CDeadCluster, CFacilityCopy, CHiddenArgumentMember, CLockConsistency, CLongParameterList, CSingleImplementation, CSourceFile, CSourceLines, CSymbolTable, CTemplateOneInstantiation, CUnguardedParameter, CUnusedFunction, CUnusedLocal, CUnusedParameter, CUnusedStaticFunction, SCPPIndexLocation, SCPPIndexToken, SCPPResolvedName, SCPPTokenSymbol, SCPPUsageContext, SMacroExpansion, SPreprocessedToken
- body (51): CArrayInt64, CCPPBodyBlocksFinder, CCPPIndexContainerChildren, CCPPIndexHierarchyChildren, CCPPIndexNameChildren, CCPPIndexSuppressedChildren, CCPPIndexUsageChildren, CCPPScope, CCPPSyntaxBinaryExpression, CCPPSyntaxCallExpression, CCPPSyntaxClassSpecifier, CCPPSyntaxEnumSpecifier, CCPPSyntaxExpression, CCPPSyntaxForStatement, CCPPSyntaxFunctionDefinition, CCPPSyntaxIdExpression, CCPPSyntaxInitDeclarator, CCPPSyntaxMemberExpression, CCPPSyntaxMemberInitializer, CCPPSyntaxName, CCPPSyntaxParenthesisedExpression, CCPPSyntaxSimpleDeclaration, CCPPSyntaxTypeParameter, CCPPSyntaxUnaryExpression, CCPPToken, CClassBodies, CCloneInconsistency, CConstantResult, CEnumFactScatter, CFeatureEnvy, CFileUtil, CForwardingFunction, CIncludeHygiene, CNearDuplicate, CNeverOverriddenVirtual, CPlanReference, CPreprocessedTokens, CRedundantDeclaration, CRepeatedExpression, CRepeatedPattern, CShadowedName, CSharedPool, CSwappedArguments, CThreadRoleInspection, CUnitInspections, CUnreachableCode, CUnusedLibraryFunction, CUnusedPrivateMember, SCPPIndexEntry, SMacroPlace, SPPComment

Ring 2: 1700 classes.

| Class | Importance | What contributed |
|---|---|---|
| CInspection | 12.53 | CNameVariantPair 0.51; CStaleCommentName 0.51; CVirtualNearMiss 0.51; 49 more 10.99 |
| SCPPIndexBody | 3.32 | CBodyInspection 0.46; COptionalCollaborator 0.38; CCPPIndexBodies 0.26; 25 more 2.23 |
| CCPPParser | 1.08 | CCPPTokeniser 0.12; CCPPSymbol 0.07; CSourceFile 0.06; 30 more 0.83 |
| SCPPIndexStatement | 1.07 | CNearDuplicates 0.18; CCallOutcomes 0.18; CHiddenArgumentMember 0.10; 10 more 0.61 |
| CCPPSyntaxChildVisitor | 0.97 | CCPPIndexSuppressedChildren 0.23; CCPPIndexContainerChildren 0.18; CCPPIndexNameChildren 0.16; 4 more 0.40 |
| SClassBodies | 0.96 | CLifecycleInspection 0.38; CCPPIndexBodies 0.26; CCPPIndexSymbol 0.18; 4 more 0.14 |
| CLocalFlow | 0.93 | CCPPIndexUnit 0.16; CCPPSemanticPass 0.14; SCPPResolvedName 0.13; 17 more 0.50 |
| CTextNavigation | 0.92 | CLookupDowncast 0.11; CUnusedField 0.11; CDeadOption 0.10; 13 more 0.61 |
| CByValueParameter | 0.88 | CBodyInspection 0.46; CClassFields 0.24; CSymbolInspection 0.09; 4 more 0.10 |
| CIDERefactorUnit | 0.81 | CCPPSemanticPass 0.14; CSourceFile 0.13; SCPPResolvedName 0.06; 17 more 0.48 |
| CMemberNotInitialised | 0.77 | CLifecycleInspection 0.38; CClassFields 0.24; CCPPIndexSymbol 0.09; 4 more 0.06 |
| CCPPSyntaxFields | 0.76 | CCPPSyntaxLinkageSpecification 0.10; CCPPSyntaxDeclarator 0.06; CCPPSyntaxParenthesisedExpression 0.06; 15 more 0.54 |

## CWorkspaceIndex

`HCP65-IDE/Libraries/IndexLib/WorkspaceIndex.h`; ring 1 (69):

- strong (26): CAnalysis, CArrayChars, CArrayTemplatePtr, CBuildWorkspace, CCPP65UnitWorkspace, CCPPIndex, CCPPIndexUnitChecks, CChars, CDocsSite, CHCP65Index, CHashMapString, CHashSetString, CIDECodeModel, CIncludeGraph, CIncludeHygiene, CLayerViolation, CMutex, CPPHeaderCache, CProject, CSharedMutex, CSymbolTable, CWorkerThreadJobs, CWorkspaceIndexedFiles, SArrayNaturalSize, SWorkspaceIndexJob, SWorkspacePage
- uses (21): CArrayTemplate, CBuildConfiguration, CBuildWorkspaceSolution, CCPPCompileOptions, CCPPIndexSymbol, CCPPIndexUnit, CCPPIndexedFiles, CClassQuery, CClassRelations, CConfig, CPageExamples, CParsedUnit, CReferenceResolver, CTranslationUnit, CVcxConfiguration, CWrittenNames, SPageReference, SSymbolTableEntry, SWorkspaceInclude, SWorkspaceNeed, SWorkspaceResolvers
- body (22): CArrayInt, CCPPParser, CCPPSemanticPass, CFileUtil, CHeaderFile, CHeaderIncludeCycle, CIDEEditedFiles, CIDEMarkdownPreviews, CIDENavigator, CLibrary, CPlanReference, CSourceFile, CTextFile, CVcxItem, CVcxProject, CVcxSolution, CVcxSolutionProject, CVcxSolutionProjectConfiguration, SBuildWorkspaceProject, SCPPIndexLocation, SIncludeDirective, SSolutionSettings

Ring 2: 1750 classes.

| Class | Importance | What contributed |
|---|---|---|
| CHeaderFileMap | 1.40 | CSharedMutex 0.91; CProject 0.33; CHeaderFile 0.11; 1 more 0.04 |
| CIRImports | 1.22 | CSharedMutex 0.91; CMutex 0.31; CArrayChars (everyday) 0.00; 2 more 0.00 |
| CCPPUnitSchedule | 1.17 | CCPP65UnitWorkspace 0.43; CProject 0.33; CMutex 0.31; 5 more 0.10 |
| CInspection | 1.14 | CLayerViolation 0.43; CIncludeHygiene 0.37; CPlanReference 0.12; 2 more 0.21 |
| CCPP65Builder | 0.91 | CPPHeaderCache 0.39; CProject 0.33; CCPPCompileOptions 0.09; 7 more 0.09 |
| CCPPUnitCompiler | 0.84 | CCPP65UnitWorkspace 0.43; CProject 0.33; CCPPParser 0.05; 1 more 0.02 |
| CUnitInspections | 0.84 | CCPPIndexUnitChecks 0.48; CCPPIndexedFiles 0.11; CCPPIndexUnit 0.08; 5 more 0.16 |
| CConditionVariable | 0.83 | CWorkerThreadJobs 0.46; CIDECodeModel 0.22; CMutex 0.15 |
| CCPPPreprocessor | 0.79 | CPPHeaderCache 0.39; CConfig 0.10; CTranslationUnit 0.09; 5 more 0.20 |
| CWorkerThreadPool | 0.76 | CWorkerThreadJobs 0.46; CMutex 0.31; CArrayTemplate (everyday) 0.00 |
| CMarkdownParser | 0.75 | CDocsSite 0.42; CReferenceResolver 0.19; SPageReference 0.06; 7 more 0.09 |
| CIDEContent | 0.74 | CBuildWorkspace 0.27; CIDECodeModel 0.22; CIDEEditedFiles 0.09; 4 more 0.15 |

## CIDECodeModel

`HCP65-IDE/HCP65IDE/HCP65IDE/IDECodeModel.h`; ring 1 (86):

- strong (11): CAnalysis, CArrayTemplatePtr, CConditionVariable, CIDEContent, CIDERefactorUnit, CMutex, CWorkerThreadJobs, CWorkspaceIndex, SIDEEditedFile, SIDEEditsWork, SIDETypeQuestion
- uses (25): CArrayChars, CArrayInt, CArrayTemplate, CBuildWorkspace, CCPP65UnitWorkspace, CCPPIndexSymbol, CCPPIndexUnit, CChars, CGoToItems, CMarkdownDocument, CNameMatcher, CParsedUnit, CSourceFile, CWorkspaceFileTexts, SCPPHighlight, SCPPIndexLocation, SCPPSyntaxRange, SIDECallRelation, SIDEFileRange, SIDELocation, SIDERenameTarget, SIDEScopeQuery, SIDEScopeSymbol, SIDETarget, SPageReference
- body (50): CCPPHighlighter, CFileUtil, CHashSetString, CIDEChangeSignature, CIDEContextActions, CIDEConvertEnum, CIDEConvertMacro, CIDEConvertMember, CIDEConvertPointer, CIDEDefinitions, CIDEDuplicateSearch, CIDEEncapsulateField, CIDEExtractClass, CIDEExtractMethod, CIDEFeature, CIDEFileEdits, CIDEFileRename, CIDEIncludes, CIDEIndexing, CIDEInlineFunction, CIDEInlineVariable, CIDEIntroduceTypedef, CIDEIntroduceVariable, CIDEMarks, CIDEMemberQualifier, CIDEMoveClass, CIDEMoveMembers, CIDEMoveNamespace, CIDENavigator, CIDERename, CIDERenameAssembly, CIDESafeDelete, CIDEScope, CIDESignatures, CIDETemplateInterface, CIDETemplateParameter, CMarkdownHighlighter, CMarkdownParser, CReferenceResolver, CTextFile, CVcxProject, SIDESiblingFunction, SIDEUsingFunction, SIncludeDirective, SMarkdownLinkTarget, SNameMatch, SPreprocessedToken, SProjectProperties, SUnitProblem, SWorkspaceIndexJob

Ring 2: 1738 classes.

| Class | Importance | What contributed |
|---|---|---|
| CConstructable | 2.19 | CIDEIndexing 0.09; CIDERenameAssembly 0.09; CIDEContent 0.08; 28 more 1.92 |
| CBaseObject | 2.10 | CIDEIndexing 0.09; CIDEContent 0.08; CIDEContextActions 0.08; 30 more 1.84 |
| CWorkerThreadPool | 1.18 | CWorkerThreadJobs 0.46; CConditionVariable 0.42; CMutex 0.31; 1 more 0.00 |
| CDialog | 1.17 | CIDEConvertMacro 0.07; CIDEConvertEnum 0.07; CIDEIntroduceTypedef 0.07; 15 more 0.95 |
| CIDEExpressionTyper | 1.09 | SIDETypeQuestion 0.91; CIDEContent 0.08; CIDERefactorUnit 0.06; 2 more 0.03 |
| CMenuContainer | 1.07 | CIDEContent 0.08; CIDEContextActions 0.08; CIDENavigator 0.07; 24 more 0.84 |
| CCommandSet | 0.97 | CIDEContent 0.08; CIDEContextActions 0.04; CIDEMemberQualifier 0.04; 26 more 0.81 |
| CCPPUnitSchedule | 0.95 | CConditionVariable 0.42; CMutex 0.31; CCPP65UnitWorkspace 0.22; 4 more 0.01 |
| CIDERefactorUnits | 0.84 | CIDERefactorUnit 0.23; CIDEContent 0.08; CIDEDefinitions 0.08; 9 more 0.44 |
| CCPPSyntax | 0.82 | CIDERefactorUnit 0.12; CIDEContextActions 0.04; CCPPHighlighter 0.04; 25 more 0.63 |
| SIDECaretContext | 0.78 | CIDEContextActions 0.04; CIDEMemberQualifier 0.04; CIDEDefinitions 0.04; 21 more 0.66 |
| CIDEEditorTab | 0.73 | SCPPHighlight 0.21; CIDEMarks 0.08; SCPPSyntaxRange 0.07; 24 more 0.38 |

## CBuildWorkspace

`HCP65-IDE/Libraries/BuildLib/BuildWorkspace.h`; ring 1 (39):

- strong (11): CArrayChars, CArrayTemplate, CBuildCommandLine, CBuildWorkspaceSolution, CChars, CIDEContent, CRunConfiguration, CSolutionExplorer, CWorkspaceBuild, CWorkspaceIndex, SBuildWorkspaceProject
- uses (6): CArrayInt, CBuildConfiguration, CIDECodeModel, CIDERunConfigurationsDialog, CVcxSolution, CVcxSolutionProject
- body (22): CAsm65Image, CBuild, CBuildCard, CBuildConfigurations, CFileUtil, CIDEAskClaude, CIDEBuilding, CIDEConfigurations, CIDEFileRename, CIDEMoveClass, CIDENewFile, CIDEPaths, CIDEScope, CIDEScript, CIDESolutionPage, CIDESolutions, CMarkupTag, CTextFile, CVcxProject, CXMLFile, CXMLWriter, STagIterator

Ring 2: 1684 classes.

| Class | Importance | What contributed |
|---|---|---|
| CBaseObject | 1.27 | CSolutionExplorer 0.28; CIDERunConfigurationsDialog 0.15; CIDEPaths 0.11; 12 more 0.73 |
| CConstructable | 1.27 | CSolutionExplorer 0.28; CIDERunConfigurationsDialog 0.15; CIDEPaths 0.11; 10 more 0.73 |
| CWorkspaceBuildListener | 0.96 | CWorkspaceBuild 0.46; CBuildCommandLine 0.37; CBuildConfiguration 0.07; 2 more 0.07 |
| CIDEFeature | 0.80 | CIDEPaths 0.11; CIDEConfigurations 0.09; CIDEContent 0.08; 12 more 0.51 |
| CSolutionBuild | 0.70 | CWorkspaceBuild 0.46; CBuild 0.09; CVcxSolution 0.08; 4 more 0.08 |
| CIDEDebugging | 0.60 | CRunConfiguration 0.18; CBuildWorkspaceSolution 0.18; CIDEContent 0.08; 9 more 0.15 |
| CEmbeddedObject | 0.59 | CSolutionExplorer 0.28; CIDERunConfigurationsDialog 0.15; CIDEContent 0.08; 3 more 0.08 |
| CDialog | 0.52 | CIDERunConfigurationsDialog 0.15; CIDESolutionPage 0.08; CIDEFileRename 0.07; 6 more 0.22 |
| CObject | 0.51 | CSolutionExplorer 0.28; CIDERunConfigurationsDialog 0.15; CIDEContent 0.08; 1 more 0.00 |
| CImageCel | 0.50 | CSolutionExplorer 0.28; CIDEContent 0.08; CIDEConfigurations 0.02; 8 more 0.11 |
| CBuildPlain | 0.48 | CBuildCommandLine 0.37; CBuildConfiguration 0.07; CAsm65Image 0.02; 4 more 0.02 |
| CScrollPane | 0.44 | CSolutionExplorer 0.28; CIDERunConfigurationsDialog 0.15; CIDEScript 0.01 |

## CMarkdownDocument

`HCP65-IDE/Libraries/IndexLib/MarkdownDocument.h`; ring 1 (13):

- strong (8): CArrayTemplate, CChars, CIDEMarkdownPreview, CMarkdownBlock, CMarkdownParser, SIDEEditedFile, SMarkdownError, SMarkdownLinkTarget
- uses (1): CIDECodeModel
- body (4): CIDEMarkdownPreviews, CIDEScript, CPageDiagrams, SMarkdownRun

Ring 2: 1573 classes.

| Class | Importance | What contributed |
|---|---|---|
| CMermaidFlowchart | 0.62 | CMarkdownBlock 0.42; CMarkdownParser 0.08; CIDEMarkdownPreview 0.07; 3 more 0.05 |
| SCPPHighlight | 0.54 | SIDEEditedFile 0.42; CIDEMarkdownPreview 0.07; CIDECodeModel 0.06 |
| SIDEEditsWork | 0.53 | SIDEEditedFile 0.42; CIDECodeModel 0.11 |
| CIDEContent | 0.52 | CIDEMarkdownPreview 0.27; CIDECodeModel 0.11; CIDEMarkdownPreviews 0.08; 2 more 0.05 |
| SSymbolTableEntry | 0.48 | SMarkdownLinkTarget 0.48; CChars (everyday) 0.00 |
| SCPPSyntaxRange | 0.47 | SIDEEditedFile 0.42; CIDECodeModel 0.06 |
| CIDEOutline | 0.43 | SIDEEditedFile 0.42; CIDEScript 0.01; CArrayTemplate (everyday) 0.00; 1 more 0.00 |
| CIDEProblemList | 0.43 | SIDEEditedFile 0.42; CIDEScript 0.01; CArrayTemplate (everyday) 0.00 |
| CBaseObject | 0.40 | CIDEMarkdownPreview 0.27; CIDEMarkdownPreviews 0.08; CIDEScript 0.05; 2 more 0.00 |
| CConstructable | 0.40 | CIDEMarkdownPreview 0.27; CIDEMarkdownPreviews 0.08; CIDEScript 0.05 |
| CReferenceResolver | 0.36 | CMarkdownParser 0.33; CIDECodeModel 0.03; CArrayTemplate (everyday) 0.00; 1 more 0.00 |
| CIDEEditorTab | 0.34 | CIDEMarkdownPreview 0.27; CIDEMarkdownPreviews 0.04; CIDEScript 0.03; 2 more 0.00 |

## CW65C816

`CommonLibraries/Libraries/MicroprocessorLib/W65C816.h`; ring 1 (12):

- strong (4): CW65C816Chip, CW65C816Meta, CW65C816Pins, CW65CCore
- uses (5): CFastW65C816, CTimeline, CW65BusCycle, CW65DataOperation, CW65Instruction
- body (3): CAsmW65C816Lockstep, CW65C816InstructionFactory, CW65C816View

Ring 2: 189 classes.

| Class | Importance | What contributed |
|---|---|---|
| STraceValue | 0.74 | CW65C816Meta 0.43; CW65C816Pins 0.24; CW65CCore 0.07 |
| CW65CMeta | 0.73 | CW65C816Meta 0.43; CW65Instruction 0.10; CTimeline 0.08; 2 more 0.10 |
| CW65CPins | 0.66 | CW65C816Pins 0.48; CW65CCore 0.13; CTimeline 0.04 |
| CConstructable | 0.57 | CW65C816Chip 0.34; CW65DataOperation 0.15; CW65C816View 0.09 |
| CLogicSignal | 0.52 | CW65C816Pins 0.48; CTimeline 0.04 |
| CMetaTrace | 0.48 | CW65C816Meta 0.43; CTimeline 0.04 |
| CAsm65Memory | 0.45 | CW65C816Meta 0.22; CAsmW65C816Lockstep 0.14; CFastW65C816 0.09 |
| CW65C02 | 0.45 | CW65CCore 0.13; CW65Instruction 0.10; CW65BusCycle 0.09; 2 more 0.12 |
| CW65InstructionCycles | 0.44 | CW65Instruction 0.21; CW65BusCycle 0.18; CW65C816InstructionFactory 0.05 |
| CIntegratedCircuit | 0.43 | CW65C816Chip 0.34; CW65C816View 0.04; CTimeline 0.04 |
| CCircuitComponent | 0.40 | CW65C816Chip 0.34; CTimeline 0.04; CW65C816View 0.02 |
| CW65Operation | 0.40 | CW65BusCycle 0.18; CW65DataOperation 0.15; CW65CCore 0.07 |
