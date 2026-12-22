// Homeward, chapter 3, "Whiteout Ridge": ridges in the fog, broken bridges and towers, and one last climb out of it.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Into the Wind. Narrow ridges where the wind shoves, with a field in the middle to breathe.
level 601 like 401 time 1440 face 0 name Into the Wind
mixed
lamps 0.07
look ridge
base snow
floor -1 -1 3 3 6 d10
road 6 0 2 0 6 -3 6 -3 9 d10
walk Yeti_Little -1 6 6  -3 6 6
log 6.6 -3 11 -3 15
line Raven_Elevator -5.5 13 8.2  -0.5 13 8.2
look clearing
floor -6 17 6 5 7 d12
walk PolarBear -5 20 7  -2 20 7
foe Campfire -6 17 7 s
save -1 17
look ridge
look bare
road 7.6 0 20 4 20 d12
push n 2 20 7.6 clear
look ridge
hop ground 6.2 20.8 9
hop groundS 8 22.4 10.4
look bare
road 11 10 23 13 23 13 19 d13
push e 13 21 11 clear
look ridge
trap A 13 17 11.4
trap B 13 14.7 12
look clearing
floor 11 9 5 4 12.4 d14
walk Wintertroll 12 10 12.4  14 10 12.4
save 10.0 23.0 11.0
save 15 12
look ridge
lift S 17.4 10 12.6  21.6 10 16
line Raven_Elevator 19.5 7.5 16  19.5 12.5 16
road 16.4 24 10 27 10 27 14 24 14 d15
walk Yeti_Little 27 11 16.4  27 11.75 16.4
hop ground 24 16.2 17.6
hop groundS 25.8 18 19
look clearing
floor 28 17 5 5 19.6 d16
foe Wintertroll_Auto 31 17 19.6 n
save 26.0 14.0 16.4
save 30 20
look ridge
road 20.2 30 22 30 27 26 27 d12
walk Yeti_Little 30 25 20.2  30 27 20.2  28 27 20.2
log 20.8 24 27 20 27
line Raven_Elevator 22 24.5 22.4  22 29.5 22.4
hop groundS 18 27.8 22
hop ground 16 29.4 23.2
road 23.8 14 30 14 34 d12
spike dark 14 32.4 23.8 s
look clearing
floor 12 36 5 4 24.4 d14
save 26.0 27.0 20.2
save 14 39
# ---- the second act (v51)
look ridge
base snow
look bare
road 24.4 14 40 14 46 d6
push e 14 42 24.4 clear
mill3 n 14 44 24.4
look ridge
walk Yeti_Little 14 45 24.4  14 46 24.4
log 25 14 48 14 52
line Raven_Elevator 11.5 50 26.6  16.5 50 26.6
look bare
road 25 14 54.2 14 58.2 d6
push e 14 56.2 25 clear
look ridge
look clearing
floor 9 56.2 5 5 25 d8
save 12 59.2
walk PolarBear 9 56.2 25  9 59.2 25
foe Campfire 9 60.2 25 s
look ridge
hop ground 9.7 62.6 26.2
hop ground 10.3 65.1 27.4
hop ground 9.7 67.7 28.6
trap A 10 69.9 29
trap B 10 72 29.4
road 29.8 10 74.2 10 78.2 d6
walk Yeti_Little 10 76.2 29.8  10 78.2 29.8
lift S 10 80.5 30  10 85.5 34.2
line Raven_Elevator 7.5 83 33.5  12.5 83 33.5
look clearing
floor 8 87.8 5 5 34.6 d8
save 10.0 74.2 29.8
save 9 88.8
save -7.2 90.8 35.2
walk Wintertroll 8 91.8 34.6  11 91.8 34.6
look ridge
look bare
road 34.6 7 90.8 2 90.8 d6
push n 6 90.8 34.6 clear
look ridge
spike dark 3.6 90.8 34.6 s
log 35.2 0 90.8 -5 90.8
line Raven_Elevator -2.5 88.2 36.8  -2.5 93.2 36.8
road 35.2 -7.2 90.8 -10.2 90.8 d6
walk Yeti_Little -9.2 90.8 35.2  -10.2 90.8 35.2
hop ground -12.5 91.1 36.4
hop ground -15.1 90.4 37.6
hop ground -17.6 91.1 38.8
road 39.2 -20 90.8 -23 90.8 d6
spike dark -21.4 90.8 39.2 s
look clearing
floor -28 88.8 5 5 39.8 d8
foe Campfire -28 92.8 39.8 s
prop DECO_Lantern -28.3 88.5 40.8
prop DECO_Lantern -28.3 93 40.8
exit -26 90.8 39.8
look clearing
base snow
look clearing
base snow
# v93: a side path
hop ground 6.6 58.2 26
floor 3.1 57.2 3 3 26.8 d6
prop DECO_Lantern 5.45 59.55 27.8
b 6.6 58.2  4.1 58.2
c 3.1 58.2
look clearing
base snow
# v93: a secret, only with a dash
clear 14.45 58.2
side
hop ground 15.9 58.2 25.4
c 15.9 58.2
endside
look clearing
base snow
# out of the wind
look ridge
hop ground 2.9 1 4.8  4.9 2.6 3.4
look clearing
base grass
floor 7 2 3 3 2.6 d7
foe Snowman_Standing 9 2 2.6 w
c 8 3  9 4
life 7 4
b 2.9 1  4.9 2.6
# the raven's nest
look ridge
base snow
hop ground 13 6.7 13.6  11 5.2 15
floor 7 4 3 2 15.6 d14
foe Campfire 7 4 15.6 e
c 8 5
b 13 6.7  11 5.2
# only with a dash
side
hop ground -8.1 19 7.4
hop snowS -11 19 7.8
c -11 19
endside
fill
sign w 30.0 24.7 20.2
sign e 25.8 18.3 19.0
sign n 26.3 11.0 17.6
sign s 11.3 23.0 11.0
woods 91 30 0 -10 hills 16 vulcan 4
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Fallen Bridge. The middle has fallen: down to the wreck, up the last pier, and on to the tower.
level 602 like 402 time 1500 face 0 name The Fallen Bridge
mixed
lamps 0.08
look ridge
base stone
floor -1 -1 3 3 10 d14
look bare
road 10 0 3 0 7 d3
mill n 0 5 10 clear
look ridge
trap A 0 9 10.4
road 10.4 0 11 0 13 d3
floor -2 14 5 5 10.4 d18
walk Wintertroll -1 17 10.4  1 17 10.4
save 2 14
# down to the wreck
hop pillar d12 1.6 20.6 8.8  3.4 22.4 7.2
hop stone d8 2 24.4 5.6
floor -1 26 4 4 5 d12
walk PolarBear 0 28 5  2 28 5
foe Campfire -1 28 5 e
save -1 26
hop pillar d10 4 28.6 6.4  4 30.8 8  2.2 32.4 9.6
floor -2 34 5 4 11 d20
walk Wintertroll -1 36 11  1 36 11
look bare
road 11.6 0 38 0 48 d3
mill n 0 41 11.6 clear
push e 0 45 11.6 clear
look ridge
# the bridge tower
floor -2 51 5 5 20.6 d24
ring -2 51 5 5 stone 21 7 2 12.8 1.2 d2
line Raven_Elevator -5 53 17  -5 57 17
foe Wintertroll_Auto_Big -2 55 20.6 s
foe Campfire 0 53 20.6 s
save 0.0 44.0 11.6
save 2 54
look bare
road 21.2 3 52 9 52 d3
mill e 6 52 21.2 clear
look ridge
floor 11 50 4 4 21.8 d20
save 13 52
look bare
road 22.4 15 52 19 52 19 47 d4
foe BuildWall_FirePlace 17 52 23.4 s
push e 19 49 22.4 clear
look ridge
hop pillar d10 19 44.8 23.6  17.2 43 25
look bare
road 25.6 15 42 11 42 d3
mill e 13 42 25.6 clear
look ridge
floor 6 40 4 4 26 d18
save 19.0 44.8 23.6
save 6 41
# ---- the second act (v51)
look ridge
base stone
look bare
road 26 5 41 -2 41 d3
mill e 3 41 26 clear
push n 0 41 26 clear
look ridge
trap A -4 41 26.4
road 26.8 -6.3 41 -11.3 41 d3
foe BuildWall_FirePlace -8.3 41 27.8 s
walk Wintertroll -9.3 41 26.8  -11.3 41 26.8
floor -16.3 39 5 5 26.8 d14
walk PolarBear -16.3 39 26.8  -16.3 42 26.8
look bare
road 26.8 -15.3 44 -15.3 51 d3
mill n -15.3 46 26.8 clear
push e -15.3 49 26.8 clear
look ridge
trap B -15.3 53 27.2
trap A -15.3 55.1 27.6
road 28 -15.3 57.4 -15.3 60.4 d3
floor -17.3 61.4 5 4 28 d14
save -13.3 43.0 26.8
save -15.3 62.4
walk Wintertroll -17.3 64.4 28  -14.3 64.4 28
foe Campfire -13.3 64.4 28 s
road 28 -15.3 65.4 -15.3 67.4 d3
hop stone d2 -15.3 68.4 29.2
hop stone d2 -13.3 68.4 30.4
fan -12.3 69.4 31.6   # v93: fan steps
fan -12.3 71.4 32.8   # v93: fan steps
fan -12.3 73.4 34   # v93: fan steps
hop stone d2 -13.3 74.4 35.2
hop stone d2 -15.3 74.4 36.4
row a -12.3 69.4 31.6  -12.3 73.4 34 5
floor -17.3 69.4 5 5 37.6 d15.6
foe Wintertroll_Auto_Big -17.3 69.4 37.6 s
save -17.3 71.4
look bare
road 37.6 -18.3 71.4 -22.3 71.4 d3
mill e -20.3 71.4 37.6 clear
look ridge
hop stone d6 -24.4 71.1 38.8
hop stone d6 -26.6 71.8 40
road 40.6 -28.6 71.4 -33.6 71.4 d3
foe BuildWall_FirePlace -30.6 71.4 41.6 s
floor -38.6 69.4 5 5 41.2 d14
prop DECO_Lantern -38.9 69.1 42.2
prop DECO_Lantern -38.9 73.7 42.2
exit -36.6 71.4 41.2
look ridge
base stone
look clearing
base snow
# v93: a side path
hop ground -19.7 62.9 29
floor -23.2 61.9 3 3 29.8 d6
prop DECO_Lantern -20.85 64.25 30.8
b -19.7 62.9  -22.2 62.9
c -23.2 62.9
look ridge
base stone
# v93: a secret, only with a dash
clear -11.85 62.9
side
hop ground -10.4 62.9 28.4
c -10.4 62.9
endside
look ridge
base stone
# under the first arch
hop pillar d8 -3 0 8.6  -4.8 1.8 7.2
floor -9 1 3 3 6 d8
foe Snowman_Standing -9 3 6 e
c -8 2  -9 1
life -7 3
b -3 0  -4.8 1.8
# washed down the river
hop pillar d8 -3 27 4  -5 28.6 2.6
floor -9 28 3 3 2 d7
foe Campfire -9 30 2 e
c -8 29  -9 28
b -3 27  -5 28.6
# only with a dash
side
hop ground 4.2 36 11.4
hop snowS 7.1 36 11.8
c 7.1 36
endside
# v97: more fights on the wide places
walk Wintertroll -38.6 69.4 41.2  -36.6 69.4 41.2
floor 20 50 1 3 22.4 d7
walk PolarBear 19 50 22.4  19 52 22.4
walk Yeti_Little 8 40 26  8 42 26
line Raven_Elevator -2.5 48 12.9  2.5 48 12.9
line Raven_Elevator -2.5 5 11.3  2.5 5 11.3
walk Yeti_Little -23.2 61.9 29.8  -23.2 63.9 29.8
floor -2 42 3 1 26 d7
walk Wintertroll -2 41 26  0 41 26
line Raven_Elevator 9 49.5 22.5  9 54.5 22.5
floor -16.3 49 1 3 26.8 d7
walk Yeti_Little -15.3 49 26.8  -15.3 51 26.8
walk Wintertroll -13.3 71.4 37.6  -13.3 73.4 37.6
line Raven_Elevator -28.6 68.9 41.9  -28.6 73.9 41.9
walk Yeti_Little 12 50 21.8  14 50 21.8
walk Wintertroll -36.6 73.4 41.2  -34.6 73.4 41.2
fill
sign w 19.0 44.5 23.6
sign s 17.3 52.0 22.4
woods 92 30 0 -8 hills 22 giants 4
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Lost Fortress. Nobody guards it any more, but not everybody has left.
level 603 like 403 time 1380 face 0 name The Lost Fortress
mixed
lamps 0.09
look ridge
base stone
floor -1 -1 3 3 6 d10
road 6 0 2 0 5 d8
walk Wintertroll 0 3 6  0 5 6
hop stone d4 1.8 7 7.4  3.6 8.6 8.8
road 9.2 5 9 5 15 d8
foe BuildWall_FirePlace 5 12 10.2 s
# the yard
look yard
floor 4 16 8 7 8.6 d12
walk PolarBear 5 20 8.6  10 20 8.6
walk Wintertroll 10 22 8.6  6 22 8.6
foe Campfire 8 18 8.6 s
foe Campfire 4 22 8.6 s
save 11 16
hop stone d5 13 20 10.8  13 22 12.8  13 24 14.8
floor 10 25 4 3 16 d20
foe Yeti_Short 10 27 16 e
look ridge
road 16 9 26 3 26 d4
foe BuildWall_FirePlace 7 26 17 s
foe BuildWall_FirePlace 5 26 17 s
trap A 1 26 16.4
# the keep
floor -6 24 5 5 26 d28
ring -6 24 5 5 stone 15 7 2 17.4 1.3 d2
line Raven_Elevator -8.5 23.5 24  -8.5 28.5 24
walk Wintertroll -5 24 26  -3 24 26
foe Campfire -6 28 26 s
save 5.0 26.0 16.0
save -4 26
look bare
road 26 -4 29 -4 35 d3
push e -4 31 26 clear
mill n -4 33 26 clear
look ridge
floor -6 37 5 4 26.6 d14
save -4 38
road 27.2 -1 39 4 39 4 43 d4
foe BuildWall_FirePlace 2 39 28.2 s
hop stone d4 4 45.2 28.4  2 46.6 29.8
look bare
road 30.2 0 47 -5 47 d4
push n -3 47 30.2 clear
look ridge
floor -10 45 4 4 30.6 d16
foe Wintertroll_Auto -10 45 30.6 n
save 4.0 45.2 28.4
save -9 48
# ---- the second act (v51)
look ridge
base stone
road 30.6 -9 49 -9 54 d4
foe BuildWall_FirePlace -9 51 31.6 s
walk Wintertroll -9 53 30.6  -9 54 30.6
look yard
floor -11 55 5 5 30.6 d8
walk PolarBear -11 59 30.6  -8 59 30.6
walk Wintertroll -8 58 30.6  -11 58 30.6
foe Campfire -7 59 30.6 s
hop stone d5 -13.2 57.6 31.8
hop stone d5 -15.3 58.4 33
hop stone d5 -17.4 57.6 34.2
look ridge
look bare
road 34.8 -19.4 58 -24.4 58 d4
mill e -21.4 58 34.8 clear
look ridge
road 34.8 -24.4 59 -24.4 62 d4
foe BuildWall_FirePlace -24.4 60 35.8 s
look yard
floor -26.4 63 5 5 34.8 d8
save -15.3 58.4 33.0
save -24.4 64
walk PolarBear_Quick -26.4 67 34.8  -23.4 67 34.8
road 34.8 -24.4 68 -24.4 70 d4
hop stone d2 -24.4 71 36
hop stone d2 -22.4 71 37.2
lift S -21.4 72 38.4  -21.4 76 40.8   # v93: up the side
hop stone d2 -22.4 77 42
hop stone d2 -24.4 77 43.2
row a -21.4 72 38.4  -21.4 76 40.8 5
floor -26.4 72 5 5 44.4 d15.6
foe Wintertroll_Auto -26.4 72 44.4 s
save -22.4 74
look bare
road 44.4 -21.4 74 -17.4 74 d3
mill e -19.4 74 44.4 clear
look yard
trap A -15.4 74 44.8
floor -13.2 72 5 5 45.2 d8
save -12.2 75
save -10.2 94.5 49.4
walk Wintertroll -9.2 76 45.2  -9.2 73 45.2
look bare
road 45.2 -10.2 77 -10.2 82 d4
push e -10.2 81 45.2 clear
look yard
foe BuildWall_FirePlace -10.2 78 46.2 s
hop stone d5 -9.9 84.2 46.4
hop stone d5 -10.6 86.3 47.6
hop stone d5 -9.9 88.5 48.8
road 49.4 -10.2 90.5 -10.2 94.5 d4
walk PolarBear_Quick -10.7 90.5 49.4  -10.7 92.5 49.4
trap A -10.2 96.5 49.8
trap B -10.2 98.6 50.2
road 50.6 -10.2 100.9 -10.2 102.9 d4
hop stone d2 -10.2 103.9 51.8
hop stone d2 -8.2 103.9 53
lift S -7.2 104.9 54.2  -7.2 106.9 55.4   # v93: up the side
hop stone d2 -7.2 108.9 56.6
hop stone d2 -8.2 109.9 57.8
row a -7.2 104.9 54.2  -7.2 108.9 56.6 5
floor -12.2 104.9 5 5 59 d14.4
exit -10.2 106.9 59
look ridge
base stone
look clearing
base snow
# v93: a side path
hop ground -28.8 65 35.8
floor -32.3 64 3 3 36.6 d6
prop DECO_Lantern -29.95 66.35 37.6
b -28.8 65  -31.3 65
c -32.3 65
look ridge
base stone
# v93: a secret, only with a dash
clear -20.95 65
side
hop ground -19.5 65 35.2
c -19.5 65
endside
look ridge
base stone
# the dry moat
hop pillar d8 2 18 7.2  0.2 19.8 5.8
floor -4 18 3 3 5 d8
foe Snowman_Standing -4 20 5 e
c -3 19  -4 18
life -2 20
b 2 18  0.2 19.8
# the armoury
hop pillar d8 13.2 17 9.8  15 15.6 11.2
floor 17 15 3 2 12 d12
foe Campfire 19 15 12 w
c 18 16  17 15
b 13.2 17  15 15.6
# only with a dash
side
hop ground -8.2 28 26.4
hop snowS -11 28 26.8
c -11 28
endside
fill
sign e -22.4 76.3 44.4
sign n -24.7 60.0 34.8
sign w 4.0 44.9 28.4
woods 93 30 4 -8 hills 18
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Above the Clouds. Three pinnacles, each higher than the last, and then the storm lies below.
level 604 like 404 time 1620 face 0 name Above the Clouds
mixed
lamps 0.10
look ridge
base snow
floor -1 -1 3 3 4 d10
road 4 0 2 0 5 d10
spike dark 0 3.6 4 s
floor -2 8 5 5 12.4 d18
ring -2 8 5 5 stone 21 6 2 5.3 1.3 d4
walk Yeti_Little -1 11 12.4  1 11 12.4
save 2 8
log 13 4 10 8 10
line Raven_Elevator 6 7.5 14.8  6 12.5 14.8
floor 11 8 5 5 22.4 d26
ring 11 8 5 5 stone 3 8 2 14.2 1.1 d4
line Raven_Elevator 17.5 8 20  17.5 13 20
walk PolarBear 12 11 22.4  13 11 22.4
save 14 9
lift S 13 14.5 22.6  13 18.6 26
look bare
road 26.4 13 21 13 24 9 24 d10
push n 11 24 26.4 clear
look ridge
floor 2 22 5 5 35.8 d30
ring 2 22 5 5 stone 15 8 2 27.6 1.1 d4
foe Wintertroll_Auto 2 22 35.8 n
save 7.0 22.0 28.7
save 6 26
road 36.2 4 27 4 31 d3
look clearing
fan 4 35.4 36.8
floor 2 40 5 5 37.2 d14
save 4 42
look ridge
hop ground 8.4 42.6 38.2
hop groundS 10.4 44 39.2
road 39.6 12 44 16 44 16 40 d10
log 40.2 16 38 16 34
line Raven_Elevator 13.5 36 42  18.5 36 42
look clearing
floor 14 29 4 4 40.6 d12
save 16.0 42.0 39.6
save 17 30
# ---- the second act (v51)
look ridge
base snow
log 41.2 19 30 23 30
line Raven_Elevator 21 32.5 42.8  21 27.5 42.8
hop ground 25.4 30.4 42.4
hop ground 27.9 29.6 43.6
hop ground 30.5 30.4 44.8
look clearing
floor 32.8 28 5 5 45.4 d8
save 33.8 31
walk Yeti_Little 36.8 32 45.4  36.8 29 45.4
foe Campfire 36.8 28 45.4 s
look ridge
road 45.4 35.8 33 35.8 36 d6
spike dark 35.8 35.4 45.4 s
hop stone d2 35.8 37 46.6
hop stone d2 37.8 37 47.8
fan 38.8 38 49   # v93: fan steps
fan 38.8 40 50.2   # v93: fan steps
fan 38.8 42 51.4   # v93: fan steps
fan 37.8 43 52.6   # v93: fan steps
hop stone d2 35.8 43 53.8
hop stone d2 33.8 43 55
row a 37.8 43 52.6  33.8 43 55 5
row a 38.8 38 49  38.8 42 51.4 5
floor 33.8 38 5 5 56.2 d16.8
foe Wintertroll_Auto 37.8 38 56.2 s
save 35.8 42
save 35.8 61.4 58.2
save 29.0 69.4 60.2
fan 35.8 45.4 56.8
road 57.2 35.8 49 35.8 52 39.8 52 d6
walk PolarBear 37.8 52 57.2  39.8 52 57.2
swing n 1 39.8 55.2 57.8
road 58.2 39.8 58.4 39.8 61.4 35.8 61.4 d6
spike dark 37.8 61.4 58.2 s
fan 32.0 61.4 59.0
log 59.6 29.0 63.4 29.0 67.4
line Raven_Elevator 26.5 65.4 61.2  31.5 65.4 61.2
road 60.2 29.0 69.4 29.0 73.4 d6
spike dark 29.0 71.8 60.2 s
lift S 29.0 75.6 60.4  29.0 75.6 65.2
look clearing
floor 27.0 77.9 4 4 65.6 d8
prop DECO_Lantern 26.7 81.2 66.6
prop DECO_Lantern 30.3 81.2 66.6
prop Torch 27.6 78.5 65.8
exit 29.0 79.9 65.6
look clearing
base snow
look clearing
base snow
# v93: a side path
hop ground 39.2 30 46.4
floor 40.7 29 3 3 47.2 d6
prop DECO_Lantern 40.35 31.35 48.2
b 39.2 30  41.7 30
c 42.7 30
look clearing
base snow
# v93: a secret, only with a dash
clear 34.8 26.55
side
hop ground 34.8 25.1 45.8
c 34.8 25.1
endside
look clearing
base snow
# a cave in the foot
look ridge
hop groundS -2.9 0.4 5.2
hop ground -4.8 2 6.6
floor -9 2 3 3 7 d10
foe Snowman_Standing -9 4 7 e
c -8 3  -9 2
life -7 4
b -2.9 0.4  -4.8 2
# behind the second pinnacle
hop ground 17.3 10 23.6  19.3 11.6 22.2
floor 21 11 3 2 21.6 d14
foe Campfire 23 11 21.6 w
c 22 12  21 11
b 17.3 10  19.3 11.6
# only with a dash
side
hop ground -4.3 10 12.8
hop snowS -7.2 10 13.2
c -7.2 10
endside
# v97: more fights on the wide places
walk Wintertroll 27 78.9 65.6  27 80.9 65.6
walk PolarBear 2 42 37.2  2 44 37.2
floor 9 25 3 1 26.4 d7
walk Yeti_Little 9 24 26.4  11 24 26.4
line Raven_Elevator -2.5 5 5.3  2.5 5 5.3
line Raven_Elevator 12 41.5 40.9  12 46.5 40.9
walk Yeti_Little 14 29 40.6  15 29 40.6
walk Wintertroll 42.7 29 47.2  42.7 31 47.2
line Raven_Elevator 1.5 31 37.5  6.5 31 37.5
fill
sign w 39.8 59.1 58.2
sign n 35.5 42.0 56.2
sign s 14.3 44.0 39.6
sign w 11.0 23.7 26.4
woods 94 30 0 -10 hills 20 vulcan 3
)PLAN",
