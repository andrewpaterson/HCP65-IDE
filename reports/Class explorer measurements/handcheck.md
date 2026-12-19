# Class explorer: the hand check (ClassExplorerPlan.txt 0d)

For each class: its ring 1 by its strongest link (strong: base, overrides, value, pointer, contains; uses: its member functions' declarations; body: its member functions' bodies only), then the best 12 of its ring 2 by importance: Adamic-Adar, each path weighted by its two links' strengths (strong 1, uses 0.5, body 0.25) and by its ring 1 class's share of links among the centre and its ring 1, a hub (50 or more classes link to it) counting 50 / its fan-in, and the everyday types (the object system, CChars, SFixed, geometric types, collections) counting 0.1, as a pick and on the way to one, unless the class is in their group or their folder.  Mark the ring 2 classes you would want to see around it.

## CSpriteMap

`CommonLibraries/Libraries/SupportLib/SpriteMap.h`; ring 1 (24):

- strong (19): CArray, CArrayTemplate, CBaseMap, CBaseObject, CBlockMap, CCircuitCanvasDraw, CCircuitPainter, CConstructable, CEmbeddedObject, CHashMapTemplate, CImage, CImageBlitter, CImageCel, CImageCelBlitterCache, CLabel, CMapFontDraw, CTextAreaLayout, Ptr, SSprite
- uses (3): CInt32Rect, CObjectReader, CObjectWriter
- body (2): CComponentView, CSubImage

Ring 2: 1408 classes.

| Class | Importance | What contributed |
|---|---|---|
| CTileMap | 0.76 | CBlockMap 0.34; CBaseMap 0.27; CImageCelBlitterCache 0.10; 10 more 0.04 |
| CGeometryMap | 0.73 | CBaseMap 0.27; CMapFontDraw 0.24; CCircuitCanvasDraw 0.08; 14 more 0.14 |
| CMaps | 0.59 | CBaseMap 0.27; CImageCelBlitterCache 0.20; CBlockMap 0.09; 10 more 0.03 |
| CTileLayerCel | 0.33 | CImageCelBlitterCache 0.20; CImageBlitter 0.11; CImage 0.01; 12 more 0.01 |
| CImageBlitterDestination | 0.31 | CImageCelBlitterCache 0.20; CImageBlitter 0.11 |
| CBaseFontDraw | 0.24 | CMapFontDraw 0.24; CEmbeddedObject (everyday) 0.00; CObjectReader (everyday) 0.00; 4 more 0.00 |
| CWinHCP65WindowFactory | 0.21 | CImageCelBlitterCache 0.20; CImage 0.01; CInt32Rect 0.00; 3 more 0.00 |
| CTextAreaTiles | 0.19 | CMapFontDraw 0.12; CTextAreaLayout 0.07; CEmbeddedObject (everyday) 0.00; 6 more 0.00 |
| CGlyph | 0.18 | CMapFontDraw 0.12; CTextAreaLayout 0.02; CCircuitPainter 0.01; 11 more 0.02 |
| CComponentSpriteCache | 0.14 | CCircuitCanvasDraw 0.08; CCircuitPainter 0.05; CImage 0.01; 10 more 0.00 |
| CCircuitViewport | 0.13 | CCircuitCanvasDraw 0.08; CCircuitPainter 0.05; CComponentView 0.00 |
| CCircuitGrid | 0.12 | CCircuitCanvasDraw 0.08; CCircuitPainter 0.02; CImage 0.01; 10 more 0.01 |

## CImage

`CommonLibraries/Libraries/SupportLib/Image.h`; ring 1 (127):

- strong (46): CBaseObject, CBoardSceneDraw, CCanvas, CChannels, CCircuitCanvasDraw, CCircuitGrid, CComponentSpriteCache, CComponentSpritePage, CConstructable, CEmbeddedObject, CEmulatorScreenDraw, CFont, CGeometryMap, CImageAccessor, CImageAccessorCreator, CImageBlitter, CImageCel, CImageCelBlitterCache, CImageCelMask, CImageCelsSource, CImageCombiner, CImageCopier, CImageDivider, CImageDraw, CImageFiller, CImageModifierStack, CImageSource, CKillable, CMaps, CMaterialImage, CMeshBake, CObject, CSceneCanvasDraw, CSceneFileLoad, CSceneFileSave, CSpriteMap, CTileGridImageSource, CTileLayerCel, CVulkanCanvasPainter, CWinHCP65Canvas, CWinHCP65WindowFactory, CWinRefCanvas, Ptr, SImageChangingDesc, SUInt32Vec2, SWinRefDrawnSource
- uses (63): CArrayInt, CArraySize, CArrayTemplate, CBaseMap, CButtonImages, CChannel, CChars, CCircuitPainter, CColourFormatHelper, CGlyph, CGlyphRasteriser, CIDEIcons, CIDEScript, CImageAccessorByte, CImageBlitterContext, CImageCelGroup, CImageCelMaskTransparent, CImageCelSource, CImageCelSourceBorders, CImageCelSourceGrid, CImageCelSourceRectangles, CImageCelSourceSingle, CImageCelSourceSubImages, CImageCelTransparent, CImageChannelAdd, CImageChannelRename, CImageChannelsSource, CImageColourConverter, CImageGreyToRGB, CImageHeightToBumpUVs, CImageHeightToNormals, CImageModifier, CImageModifierDrawBox, CImageR3G3B2A, CImageRGBToGrey, CImageRecolour, CImageResampleChannel, CImageResampler, CImageSourceMemory, CJewelImageGenerator, CNativeCanvas, CObjectReader, CPixelOpacityChannel, CPixelOpacityMask, CPixelOpacityMaskTransparentColour, CPixelOpacityTransparentColour, CScrollBarImages, CTileLayer, CTileLayerBoolean, CTileMap, CTileMapGenerator, CTrueTypeFontFactory, CTrueTypeGlyphRasteriser, CTrueTypeRasteriser, CVulkanCanvas, CVulkanRefWindow, CWinGDICanvas, CWinRefWindow, CWinRefWindowFactory, CX11Canvas, SChannel, SSizeVec2, SSmartSource
- body (18): CArrayTemplatePtr, CCelCanvasDraw, CChannelsAccessor, CChannelsAccessorCreator, CFontColours, CFontFactory, CFontFamily, CLogicimWindowContent, CObjectConverterImage, CRaster65Mesh, CRichView, CRoundedBoxCanvasDraw, CRoundedCornerCanvasDraw, CSNESControllerDraw, CTextureLevels, CVulkanWinGDIWindow, CVulkanX11Window, CWindow

