// Homeward, chapter 5, "First Light": echoes of every land, the last mountain, lantern valley, and hearth & door.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Echoes of the Road. A piece of every land on the way: the town, the lake, the storm, the workshop and the woods.
level 601 like 303 time 1380 face 0 name Echoes of the Road
mixed
lamps 0.15
# the town
look street
base stone
floor -1 -1 3 3 8 d7
prop House_05 -4.8 -2.4 7.2 1
prop House_01 4.4 1.6 7.4 3
prop DECO_Lantern -0.5 1.5 9.0
prop DECO_Lantern 1.5 1.5 9.0
road 8 0 2 0 5 4 5 d7
walk Wintertroll 1 5 8  4 5 8
foe Snowman_Standing 4 5 8 w
hop pillar d8 6 6 9.2
plat 9.6 8 7 4 e
roof house 9.25 7 9.6 1 bare
prop House_05 11.4 3.4 8.6 2
prop Cogwheel_Little_Vertical_Left 9.8 11.4 11.0 0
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
look bare
road 11.6 8 17 5 17 5 20 d12
push n 6 17 11.6 clear
look ridge
log 12.2 5 22 5 26
line Raven_Elevator 2.5 24 13.8  7.5 24 13.8
floor 3 28 5 4 12.8 d14
walk Yeti_Little 4 31 12.8  6 31 12.8
save 10.0 17.0 11.2
save 7 28
# the workshop
look works
base iron
look bare
road 13.4 8 30 12 30
hammer e 10 30 13.4
look works
drum e M 16 30 14
row a 14.5 30 14  17.5 30 14 4
base stone
floor 20 28 4 4 14.4 d15
walk Wintertroll 22 31 14.4  23 31 14.4
foe Wintertroll_Auto_Big 23 30 14.4 w
foe PolarBear_Auto 23 28 14.4 n
prop House_05 25.4 31.4 13.0 0
prop Cogwheel_Vertical_Left 24.8 26.2 16.5 1
save 20 29
base iron
look bare
road 15 22 32 22 36
mill n 22 34 15 clear
look works
# the woods
look forest
base grass
hop treeS 22 38.3 16.2
hop tree 20 40 17.6
look clearing
floor 13 39 5 4 18 d11
walk Hedgehog 14 42 18  16 42 18
foe Snowman_Standing 16 40 18 s
foe Yeti_Short 17 41.5 18 w
prop House_02 12.2 35.8 17.2 0
prop House_05 15.4 36.2 16.8 2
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
lift S 25 46 26  27 46 27.2   # v93: up the side
hop stone d2 28 47 28.4
hop stone d2 28 49 29.6
row a 23 46 24.8  27 46 27.2 5
floor 24 47 4 4 30.8 d14.4
foe Wintertroll_Auto_Big 24.5 49.5 30.8 s
walk PolarBear_Quick 24.5 47.5 30.8  24.5 50.0 30.8
prop House_05 22.8 52.6 29.6 1
prop House_03 26.4 53.6 29.8 2
save 27 48
look roofs
hop pillar d8 29.1 48.4 32
plat 32.6 30.8 48 4 e
roof house 32.05 48 32.6 1 bare
look forest
base snow
hop treeS 35.2 47.6 33.6
log 34.2 37.4 48 41.4 48
line Raven_Elevator 39.4 50.5 35.8  39.4 45.5 35.8
look clearing
floor 43.5 46 5 5 34.8 d8
save 44.5 49
walk Yeti_Little 47.5 50 34.8  47.5 47 34.8
foe Wintertroll_Auto_Big 46.5 48 34.8 w
foe Snowman_Standing 44.5 46.5 34.8 e
foe Campfire 47.5 46 34.8 s
prop House_05 43.0 52.8 33.4 3
prop Cogwheel_Vertical_Right 49.6 44.2 36.2 0
look cave
cap A 46.1 51.9 36
cap B 46.9 54.6 37.2
tube 37.8 46.5 57.4 46.5 61.4
look works
base iron
look bare
road 38.4 46.5 63.4 46.5 67.4
hammer n 46.5 65.4 38.4
look works
drum n M 46.5 71.4 39
row a 46.5 69.8 39  46.5 73 39 4
prop Danger_A 45.9 63.6 38.6
base stone
floor 44.5 75.3 5 5 39.4 d8
save 46.5 61.4 37.8
save 47.5 76.3
save 62.0 78.3 44.0
walk Penguin_Walk_Only 44.5 79.3 39.4  47.5 79.3 39.4
foe Wintertroll_Auto_Big 45.5 79.3 39.4 n
foe Yeti_Short 46.0 79.8 39.4 s
prop House_05 42.2 79.8 38.0 1
prop Cogwheel_Vertical_Left 42.6 73.6 41.2 1
look ridge
base snow
road 39.4 49.5 78.3 52.5 78.3 d6
spike dark 51.9 78.3 39.4 s
fan 55.8 78.3 40.4
cog e S L 59.2 78.3 39.0
line Raven_Elevator 57.2 81.2 43.2  57.2 75.4 43.2
look home
base stone
road 44.0 62.0 78.3 66.0 78.3 66.0 82.3 69.0 82.3 d6
row a 62 78.3 44.0  66 78.3 44.0 5
prop Torch 62.4 77.6 44.2
prop DECO_Lantern 66.6 82.9 45.0
floor 70 80.3 5 5 44.0 d8
prop House_05 76.6 85.4 42.8 3
prop House_05 76.6 79.2 42.8 2
prop House_01 72.4 87.2 43.0 2
prop House_02 72.4 77.2 43.0 0
prop Cogwheel_Vertical_Right 78.2 82.3 46.0 0
prop DECO_Lantern 74.3 84.6 45.0
prop DECO_Lantern 74.3 80.6 45.0
prop Torch 70.4 84.5 44.2
exit 72 82.3 44.0
look home
base stone
look clearing
base snow
# v93: a side path
hop ground 49.9 48 35.8
floor 51.4 47 3 3 36.6 d6
prop DECO_Lantern 51.05 49.35 37.6
b 49.9 48  52.4 48
c 53.4 48
look home
base stone
# v93: a secret, only with a dash
clear 45.5 44.55
side
hop ground 45.5 43.1 35.2
c 45.5 43.1
endside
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
sign e 50.5 78.6 39.4
sign e 10.0 48.3 21.0
sign n 7.7 42.0 18.6
sign w 22.0 38.0 16.2
sign n 21.7 33.0 15.0
sign n 4.7 19.0 11.6
sign w 19.0 14.0 9.0
woods 101 40 10 -6 hills 14 giants 6
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Last Mountain. The highest climb of all; from the top you can see the lights of home.
level 602 like 504 time 1560 face 0 name The Last Mountain
mixed
lamps 0.16
look ridge
base snow
floor -1 -1 3 3 4 d10
road 4 0 2 0 6 d10
spike dark 0 4.4 4 s
# the foot
floor -2 9 5 5 14.2 d18
ring -2 9 5 5 stone 21 7 2 5.4 1.35 d4
walk PolarBear -1 10 14.2  1 10 14.2
foe Wintertroll_Auto_Big 1 12 14.2 s
foe Snowman_Standing 2 10 14.2 w
prop House_05 4.8 13.8 12.8 1
prop Cogwheel_Vertical_Left 4.8 11.2 16.0 0
save 2 13
look works
base iron
look bare
road 14.8 3 11 8 11
hammer e 6 11 14.8
look works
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
save 18.0 13.0 18.4
save 25 14
ring 19 8 6 6 stone 16 4 2 25.1 1.35 d4
walk Wintertroll 20 11 29.8  23 11 29.8
foe Wintertroll_Auto_Big 24 13 29.8 s
foe PolarBear_Auto 20 13 29.8 e
prop House_05 23.0 5.6 28.4 3
prop Cogwheel_Vertical_Right 26.2 6.4 31.4 0
save 22 9
lift S 21 15.5 30  21 19.6 35
line Raven_Elevator 18.5 17.5 34  23.5 17.5 34
road 35.4 21 22 21 30 d9
spike dark 21 27 35.4 s
log 36 19 30 15 30
line Raven_Elevator 17 27.5 37.6  17 32.5 37.6
floor 10 28 4 4 36.4 d14
save 21.0 24.0 35.4
save 12 30
push n 21 24 35.4 clear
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
look bare
road 45.4 -5.2 25 -10.2 25 d6
push n -9.2 25 45.4 clear
look ridge
spike dark -7.6 25 45.4 s
trap A -12.2 25 45.8
trap B -14.3 25 46.2
look clearing
floor -20.5 23 5 5 46.6 d8
walk PolarBear -20.5 23 46.6  -20.5 26 46.6
foe Wintertroll_Auto_Big -20.5 23 46.6 s
foe Yeti_Short -17.5 24 46.6 w
line Raven_Elevator -18.5 22.0 49.0  -18.5 27.5 49.0
prop House_05 -22.8 25.0 45.2 1
prop House_02 -23.0 21.0 45.6 0
look ridge
road 46.6 -19.5 28 -19.5 31 d6
walk Yeti_Little -19.5 29 46.6  -19.5 31 46.6
base stone
hop stone d2 -19.5 32 47.8
hop stone d2 -17.5 32 49
fan -16.5 33 50.2   # v93: fan steps
fan -16.5 35 51.4   # v93: fan steps
fan -16.5 37 52.6   # v93: fan steps
fan -16.5 39 53.8   # v93: fan steps
fan -18.5 39 55   # v93: fan steps
hop stone d2 -20.5 39 56.2
hop stone d2 -22.5 39 57.4
row a -16.5 33 50.2  -16.5 39 53.8 7
row a -16.5 39 53.8  -22.5 39 57.4 7
floor -22.5 33 6 6 58.6 d18
foe Wintertroll_Auto -17.5 33 58.6 s
foe PolarBear_Auto -21.5 34 58.6 e
walk Yeti_Little -21.5 34 58.6  -18.5 34 58.6
prop House_05 -14.6 38.6 57.2 1
prop Cogwheel_Vertical_Left -24.6 31.8 60.4 0
save -17.5 27.0 46.6
save -19.5 38
base snow
lift S -19.5 40.2 58.8  -19.5 40.2 63.6
road 64 -19.5 42.5 -19.5 46.5 d6
spike dark -19.5 44.9 64 s
hop ground -19.9 48.9 65.2
hop ground -19.1 51.4 66.4
hop ground -19.9 53.9 67.6
fan -19.5 57.5 68.2
look clearing
floor -21.5 61.1 5 5 68.6 d8
save -20.5 62.1
save -38.2 64.2 75.6
save -55.0 65.2 80.2
save -58.0 79.4 80.8
walk PolarBear_Quick -21.5 65.2 68.6  -18.5 65.2 68.6
foe Campfire -17.5 65.2 68.6 s
look ridge
log 69.2 -23.5 64.2 -27.5 64.2
line Raven_Elevator -25.5 61.7 70.8  -25.5 66.7 70.8
road 69.2 -29.7 64.2 -33.7 64.2 d6
walk Yeti_Little -31.7 64.2 69.2  -33.7 64.2 69.2
lift S -35.9 64.2 69.4  -35.9 64.2 75.2
look bare
road 75.6 -38.2 64.2 -43.2 64.2 d6
push n -39.2 64.2 75.6 clear
look ridge
spike dark -42.6 64.2 75.6 s
trap A -45.2 64.2 76
hop ground -47.7 64.5 77.2
hop ground -50.2 63.8 78.4
hop ground -52.8 64.5 79.6
look clearing
floor -59 62.2 5 5 80.2 d8
walk PolarBear -59 62.2 80.2  -59 65.2 80.2
walk Wintertroll -58 65.2 80.2  -58 62.2 80.2
foe Wintertroll_Auto_Big -56.0 64.2 80.2 w
foe Snowman_Standing -57.0 62.5 80.2 n
prop House_05 -61.8 64.2 78.8 1
prop Cogwheel_Vertical_Right -61.6 60.2 82.0 0
prop Torch -58.5 66.8 80.4
look ridge
road 80.2 -58 67.2 -58 70.2 d6
spike stump -58 69.6 80.2 s
log 80.8 -58 72.2 -58 77.2
line Raven_Elevator -60.5 74.7 82.4  -55.5 74.7 82.4
road 80.8 -58 79.4 -58 81.4 d6
base stone
hop stone d2 -58 82.4 82
hop stone d2 -56 82.4 83.2
fan -55 83.4 84.4   # v93: fan steps
fan -55 85.4 85.6   # v93: fan steps
fan -55 87.4 86.8   # v93: fan steps
fan -56 88.4 88   # v93: fan steps
hop stone d2 -58 88.4 89.2
hop stone d2 -60 88.4 90.4
row a -55 83.4 84.4  -55 87.4 86.8 5
floor -60 83.4 5 5 91.6 d16.8
exit -58 85.4 91.6
prop House_05 -62.2 87.6 90.4 1
prop House_05 -53.8 87.6 90.4 3
prop House_03 -58.0 79.4 90.6 0
prop Cogwheel_Vertical_Left -62.4 83.4 93.4 1
prop Cogwheel_Vertical_Right -53.6 83.4 93.4 1
prop DECO_Lantern -56.3 87.1 92.6
prop DECO_Lantern -59.8 83.7 92.6
prop DECO_Lantern -59.8 87.1 92.6
prop DECO_Lantern -56.3 83.7 92.6
prop Torch -58 83.8 91.8
look ridge
base snow
look clearing
base snow
# v93: a side path
hop ground -24.9 35.5 59.6
floor -28.4 34.5 3 3 60.4 d6
prop DECO_Lantern -26.05 36.85 61.4
b -24.9 35.5  -27.4 35.5
c -28.4 35.5
look ridge
base snow
# v93: a secret, only with a dash
clear -16.05 35.5
side
hop ground -14.6 35.5 59
c -14.6 35.5
endside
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
sign n -17.8 27.0 46.6
sign w 12.6 23.3 37.1
sign w 19.0 29.7 36.0
woods 102 40 0 -10 hills 22 vulcan 3 giants 6
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Lantern Valley. Downhill at last: ridge, woods, fields, and the first houses.
level 603 like 202 time 1200 face 0 name Lantern Valley
mixed
lamps 0.17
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
spike dark 13 18.4 25.4 s
look forest
hop treeS 13 22.2 23.8
hop tree 14.8 24 22.2
spin L 17.9 26.2 20.8
# the first field, with a fire somebody left burning
look home
floor 20 26 5 5 19.6 d10
walk Penguin_Walk_Only 21 29 19.6  23 29 19.6
foe Wintertroll_Auto_Big 23 27 19.6 w
foe Snowman_Standing 21 27 19.6 s
foe Campfire 20 30 19.6 s
prop House_01 21.0 22.8 18.8 2
prop House_05 26.8 25.0 18.4 2
save 11.0 16.0 26.4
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
foe PolarBear_Auto 35 53 8.6 e
walk Wintertroll 36 52 8.6  36 55 8.6
prop House_05 32.0 54.6 7.4 1
prop Cogwheel_Vertical_Left 32.2 50.6 10.6 0
save 29.0 43.0 11.6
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
prop DECO_Lantern 51 59.5 5.6
prop DECO_Lantern 55 60.5 5.6
road 3.6 56 60 58 60 d6
road 2.6 59 60 61 60 d6
look clearing
base grass
floor 62 58 5 5 2.6 d8
save 63 61
walk Penguin_Walk_Only 66 62 2.6  66 59 2.6
foe Wintertroll_Auto_Big 63 59 2.6 s
foe Yeti_Short 65 62 2.6 w
foe Campfire 66 58 2.6 s
prop House_02 62.6 55.0 1.8 0
prop House_05 68.6 61.6 1.4 3
prop Cogwheel_Vertical_Right 68.4 57.6 4.4 0
look forest
base snow
log 2.8 65 64 65 68
road 2.8 65 70.2 65 74.2 d6
walk Yeti_Little 65 72.2 2.8  65 74.2 2.8
prop DECO_Lantern 65.5 71.2 3.8
hop treeS 64.7 76.5 2
hop treeS 65.3 79.1 1.2
plat 0.6 65 81 4
roof house 65 82.25 0.6 0 bare
look home
base stone
road 0.2 65 85.2 65 88.2 d6
prop DECO_Lantern 65.5 86.2 1.2
floor 63 89.2 5 5 0.2 d8
save 65.0 70.2 2.8
save 66 90.2
road 0.2 68 92.2 75 92.2 d6
row a 68 92.2 0.2  75 92.2 0.2 8
prop DECO_Lantern 69 91.7 1.2
prop DECO_Lantern 73 92.6 1.2
lift S 77.2 92.2 0.4  82.2 92.2 -2.8
road -2.4 84.5 92.2 88.5 92.2 d6
prop DECO_Lantern 85.5 91.7 -1.4
floor 89.5 90.2 5 5 -2.4 d8
walk Wintertroll 90.5 91.2 -2.4  93.5 91.2 -2.4
foe PolarBear_Auto 92.5 93.2 -2.4 n
prop House_05 96.4 93.2 -3.6 3
prop House_01 96.2 89.2 -3.4 2
prop Cogwheel_Vertical_Left 87.2 92.2 -0.4 1
save 75.0 92.2 0.2
save 90.5 93.2
road -2.4 92.5 95.2 92.5 98.2 d6
prop DECO_Lantern 93 96.2 -1.4
road -3.4 92.5 99.2 92.5 101.2 d6
road -4.4 92.5 102.2 92.5 104.2 d6
road -4.4 92.5 105.2 92.5 110.2 d6
walk Penguin_Walk_Only 92.5 107.2 -4.4  92.5 110.2 -4.4
prop DECO_Lantern 93 106.2 -3.4
prop DECO_Lantern 92 110.2 -3.4
floor 89.5 111.2 7 5 -4.4 d8
prop DECO_Lantern 89.2 115.5 -3.4
prop DECO_Lantern 95.8 115.5 -3.4
exit 92.5 113.2 -4.4
prop House_01 89.5 118.8 -5.2 1
prop House_02 95.7 119 -5.2 3
prop House_05 86.4 116.2 -5.4 1
prop House_05 98.8 116.2 -5.4 3
prop Cogwheel_Vertical_Left 86.6 112.2 -2.2 1
prop Cogwheel_Vertical_Right 98.6 112.2 -2.2 1
prop Torch 90.2 111.8 -4.2
prop Torch 94.8 111.8 -4.2
look home
base stone
look clearing
base snow
# v93: a side path
hop ground 60.6 91.2 1.2
floor 57.1 90.2 3 3 2 d6
prop DECO_Lantern 59.45 92.55 3
b 60.6 91.2  58.1 91.2
c 57.1 91.2
look home
base stone
# v93: a secret, only with a dash
clear 65 94.65
side
hop ground 65 96.1 0.6
c 65 96.1
endside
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
sign e 38.0 60.3 6.6
sign n 35.7 48.0 9.6
sign e 29.0 44.3 11.6
sign n 28.3 30.0 18.9
sign n 10.7 16.0 26.4
sign e 1.8 16.3 28.0
woods 103 70 14 -8 hills 14 giants 8
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Hearth & Door. A grand finale through every land and machine, ending at Santa's own door.
level 604 like 104 time 1680 face 0 name Hearth & Door
mixed
lamps 0.18
look home
base stone
floor -1 -1 3 3 1 d4
road 1 0 3 0 8 d4
row a 0 4 1  0 7 1 4
floor -3 9 7 6 1 d4
foe Campfire 0 12 1 s
walk Penguin_Walk_Only -2 14 1  2 14 1
walk Wintertroll -2 12 1  0 12 1
foe Snowman_Standing -2 10 1 e
prop House_05 -5.8 12.2 -0.2 1
prop House_05 0.0 17.6 -0.2 2
prop Cogwheel_Vertical_Left -5.4 9.0 3.0 1
prop Cogwheel_Vertical_Right 5.4 9.0 3.0 1
save 3 9
road 2 4 12 8 12 d4
road 3 9 12 12 12 12 14 d5
walk Hedgehog 10 12 3  12 12 3
# the chapel
floor 10 17 4 4 11.2 d11
ring 10 17 4 4 stone 17 7 2 4.2 1.1 d2
plat 11 15 18 5 e
hop pillar d10 20.2 18.8 9.8  22 20.4 8.4
road 7.6 24 21 27 21 27 25 d6
floor 25 26 5 4 6.6 d6
save 9.0 19.0 7.5
save 20.2 18.8 9.8
save 29 26
# the last lane
road 5.6 27 30 27 34 30 34 30 38 d5
row b 27 31 5.6  27 34 5.6 4
road 4.6 30 39 30 41 27 41 27 45 d5
row a 30 39 4.6  30 41 4.6 3
floor 24 46 7 6 3.6 d5
walk PolarBear_Quick 24.5 50.5 3.6  29.5 50.5 3.6
foe Wintertroll_Auto_Big 29.5 48.0 3.6 w
foe Yeti_Short 24.5 48.5 3.6 e
line Raven_Elevator 24.5 48.0 6.2  29.5 48.0 6.2
prop House_05 21.4 49.0 2.4 1
prop House_05 32.8 49.0 2.4 3
prop Cogwheel_Vertical_Left 21.6 46.2 5.4 0
prop Cogwheel_Vertical_Right 32.6 46.2 5.4 0
row a 25 47 3.6  25 50 3.6 4
row a 29 47 3.6  29 50 3.6 4
# ---- the second act (v51)
look home
base stone
road 3.6 27 52 27 57 d6
row a 27 52 3.6  27 57 3.6 6
prop DECO_Lantern 27.4 53 4.6
prop DECO_Lantern 26.6 57 4.6
look roofs
hop pillar d8 26.6 59.1 4.8
hop pillar d8 27.4 61.3 6
plat 6.6 27 63 4
hop pillar d8 26.6 67.2 7.8
look home
floor 25 69.3 5 5 8.2 d8
save 27.0 47.0 3.6
save 26.6 59.1 4.8
save 28 70.3
walk Wintertroll 25 73.3 8.2  28 73.3 8.2
foe Wintertroll_Auto_Big 26 72.3 8.2 s
foe Snowman_Standing 25.5 72.3 8.2 e
prop House_02 22.8 72.0 7.4 1
prop House_05 23.0 68.0 7.0 0
look cave
base snow
cap A 30.9 71.9 9.4
cap B 33.6 72.7 10.6
tube 11.2 36.4 72.3 40.4 72.3
cap A 42.3 71.9 12.4
floor 44.7 70.3 5 5 13 d8 ice
save 45.7 73.3
walk Penguin_Walk_Only 48.7 74.3 13  48.7 71.3 13
look ridge
look bare
road 13 47.7 75.3 47.7 79.3 d6
push e 47.7 77.3 13 clear
look ridge
log 13.6 47.7 81.3 47.7 85.3
line Raven_Elevator 45.2 83.3 15.2  50.2 83.3 15.2
trap A 47.7 87.3 14
trap B 47.7 89.4 14.4
road 14.8 47.7 91.7 47.7 94.7 d6
spike dark 47.7 94.1 14.8 s
look clearing
floor 45.7 95.7 5 5 14.8 d8
walk Yeti_Little 45.7 99.7 14.8  48.7 99.7 14.8
foe Wintertroll_Auto_Big 46.7 97.7 14.8 s
foe PolarBear_Auto 46.2 98.7 14.8 e
foe Campfire 49.7 99.7 14.8 s
prop House_05 43.2 98.7 13.6 1
prop Cogwheel_Vertical_Left 43.4 94.6 16.8 0
look works
base iron
look bare
road 14.8 50.7 98.7 55.7 98.7
hammer e 52.7 98.7 14.8
look works
drum e M 59.7 98.7 15.4
row a 58.1 98.7 15.4  61.3 98.7 15.4 4
look bare
road 15.8 63.6 98.7 66.6 98.7
mill e 64.6 98.7 15.8 clear
base stone
look works
floor 67.6 96.7 5 5 16.2 d8
save 48.7 95.7 14.8
save 68.6 99.7
walk PolarBear_Quick 71.6 100.7 16.2  71.6 97.7 16.2
foe Wintertroll_Auto_Big 70.6 98.7 16.2 w
foe Snowman_Standing 68.6 97.2 16.2 e
line Raven_Elevator 67.5 99.0 19.0  72.5 99.0 19.0
prop House_05 74.6 99.6 15.0 3
prop Cogwheel_Vertical_Right 74.4 95.4 18.2 1
look home
look clearing
base snow
# v93: a side path
hop ground 51.1 72.3 14
floor 52.6 71.3 3 3 14.8 d6
prop DECO_Lantern 52.25 73.65 15.8
b 51.1 72.3  53.6 72.3
c 54.6 72.3
look home
base stone
# v93: a secret, only with a dash
clear 43.25 72.3
side
hop ground 41.8 72.3 13.4
c 41.8 72.3
endside
look home
base stone
# Grand finale Act 2: propeller chain -> cogwheel climb -> chasm swing -> clockwork terrace -> village summit
fan 70.6 105.0 16.8
fan 74.8 107.6 17.6
cog e S L 78.6 107.6 15.2
floor 81.2 105.6 5 5 18.6 d10
walk PolarBear_Quick 83.7 109.6 18.6  85.2 109.6 18.6
foe Wintertroll_Auto_Big 84.2 107.6 18.6 w
foe Yeti_Short 82.2 106.6 18.6 s
prop House_05 88.2 108.0 17.4 3
prop Cogwheel_Vertical_Right 87.8 104.2 20.6 0
prop Torch 81.6 106.0 18.8
prop Danger_A 85.6 110.2 18.8
look ridge
base snow
road 18.6 83.2 111.2 83.2 115.2 d6
spike dark 83.2 113.2 18.6 s
swing n 1 83.2 118.4 19.2
road 19.2 83.2 121.6 83.2 124.6 79.2 124.6 d6
walk Yeti_Little 82.2 124.6 19.2  79.2 124.6 19.2
look works
base iron
floor 73.2 122.6 5 5 19.8 d12
save 81.2 109.6 18.6
save 83.2 118.4 19.6
save 75.2 124.6
walk Wintertroll 73.6 126.6 19.8  76.2 126.6 19.8
foe PolarBear_Auto 73.6 122.8 19.8 e
prop House_05 70.6 121.6 18.6 1
prop Cogwheel_Vertical_Left 70.8 125.6 21.8 1
prop Danger_A 73.0 126.2 20.0
look bare
road 20.0 72.2 125.6 67.2 125.6 67.2 131.6
hammer e 70.2 125.6 20.0
mill3 n 67.2 128.6 20.0
look works
drum n M 67.2 134.8 20.6
row a 67.2 133.2 20.6  67.2 136.4 20.6 4
look bare
road 21.0 67.2 138.0 67.2 141.0 72.2 141.0
stamp 69.7 141.0 21.0
push e 71.2 141.0 21.0 clear
look works
floor 73.2 139.0 5 5 21.6 d12
walk Wintertroll 74.2 143.0 21.6  77.2 143.0 21.6
foe Wintertroll_Auto_Big 76.2 140.5 21.6 w
foe Snowman_Standing 74.2 140.0 21.6 e
line Raven_Elevator 73.5 141.5 24.4  78.5 141.5 24.4
prop House_01 79.8 138.0 20.8 3
prop House_05 80.2 143.8 20.4 3
prop Cogwheel_Vertical_Right 79.6 141.0 23.6 0
prop Torch 73.6 139.4 21.8
look cave
base snow
cap A 79.2 141.0 22.8
cap B 81.8 142.8 24.0
tube 24.6 81.8 145.6 81.8 149.6
floor 79.8 151.6 5 5 25.0 d14
walk PolarBear_Quick 80.5 155.6 25.0  83.8 155.6 25.0
foe Wintertroll_Auto_Big 83.8 154.6 25.0 w
foe Yeti_Short 80.5 154.6 25.0 e
prop House_05 86.8 154.0 23.8 3
prop Cogwheel_Vertical_Right 86.6 150.2 27.0 1
save 71.2 141.0 21.0
save 81.8 152.6
save 74.6 157.6 26.8
look home
base stone
fan 81.8 158.6 25.8
cog e S R 77.2 158.6 23.2
road 26.8 74.6 157.6 70.6 157.6 70.6 160.6 d8
row a 74.6 157.6 26.8  70.6 157.6 26.8 5
prop DECO_Lantern 71.2 158.0 27.8
prop DECO_Lantern 70.0 160.4 27.8
# Grand Santa Finale Courtyard: wide stone plaza, raised dais, full-height Santa monument, twin towers, manor & backdrop gears
floor 66.6 161.6 9 6 27.6 d12
floor 69.6 167.6 3 2 28.8 d4
exit 70.6 164.6 27.6
row b 68.6 162.4 27.6  68.6 165.4 27.6 4
row b 72.6 162.4 27.6  72.6 165.4 27.6 4
row a 67.4 163.6 27.6  67.4 165.6 27.6 3
row a 73.8 163.6 27.6  73.8 165.6 27.6 3
prop House_03 70.6 173.4 27.0 2
prop Smoke 70.6 181.0 35.0
prop House_05 64.6 170.0 26.8 1
prop House_05 76.6 170.0 26.8 3
prop House_01 63.6 163.8 26.6 1
prop House_02 77.6 163.8 26.6 3
prop Cogwheel_Vertical_Left 66.6 173.6 34.5 0
prop Cogwheel_Vertical_Right 74.6 173.6 34.5 0
prop DECO_Fir_Tree_Big 66.2 166.4 27.4
prop DECO_Fir_Tree_Big 75.0 166.4 27.4
prop DECO_Fir_Tree_Giant 65.0 175.0 27.4
prop DECO_Fir_Tree_Giant 76.2 175.0 27.4
prop DECO_Lantern 69.4 167.4 29.8
prop DECO_Lantern 71.8 167.4 29.8
prop DECO_Lantern 69.4 168.8 29.8
prop DECO_Lantern 71.8 168.8 29.8
prop Torch 68.0 162.2 27.8
prop Torch 73.2 162.2 27.8
prop Torch 68.4 165.6 27.8
prop Torch 72.8 165.6 27.8
prop DECO_Santa_Claus 70.6 168.3 30.8 2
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
sign n 74.3 157.6 26.8
sign w 81.8 158.3 25.9
sign n 81.5 142.8 24.0
sign e 67.2 139.3 21.0
sign n 66.9 127.6 20.0
sign w 83.2 122.3 19.2
sign n 29.7 37.0 5.6
sign n 26.7 23.0 7.6
sign e 11.0 20.3 11.2
sign w 12.0 13.7 3.0
woods 104 60 22 -3 hills 4
)PLAN",
