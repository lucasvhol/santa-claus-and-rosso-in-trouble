// Journeys, chapter 3, "Glimmer Caves" (v32): narrow ledges, frozen pipes and ice mushrooms, with hammers over the way.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Frozen Gate. Into the caves: the first caps, the first pipe, one hammer at a time.
level 601 like 301 time 660 face 0 name The Frozen Gate
lamps 0.18
look cave
base snow
floor -1 -1 3 3 1 d7
road 1 0 2 0 6 -3 6 -3 9 d6
walk Penguin_Walk_Only -1 6 1  -3 6 1
floor -3 7 3 1 1 d6   # v93: room to fight
cap A -3 11 2
cap B -1.2 13.4 3.4
floor 1 14 3 2 4.6 d9
save 2 15
tube 4.8 5 15 10 15
line Raven_Elevator 7.5 12.5 6  7.5 17.5 6
road 5.2 12 15 14 15 14 10 ice d7
walk Penguin_Walk_Only 14 13 5.2  14 11 5.2
floor 15 11 1 3 5.2 d7   # v93: room to fight
floor 13 7 3 2 5.2 d9
save 14 7
look bare
road 5.8 17 7 21 7 21 12 d9
hammer e 19 7 5.8
look cave
walk PolarBear 21 9 5.8  21 11 5.8
floor 22 9 1 3 5.8 d9   # v93: room to fight
hop iceL 21 14.4 7
cap C 21.5 17.6 8.4
cap B 18.4 19.6 9.6
floor 14 19 3 2 10 d12
save 15 20
look bare
road 10 13 19 11 19 11 23 7 23 ice d10
walk Penguin_Walk_Only 11 20 10  11 22 10
floor 12 20 1 3 10 d10   # v93: room to fight
hammer e 9 23 10
look cave
floor 3 22 3 2 10.6 d12
save 4 23
tube 10.8 4 25 4 30
line Raven_Elevator 1.5 27.5 12  6.5 27.5 12
road 11.2 4 32 4 34 0 34 d12
spike dark 2 34 11.2 s
trap A -2.3 34 11.2
floor -6 33 3 2 11.6 d14
exit -5 34 11.6
# caps beside the entrance
cap A -3.2 -0.4 2.2
cap B -5.8 0.6 3.6
floor -10 0 3 2 4.4 d9
foe Snowman_Standing -10 1 4.4 e
c -9 0
life -10 0
b -5.8 0.6
# a ledge below the hammer, and back up with a jump pad
hop iceL 16.2 4.6 4
road 2.6 18 3 21 3 d6
jump 21 3 2.6
c 18 3  20 3
b 16.2 4.6
# only with a dash
side
hop ground 10.8 26 10.8
hop iceS 10.8 28.9 11.2
c 10.8 28.9
endside
b 21.5 17.6  18.4 19.6  -1.2 13.4
# v97: more fights on the wide places
floor 18 4 2 1 2.6 d7
walk Yeti_Little 18 3 2.6  19 3 2.6
line Raven_Elevator 0 31.5 12.5  0 36.5 12.5
fill
sign w 2.0 33.7 11.2
sign n 4.7 23.0 10.6
sign w 21.5 17.3 8.4
sign n 18.7 7.0 5.8
sign s 12.3 15.0 5.0
sign e -3.0 11.3 2.0
woods 51 30 0 -10 hills 18
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Mushroom Hall. Up around the giant cap in the middle, from one mushroom to the next.
level 602 like 302 time 720 face 0 name The Mushroom Hall
lamps 0.18
look cave
base snow
floor -1 -1 3 3 4 d9
road 4 0 2 0 5 d8
cap B 0 7.4 5.4
cap C -2 10.6 7
road 7.6 -5 11 -8 11 -8 15 d10
walk Penguin_Walk_Only -8 11 7.6  -8 14 7.6
floor -7 11 1 4 7.6 d10   # v93: room to fight
hop iceL -8 17.4 9
floor -9 19 3 2 10 d13
save -5.0 11.0 7.6
save -8 20
cap B -5.2 21.8 11.4
cap C -1.8 22.8 12.8
trap A 1.5 23 13.4
road 14 4 23 7 23 7 20 ice d11
walk Penguin_Walk_Only 7 22 14  7 20 14
floor 8 20 1 3 14 d11   # v93: room to fight
floor 6 17 3 2 14.6 d14
save 7 17
cap B 4.2 15 16.2
cap D 0 15 18
foe Yeti_Short 0.4 16 18 s
a 1.3 15.4  -1.2 15.6  -1.1 14.2  1 13.6  0 16.6
tube 18.4 0 19 0 24
line Raven_Elevator -2.6 21.5 19.6  2.6 21.5 19.6
floor -1 26 3 2 19 d16
save 0 27
save -1.0 34.0 23.4
look bare
road 19 2 27 6 27 6 31 d13
walk PolarBear 6 28 19  6 31 19
floor 7 28 1 4 19 d13   # v93: room to fight
hammer e 4 27 19
look cave
cap A 6 33 20.2
cap B 3.4 34.4 21.6
cap A 0.8 33.6 23
road 23.4 -1 34 -5 34 -5 31 d14
spike dark -3 34 23.4 s
floor -7 28 3 2 24 d16
exit -6 28 24
# down under the big cap
hop iceL 2.6 4 4
cap A 4.8 5.6 3.4
road 2.4 7 6 10 6 10 10 d7
walk Penguin_Walk_Only 10 7 2.4  10 10 2.4
floor 11 7 1 4 2.4 d7   # v93: room to fight
floor 9 12 3 2 3 d8
foe Snowman_Standing 11 13 3 s
c 9 13  10 12
life 11 12
b 4.8 5.6  8 6  10 9
# a lone cap behind the first
cap A -5.2 8.4 8.4
hop iceS -7.4 7.4 9.4
c -7.4 7.4
b -5.2 8.4
# only with a dash
side
hop ground -10.8 22 11.4
hop iceS -10.8 25 12
c -10.8 25
endside
b 0 7.4  -2 10.6  -5.2 21.8  -1.8 22.8  4.2 15  0.8 14  6 33  3.4 34.4  0.8 33.6
# v97: more fights on the wide places
walk Yeti_Little 0.5 14.5 7.6  0.5 15.5 7.6
line Raven_Elevator -4 31.5 24.7  -4 36.5 24.7
fill
sign s -2.7 34.0 23.4
sign w 6.0 32.7 20.2
sign n -0.3 15.0 18.0
sign s 7.3 21.0 13.8
sign n -8.3 13.0 7.6
woods 52 30 0 -10 hills 18
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Hammer Run. Wait, go, wait: from one quiet spot to the next.
level 603 like 303 time 720 face 0 name The Hammer Run
lamps 0.18
look cave
base snow
floor -1 -1 3 3 6 d10
look bare
road 6 0 2 0 11 ice d9
hammer n 0 4 6
hammer n 0 7 6
hammer n 0 10 6
look cave
floor -1 13 3 2 6.6 d11
save 0 14
road 7.4 3 14 7 14 7 17 d10
walk PolarBear 7 14 7.4  7 17 7.4
floor 8 14 1 4 7.4 d10   # v93: room to fight
cap A 7 19 8.6
cap B 9.4 20.6 10
look bare
road 10.4 12 21 20 21 d11
push n 14 21 10.4 clear
hammer e 18 21 10.4
look cave
floor 22 20 3 2 11 d14
save 12.0 21.0 10.4
save 23 21
tube 11.2 23 18 23 13
line Raven_Elevator 20.5 15.5 12.4  25.5 15.5 12.4
look bare
road 11.8 23 11 23 8 18 8 ice d12
walk Penguin_Walk_Only 23 10 11.8  23 8 11.8
floor 24 8 1 3 11.8 d12   # v93: room to fight
hammer e 20 8 11.8
look cave
floor 14 7 3 2 12.4 d14
save 15 7
trap B 15 10.2 13
road 13.6 15 12 15 14 d12
save 15 14 13.6
cap A 15 16 15
hop tree 14.4 18.3 16.6
look bare
road 17.8 15 21 15 31 ice d5
hammer n 15 23 17.8
hammer n 15 26 17.8
hammer n 15 29 17.8
look cave
floor 14 33 3 2 18.6 d16
save 15 34
look bare
road 19.2 12 34 5 34 d14
hammer e 10 34 19.2
hammer e 7 34 19.2
look cave
spike dark 5 34 19.2 e
floor 1 33 3 2 19.8 d16
exit 2 34 19.8
# the caps over the first hammers
cap A -2.8 1.6 7.4
cap B -5.2 3 9
cap A -7.6 4.4 10.4
floor -12 4 3 2 11 d14
foe Snowman_Standing -12 4 11 e
c -11 4  -12 5
life -11 5
b -2.8 1.6  -5.2 3  -7.6 4.4
# a pipe into the dark
hop iceL 23.4 24 9.6
tube 8.4 23.4 26.4 23.4 30.4
floor 22 32 3 2 8.4 d10
jump 24 33 8.4
hop iceL 26.4 31.4 14
hop snow 27 28.6 13.2
hop iceL 26.6 25.6 12.2
c 22 33  23 32
b 23.4 24  26.4 31.4  27 28.6
# only with a dash
side
hop ground -3.9 14 7
hop iceS -6.9 14 7.6
c -6.9 14
endside
b 7 19  9.4 20.6  15 16  14.4 18.3
# v97: more fights on the wide places
walk Yeti_Little 22 32 8.4  22 33 8.4
line Raven_Elevator 12 31.5 20.5  12 36.5 20.5
floor 14 20 3 1 10.4 d7
walk PolarBear 14 21 10.4  16 21 10.4
line Raven_Elevator 5 31.5 20.5  5 36.5 20.5
line Raven_Elevator 3 11.5 8.7  3 16.5 8.7
fill
sign w 14.0 32.7 18.6
sign n 15.7 8.0 12.4
sign w 23.0 9.7 11.6
sign s 22.3 20.0 11.0
sign e 1.0 13.3 6.6
woods 53 30 0 -8 hills 18
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Deep Lake. Down to the water, from floe to floe, and a long climb back to daylight.
level 604 like 304 time 780 face 0 name The Deep Lake
lamps 0.18
look cave
base snow
floor -1 -1 3 3 12 d14
road 12 0 2 0 4 3 4 d13
walk Penguin_Walk_Only 1 4 12  3 4 12
floor 1 5 3 1 12 d13   # v93: room to fight
cap B 5.6 4.6 10
cap C 8.8 6 7.4
cap B 11.6 8.4 4.8
floor 10 11 3 2 2 d5
save 11 12
hop iceL 11 14.4 1.4  13.2 16 1
hop iceS 15 17.6 1.4
hop iceL 13.4 19.4 1.2  10.8 20.4 1
line Raven_Elevator 12.2 17.4 2.6  8 22 2.6
road 1.4 8 20 5 20 5 23 ice d4
walk PolarBear 5 20 1.4  5 23 1.4
floor 6 20 1 4 1.4 d4   # v93: room to fight
floor 4 25 3 2 2 d5
save 5 26
tube 2.4 3 26 -3 26
line Raven_Elevator 0 23.5 3.6  0 28.5 3.6
look bare
road 3 -5 26 -8 26 -8 18 ice d6
walk Penguin_Walk_Only -8 25 3  -8 23 3
floor -7 23 1 3 3 d6   # v93: room to fight
hammer n -8 20 3
look cave
floor -9 15 3 2 3.6 d7
save -8 15
jump -9 16 3.6
hop iceL -11.4 16 9
cap B -11.6 13.1 10.2
cap C -10 9.6 11.4
road 12.4 -7 9 -3 9 -3 12 d14
walk PolarBear -5 9 12.4  -4 9 12.4
floor -5 10 2 1 12.4 d14   # v93: room to fight
cap A -3 14 13.8
cap B -1 16.2 15.2
floor 1 16 3 2 16 d17
save -7.0 9.0 12.4
save 2 17
save 17.0 17.0 17.8
look bare
road 16 4 17 10 17 d15
hammer e 6 17 16
hammer e 9 17 16
look cave
trap A 12.4 17 16
cap A 14.8 17 17
road 17.8 17 17 20 17 20 13 d16
spike dark 20 15 17.8 w
hop iceL 20 10.6 19
floor 19 7 3 2 20 d18
exit 20 7 20
# an island in the lake
hop iceL 17.4 18.8 1.2
road 1 20 19 23 19 23 22 d3
walk Penguin_Walk_Only 23 20 1  23 22 1
floor 24 20 1 3 1 d3   # v93: room to fight
floor 22 24 3 2 1.6 d4
foe Snowman_Standing 24 25 1.6 s
c 22 25  23 24
life 22 24
b 17.4 18.8  21 19  23 21
# the cap over the lake
cap A 8 27.4 3.2
cap B 10.4 28.6 4.8
cap A 12.8 27.4 6.2
c 12.8 27.4
b 8 27.4  10.4 28.6
# only with a dash
clear -9.6 23
side
hop ground -11.4 23 3.4
hop iceS -14.4 23 3.8
c -14.4 23
endside
b 8.8 6  5.6 4.6  11.6 8.4  -11.6 13.1  -10 9.6  -3 14  -1 16.2
# v97: more fights on the wide places
line Raven_Elevator 17.5 14 19.1  22.5 14 19.1
line Raven_Elevator 5 14.5 17.3  5 19.5 17.3
line Raven_Elevator 10 14.5 17.3  10 19.5 17.3
line Raven_Elevator -5.5 12 13.7  -0.5 12 13.7
fill
sign s 18.3 17.0 17.8
sign e -1.0 16.5 15.2
sign n -5.3 9.0 12.4
sign e -10.0 9.9 11.4
sign w -8.0 17.7 2.8
sign s -5.7 26.0 2.8
sign n 6.7 20.0 1.2
sign w 15.0 17.3 1.4
sign e 11.0 12.3 2.0
woods 54 30 0 -9 hills 18
)PLAN",
