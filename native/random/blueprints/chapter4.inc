// Hard chapter 4, "Fortress" (v28): walls, courtyards with room to fight, and fires on the ramparts.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Outer Wall. Along the wall, down into the yard behind it, and out again over a road high above the first steps.
level 601 like 401 time 660 face 0 name The Outer Wall
open
lamps 0.14
look yard
floor -2 -2 5 5 1 d6
rail s -2 -2 5 1
road 1 0 3 0 5 d2
floor -4 6 9 4 1 d6
walk Wintertroll -3 7 1  3 7 1
walk Wintertroll 3 8 1  -3 8 1
foe Wintertroll_Auto 0 9 1 s
sign w -3 5 1
hop pillar d8 -6 8 2.6  -8.2 9 4.2
floor -12 8 3 3 5.6 d10
walk Wintertroll -11 8 5.6  -11 10 5.6
hop stone d4 -11 12 7.7  -11 14 9.8
floor -12 16 3 3 11.8 d16
save -11 17
sign e -10 18 11.8
# the rampart, with its fires
floor -9 16 6 2 11.8 d3
hop stone d8 -6.5 16.5 7.8
foe BuildWall_FirePlace -8 16 12.8 s
foe BuildWall_FirePlace -6 17 12.8 s
foe BuildWall_FirePlace -4 16 12.8 s
trap B -2 16.5 12.4
floor -0.5 16 4 2 13.4 d3
hop stone d8 1 16.5 9.4
walk Wintertroll 1.2 16.5 13.4  2.4 16.5 13.4
hop pillar d8 1 13.4 14.4
# the gate tower, and down into the yard
floor 4.5 15 4 4 15.2 d20
walk Wintertroll 6 15 15.2  8 17 15.2
save 5 17
sign n 8 18 15.2
floor -2 21 11 8 9 d6
walk Wintertroll 0 22 9  7 22 9
walk Wintertroll 7 24 9  0 24 9
walk PolarBear 1.5 27 9  6 27 9
foe Wintertroll_Auto_Big 3 25 9 s
foe Campfire 1 25 9 s
foe Campfire 5 25 9 s
save -1 27
sign w -2 28 9
# up the keep
hop stone d5 -4 26 11.2  -4 28 13.4  -4 30 15.6
row a -4 26 11.2  -4 30 15.6 5
floor -2 31 5 4 17.4 d22
walk Wintertroll -1 32 17.4  1 32 17.4
foe Yeti_Short 2 34 17.4 w
lift L -4.4 32.6 17.4  -9 28.4 20.4
line Raven_Elevator -7 33.4 20  -7 28.4 20
floor -14 26 4 4 20.6 d26
walk PolarBear -13 28 20.6  -11 28 20.6
save -12 26
save -13.0 12.0 21.8
sign s -14 26 20.6
# the long road home
look bare
road 20.6 -13 25 -13 18 d3
mill n -13 23 20.6 clear
push e -13 20 20.6 clear
look yard
trap A -13 16 21.2
look bare
road 21.8 -13 14 -13 9 d3
mill n -13 12 21.8 clear
look yard
foe BuildWall_FirePlace -13 10 22.8 s
hop stone d4 -11 8 22.8  -9 7 24
line Raven_Elevator -7 9.5 24.8  -7 3.5 24.8
hop snowS -7 5.6 24.6
floor -8 1 3 3 25 d5
exit -7 2 25
# under the wall
hop snow 6.4 8.6 0  8.6 10 -1
floor 11 9 3 3 -2 d4
walk Wintertroll 11 10 -2  13 10 -2
b 6.4 8.6  8.6 10  11 9  13 9
c 11 11  13 11
jump 10.4 13.4 -2
row b 10.4 13.4 0  10.4 13.4 3 2
# only with a dash
side
hop ground 10.9 16 15.2
hop snowS 10.9 18.5 16.6
b 10.6 15.8  11.2 15.8  10.9 16.4
c 10.9 16  10.9 18.5
endside
life 2 31
c 8 28  -14 29  0 34
fill
sign s -8.3 28.7 20.2
woods 41 90 8 -6 hills 5
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Long Bridge. Out beneath it, from pier to pier; up the tower at its end; and home along the top.
level 602 like 402 time 720 face 90 name The Long Bridge
open
lamps 0.14
look ridge
floor -2 -2 5 5 1 d6
rail w -2 -2 5 1
road 1 3 0 8 0 ice d4
walk Wintertroll 7 0 1  4 0 1
floor 10 -2 5 5 1 d6
walk Wintertroll 11.5 -1.5 1  13.5 -1.5 1
walk Wintertroll 13.5 1.5 1  11.5 1.5 1
foe Campfire 12 0 1 s
save 10 0 1
sign e 14 -2 1
hop pillar d8 16 0 1.8  18 1 2.8  20 0 3.8
line Raven_Elevator 17 -2 4.4  17 3 4.4
line Raven_Elevator 19 3 5.4  19 -2 5.4
floor 23 -1 3 3 4.4 ice
floor 22 -2 5 5 4.4 d9
walk PolarBear 23.5 -1.5 4.4  25.5 -1.5 4.4
walk PolarBear_Quick 25.5 1.5 4.4  23.5 1.5 4.4
save 22 0 4.4
sign e 26 2 4.4
look bare
road 4.4 27 0 32 0 d3
push n 28 0 4.4 clear
push n 30 0 4.4 clear
look ridge
# the tower at the end
floor 35 -2 5 5 22 d25
ring 35 -2 5 5 stone 2 5 2 5.6 1.6 d2
foe Yeti_Short 37 6 10 s
hop pillar d8 37 6 10
trap B 40 3 13.4
ring 35 -2 5 5 stone 14 5 2 14.6 1.6 d2
line Raven_Elevator 42 0 17.4  38.6 0 17.4
walk Wintertroll 37.5 -2 22  39.5 -2 22
walk PolarBear 38 2 22  36 2 22
foe Wintertroll_Auto_Big 35 2 22 s
save 36.0 3.0 10.4
save 37 0
sign w 35 -2 22
# home along the top
lift L 33 0 22  28 0 19.4
line Raven_Elevator 30.6 -2.6 22.4  30.6 2.6 22.4
floor 22 -2 5 5 19.4 d4
walk Wintertroll 23 -2 19.4  25 -2 19.4
walk Wintertroll 25 2 19.4  23 2 19.4
foe Yeti_Short 22 2 19.4 e
save 25 0 19.4
save 10.0 0.0 20.4
sign w 22 -2 19.4
look bare
road 19.4 21 0 14 0 d3
mill e 19 0 19.4 clear
push n 17 0 19.4 clear
mill e 15 0 19.4 clear
look ridge
floor 8 -1 5 3 20.4 d3
foe BuildWall_FirePlace 12 -1 21.4 w
foe BuildWall_FirePlace 11 1 21.4 w
foe BuildWall_FirePlace 9 0 21.4 w
trap A 5.8 0.4 21
hop stone d3 3.4 1.6 22
hop pillar d8 5 4 23
floor -2 2 4 5 23.4 d4
walk Wintertroll 0.5 3 23.4  0.5 5 23.4
walk Wintertroll -1 5 23.4  -1 3 23.4
exit -1 4 23.4
# beside the bridge
hop snow 12 4.4 0  13.4 6.4 -1
floor 15 7 3 3 -2 d4
walk Wintertroll 15 8 -2  17 8 -2
b 12 4.4  13.4 6.4  15 7  17 7
c 15 9  17 9
# only with a dash
side
hop ground 24 -5.4 19.4
hop snowS 26.4 -5.4 21
b 23.7 -5.6  24.3 -5.6  24 -5
c 24 -5.4  26.4 -5.4
endside
life 39 2
c 26 -2  -2 6
fill
woods 42 90 8 -6 hills 5
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Courtyards. Four of them, each higher, each with another host; then over the first on a road in the sky.
level 603 like 403 time 780 face 0 name The Courtyards
open
lamps 0.14
look roofs
floor -1 -1 3 3 1 d6
rail s -1 -1 3 1
road 1 0 2 0 4 d2
# the first: trolls
floor -3 5 7 7 1 d6
rail w -3 5 7 1
walk Wintertroll -2 6 1  2 6 1
walk Wintertroll 2 8 1  -2 8 1
walk Wintertroll -2 10 1  2 10 1
foe Campfire 0 8 1 s
sign n 1.5 11.6 1
hop stone d5 0 13 3.2  2 13 5.2  4 13 7.2
row a 0 13 3.2  4 13 7.2 5
floor 5 5 2 8 8 d12
foe BuildWall_FirePlace 5 9 9 s
foe BuildWall_FirePlace 6 6 9 s
save 5.5 11.4
sign e 6 5 8
# the second: bears on ice
floor 9 6 5 5 4 ice
floor 8 5 7 7 4 d9
walk PolarBear 9 7 4  13 7 4
walk PolarBear_Quick 13 10 4  9 10 4
foe Yeti_Short 14 5 4 w
spike dark 11 8 4 s
hop stone d5 16 7 6.2  16 9 8.4  16 11 10.4
look bare
floor 8 13 9 2 12.4 d17
walk Wintertroll 13 13.5 12.4  10 13.5 12.4
push n 12 13 12.4 clear
look roofs
save 15 14
sign n 8 14 12.4
# the third: throwers behind fires
floor 8 16 7 6 8.4 d13
foe Campfire 10 18 8.4 s
foe Campfire 12 18 8.4 s
foe Campfire 11 20 8.4 s
foe Yeti_Short 8 21 8.4 e
foe Yeti_Short 14 21 8.4 w
walk Wintertroll 9 19 8.4  13 19 8.4
walk PolarBear 13 17 8.4  9 17 8.4
sign w 8 16 8.4
hop stone d5 6 17 10.4  6 19 12.4  5 21 14.4
line Raven_Elevator 7 23 15  3.4 19.4 15
# the fourth: the guard
floor -3 16 7 6 16 d21
walk Wintertroll -2 17 16  2 17 16
walk Wintertroll 1 20 16  -2 20 16
walk PolarBear -2 19 16  1 19 16
foe Wintertroll_Auto_Big 0 18 16 s
save 3 19
sign s 1 16 16
# the road in the sky
hop stone d3 0 14 17.6
look bare
road 19.2 0 12 0 6 d3
mill n 0 10 19.2 clear
push e 0 8 19.2 clear
look roofs
lift L -2 6.4 19.2  -8 8 22.4
line Raven_Elevator -5 4.4 22.4  -5 10 22.4
floor -14 6 5 5 23.4 d28
walk Wintertroll -13 7 23.4  -11 7 23.4
walk PolarBear -11.5 8.5 23.4  -13.5 8.5 23.4
save -10 10
sign n -13 10 23.4
trap A -12 12.4 24
trap B -12 14.6 25
hop stone d3 -12 16.6 26
floor -14 18.5 4 4 27.6 d32
foe Wintertroll_Auto_Big -12 20.5 27.6 s
exit -12 19.5 27.6
# behind the first yard
hop snow -5.4 9 0  -7.4 11 -1
floor -11 12 3 3 -2 d4
walk Wintertroll -11 13 -2  -9 13 -2
b -5.4 9  -7.4 11  -11 12  -9 12
c -11 14  -9 14
jump -8 16.2 -2
row b -8 16.2 0  -8 16.2 3 2
# only with a dash
side
hop ground 18 18 8.4
hop snowS 18 20.5 10
b 17.7 17.8  18.3 17.8  18 18.4
c 18 18  18 20.5
endside
life 14 16
c 13 6  -3 21
fill
sign w -2.5 6.2 19.5
sign s 3.3 19.0 16.0
sign w 15.0 12.7 12.4
sign e 14.0 8.3 4.0
woods 43 95 9 -6 hills 5
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Keep. Three open halls, one on top of the other. The way up is always outside, on another side each time.
level 604 like 404 time 700 face 0 name The Keep
open
lamps 0.16
look yard
floor -2 -2 5 5 1 d6
rail s -2 -2 5 1
hop stone d4 0 4 2.6
# the first hall
floor -4 6 9 7 4 d9
walk Wintertroll -3 9 4  3 9 4
walk Wintertroll 3 9 4  -3 9 4
walk Wintertroll -3 11 4  3 11 4
foe Campfire -2 9.8 4 s
foe Campfire 2 9.8 4 s
save 0 7 4
sign w -4 12 4
# outside, in the west
ring -4 6 9 7 stone 2 3 2 6 2 d2 gap
trap B -5 13 12
ring -4 6 9 7 stone 10 1 2 13.2 1 d2 gap
line Raven_Elevator -7.4 10 12  -3.6 14.8 12
# the second hall: ice
floor -3 7 7 5 14.4 ice
floor -4 6 9 7 14.4 d3
walk PolarBear -3 8 14.4  3 8 14.4
walk PolarBear_Quick 3 11 14.4  -1.5 11 14.4
spike dark -1 9 14.4 s
spike dark 1 10 14.4 s
foe Yeti_Short 4 6 14.4 n
save -4 12 14.4
sign e 4 12 14.4
# outside, in the east
lift L 5.8 11 14.4  5.8 7 22
line Raven_Elevator 8.2 9 19  4.6 9 19
hop stone d2 7 4.4 22.8
side
hop pillar d8 10 5 24
endside
trap A 4.8 3.6 23.8
# the third hall
floor -4 6 9 7 25 d3
walk Wintertroll -3 7 25  1.5 7 25
walk PolarBear 3 9 25  -3 9 25
walk Wintertroll -3 11 25  3 11 25
foe BuildWall_FirePlace -2 9 26 s
foe BuildWall_FirePlace 2 9 26 s
foe Wintertroll_Auto_Big 0 10 25 s
save 4 6 25
sign n -2 12 25
# outside, in the north
hop stone d3 -2 14 26.6
look bare
road 28 0 15 6 15 d3
push n 2 15 28 clear
mill e 4 15 28 clear
look yard
lift S 7.4 15 28  7.4 11 33
line Raven_Elevator 10.4 13 32  6.4 13 32
hop stone d2 6 9 34
# the roof
floor -4 6 9 7 35.4 d3
walk PolarBear -3 8 35.4  1.5 8 35.4
walk PolarBear_Quick 3 11 35.4  -3 11 35.4
foe Yeti_Short -4 12 35.4 e
foe Yeti_Short -4 6 35.4 e
foe Wintertroll_Auto_Big 0 9 35.4 s
save 3.0 15.0 28.0
save 4 9
sign w -4 9 35.4
lift L -6.4 9 35.4  -10.4 2.6 39
line Raven_Elevator -11 7 38.6  -6 7 38.6
floor -12 -2 4 3 40 d44
exit -10.5 -1 40
# in the cellar
hop snow 4.6 1 0  6.6 2.6 -1
floor 9 3 3 3 -2 d4
walk Wintertroll 9 4 -2  11 4 -2
b 4.6 1  6.6 2.6  9 3  11 3
c 9 5  11 5
# only with a dash
side
hop ground -7.5 8 25
hop snowS -7.5 5.5 26.6
b -7.8 7.8  -7.2 7.8  -7.5 8.4
c -7.5 8  -7.5 5.5
endside
life 4 12
c 4 12  -4 6
fill
sign w 6.0 8.7 34.0
sign s 5.3 15.0 28.0
sign n 4.5 3.6 23.8
sign e -4 14.3 13.2
woods 44 95 9 -6 hills 5
)PLAN",
