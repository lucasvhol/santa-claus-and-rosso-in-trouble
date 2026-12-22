// Homeward, chapter 4, "Silent Workshop": where the toys came from. Walls, wheels and every machine once more.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Rusty Gate. The front court, the gate between its two towers, and up onto the wall.
level 601 like 501 time 1320 face 0 name The Rusty Gate
mixed
lamps 0.11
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
look bare
road 4.8 0 10 0 17
mill n 0 12 4.8 clear
push e 0 15 4.8 clear
look works
drum n M 0 21 5.4
look yard
base stone
floor -2 25 5 5 5.8 d10
walk Wintertroll -1 28 5.8  1 28 5.8
save 2 25
look works
base iron
look bare
road 6.4 3 27 8 27 8 24
stamp 3.5 27 6.4
look works
prop Danger_A 3.2 26.2 6.6
push n 6 27 6.4 clear
lift S 8 21.6 6.6  8 16.6 11
line Raven_Elevator 5.5 19 10.4  10.5 19 10.4
road 11.4 8 14 8 10 12 10
foe BuildWall_FirePlace 10 10 12.4 s
# on the wall
base stone
floor 14 8 4 5 12 d16
walk PolarBear_Quick 15 8 12  17 8 12
save 8.0 24.0 6.4
save 15 12
base iron
look bare
road 12.6 16 13 16 18
hammer n 16 16 12.6
look works
fan 16 22.4 13.2
base stone
floor 14 27 5 4 13.8 d16
foe Wintertroll_Auto 14 30 13.8 s
save 18 28
base iron
look bare
road 14.4 19 29 25 29 25 26
hammer e 22 29 14.4
look works
lift S 25 23.6 14.6  25 19.4 19
line Raven_Elevator 22.5 21.5 18.4  27.5 21.5 18.4
road 19.4 25 17 29 17
walk Wintertroll 27 17 19.4  29 17 19.4
drum n S 29 20 20
base stone
floor 28 23 4 4 20.4 d16
save 31 24
# ---- the second act (v51)
look works
base iron
look bare
road 20.4 32 24 37 24
push n 34 24 20.4 clear
look works
walk Wintertroll 36 24 20.4  37 24 20.4
drum e M 41 24 21
row a 39.4 24 21  42.6 24 21 4
base stone
floor 44.9 22 5 5 21.4 d8
save 45.9 25
walk PolarBear_Quick 48.9 26 21.4  48.9 23 21.4
base iron
look bare
road 21.4 47.9 27 47.9 32
hammer n 47.9 29 21.4
look works
fan 47.9 35.4 22
base stone
floor 45.9 39 5 5 22.4 d8
save 48.9 40
walk Wintertroll 45.9 43 22.4  48.9 43 22.4
foe Campfire 49.9 43 22.4 s
base iron
lift S 52.1 42 22.6  57.1 42 26.8
line Raven_Elevator 54.6 44.5 26.1  54.6 39.5 26.1
look bare
road 27.2 59.4 42 64.4 42
mill e 61.4 42 27.2 clear
look works
walk Wintertroll 63.4 42 27.2  64.4 42 27.2
drum e S 67.4 42 27.8
row a 66.8 42 27.8  68 42 27.8 2
road 28.2 70.3 42 73.3 42
trap A 75.3 42 28.6
base stone
floor 77.5 40 5 5 29 d8
save 60.4 42.0 27.2
save 78.5 43
save 80.5 56.9 30.0
walk PolarBear_Quick 81.5 44 29  81.5 41 29
base iron
look bare
road 29 80.5 45 80.5 50
hammer n 80.5 46 29
push e 80.5 49 29 clear
look works
drum n L 80.5 53.5 29.6
row a 80.5 52.4 29.6  80.5 54.6 29.6 3
road 30 80.5 56.9 80.5 60.9
walk Wintertroll 80.5 58.9 30  80.5 60.9 30
trap B 80.5 62.9 30.4
road 30.8 80.5 65.2 80.5 68.2
lift L 80.5 70.4 31  80.5 70.4 36.8
base stone
floor 78.5 72.7 5 5 37.2 d8
prop DECO_Lantern 78.2 77 38.2
prop DECO_Lantern 82.8 77 38.2
exit 80.5 74.7 37.2
look works
base stone
look clearing
base snow
# v93: a side path
hop ground 43.5 41 23.4
floor 40 40 3 3 24.2 d6
prop DECO_Lantern 42.35 42.35 25.2
b 43.5 41  41 41
c 40 41
look works
base stone
# v93: a secret, only with a dash
clear 47.9 44.45
side
hop ground 47.9 45.9 22.8
c 47.9 45.9
endside
look works
base stone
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
# v97: more fights on the wide places
walk Wintertroll 78.5 72.7 37.2  78.5 74.7 37.2
walk PolarBear_Quick -4 13 13  -4 14 13
floor 26 27 1 3 14.4 d7
walk Yeti_Little 25 27 14.4  25 29 14.4
walk Wintertroll 40 40 24.2  40 42 24.2
line Raven_Elevator 72.3 39.5 29.5  72.3 44.5 29.5
line Raven_Elevator -2.5 17 6.1  2.5 17 6.1
walk Wintertroll 4 13 13  4 14 13
line Raven_Elevator 13.5 16 13.9  18.5 16 13.9
walk Yeti_Little 28 26 20.4  30 26 20.4
fill
sign n 47.6 28.0 21.4
sign n 15.7 14.0 12.6
sign n 24.7 19.4 19.0
sign s 23.3 29.0 14.4
sign e 11.0 10.3 11.4
sign s 6.3 27.0 6.4
woods 95 14 24 -5 hills 10
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Sleeping Machines. Wheels that stand still, until you come by.
level 602 like 502 time 1360 face 0 name The Sleeping Machines
mixed
lamps 0.12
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
look bare
road 8.4 10 16 14 16 14 12
hammer e 12 16 8.4
look works
drum n XL 14 7.5 9
row a 14 5.5 9  14 9.5 9 5
base stone
floor 12 0 5 4 9.4 d13
walk Wintertroll 13 1 9.4  15 1 9.4
save 14.0 14.0 8.4
save 16 3
lift L 18.5 1 9.6  18.5 1 16
cog e S L 18.5 -3 13
base iron
look bare
road 16.6 21 1 24 1 24 5
stamp 22.5 1 16.6
push e 24 3 16.6 clear
look works
trap A 24 7 17
fan 24 11.4 17.4
road 18 24 16 24 18 19 18
walk Wintertroll 22 18 18  20 18 18
base stone
floor 14 17 4 4 18.6 d16
foe Yeti_Short 14 20 18.6 e
save 24.0 5.0 16.6
save 17 20
base iron
look bare
road 19.2 15 21 15 25
mill n 15 23 19.2 clear
base stone
look works
floor 13 27 5 4 19.8 d16
save 13 27
base iron
road 20.4 12 29 8 29 8 25
walk Wintertroll 10 29 20.4  8 29 20.4  8 27 20.4
drum n L 8 21.5 21
row a 8 20.5 21  8 22.5 21 3
look bare
road 21.4 8 18 4 18
hammer e 6 18 21.4
base stone
look works
floor -1 16 4 4 22 d4
save -1 17
# ---- the second act (v51)
look works
drum e L -4.5 17 22.6
row a -3.4 17 22.6  -5.6 17 22.6 3
base iron
look bare
road 23 -7.9 17 -12.9 17
hammer e -9.9 17 23
look works
trap A -14.9 17 23.4
trap B -17 17 23.8
base stone
floor -23.2 15 5 5 24.2 d8
save -20.2 18
walk Wintertroll -23.2 15 24.2  -23.2 18 24.2
fan -22.2 22.4 24.8
base iron
look bare
road 25.2 -22.2 26 -22.2 32
mill n -22.2 30 25.2 clear
push e -22.2 27 25.2 clear
look works
drum n XL -22.2 36.5 25.8
row a -22.2 34.4 25.8  -22.2 38.6 25.8 5
base stone
floor -24.2 40.9 5 5 26.2 d8
save -23.2 41.9
save -41.6 43.9 33.6
save -53.9 43.9 34.4
walk PolarBear_Quick -24.2 44.9 26.2  -21.2 44.9 26.2
foe Campfire -20.2 44.9 26.2 s
lift L -26.4 43.9 26.4  -26.4 43.9 32.2
base iron
road 32.6 -28.7 43.9 -33.7 43.9
walk Wintertroll -30.7 43.9 32.6  -33.7 43.9 32.6
drum e M -37.7 43.9 33.2
row a -36.1 43.9 33.2  -39.3 43.9 33.2 4
look bare
road 33.6 -41.6 43.9 -46.6 43.9
hammer e -43.6 43.9 33.6
look works
trap A -48.6 43.9 34
road 34.4 -50.9 43.9 -53.9 43.9
drum e S -56.9 43.9 35
row a -56.3 43.9 35  -57.5 43.9 35 2
look bare
road 35.4 -59.8 43.9 -63.8 43.9
push n -61.8 43.9 35.4 clear
base stone
look works
floor -68.8 41.9 5 5 35.4 d8
prop DECO_Lantern -69.1 41.6 36.4
prop DECO_Lantern -69.1 46.2 36.4
exit -66.8 43.9 35.4
look works
base stone
look clearing
base snow
# v93: a side path
hop ground -21.2 21.4 25.2
floor -22.2 22.9 3 3 26 d6
prop DECO_Lantern -19.85 22.55 27
b -21.2 21.4  -21.2 23.9
c -21.2 24.9
look works
base stone
# v93: a secret, only with a dash
clear -24.65 17
side
hop ground -26.1 17 24.6
c -26.1 17
endside
look works
base stone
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
# v97: more fights on the wide places
walk Wintertroll -68.8 41.9 35.4  -66.8 41.9 35.4
line Raven_Elevator -50.9 41.4 35.7  -50.9 46.4 35.7
floor 25 2 1 2 16.6 d7
walk Yeti_Little 24 2 16.6  24 3 16.6
walk Wintertroll 1 16 22  1 18 22
line Raven_Elevator -24.7 31 26.5  -19.7 31 26.5
walk Yeti_Little 17 27 19.8  17 29 19.8
walk Wintertroll -20.2 22.9 26  -20.2 24.9 26
line Raven_Elevator -10.9 14.5 24.3  -10.9 19.5 24.3
walk Yeti_Little -66.8 45.9 35.4  -64.8 45.9 35.4
walk Wintertroll 15 17 18.6  17 17 18.6
line Raven_Elevator 11 13.5 9.7  11 18.5 9.7
walk Yeti_Little -19.2 15 24.2  -19.2 16 24.2
walk Wintertroll -21.2 40.9 26.2  -20.2 40.9 26.2
line Raven_Elevator 8 15.5 22.7  8 20.5 22.7
walk Yeti_Little 1 13 7  1 15 7
walk Wintertroll 13 30 19.8  15 30 19.8
fill
sign w 6.0 17.7 21.4
sign s 13.3 27.0 19.8
sign w 24.0 15.7 18.0
sign n 21.7 1.0 16.6
sign s 12.3 16.0 8.4
woods 96 10 24 -5 hills 10
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Great Wheel. Around the tower that drove it all, out over the yard, and around it again.
level 603 like 503 time 1400 face 0 name The Great Wheel
mixed
lamps 0.13
look works
base stone
floor -1 -1 3 3 4 d8
base iron
look bare
road 4 0 2 0 6
mill n 0 4 4 clear
base stone
look works
floor -3 7 7 3 4.4 d9
walk Wintertroll -3 9 4.4  -1 9 4.4
save 1 7
floor -3 12 6 6 27.2 d26
ring -3 12 6 6 stone 26 4 2 5.8 1.3 d2
base iron
look bare
road 10.4 -6 15 -8 15 -8 20
mill n -8 18 10.4 clear
look works
drum e M -4 20.4 11
row a -5.5 20.4 11  -2.5 20.4 11 4
base stone
floor 0 20 4 4 11.6 d14
walk PolarBear 0 23 11.6  1 23 11.6
save -6.0 15.0 10.4
save 1 20
ring -3 12 6 6 stone 14 11 2 13 1.3 d2
prop Danger_A 2.2 17.6 27.4
line Raven_Elevator -6 12 23  -6 17 23
walk PolarBear_Quick -1 14 27.2  1 14 27.2
foe Wintertroll_Auto_Big 2 12 27.2 n
save 0.0 11.0 19.5
save 2 17
fan 6.6 15 27.8
cog e S R 10.2 15 24.8
base iron
look bare
road 28.4 11 15 15 15
hammer e 13 15 28.4
base stone
look works
floor 17 13 4 4 29 d14
save 19 15
base iron
look bare
road 29.6 21 15 25 15 25 10
mill n 25 12 29.6 clear
look works
fan 25 5.4 30.2
road 30.8 25 1 21 1
walk Wintertroll 24 1 30.8  23 1 30.8
base stone
floor 16 -1 4 4 31.4 d16
save 25.0 10.0 29.6
save 17 -1
# ---- the second act (v51)
look works
base iron
look bare
road 31.4 17 -2 17 -7
mill n 17 -4 31.4 clear
look works
drum n M 17 -10.9 32
row a 17 -9.3 32  17 -12.5 32 4
base stone
floor 15 -17.9 5 4 32.4 d8
save 17 -15.9
walk Wintertroll 19 -17.9 32.4  16 -17.9 32.4
road 32.4 17 -18.9 17 -20.9 d4
hop stone d2 17 -21.9 33.6
hop stone d2 15 -21.9 34.8
fan 14 -22.9 36   # v93: fan steps
fan 14 -24.9 37.2   # v93: fan steps
fan 14 -26.9 38.4   # v93: fan steps
fan 15 -27.9 39.6   # v93: fan steps
hop stone d2 17 -27.9 40.8
hop stone d2 19 -27.9 42
row a 14 -22.9 36  14 -26.9 38.4 5
row a 15 -27.9 39.6  19 -27.9 42 5
floor 15 -26.9 5 5 43.2 d16.8
foe Wintertroll_Auto_Big 15 -22.9 43.2 s
save 15 -24.9
fan 11.6 -24.9 43.8
base iron
look bare
road 44.2 8 -24.9 3 -24.9
hammer e 6 -24.9 44.2
look works
walk Wintertroll 6 -24.9 44.2  5 -24.9 44.2
drum e S 0 -24.9 44.8
row a 0.6 -24.9 44.8  -0.6 -24.9 44.8 2
road 45.2 -2.9 -24.9 -5.9 -24.9
base stone
floor -10.9 -26.9 5 5 45.2 d8
save 3.0 -24.9 44.2
save -7.9 -23.9
save -9.9 -6.4 50.0
walk PolarBear_Quick -10.9 -26.9 45.2  -10.9 -23.9 45.2
base iron
look bare
road 45.2 -9.9 -21.9 -9.9 -16.9
mill n -9.9 -20.9 45.2 clear
push e -9.9 -17.9 45.2 clear
look works
lift S -9.9 -14.7 45.4  -9.9 -9.7 49.6
line Raven_Elevator -12.4 -12.2 48.9  -7.4 -12.2 48.9
look bare
road 50 -9.9 -7.4 -9.9 -0.4
hammer n -9.9 -1.4 50
look works
walk Wintertroll -9.9 -4.4 50  -9.9 -3.4 50
drum n M -9.9 3.6 50.6
row a -9.9 2 50.6  -9.9 5.2 50.6 4
base stone
floor -11.9 7.5 5 5 51 d8
prop DECO_Lantern -12.2 11.8 52
prop DECO_Lantern -7.6 11.8 52
exit -9.9 9.5 51
look works
base stone
look clearing
base snow
# v93: a side path
hop ground 12.6 -24.9 44.2
floor 9.1 -25.9 3 3 45 d6
prop DECO_Lantern 11.45 -23.55 46
b 12.6 -24.9  10.1 -24.9
c 9.1 -24.9
look works
base stone
# v93: a secret, only with a dash
clear 20.45 -24.9
side
hop ground 21.9 -24.9 43.6
c 21.9 -24.9
endside
look works
base stone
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
# v97: more fights on the wide places
walk Wintertroll -11.9 11.5 51  -9.9 11.5 51
walk PolarBear_Quick 17 13 29  19 13 29
floor -9 15 1 2 10.4 d7
walk Yeti_Little -8 15 10.4  -8 16 10.4
line Raven_Elevator 14.5 -7 32.7  19.5 -7 32.7
walk PolarBear_Quick 16 1 31.4  16 2 31.4
line Raven_Elevator 11 12.5 29.7  11 17.5 29.7
walk Wintertroll 19 -26.9 43.2  19 -24.9 43.2
line Raven_Elevator 22.5 14 30.9  27.5 14 30.9
floor -8.9 -18.9 1 3 45.2 d7
walk Yeti_Little -9.9 -18.9 45.2  -9.9 -16.9 45.2
walk Wintertroll 3 7 4.4  3 9 4.4
walk PolarBear_Quick 9.1 -25.9 45  9.1 -23.9 45
walk Yeti_Little -7.9 7.5 51  -7.9 9.5 51
fill
sign n -10.2 -20.9 45.2
sign s 23.3 15.0 29.6
sign e -2.0 15.3 27.2
sign s 3.3 18.0 13.0
sign e -8.0 19.3 10.4
woods 97 10 24 -5 hills 10
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Last Shift. Every machine there is, one more time, and then the lights go out behind you.
level 604 like 504 time 1380 face 0 name The Last Shift
mixed
lamps 0.14
look works
base stone
floor -1 -1 3 3 5 d9
base iron
look bare
road 5 0 2 0 9
push e 0 4 5 clear
hammer n 0 7 5
look works
drum n S 0 12 5.6
drum n L 0 16.2 6.4
row a 0 15.2 6.4  0 17.2 6.4 3
base stone
floor -3 20 6 6 6.8 d11
walk Wintertroll -2 23 6.8  1 23 6.8
foe Campfire -3 25 6.8 s
save 2 20
base iron
look bare
road 7.6 3 23 8 23
hammer e 6 23 7.6
look works
trap A 10 23 8
trap B 12 23 8.6
look bare
road 9.2 14 23 17 23 17 19
mill n 17 21 9.2 clear
look works
fan 17 14.6 9.8
base stone
floor 15 7 5 4 10.4 d14
walk Wintertroll 16 8 10.4  18 8 10.4
save 15.0 23.0 9.2
save 19 10
lift L 17 4.5 10.6  17 4.5 18
line Raven_Elevator 14.5 4.5 15  19.5 4.5 15
base iron
look bare
road 18.6 17 2 17 0 12 0
push n 14 0 18.6 clear
look works
drum e M 8 0 19.2
row a 6.5 0 19.2  9.5 0 19.2 4
base stone
floor 2 -2 3 4 19.6 d10
save 14.0 0.0 18.6
save 3 0
base iron
look bare
road 20.2 3 2 3 8
hammer n 3 5 20.2
look works
fan 3 12.4 20.8
road 21.4 3 17 3 19
drum n L 3 22.5 22
row a 3 21.5 22  3 23.5 22 3
base stone
floor 1 26 5 5 22.4 d15
walk PolarBear_Quick 2 29 22.4  4 29 22.4
foe Wintertroll_Auto_Big 1 30 22.4 s
save 3.0 17.0 21.4
save 5 26
base iron
road 23 3 31 3 33
lift S 3 35.4 23.2  3 35.4 28
base stone
floor 1 38 5 4 28.4 d16
save 3 41
# ---- the second act (v51)
look works
base iron
look bare
road 28.4 3 42 3 47
hammer n 3 44 28.4
look works
drum n S 3 50 29
row a 3 49.4 29  3 50.6 29 2
drum n M 3 54.9 29.6
row a 3 53.3 29.6  3 56.5 29.6 4
base stone
floor 1 58.9 5 5 30 d8
save 4 59.9
walk Wintertroll 1 62.9 30  4 62.9 30
lift L 7.2 61.9 30.2  7.2 61.9 36
base iron
look bare
road 36.4 9.5 61.9 15.5 61.9
mill e 13.5 61.9 36.4 clear
push n 10.5 61.9 36.4 clear
look works
fan 18.9 61.9 37
base stone
floor 22.5 59.9 5 5 37.4 d8
save 23.5 62.9
save 25.5 78.8 44.0
walk PolarBear_Quick 26.5 63.9 37.4  26.5 60.9 37.4
foe Wintertroll_Auto_Big 26.5 63.9 37.4 s
lift S 25.5 66.1 37.6  25.5 66.1 42.4
base iron
look bare
road 42.8 25.5 68.4 25.5 72.4
hammer n 25.5 70.4 42.8
look works
trap A 25.5 74.4 43.2
trap B 25.5 76.5 43.6
look bare
road 44 25.5 78.8 25.5 83.8
mill n 25.5 80.8 44 clear
look works
walk Wintertroll 25.5 82.8 44  25.5 83.8 44
drum n XL 25.5 88.2 44.6
row a 25.5 86.1 44.6  25.5 90.3 44.6 5
base stone
floor 23.5 92.7 5 5 45 d8
prop DECO_Lantern 23.2 97 46
prop DECO_Lantern 27.8 97 46
exit 25.5 94.7 45
prop Kamin 23.9 97.9 45
prop Smoke 23.9 97.9 47.4
prop Kamin 27.1 97.9 45
prop Smoke 27.1 97.9 47.4
look works
base stone
look clearing
base snow
# v93: a side path
hop ground -1.4 60.9 31
floor -4.9 59.9 3 3 31.8 d6
prop DECO_Lantern -2.55 62.25 32.8
b -1.4 60.9  -3.9 60.9
c -4.9 60.9
look works
base stone
# v93: a secret, only with a dash
clear 3 64.35
side
hop ground 3 65.8 30.4
c 3 65.8
endside
look works
base stone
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
# v97: more fights on the wide places
walk Wintertroll 5 39 28.4  5 41 28.4
line Raven_Elevator 0.5 8 21.5  5.5 8 21.5
walk Yeti_Little 23.5 96.7 45  25.5 96.7 45
floor 10.5 62.9 2 1 36.4 d7
walk Wintertroll 10.5 61.9 36.4  11.5 61.9 36.4
line Raven_Elevator -2.5 9 6.3  2.5 9 6.3
walk Yeti_Little -4.9 59.9 31.8  -4.9 61.9 31.8
floor 16 -1 2 1 18.6 d7
walk Wintertroll 16 0 18.6  17 0 18.6
line Raven_Elevator 14.5 20 10.5  19.5 20 10.5
walk Yeti_Little 1 38 28.4  1 40 28.4
floor 4 46 1 2 28.4 d7
walk Wintertroll 3 46 28.4  3 47 28.4
line Raven_Elevator 23 71.4 44.1  28 71.4 44.1
walk Yeti_Little 27.5 92.7 45  27.5 94.7 45
walk Wintertroll 1 58.9 30  2 58.9 30
line Raven_Elevator 8 20.5 8.9  8 25.5 8.9
walk Yeti_Little 22.5 59.9 37.4  22.5 60.9 37.4
fill
sign n 3.7 1.0 19.6
sign w 17.0 1.7 18.6
sign s 15.3 23.0 9.2
woods 98 10 26 -5 hills 10
)PLAN",
