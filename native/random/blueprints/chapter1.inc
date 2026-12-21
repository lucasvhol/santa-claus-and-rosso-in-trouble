// Hard chapter 1, "Towers" (v27). See random/blueprint.hpp for the commands. x grows to the east, z to the north.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Twin Towers. A spiral is learned on the first tower, turned round on the second, and the way out passes over the start.
level 601 like 101 time 420 face 0 name Twin Towers
open
lamps 0.14
look yard
floor -2 -2 5 5 1 d6
rail w -2 -2 5 1
rail s -2 -2 5 1
road 1 0 3 0 6 d2
floor -1 7 3 3 1 d6
walk Wintertroll -1 8 1  1 8 1
sign n 1.5 3.4 1
hop pillar d8 -2 11 2
# the first tower, clockwise
floor -2 13 4 4 13 d16
ring -2 13 4 4 stone 0 7 2 3 1.6 d2 gap
save -4 11 3.0
save -1 15
rail n -2 16 1 13
rail n 1 16 1 13
sign e 1 13 13
# across
lift L 3.5 14 13  7 14 13
# the second tower, the other way round
floor 10 13 3 3 25 d28
ring 10 13 3 3 stone 2 3 2 13 1.6 d2 ccw
trap A 13 12 17.8
ring 10 13 3 3 stone 10 4 2 19.4 1.6 d2 ccw
line Raven_Elevator 14.6 10 18  14.6 17 21
save 11 14
save 7 7 19
sign s 12 13 25
# down again, over the way you came
hop snow 11 10 23
hop snow 9.2 8 21.4
floor 4 4 4 4 19 d5
hop stone d1 4 4 21  7 7 21
walk Wintertroll 5 5 19  4 7 19
walk Wintertroll 5 4 19  7 4 19
hop pillar d8 3 1.8 17.6
hop stone d4 1 0.6 16
trap B -1.1 0.2 14.6
hop pillar d8 -3 -1.4 13
exit -4.5 -4 13
# the low road: from the landing down to the west, a jump pad leads back up
hop snow -4 8 -0.5
hop snow -6.4 9 -2
floor -10 9 2 2 -2 d4
road -2 -9 11 -9 13 -7 13 d2
jump -5.4 13 -2
b -4 8  -6.4 9  -10 9  -9 9  -10 10  -9 10  -9 12  -8 13
c -9 13  -7 13
row b -5.4 13 0  -5.4 13 4 3
walk Wintertroll -10 10 -2  -9 9 -2
line Raven_Elevator 8.2 4 20.5  8.2 10 22.5
# only with a dash: the island north of the first tower
side
hop ground -0.5 19.3 13
hop snowS -0.5 21.6 14.4
b -0.8 19  -0.2 19.6  -0.8 19.6
c -0.2 19  -0.5 21.6
endside
a -1 1  1 1  -1 -1  1 -1
row a 0 3 1  0 6 1 4
a -1 7  1 7  -1 9  1 9  0 9
a -2 11
a -4 11 -4 13 -4 15 -4 17 -3 18 -1 18 1 18
a -2 13  1 13  -2 16  1 16
b -2 14  -2 15  0 16  0 13
row a 4 14 13.6  6.6 14 13.6 3
a 9 14  9 12  11 12  13 14  13 16  11 16  9 16
c 13 12
a 10 13  12 13  10 15  12 15
b 11 13  11 15  10 14  12 14
a 11 10  9.2 8
a 5 5  6 5  5 7  6 7  4 6  7 4  4 5  7 5
b 4 4  7 6  6 4  4 7
c 5.5 5.5  6.5 6
a 3 1.8  1 0.6  -3 -1.4
b 2 2  -2 2  -2 -2  2 -2
c 1 8  -4.5 -4  0 -2
a 0 8  -1 0  1 0  0 1  1 14  1 15  -1 14  -1 13
life 0 14 13
woods 11 95 9 -4
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The High Wall. First the way leads under a rampart, then up a tower and back along the top of it.
level 602 like 102 time 480 face 0 name The High Wall
open
lamps 0.14
look yard
floor -1 -1 3 3 1 d6
rail s -1 -1 3 1
road 1 0 2 0 4 d2
floor -3 5 7 5 1 d6
walk Wintertroll -2 6 1  2 6 1
walk Wintertroll 2 8 1  -2 8 1
sign n 1.5 10.6 1
road 1 0 10 0 15 d2
floor -2 16 5 4 1 d6
walk Wintertroll -1 18 1  1 18 1
save 0 16
sign e 3 19 1
# up the east tower
hop pillar d8 4 18 2.5  6 18 3.8  8 17.4 5
hop stone d4 9.6 16.8 5.8
floor 11 11 4 4 19 d22
ring 11 11 4 4 stone 5 4 2 6.5 1.7 d2
trap A 15 12 13.4
ring 11 11 4 4 stone 15 3 2 15 1.7 d2
walk Wintertroll 12 12 19  14 12 19
walk Wintertroll 14 14 19  12 14 19
sign w 11 11 19
# back along the rampart, over the road you came by
floor 5 12 6 2 13 d3
save 12.0 15.0 8.2
save 10 13
hop stone d8 7.5 12.5 9
walk Wintertroll 7.5 12.5 13  5 12.5 13
floor -1 12 5 2 13 d3
hop stone d8 2 12.5 9
hop pillar d6 1 15 15.5
foe Yeti_Short 1 15 15.5 s
lift L -3 12.5 10.5  -3 12.5 15.5
floor -9 12 5 2 13 d3
hop stone d8 -7 12.5 9
walk Wintertroll -6 12 13  -8 13 13
hop stone d2 -10 11 14.5
floor -14 11 4 4 16 d19
rail w -14 11 4 16
save -11 12
sign s -13 11 16
# down and round to the exit
hop pillar d6 -12.5 9 14
hop snow -12 6.8 12  -9.6 6 10.5
line Raven_Elevator -10.8 3.4 11.5  -10.8 8.4 11.5
lift S -7.5 5.5 9.5  -5.5 0 7
floor -6 -3 3 2 7 d8
walk Wintertroll -4 -3 7  -6 -3 7
exit -5 -5 7
# the low islands in the west
hop snow -4 17.5 0  -6.2 18.5 -1
floor -10 17 3 3 -2 d4
walk Wintertroll -10 18 -2  -8 18 -2
hop snowS -9 15 -0.8  -9 13.2 0.6
b -4 17.5  -6.2 18.5  -10 17  -8 17  -10 19  -8 19  -9 15
c -9 18  -9 13.2
# only with a dash: the island east of the tower
side
hop ground 17.3 13 19
hop snowS 17.3 15.6 20.6
b 17 12.8  17.6 12.8  17 13.3
c 17.6 13.3  17.3 15.6
endside
a -1 1  1 1  -1 -1  1 -1
row a 0 2 1  0 4 1 3
a -3 5  3 5  -3 9  3 9  -2 7  0 7  2 7  0 9
row a 0 11 1  0 14 1 4
a -2 16  2 16  -2 19  2 19
a 4 18  6 18  8 17.4  9.6 16.8
a 10 15  12 15  14 15  15 14  15 12  15 10  13 10  11 10
a 11 14  14 11  13 12
b 11 12  14 14  12 11  13 14
a 10 12  9 13  8 12  6 13  5 12
b 13 13  5 13  -9 13
a 3 12  1 13  -1 12  1 12
b 3 13  -1 13
row b -3 12.5 14.5  -3 12.5 17.5 3
a -5 12  -7 13  -9 12
c -5 13
a -10 11
a -14 14  -11 14  -14 11
b -14 12  -13 14  -12 12
a -12.5 9  -12 6.8  -9.6 6
a -6 -3  -4 -2  -5 -5
b -6 -2  -4 -3  0 19  -3 7  3 7
c 0 -1  -2 17  -5 -2  -13 13  12 13
life 14 12
woods 12 100 10 -4
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Great Tower. One tower, three laps around it, each above the last: balconies, stepping stones, islands in the air.
level 603 like 103 time 600 face 0 name The Great Tower
open
lamps 0.14
look street
floor -1 -2 3 4 1 d6
rail s -1 -2 3 1
road 1 0 2 0 3 d2
floor -3 6 7 7 37 d36
# first lap: balconies
floor -4 4 9 2 1 d6
walk Wintertroll -3 4.5 1  3 4.5 1
sign w -1.6 2.8 1
floor -5 6 2 3 3 d4
floor -5 10 2 3 5 d4
walk Wintertroll -4.5 11 5  -4.5 12 5
floor -4 13 3 2 7 d4
floor 0 13 2 2 8.5 d4
floor 3 13 2 2 10 d4
lift L 4.6 11 10  4.6 7 12
floor 4 4 2 2 12 d4
floor 0 4 3 2 13 d3
walk Wintertroll 0 4 13  0.8 5 13
floor -5 4 4 2 14.5 d3
save 1.0 13.0 8.5
save -4 4 14.5
# second lap: stepping stones
hop stone d2 -4 7 16
trap B -4 9 17.2
hop stone d2 -4 11 18.4  -4 13 20  -2 13 21.2
trap A 0 13 22.2
hop stone d2 2 13 23.2
hop pillar d6 0 15.4 24
road 24.4 4 13 4 7 d2
walk Wintertroll 4 11 24.4  4 8 24.4
floor 3 4 2 2 26 d3
floor 0 4 2 2 27.5 d3
floor -4 4 3 2 29 d3
save 4 13 24.4
save -3 5
# third lap: islands in the air
hop snow -6 6 30.4  -7.4 8.4 32
line Raven_Elevator -9 5.4 32.5  -4.8 9.6 32.5
lift L -7.4 10.8 32  -5.4 14.4 33.4
hop snow -2.8 15.2 34.6
save -2.8 15.2 34.6
trap A -0.6 15.4 35.4
hop snow 1.8 15.4 36
hop snowS 3.4 13.6 36.8
walk Wintertroll -2 7 37  2 7 37
walk Wintertroll 2 11 37  -2 11 37
exit 0 9 38
# the low islands in the north, a jump pad leads back up
hop snow -0.5 16.6 6.5  2 18.2 5.4
floor 4 18 3 3 4 d6
walk Wintertroll 4 19 4  6 19 4
jump 7 15.6 4
b -0.5 16.6  2 18.2  4 18  6 18  4 20  6 20
row b 7 15.6 5  7 15.6 8 3
c 5 19  5 20
# only with a dash: the island west of the first lap's end
side
hop ground -8.2 4.5 14.5
hop snowS -8.2 2 16
b -8.5 4.3  -7.9 4.3  -8.2 4.9
c -8.2 4.5  -8.2 2
endside
a -1 1  1 1  -1 -2  1 -2
row a 0 2 1  0 3 1 2
a @1 -4 4  4 5  -2 5  2 4  0 4  0 5
b @1 -4 5  4 4
a @5 -5 6  -4 8  -5 10  -4 12
b @5 -5 8  -5 12
a @10 -4 14  -2 13  0 13  1 14  3 13  4 14
b @10 -3 14  3 14
row a 4.6 10 11.2  4.6 8 12.2 2
a @12 4 4  5 5
a @14.5 0 5  2 4  1 4  -5 5  -3 4  -2 5
b @14.5 -5 4  -2 4
a -4 7  -4 9  -4 11  -4 13  -2 13  0 13  2 13
row a 4 12 24.4  4 8 24.4 4
a 3 4  4 5  0 4  1 5  -4 5  -2 4
b 4 13  3 5  0 5  -2 5
c 0 15.4  4 10
a -6 6  -7.4 8.4  -2.8 15.2  -0.6 15.4  1.8 15.4  3.4 13.6
row b -6.8 12 34  -6 13.4 34.4 2
a -3 6  3 6  -3 12  3 12  0 11
b -1 9  1 9  0 8  0 10
c -3 9  3 9  0 12  0 6
life 4.6 6.4 12
sign s 2.3 12.0 37.0
sign n -7.7 8.4 32.0
sign w 4.0 6.7 24.4
sign s 4.3 12.0 24.4
sign w 4.0 4.7 12.0
sign s 3.3 13.0 10.0
woods 13 100 10 -4
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Castle. Four corner towers, a wall between each two with its own danger, and the keep in the middle holds the exit.
level 604 like 104 time 660 face 0 name The Castle
open
lamps 0.16
look clearing
floor -1 -1 3 3 1 d6
rail s -1 -1 3 1
road 1 0 2 0 5 d2
floor -4 6 9 4 1 d6
walk Wintertroll -3 9 1  3 9 1
walk Wintertroll 3 8 1  -3 8 1
sign w -2.2 5 1
save 0 6
# the south-west tower
hop pillar d8 -6 8 2.5
floor -12 8 4 4 14 d17
ring -12 8 4 4 stone 14 3 2 4 1.5 d2
trap B -13 7 8.5
ring -12 8 4 4 stone 2 3 2 10 1.5 d2 gap
save -11 11
sign n -9 11 14
# the west wall: fires, left and right in turn
floor -11 12 2 14 14 d3
hop stone d8 -10.5 15.5 10  -10.5 21.5 10
foe BuildWall_FirePlace -11 14 15 s
foe BuildWall_FirePlace -10 17 15 s
foe BuildWall_FirePlace -11 20 15 s
foe BuildWall_FirePlace -10 23 15 s
walk Wintertroll -10.5 18.6 14  -10.5 21.6 14
floor -12 26 4 4 15.5 d18
walk Wintertroll -10 28 15.5  -9 29 15.5
save -11 26
sign e -9 29 15.5
# the north wall: broken, with throwers behind it
floor -8 27 3 2 17 d3
floor -4 27 2 2 18.5 d3
trap A -1 27.5 19.4
floor 1 27 2 2 19.5 d3
floor 4 27 2 2 18 d3
floor 7 27 2 2 17 d3
hop pillar d8 -3.5 30 20  4.5 30 19.5
foe Yeti_Short -3.5 30 20 s
floor 9 26 4 4 17 d20
save 11 28
sign s 12 26 17
# the east wall: gone, only lifts are left
lift L 10.5 24 17  10.5 19.4 17
floor 10 16 2 2 18 d8
line Raven_Elevator 13.4 15 20  7.6 19 20
lift L 10.5 14 17  10.5 13.4 21
floor 9 8 4 4 20 d23
walk Wintertroll 10 8 20  12 8 20
walk Wintertroll 12 11 20  12 9.5 20
save 9 11
sign w 9 9 20
# across the courtyard to the keep
hop snow 7.2 12.6 20
hop snowS 5.6 14.4 19
hop snow 4 16 18
floor -2 17 5 5 17 d20
foe Wintertroll_Auto_Big 0 20 17 s
exit 0 18 18
# the courtyard, and a jump pad to a hiding place
road 1 0 10 0 10 d2
floor -4 11 9 4 1 d6
walk Wintertroll -3 12 1  3 13 1
jump 6 12 1
hop snow 7.2 9.6 6.5
b -4 11  4 11  -4 14  4 14  -2 12  2 12  0 14
row b 6 12 2  6 12 6 3
c 0 12  7.2 9.6
# only with a dash: islands outside the walls
side
hop ground -15.4 9.5 14
hop snowS -15.4 12 15.4
b -15.7 9.3  -15.1 9.3  -15.4 9.9
c -15.4 12
hop ground 15.4 27.5 17
b 15.1 27.3  15.7 27.3
c 15.4 27.8
endside
a -1 1  1 1  -1 -1  1 -1
row a 0 2 1  0 5 1 4
a -4 6  4 6  -4 9  4 9  -2 9  2 9
b -4 7  4 8
a -6 8
a -8 8 -9 7 -11 7 -13 7 -14 9 -14 11 -14 13
a -12 8  -9 8  -12 11
b -12 10  -10 11
a -10 14  -11 17  -10 20  -11 23  -10 25
b -11 12  -11 25  -10 12
a -12 26  -9 26  -12 29  -9 28
a -8 27  -6 28  -4 27  -3 28  -1 27.5  1 28  2 27  4 28  5 27  7 27
c -6 27  4 27
a 9 26  12 29  9 29  12 27
b 10 27  11 29
row a 10.5 23 18  10.5 20.4 18 2
a 10 16
b 11 16
c 10 17
a 9 8  12 8  11 10
b 12 10  10 8
a 7.2 12.6  5.6 14.4  4 16
a -2 17  2 17  -2 21
b 2 21  -2 19  2 19
c -1 17  1 21  0 21
life 0 13
sign w 10.0 15.7 18.0
woods 14 105 10 -4
)PLAN",
