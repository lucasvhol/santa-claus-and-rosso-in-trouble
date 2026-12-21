// Hard chapter 5, "Trial" (v28): machines, fire, nothing under your feet, and at the end all of it at once.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Machine. Blades, pushers and lifts that never stop. The way goes through the works, then back over them.
level 601 like 501 time 780 face 0 name Iron Engine
open
lamps 0.14
look ridge
base iron
floor -2 -2 5 5 1 d1
rail s -2 -2 5 1
look bare
road 1 0 3 0 9 d1
mill n 0 5 1 clear
push e 0 7 1 clear
look ridge
floor -3 10 7 4 1 d1
walk PolarBear -2 11 1  1 11 1
walk Wintertroll 1 12 1  -2 12 1
sign e 3 10 1
save 3 12
# round the first wheel
fan 7.4 12 1.6
foe Yeti_Short 7.4 16 3.4 s
hop pillar d8 7.4 16 3.4
floor 11 10 4 5 2.4 d1
walk PolarBear 12 11 2.4  12 13 2.4
walk Wintertroll 12 13 2.4  12 11 2.4
foe Campfire 12.5 12 2.4 s
save 14 12
sign n 14 14 2.4
look bare
road 2.4 13 15 13 24 d1
push e 13 17 2.4 clear
mill n 13 19 2.4 clear
push e 13 21 2.4 clear
mill n 13 23 2.4 clear
look ridge
# up the shaft
lift L 13 26.4 2.4  13 26.4 13
line Raven_Elevator 10.6 26.4 6  15.4 26.4 6
line Raven_Elevator 15.4 26.4 10  10.6 26.4 10
floor 5 25 6 5 13.4 d1
walk PolarBear_Quick 6 25 13.4  9 25 13.4
walk Wintertroll 9 29 13.4  6 29 13.4
foe Yeti_Short 5 29 13.4 e
save 9 27
sign w 5 25 13.4
fan 1 27 14.2
trap A -2.8 27 15
floor -8 25 4 5 15.8 d1
foe BuildWall_FirePlace -7 26 16.8 s
foe BuildWall_FirePlace -6 28 16.8 s
walk PolarBear -8 27 15.8  -5 27 15.8
save -7 25
save 0.0 11.0 19.6
sign s -8 25 15.8
# back over the works
look bare
road 15.8 -7 24 -7 17 d1
mill n -7 22 15.8 clear
mill n -7 19 15.8 clear
look ridge
lift S -7 15.4 15.8  -2 13.4 19
line Raven_Elevator -4.6 12 19  -4.6 17 19
look bare
road 19.6 0 13 0 6 d1
push e 0 11 19.6 clear
mill n 0 9 19.6 clear
push e 0 7 19.6 clear
look ridge
trap B 0 4 20.2
fan -3.6 1.4 20.8
floor -10 0 4 4 21.6 d1
foe Wintertroll_Auto_Big -9 2 21.6 e
exit -9 1 21.6
# under the works
hop snow 4.8 8.8 0  6.6 7.2 -1
floor 8 4 3 3 -2 d1
walk PolarBear 8 5 -2  10 5 -2
b 4.8 8.8  6.6 7.2  8 4  10 4
c 8 6  10 6
# only with a dash
side
hop ground -11.6 28 15.8
hop snowS -11.6 25.4 17.4
b -11.9 27.8  -11.3 27.8  -11.6 28.4
c -11.6 28  -11.6 25.4
endside
life 10 29
fill
sign e 0.0 8.3 1.0
woods 51 45 0 -10 hills 8 vulcan 9
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Crater. Around the mouth of a volcano, always higher, always nearer to the middle.
level 602 like 502 time 680 face 0 name Cinder Basin
open
lamps 0.14
look ridge
floor -2 -2 5 5 1 d6
rail s -2 -2 5 1
road 1 0 3 0 5 d2
# the outer ring: south, then west
floor -9 6 12 3 1 d6
foe Campfire 0 7 1 s
foe Campfire -3 6 1 s
foe Campfire -3 8 1 s
foe Campfire -6 7 1 s
walk Wintertroll -1 8 1  -1 6 1
walk Wintertroll -5 6 1  -5 8 1
sign w 2 8 1
save -9 7
hop stone d5 -9 10 3.2
floor -10 12 3 9 5.2 d10
foe BuildWall_FirePlace -10 14 6.2 s
foe BuildWall_FirePlace -8 14 6.2 s
foe BuildWall_FirePlace -9 17 6.2 s
walk PolarBear -10 18 5.2  -8 18 5.2
walk PolarBear -8 15.5 5.2  -10 15.5 5.2
hop pillar d8 -12.4 16 7
save -9 20
sign e -8 20 5.2
# north
trap A -6 20.6 6
hop stone d4 -4 21.4 7.2
floor -2 20 8 3 9 d14
walk PolarBear_Quick -1 20 9  2.75 20 9
walk Wintertroll 4 22 9  -1 22 9
foe Campfire 0 21 9 s
foe Campfire 3 21 9 s
foe Yeti_Short 5 22 9 w
save 5 20
sign e 5 21 9
# east: broken to pieces
lift S 7.4 20 9  10 17.6 12
line Raven_Elevator 11 21 12  7 17 12
hop stone d4 11 15 12.8
trap B 11 12.8 13.6
hop stone d4 11 10.6 14.6
hop stone d4 9.4 9 16.4
line Raven_Elevator 13 13 15.6  9 13 15.6
# the inner ring
floor 1 8 7 3 18 d5
walk PolarBear 5 9 18  2 9 18
foe Wintertroll_Auto_Big 4 9 18 e
foe BuildWall_FirePlace 3 10 19 s
foe BuildWall_FirePlace 2 8 19 s
save 7 10
save -5.0 15.0 23.6
sign w 2 10 18
hop stone d4 -1 9 20
fan -3.6 10.6 21
hop stone d4 -5 11.4 22
road 23.6 -5 13 -5 17 d3
prop Danger_A -5.7 13.4 23.8
foe BuildWall_FirePlace -5 15 24.6 s
push e -5 16 23.6 clear
hop stone d4 -3.6 18.6 25.2
lift L -1.4 18.6 25.2  -0.4 14.6 28
line Raven_Elevator 1.4 17 28.4  -3 17 28.4
# the mouth
floor 2 12 5 5 28.8 d30
foe Campfire 3 13 28.8 s
foe Campfire 5 13 28.8 s
foe Campfire 3 15 28.8 s
foe Campfire 5 15 28.8 s
walk PolarBear_Quick 2 14 28.8  6 14 28.8
foe Wintertroll_Auto_Big 4 16 28.8 w
exit 6 14 28.8
# below the ring
hop snow 4.4 5.4 0  6.6 4.4 -1
floor 8 2 3 3 -2 d4
walk Wintertroll 8 3 -2  10 3 -2
b @1 4.4 5.4  6.6 4.4  8 2  10 2
c 8 4  10 4
# only with a dash
side
hop ground 4 4.6 18
hop snowS 4 2.1 19.4
b 3.7 4.4  4.3 4.4  4 5
c 4 4.6  4 2.1
endside
life 2 12
fill
woods 52 45 0 -10 hills 8 vulcan 11
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Nothing Below. There is hardly a floor here: what carries you turns, flips, flies or drifts.
level 603 like 503 time 840 face 0 name Nothing Below
open
lamps 0.14
fences 0.4
look works
base iron
floor -1 -1 3 3 10 d1
prop DECO_Lantern -1.35 -1.35 10
prop DECO_Lantern 1.35 -1.35 10
trap A 0 3.2 10.4
trap B 0 5.4 11
hop snow 0 7.8 11.8
lift S 0 10 11.8  0 15 14
line Raven_Elevator -2.4 12 13.6  2.4 12 13.6
hop snow 0 17.4 14.4
save 0 17.4 14.4
spin S 2.6 18.8 15
hop treeS 5.2 19.4 15.8
foe Yeti_Short 4 15.4 17 n
hop pillar d8 4 15.4 17
floor 7 18 3 3 17 d1
prop DECO_Lantern 7.35 17.65 17
prop DECO_Lantern 8.65 17.65 17
walk PolarBear 7 20.5 17  9 20.5 17
save 8 18
sign e 9 20 17
# wheels
fan 13 19 17.6
hop snow 16.6 19 18.6
save 16.6 19 18.6
trap A 18.8 18.4 19.2
fan 22.4 17 20
line Raven_Elevator 22.4 20 22  22.4 14 22
hop iceS 22.4 13 21
hop iceL 22 10.6 22
floor 21 6 3 3 23.4 d1
prop DECO_Lantern 23.35 8.35 23.4
prop DECO_Lantern 20.65 8.35 23.4
walk PolarBear_Quick 21 6 23.4  23 6 23.4
foe Campfire 22 6 23.4 s
save 22 8
sign w 21 6 23.4
# trunks and flying ice
spin L 17.8 7 24.4
hop treeS 14.4 6.4 25.4
log 26.4 12 6 8 6
save 12 6 26.4
line Raven_Elevator 10 3.6 27.6  10 8.4 27.6
trap B 6 6.4 27
spin S 3.8 7.6 27.8
hop iceS 1.6 9 28.8
lift S -0.6 9.4 28.8  -5.6 9.4 31.6
line Raven_Elevator -3 12 31.4  -3 7 31.4
floor -10 8 3 3 32 d1
walk PolarBear -10.5 8 32  -8.5 8 32
foe Yeti_Short -10 10 32 e
save -8 10
sign s -10 8 32
# the last stretch: no rest
trap A -9 5.8 32.8
trap B -9 3.6 33.4
fan -9 0 34
hop snowS -9 -3.6 35
save -9 -3.6 35
lift L -7 -4 35  -2 -6 38
line Raven_Elevator -4.6 -2.6 37.6  -4.6 -7.6 37.6
trap A 0.4 -6.4 38.6
trap B 2.6 -6.6 39.2
floor 4 -8 3 3 40.4 d1
prop DECO_Lantern 3.65 -8.35 40.4
foe Wintertroll_Auto_Big 5 -7 40.4 w
exit 5.6 -7 40.4
# the floes below
hop iceL 2.6 1 9  5 2 8
floor 7 2 3 3 7 d1
prop DECO_Lantern 6.65 1.65 7
prop DECO_Lantern 9.35 1.65 7
prop DECO_Lantern 9.35 4.35 7
walk PolarBear 7 3 7  9 3 7
jump 8 6.4 7
row b 8 6.4 9  8 6.4 12 2
b 2.6 1  5 2  7 2  9 2
c 7 4  9 4
# only with a dash
side
hop ground 25.9 7.6 23.4
hop snowS 25.9 10 25
b 25.6 7.4  26.2 7.4  25.9 8
c 25.9 7.6  25.9 10
endside
life 0 17.4
row a 0 10 13.4  0 15 15.8 4
row a 1.8 18.4 15.8  3.6 19 16.2 2
row a 10.8 19 18  15 19 18.8 4
row a 19.8 17.8 20.4  24 16.6 21 4
row a 22.4 14.8 21.4  22.4 11.8 22.4 3
row a 19.4 7 24.6  16.4 7 25 3
row a 11 6 26.4  8.4 6 26.4 4
row a 5 7 27.8  2.6 8.4 28.6 3
row a -1 9.4 29.8  -5 9.4 32 6
row a -9 1.6 34.4  -9 -1.6 34.4 3
row a -6 -4.4 36.2  -2.6 -5.8 38 4
fill
sign s 22.7 17.0 20.1
sign e 0.0 17.7 14.4
woods 53 40 0 -6 hills 10 vulcan 9
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Last Trial. Once more through all of it: the tower, the ice, the lifts, the fortress, the machine. Then the summit.
level 604 like 504 time 820 face 0 name The Last Trial
open
lamps 0.16
look ridge
floor -2 -2 5 5 1 d6
rail s -2 -2 5 1
road 1 0 3 0 5 d2
# the tower
floor -2 8 5 5 13 d17
floor -3 6 7 1 1 d6
walk Wintertroll -2 6 1  2 6 1
sign w -2 6 1
ring -2 8 5 5 stone 1 4 2 3 1.8 d2
trap A -1 13 10.2
hop stone d2 1 13 11.6
foe Yeti_Short -6 11 8 e
hop pillar d8 -6 11 8
walk PolarBear -1 9 13  1 9 13
walk Wintertroll 0.5 10.5 13  -1.5 10.5 13
save 2 12
sign e 2 9 13
# the ice
base snow
hop iceL 4.8 10 13.4
hop iceS 6.8 10.6 14.2
floor 9 9 5 4 15 ice
floor 8 8 7 6 15 d20
walk PolarBear_Quick 9.5 10 15  13.5 10 15
walk PolarBear 13 12 15  9 12 15
foe Snowman_Standing 14 13 15 s
spike dark 11 9 15 s
spike dark 12 12 15 s
save 13 8
sign e 14 9 15
spin S 16.8 10 15.8
hop treeS 19.2 10.6 16.6
hop iceS 21.2 11.8 17.6
# the lifts
lift L 21.4 14 17.6  21.4 19.6 24
line Raven_Elevator 19 16 22  24 16 22
line Raven_Elevator 24 18 24.6  19 18 24.6
floor 19 22 5 4 24.4 d30
walk PolarBear 20 24 24.4  22 24 24.4
walk Yeti_Little 22 24 24.4  20 24 24.4
foe Snowman_Standing 23 25 24.4 w
save 20 22
sign w 19 22 24.4
lift S 17.2 24 24.4  11.4 24 28
line Raven_Elevator 14.6 26.4 27.6  14.6 21.4 27.6
# the fortress
base stone
floor 2 22 8 5 28.6 d34
walk Wintertroll 6 23 28.6  4 23 28.6
walk Wintertroll 4 25 28.6  8 25 28.6
walk PolarBear 6 22 28.6  6 26 28.6
foe Wintertroll_Auto_Big 3 24 28.6 e
foe Campfire 5 24 28.6 s
foe Campfire 7 24 28.6 s
foe Yeti_Short 2 26 28.6 e
save 8 22
sign w 2 22 28.6
hop stone d4 0 23 30.4
floor -7 22 6 2 32 d3
hop stone d8 -4.5 22.5 28
foe BuildWall_FirePlace -2 22 33 e
foe BuildWall_FirePlace -4 23 33 e
foe BuildWall_FirePlace -6 22 33 e
hop pillar d8 -4.5 25.4 33.6
# the machine
base iron
save -7 23
sign s -7 22 32
look bare
road 32.6 -7 20 -7 14 d1
mill n -7 18 32.6 clear
push e -7 16 32.6 clear
look ridge
trap B -7 12 33.2
fan -7 8.6 34
trap A -5.6 5 34.8
lift S -3.6 4.4 35  -0.6 4.4 40
line Raven_Elevator -2 7 38.6  -2 2 38.6
# the summit
base stone
hop stone d3 1.6 5.4 41
floor 3 4 6 6 42.6 d13
rail e 8 4 6 42.6
rail s 3 4 6 42.6
save -7.0 14.0 32.6
save 3 6
walk PolarBear_Quick 4.75 5 42.6  7 5 42.6
walk PolarBear 7 7 42.6  4.75 7 42.6
walk Wintertroll 4 8 42.6  7 8 42.6
foe Wintertroll_Auto_Big 6 6 42.6 w
foe Campfire 4.5 6 42.6 s
foe Campfire 7 9 42.6 s
hop stone d3 8 11 44.4
hop stone d3 10 12 46.4
exit 12 13 48
# beside the ice
base snow
hop iceL 10 5.6 13.6  12.4 4.2 12.6
floor 14 2 3 3 11.6 d8
walk PolarBear 14 3 11.6  16 3 11.6
b 10 5.6  12.4 4.2  14 2  16 2
c 14 4  16 4
# only with a dash
side
hop ground 26.4 23 24.4
hop snowS 26.4 20.5 26
b 26.1 22.8  26.7 22.8  26.4 23.4
c 26.4 23  26.4 20.5
endside
life 23 22
fill
sign e -3.2 4.7 35.7
woods 54 45 0 -10 hills 12 vulcan 9
)PLAN",
