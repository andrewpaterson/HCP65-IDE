# Class explorer measurements (ClassExplorerPlan.txt 0b, 0c)

3851 classes, 16668 linked pairs (tests' left out); 9246 commits of at most 20 files.

## 0b: the rings

### Every kind of link

| | median | 90th percentile | largest |
|---|---|---|---|
| ring 1 | 4 | 16 | CChars 1055, CArrayTemplate 531, Ptr 518, CArrayTemplatePtr 259, CObjectReader 251 |
| ring 2 | 192 | 1268 | CArrayTemplate 1892, CObjects 1879, CCircuitEditor 1871, CSceneCanvasDraw 1820, CTreeContainer 1811 |

### Structural links only (no "uses")

| | median | 90th percentile | largest |
|---|---|---|---|
| ring 1 | 3 | 9 | CChars 512, CArrayTemplate 440, Ptr 317, CArrayTemplatePtr 207, CObject 188 |
| ring 2 | 31 | 555 | CArrayTemplate 1385, CLogicimComponentChooser 1172, CTreeContainer 1165, CSceneCanvasDraw 1161, CIDEValuesPane 1154 |

### Every kind, ring 2 not reached through the 48 hubs (50 or more classes link to each)

| | median | 90th percentile | largest |
|---|---|---|---|
| ring 1 | 4 | 16 | CChars 1055, CArrayTemplate 531, Ptr 518, CArrayTemplatePtr 259, CObjectReader 251 |
| ring 2 | 30 | 109 | CArrayTemplate 1650, CChars 1506, CArrayTemplatePtr 1024, CArrayChars 936, CObject 775 |

### Structural only, not through hubs

| | median | 90th percentile | largest |
|---|---|---|---|
| ring 1 | 3 | 9 | CChars 512, CArrayTemplate 440, Ptr 317, CArrayTemplatePtr 207, CObject 188 |
| ring 2 | 13 | 53 | CArrayTemplate 1261, CChars 922, CArrayTemplatePtr 625, CArrayChars 588, CObject 532 |

### Ring 1 by kind

| kind | classes having one | median | 90th percentile | largest |
|---|---|---|---|---|
| base | 1828 | 1 | 3 | CObject 186, CIDEFeature 90, CInspection 64 |
| value | 2201 | 2 | 5 | CChars 498, CArrayTemplate 417, Ptr 316 |
| pointer | 1785 | 2 | 7 | CIDEContent 108, CDialog 59, CLabel 54 |
| contains | 1456 | 1 | 3 | CCPPSyntax 50, CImageCel 19, SPPCachedHeader 12 |
| uses | 3029 | 3 | 13 | CChars 700, Ptr 496, CObjectReader 249 |

### Hubs (the most classes linking to them)

CChars 1053, CArrayTemplate 529, Ptr 517, CArrayTemplatePtr 258, CObjectReader 244, CArrayChars 242, CObjectWriter 242, CCPPSyntax 189, CObject 187, CArrayInt 174, SInt32Vec2 166, CWindow 156, CIDEContent 117, CArray 105, CMarkupTag 105, CCPPSyntaxTree 102, SFloat32Vec3 97, CImage 90, CIDEFeature 89, CCPPSyntaxFields 88

## 0c: the measures, by the share of their picks that changed in a commit with the centre

### Rings by every kind of link

| measure | k=3 (2515 centres) | k=5 (2470 centres) | k=8 (2363 centres) | k=12 (2259 centres) |
|---|---|---|---|---|
| fan-in | 2.5% | 3.7% | 4.9% | 5.3% |
| files | 3.2% | 4.2% | 4.9% | 5.4% |
| pagerank | 2.5% | 3.6% | 4.2% | 4.5% |
| shared | 25.7% | 24.1% | 22.1% | 20.1% |
| specificity | 20.3% | 19.0% | 17.7% | 16.3% |
| adamic-adar | 27.6% | 26.5% | 24.6% | 22.4% |
| folder | 27.0% | 25.1% | 24.2% | 22.7% |
| random | 9.6% | 9.2% | 8.4% | 7.7% |

### Rings by structural links only

| measure | k=3 (2291 centres) | k=5 (2143 centres) | k=8 (2023 centres) | k=12 (1893 centres) |
|---|---|---|---|---|
| fan-in | 6.4% | 7.3% | 7.6% | 7.3% |
| files | 7.7% | 7.9% | 7.9% | 7.6% |
| pagerank | 6.1% | 6.6% | 6.9% | 6.8% |
| shared | 25.3% | 24.3% | 22.0% | 20.0% |
| specificity | 21.5% | 20.2% | 18.0% | 16.0% |
| adamic-adar | 26.4% | 26.7% | 24.5% | 22.3% |
| folder | 31.7% | 29.7% | 26.9% | 24.9% |
| random | 12.8% | 12.0% | 10.9% | 9.8% |

### Every kind, ring 2 outside the centre's folder only (folder is then the order of the names)

| measure | k=3 (2352 centres) | k=5 (2251 centres) | k=8 (2132 centres) | k=12 (2038 centres) |
|---|---|---|---|---|
| fan-in | 0.4% | 0.6% | 0.7% | 0.6% |
| files | 0.6% | 0.8% | 0.8% | 0.7% |
| pagerank | 0.5% | 0.6% | 0.5% | 0.6% |
| shared | 3.7% | 3.2% | 2.6% | 2.3% |
| specificity | 3.1% | 2.9% | 2.6% | 2.3% |
| adamic-adar | 4.2% | 3.7% | 3.2% | 2.8% |
| folder | 0.6% | 0.8% | 0.7% | 0.7% |
| random | 1.6% | 1.5% | 1.3% | 1.1% |
