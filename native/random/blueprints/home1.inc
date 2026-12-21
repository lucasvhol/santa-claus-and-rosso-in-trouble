// Homeward, chapter 1, "Dusk Over Town": the last chimney, and out of town at sunset. Gentle; the town gets smaller behind you.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Last Chimney. It starts on the last roof, goes down into the market square and up its clock tower.
level 601 like 201 time 1140 face 0 name The Last Chimney
mixed
lamps 0.02
look roofs
base stone
floor -1 -1 3 3 10 d8
prop Kamin 1 1 10
road 10 0 2 0 5 d3
plat 10 0 6.6 4
roof house 0 7.85 10 0 bare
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
save 7.0 30.0 7.0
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
save -7.0 39.0 11.8
save -13 29
# ---- the second act (v51)
base stone
look roofs
hop pillar d8 -15.2 28.6 13.4
hop pillar d8 -17.3 29.4 14.6
plat 15.2 -21.5 29 4 e
roof house -20.25 29 15.2 1 bare
hop pillar d8 -23.2 28.6 16.4
plat 17 -27.4 29 4 e
roof house -26.15 29 17 1 bare
look street
road 17.4 -29.1 29 -33.1 29 d6
walk Wintertroll -31.1 29 17.4  -33.1 29 17.4
look bare
road 17.4 -33.1 30 -33.1 33 d6
push e -33.1 31 17.4 clear
look street
look yard
floor -35.1 34 5 5 17.4 d8
save -23.2 28.6 16.4
save -34.1 35
walk PolarBear -35.1 38 17.4  -32.1 38 17.4
walk Wintertroll -32.1 37 17.4  -35.1 37 17.4
foe Campfire -31.1 38 17.4 s
look street
road 17.4 -36.1 37 -40.1 37 d6
walk Wintertroll -37.1 37 17.4  -39.1 37 17.4
lift S -42.3 37 17.6  -47.3 37 21.8
line Raven_Elevator -44.8 34.5 21.1  -44.8 39.5 21.1
look roofs
road 22.2 -49.6 37 -51.6 37 d6
plat 22.8 -56.6 37 5 e
roof house -56.1 37 22.8 1 bare
roof house -53.77 37 22.8 1 bare
hop pillar d8 -58.3 37.4 24
hop pillar d8 -60.5 36.6 25.2
look yard
road 25.6 -62.7 37 -66.7 37 d6
walk Wintertroll -64.7 37 25.6  -66.7 37 25.6
floor -70.7 35 4 5 25.6 d8
save -50.6 37.0 22.2
save -68.7 38
save -69.7 56.2 29.0
look street
look bare
road 25.6 -69.7 40 -69.7 45 d6
push e -69.7 43 25.6 clear
look street
walk Wintertroll -69.7 42 25.6  -69.7 45 25.6
look roofs
hop pillar d8 -69.3 47.1 26.8
hop pillar d8 -70 49.3 28
plat 28.6 -69.7 51 4
roof house -69.7 52.25 28.6 0 bare
look yard
look bare
road 29 -69.7 55.2 -69.7 58.2 d6
mill n -69.7 56.2 29 clear
look yard
hop stone d4 -69.3 60.3 30.2
hop stone d4 -70 62.5 31.4
floor -71.7 64.6 5 5 32 d8
prop DECO_Lantern -72 68.9 33
prop DECO_Lantern -67.4 68.9 33
exit -69.7 66.6 32
look yard
base stone
look clearing
base snow
# v93: a side path
hop ground -28.7 36 18.4
floor -27.2 35 3 3 19.2 d6
prop DECO_Lantern -27.55 37.35 20.2
b -28.7 36  -26.2 36
c -25.2 36
look yard
base stone
# v93: a secret, only with a dash
clear -33.1 39.45
side
hop ground -33.1 40.9 17.8
c -33.1 40.9
endside
look yard
base stone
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
sign n -31.4 29.0 17.4
sign w -13.0 29.7 12.2
sign s -10.7 37.0 11.8
sign w -3.0 40.5 10.6
sign s 1.3 47.0 9.4
sign w 8.0 46.7 9.4
sign n 9.7 14.0 5.4
woods 81 50 16 -5 hills 8
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Out of Town. Past the last houses, over the frozen canal and through the old gate, into the fields.
level 602 like 202 time 1140 face 0 name Out of Town
mixed
lamps 0.03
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
save -9.0 11.0 6.2
save -11 11
look bare
road 12 -12 16 -12 20 d3
mill n -12 18 12 clear
look yard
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
spike dark 17 41 17 s
look clearing
floor 15 34 4 4 17.6 d10
save 3.0 42.0 13.4
save 13.0 43.0 17.0
save 18 35
# ---- the second act (v51)
look clearing
base grass
road 17.6 19 35 23 35 d6
walk Hedgehog 20 35 17.6  22 35 17.6
look forest
log 18.2 25 35 29 35
line Raven_Elevator 27 37.5 19.8  27 32.5 19.8
road 18.2 31.2 35 34.2 35 d6
walk Hedgehog 32.2 35 18.2  34.2 35 18.2
look clearing
floor 32.2 36 5 5 18.2 d8
save 35.2 37
walk Yeti_Little 32.2 40 18.2  35.2 40 18.2
foe Campfire 36.2 40 18.2 s
look forest
base snow
hop treeS 38.6 39.4 19.4
hop tree 41.5 38.6 20.7
spin S 44.9 39 21.5
hop treeS 47.9 39.4 22.5
road 22.5 50.3 39 54.3 39 d6
walk Yeti_Little 52.3 39 22.5  54.3 39 22.5
road 23.5 54.3 40 54.3 43 d6
spike dark 54.3 41.4 23.5 s
look clearing
floor 52.3 44 5 5 23.5 d8
save 50.3 39.0 22.5
save 54.3 45
save 54.3 64.2 26.1
walk Yeti_Little 52.3 48 23.5  55.3 48 23.5
walk Hedgehog 55.3 47 23.5  52.3 47 23.5
look forest
log 24.1 54.3 50 54.3 54
line Raven_Elevator 51.8 52 25.7  56.8 52 25.7
road 24.1 54.3 56.2 54.3 58.2 d6
road 25.1 54.3 59.2 54.3 61.2 d6
road 26.1 54.3 62.2 54.3 64.2 d6
hop ground 54.7 66.5 27.3
hop ground 54 69.1 28.5
road 29.1 54.3 71.3 54.3 74.3 d6
walk Hedgehog 54.3 72.3 29.1  54.3 74.3 29.1
log 29.7 54.3 76.3 54.3 80.3
line Raven_Elevator 51.8 78.3 31.3  56.8 78.3 31.3
look clearing
floor 52.3 82.4 5 5 30.3 d8
prop DECO_Lantern 52 86.7 31.3
prop DECO_Lantern 56.6 86.7 31.3
exit 54.3 84.4 30.3
look clearing
base snow
look clearing
base snow
# v93: a side path
hop ground 29.8 38 19.2
floor 26.3 37 3 3 20 d6
prop DECO_Lantern 28.65 39.35 21
b 29.8 38  27.3 38
c 26.3 38
look clearing
base snow
# v93: a secret, only with a dash
clear 34.2 34.55
side
hop ground 34.2 33.1 18.6
c 34.2 33.1
endside
look clearing
base snow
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
sign n 52.0 39.0 22.5
sign e 20.0 35.3 17.6
sign e -19.0 36.6 10.0
sign w 2.6 12.7 3.8
sign n 5.7 4.0 6.0
woods 82 60 12 -6 hills 12
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Old Trail. Back through the woods of the first journey, with the great turning trunk in the middle.
level 603 like 203 time 1320 face 0 name The Old Trail
mixed
lamps 0.03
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
walk Hedgehog 14 9 4  14 10 4  15 10 4
hop treeS 19.2 10.6 5.2
hop tree 21 12.6 6.8
hop treeS 19.6 14.8 8.2
hop treeB 16.6 15.8 9.6
spin G 9.8 17 10.4
base snow
look clearing
floor 1 15 4 5 11 d12
walk Yeti_Little 1 19 11  3 19 11
save 16.6 15.8 9.6
save 3 15
look forest
road 11 0 17 -4 17 -4 21 d11
spike dark -4 19 11 s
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
save 10.0 39.0 18.4
save 16 28
# ---- the second act (v51)
look forest
base snow
hop treeS 18.4 28.4 21.2
hop tree 21.3 27.6 22.5
spin L 25.2 28 23.3
hop treeB 29.5 28.4 24.3
log 24.9 32.4 28 36.4 28
line Raven_Elevator 34.4 30.5 26.5  34.4 25.5 26.5
look clearing
floor 38.5 26 5 5 25.5 d8
save 39.5 29
walk Yeti_Little 42.5 30 25.5  42.5 27 25.5
foe Campfire 42.5 26 25.5 s
look forest
road 25.5 41.5 31 41.5 35 d6
spike dark 41.5 33.4 25.5 s
hop ground 41.9 37.4 26.7
hop ground 41.1 39.9 27.9
lift S 41.5 42.3 28.1  41.5 47.3 32.3
line Raven_Elevator 39 44.8 31.6  44 44.8 31.6
road 32.7 41.5 49.6 41.5 52.6 d6
walk Yeti_Little 41.5 51.6 32.7  41.5 52.6 32.7
log 33.3 43.5 52.6 47.5 52.6
line Raven_Elevator 45.5 55.1 34.9  45.5 50.1 34.9
look clearing
floor 49.6 50.6 5 5 33.9 d8
save 41.5 49.6 32.7
save 50.6 52.6
walk Yeti_Little 53.6 54.6 33.9  53.6 51.6 33.9
look forest
road 33.9 54.6 52.6 57.6 52.6 d6
walk Hedgehog 55.6 52.6 33.9  57.6 52.6 33.9
spin S 60.4 52.6 34.7
hop ground 63.4 52.2 35.9
hop ground 66 52.9 37.1
road 37.7 68.2 52.6 72.2 52.6 d6
spike dark 70.6 52.6 37.7 s
fan 75.8 52.6 38.4
log 38.3 76.2 56.6 76.2 60.6
line Raven_Elevator 73.7 58.6 39.9  78.7 58.6 39.9
look clearing
floor 74.2 62.7 5 4 38.9 d8
save 68.2 52.6 37.7
save 76.2 63.7
walk Yeti_Little 74.2 65.7 38.9  77.2 65.7 38.9
look forest
road 38.9 76.2 66.7 76.2 68.7 73.2 68.7 d6
hop treeS 72.2 71.0 40.1
hop tree 71.5 74.0 41.4
hop treeB 72.2 77.6 42.7
exit 72.2 77.6 42.7
look clearing
base snow
look clearing
base snow
# v93: a side path
hop ground 51.6 57 34.9
floor 50.6 58.5 3 3 35.7 d6
prop DECO_Lantern 52.95 58.15 36.7
b 51.6 57  51.6 59.5
c 51.6 60.5
look clearing
base snow
# v93: a secret, only with a dash
clear 51.6 49.15
side
hop ground 51.6 47.7 34.3
c 51.6 47.7
endside
look clearing
base snow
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
sign n 75.5 52.6 38.5
sign e 41.5 50.9 32.7
sign s 14.3 37.0 18.4
sign e 8.0 39.5 17.8
sign n 6.7 26.0 15.0
sign e -4.0 23.6 12.4
sign n 18.9 10.6 5.2
sign e 2.0 4.3 2.0
woods 83 60 0 -9 hills 16 giants 14
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Watchtower. The last tower on the edge of the land: from its top you see all of the way so far.
level 604 like 204 time 1680 face 0 name The Watchtower
mixed
lamps 0.04
look forest
base snow
floor -1 -1 3 3 4 d8
road 4 0 2 0 7 d8
walk Yeti_Little 0 4 4  0 7 4
road 5 1 7 4 7 d9
look bare
road 6 5 7 5 11 d9
push e 5 9 6 clear
look forest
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
look bare
road 26 10 21 14 21 d2
mill e 12 21 26 clear
look yard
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
spike dark 26 34.6 27.8 s
hop ground 19.8 36 28.8
hop groundS 17.8 34.6 29.8
look clearing
floor 13 32 4 4 30.2 d14
save 26.0 33.0 27.8
save 14 35
# ---- the second act (v51)
look ridge
base snow
road 30.2 14 36 14 41 d6
walk Yeti_Little 14 38 30.2  14 41 30.2
trap A 14 43 30.6
road 31 14 45.3 14 48.3 d6
spike dark 14 47.7 31 s
log 31.6 12 48.3 8 48.3
line Raven_Elevator 10 45.8 33.2  10 50.8 33.2
look clearing
floor 1.9 46.3 5 5 32.2 d8
save 4.9 49.3
walk PolarBear 1.9 46.3 32.2  1.9 49.3 32.2
foe Campfire 1.9 50.3 32.2 s
look ridge
look bare
road 32.2 2.9 51.3 2.9 55.3 d6
push e 2.9 53.3 32.2 clear
look ridge
hop ground 2.6 57.6 33.4
hop ground 3.3 60.2 34.6
base stone
look yard
road 35.2 2.9 62.4 2.9 64.4 d6
hop stone d2 2.9 65.4 36.4
hop stone d2 4.9 65.4 37.6
lift S 5.9 66.4 38.8  5.9 70.4 41.2   # v93: up the side
hop stone d2 4.9 71.4 42.4
hop stone d2 2.9 71.4 43.6
row a 5.9 66.4 38.8  5.9 70.4 41.2 5
floor 0.9 66.4 5 5 44.8 d15.6
foe Campfire 0.9 66.4 44.8 s
save 2.9 62.4 35.2
save 2.9 70.4
look bare
road 44.8 2.9 71.4 2.9 75.4 d3
mill n 2.9 73.4 44.8 clear
look yard
look ridge
base snow
log 45.4 2.9 77.4 2.9 81.4
line Raven_Elevator 0.4 79.4 47  5.4 79.4 47
road 45.4 2.9 83.6 2.9 86.6 d6
walk Yeti_Little 2.9 84.6 45.4  2.9 86.6 45.4
look clearing
floor 0.9 87.6 5 5 45.4 d8
save 1.9 88.6
save -14.5 90.6 46.6
save -27.0 92.6 53.8
walk PolarBear 0.9 91.6 45.4  3.9 91.6 45.4
look ridge
look bare
road 45.4 -0.1 90.6 -5.1 90.6 d6
push n -1.1 90.6 45.4 clear
look ridge
spike dark -4.5 90.6 45.4 s
trap A -7.1 90.6 45.8
trap B -9.2 90.6 46.2
road 46.6 -11.5 90.6 -14.5 90.6 d6
lift S -16.7 90.6 46.8  -21.7 90.6 51
line Raven_Elevator -19.2 88.1 50.3  -19.2 93.1 50.3
base stone
look yard
road 51.4 -24 90.6 -26 90.6 d6
hop stone d2 -27 90.6 52.6
hop stone d2 -27 92.6 53.8
fan -28 93.6 55   # v93: fan steps
fan -30 93.6 56.2   # v93: fan steps
fan -32 93.6 57.4   # v93: fan steps
hop stone d2 -33 92.6 58.6
hop stone d2 -33 90.6 59.8
row a -28 93.6 55  -32 93.6 57.4 5
floor -32 88.6 5 5 61 d15.6
exit -30 90.6 61
prop DECO_Lantern -31.7 92.3 62
prop DECO_Lantern -28.3 88.9 62
prop DECO_Lantern -31.7 88.9 62
prop DECO_Lantern -28.3 92.3 62
look clearing
base snow
look clearing
base snow
# v93: a side path
hop ground -1.5 68.4 45.8
floor -5 67.4 3 3 46.6 d6
prop DECO_Lantern -2.65 69.75 47.6
b -1.5 68.4  -4 68.4
c -5 68.4
look clearing
base snow
# v93: a secret, only with a dash
clear 6.35 68.4
side
hop ground 7.8 68.4 45.2
c 7.8 68.4
endside
look clearing
base snow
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
sign w 14.0 46.0 31.0
sign n 15.7 35.0 30.2
sign w 24.0 35.7 27.8
sign n 25.7 23.0 26.8
sign n 4.7 9.0 6.0
woods 84 60 0 -7 hills 14 giants 8
)PLAN",
