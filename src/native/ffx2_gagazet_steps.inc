// Source face and adjoining connector follow each rim. Positive Y is down.
STOP(FirstJump,Hold,L"Jump point",0,{113.94,2.47,-14.21},-0.014,1.000) // 554 / 1229
STOP(FirstClimb,Hold,L"Climb point",0,{101.04,10.36,33.88},-1.000,0.009) // 548 / 514
// The optional drop and held jump share the high lip. The Yellow Ring
// blocks the far wall below. Return up the near wall before jumping.
STOP(GapJump,Hold,L"Gap jump",0,{5.88,-0.15,50.00},0.000,1.000) // 478 / 511
STOP(ChestReturn,Hold,L"Return climb",0,{5.88,29.72,50.00},0.000,-1.000) // 480 / 512
STOP(OtherSide,Line,L"Paine ledge",61)
STOP(Stairs,Walk,L"Stairs",0,{38.98,3.12,97.27})
STOP(LowerStairs,Walk,L"Foot of stairs",0,{90.66,65.62,96.16})
STOP(ElevatorRoom,ExitLine,L"Elevator room",62)
STOP(Elevator,Walk,L"Elevator controls",0,{35.32,69.99,-25.20})
// Base and the eastern approach.
STOP(Base1,Release,L"Base drop 1",0,{59.98,559.98,17.38},1.000,-0.000) // 277 / 279
STOP(Base2,Release,L"Base drop 2",0,{74.60,585.03,5.91},-0.000,-1.000) // 145 / 158
STOP(Base3,Release,L"Base drop 3",0,{96.17,611.49,-21.44},0.990,0.139) // 89 / 161
STOP(Base4,Release,L"Base drop 4",0,{112.43,642.08,-14.03},-0.008,1.000) // 150 / 164
STOP(Base5,Release,L"Base drop 5",0,{128.16,661.57,25.40},0.999,0.045) // 102 / 168
STOP(LowerLedge,Hold,L"Fall. Lower ledge climb",0,{253.42,786.37,44.89},-0.933,-0.359) // 200 / 234
STOP(Recovery1,Hold,L"Fall. Return to Base climb 8, first climb",0,{239.71,761.86,38.52},-0.576,0.818) // 111 / 229
STOP(Recovery2,Hold,L"Return to Base climb 8, second climb",0,{232.82,734.90,44.05},-0.965,0.262) // 196 / 228
STOP(Recovery3,Hold,L"Return to Base climb 8, third climb",0,{217.14,709.42,42.54},-0.266,0.964) // 1217 / 224
STOP(Base6,Hold,L"Base jump 6",0,{154.04,677.75,34.58},0.997,0.079) // 1225 / 1325
STOP(Base7,Hold,L"Base jump 7",0,{182.53,679.08,40.94},0.813,0.583) // 1313 / 1327
STOP(Base8,Hold,L"Base climb 8",0,{204.03,677.11,67.95},-0.510,0.860) // 1214 / 208
STOP(BaseReturn,Hold,L"Return to Base climb 9",0,{211.58,683.38,81.11},-0.984,-0.181) // 113 / 209
STOP(Base9,Hold,L"Base climb 9",0,{205.44,658.35,86.15},-0.357,0.934) // 281 / 1361
STOP(Base10,Hold,L"Base climb 10",0,{193.89,628.84,88.12},-0.926,-0.377) // 1468 / 59
STOP(Base11,Hold,L"Base climb 11",0,{179.76,600.37,89.87},-0.131,0.991) // 69 / 67
STOP(Base12,Hold,L"Base climb 12",0,{210.93,582.56,111.00},0.696,0.718) // 77 / 87
STOP(Base13,Hold,L"Base climb 13",0,{221.71,555.56,129.45},-0.248,0.969) // 75 / 303
STOP(East,Line,L"Eastern passage",64)
// Race and final ascent.
STOP(RaceJump,Hold,L"Race jump",0,{121.35,529.69,248.92},-0.951,0.309) // 291 / 1483
STOP(RaceDrop,Release,L"Race drop",0,{42.97,530.32,243.69},-0.156,-0.988) // 436 / 438
STOP(RaceClimb,Hold,L"Race climb",0,{29.19,535.89,166.10},-0.063,-0.998) // 37 / 323
STOP(EntranceJump,Hold,L"Entrance jump",0,{36.98,509.62,145.89},0.931,-0.365) // 1199 / 1491
STOP(DoorScene,Line,L"Ruins doorway",65)
STOP(Interior,ExitLine,L"Ruins interior",49)
STOP(Bend,Line,L"Outer walkway",66)
STOP(FirstCommand,Hold,L"Jump command",0,{-76.64,371.08,115.85},-0.363,-0.932) // 784 / 1239
STOP(Ascent1,Hold,L"Tower climb 1",0,{-72.55,341.79,54.91},0.490,-0.871) // 835 / 1261
STOP(Ascent2,Hold,L"Tower climb 2",0,{-71.17,311.86,48.86},0.016,-1.000) // 1260 / 942
STOP(Ascent3,Hold,L"Tower climb 3",0,{-69.53,296.70,45.65},-0.271,-0.963) // 1320 / 1317
STOP(SecondCommand,Hold,L"Second jump command",0,{-85.19,273.00,49.06},-0.869,0.494) // 941 / 1242
STOP(Finish,Line,L"End of race",67)
STOP(FinalJump,Hold,L"Upper jump",0,{-106.58,201.04,-48.64},0.942,0.336) // 1105 / 1244
STOP(Summit1,Hold,L"Summit climb 1",0,{-83.27,181.63,-49.96},0.647,-0.762) // 997 / 1001
STOP(Summit2,Hold,L"Summit climb 2",0,{-75.50,170.67,-53.53},0.940,0.342) // 991 / 999
STOP(Summit3,Hold,L"Summit climb 3",0,{-71.30,141.42,-47.41},-0.499,0.867) // 1011 / 1004
STOP(Summit4,Hold,L"Summit climb 4",0,{-80.11,112.21,-32.49},-0.366,0.931) // 988 / 1023
STOP(Summit5,Hold,L"Summit climb 5",0,{-78.42,89.36,-26.96},0.914,0.406) // 1015 / 1024
STOP(Summit6,Hold,L"Summit climb 6",0,{-70.49,59.38,-28.60},0.381,-0.925) // 1021 / 1028
STOP(Summit7,Hold,L"Summit climb 7",0,{-67.45,33.58,-38.01},0.520,-0.854) // 1026 / 1030
STOP(Landing,Line,L"Upper landing",68)
STOP(SummitScene,Line,L"Summit approach",69)
STOP(Summit,ExitLine,L"Summit path",52)
// Interior. The first pair of switches can be used in either order.
STOP(Hall,Hold,L"Hall climb",0,{4.98,9.98,88.27},-0.000,1.000) // 127 / 138
STOP(Left,Hold,L"First switch climb",0,{-48.27,-9.98,134.73},-1.000,-0.000) // 285 / 293
STOP(Right,Hold,L"Second switch climb",0,{48.30,-9.98,134.98},1.000,-0.000) // 361 / 372
STOP(Switch1,Walk,L"Mysterious switch 1",0,{-72,-39.98,138.2})
STOP(Switch2,Walk,L"Mysterious switch 2",0,{72.5,-29.98,139.74})
STOP(LeftReturn,Release,L"First switch drop",0,{-48.27,-39.98,134.73},1.000,0.000) // 260 / 272
STOP(RightReturn,Release,L"Second switch drop",0,{48.30,-30.00,134.98},-1.000,0.000) // 336 / 349
// Jump from the near rim. From below, only the near wall is within 30 units.
STOP(Pit,Hold,L"Passage jump",0,{4.99,-9.98,192.20},0.000,1.000) // 404 / 417
STOP(PitClimb,Hold,L"Passage return climb",0,{4.99,19.99,192.20},0.000,-1.000) // 441 / 452
STOP(Pillar1,Hold,L"Pillar jump 1",0,{15.62,-19.99,229.98},0.000,1.000) // 2918 / 2941
STOP(Pillar2,Hold,L"Pillar jump 2",0,{9.98,-9.98,274.99},-1.000,0.000) // 2933 / 2151
STOP(Pillar3,Hold,L"Pillar jump 3",0,{-4.99,-19.99,289.97},-0.000,1.000) // 2923 / 2155
STOP(HallClimb,Hold,L"Exit climb",0,{-5.00,-9.98,328.04},-0.000,1.000) // 2100 / 557
STOP(FarDoor,ExitLine,L"Far doorway",20)
STOP(SecondHall,Hold,L"Gallery jump 1",0,{-107.46,0.00,594.54},-0.498,0.867) // 2945 / 2981
STOP(GallerySide,Hold,L"Gallery side climb",0,{-122.78,0.00,636.65},-0.865,-0.501) // 3016 / 3013
STOP(SecondHall2,Hold,L"Gallery jump 2",0,{-131.02,-9.98,638.67},-0.501,0.866) // 3012 / 2976
STOP(SecondHall3,Hold,L"Gallery jump 3",0,{-147.00,-19.99,664.09},-0.500,0.866) // 1896 / 2161
STOP(GalleryDrop,Release,L"Gallery drop",0,{-212.40,-9.98,765.59},-0.965,0.262) // 753 / 766
STOP(GalleryClimb,Hold,L"Gallery climb 1",0,{-252.16,19.99,777.94},0.258,0.966) // 815 / 1912
STOP(GalleryClimb2,Hold,L"Gallery climb 2",0,{-263.06,0.00,787.69},-0.966,0.258) // 1906 / 885
STOP(GalleryClimb3,Hold,L"Gallery climb 3",0,{-288.15,-19.99,785.74},-0.966,0.259) // 932 / 943
STOP(Outside,ExitLine,L"Outer walkway",22)
// Summit path. An enabled exit can be crossed by scripted movement too.
STOP(Peak,ExitLine,L"Summit",19)