Ring 2: 2182 classes.

| Class | Importance | What contributed |
|---|---|---|
| CInt32Rect | 3.24 | SWinRefDrawnSource 0.61; CImageModifierDrawBox 0.18; CImageCelSourceRectangles 0.15; 36 more 2.30 |
| SImageColour | 1.95 | CImageDivider 0.23; CPixelOpacityTransparentColour 0.18; CPixelOpacityMaskTransparentColour 0.17; 16 more 1.37 |
| CPixelOpacityBase | 0.74 | CPixelOpacityMask 0.20; CPixelOpacityTransparentColour 0.18; CPixelOpacityMaskTransparentColour 0.17; 4 more 0.18 |
| CImageBlitterDestination | 0.68 | CImageCelBlitterCache 0.27; CImageBlitter 0.18; CWinHCP65WindowFactory 0.12; 2 more 0.12 |
| CImageSourceWithCelSources | 0.66 | CImageSource 0.30; CImageCelsSource 0.22; CImageCelSource 0.14; 6 more 0.00 |
| CFillRectangle | 0.65 | CImageFiller 0.30; CImageCelMask 0.16; CImageDivider 0.11; 1 more 0.07 |
| CCanvasDraw | 0.62 | CEmulatorScreenDraw 0.18; CCircuitCanvasDraw 0.12; CSceneCanvasDraw 0.07; 13 more 0.25 |
| CImageColour | 0.62 | CImageModifierDrawBox 0.18; CImageAccessorCreator 0.14; CImageAccessor 0.12; 6 more 0.18 |
| CNativeWindowFactory | 0.62 | CWinRefCanvas 0.12; CWinHCP65WindowFactory 0.12; CWinRefWindowFactory 0.09; 12 more 0.29 |
| CBlockMap | 0.62 | CSpriteMap 0.17; CBaseMap 0.15; CImageCelBlitterCache 0.13; 7 more 0.17 |
| CNativeWindow | 0.60 | CVulkanRefWindow 0.18; CWinRefWindow 0.10; CVulkanWinGDIWindow 0.07; 11 more 0.25 |
| CLabel | 0.55 | CMaps 0.19; CSpriteMap 0.17; CSceneCanvasDraw 0.07; 11 more 0.12 |

## CTrueTypeFont

`CommonLibraries/Libraries/SupportLib/TrueTypeFont.h`; ring 1 (16):

- strong (5): CDiagramFonts, CTrueTypeFace, CTrueTypeFontFactory, CTrueTypeRasteriser, CTrueTypeVariations
- uses (8): CArrayTemplate, CChars, CTrueTypeOutline, SFixed, STrueTypeAxis, STrueTypeComponent, STrueTypeGlyphMetrics, STrueTypePhantoms
- body (3): CLogicimWindowContent, CNaiveFile, STrueTypePoint

Ring 2: 1585 classes.

| Class | Importance | What contributed |
|---|---|---|
| STrueTypeItemVariationStore | 0.30 | CTrueTypeVariations 0.30; CArrayTemplate (everyday) 0.00 |
| STrueTypeNamedInstance | 0.30 | CTrueTypeVariations 0.30 |
| CCoverageRasteriser | 0.13 | CTrueTypeRasteriser 0.12; SFixed (everyday) 0.01 |
| CTrueTypeGlyphRasteriser | 0.12 | CTrueTypeFace 0.09; CTrueTypeRasteriser 0.03 |
| CFontFamily | 0.11 | CTrueTypeFace 0.09; CTrueTypeFontFactory 0.02; CArrayTemplate (everyday) 0.00; 1 more 0.00 |
| CImage | 0.11 | CTrueTypeRasteriser 0.06; CTrueTypeFontFactory 0.05; CLogicimWindowContent 0.00; 2 more 0.00 |
| CDiagramLayout | 0.10 | CDiagramFonts 0.10; CArrayTemplate (everyday) 0.00 |
| CPageDiagrams | 0.10 | CDiagramFonts 0.10; CChars (everyday) 0.00 |
| STrueTypeFontCharacter | 0.10 | CTrueTypeFontFactory 0.10 |
| STrueTypePixelBounds | 0.09 | CTrueTypeRasteriser 0.06; CTrueTypeFontFactory 0.02 |
| CUTF8 | 0.08 | CTrueTypeRasteriser 0.03; CDiagramFonts 0.03; CTrueTypeFontFactory 0.02; 1 more 0.00 |
| CImageColour | 0.06 | CTrueTypeRasteriser 0.06 |

