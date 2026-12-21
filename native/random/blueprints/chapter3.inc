// Hard chapter 3, "Lifts" (v28): the way moves. Rides with company, jump pads, and roads that part and meet again.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Elevators. A cliff to be ridden or climbed, a crossing in the air, and back over everything on iron.
level 601 like 301 time 600 face 0 name The Elevators
open
lamps 0.12
look ridge
base snow
floor -2 -2 5 5 1 d8
road 1 0 3 0 5 d6
floor -3 6 7 4 1 d8
walk Yeti_Little -2 7 1  2 8 1
sign e 2 6 1
floor -3 11 7 5 13 d20
lift L 5.3 9.6 1  5.3 9.6 12.6
line Raven_Elevator 2.6 9.6 6  8 9.6 6
line Raven_Elevator 8 9.6 10  2.6 9.6 10
# for those who climb
hop stone d5 -5 8 3.2  -5 10 5.6  -5 12 8  -5 14 10.4
row a -5 8 3.2  -5 14 10.4 7
foe Snowman_Standing -3 13 13 w
walk PolarBear -1.5 11.5 13  2.5 13.5 13
save 1 15
sign n 2 15 13
# through the air
lift L 0 17.8 13  0 22.4 17
line Raven_Elevator -2.4 19 15.6  2.4 19 15.6
line Raven_Elevator 2.4 21.4 17.6  -2.4 21.4 17.6
floor -3 25 6 4 17.4 d23
walk Yeti_Little -2 26 17.4  0.25 26 17.4
walk Yeti_Little 1 27 17.4  -2 27 17.4
foe Snowman_Standing 2 28 17.4 s
save 2 25
sign e 2 26 17.4
base iron
look bare
road 17.4 4 27 9 27
push n 6 27 17.4 clear
mill e 8 27 17.4 clear
look ridge
lift S 11 25.6 17.4  11 19.4 22
line Raven_Elevator 13 22.6 21  9 22.6 21
base snow
floor 10 14 4 4 22 d28
walk PolarBear 12 15 22  13 16 22
foe Snowman_Standing 13 14 22 w
save 10 15
save 1.0 8.0 25.0
sign w 10 14 22
# over the cliff, over the yard
trap A 7.8 15 22.2
hop iceL 5.4 14.4 21
jump 3.4 12.4 20
base iron
look bare
road 25 1 10 1 5
mill n 1 8 25 clear
look ridge
lift S -0.6 3.6 25  -5.6 1.6 22
line Raven_Elevator -3 4.4 24.5  -3 0.6 24.5
exit -7.8 1 21.6
base snow
# under the shaft
hop iceL 6 6.2 -0.4
hop iceL 8.8 6 -1.2
floor 11 4 3 4 -1.6 d6
walk Hedgehog 12 5 -1.6  12 7 -1.6
c 13 4  13 7
b 8.8 6  11 7
# only with a dash
side
hop ground -6.2 26.4 17.4
hop snowS -6.2 28.8 18.8
b -6.5 26.2  -5.9 26.2  -6.2 26.8
c -6.2 26.4  -6.2 28.8
endside
life -5 14 10.4
row a 5.3 9.6 3  5.3 9.6 11 3
row a 0 18.6 14  0 22 17 3
fill
sign s 9.3 27.0 17.4
woods 31 50 0 -10 hills 18 vulcan 2 giants 8
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Two Ways. Twice the road parts: one way moves, on the other they wait for you. Then a long ride for everyone.
level 602 like 302 time 560 face 0 name Forked Shaft
open
lamps 0.12
look ridge
base snow
floor -2 -2 5 5 1 d8
sign w -2 2 1
sign e 2 2 1
# the moving way
lift L -4.6 0 1  -4.6 6 4
lift L -7 8 4  -7 14 6.6
line Raven_Elevator -9 11 6  -5 11 6
hop iceL -4.5 15.4 7
# the way of the bears
road 1 3 1 6 1 d6
floor 7 3 3 3 1 ice
floor 6 2 5 5 1 d8
walk PolarBear 7 3 1  9 3 1
walk Yeti_Little 9 5 1  7 5 1
hop stone d6 8 8 3.4
floor 6 10 5 4 5.8 d12
walk PolarBear 7 11 5.8  9 12 5.8
foe Snowman_Standing 10 13 5.8 s
hop iceS 4.3 12.6 6.8
# where they meet
floor -2 13 5 5 7.6 d14
walk Yeti_Little -1 14 7.6  1 14 7.6
save 0 16
sign w -2 17 7.6
sign e 2 17 7.6
# above: a jump pad and the machines
jump -1.6 19.2 7.4
base iron
look bare
road 13.4 -4 21 -4 26
push e -4 22 13.4 clear
mill n -4 25 13.4 clear
base snow
look ridge
# below: a lane of ice and what runs on it
hop ice d6 2 19.2 6.2
floor 1 21 3 8 5 ice d10
walk PolarBear_Quick 2 21 5  2 28 5
foe Ice_Prick_A 1 24 5 s
foe Ice_Prick_B 3 26 5 s
hop stone d6 1 30.4 7.2
hop stone d6 -1 31 9.6
hop stone d6 -3 30 11.8
# and meet again
floor -8 28 4 4 13.4 d19
walk PolarBear -8.5 30.5 13.4  -7.5 31.5 13.4
save -7 29
sign w -8 31 13.4
# the ride
lift L -10.2 29.4 13.4  -10.2 10.4 16.6
side
hop treeS -13.8 25.4 15.2  -13.8 19.6 16  -13.8 13.8 16.8
foe Snowman_Standing -13.8 25.4 15.2 e
foe Snowman_Standing -13.8 19.6 16 e
foe Snowman_Standing -13.8 13.8 16.8 e
life -14.1 14.2
endside
line Raven_Elevator -12 26.4 15.6  -8.4 26.4 15.6
line Raven_Elevator -8.4 21.4 16.2  -12 21.4 16.2
line Raven_Elevator -12 16.4 16.8  -8.4 16.4 16.8
floor -13 5 5 4 17 d23
walk Yeti_Little -12 6 17  -10 6 17
walk PolarBear -10 6 17  -12 6 17
save -10 8
sign e -9 5 17
trap A -7 6 17.4
trap B -4.8 5 18
jump -2.4 3.8 17.6
exit 0.8 1.6 23
# only with a dash
side
hop ground 13.1 12 5.8
hop snowS 13.1 14.5 7.4
b 12.8 11.8  13.4 11.8  13.1 12.4
c 13.1 12  13.1 14.5
endside
c 10 2  3 28

