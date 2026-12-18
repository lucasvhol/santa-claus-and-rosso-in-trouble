// Homeward, chapter 5, "Home" (v50): old friends, one last mountain, the lights in the valley, and the door.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Old Friends. A piece of every land on the way: the town, the lake, the storm, the workshop and the woods.
level 601 like 303 time 1560 face 0 name Old Friends
mixed
lamps 0.52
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
save 17 48
# ---- the second act (v51)
look street
base stone
road 22.4 18 48 22 48 d6
walk Wintertroll 20 48 22.4  22 48 22.4
hop stone d2 23 48 23.6
hop stone d2 23 46 24.8
hop stone d2 25 46 26
hop stone d2 27 46 27.2
hop stone d2 28 47 28.4
hop stone d2 28 49 29.6
floor 24 47 4 4 30.8 d14.4
save 27 48
look roofs
hop pillar d8 29.1 48.4 32
plat 32.6 30.8 48 4 e
look forest
base snow
hop treeS 35.2 47.6 33.6
log 34.2 37.4 48 41.4 48
line Raven_Elevator 39.4 50.5 35.8  39.4 45.5 35.8
look clearing
floor 43.5 46 5 5 34.8 d8
save 44.5 49
walk Yeti_Little 47.5 50 34.8  47.5 47 34.8
foe Campfire 47.5 46 34.8 s
look cave
cap A 46.1 51.9 36
cap B 46.9 54.6 37.2
tube 37.8 46.5 57.4 46.5 61.4
look works
base iron
road 38.4 46.5 63.4 46.5 67.4
hammer n 46.5 65.4 38.4
drum n M 46.5 71.4 39
row a 46.5 69.8 39  46.5 73 39 4
base stone
floor 44.5 75.3 5 5 39.4 d8
save 47.5 76.3
walk Penguin_Walk_Only 44.5 79.3 39.4  47.5 79.3 39.4
look ridge
base snow
road 39.4 49.5 78.3 52.5 78.3 d6
foe Ice_Prick_A 51.9 78.3 39.4 s
lift S 54.7 78.3 39.6  59.7 78.3 43.8
line Raven_Elevator 57.2 80.8 43.1  57.2 75.8 43.1
look home
base stone
road 44.2 62 78.3 69 78.3 d6
row a 62 78.3 44.2  69 78.3 44.2 8
prop DECO_Lantern 62 78.8 45.2
prop DECO_Lantern 62 77.9 45.2
prop DECO_Lantern 63 78.8 45.2
prop DECO_Lantern 63 77.9 45.2
prop DECO_Lantern 64 78.8 45.2
prop DECO_Lantern 64 77.9 45.2
prop DECO_Lantern 65 78.8 45.2
prop DECO_Lantern 65 77.9 45.2
prop DECO_Lantern 66 78.8 45.2
prop DECO_Lantern 66 77.9 45.2
prop DECO_Lantern 67 78.8 45.2
prop DECO_Lantern 67 77.9 45.2
prop DECO_Lantern 68 78.8 45.2
prop DECO_Lantern 68 77.9 45.2
prop DECO_Lantern 69 78.8 45.2
prop DECO_Lantern 69 77.9 45.2
floor 70 76.3 5 5 44.2 d8
prop DECO_Lantern 74.3 80.6 45.2
prop DECO_Lantern 74.3 76 45.2
exit 72 78.3 44.2
look home
base stone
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
level 602 like 504 time 2700 face 0 name The Last Mountain
mixed
lamps 0.56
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
save 4 25
# ---- the second act (v51)
look ridge
base snow
log 45.4 2 25 -3 25
line Raven_Elevator -0.5 22.5 47  -0.5 27.5 47
road 45.4 -5.2 25 -10.2 25 d6
push n -9.2 25 45.4
foe Ice_Prick_A -7.6 25 45.4 s
trap A -12.2 25 45.8
trap B -14.3 25 46.2
look clearing
floor -20.5 23 5 5 46.6 d8
save -17.5 26
walk PolarBear -20.5 23 46.6  -20.5 26 46.6
foe Wintertroll_Auto_Big -20.5 23 46.6 s
look ridge
road 46.6 -19.5 28 -19.5 31 d6
walk Yeti_Little -19.5 29 46.6  -19.5 31 46.6
base stone
hop stone d2 -19.5 32 47.8
hop stone d2 -17.5 32 49
hop stone d2 -16.5 33 50.2
hop stone d2 -16.5 35 51.4
hop stone d2 -16.5 37 52.6
hop stone d2 -16.5 39 53.8
hop stone d2 -18.5 39 55
hop stone d2 -20.5 39 56.2
hop stone d2 -22.5 39 57.4
floor -22.5 33 6 6 58.6 d18
foe Wintertroll_Auto -17.5 33 58.6 s
save -19.5 38
base snow
lift S -19.5 40.2 58.8  -19.5 40.2 63.6
road 64 -19.5 42.5 -19.5 46.5 d6
foe Ice_Prick_A -19.5 44.9 64 s
hop ground -19.9 48.9 65.2
hop ground -19.1 51.4 66.4
hop ground -19.9 53.9 67.6
fan -19.5 57.5 68.2
look clearing
floor -21.5 61.1 5 5 68.6 d8
save -20.5 62.1
walk PolarBear_Quick -21.5 65.2 68.6  -18.5 65.2 68.6
foe Campfire -17.5 65.2 68.6 s
look ridge
log 69.2 -23.5 64.2 -27.5 64.2
line Raven_Elevator -25.5 61.7 70.8  -25.5 66.7 70.8
road 69.2 -29.7 64.2 -33.7 64.2 d6
walk Yeti_Little -31.7 64.2 69.2  -33.7 64.2 69.2
lift S -35.9 64.2 69.4  -35.9 64.2 75.2
road 75.6 -38.2 64.2 -43.2 64.2 d6
push n -39.2 64.2 75.6
foe Ice_Prick_A -42.6 64.2 75.6 s
trap A -45.2 64.2 76
hop ground -47.7 64.5 77.2
hop ground -50.2 63.8 78.4
hop ground -52.8 64.5 79.6
look clearing
floor -59 62.2 5 5 80.2 d8
save -56 65.2
walk PolarBear -59 62.2 80.2  -59 65.2 80.2
walk Wintertroll -58 65.2 80.2  -58 62.2 80.2
look ridge
road 80.2 -58 67.2 -58 70.2 d6
foe Ice_Prick_A -58 69.6 80.2 s
log 80.8 -58 72.2 -58 77.2
line Raven_Elevator -60.5 74.7 82.4  -55.5 74.7 82.4
road 80.8 -58 79.4 -58 81.4 d6
base stone
hop stone d2 -58 82.4 82
hop stone d2 -56 82.4 83.2
hop stone d2 -55 83.4 84.4
hop stone d2 -55 85.4 85.6
hop stone d2 -55 87.4 86.8
hop stone d2 -56 88.4 88
hop stone d2 -58 88.4 89.2
hop stone d2 -60 88.4 90.4
floor -60 83.4 5 5 91.6 d16.8
exit -58 85.4 91.6
prop DECO_Lantern -56.3 87.1 92.6
prop DECO_Lantern -59.8 83.7 92.6
prop DECO_Lantern -59.8 87.1 92.6
prop DECO_Lantern -56.3 83.7 92.6
look ridge
base snow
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
level 603 like 202 time 1260 face 0 name The Lights of Home
mixed
lamps 0.60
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
save 49 60
# ---- the second act (v51)
look home
base stone
road 4.6 50 60 55 60 d6
walk Hedgehog 53 60 4.6  55 60 4.6
prop DECO_Lantern 50 60.5 5.6
prop DECO_Lantern 50 59.5 5.6
prop DECO_Lantern 52 60.5 5.6
prop DECO_Lantern 52 59.5 5.6
prop DECO_Lantern 54 60.5 5.6
prop DECO_Lantern 54 59.5 5.6
road 3.6 56 60 58 60 d6
road 2.6 59 60 61 60 d6
look clearing
base grass
floor 62 58 5 5 2.6 d8
save 63 61
walk Penguin_Walk_Only 66 62 2.6  66 59 2.6
foe Campfire 66 58 2.6 s
look forest
base snow
log 2.8 65 64 65 68
road 2.8 65 70.2 65 74.2 d6
walk Yeti_Little 65 72.2 2.8  65 74.2 2.8
prop DECO_Lantern 64.5 70.2 3.8
prop DECO_Lantern 65.5 70.2 3.8
prop DECO_Lantern 64.5 72.2 3.8
prop DECO_Lantern 65.5 72.2 3.8
prop DECO_Lantern 64.5 74.2 3.8
prop DECO_Lantern 65.5 74.2 3.8
hop treeS 64.7 76.5 2
hop treeS 65.3 79.1 1.2
plat 0.6 65 81 4
look home
base stone
road 0.2 65 85.2 65 88.2 d6
prop DECO_Lantern 64.5 85.2 1.2
prop DECO_Lantern 65.5 85.2 1.2
prop DECO_Lantern 64.5 87.2 1.2
prop DECO_Lantern 65.5 87.2 1.2
floor 63 89.2 5 5 0.2 d8
save 66 90.2
road 0.2 68 92.2 75 92.2 d6
row a 68 92.2 0.2  75 92.2 0.2 8
prop DECO_Lantern 68 92.6 1.2
prop DECO_Lantern 68 91.7 1.2
prop DECO_Lantern 70 92.6 1.2
prop DECO_Lantern 70 91.7 1.2
prop DECO_Lantern 72 92.6 1.2
prop DECO_Lantern 72 91.7 1.2
prop DECO_Lantern 74 92.6 1.2
prop DECO_Lantern 74 91.7 1.2
lift S 77.2 92.2 0.4  82.2 92.2 -2.8
road -2.4 84.5 92.2 88.5 92.2 d6
prop DECO_Lantern 84.5 92.6 -1.4
prop DECO_Lantern 84.5 91.7 -1.4
prop DECO_Lantern 85.5 92.6 -1.4
prop DECO_Lantern 85.5 91.7 -1.4
prop DECO_Lantern 86.5 92.6 -1.4
prop DECO_Lantern 86.5 91.7 -1.4
prop DECO_Lantern 87.5 92.6 -1.4
prop DECO_Lantern 87.5 91.7 -1.4
prop DECO_Lantern 88.5 92.6 -1.4
prop DECO_Lantern 88.5 91.7 -1.4
floor 89.5 90.2 5 5 -2.4 d8
save 90.5 93.2
road -2.4 92.5 95.2 92.5 98.2 d6
prop DECO_Lantern 92 95.2 -1.4
prop DECO_Lantern 93 95.2 -1.4
prop DECO_Lantern 92 96.2 -1.4
prop DECO_Lantern 93 96.2 -1.4
prop DECO_Lantern 92 97.2 -1.4
prop DECO_Lantern 93 97.2 -1.4
prop DECO_Lantern 92 98.2 -1.4
prop DECO_Lantern 93 98.2 -1.4
road -3.4 92.5 99.2 92.5 101.2 d6
road -4.4 92.5 102.2 92.5 104.2 d6
road -4.4 92.5 105.2 92.5 110.2 d6
walk Penguin_Walk_Only 92.5 107.2 -4.4  92.5 110.2 -4.4
prop DECO_Lantern 92 105.2 -3.4
prop DECO_Lantern 93 105.2 -3.4
prop DECO_Lantern 92 106.2 -3.4
prop DECO_Lantern 93 106.2 -3.4
prop DECO_Lantern 92 107.2 -3.4
prop DECO_Lantern 93 107.2 -3.4
prop DECO_Lantern 92 108.2 -3.4
prop DECO_Lantern 93 108.2 -3.4
prop DECO_Lantern 92 109.2 -3.4
prop DECO_Lantern 93 109.2 -3.4
prop DECO_Lantern 92 110.2 -3.4
prop DECO_Lantern 93 110.2 -3.4
floor 89.5 111.2 7 5 -4.4 d8
prop DECO_Lantern 89.2 115.5 -3.4
prop DECO_Lantern 95.8 115.5 -3.4
exit 92.5 113.2 -4.4
prop House_01 89.5 118.8 -5.2 1
prop House_02 95.7 119 -5.2 3
look home
base stone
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
level 604 like 104 time 1620 face 0 name Home
mixed
lamps 0.64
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
save 27 51
# ---- the second act (v51)
look home
base stone
road 3.6 27 52 27 59 d6
row a 27 52 3.6  27 59 3.6 8
prop DECO_Lantern 26.6 52 4.6
prop DECO_Lantern 27.4 52 4.6
prop DECO_Lantern 26.6 54 4.6
prop DECO_Lantern 27.4 54 4.6
prop DECO_Lantern 26.6 56 4.6
prop DECO_Lantern 27.4 56 4.6
prop DECO_Lantern 26.6 58 4.6
prop DECO_Lantern 27.4 58 4.6
road 2.6 30 53 30 54 d4
walk Penguin_Walk_Only 30 53 2.6  30 54 2.6
road 2.6 24 53 24 54 d4
walk Penguin_Walk_Only 24 53 2.6  24 54 2.6
road 2.6 30 57 30 58 d4
walk Penguin_Walk_Only 30 57 2.6  30 58 2.6
road 2.6 24 57 24 58 d4
walk Penguin_Walk_Only 24 57 2.6  24 58 2.6
floor 24 60 7 7 3.6 d8
save 27 61
prop DECO_Fir_Tree_Giant 35.5 63 -3.4
prop DECO_Lantern 30.4 66.4 4.6
prop DECO_Lantern 23.6 66.4 4.6
prop DECO_Lantern 30.4 59.6 4.6
prop DECO_Lantern 23.6 59.6 4.6
road 4.6 27 67 27 69 d6
road 5.6 27 70 27 72 d6
road 5.6 27 73 27 80 d6
row b 27 73 5.6  27 80 5.6 8
prop DECO_Lantern 26.6 73 6.6
prop DECO_Lantern 27.4 73 6.6
prop DECO_Lantern 26.6 74 6.6
prop DECO_Lantern 27.4 74 6.6
prop DECO_Lantern 26.6 75 6.6
prop DECO_Lantern 27.4 75 6.6
prop DECO_Lantern 26.6 76 6.6
prop DECO_Lantern 27.4 76 6.6
prop DECO_Lantern 26.6 77 6.6
prop DECO_Lantern 27.4 77 6.6
prop DECO_Lantern 26.6 78 6.6
prop DECO_Lantern 27.4 78 6.6
prop DECO_Lantern 26.6 79 6.6
prop DECO_Lantern 27.4 79 6.6
prop DECO_Lantern 26.6 80 6.6
prop DECO_Lantern 27.4 80 6.6
road 4.6 30 74 30 75 d4
walk Snowman 30 74 4.6  30 75 4.6
road 4.6 24 74 24 75 d4
walk Snowman 24 74 4.6  24 75 4.6
road 4.6 30 78 30 79 d4
walk Snowman 30 78 4.6  30 79 4.6
road 4.6 24 78 24 79 d4
walk Snowman 24 78 4.6  24 79 4.6
floor 25 81 5 5 5.6 d8
save 28 82
road 5.6 30 84 37 84 d6
row a 30 84 5.6  37 84 5.6 8
prop DECO_Lantern 30 84.5 6.6
prop DECO_Lantern 30 83.5 6.6
prop DECO_Lantern 31 84.5 6.6
prop DECO_Lantern 31 83.5 6.6
prop DECO_Lantern 32 84.5 6.6
prop DECO_Lantern 32 83.5 6.6
prop DECO_Lantern 33 84.5 6.6
prop DECO_Lantern 33 83.5 6.6
prop DECO_Lantern 34 84.5 6.6
prop DECO_Lantern 34 83.5 6.6
prop DECO_Lantern 35 84.5 6.6
prop DECO_Lantern 35 83.5 6.6
prop DECO_Lantern 36 84.5 6.6
prop DECO_Lantern 36 83.5 6.6
prop DECO_Lantern 37 84.5 6.6
prop DECO_Lantern 37 83.5 6.6
road 6.6 38 84 40 84 d6
road 6.6 41 84 46 84 d6
prop DECO_Lantern 41 84.5 7.6
prop DECO_Lantern 41 83.5 7.6
prop DECO_Lantern 42 84.5 7.6
prop DECO_Lantern 42 83.5 7.6
prop DECO_Lantern 43 84.5 7.6
prop DECO_Lantern 43 83.5 7.6
prop DECO_Lantern 44 84.5 7.6
prop DECO_Lantern 44 83.5 7.6
prop DECO_Lantern 45 84.5 7.6
prop DECO_Lantern 45 83.5 7.6
prop DECO_Lantern 46 84.5 7.6
prop DECO_Lantern 46 83.5 7.6
floor 47 82 5 5 6.6 d8
save 48 85
road 6.6 50 87 50 96 d6
row b 50 87 6.6  50 96 6.6 10
prop DECO_Lantern 49.5 87 7.6
prop DECO_Lantern 50.5 87 7.6
prop DECO_Lantern 49.5 88 7.6
prop DECO_Lantern 50.5 88 7.6
prop DECO_Lantern 49.5 89 7.6
prop DECO_Lantern 50.5 89 7.6
prop DECO_Lantern 49.5 90 7.6
prop DECO_Lantern 50.5 90 7.6
prop DECO_Lantern 49.5 91 7.6
prop DECO_Lantern 50.5 91 7.6
prop DECO_Lantern 49.5 92 7.6
prop DECO_Lantern 50.5 92 7.6
prop DECO_Lantern 49.5 93 7.6
prop DECO_Lantern 50.5 93 7.6
prop DECO_Lantern 49.5 94 7.6
prop DECO_Lantern 50.5 94 7.6
prop DECO_Lantern 49.5 95 7.6
prop DECO_Lantern 50.5 95 7.6
prop DECO_Lantern 49.5 96 7.6
prop DECO_Lantern 50.5 96 7.6
floor 48 97 5 5 6.6 d8
save 51 98
road 6.6 53 100 62 100 d6
row a 53 100 6.6  62 100 6.6 10
prop DECO_Lantern 53 100.5 7.6
prop DECO_Lantern 53 99.5 7.6
prop DECO_Lantern 54 100.5 7.6
prop DECO_Lantern 54 99.5 7.6
prop DECO_Lantern 55 100.5 7.6
prop DECO_Lantern 55 99.5 7.6
prop DECO_Lantern 56 100.5 7.6
prop DECO_Lantern 56 99.5 7.6
prop DECO_Lantern 57 100.5 7.6
prop DECO_Lantern 57 99.5 7.6
prop DECO_Lantern 58 100.5 7.6
prop DECO_Lantern 58 99.5 7.6
prop DECO_Lantern 59 100.5 7.6
prop DECO_Lantern 59 99.5 7.6
prop DECO_Lantern 60 100.5 7.6
prop DECO_Lantern 60 99.5 7.6
prop DECO_Lantern 61 100.5 7.6
prop DECO_Lantern 61 99.5 7.6
prop DECO_Lantern 62 100.5 7.6
prop DECO_Lantern 62 99.5 7.6
road 7.6 63 100 65 100 d6
road 8.6 66 100 68 100 d6
floor 69 98 5 5 8.6 d8
save 70 101
road 8.6 72 103 72 114 d6
prop DECO_Lantern 71.5 103 9.6
prop DECO_Lantern 72.5 103 9.6
prop DECO_Lantern 71.5 104 9.6
prop DECO_Lantern 72.5 104 9.6
prop DECO_Lantern 71.5 105 9.6
prop DECO_Lantern 72.5 105 9.6
prop DECO_Lantern 71.5 106 9.6
prop DECO_Lantern 72.5 106 9.6
prop DECO_Lantern 71.5 107 9.6
prop DECO_Lantern 72.5 107 9.6
prop DECO_Lantern 71.5 108 9.6
prop DECO_Lantern 72.5 108 9.6
prop DECO_Lantern 71.5 109 9.6
prop DECO_Lantern 72.5 109 9.6
prop DECO_Lantern 71.5 110 9.6
prop DECO_Lantern 72.5 110 9.6
prop DECO_Lantern 71.5 111 9.6
prop DECO_Lantern 72.5 111 9.6
prop DECO_Lantern 71.5 112 9.6
prop DECO_Lantern 72.5 112 9.6
prop DECO_Lantern 71.5 113 9.6
prop DECO_Lantern 72.5 113 9.6
prop DECO_Lantern 71.5 114 9.6
prop DECO_Lantern 72.5 114 9.6
road 7.6 75 104 75 105 d4
walk Penguin_Walk_Only 75 104 7.6  75 105 7.6
road 7.6 69 104 69 105 d4
walk Penguin_Walk_Only 69 104 7.6  69 105 7.6
road 7.6 75 108 75 109 d4
walk Penguin_Walk_Only 75 108 7.6  75 109 7.6
road 7.6 69 108 69 109 d4
walk Penguin_Walk_Only 69 108 7.6  69 109 7.6
road 7.6 75 112 75 113 d4
walk Penguin_Walk_Only 75 112 7.6  75 113 7.6
road 7.6 69 112 69 113 d4
walk Penguin_Walk_Only 69 112 7.6  69 113 7.6
floor 69 115 7 6 8.6 d8
exit 72 118 8.6
row a 70 116 8.6  70 119 8.6 4
row a 74 116 8.6  74 119 8.6 4
prop House_03 72 123 8
prop House_01 67 117.5 7.6 1
prop House_02 77.2 117.5 7.6 3
prop DECO_Lantern 70.4 120.3 9.6
prop DECO_Lantern 73.6 120.3 9.6
look home
base stone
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