## CGraphLayout

`CommonLibraries/Libraries/SupportLib/GraphLayout.h`; ring 1 (9):

- strong (7): CArrayInt, CArrayTemplate, CRichFlowchart, SGraphLayoutEdge, SGraphLayoutNode, SGraphLayoutSegment, SInt32Vec2
- uses (0): (none)
- body (2): CDiagramLayout, CSculptNodes

Ring 2: 841 classes.

| Class | Importance | What contributed |
|---|---|---|
| CContainer | 0.06 | CRichFlowchart 0.06; CSculptNodes 0.00; SInt32Vec2 (everyday) 0.00 |
| CWindowTheme | 0.06 | CRichFlowchart 0.06; CSculptNodes 0.00 |
| CRichFlowchartDraw | 0.06 | CRichFlowchart 0.06; SInt32Vec2 (everyday) 0.00; CArrayInt (everyday) 0.00; 1 more 0.00 |
| CComponent | 0.06 | CRichFlowchart 0.06; SInt32Vec2 (everyday) 0.00; CArrayTemplate (everyday) 0.00 |
| CCanvas | 0.06 | CRichFlowchart 0.06; SInt32Vec2 (everyday) 0.00 |
| CFontFamily | 0.06 | CRichFlowchart 0.06; CArrayTemplate (everyday) 0.00 |
| CDiagram | 0.03 | CDiagramLayout 0.03; SInt32Vec2 (everyday) 0.00; CArrayTemplate (everyday) 0.00 |
| SDiagramRow | 0.03 | CDiagramLayout 0.03; CArrayInt (everyday) 0.00 |
| CDiagramFonts | 0.03 | CDiagramLayout 0.03; SInt32Vec2 (everyday) 0.00 |
| CWindow | 0.03 | CRichFlowchart 0.03; CSculptNodes 0.00; SInt32Vec2 (everyday) 0.00; 1 more 0.00 |
| CGridContainer | 0.03 | CRichFlowchart 0.03; SInt32Vec2 (everyday) 0.00; CArrayInt (everyday) 0.00; 1 more 0.00 |
| SDiagramBox | 0.02 | CDiagramLayout 0.02; SInt32Vec2 (everyday) 0.00; CArrayTemplate (everyday) 0.00 |

## CRichFlowchart

`CommonLibraries/Libraries/WindowLib/RichFlowchart.h`; ring 1 (22):

- strong (12): CArrayInt, CBaseObject, CCanvas, CComponent, CConstructable, CContainer, CEmbeddedObject, CFontFamily, CGraphLayout, CRichFlowchartDraw, CWindowTheme, Ptr
- uses (5): CGridContainer, CObjectReader, CObjectWriter, CWindow, SInt32Vec2
- body (5): CArrayTemplate, CChars, CRichView, CTextArea, SRichFlowchartBox

Ring 2: 2131 classes.

| Class | Importance | What contributed |
|---|---|---|
| CCelCanvasDraw | 0.27 | CRichFlowchartDraw 0.27; CCanvas 0.01; CEmbeddedObject (everyday) 0.00; 6 more 0.00 |
| SGraphLayoutEdge | 0.20 | CGraphLayout 0.20; SInt32Vec2 (everyday) 0.00; CArrayInt (everyday) 0.00; 1 more 0.00 |
| SGraphLayoutNode | 0.20 | CGraphLayout 0.20; SInt32Vec2 (everyday) 0.00 |
| SGraphLayoutSegment | 0.20 | CGraphLayout 0.20 |
| CCodeEditor | 0.15 | CContainer 0.07; CFontFamily 0.04; CCanvas 0.02; 13 more 0.03 |
| CImageDraw | 0.13 | CRichFlowchartDraw 0.13; Ptr (everyday) 0.00 |
| CScrollPane | 0.12 | CContainer 0.07; CRichView 0.03; CComponent 0.01; 9 more 0.01 |
| CFillContainer | 0.12 | CContainer 0.07; CRichView 0.03; CComponent 0.01; 9 more 0.01 |
| CTreeTable | 0.11 | CContainer 0.07; CCanvas 0.02; CWindowTheme 0.02; 11 more 0.01 |
| CTable | 0.11 | CContainer 0.07; CCanvas 0.02; CWindowTheme 0.02; 10 more 0.01 |
| CNodeEditor | 0.11 | CContainer 0.07; CCanvas 0.02; CWindowTheme 0.02; 7 more 0.01 |
| CFindInFilesDialog | 0.11 | CFontFamily 0.07; CGridContainer 0.02; CComponent 0.01; 9 more 0.01 |