row b -10.2 27 15  -10.2 13 17.4 5
fill
sign s -9.9 25.0 14.2
sign w -4.0 25.7 13.4
woods 32 50 0 -10 hills 18 vulcan 2 giants 8
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Long Way Down. This one starts on the summit; each ledge shows the next, far below.
level 603 like 303 time 720 face 0 name The Long Way Down
open
lamps 0.12
look ridge
base snow
floor -1 -1 3 3 46 d14
road 45.2 0 2 0 5 ice d5
floor -3 7 7 3 43 d11
walk Penguin_Walk_Only -2 8 43  3 8 43
foe Snowman_Standing 3 9 43 w
sign e 3 7 43
log 41 5 8 9 8
line Raven_Elevator 7 5.6 42.4  7 10.4 42.4
floor 11 7 3 3 39 d11
foe Snowman_Standing 13 7 39 w
lift L 12 11.4 39  12 16 33
line Raven_Elevator 9.6 13.4 36.6  14.4 13.4 36.6
floor 9 19 4 2 32 ice
floor 8 18 6 4 32 d12
walk PolarBear_Quick 9 21 32  12 21 32
walk Yeti_Little 12 21 32  9 21 32
save 11.0 9.0 39.0
save 10 19
sign w 8 18 32
# to the west, on trunks and traps
trap A 6 19.6 31
hop treeS 3.4 20 30
spin L -0.4 20.4 28.6
hop treeS -4.4 20 27.6
floor -10 19 3 3 26 ice
floor -11 18 5 5 26 d13
walk PolarBear -9 18 26  -7 20 26
foe Snowman_Standing -11 22 26 e
foe Snowman_Standing -11 18 26 n
save -9 21
sign n -7 22 26
# the slide
look bare
road 25 -9 24 -9 33 ice d5
push e -9 27 25 clear
push e -9 31 25 clear
look ridge
line Raven_Elevator -11 29 26.4  -7 29 26.4
floor -11 35 5 4 22.6 d11
walk Yeti_Little -10.5 36.5 22.6  -8.5 36.5 22.6
walk Yeti_Little -8 37 22.6  -10 37 22.6
# down and east
lift L -4.6 36.6 22.6  2 36.6 17
line Raven_Elevator -1.4 39 20.6  -1.4 34 20.6
floor 4 35 5 4 16 d10
walk PolarBear 3.5 37.5 16  5.5 38.5 16
save -7.0 35.0 22.6
save 5 36
sign e 8 35 16
base iron
look bare
road 15 10 36 18 36
mill e 12 36 15 clear
push n 14 36 15 clear
mill e 16 36 15 clear
base snow
look ridge
floor 21 35 3 3 12.4 ice
floor 20 34 5 5 12.4 d9
walk PolarBear_Quick 21 34 12.4  23 34 12.4
walk PolarBear 23 38 12.4  21 38 12.4
foe Yeti_Short 24 38 12.4 w
save 21 36
sign s 22 34 12.4
hop iceL 22 31.4 11
trap B 22.4 29 10
lift S 23 27 9.4  25 21.6 6
line Raven_Elevator 22 24 8.6  26.4 24 8.6
exit 25 19.4 5.4
# only with a dash
side
hop ground -13.6 20 26
hop snowS -13.6 22.4 27.4
b -13.9 19.8  -13.3 19.8  -13.6 20.4
c -13.6 20  -13.6 22.4
endside
c -11 38  8 38
life -11 35 22.6
row a 12 12 38.4  12 15.6 34 3
fill
sign e 0.0 5.3 45.0
woods 33 50 0 -8 hills 22 vulcan 2 giants 10
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Four Floors. Each lift goes up to another world; who falls lands on the floor below and rides again.
level 604 like 304 time 620 face 0 name The Sky Shaft
open
lamps 0.12
look ridge
base snow
floor -4 -2 9 7 1 d8
walk Yeti_Little -3 3 1  3 3 1
foe Snowman_Standing -4 4 1 e
sign e 3 2 1
lift L 6.4 3.8 1  6.4 3.8 12.6
line Raven_Elevator 4 3.8 7  8.8 3.8 7
# the second floor: bears on ice
floor 4 7 6 4 13 ice
floor 3 6 8 7 13 d6
walk PolarBear 4 8 13  9 8 13
walk PolarBear 9 10 13  6.5 10 13
foe Snowman_Standing 10 12 13 w
spike dark 6 9 13 s
spike dark 7 9 13 s
save 4 11
sign w 3 12 13
base iron
look bare
road 13 1 11 -4 11
mill e 0 11 13 clear
push n -2 11 13 clear
base snow
look ridge
floor -8 10 3 3 13 d5
walk Yeti_Little -8.5 11 13  -6.5 11 13
lift L -7 7.6 13  -7 7.6 24.6
line Raven_Elevator -9.4 7.6 18  -4.6 7.6 18
line Raven_Elevator -4.6 7.6 22  -9.4 7.6 22
# the third: in the aim of three
floor -8 0 7 6 25 d6
walk Penguin_Walk_Only -7 2 25  -3 2 25
walk Yeti_Little -3 1 25  -7 1 25
foe Snowman_Standing -2 5 25 w
foe Snowman_Standing -8 0 25 e
foe Yeti_Short -8 5 25 s
save -5 4
sign e -2 2 25
lift L 0.2 2 25  4.6 2 27
line Raven_Elevator 2.4 4.6 27.6  2.4 -0.6 27.6
hop iceS 6.8 2.6 28
trap A 8.8 3.6 28.4
floor 11 3 4 4 29 d9
walk PolarBear 13 3 29  14 4 29
save 12 5
sign n 14 6 29
spin L 12.6 9 30
hop treeS 13 12.6 31.4
lift S 10.4 14.6 31.4  10.4 14.6 36.6
line Raven_Elevator 12.4 14.6 34.4  9.4 14.6 34.4
# the last
floor 3 14 5 4 37 ice
floor 2 13 7 6 37 d8
walk PolarBear_Quick 3 15 37  5 15 37
walk PolarBear_Quick 7 17 37  3 17 37
foe Yeti_Short 2 18 37 s
save 7 14
sign n 5 18 37
jump 5 20.6 36.6
trap B 5 23 41.6
exit 5 25.4 42
# only with a dash
side
hop ground -10.9 2 25
hop snowS -10.9 4.4 26.4
b -11.2 1.8  -10.6 1.8  -10.9 2.4
c -10.9 2  -10.9 4.4
endside
c -4 -2  10 6
life 14 3
row a 6.4 3.8 3  6.4 3.8 11 3
row a -7 7.6 15  -7 7.6 23 3
fill
sign s -5.7 10.0 13.0
sign n 6.1 3.8 2.5
woods 34 50 0 -10 hills 18 vulcan 3 giants 10
)PLAN",
