// Homeward, chapter 3, "The Storm" (v50): ridges in the fog, broken bridges and towers, and one last climb out of it.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Into the Wind. Narrow ridges where the wind shoves, with a field in the middle to breathe.
level 601 like 401 time 780 face 0 name Into the Wind
mixed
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
road 7.6 0 20 4 20 d12
push n 2 20 7.6
hop ground 6.2 20.8 9
hop groundS 8 22.4 10.4
road 11 10 23 13 23 13 19 d13
push e 13 21 11
trap A 13 17 11.4
trap B 13 14.7 12
look clearing
floor 11 9 5 4 12.4 d14
walk Wintertroll 12 10 12.4  14 10 12.4
save 15 12
look ridge
lift S 17.4 10 12.6  21.6 10 16
line Raven_Elevator 19.5 7.5 16  19.5 12.5 16
road 16.4 24 10 27 10 27 14 24 14 d15
walk Yeti_Little 27 11 16.4  27 14 16.4
hop ground 24 16.2 17.6
hop groundS 25.8 18 19
look clearing
floor 28 17 5 5 19.6 d16
foe Wintertroll_Auto 31 17 19.6 n
save 30 20
look ridge
road 20.2 30 22 30 27 26 27 d12
walk Yeti_Little 30 25 20.2  30 27 20.2  28 27 20.2
log 20.8 24 27 20 27
line Raven_Elevator 22 24.5 22.4  22 29.5 22.4
hop groundS 18 27.8 22
hop ground 16 29.4 23.2
road 23.8 14 30 14 34 d12
foe Ice_Prick_A 14 32.4 23.8 s
look clearing
floor 12 36 5 4 24.4 d14
exit 14 38 24.4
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
woods 91 30 0 -10 hills 16 vulcan 4
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Fallen Bridge. The middle has fallen: down to the wreck, up the last pier, and on to the tower.
level 602 like 402 time 840 face 0 name The Fallen Bridge
mixed
look ridge
base stone
floor -1 -1 3 3 10 d14
road 10 0 3 0 7 d3
mill n 0 5 10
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
save 0 34
road 11.6 0 38 0 48 d3
mill n 0 41 11.6
push e 0 45 11.6
# the bridge tower
floor -2 51 5 5 20.6 d24
ring -2 51 5 5 stone 21 7 2 12.8 1.2 d2
line Raven_Elevator -5 53 17  -5 57 17
foe Wintertroll_Auto_Big -2 55 20.6 s
foe Campfire 0 53 20.6 s
save 2 54
road 21.2 3 52 9 52 d3
mill e 6 52 21.2
floor 11 50 4 4 21.8 d20
save 13 52
road 22.4 15 52 19 52 19 47 d4
foe BuildWall_FirePlace 17 52 23.4 s
push e 19 49 22.4
hop pillar d10 19 44.8 23.6  17.2 43 25
road 25.6 15 42 11 42 d3
mill e 13 42 25.6
floor 6 40 4 4 26 d18
exit 7 42 26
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
fill
woods 92 30 0 -8 hills 22 giants 4
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Lost Fortress. Nobody guards it any more, but not everybody has left.
level 603 like 403 time 900 face 0 name The Lost Fortress
mixed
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
save 13 27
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
save -4 26
road 26 -4 29 -4 35 d3
push e -4 31 26
mill n -4 33 26
floor -6 37 5 4 26.6 d14
save -4 38
road 27.2 -1 39 4 39 4 43 d4
foe BuildWall_FirePlace 2 39 28.2 s
hop stone d4 4 45.2 28.4  2 46.6 29.8
road 30.2 0 47 -5 47 d4
push n -3 47 30.2
floor -10 45 4 4 30.6 d16
foe Wintertroll_Auto -10 45 30.6 n
exit -9 47 30.6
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
woods 93 30 4 -8 hills 18
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Above the Clouds. Three pinnacles, each higher than the last, and then the storm lies below.
level 604 like 404 time 960 face 0 name Above the Clouds
mixed
look ridge
base snow
floor -1 -1 3 3 4 d10
road 4 0 2 0 5 d10
foe Ice_Prick_A 0 3.6 4 s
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
road 26.4 13 21 13 24 9 24 d10
push n 11 24 26.4
floor 2 22 5 5 35.8 d30
ring 2 22 5 5 stone 15 8 2 27.6 1.1 d4
foe Wintertroll_Auto 2 22 35.8 n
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
exit 15 30 40.6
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
fill
woods 94 30 0 -10 hills 20 vulcan 3
)PLAN",