## CTextArea

`CommonLibraries/Libraries/WindowLib/TextArea.h`; ring 1 (109):

- strong (41): CArrayTemplate, CBaseObject, CCanvas, CCodeEditor, CComponent, CComponentEvent, CComponentValueEvent, CConstructable, CEmbeddedObject, CGeometryMap, CIDEBuildPane, CIDEClaudePane, CIDEDebugView, CIDEEditorTab, CIDEMarkdownPreview, CIDENewProjectDialog, CIDEOutputMenu, CIDEStickyLines, CInfoPopup, CLineZone, CMaps, CPasteHistoryDialog, CRevealingUndo, CRevealingUndoHost, CTextAreaBands, CTextAreaLayout, CTextAreaOccurrences, CTextAreaShapes, CTextBackgrounds, CTextDocument, CTextDoubleClickPresser, CTextEditing, CTextEditingInput, CTextEditingView, CTextEnterPresser, CTextLinkPresser, CTextUndoPresser, Ptr, SRichViewArea, STextRange, STextUndoChange
- uses (33): CArrayChars, CChars, CCodePreview, CFindInFilesSearcher, CFont, CFontColours, CFontFamily, CIDEBreakpoints, CIDECaretUsages, CIDECompletion, CIDEDocuments, CIDEEdit, CIDEFileEdits, CIDEFindInFiles, CIDEMessageOutput, CIDENavigator, CIDEScript, CIDETextEdits, CIDETodo, CInt32Rect, CObjectReader, CObjectWriter, CRichView, CTextDocumentListener, CTextSelectionRanges, CWindow, CWindowTheme, SInt32Vec2, STextAreaBackground, STextLayoutGap, STextOccurrenceRange, STextStyle, STextStyleOverride
- body (35): CDiffView, CIDEAskClaude, CIDEChangeSignature, CIDEContextActions, CIDEConvertMacro, CIDEDebugWindows, CIDEDuplicates, CIDEExtractMethod, CIDEFileLines, CIDEFileRename, CIDEFileTemplatesPage, CIDEFind, CIDEFindBar, CIDEFindWindow, CIDEFindingFixes, CIDEGitStatus, CIDEIntroduceTypedef, CIDEIntroduceVariable, CIDELightTyper, CIDELinkInfo, CIDEMarks, CIDENavigationHistory, CIDEParameterInfo, CIDEQuickDocumentation, CIDEReformat, CIDERename, CIDESafeDelete, CIDESettings, CIDESignatures, CIDETemplateInterface, CIDETemplateParameter, CMapsCanvasDraw, CRichFlowchart, STextBox, STextLayoutLine

Ring 2: 2117 classes.

| Class | Importance | What contributed |
|---|---|---|
| CIDEContent | 1.93 | CIDECaretUsages 0.15; CIDEMarkdownPreview 0.12; CIDEEdit 0.11; 53 more 1.56 |
| CTextField | 1.75 | CTextEditingView 0.37; CTextEditing 0.25; CTextEditingInput 0.25; 31 more 0.88 |
| CIDEFeature | 1.73 | CIDEOutputMenu 0.19; CIDEStickyLines 0.16; CIDECaretUsages 0.15; 46 more 1.23 |
| CScrollPane | 1.71 | CIDEClaudePane 0.22; CComponentValueEvent 0.22; CIDEBuildPane 0.21; 25 more 1.06 |
| CGridContainer | 1.63 | CIDEClaudePane 0.22; CLineZone 0.22; CIDEBuildPane 0.21; 24 more 0.98 |
| CLabel | 1.30 | CIDEClaudePane 0.22; CLineZone 0.22; CPasteHistoryDialog 0.16; 27 more 0.70 |
| CLogicimWindowContent | 1.29 | CRevealingUndo 0.50; CRevealingUndoHost 0.50; CPasteHistoryDialog 0.16; 16 more 0.14 |
| CButton | 0.79 | CIDEClaudePane 0.22; CLineZone 0.22; CIDENewProjectDialog 0.10; 18 more 0.25 |
| CMenuContainer | 0.76 | CIDEOutputMenu 0.19; CIDEEdit 0.11; CComponentEvent 0.05; 35 more 0.41 |
| CCommandSet | 0.74 | CIDEOutputMenu 0.19; CIDEMarkdownPreview 0.12; CIDEEdit 0.05; 35 more 0.39 |
| CRichBlock | 0.71 | SRichViewArea 0.61; CIDEMarkdownPreview 0.06; CRichView 0.04; 3 more 0.01 |
| STextDocumentChange | 0.71 | CTextBackgrounds 0.23; CTextAreaOccurrences 0.17; CTextEditing 0.12; 3 more 0.18 |

## CCPPIndex

`CommonLibraries/Libraries/CppCompilerLib/CPPIndex.h`; ring 1 (123):

