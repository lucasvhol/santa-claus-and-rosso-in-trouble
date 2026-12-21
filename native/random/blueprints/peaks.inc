// Journeys, chapter 4, "Raven Peaks" (v32): ridges one tile wide, bare trees, broken bridges and long drops.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Goat Path. Winding up the ridge, with ravens over every gap.
level 601 like 401 time 720 face 0 name The Goat Path
lamps 0.12
look ridge
base snow
floor -1 -1 3 3 4 d10
road 4 0 2 0 6 4 6 d10
walk Yeti_Little 1 6 4  3 6 4
log 4.6 6 6 10 6
line Raven_Elevator 8 3.5 5.8  8 8.5 5.8
road 5.2 12 6 15 6 15 9 d11
walk Yeti_Little 15 6 5.2  15 8 5.2
floor 14 11 3 2 5.8 d12
save 12.0 6.0 5.2
save 15 12
road 6.4 12 12 9 12 9 15 d12
spike dark 9 13.5 6.4 s
hop ground 9 17.4 7.6
hop groundS 6.5 19 9
road 9.6 4 19 4 23 1 23 d13
walk Yeti_Little 4 22 9.6  4 23 9.6
trap A -1.4 23 10
floor -5 22 3 2 10.4 d14
save 4.0 20.0 9.6
save -4 23
road 11 -7 23 -10 23 -10 19 d14
walk Yeti_Little -10 22 11  -10 20 11
lift S -10 17.4 11.2  -10 13.2 15.2
line Raven_Elevator -13 15 14  -7 15 14
road 15.6 -10 11 -10 9 -13 9 d16
log 16 -15 9 -19 9
line Raven_Elevator -17 6.5 17.2  -17 11.5 17.2
floor -23 8 3 2 16.4 d18
save -10.0 11.0 15.6
save -22 9
road 17 -22 11 -22 14 d16
spike dark -22 12.6 17 s
hop ground -22 16.4 18.2
road 18.8 -22 19 -22 21 -19 21 d17
walk Yeti_Little -22 21 18.8  -20 21 18.8
floor -17 20 3 2 19.4 d19
exit -16 21 19.4
# a ledge under the path
hop ground -3.2 0.4 3  -5.4 2 1.8
look clearing
base grass
floor -9 3 3 3 1 d7
foe Snowman_Standing -9 5 1 e
c -8 4  -9 3
life -7 5
b -3.2 0.4  -5.4 2
look ridge
base snow
# over the first bridge
hop groundS 17.6 8.6 6.6
hop ground 19.4 6.6 8
road 8.8 21 5 23 5 23 2 d12
foe Snowman_Standing 23 2 8.8 n
c 22 5
b 19.4 6.6  23 4
# only with a dash
side
hop ground 1 26 10.2
hop snowS 1 28.9 10.6
c 1 28.9
endside
fill
sign e -20.0 21.3 18.8
sign n -21.3 9.0 16.4
sign w -10.0 10.7 15.6
sign s -7.7 23.0 11.0
sign n 14.7 8.0 5.2
sign e 0.0 4.3 4.0
woods 61 20 0 -9 hills 14 vulcan 5
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Dead Wood. Stumps and fallen trunks between bare trees; some still turn.
level 602 like 402 time 780 face 0 name The Dead Wood
lamps 0.12
look ridge
base snow
floor -1 -1 3 3 2 d8
road 2 0 2 0 4 -2 4 d8
hop treeS -4.2 5.4 3.4
hop tree -3.6 8.2 5
log 5.6 -1 9 4 9
line Raven_Elevator 1.5 6.5 6.8  1.5 11.5 6.8
road 6.2 6 9 8 9 8 12 d10
walk Yeti_Little 8 10 6.2  8 12 6.2
floor 7 14 3 2 6.8 d11
save 6 9 6.2
save 8 15
spin S 8 17.9 7.6
hop treeS 6.4 20 9
spin S 4 20.8 10
hop treeS 1.4 20.4 11.2
road 11.8 -1 20 -4 20 -4 23 d13
spike dark -4 21.6 11.8 s
floor -6 25 3 2 12.4 d14
save -5 26
log 12.8 -8 26 -13 26
line Raven_Elevator -10.5 23.5 14  -10.5 28.5 14
hop treeB -16 26 14.2
foe Yeti_Short -16.6 26.4 14.2 e
hop treeS -16 22.6 15.8
spin L -16 19.4 16.6
road 17.4 -16 16 -16 13 -12 13 d17
walk Yeti_Little -16 14 17.4  -16 13 17.4  -14 13 17.4
floor -10 12 3 2 18 d18
save -16.0 16.0 17.4
save -9 13
log 18.4 -9 10 -9 6
line Raven_Elevator -11.5 8 19.6  -6.5 8 19.6
hop treeS -9 3.6 20
hop tree -11.6 1.6 21.6
floor -16 0 3 2 22.2 d22
exit -15 1 22.2
# low stumps to the east
hop treeS 3.2 0.4 3.2
hop tree 6 1.2 4.8
log 5.2 8 2 12 2
floor 14 1 3 2 5.8 d10
foe Snowman_Standing 16 2 5.8 w
c 15 1  14 2
life 16 1
b 3.2 0.4  6 1.2
# under the roots
hop ground -3.2 0 1.4
road 0.6 -5 0 -9 0 -9 4 d7
walk Hedgehog -7 0 0.6  -9 0 0.6  -9 3 0.6
look clearing
base grass
floor -10 6 3 3 1 d7
c -9 7  -8 6
b -10 7
look ridge
base snow
# the dead end over the trunks
hop treeS 11 14.6 8
spin S 13.8 15 9
hop tree 16.8 15.6 10.4
c 16.8 15.6
b 11 14.6
# only with a dash
side
hop ground -5 29 13
hop snowS -5 31.9 13.4
c -5 31.9
endside
b -4.2 5.4  -3.6 8.2  6.4 20  1.4 20.4  -16 22.6  -9 3.6  -11.6 1.6
fill
sign s -9.7 12.0 18.0
sign e -16.0 15.3 17.4
sign s -15.7 26.0 14.2
sign n 7.7 11.0 6.2
sign e -3.6 8.5 5.0
woods 62 20 0 -10 hills 14 vulcan 5
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Broken Bridge. From ridge to ridge over boards that flip and platforms that won't wait.
level 603 like 403 time 780 face 0 name The Broken Bridge
lamps 0.12
look ridge
base snow
floor -1 -1 3 3 8 d14
road 8 0 2 0 4 d14
plat 8.6 0 6 4
trap A 0 11.4 9
trap B 0 13.7 9.4
road 9.8 0 16 0 17 3 17 d15
floor 5 16 3 2 10.4 d16
save 6 17
lift S 9.6 17 10.4  14.4 17 13.4
line Raven_Elevator 12 14 13  12 20 13
road 13.8 17 17 20 17 20 14 d18
walk Yeti_Little 20 17 13.8  20 15 13.8
log 14.4 20 12 20 8
line Raven_Elevator 17.5 10 15.6  22.5 10 15.6
floor 19 5 3 2 15 d18
save 18.0 17.0 13.8
save 20 5
trap A 16.7 5 15.6
trap B 14.4 5.6 16.2
road 17 12 6 10 6 10 2 d18
walk Yeti_Little 10 5 17  10 2 17
lift L 10 -0.6 17.2  10 -5.4 20
line Raven_Elevator 6.5 -3 20  13.5 -3 20
road 20.4 10 -8 10 -9 6 -9 d18
spike dark 8 -9 20.4 w
prop Torch 10.6 -8.4 20.6
hop ground 3.6 -9 21.6
trap A 1.2 -9 22.2
floor -3 -10 3 2 22.8 d20
save 10.0 -8.0 20.4
save -2 -9
plat 23.2 -8 -9 4 e
line Raven_Elevator -6.5 -11.5 24.6  -6.5 -6.5 24.6
road 24 -10 -9 -14 -9 -14 -6 d18
walk Yeti_Little -11 -9 24  -14 -9 24  -14 -7 24
trap B -14 -3.6 24.6
floor -15 -1 3 2 25 d22
exit -14 0 25
# what is left of the old bridge
hop ground 2.6 4.6 7  4.8 6 5.6
road 4.4 7 6 7 10 d9
road 4.4 8 10 10 10 d9
walk Yeti_Little 7 10 4.4  10 10 4.4
floor 6 12 3 3 5 d10
c 6 12  8 13
life 8 12
jump 7 13 5
b 4.8 6  7 9
# behind the second ridge
hop groundS 22.3 14.4 15
hop ground 24.6 13 16.4
floor 27 12 3 3 17 d20
foe Snowman_Standing 29 12 17 w
c 28 13
b 22.3 14.4  24.6 13
# only with a dash
side
hop ground -2 -12 23.4
hop snowS -2 -14.9 23.8
c -2 -14.9
endside
fill
sign n -12.3 -9.0 24.0
sign w 10.0 -8.3 20.4
sign s 12.3 6.0 17.0
sign w 19.0 5.7 15.0
sign s 18.3 17.0 13.8
sign e 7.0 16.3 10.4
woods 63 20 0 -10 hills 14 vulcan 6
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Summit. Twice around the peak, up to the top, and a fast way down the far side.
level 604 like 404 time 840 face 0 name The Summit
lamps 0.12
look ridge
base snow
floor -1 -1 3 3 4 d10
road 4 0 2 0 5 d10
road 5 2 6 5 6 5 8 d11
walk Yeti_Little 4 6 5  5 6 5  5 8 5
hop treeS 5 10.4 6.4
spin S 5.4 13 7.6
floor 5 15 2 3 8.4 d13
save 6 16
road 9.2 3 18 0 18 d13
spike dark 1.4 18 9.2 e
hop ground -2.4 18.6 10.6
road 11.6 -5 18 -7 18 -7 14 d14
walk Yeti_Little -7 17 11.6  -7 14 11.6
log 12.2 -7 12 -7 8
line Raven_Elevator -9.5 10 13.4  -4.5 10 13.4
floor -8 4 2 3 12.8 d16
save -5.0 18.0 11.6
save -7 5
road 13.6 -5 6 1 6 d4
spike dark -2 6 13.6 e
trap B 3.4 6.4 14.4
hop ground 5.2 8.6 15.6
hop groundS 5 11 17
lift S 5 13.4 17.2  3 12.6 21.6
line Raven_Elevator 1.8 9.4 23.4  -1.8 9.4 23.4
floor -1 11 3 3 22 d26
save 0 13
# down the far side
hop iceL -1.6 15.6 19.6
road 16.6 0 18 0 24 ice d8
walk Penguin_Walk_Only 0 21 16.6  0 24 16.6
road 13.4 0 26 0 28 ice d12
road 13.4 0 29 4 29 d12
save 3 29 13.4
line Raven_Elevator -2.5 27.5 14.6  2.5 27.5 14.6
hop iceL 6.4 29 11.4
hop iceL 8.6 30.6 9.2
road 7 11 31 14 31 14 36 ice d10
walk PolarBear 14 34 7  14 36 7
floor 13 38 3 2 6 d10
exit 14 39 6
# the foot of the mountain
hop ground -3 0.4 3  -5 -1.4 2
look clearing
base grass
floor -9 -3 3 3 1.4 d8
foe Yeti_Short -9 -1 1.4 e
c -8 -2  -9 -3
life -7 -3
b -3 0.4  -5 -1.4
look ridge
base snow
# a nest on the next ridge
hop ground -9.5 16.6 12.8
hop groundS -11.9 15.4 14
floor -16 14 3 2 14.8 d18
foe Snowman_Standing -16 15 14.8 e
c -15 14
b -9.5 16.6  -11.9 15.4
# only with a dash
side
hop ground 0 32 13.4
hop snowS 0 34.9 13.8
c 0 34.9
endside
b 5 10.4  -2.4 18.6  5.2 8.6
fill
sign n 13.7 33.0 6.8
sign e 0.0 27.3 13.2
sign w 4.0 12.7 19.4
sign n 3.1 6.4 14.4
sign e -7.0 8.3 12.2
sign s -4.7 18.0 11.6
sign w 5.0 15.7 8.4
woods 64 20 0 -9 hills 14 vulcan 8
)PLAN",
