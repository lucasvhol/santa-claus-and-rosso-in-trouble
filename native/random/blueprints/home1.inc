// Homeward, chapter 1, "Last Rounds" (v50): the last chimney, and out of town at sunset. Gentle; the town gets smaller behind you.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Last Chimney. It starts on the last roof, goes down into the market square and up its clock tower.
level 601 like 201 time 600 face 0 name The Last Chimney
mixed
look roofs
base stone
floor -1 -1 3 3 10 d8
prop Kamin 1 1 10
road 10 0 2 0 5 d3
plat 10 0 6.6 4
hop pillar d8 0 10.8 9  1.8 12 7.6
look street
floor 4 11 3 2 6.4 d6
save 5 12
road 5.4 7 12 10 12 10 15 d5
walk Wintertroll 9 12 5.4  10 12 5.4  10 14 5.4
road 4.4 10 16 10 18 d4
# the market square
floor 7 19 7 6 3.4 d4
walk PolarBear 8 21.4 3.4  12 21.4 3.4
walk Wintertroll 12 23 3.4  8 23 3.4
foe Campfire 13 24 3.4 s
save 10 19
# the clock tower
floor 8 27 4 4 14.4 d14
ring 8 27 4 4 stone 0 9 2 4.6 1.2 d2
save 9 28
foe Yeti_Short 8 30 14.4 e
road 14.4 10 31 10 35 d2
line Raven_Elevator 7.5 33 16  12.5 33 16
lift S 10 37.4 14.4  10 41.6 10
look yard
road 9.4 10 44 10 47 6 47 d6
walk Wintertroll 9 47 9.4  7 47 9.4
floor 2 45 3 4 9.4 d8
save 3 46
road 9.4 1 47 -3 47 -3 43 d6
walk Wintertroll -1 47 9.4  -3 47 9.4  -3 45 9.4
hop pillar d8 -3 40.8 10.6  -5 39.6 11.6
look street
road 11.8 -7 39 -11 39 -11 35 d8
line Raven_Elevator -8.5 37 13.4  -13.5 37 13.4
trap A -11 33 12
look yard
floor -13 28 4 4 12.2 d10
exit -12 29 12.2
# a balcony over the square
hop pillar d6 15.2 21 4.8  17 22.4 6.2
floor 19 21 3 2 7 d8
foe Snowman_Standing 21 21 7 w
c 20 21  19 22
life 20 22
b 15.2 21  17 22.4
# the back yard
hop pillar d6 -3 0.4 8.6  -4.8 2 7
floor -9 2 3 3 6.2 d6
foe Campfire -9 4 6.2 s
c -8 3  -9 2
b -3 0.4  -4.8 2
# only with a dash
side
hop pillar d8 13.2 28 14.8
hop snowS 16.1 28 15.2
c 16.1 28
endside
fill
woods 81 50 16 -5 hills 8
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Out of Town. Past the last houses, over the frozen canal and through the old gate, into the fields.
level 602 like 202 time 660 face 0 name Out of Town
mixed
look street
base stone
floor -1 -1 3 3 6 d6
road 6 2 0 6 0 6 4 d6
walk Wintertroll 4 0 6  6 0 6  6 3 6
look yard
floor 5 5 4 4 5 d5
foe Campfire 8 7 5 s
save 5 8
hop iceS 6 10.2 4.4  4.6 11.8 4
hop iceL 2.6 13 3.8
lift S 0.2 13 4  -3.6 13 5
line Raven_Elevator -1.8 10.5 6.4  -1.8 15.5 6.4
road 5 -6 13 -9 13 d5
# the old gate
floor -14 11 5 5 12 d13
ring -14 11 5 5 stone 17 5 2 6.2 1.2 d2
walk PolarBear -13 14 12  -11 14 12
save -11 11
road 12 -12 16 -12 20 d3
mill n -12 18 12
trap A -12 22 12.4
# the fields
look clearing
base grass
floor -14 24 4 4 11.8 d8
walk Hedgehog -13 26 11.8  -12 26 11.8
save -11 24
road 10.8 -15 26 -18 26 d7
road 9.8 -19 26 -19 29 d6
floor -21 30 5 5 8.8 d6
walk Yeti_Little -20 33 8.8  -18 33 8.8
foe Campfire -17 30 8.8 s
save -21 30
look forest
hop treeS -19 36.3 10
hop tree -17 38 11.4
log 12 -14 38 -10 38
line Raven_Elevator -12 35.5 13.6  -12 40.5 13.6
base snow
floor -8 37 3 3 12.4 d10
save -7 38
look forest
road 13.4 -5 38 -1 38 -1 42 3 42 d8
walk Yeti_Little -2 38 13.4  -1 38 13.4  -1 41 13.4
hop treeS 5.2 43 14.6
spin S 7.8 44 15.4
hop treeS 10.4 43 16.4
road 17 13 43 17 43 17 39 d9
foe Ice_Prick_A 17 41 17 s
look clearing
floor 15 34 4 4 17.6 d10
exit 16 35 17.6
# down by the canal
look yard
hop iceS 8.6 10.6 4.4  10.4 12 4.8
base stone
floor 12 12 3 2 5.2 d5
foe Snowman_Standing 14 12 5.2 w
c 13 12  14 13
b 8.6 10.6  10.4 12
life 12 13
# a farm below the fields
look clearing
base grass
hop ground -8.8 25.6 10.6  -6.8 27 9.2
floor -5 26 3 3 8.4 d6
foe Campfire -3 28 8.4 s
c -4 27  -3 26
b -8.8 25.6  -6.8 27
# only with a dash
side
hop pillar -16 13 12.4
hop snowS -18.9 13 12.8
c -18.9 13
endside
fill
woods 82 60 12 -6 hills 12
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Old Trail. Back through the woods of the first journey, with the great turning trunk in the middle.
level 603 like 203 time 660 face 0 name The Old Trail
mixed
look forest
base grass
floor -1 -1 3 3 2 d7
road 2 0 2 0 4 3 4 d7
walk Hedgehog 1 4 2  3 4 2
log 2.6 5 4 9 4
line Raven_Elevator 7 1.5 4.2  7 6.5 4.2
look clearing
floor 11 2 5 5 3 d8
walk Yeti_Little 12 2 3  15 2 3
save 13 4
foe Campfire 11 6 3 s
look forest
road 4 14 7 14 10 17 10 d8
walk Hedgehog 14 9 4  14 10 4  16 10 4
hop treeS 19.2 10.6 5.2
hop tree 21 12.6 6.8
hop treeS 19.6 14.8 8.2
hop treeB 16.6 15.8 9.6
spin G 9.8 17 10.4
base snow
look clearing
floor 1 15 4 5 11 d12
walk Yeti_Little 1 19 11  3 19 11
save 3 15
look forest
road 11 0 17 -4 17 -4 21 d11
foe Ice_Prick_A -4 19 11 s
hop tree -4 23.3 12.4
hop treeS -2 25 13.8
log 14.4 0 25 5 25
line Raven_Elevator 2.5 22.5 16  2.5 27.5 16
look clearing
floor 7 24 3 3 15 d13
save 8 25
look forest
road 16 8 27 8 31 d9
walk Yeti_Little 8 29 16  8 31 16
log 16.6 8 33 8 37
line Raven_Elevator 5.5 35 18.2  10.5 35 18.2
hop treeS 8 39.2 17.8
road 18.4 10 39 14 39 14 35 d10
walk Hedgehog 12 39 18.4  14 39 18.4  14 37 18.4
hop tree 14 32.6 19.6
look clearing
floor 13 27 4 4 20 d12
exit 14 28 20
# the stream
look forest
hop groundS -3 0 1
hop ground -5 1.6 -0.4
look clearing
base grass
floor -9 1 3 3 -1 d4
foe Snowman_Standing -9 3 -1 e
c -8 2  -9 1
life -7 3
b -3 0  -5 1.6
# the far stumps
look forest
hop treeS 22.4 15.8 8.8  24.6 17.2 10.2
hop tree 27 18 11.6
c 24.6 17.2  27 18
b 22.4 15.8
# only with a dash
side
hop ground 17.2 4 3.4
hop snowS 20.1 4 3.8
c 20.1 4
endside
fill
woods 83 60 0 -9 hills 16 giants 14
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Watchtower. The last tower on the edge of the land: from its top you see all of the way so far.
level 604 like 204 time 780 face 0 name The Watchtower
mixed
look forest
base snow
floor -1 -1 3 3 4 d8
road 4 0 2 0 7 d8
walk Yeti_Little 0 4 4  0 7 4
road 5 1 7 4 7 d9
road 6 5 7 5 11 d9
push e 5 9 6
look yard
base stone
floor 3 12 7 4 6 d9
walk Wintertroll 4 14 6  8 14 6
foe Campfire 9 12 6 s
save 3 12
floor 4 18 6 6 26 d24
ring 4 18 6 6 stone 0 7 2 7.2 1.3 d2
line Raven_Elevator 1.5 18 13  1.5 23 13
floor 10 24 3 3 16.3 d4
save 10 24
ring 4 18 6 6 stone 16 7 2 17.6 1.3 d2
walk PolarBear 6 22 26  8 22 26
foe Campfire 9 18 26 s
save 7 19
road 26 10 21 14 21 d2
mill e 12 21 26
trap A 16 21 26.4
floor 18 20 3 3 26.8 d16
save 19 21
look ridge
base snow
road 26.8 21 21 26 21 26 25 d6
walk Wintertroll 24 21 26.8  26 21 26.8  26 24 26.8
log 27.2 26 27 26 31
line Raven_Elevator 23.5 29 28.8  28.5 29 28.8
road 27.8 26 33 26 36 22 36 d6
foe Ice_Prick_A 26 34.6 27.8 s
hop ground 19.8 36 28.8
hop groundS 17.8 34.6 29.8
look clearing
floor 13 32 4 4 30.2 d14
exit 14 33 30.2
# the wood store
look clearing
hop stone d4 11.4 13 7.2  13.2 14.6 8.6
floor 15 14 3 2 9.2 d10
foe Snowman_Standing 17 14 9.2 w
c 16 14  17 15
b 11.4 13  13.2 14.6
# the old cellar
hop stone d4 1 14 4.6  -0.8 15.6 3.2
floor -5 15 3 3 2.4 d6
foe Campfire -5 17 2.4 s
c -4 16  -5 15
life -3 17
b 1 14  -0.8 15.6
# only with a dash
side
hop stone d3 7 16 26.4
hop snowS 7 13.1 26.8
c 7 13.1
endside
fill
woods 84 60 0 -7 hills 14 giants 8
)PLAN",
