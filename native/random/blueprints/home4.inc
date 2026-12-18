// Homeward, chapter 4, "The Old Workshop" (v50): where the toys came from. Walls, wheels and every machine once more.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Rusty Gate. The front court, the gate between its two towers, and up onto the wall.
level 601 like 501 time 840 face 0 name The Rusty Gate
mixed
look yard
base stone
floor -1 -1 3 3 4 d8
road 4 0 2 0 5 d6
walk Wintertroll 0 3 4  0 5 4
floor -3 6 7 4 4 d8
walk PolarBear -1 9 4  1 9 4
foe Campfire 3 9 4 s
save 0 7
# the gate
look works
side
floor -4 13 2 2 13 d14
floor 3 13 2 2 13 d14
endside
base iron
road 4.8 0 10 0 17
mill n 0 12 4.8
push e 0 15 4.8
drum n M 0 21 5.4
look yard
base stone
floor -2 25 5 5 5.8 d10
walk Wintertroll -1 28 5.8  1 28 5.8
save 2 25
look works
base iron
road 6.4 3 27 8 27 8 24
buffer 5.4 29.8 6.4
push n 6 27 6.4
lift S 8 21.6 6.6  8 16.6 11
line Raven_Elevator 5.5 19 10.4  10.5 19 10.4
road 11.4 8 14 8 10 12 10
foe BuildWall_FirePlace 10 10 12.4 s
# on the wall
base stone
floor 14 8 4 5 12 d16
walk PolarBear_Quick 15 12 12  17 12 12
save 15 9
base iron
road 12.6 16 13 16 18
hammer n 16 16 12.6
fan 16 22.4 13.2
base stone
floor 14 27 5 4 13.8 d16
foe Wintertroll_Auto 14 30 13.8 s
save 18 28
base iron
road 14.4 19 29 25 29 25 26
hammer e 22 29 14.4
lift S 25 23.6 14.6  25 19.4 19
line Raven_Elevator 22.5 21.5 18.4  27.5 21.5 18.4
road 19.4 25 17 29 17
walk Wintertroll 27 17 19.4  29 17 19.4
drum n S 29 20 20
base stone
floor 28 23 4 4 20.4 d16
exit 29 25 20.4
# the gatekeeper's shed
look yard
hop stone d4 -3 0.4 5  -5.2 1.6 6.4
floor -9 1 3 3 7 d9
foe Snowman_Standing -9 3 7 e
c -8 2  -9 1
life -7 3
b -3 0.4  -5.2 1.6
# the watch post
look works
hop stone d4 19.2 9 13.2  21 10.4 14.6
floor 23 9 3 2 15.2 d14
foe Campfire 25 9 15.2 w
c 24 10  23 9
b 19.2 9  21 10.4
# only with a dash
side
hop stone d3 -4 27 6.2
hop snowS -6.9 27 6.6
c -6.9 27
endside
fill
woods 95 14 24 -5 hills 10
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Sleeping Machines. Wheels that stand still, until you come by.
level 602 like 502 time 900 face 0 name The Sleeping Machines
mixed
look works
base stone
floor -1 -1 3 3 6 d9
drum n M 0 5 6.6
row a 0 3.5 6.6  0 6.5 6.6 4
base iron
road 7 0 9 0 12
base stone
floor -3 13 7 6 7 d11
walk PolarBear -2 17 7  2 17 7
foe Campfire -2 15 7 s
foe Campfire 2 18 7 s
save 3 13
drum e L 6.6 16 8
row a 5.6 16 8  7.6 16 8 3
base iron
road 8.4 10 16 14 16 14 12
hammer e 12 16 8.4
drum n XL 14 7.5 9
row a 14 5.5 9  14 9.5 9 5
base stone
floor 12 0 5 4 9.4 d13
walk Wintertroll 13 1 9.4  15 1 9.4
save 16 3
lift L 18.5 1 9.6  18.5 1 16
prop Cogwheel_Vertical_Left 18.5 -3 13
base iron
road 16.6 21 1 24 1 24 5
push e 24 3 16.6
trap A 24 7 17
fan 24 11.4 17.4
road 18 24 16 24 18 19 18
walk Wintertroll 22 18 18  20 18 18
base stone
floor 14 17 4 4 18.6 d16
foe Yeti_Short 14 20 18.6 e
save 17 20
base iron
road 19.2 15 21 15 25
mill n 15 23 19.2
base stone
floor 13 27 5 4 19.8 d16
save 15 29
base iron
road 20.4 12 29 8 29 8 25
walk Wintertroll 10 29 20.4  8 29 20.4  8 27 20.4
drum n L 8 21.5 21
row a 8 20.5 21  8 22.5 21 3
road 21.4 8 18 4 18
hammer e 6 18 21.4
base stone
floor -1 16 4 4 22 d4
exit 0 18 22
# the coal store
hop stone d3 -3 0.4 5  -5.2 1.8 3.8
floor -9 1 3 3 3 d7
foe Campfire -9 3 3 e
c -8 2  -9 1
life -7 3
b -3 0.4  -5.2 1.8
# the spare parts
hop stone d3 -5 15 8.2  -7 16.4 9.6
floor -11 15 3 2 10.2 d12
foe Snowman_Standing -11 16 10.2 e
c -10 15  -11 15
b -5 15  -7 16.4
# only with a dash
side
hop stone d3 10 1 9.8
hop snowS 7.1 1 10.2
c 7.1 1
endside
fill
woods 96 10 24 -5 hills 10
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Great Wheel. Around the tower that drove it all, out over the yard, and around it again.
level 603 like 503 time 960 face 0 name The Great Wheel
mixed
look works
base stone
floor -1 -1 3 3 4 d8
base iron
road 4 0 2 0 6
mill n 0 4 4
base stone
floor -3 7 7 3 4.4 d9
walk Wintertroll -3 9 4.4  -1 9 4.4
save 1 7
floor -3 12 6 6 27.2 d26
ring -3 12 6 6 stone 26 4 2 5.8 1.3 d2
base iron
road 10.4 -6 15 -8 15 -8 20
mill n -8 18 10.4
drum e M -4 20.4 11
row a -5.5 20.4 11  -2.5 20.4 11 4
base stone
floor 0 20 4 4 11.6 d14
walk PolarBear 0 23 11.6  1 23 11.6
save 1 20
ring -3 12 6 6 stone 14 11 2 13 1.3 d2
prop Cogwheel_Vertical_Left_X 6 14.5 18
line Raven_Elevator -6 12 23  -6 17 23
walk PolarBear_Quick -1 14 27.2  1 14 27.2
foe Wintertroll_Auto_Big 2 12 27.2 n
save 2 17
fan 6.6 15 27.8
base iron
road 28.4 11 15 15 15
hammer e 13 15 28.4
base stone
floor 17 13 4 4 29 d14
save 19 15
base iron
road 29.6 21 15 25 15 25 10
mill n 25 12 29.6
fan 25 5.4 30.2
road 30.8 25 1 21 1
walk Wintertroll 24 1 30.8  23 1 30.8
base stone
floor 16 -1 4 4 31.4 d16
exit 17 1 31.4
# the oil store
hop stone d3 3 0.4 5  5.2 1.6 6.4
floor 7 1 3 3 7 d9
foe Campfire 9 3 7 w
c 8 2  9 1
life 7 3
b 3 0.4  5.2 1.6
# the far store
hop stone d3 5.2 21 12.8  7 22.4 14.2
floor 9 21 3 2 14.8 d12
foe Snowman_Standing 11 21 14.8 w
c 10 22  9 21
b 5.2 21  7 22.4
# only with a dash
side
hop stone d3 -1 19.4 27.6
hop snowS -1 22.3 28
c -1 22.3
endside
fill
woods 97 10 24 -5 hills 10
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Last Shift. Every machine there is, one more time, and then the lights go out behind you.
level 604 like 504 time 1080 face 0 name The Last Shift
mixed
look works
base stone
floor -1 -1 3 3 5 d9
base iron
road 5 0 2 0 9
push e 0 4 5
hammer n 0 7 5
drum n S 0 12 5.6
drum n L 0 16.2 6.4
row a 0 15.2 6.4  0 17.2 6.4 3
base stone
floor -3 20 6 6 6.8 d11
walk Wintertroll -2 23 6.8  1 23 6.8
foe Campfire -3 25 6.8 s
save 2 20
base iron
road 7.6 3 23 8 23
hammer e 6 23 7.6
trap A 10 23 8
trap B 12 23 8.6
road 9.2 14 23 17 23 17 19
mill n 17 21 9.2
fan 17 14.6 9.8
base stone
floor 15 7 5 4 10.4 d14
walk Wintertroll 16 8 10.4  18 8 10.4
save 19 10
lift L 17 4.5 10.6  17 4.5 18
line Raven_Elevator 14.5 4.5 15  19.5 4.5 15
base iron
road 18.6 17 2 17 0 12 0
push n 14 0 18.6
drum e M 8 0 19.2
row a 6.5 0 19.2  9.5 0 19.2 4
base stone
floor 2 -2 3 4 19.6 d10
save 3 0
base iron
road 20.2 3 2 3 8
hammer n 3 5 20.2
fan 3 12.4 20.8
road 21.4 3 17 3 19
drum n L 3 22.5 22
row a 3 21.5 22  3 23.5 22 3
base stone
floor 1 26 5 5 22.4 d15
walk PolarBear_Quick 2 29 22.4  4 29 22.4
foe Wintertroll_Auto_Big 1 30 22.4 s
save 5 26
base iron
road 23 3 31 3 33
lift S 3 35.4 23.2  3 35.4 28
base stone
floor 1 38 5 4 28.4 d16
exit 3 40 28.4
# the first bench
hop stone d3 -3 0.4 6  -5.2 1.6 7.4
floor -9 1 3 3 8 d10
foe Snowman_Standing -9 3 8 e
c -8 2  -9 1
life -7 3
b -3 0.4  -5.2 1.6
# behind the presses
hop stone d3 -5 22 8  -7 23.4 9.4
floor -11 22 3 2 10 d12
foe Campfire -11 23 10 e
c -10 22  -11 22
b -5 22  -7 23.4
# only with a dash
side
hop stone d3 21.2 8 10.8
hop snowS 24.1 8 11.2
c 24.1 8
endside
fill
woods 98 10 26 -5 hills 10
)PLAN",
