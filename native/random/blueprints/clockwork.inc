// Journeys, chapter 5, "The Clockwork" (v32): the toy factory. Iron walks between cogwheels, rolling drums, every machine there is.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Loading Dock. Between crates and pistons, with the first two drums.
level 601 like 501 time 620 face 0 name The Loading Dock
look works
base stone
floor -1 -1 3 3 4 d8
base iron
road 4 0 2 0 7
buffer 2.4 4 4
buffer -2.4 6 4
base stone
floor -1 9 3 2 4.6 d9
save 0 10
base iron
look bare
road 5.2 3 10 8 10 8 14
push n 5 10 5.2 clear
look works
walk Wintertroll 6.6 10 5.2  8 10 5.2  8 11.4 5.2
floor 6.6 9 2 1 5.2 d6   # v93: room to fight
drum n M 8 18.3 5.8
base stone
floor 7 22 3 2 6 d10
save 8 23
base iron
look bare
road 6.6 5 23 0 23 0 27
mill e 3 23 6.6 clear
look works
walk Wintertroll 0 23 6.6  0 24.5 6.6
floor 1 23 1 3 6.6 d6   # v93: room to fight
hop stone d3 0 29.4 7.6  2.2 30.6 8.8  4.6 31 10
look bare
road 10.4 7 31 12 31
buffer 9.5 31 10.4
look works
prop Danger_A 7.2 30.2 10.6
spike dark 11.4 31 10.4 w
base stone
floor 14 30 3 2 10.8 d12
save 0.0 29.4 7.6
save 15 31
base iron
look bare
road 11.4 15 28 15 21
push e 15 26 11.4 clear
look works
walk PolarBear_Quick 15 24 11.4  15 21 11.4
floor 16 21 1 4 11.4 d6   # v93: room to fight
drum e M 19.4 21 12
base stone
floor 23 20 3 2 12.2 d14
save 24 21
base iron
road 12.8 24 23 24 30 28 30
mill n 24 26 12.8 clear
buffer 26.4 27.4 12.8
walk Wintertroll 25.6 30 12.8  28 30 12.8
floor 25.6 31 3 1 12.8 d6   # v93: room to fight
hop stone d3 28 32.2 14
base stone
floor 27 34 3 2 14.6 d15
exit 28 35 14.6
# behind the crates
hop stone d3 -3 0.4 5  -5.2 1.6 6.4  -7.4 0.6 7.6
floor -11 0 3 2 8 d10
foe Campfire -11 1 8 e
c -10 0  -9 1
life -10 1
b -5.2 1.6
# the upper dock
hop stone d3 10.6 14.4 6.4  12.6 13 7.8
base iron
road 8.4 14 11 14 8 18 8
walk Penguin_Walk_Only 14 9 8.4  14 8 8.4  17 8 8.4
floor 15 8 1 2 8.4 d6   # v93: room to fight
base stone
floor 20 7 3 2 9 d12
foe Snowman_Standing 22 8 9 w
c 21 7  20 8
b 12.6 13
# only with a dash
side
hop stone d3 11 23 6.4
hop snowS 13.9 23 6.8
c 13.9 23
endside
# v97: more fights on the wide places
floor 23 23 1 2 12.8 d7
walk Wintertroll 24 23 12.8  24 24 12.8
line Raven_Elevator 7 28.5 11.7  7 33.5 11.7
line Raven_Elevator -2.5 5 5.3  2.5 5 5.3
line Raven_Elevator 5 20.5 7.9  5 25.5 7.9
fill
sign n 22.7 21.0 12.2
sign e 15.0 22.3 11.4
sign s 14.3 30.0 10.8
sign e 0.0 29.7 7.6
sign w 7.0 21.7 6.0
sign n 7.7 12.0 5.2
sign e 1.0 9.3 4.6
woods 71 10 24 -4 hills 10
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Drums. They never stop turning: walk against them.
level 602 like 502 time 640 face 0 name Rolling Barrels
look works
base stone
floor -1 -1 3 3 6 d9
drum n S 0 4 6.4
row a 0 3.4 6.4  0 4.6 6.4 2
drum n M 0 9.3 7
row a 0 7.8 7  0 10.8 7 4
base iron
road 7.4 0 13 4 13
walk Wintertroll 2 13 7.4  4 13 7.4
floor 2 14 3 1 7.4 d6   # v93: room to fight
drum e L 7.6 13 8
row a 6.8 13 8  8.4 13 8 3
base stone
floor 11 12 3 2 8.4 d11
save 12 12
base iron
look bare
road 9 12 10 12 6
hammer n 12 8 9
look works
drum n XL 12 1.6 9.6
row a 12 -0.4 9.6  12 3.6 9.6 5
base stone
floor 11 -4 3 2 10 d12
save 12 -3
base iron
look bare
road 10.6 15 -3 19 -3 19 1
push n 17 -3 10.6 clear
look works
walk Penguin_Walk_Only 19 -2 10.6  19 1 10.6
floor 20 -2 1 4 10.6 d6   # v93: room to fight
drum n S 19 3.9 11.2
row a 19 3.3 11.2  19 4.5 11.2 2
drum n S 19 8 12
row a 19 7.4 12  19 8.6 12 2
drum n M 19 12.6 12.8
row a 19 11.1 12.8  19 14.1 12.8 4
base stone
floor 18 16 3 2 13 d14
save 19 17
save 10.6 28.0 15.0
fan 19 21.4 13.6
base iron
road 14.4 19 26 19 28 15 28
walk PolarBear_Quick 18 28 14.4  15 28 14.4
floor 15 29 4 1 14.4 d6   # v93: room to fight
drum e XL 10.6 28 15
row a 8.6 28 15  12.6 28 15 5
base stone
floor 4 27 3 2 15.4 d16
exit 5 28 15.4
# the store under the drums
hop stone d3 -3 0.4 5  -5.2 1.8 3.8
base iron
road 2.4 -7 3 -7 8 -3 8
walk Wintertroll -7 5 2.4  -7 8 2.4
floor -6 5 1 4 2.4 d6   # v93: room to fight
base stone
floor -4 10 3 2 3 d7
foe Campfire -4 11 3 e
c -3 10  -2 11
life -3 11
b -5.2 1.8
# one drum too many
drum e S 23.2 17 13.6
hop stone d3 26 17.4 14.4
floor 28 16 3 2 15 d14
foe Snowman_Standing 30 17 15 w
c 29 16  28 17
b 26 17.4
# only with a dash
side
hop stone d3 8 -3 10.4
hop snowS 5.1 -3 10.8
c 5.1 -3
endside
# v97: more fights on the wide places
line Raven_Elevator 9.5 8 10.3  14.5 8 10.3
line Raven_Elevator 15 -5.5 11.9  15 -0.5 11.9
line Raven_Elevator -3 5.5 3.7  -3 10.5 3.7
fill
sign w 19.0 25.7 14.4
sign n 18.7 -1.0 10.6
sign e 13.0 -2.7 10.0
sign s 11.3 12.0 8.4
sign e 2.0 12.7 8.6
woods 72 10 24 -4 hills 10
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Great Gears. Up and around, between the great cogwheels.
level 603 like 503 time 660 face 0 name Gearworks Ascent
look works
base stone
floor -1 -1 3 3 4 d8
base iron
road 4 0 2 0 6
prop Danger_A 0.7 2.4 4.2
cog e S L 0 8.2 2.4
road 6.4 0 10 5 10
walk Wintertroll 3 10 6.4  5 10 6.4
floor 3 11 3 1 6.4 d6   # v93: room to fight
cog e S R 7.8 10 3.8
lift S 10.0 10 7.6  11.6 10 10.6
base stone
floor 13 9 3 2 11 d13
save 14 10
base iron
look bare
road 11.6 14 7 14 1
mill3 n 14 4 11.6
look works
drum n S 14 -1.9 12.2
row a 14 -2.5 12.2  14 -1.3 12.2 2
hop stone d3 14 -4.8 13.4
look bare
road 14.4 12 -6 7 -6
push n 10 -6 14.4 clear
look works
prop Danger_A 11.8 -5.2 14.6
base stone
floor 3 -7 3 2 15 d16
save 14.0 -4.8 13.4
save 4 -6
fan -0.6 -6 15.6
base iron
road 16.2 -5 -6 -8 -6 -8 -2
walk Wintertroll -8 -5 16.2  -8 -4.25 16.2
floor -7 -5 1 2 16.2 d6   # v93: room to fight
hop stone d3 -8 0.6 17.6  -8 3 19
look bare
road 19.4 -8 5 -8 11
mill3 n -8 8 19.4
look works
prop Danger_A -8.7 5.2 19.6
base stone
floor -9 13 3 2 20 d18
save -8.0 -2.0 16.2
save -8 14
base iron
look bare
road 20.6 -6 14 0 14
hammer e -3 14 20.6
look works
drum e S 3 14 21.2
row a 2.4 14 21.2  3.6 14 21.2 2
base stone
floor 5 13 3 2 21.4 d18
exit 6 14 21.4
# the wheel house
hop stone d3 3 0.4 5  5.2 1.6 6.2
floor 7 2 3 2 6.8 d10
foe Campfire 9 2 6.8 w
c 7 2  8 3
life 8 2
b 5.2 1.6
# the far store
drum e S 18 10 11.6
hop stone d3 21 10.4 12.6
base iron
road 13.2 23 10 24 10 24 14
walk Penguin_Walk_Only 24 12 13.2  24 14 13.2
floor 25 12 1 3 13.2 d6   # v93: room to fight
base stone
floor 23 16 3 2 13.8 d14
foe Snowman_Standing 23 17 13.8 s
c 24 16  25 17
b 21 10.4
# only with a dash
side
hop stone d3 4 -9.2 15.4
hop snowS 4 -12.1 15.8
c 4 -12.1
endside
# v97: more fights on the wide places
floor -6 15 2 1 20.6 d7
walk Wintertroll -6 14 20.6  -5 14 20.6
line Raven_Elevator 11 -8.5 15.7  11 -3.5 15.7
floor 15 1 1 2 11.6 d7
walk Yeti_Little 14 1 11.6  14 2 11.6
floor 1 5 1 2 4 d7
walk Wintertroll 0 5 4  0 6 4
line Raven_Elevator -10.5 5 20.7  -5.5 5 20.7
floor -1 15 2 1 20.6 d7
walk Yeti_Little -1 14 20.6  0 14 20.6
floor 7 -5 3 1 14.4 d7
walk Wintertroll 7 -6 14.4  9 -6 14.4
line Raven_Elevator 11.5 7 12.9  16.5 7 12.9
fill
sign e -8.0 11.3 19.4
sign n -5.3 -6.0 16.2
sign w 14.0 -5.1 13.4
sign s 13.3 9.0 11.0
sign e 0.0 8.5 6.3
woods 73 10 24 -5 hills 10
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Last Delivery. Every machine once more, and then home.
level 604 like 504 time 760 face 0 name The Last Delivery
look works
base stone
floor -1 -1 3 3 5 d9
base iron
look bare
road 5 0 2 0 8
hammer n 0 5 5
look works
drum n M 0 12 5.8
base stone
floor -1 16 3 2 6.2 d10
save 0 17
base iron
look bare
road 6.8 3 17 8 17
push n 6 17 6.8 clear
base stone
look works
hop stone d3 10 17.6 8  12 16.6 9.4
floor 14 15 3 2 10 d12
save 15 16
base iron
look bare
road 10.6 15 13 15 6
mill3 n 15 10 10.6
stamp 15 12 10.6
look works
walk PolarBear_Quick 15 8 10.6  15 6 10.6
floor 16 6 1 3 10.6 d6   # v93: room to fight
fan 15 1.6 11.2
base stone
floor 14 -4 3 2 11.6 d13
save 15 -3
base iron
look bare
road 12.2 18 -3 23 -3 23 0
hammer e 20 -3 12.2
look works
walk Wintertroll 23 -2 12.2  23 0 12.2
floor 24 -2 1 3 12.2 d6   # v93: room to fight
lift S 23 2.4 12.4  23 6.4 16.4
drum n L 23 9.8 17.2
base stone
floor 22 13 3 2 17.4 d17
save 23 14
base iron
road 18 23 16 23 20
walk Penguin_Walk_Only 23 18 18  23 20 18
floor 24 18 1 3 18 d6   # v93: room to fight
trap A 23 22.3 18.6
hop stone d3 23 24.6 19.4
look bare
road 20 21 25 15 25
hammer e 18 25 20
look works
drum e XL 11 25 20.8
base stone
floor 5 24 3 2 21.2 d18
save 21.0 25.0 20.0
save 6 25
fan 2 25 21.8
base iron
road 22.4 -2 25 -5 25 -5 28
walk Wintertroll -4.5 25 22.4  -5.5 25 22.4  -5.5 28 22.4
floor -5.5 24 2 1 22.4 d6   # v93: room to fight
base stone
floor -6 30 3 2 23 d20
exit -5 31 23
# the sorting hall
hop stone d3 -3 16.6 7.4  -5.2 17.6 8.8
base iron
road 9.4 -7 17 -12 17 -12 13
walk Wintertroll -9 17 9.4  -12 17 9.4
floor -12 18 4 1 9.4 d6   # v93: room to fight
drum n S -12 10.1 10
base stone
floor -13 6 3 2 10.4 d12
foe Snowman_Standing -12 6 10.4 n
c -13 7  -11 6
life -11 7
b -5.2 17.6
# the roof of the dock
hop stone d3 26 14 18.6  28.2 13 20
floor 30 12 3 2 20.6 d18
foe Campfire 32 13 20.6 w
c 31 12  30 13
b 28.2 13
# only with a dash
side
hop stone d3 11 -3 12
hop snowS 8.1 -3 12.4
c 8.1 -3
endside
# v97: more fights on the wide places
floor 1 7 1 2 5 d7
walk Wintertroll 0 7 5  0 8 5
line Raven_Elevator 8 14.5 8.1  8 19.5 8.1
floor 15 26 2 1 20 d7
walk Yeti_Little 15 25 20  16 25 20
floor 4 18 3 1 6.8 d7
walk Wintertroll 4 17 6.8  6 17 6.8
line Raven_Elevator 12.5 13 11.9  17.5 13 11.9
floor -11 13 1 2 9.4 d7
walk Yeti_Little -12 13 9.4  -12 14 9.4
line Raven_Elevator 19 -5.5 13.5  19 -0.5 13.5
fill
sign n -2.3 25.0 22.4
sign w 23.0 24.3 19.4
sign n 20.7 -3.0 12.2
sign e 1.0 16.3 6.2
woods 74 10 26 -5 hills 10
)PLAN",