- strong (36): CAnalysis, CArrayTemplate, CArrayTemplatePtr, CBaseKnowsDerived, CBodyInspection, CCPPIndexBodies, CCPPIndexSymbol, CCallOutcomes, CClassQuery, CClassRelations, CConstantParameter, CDataClump, CDeadOption, CHashMapLongTemplate, CHashSetString, CHelperBypassed, CInconsistentDeclarationParameterName, CLifecycleInspection, CLookupDowncast, CNameVariantPair, CNearDuplicates, COptionalCollaborator, CStaleCommentName, CSymbolInspection, CThreadModel, CUnusedEnumerator, CUnusedField, CUnusedResult, CValueTests, CVirtualNearMiss, CWorkspaceIndex, SCPPIndexBaseLink, SCPPIndexFinding, SCPPIndexSuppression, SCPPIndexThreadMark, SCPPIndexVirtual
- uses (36): CArrayInt, CCPPIndexUnit, CCPPIndexUnitChecks, CCPPIndexedFiles, CCPPSemanticPass, CCPPSymbol, CCPPSymbolKey, CCPPSyntax, CCPPSyntaxDeclarator, CCPPSyntaxLinkageSpecification, CCPPSyntaxTree, CCPPTokeniser, CChars, CClassFields, CDeadCluster, CFacilityCopy, CHiddenArgumentMember, CLockConsistency, CLongParameterList, CSingleImplementation, CSourceFile, CSourceLines, CSymbolTable, CTemplateOneInstantiation, CUnguardedParameter, CUnusedFunction, CUnusedLocal, CUnusedParameter, CUnusedStaticFunction, SCPPIndexLocation, SCPPIndexToken, SCPPResolvedName, SCPPTokenSymbol, SCPPUsageContext, SMacroExpansion, SPreprocessedToken
- body (51): CArrayInt64, CCPPBodyBlocksFinder, CCPPIndexContainerChildren, CCPPIndexHierarchyChildren, CCPPIndexNameChildren, CCPPIndexSuppressedChildren, CCPPIndexUsageChildren, CCPPScope, CCPPSyntaxBinaryExpression, CCPPSyntaxCallExpression, CCPPSyntaxClassSpecifier, CCPPSyntaxEnumSpecifier, CCPPSyntaxExpression, CCPPSyntaxForStatement, CCPPSyntaxFunctionDefinition, CCPPSyntaxIdExpression, CCPPSyntaxInitDeclarator, CCPPSyntaxMemberExpression, CCPPSyntaxMemberInitializer, CCPPSyntaxName, CCPPSyntaxParenthesisedExpression, CCPPSyntaxSimpleDeclaration, CCPPSyntaxTypeParameter, CCPPSyntaxUnaryExpression, CCPPToken, CClassBodies, CCloneInconsistency, CConstantResult, CEnumFactScatter, CFeatureEnvy, CFileUtil, CForwardingFunction, CIncludeHygiene, CNearDuplicate, CNeverOverriddenVirtual, CPlanReference, CPreprocessedTokens, CRedundantDeclaration, CRepeatedExpression, CRepeatedPattern, CShadowedName, CSharedPool, CSwappedArguments, CThreadRoleInspection, CUnitInspections, CUnreachableCode, CUnusedLibraryFunction, CUnusedPrivateMember, SCPPIndexEntry, SMacroPlace, SPPComment

Ring 2: 1700 classes.

| Class | Importance | What contributed |
|---|---|---|
| CInspection | 8.08 | CVirtualNearMiss 0.44; CBaseKnowsDerived 0.42; CNameVariantPair 0.37; 49 more 6.85 |
| SCPPIndexBody | 1.82 | COptionalCollaborator 0.22; CBodyInspection 0.20; CCPPIndexBodies 0.16; 25 more 1.24 |
| CCPPSyntaxChildVisitor | 0.70 | CCPPIndexSuppressedChildren 0.15; CCPPIndexContainerChildren 0.14; CCPPIndexNameChildren 0.12; 4 more 0.29 |
| SCPPIndexStatement | 0.57 | CNearDuplicates 0.11; CCallOutcomes 0.08; CHiddenArgumentMember 0.06; 10 more 0.32 |
| SClassBodies | 0.56 | CLifecycleInspection 0.19; CCPPIndexBodies 0.16; CCPPIndexSymbol 0.14; 4 more 0.07 |
| CTextNavigation | 0.51 | CUnusedResult 0.07; CLookupDowncast 0.07; CUnusedField 0.07; 13 more 0.32 |
| CMemberNotInitialised | 0.44 | CLifecycleInspection 0.19; CClassFields 0.15; CCPPIndexSymbol 0.07; 4 more 0.03 |
| CByValueParameter | 0.44 | CBodyInspection 0.20; CClassFields 0.15; CCPPIndexSymbol 0.03; 4 more 0.05 |
| CBodyPattern | 0.42 | CCPPIndexBodies 0.16; CShadowedName 0.08; CCPPIndexSymbol 0.07; 3 more 0.11 |
| CCommentInspection | 0.40 | CStaleCommentName 0.29; CPlanReference 0.08; CSourceLines 0.03 |
| CMapStringInt (everyday: x0.1) | 0.37 | CNameVariantPair 0.37; CStaleCommentName 0.29; CUnusedResult 0.27; 25 more 2.80 |
| CCPPBodiesFinder | 0.36 | CCPPIndexedFiles 0.15; CCPPIndexUnit 0.10; CCPPIndexBodies 0.04; 10 more 0.06 |

## CWorkspaceIndex

`HCP65-IDE/Libraries/IndexLib/WorkspaceIndex.h`; ring 1 (69):

