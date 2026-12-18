// Homeward, chapter 5, "Home" (v50): old friends, one last mountain, the lights in the valley, and the door.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Old Friends. A piece of every land on the way: the town, the lake, the storm, the workshop and the woods.
level 601 like 303 time 840 face 0 name Old Friends
mixed
# the town
look street
base stone
floor -1 -1 3 3 8 d7
road 8 0 2 0 5 4 5 d7
walk Wintertroll 1 5 8  4 5 8
hop pillar d8 6 6 9.2
plat 9.6 8 7 4 e
# the lake
look cave
base snow
hop iceL 13 8 8.6
hop iceS 15 9.6 8
floor 17 8 4 5 7.6 ice d8
walk Penguin_Walk_Only 19 12 7.6  20 12 7.6  20 9 7.6
save 18 9
cap A 19 14.3 9
cap B 17 16.4 10.6
tube 11.2 15 17 10 17
# the storm
look ridge
road 11.6 8 17 5 17 5 20 d12
push n 6 17 11.6
log 12.2 5 22 5 26
line Raven_Elevator 2.5 24 13.8  7.5 24 13.8
floor 3 28 5 4 12.8 d14
walk Yeti_Little 4 31 12.8  6 31 12.8
save 7 28
# the workshop
look works
base iron
road 13.4 8 30 12 30
hammer e 10 30 13.4
drum e M 16 30 14
row a 14.5 30 14  17.5 30 14 4
base stone
floor 20 28 4 4 14.4 d15
walk Wintertroll 22 31 14.4  23 31 14.4
save 20 29
base iron
road 15 22 32 22 36
mill n 22 34 15
# the woods
look forest
base grass
hop treeS 22 38.3 16.2
hop tree 20 40 17.6
look clearing
floor 13 39 5 4 18 d11
walk Hedgehog 14 42 18  16 42 18
save 14 40
look forest
road 18.6 12 40 8 40 8 44 d10
walk Hedgehog 10 40 18.6  8 40 18.6  8 43 18.6
hop treeS 8 46.2 19.8
hop tree 10 48 21
look home
base stone
hop pillar d8 12.4 49 22
floor 14 47 4 4 22.4 d14
exit 15 49 22.4
# a yard in the town
look yard
base stone
hop pillar d6 -3 0.6 7  -5 2 5.8
floor -9 1 3 3 5 d6
foe Snowman_Standing -9 3 5 e
c -8 2  -9 1
life -7 3
b -3 0.6  -5 2
# a ledge in the storm
look ridge
base snow
hop ground 0.8 29.6 14  -1.2 31 15.4
floor -5 30 3 2 16 d12
foe Campfire -5 31 16 e
c -4 30  -5 30
b 0.8 29.6  -1.2 31
# only with a dash
side
hop stone d3 25.2 29 14.8
hop snowS 28.1 29 15.2
c 28.1 29
endside
fill
woods 101 40 10 -6 hills 14 giants 6
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Last Mountain. The highest climb of all; from the top you can see the lights of home.
level 602 like 504 time 1200 face 0 name The Last Mountain
mixed
look ridge
base snow
floor -1 -1 3 3 4 d10
road 4 0 2 0 6 d10
foe Ice_Prick_A 0 4.4 4 s
# the foot
floor -2 9 5 5 14.2 d18
ring -2 9 5 5 stone 21 7 2 5.4 1.35 d4
walk PolarBear -1 10 14.2  1 10 14.2
save 2 13
look works
base iron
road 14.8 3 11 8 11
hammer e 6 11 14.8
trap A 10 11 15.2
look ridge
base snow
log 15.8 12 11 16 11
line Raven_Elevator 14 8.5 17.4  14 13.5 17.4
# the wall
floor 19 8 6 6 29.8 d30
ring 19 8 6 6 stone 4 5 2 17 1.35 d4
line Raven_Elevator 19 16 23  24 16 23
floor 25 14 3 3 23.8 d8
save 25 14
ring 19 8 6 6 stone 16 4 2 25.1 1.35 d4
walk Wintertroll 20 11 29.8  23 11 29.8
foe Wintertroll_Auto_Big 24 13 29.8 s
save 22 9
lift S 21 15.5 30  21 19.6 35
line Raven_Elevator 18.5 17.5 34  23.5 17.5 34
road 35.4 21 22 21 30 d9
foe Ice_Prick_A 21 27 35.4 s
log 36 19 30 15 30
line Raven_Elevator 17 27.5 37.6  17 32.5 37.6
floor 10 28 4 4 36.4 d14
save 12 30
push n 21 24 35.4
fan 12.6 23.6 37
# the summit
floor 4 23 5 5 44.8 d28
ring 4 23 5 5 stone 15 6 2 38 1.25 d4
foe Campfire 4 27 44.8 s
prop DECO_Lantern 8.3 27.3 45.8
prop DECO_Lantern 3.7 22.7 45.8
exit 6 25 44.8
# home, far below
prop House_Deco_01 0 40 27 1
prop House_Deco_02 5 43 25 2
prop House_Deco_03 10 41 26 0
prop House_Deco_04 5 49 23 3
prop House_Deco_01 12 47 24 2
prop House_Deco_03 -2 47 24 1
# a clearing at the foot
look forest
hop ground -3 0.6 3  -5 2 1.8
look clearing
base grass
floor -9 2 3 3 1.2 d7
foe Snowman_Standing -9 4 1.2 e
c -8 3  -9 2
life -7 4
b -3 0.6  -5 2
# the hermit's ledge
look ridge
base snow
hop ground -4.3 11 15.4  -6.3 12.4 16.8
floor -10 12 3 2 17.4 d14
foe Campfire -10 13 17.4 e
c -9 12  -10 12
b -4.3 11  -6.3 12.4
# only with a dash
side
hop ground 26.3 10 30.2
hop snowS 29.2 10 30.6
c 29.2 10
endside
fill
woods 102 40 0 -10 hills 22 vulcan 3 giants 6
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Lights of Home. Downhill at last: ridge, woods, fields, and the first houses.
level 603 like 202 time 660 face 0 name The Lights of Home
mixed
look clearing
base snow
floor -1 -1 3 3 34 d10
road 33 0 2 0 5 d9
road 32 0 6 0 8 d9
floor -2 9 5 4 31 d10
walk Yeti_Little -1 12 31  1 12 31
save 2 9
look ridge
hop ground 0 14.3 29.6
hop groundS 1.8 16 28
log 27.4 4 16 8 16
line Raven_Elevator 6 13.5 29  6 18.5 29
road 26.4 10 16 13 16 d9
road 25.4 13 17 13 20 d9
foe Ice_Prick_A 13 18.4 25.4 s
look forest
hop treeS 13 22.2 23.8
hop tree 14.8 24 22.2
spin L 17.9 26.2 20.8
# the first field, with a fire somebody left burning
look home
floor 20 26 5 5 19.6 d10
walk Penguin_Walk_Only 21 29 19.6  23 29 19.6
foe Campfire 20 30 19.6 s
save 24 26
road 18.6 25 28 28 28 d8
road 17.6 29 28 29 31 d8
road 16.6 29 32 29 34 d7
lift S 29 36.4 16.6  29 40.6 12
road 11.6 29 43 29 46 32 46 d7
walk Hedgehog 30 46 11.6  32 46 11.6
road 10.6 33 46 36 46 d7
road 9.6 36 47 36 50 d6
# the gate of the village
base stone
floor 34 51 5 5 8.6 d7
save 38 51
road 7.6 36 56 36 59 d6
road 6.6 36 60 40 60 d6
road 5.6 41 60 44 60 d6
floor 45 58 5 5 4.6 d6
exit 47 60 4.6
# a wood pile
look forest
base snow
hop ground -3 0 32.8  -5 1.4 31.4
look clearing
base grass
floor -9 0 3 3 30.6 d9
foe Snowman_Standing -9 2 30.6 e
c -8 1  -9 0
life -7 2
b -3 0  -5 1.4
# a shepherd's field
look forest
hop ground 22 32.8 18.2  20.4 34.6 16.8
look clearing
floor 17 36 3 3 16 d9
foe Campfire 17 38 16 e
c 18 37  17 36
b 22 32.8  20.4 34.6
# only with a dash
side
hop pillar 32 53 9
hop snowS 29.1 53 9.4
c 29.1 53
endside
fill
woods 103 70 14 -8 hills 14 giants 8
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Home. Nobody in the way any more: the green, the chapel, the lane, and Santa's own door.
level 604 like 104 time 720 face 0 name Home
mixed
look home
base stone
floor -1 -1 3 3 1 d4
road 1 0 3 0 8 d4
row a 0 4 1  0 7 1 4
floor -3 9 7 6 1 d4
foe Campfire 0 12 1 s
walk Penguin_Walk_Only -2 14 1  2 14 1
save 3 9
road 2 4 12 8 12 d4
road 3 9 12 12 12 12 14 d5
walk Hedgehog 10 12 3  12 12 3
# the chapel
floor 10 17 4 4 11.2 d11
ring 10 17 4 4 stone 17 7 2 4.2 1.1 d2
save 11 18
plat 11 15 18 5 e
hop pillar d10 20.2 18.8 9.8  22 20.4 8.4
road 7.6 24 21 27 21 27 25 d6
floor 25 26 5 4 6.6 d6
save 29 26
# the last lane
road 5.6 27 30 27 34 30 34 30 38 d5
row b 27 31 5.6  27 34 5.6 4
road 4.6 30 39 30 41 27 41 27 45 d5
row a 30 39 4.6  30 41 4.6 3
floor 24 46 7 6 3.6 d5
row a 25 47 3.6  25 50 3.6 4
row a 29 47 3.6  29 50 3.6 4
prop House_03 27 54 3
prop House_01 22 49 2.6 1
prop House_02 32.2 49 2.6 3
prop DECO_Lantern 25.4 51.3 4.6
prop DECO_Lantern 28.6 51.3 4.6
exit 27 49.5 3.6
# the old oak
look clearing
hop pillar d6 -3 0 2  -4.8 1.4 3.4
base grass
floor -9 0 3 3 4 d6
foe Snowman_Standing -9 2 4 e
c -8 1  -9 0
life -7 2
b -3 0  -4.8 1.4
# the pond
look home
base snow
hop pillar d6 31.2 28 7.6  33 29.4 9
floor 35 28 3 3 9.4 ice d8
c 36 29  37 30
b 31.2 28  33 29.4
# only with a dash
side
hop pillar d6 8 18 11.6
hop snowS 5.1 18 12
c 5.1 18
endside
fill
woods 104 60 22 -3 hills 4
)PLAN",
