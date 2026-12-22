// Hard 2, chapter 2, "Lantern Town" (v30): streets between houses, the roofs above them, the canal and the iron walks.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Narrow Streets. Round the corners and through the yards, where trolls leave little room.
level 601 like 401 time 660 face 0 name Narrow Streets
look street
floor -1 -1 3 3 1 d3
road 1 0 2 0 6 4 6 4 10 d3
walk Wintertroll 1 6 1  4 6 1
floor 3 11 3 3 1 d3
foe Campfire 5 13 1 s
save 4 12
look bare
road 1 6 12 9 12 9 19 d3
push e 9 16 1 clear
look street
look yard
floor 8 20 3 2 1 d3
walk Wintertroll 8 20 1  10 20 1
road 2 8 22 d3
road 3 8 23 d4
road 4 8 24 8 26 4 26 d5
walk Wintertroll 7 26 4  4 26 4
floor 1 25 3 3 4 d5
foe Campfire 1 27 4 s
save 8.0 22.0 2.0
save 2 26
look street
road 4 0 26 -3 26 -3 22 d4
foe BuildWall_FirePlace -3 24 5 s
trap A -3 20 4
look bare
road 4 -3 18 -3 15 -8 15 d4
walk Wintertroll -3 17 4  -3 15 4
mill e -6 15 4 clear
look street
floor -11 14 3 3 4 d5
save -10 15
sign n -10 16 4
look yard
look bare
road 4 -10 17 -10 20 -14 20 d4
walk Wintertroll -10 18 4  -10 20 4
push n -12 20 4 clear
look yard
road 5 -15 20 d5
road 6 -16 20 d6
road 7 -17 20 -17 15 d7
walk Wintertroll -17 19 7  -17 16 7
look roofs
hop pillar d8 -17 12.6 8  -15.2 10.8 9.4
plat 10 -14.6 5.4 4
roof house -14.6 6.65 10 0 bare
save -14.6 6.4
trap B -16.8 4 10.4
hop pillar d8 -19 5 11.4
plat 12 -23.6 5.4 3 e
roof house -22.77 5.4 12 1 bare
exit -22.6 5.4 12
# a back alley
look yard
road 1 2 12 0 12 0 15 d3
road 1 0 16 2 16 2 18 d3
foe Campfire 0 13.5 1 s
c 2 18
b 1 12  0 15  2 16
look street
road 1 11 20 14 20 14 16 d3
walk Wintertroll 12 20 1  14 20 1
life 14 16
c 14 17
b 13 20  14 18
# only with a dash
side
hop pillar -6 24.2 4.6
hop pillar -8.7 24.6 5
c -8.7 24.6
endside
fill
sign w -14.6 5.9 10.0
sign s -14.7 20.0 5.0
sign w -5.0 14.7 4.0
sign s -2.7 24.0 4.0
sign w 6.0 25.3 5.2
woods 41 50 14 -9 hills 8
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Over the Roofs. Snowy ridges and chimneys high above the town; some of the chimneys are lit.
level 602 like 402 time 660 face 0 name Over the Roofs
look roofs
floor -1 -1 3 3 8 d8
plat 8 0 3 5
roof house 0 3.5 8 0 bare
roof house 0 5.83 8 0 bare
hop pillar d8 1 8.8 9
plat 10 3.4 9.4 5 e
roof house 3.9 9.4 10 1 bare
roof house 6.23 9.4 10 1 bare
line Raven_Elevator 5 7 11  5 12 11
hop pillar d10 9 10 11.4  11 11.4 12.4
floor 13 11 3 2 13 d9
save 14 12
road 13 14 13 14 17 d3
foe BuildWall_FirePlace 14 15 14 s
lift S 14 19.4 13  10 19.4 16
plat 16.4 5 19.4 4 e
roof house 6.25 19.4 16.4 1 bare
hop pillar d12 6.4 23.6 18.4
foe Yeti_Short 6.4 23.6 18.4 s
hop pillar d10 2.6 19 17.4
trap A 0.4 18.4 18
plat 18.4 -2 14.6 5
roof house -2 15.1 18.4 0 bare
roof house -2 17.43 18.4 0 bare
line Raven_Elevator -4.6 16 19.4  0.6 16 19.4
floor -3 10 3 3 18.4 d12
save 2.6 19.0 17.4
save -2 11
hop pillar d10 -5 9 16.4
foe BuildWall_FirePlace -5 11.2 17.4 s
hop pillar d10 -7 10.6 14.4
look bare
road 13 -9 11 -12 11 -12 15 d4
walk Wintertroll -10 11.5 13  -12 11.5 13
mill n -12 13 13 clear
look roofs
floor -13 16 3 2 13 d9
save -12 17
plat 13.6 -12 19.6 6
roof house -12 20.52 13.6 0 bare
roof house -12 22.85 13.6 0 bare
line Raven_Elevator -14.6 21.6 14.6  -9.4 21.6 14.6
hop pillar d12 -10 25.6 14.6
lift L -7.4 26 15  -2 26 17
road 17.4 0 26 0 30 3 30 d4
foe BuildWall_FirePlace 0 28 18.4 s
trap B 5.2 30 18
plat 18.4 7.2 30 4 e
roof house 8.45 30 18.4 1 bare
save -10.0 25.6 14.6
save 8.2 30
hop pillar d10 12 30.6 19.6  13.6 32.4 21
plat 21.6 13.4 35 4
roof house 13.4 36.25 21.6 0 bare
exit 13.4 37 21.6
# the roofs next door
plat 13.4 17.2 11.4 5 e
roof house 17.7 11.4 13.4 1 bare
roof house 20.03 11.4 13.4 1 bare
hop pillar d10 22.6 12.4 14.4
b 18 11.4  19.7 11.4
c 22.6 12.4
# the lower roofs
hop pillar d6 3 1 6.6
plat 6 5.4 1.6 4 e
roof house 6.65 1.6 6 1 bare
hop pillar d6 10 2.6 6.6
jump 10 5 6
hop pillar d8 11.4 7.2 11.6
b 3 1  10 2.6  11.4 7.2
c 6.4 1.6
# only with a dash
side
hop pillar -2.6 5.4 8.6
plat 9 -6 5.4 2 e
c -5.4 5.4
b -2.6 5.4
endside
life 9.4 30
# v97: more fights on the wide places
floor 1 31 3 1 17.4 d7
walk Wintertroll 1 30 17.4  3 30 17.4
line Raven_Elevator 11.5 16 14.3  16.5 16 14.3
line Raven_Elevator -2.5 27 18.7  2.5 27 18.7
fill
sign n 11.7 30.6 19.6
sign e -12.0 21.6 13.6
sign n -12.3 13.0 13.0
sign w -3.0 10.7 18.4
sign s -1.7 17.1 18.4
sign w 10.4 19.1 15.7
sign n 13.7 14.0 13.0
sign e 1.0 9.1 9.0
woods 42 30 26 -9 hills 8
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Canal. From bank to bank over floes, ferries and bridges.
level 603 like 403 time 660 face 0 name Frozen Canal
look street
floor -1 -1 3 3 2 d5
look bare
road 2 2 0 6 0 6 5 d5
push e 6 3 2 clear
look street
hop iceS 8.2 5 1.6  10 6.4 1.6
hop iceL 12 7.4 2
road 2.6 14 7 14 12 d6
walk Wintertroll 14 10.5 2.6  14 12 2.6
floor 13 13 3 2 2.6 d6
save 14 14
lift S 11.4 14 2.6  7.4 14 2.6
line Raven_Elevator 9.4 11.4 4  9.4 16.6 4
road 2.6 5 14 2 14 2 18 d6
walk Wintertroll 4 14 2.6  2 14 2.6
save 2 17
trap A 2 20.2 2.6
trap B 2 22.6 2.6
look yard
look bare
road 2.6 2 25 2 29 6 29 d6
mill n 2 27 2.6 clear
look yard
walk Wintertroll 3 29 2.6  5 29 2.6
floor 7 28 3 2 2.6 d6
foe Campfire 9 28 2.6 s
save 7 29
road 3.6 10 29 d6
road 4.6 11 29 d6
look bare
road 5.6 12 29 17 29 d2
push n 14 29 5.6 clear
look yard
hop pillar d10 19.4 29 6.6
road 7 21 29 21 22 d3
foe BuildWall_FirePlace 21 26 8 s
walk Wintertroll 21 8 3.4  23 8 3.4
save 21 23
lift S 21 19.8 7  21 14.4 4
line Raven_Elevator 18.4 17 7  23.6 17 7
look bare
road 3.4 21 12 21 8 24 8 d6
mill n 21 10 3.4 clear
look yard
floor 25 7 2 2 3.4 d6
save 25 8
hop iceS 26.6 4.4 4
trap A 24.4 2.9 4.4
road 5 22 2 18 2 d6
walk Wintertroll 21 2 5  19 2 5
floor 15 1 3 3 5 d7
exit 16 2 5
# along the water
look street
hop iceL 8.6 8.4 1
hop iceS 8.6 10.4 0.6
road 0.6 6 10 3 10 3 7 d4
c 3 7
b 8.6 8.4  8.6 10.4  5 10
look yard
road 2.6 16 13 17 13 17 10 d5
walk Wintertroll 17 12 2.6  17 10 2.6
c 17 10
life 17 11
b 16 13  17 12
# only with a dash
side
hop iceS -0.8 17 3.4
hop iceL -3.8 17 4
c -3.8 17
endside
# v97: more fights on the wide places
floor 5 -1 2 1 2 d7
walk Wintertroll 5 0 2  6 0 2
line Raven_Elevator 18.5 29 8.3  23.5 29 8.3
floor 13 30 3 1 5.6 d7
walk Wintertroll 13 29 5.6  15 29 5.6
floor 2 8 1 3 0.6 d7
walk Yeti_Little 3 8 0.6  3 10 0.6
fill
sign w 24.4 2.6 4.4
sign e 21.0 10.3 3.4
sign s 19.7 29.0 6.6
sign e 2.0 27.3 2.6
sign n 3.7 14.4 3.8
sign w 14.0 10.7 2.6
woods 43 50 16 -9 hills 8
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Iron Walk. Grated ways and windmills above the roofs of the town.
level 604 like 502 time 720 face 0 name The Iron Walk
look roofs
base stone
floor -1 -1 3 3 10 d8
base iron
look bare
road 10 0 2 0 8 3 8
rail w 0 2 2 10
mill n 0 5 10 clear
look roofs
rail n 0 8 3 10
fan 6.4 8 10.6
look bare
road 11 10 8 13 8 13 12
push e 13 10 11 clear
base stone
look roofs
floor 12 13 3 2 11 d11
walk Wintertroll 1 8 10  3 8 10
save 13 14
base iron
lift S 13 16.6 11  17 19 14
line Raven_Elevator 17.4 16 13  13 20.4 13
road 14.6 19 19 19 24 15 24
walk Wintertroll 19 22 14.6  19 24 14.6
rail n 16 24 4 14.6
mill e 17 24 14.6 clear
trap A 13 24 15
trap B 10.6 24 15.4
base stone
floor 6 23 3 2 15.4 d14
foe Yeti_Short 6 24 15.4 e
save 17.0 24.0 14.6
save 7 23
base iron
look bare
road 15.4 7 22 7 18 3 18
push e 7 20 15.4 clear
look roofs
line Raven_Elevator 5 16 17  5 20 17
fan -0.2 18 16
hop pillar d12 -4 18.6 17
foe Yeti_Short -4 22.6 19 s
hop pillar d12 -4 22.6 19
look bare
road 17.6 -6 18 -6 14 -9 14
mill n -6 16 17.6 clear
base stone
look roofs
floor -12 13 3 3 17.6 d16
walk Wintertroll -12 15 17.6  -10 15 17.6
save -10 13
base iron
road 17.6 -11 12 -11 10
trap A -11 8 18
fan -11 4.6 18.4
look bare
road 18 -11 1 -11 -3 -7 -3
walk Wintertroll -11 -1 18  -11 -3 18
push n -9 -3 18 clear
base stone
look roofs
floor -6 -4 3 3 18 d14
exit -5 -3 18
# the yards below
look yard
hop pillar d6 2.6 -0.6 8
hop pillar d6 4.6 0.8 6
road 4 7 1 10 1 10 4 d5
road 4 11 1 14 1 14 3 d5
walk Wintertroll 8 1 4  10 1 4
jump 10 4 4
b 2.6 -0.6  4.6 0.8  9 1
c 10 2
look roofs
hop pillar d8 11.6 5.6 10
# only with a dash
side
hop pillar d8 16.8 14 12
hop pillar d8 19.6 14.6 12.6
c 19.6 14.6
endside
life 8 24
# v97: more fights on the wide places
floor 14 8 1 3 11 d7
walk Wintertroll 13 8 11  13 10 11
line Raven_Elevator -8.5 18 18.9  -3.5 18 18.9
fill
sign e -11.0 -0.7 18.0
sign s -3.7 18.6 17.0
sign w 5.0 17.7 15.4
sign w 19.0 21.7 14.6
woods 44 30 26 -9 hills 8
)PLAN",