- strong (26): CAnalysis, CArrayChars, CArrayTemplatePtr, CBuildWorkspace, CCPP65UnitWorkspace, CCPPIndex, CCPPIndexUnitChecks, CChars, CDocsSite, CHCP65Index, CHashMapString, CHashSetString, CIDECodeModel, CIncludeGraph, CIncludeHygiene, CLayerViolation, CMutex, CPPHeaderCache, CProject, CSharedMutex, CSymbolTable, CWorkerThreadJobs, CWorkspaceIndexedFiles, SArrayNaturalSize, SWorkspaceIndexJob, SWorkspacePage
- uses (21): CArrayTemplate, CBuildConfiguration, CBuildWorkspaceSolution, CCPPCompileOptions, CCPPIndexSymbol, CCPPIndexUnit, CCPPIndexedFiles, CClassQuery, CClassRelations, CConfig, CPageExamples, CParsedUnit, CReferenceResolver, CTranslationUnit, CVcxConfiguration, CWrittenNames, SPageReference, SSymbolTableEntry, SWorkspaceInclude, SWorkspaceNeed, SWorkspaceResolvers
- body (22): CArrayInt, CCPPParser, CCPPSemanticPass, CFileUtil, CHeaderFile, CHeaderIncludeCycle, CIDEEditedFiles, CIDEMarkdownPreviews, CIDENavigator, CLibrary, CPlanReference, CSourceFile, CTextFile, CVcxItem, CVcxProject, CVcxSolution, CVcxSolutionProject, CVcxSolutionProjectConfiguration, SBuildWorkspaceProject, SCPPIndexLocation, SIncludeDirective, SSolutionSettings

Ring 2: 1750 classes.

| Class | Importance | What contributed |
|---|---|---|
| CInspection | 0.84 | CLayerViolation 0.35; CIncludeHygiene 0.32; CHeaderIncludeCycle 0.09; 2 more 0.09 |
| CHeaderFileMap | 0.54 | CSharedMutex 0.30; CProject 0.17; CHeaderFile 0.05; 1 more 0.02 |
| CUnitInspections | 0.43 | CCPPIndexUnitChecks 0.30; CCPPIndexedFiles 0.06; CCPPIndexUnit 0.03; 5 more 0.03 |
| CCPP65Builder | 0.41 | CPPHeaderCache 0.18; CProject 0.17; CCPPCompileOptions 0.03; 7 more 0.04 |
| CCPPUnitSchedule | 0.39 | CProject 0.17; CCPP65UnitWorkspace 0.13; CMutex 0.06; 5 more 0.03 |
| CMarkdownParser | 0.39 | CDocsSite 0.19; CReferenceResolver 0.14; SPageReference 0.05; 7 more 0.02 |
| CIRImports | 0.36 | CSharedMutex 0.30; CMutex 0.06; CArrayChars (everyday) 0.00; 2 more 0.00 |
| CCPPPreprocessor | 0.35 | CPPHeaderCache 0.18; CConfig 0.05; CProject 0.04; 5 more 0.08 |
| CHeaderFiles | 0.35 | CProject 0.17; CPPHeaderCache 0.09; CHeaderFile 0.05; 4 more 0.04 |
| SLayerEdge | 0.35 | CLayerViolation 0.35; CChars (everyday) 0.00 |
| SReferenceName | 0.32 | SSymbolTableEntry 0.18; CReferenceResolver 0.14; CChars (everyday) 0.00 |
| CIDEIncludes | 0.31 | CIncludeGraph 0.10; SWorkspaceInclude 0.08; SWorkspaceNeed 0.06; 7 more 0.07 |

## CIDECodeModel

`HCP65-IDE/HCP65IDE/HCP65IDE/IDECodeModel.h`; ring 1 (86):

- strong (11): CAnalysis, CArrayTemplatePtr, CConditionVariable, CIDEContent, CIDERefactorUnit, CMutex, CWorkerThreadJobs, CWorkspaceIndex, SIDEEditedFile, SIDEEditsWork, SIDETypeQuestion
- uses (25): CArrayChars, CArrayInt, CArrayTemplate, CBuildWorkspace, CCPP65UnitWorkspace, CCPPIndexSymbol, CCPPIndexUnit, CChars, CGoToItems, CMarkdownDocument, CNameMatcher, CParsedUnit, CSourceFile, CWorkspaceFileTexts, SCPPHighlight, SCPPIndexLocation, SCPPSyntaxRange, SIDECallRelation, SIDEFileRange, SIDELocation, SIDERenameTarget, SIDEScopeQuery, SIDEScopeSymbol, SIDETarget, SPageReference
- body (50): CCPPHighlighter, CFileUtil, CHashSetString, CIDEChangeSignature, CIDEContextActions, CIDEConvertEnum, CIDEConvertMacro, CIDEConvertMember, CIDEConvertPointer, CIDEDefinitions, CIDEDuplicateSearch, CIDEEncapsulateField, CIDEExtractClass, CIDEExtractMethod, CIDEFeature, CIDEFileEdits, CIDEFileRename, CIDEIncludes, CIDEIndexing, CIDEInlineFunction, CIDEInlineVariable, CIDEIntroduceTypedef, CIDEIntroduceVariable, CIDEMarks, CIDEMemberQualifier, CIDEMoveClass, CIDEMoveMembers, CIDEMoveNamespace, CIDENavigator, CIDERename, CIDERenameAssembly, CIDESafeDelete, CIDEScope, CIDESignatures, CIDETemplateInterface, CIDETemplateParameter, CMarkdownHighlighter, CMarkdownParser, CReferenceResolver, CTextFile, CVcxProject, SIDESiblingFunction, SIDEUsingFunction, SIncludeDirective, SMarkdownLinkTarget, SNameMatch, SPreprocessedToken, SProjectProperties, SUnitProblem, SWorkspaceIndexJob

