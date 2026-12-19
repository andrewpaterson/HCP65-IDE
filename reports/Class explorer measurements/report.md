# Class explorer measurements (ClassExplorerPlan.txt 0b, 0c)

3862 classes, 23849 linked pairs (tests' left out); 9276 commits of at most 20 files.

## 0b: the rings

### Links: strong

| | median | 90th percentile | largest |
|---|---|---|---|
| ring 1 | 3 | 11 | CConstructable 818, CBaseObject 555, CChars 518, CArrayTemplate 444, Ptr 317 |
| ring 2 | 106 | 918 | CInputDeviceDesc 1674, CIDEValuesPane 1656, CIDEParameterInfo 1621, CIDEBookmarks 1616, CIDEFindBar 1615 |

### Links: strong and uses

| | median | 90th percentile | largest |
|---|---|---|---|
| ring 1 | 5 | 18 | CChars 1060, CConstructable 818, CBaseObject 611, CArrayTemplate 535, Ptr 518 |
| ring 2 | 533 | 1393 | CCircuitEditor 2070, CIDEIntroduceVariable 2054, CTreeContainer 2048, CIDEValuesPane 2042, CIDECompletion 2032 |

### Links: every kind (with body)

| | median | 90th percentile | largest |
|---|---|---|---|
| ring 1 | 6 | 24 | CChars 1278, CConstructable 818, CBaseObject 618, CArrayTemplate 592, Ptr 539 |
| ring 2 | 660 | 1665 | CArrayTemplate 2241, CIDENavigator 2199, CIDEExtractMethod 2190, CIDEIntroduceVariable 2189, CLogicimWindowContent 2187 |

### Links: strong; ring 2 not reached through the 65 hubs (50 or more classes link to each)

| | median | 90th percentile | largest |
|---|---|---|---|
| ring 1 | 3 | 11 | CConstructable 818, CBaseObject 555, CChars 518, CArrayTemplate 444, Ptr 317 |
| ring 2 | 13 | 51 | CArrayTemplate 1208, CChars 917, CArrayChars 595, CArrayTemplatePtr 570, CConstructable 550 |

### Links: strong and uses; ring 2 not reached through the 65 hubs (50 or more classes link to each)

| | median | 90th percentile | largest |
|---|---|---|---|
| ring 1 | 5 | 18 | CChars 1060, CConstructable 818, CBaseObject 611, CArrayTemplate 535, Ptr 518 |
| ring 2 | 30 | 97 | CArrayTemplate 1592, CChars 1466, CArrayTemplatePtr 965, CArrayChars 911, CConstructable 785 |

### Links: every kind (with body); ring 2 not reached through the 65 hubs (50 or more classes link to each)

| | median | 90th percentile | largest |
|---|---|---|---|
| ring 1 | 6 | 24 | CChars 1278, CConstructable 818, CBaseObject 618, CArrayTemplate 592, Ptr 539 |
| ring 2 | 48 | 175 | CArrayTemplate 1941, CChars 1702, CArrayTemplatePtr 1292, CArrayChars 1211, CArrayInt 1071 |

### Ring 1 by kind

| kind | classes having one | median | 90th percentile | largest |
|---|---|---|---|---|
| base | 1828 | 1 | 3 | CObject 186, CIDEFeature 90, CInspection 64 |
| overrides | 1554 | 2 | 4 | CConstructable 813, CBaseObject 538, CKillable 267 |
| value | 2210 | 2 | 5 | CChars 504, CArrayTemplate 421, Ptr 316 |
| pointer | 1788 | 2 | 7 | CIDEContent 108, CDialog 59, CLabel 54 |
| contains | 1462 | 1 | 3 | CCPPSyntax 50, CImageCel 19, SPPCachedHeader 12 |
| uses | 3040 | 3 | 13 | CChars 702, Ptr 496, CObjectReader 249 |
| body | 3398 | 3 | 15 | CChars 656, Ptr 336, CArrayTemplate 271 |

### Hubs (the most classes linking to them)

CChars 1276, CConstructable 816, CArrayTemplate 590, CBaseObject 580, Ptr 537, CArrayChars 304, CArrayTemplatePtr 290, CKillable 274, CEmbeddedObject 267, CObjectReader 247, CObjectWriter 244, CArrayInt 227, SInt32Vec2 214, CCPPSyntax 211, CObject 189, CWindow 171, CImageCel 149, CFileUtil 129, CComponent 121, CIDEContent 117

## 0c: the measures, by the share of their picks that changed in a commit with the centre

### Rings by links: strong

| measure | k=3 (2336 centres) | k=5 (2213 centres) | k=8 (2124 centres) | k=12 (2006 centres) |
|---|---|---|---|---|
| fan-in | 5.5% | 5.9% | 6.1% | 6.2% |
| files | 6.3% | 6.7% | 6.7% | 6.3% |
| pagerank | 5.1% | 5.3% | 5.6% | 5.5% |
| shared | 24.9% | 23.8% | 21.9% | 19.4% |
| specificity | 19.8% | 18.1% | 16.0% | 14.0% |
| adamic-adar | 26.4% | 25.7% | 24.1% | 21.4% |
| importance | 34.4% | 31.7% | 27.9% | 24.7% |
| folder | 29.8% | 27.5% | 24.9% | 22.9% |
| random | 10.4% | 9.7% | 9.0% | 8.0% |

### Rings by links: strong and uses

| measure | k=3 (2533 centres) | k=5 (2485 centres) | k=8 (2381 centres) | k=12 (2290 centres) |
|---|---|---|---|---|
| fan-in | 2.4% | 3.5% | 4.0% | 4.3% |
| files | 3.2% | 4.0% | 4.5% | 4.9% |
| pagerank | 2.3% | 3.3% | 3.7% | 4.0% |
| shared | 25.7% | 24.6% | 22.5% | 20.5% |
| specificity | 20.1% | 20.1% | 18.6% | 16.9% |
| adamic-adar | 27.9% | 26.8% | 24.9% | 22.7% |
| importance | 35.7% | 32.7% | 29.1% | 26.3% |
| folder | 26.4% | 24.3% | 23.6% | 22.2% |
| random | 8.7% | 8.4% | 7.7% | 7.1% |

### Rings by links: every kind (with body)

| measure | k=3 (2655 centres) | k=5 (2623 centres) | k=8 (2563 centres) | k=12 (2484 centres) |
|---|---|---|---|---|
| fan-in | 1.7% | 2.8% | 3.6% | 4.2% |
| files | 2.3% | 3.1% | 4.1% | 4.6% |
| pagerank | 1.7% | 2.4% | 3.5% | 3.7% |
| shared | 24.5% | 23.3% | 21.7% | 20.1% |
| specificity | 24.9% | 24.5% | 22.9% | 20.8% |
| adamic-adar | 26.4% | 25.3% | 23.8% | 22.1% |
| importance | 35.3% | 32.8% | 29.6% | 26.7% |
| folder | 27.8% | 25.7% | 24.7% | 23.5% |
| random | 8.9% | 8.8% | 8.4% | 7.7% |

### Every kind, ring 2 outside the centre's folder only (folder is then the order of the names)

| measure | k=3 (2546 centres) | k=5 (2476 centres) | k=8 (2398 centres) | k=12 (2299 centres) |
|---|---|---|---|---|
| fan-in | 0.4% | 0.5% | 0.5% | 0.5% |
| files | 0.6% | 0.7% | 0.7% | 0.7% |
| pagerank | 0.5% | 0.5% | 0.5% | 0.5% |
| shared | 3.5% | 3.2% | 2.7% | 2.5% |
| specificity | 3.9% | 3.8% | 3.2% | 2.7% |
| adamic-adar | 4.0% | 3.6% | 3.2% | 2.9% |
| importance | 5.7% | 5.1% | 4.3% | 3.7% |
| folder | 0.5% | 0.6% | 0.6% | 0.7% |
| random | 1.5% | 1.6% | 1.3% | 1.2% |
