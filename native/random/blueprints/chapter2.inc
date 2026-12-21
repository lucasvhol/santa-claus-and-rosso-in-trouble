// Hard chapter 2, "Ice" (v28): frozen ground, cut trunks, and throwers who see far.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Frozen Falls. Up the terraces of a frozen river, then home over trunks and logs high above it.
level 601 like 201 time 540 face 0 name The Frozen Falls
open
lamps 0.10
look forest
base snow
floor -2 -2 5 5 1 d8
road 1 0 3 0 5 d6
floor -3 7 7 3 1 ice
floor -5 6 11 5 1 d8
walk Penguin_Walk_Only -2 8 1  3 8 1
walk Penguin_Walk_Only 3 9 1  -2 9 1
sign w -1 5.6 1
# the second terrace: a strip of ice in the aim of a snowman
floor -5 12 4 4 3.4 d10
walk Hedgehog -4 14 3.4  -2 14 3.4
floor 0 13 4 2 3.4 ice
road 3.4 -1 13 6 13 d8
road 3.4 -1 14 6 14 d8
hop treeS 3 17 5.4
foe Snowman_Standing 3 17 5.4 s
# the third
floor 7 12 4 4 5.8 d12
walk Yeti_Little 8 12 5.8  10 12 5.8
save -2.0 12.0 3.4
save 9 14
sign n 8 15 5.8
hop tree 8.4 17.7 7.6  5 18.9 9.2
spin S 1.7 19.2 11
# the spring of the river
floor -5 17 5 5 13 d20
floor -4 18 3 3 13 ice
walk Yeti_Little -5.5 19.5 13  -3.5 21.5 13
walk Yeti_Little -3.5 16.5 13  -5.5 18.5 13
save -3 19
sign s -5 17 13
# home, high over the terraces
log 13 -3 16 -3 10
line Raven_Elevator -5 13 14  -1 13 14
hop treeS -3 7.4 13.4
hop snow -0.6 5.4 13
save -0.6 5.4 13
trap B 1.8 4 13
hop treeS 4.2 2.8 13.2
log 13 4.2 1 4.2 -3
hop snowS 2.4 -4.4 12.4
hop tree -1 -5.4 11.4
exit -4 -4 10.4
# the low floes in the west
hop iceL -6.8 7.6 0  -8.6 9.6 -1
floor -12 10 3 4 -2 d6
walk Penguin_Walk_Only -11 11 -2  -11 13 -2
jump -8 13 -2
row b -8 13 -1  -8 13 3 3
b -8.6 9.6
c -12 13  -12 10
# only with a dash
side
hop ground 13.1 13.4 5.8
hop snowS 13.1 16 7.4
b 12.8 13.2  13.4 13.2  13.1 13.8
c 13.1 13.4  13.1 16
endside
c -5 21  8.4 18
life -1 -5 11.4
fill
sign w 2.4 -4.7 12.4
sign s 4.5 2.8 13.2
sign e -2.0 12.3 3.4
woods 21 60 0 -9 hills 12 giants 10
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Lake. Three islands around a rock where a great yeti throws at all that moves. The way ends on that rock.
level 602 like 202 time 600 face 0 name The Lake
open
lamps 0.10
look clearing
base snow
floor -1 -1 3 3 1 d6
road 1 0 2 0 4 d4
floor -2 6 5 1 1 ice
floor -4 5 9 3 1 d7
walk Hedgehog -3 6 1  3 6 1
sign w -4 7 1
# the rock in the middle
floor -2 15 4 4 10 d17
hop treeS -4 19.6 12
foe Yeti_Very_Long -4 19.6 12 s
# floes to the west
hop iceL -6.4 6.6 1  -8.8 8.4 1
hop iceS -10.4 10.4 1.6
floor -14 13 5 4 2 ice
floor -15 12 7 6 2 d8
side
floor -10 14 1 2 5 d3
floor -13 15 2 1 5 d3
endside
walk Yeti_Little -14.5 12 2  -11.5 12 2
walk Yeti_Little -11 17 2  -14 17 2
save -14 14
sign n -11 17 2
# to the north
log 3 -12 19 -12 22
hop iceS -10.2 23.4 4
trap A -8 24.2 4.6
hop iceL -5.3 25 5.2
floor -3 24 6 4 6 d12
walk Penguin_Walk_Only -2 25 6  2 25 6
walk Penguin_Walk_Only 2 25 6  -2 25 6
side
floor -1 23 2 1 9 d3
endside
save 0 27
sign e 2 24 6
# to the east, on trunks
hop treeS 4.5 25 6.8
spin S 7.5 23.8 7.2
hop treeS 10.6 21.8 7
trap B 11.6 19.6 7.2
floor 10 12 5 6 7 d13
floor 11 13 3 4 7 ice
walk Yeti_Little 11.5 12.5 7  13.5 15.5 7
walk Yeti_Little 13 13 7  11 16 7
foe Snowman_Standing 14 12 7 w
save 10 14
sign w 10 12 7
# and up to the rock
hop iceL 8 13.4 8
trap A 5.8 14.6 8.8
hop iceS 3.4 15.8 9.4
exit -1 17 10
# drifting floes in the south-east
hop iceS 6.4 6 0.4
hop iceL 8.8 5.2 -0.4
hop treeB 12 6 0
walk Hedgehog 11.4 6 0  12.6 6 0
b 6.4 6  8.8 5.2  12.6 6.5  11.5 5.5
c 12 6
# only with a dash
side
hop ground -17.7 15 2
hop iceS -17.7 17.4 3.6
b -18 14.8  -17.4 14.8  -17.7 15.4
c -17.7 15  -17.7 17.4
endside
life 12 6 0
fill
sign e -12.0 22.3 3.0
woods 22 70 0 -9 hills 16 giants 8
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Snowball Hill. Back and forth up a hill while they throw from the next ledge; then around the back of it.
level 603 like 203 time 660 face 0 name Snowball Hill
open
lamps 0.10
look clearing
base snow
floor -1 -2 3 4 1 d6
road 1 0 2 0 4 d4
floor -5 5 11 4 1 d7
walk Penguin_Walk_Only -3 6 1  4 6 1
walk Yeti_Little 4 7 1  0 7 1
sign e 2.4 4.6 1
# the second ledge
hop stone d5 7 8 3
floor -3 10 7 1 5 ice
floor -5 9 11 3 5 d6
foe Snowman_Standing 1 9 5 s
walk Hedgehog 3 11 5  -3 11 5
spike dark -2 10.6 5 s
foe Ice_Prick_B 2 9.6 5 s
save -4 8 1
save -5 10
# the third: broken in the middle
hop stone d5 -7 11 7
floor -5 12 4 3 9 d6
floor 0 12 6 3 9 d6
walk Yeti_Little 2.5 13.5 9  4.5 13.5 9
foe Snowman_Standing -3 14 9 e
# the top
hop stone d5 7 14 11
floor -3 16 7 2 13 ice
floor -5 15 11 4 13 d19
foe Snowman_Standing 3 16 13 e
foe Yeti_Short -5 15 13 e
walk Yeti_Little 2 17 13  -3 17 13
save 1.0 12.0 9.0
save 4 17
sign n -2 18 13
# around the back, downhill
hop tree -2.4 21 12
spin L 1.6 22.4 11.4
hop treeS 5.4 22.6 11.8
trap A 7.6 21.6 12
floor 10 17 4 6 12 d18
floor 11 18 2 4 12 ice
walk PolarBear 10 18 12  10 19.5 12
foe Snowman_Standing 13 22 12 w
save 12 19
save 10.0 5.0 11.0
sign s 10 17 12
road 11.4 11 16 11 9 ice d4
line Raven_Elevator 13.4 13.5 12.4  8.6 13.5 12.4
line Raven_Elevator 8.6 10.5 12.4  13.4 10.5 12.4
floor 9 5 4 4 11 d17
walk Yeti_Little 11 7 11  12 8 11
walk Yeti_Little 12 6 11  10 8 11
hop treeS 9.4 2.4 9.4
trap B 7.4 1.2 8.4
hop tree 5 -0.6 7
exit 4.4 -4 5.4
# under the hill, in the west
hop iceS -7.2 6.2 0.4
hop iceL -9.4 7.2 -0.6
floor -14 6 4 4 -1.4 d6
walk Hedgehog -13 7 -1.4  -11 8 -1.4
jump -9.4 10 -0.4
row b -9.4 10 1  -9.4 10 4.4 3
hop snow -9.6 13 5
c -9.6 13  -14 9
b -14 6  -11 6
# only with a dash
side
hop ground 16.2 20 12
hop snowS 16.2 22.5 13.6
b 15.9 19.8  16.5 19.8  16.2 20.4
c 16.2 20  16.2 22.5
endside
life 5 -0.6 7
fill
sign n 4.7 13.0 9.0
sign e -5.0 12.3 9.0
sign w 5.0 8.7 5.0
woods 23 70 0 -9 hills 14 giants 8
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Carousel. A giant trunk turns in the middle of the forest; around it three towers, and the exit on its crown.
level 604 like 204 time 580 face 0 name The Carousel
open
lamps 0.12
look forest
base snow
floor -2 -2 5 5 1 d8
road 1 0 3 0 4 d6
floor -3 5 7 2 3.4 d9
walk Hedgehog -2 4.5 3.4  2 4.5 3.4
hop stone d6 0 7.6 5
spin G 0 13 6
# west: the first tower
floor -8.5 10 4 6 6.8 d13
floor -7.5 11 2 4 6.8 ice
walk Yeti_Little -8.5 11 6.8  -8.5 14 6.8
walk Yeti_Little -5.5 13.25 6.8  -5.5 11 6.8
foe Snowman_Standing -8.5 15 6.8 s
save -6.5 15
sign n -7.5 15 6.8
# half around, to the north
hop treeS -8 17.4 8.4
trap A -6.4 19.4 9.6
hop treeS -4.4 20.8 11
line Raven_Elevator -2.6 18.6 12.4  -2.6 23.4 12.4
hop iceS -2 21.6 12.6
floor 0 20 5 5 14 d20
floor 1 21 3 3 14 ice
walk PolarBear 0 22.5 14  0 24 14
walk Yeti_Little 4 24 14  1 24 14
foe Yeti_Short 4 20 14 w
save 2 20
sign e 4 22 14
# and to the east
spin S 6.9 22 14.8
hop treeS 9.4 19.8 15.6
log 16 10 18 10 14
line Raven_Elevator 12 16 17.2  8 16 17.2
hop iceS 10 12.6 17.2
trap B 10 10.4 18
floor 8 5 4 4 19 d25
walk PolarBear 8 5 19  11 5 19
foe Snowman_Standing 11 8 19 w
foe Snowman_Standing 8 5 19 n
save 10 7
sign w 8 8 19
# over the start
hop treeS 5.6 5.2 20.2
trap A 3.4 4.2 21.2
line Raven_Elevator 3.4 6.6 22.4  3.4 1.8 22.4
floor -2 2 4 3 22.4 d6
walk Yeti_Little -2 2 22.4  1 2 22.4
foe Snowman_Standing -2 2 22.4 n
save 0 4
# to the crown
hop iceS -1.4 6.4 23
trap B -2.6 8.6 23
hop treeS -2 10.8 22.6
hop tree 0 13.6 21
exit 0 13.6 21
# the low road
hop iceS -5 4.4 2
hop iceL -7.2 3 0.6
floor -11 1 3 4 -1 d6
walk Penguin_Walk_Only -10 2 -1  -10 4 -1
jump -9.6 5.8 -0.6
row b -9.6 5.8 1  -9.6 5.8 4.4 3
c -11 1  -11 4
b -9 1  -9 4
# only with a dash
side
hop ground 6.9 25.6 14
hop snowS 9.2 26.4 15.4
b 6.6 25.4  7.2 25.4  6.9 26
c 6.9 25.6  9.2 26.4
endside
life 10 16 16
fill
sign n -2.9 8.6 23.0
sign n -0.3 4.0 22.4
sign s 9.7 19.8 15.6
sign w 0.0 12.7 6.0
woods 24 60 0 -10 hills 14 giants 16
)PLAN",