Ring 2: 1738 classes.

| Class | Importance | What contributed |
|---|---|---|
| CIDEExpressionTyper | 0.68 | SIDETypeQuestion 0.61; CIDERefactorUnit 0.03; SCPPSyntaxRange 0.02; 2 more 0.02 |
| CDialog | 0.42 | CIDEExtractClass 0.03; CIDEMoveNamespace 0.03; CIDEConvertMacro 0.03; 15 more 0.34 |
| CMenuContainer | 0.38 | CIDEContextActions 0.04; CIDENavigator 0.02; CIDEContent 0.02; 24 more 0.30 |
| CWorkerThreadPool | 0.38 | CWorkerThreadJobs 0.20; CConditionVariable 0.11; CMutex 0.06; 1 more 0.00 |
| SIDEClassMoving | 0.34 | SIDERenameTarget 0.16; SIDEFileRange 0.11; CIDEFileEdits 0.05; 5 more 0.02 |
| CCommandSet | 0.34 | CIDEContent 0.02; CIDEMemberQualifier 0.02; CIDEContextActions 0.02; 26 more 0.29 |
| CIDERefactorUnits | 0.32 | CIDERefactorUnit 0.12; CIDEMoveNamespace 0.03; CIDEDefinitions 0.03; 9 more 0.14 |
| CCPPSyntax | 0.31 | CIDERefactorUnit 0.06; CIDEDuplicateSearch 0.02; CIDEContextActions 0.02; 25 more 0.22 |
| CIDEProblemList | 0.31 | SIDEEditedFile 0.27; SUnitProblem 0.05; CArrayTemplate (everyday) 0.00 |
| SSymbolTableEntry | 0.31 | SPageReference 0.18; SMarkdownLinkTarget 0.06; CWorkspaceIndex 0.04; 2 more 0.03 |
| CIDEOutline | 0.31 | SIDEEditedFile 0.27; CSourceFile 0.02; CIDEScope 0.01; 5 more 0.02 |
| SIDECaretContext | 0.29 | CIDEMemberQualifier 0.02; CIDEContextActions 0.02; CIDEExtractClass 0.01; 21 more 0.24 |

## CBuildWorkspace

`HCP65-IDE/Libraries/BuildLib/BuildWorkspace.h`; ring 1 (39):

- strong (11): CArrayChars, CArrayTemplate, CBuildCommandLine, CBuildWorkspaceSolution, CChars, CIDEContent, CRunConfiguration, CSolutionExplorer, CWorkspaceBuild, CWorkspaceIndex, SBuildWorkspaceProject
- uses (6): CArrayInt, CBuildConfiguration, CIDECodeModel, CIDERunConfigurationsDialog, CVcxSolution, CVcxSolutionProject
- body (22): CAsm65Image, CBuild, CBuildCard, CBuildConfigurations, CFileUtil, CIDEAskClaude, CIDEBuilding, CIDEConfigurations, CIDEFileRename, CIDEMoveClass, CIDENewFile, CIDEPaths, CIDEScope, CIDEScript, CIDESolutionPage, CIDESolutions, CMarkupTag, CTextFile, CVcxProject, CXMLFile, CXMLWriter, STagIterator

Ring 2: 1684 classes.

| Class | Importance | What contributed |
|---|---|---|
| CWorkspaceBuildListener | 0.67 | CWorkspaceBuild 0.35; CBuildCommandLine 0.27; CBuildConfiguration 0.03; 2 more 0.02 |
| CSolutionBuild | 0.49 | CWorkspaceBuild 0.35; CBuild 0.05; CVcxSolution 0.05; 4 more 0.03 |
| CIDEDebugging | 0.37 | CRunConfiguration 0.16; CBuildWorkspaceSolution 0.15; CBuildConfiguration 0.03; 9 more 0.03 |
| CBuildPlain | 0.31 | CBuildCommandLine 0.27; CBuildConfiguration 0.03; CAsm65Image 0.01; 4 more 0.00 |
| CVcxSolutionProjectConfiguration | 0.29 | CVcxSolutionProject 0.16; CBuildWorkspaceSolution 0.07; CVcxSolution 0.03; 4 more 0.03 |
| CIDEFeature | 0.24 | CIDEConfigurations 0.05; CIDEPaths 0.04; CIDEAskClaude 0.03; 12 more 0.12 |
| CHCP65Build | 0.23 | CBuildCommandLine 0.07; CBuild 0.05; CVcxSolution 0.05; 7 more 0.06 |
| CBuildOptionEdits | 0.21 | CVcxSolution 0.10; CVcxSolutionProject 0.08; CBuildConfiguration 0.01; 3 more 0.01 |
| CImageCel | 0.15 | CSolutionExplorer 0.10; CIDEConfigurations 0.01; CIDEContent 0.01; 8 more 0.03 |
| CVcxConfiguration | 0.14 | CVcxProject 0.05; CBuildConfiguration 0.03; CVcxSolution 0.03; 4 more 0.04 |
| CScrollPane | 0.14 | CSolutionExplorer 0.10; CIDERunConfigurationsDialog 0.04; CIDEScript 0.00 |
| CIDEBuildConfigurationsDialog | 0.14 | CVcxSolution 0.10; CIDEBuilding 0.02; CBuildConfiguration 0.01; 4 more 0.00 |

## CMarkdownDocument

`HCP65-IDE/Libraries/IndexLib/MarkdownDocument.h`; ring 1 (13):

- strong (8): CArrayTemplate, CChars, CIDEMarkdownPreview, CMarkdownBlock, CMarkdownParser, SIDEEditedFile, SMarkdownError, SMarkdownLinkTarget
- uses (1): CIDECodeModel
- body (4): CIDEMarkdownPreviews, CIDEScript, CPageDiagrams, SMarkdownRun

Ring 2: 1573 classes.

| Class | Importance | What contributed |
|---|---|---|
| SSymbolTableEntry | 0.42 | SMarkdownLinkTarget 0.42; CChars (everyday) 0.00 |
| CMermaidFlowchart | 0.37 | CMarkdownBlock 0.30; CMarkdownParser 0.04; CIDEMarkdownPreview 0.01; 3 more 0.01 |
| SCPPHighlight | 0.21 | SIDEEditedFile 0.19; CIDEMarkdownPreview 0.01; CIDECodeModel 0.00 |
| SIDEEditsWork | 0.20 | SIDEEditedFile 0.19; CIDECodeModel 0.01 |
| SCPPSyntaxRange | 0.19 | SIDEEditedFile 0.19; CIDECodeModel 0.00 |
| CIDEOutline | 0.19 | SIDEEditedFile 0.19; CIDEScript 0.00; CArrayTemplate (everyday) 0.00; 1 more 0.00 |
| CIDEProblemList | 0.19 | SIDEEditedFile 0.19; CIDEScript 0.00; CArrayTemplate (everyday) 0.00 |
| CReferenceResolver | 0.15 | CMarkdownParser 0.15; CIDECodeModel 0.00; CArrayTemplate (everyday) 0.00; 1 more 0.00 |
| CDocsSite | 0.15 | CMarkdownParser 0.15; CArrayTemplate (everyday) 0.00; CChars (everyday) 0.00 |
| CIDEEditedFiles | 0.09 | SIDEEditedFile 0.09; CArrayTemplate (everyday) 0.00; CChars (everyday) 0.00 |
| CIDEContent | 0.09 | CIDEMarkdownPreview 0.06; CIDEMarkdownPreviews 0.02; CIDECodeModel 0.01; 2 more 0.00 |
| SMarkdownLine | 0.08 | CMarkdownParser 0.08; CChars (everyday) 0.00 |

## CW65C816

`CommonLibraries/Libraries/MicroprocessorLib/W65C816.h`; ring 1 (12):

- strong (4): CW65C816Chip, CW65C816Meta, CW65C816Pins, CW65CCore
- uses (5): CFastW65C816, CTimeline, CW65BusCycle, CW65DataOperation, CW65Instruction
- body (3): CAsmW65C816Lockstep, CW65C816InstructionFactory, CW65C816View

Ring 2: 189 classes.

| Class | Importance | What contributed |
|---|---|---|
| STraceValue | 0.34 | CW65C816Meta 0.22; CW65C816Pins 0.12; CW65CCore 0.01 |
| CW65CMeta | 0.27 | CW65C816Meta 0.22; CW65Instruction 0.04; CW65CCore 0.01; 2 more 0.01 |
| CW65CPins | 0.25 | CW65C816Pins 0.24; CW65CCore 0.01; CTimeline 0.00 |
| CLogicSignal | 0.24 | CW65C816Pins 0.24; CTimeline 0.00 |
| CMetaTrace | 0.22 | CW65C816Meta 0.22; CTimeline 0.00 |
| CAsm65Memory | 0.19 | CW65C816Meta 0.11; CAsmW65C816Lockstep 0.07; CFastW65C816 0.01 |
| CW65InstructionCycles | 0.15 | CW65Instruction 0.08; CW65BusCycle 0.05; CW65C816InstructionFactory 0.02 |
| CLogicBus | 0.12 | CW65C816Pins 0.12; CTimeline 0.00 |
| CIntegratedCircuit | 0.10 | CW65C816Chip 0.09; CW65C816View 0.01; CTimeline 0.00 |
| CCircuitComponent | 0.09 | CW65C816Chip 0.09; CW65C816View 0.00; CTimeline 0.00 |
| CAsmW65C816FrameCheck | 0.09 | CAsmW65C816Lockstep 0.07; CFastW65C816 0.02 |
| CW65C02 | 0.08 | CW65Instruction 0.04; CW65BusCycle 0.02; CW65CCore 0.01; 2 more 0.01 |
