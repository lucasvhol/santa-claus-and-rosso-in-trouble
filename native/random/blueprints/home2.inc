// Homeward, chapter 2, "The Long Night" (v50): a silent lake, the caves beneath it, and up again under the stars.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Silent Lake. Wide ice, hardly a soul, and an old light tower on the far shore.
level 601 like 301 time 720 face 0 name The Silent Lake
mixed
look forest
base snow
floor -1 -1 3 3 3 d8
road 3 0 2 0 5 -3 5 -3 8 d8
foe Ice_Prick_A -3 6.4 3 s
look cave
floor -6 10 6 4 2.4 ice d6
walk Penguin_Walk_Only -5 13 2.4  -2 13 2.4
save -1 10
hop iceL 1.4 13 2.4  3.8 14.6 2.4
hop iceS 6 13.4 2.8
hop iceL 8.4 12 2.8
look clearing
floor 11 10 5 4 3 d8
walk Yeti_Little 13 13 3  15 13 3
foe Campfire 11 13 3 s
save 14 10
look cave
lift L 17.6 12 3  23.4 12 3
line Raven_Elevator 20.5 9 4.6  20.5 15 4.6
floor 26 10 4 4 3.4 ice d6
save 27 12
hop snow 31.4 12 4.8  33 13.8 6.2
look ridge
road 7 35 14 38 14 38 16 d10
walk Yeti_Little 36 14 7  38 14 7
base stone
floor 36 19 4 4 15.2 d18
ring 36 19 4 4 stone 17 6 2 8.2 1.3 d2
foe Campfire 39 19 15.2 s
save 37 21
look ridge
base snow
road 15.2 40 21 47 21 47 17 d4
walk Yeti_Little 44 21 15.2  47 21 15.2  47 18 15.2
look cave
hop iceS 47 14.8 16.2
hop iceL 49 13.2 17
cap A 51.4 12 18.2
cap B 53.8 10.6 19.4
floor 56 8 4 4 20 ice d10
exit 57 10 20
# a fisherman's hut
look forest
hop iceS -8.4 13 2.8  -10.4 14.6 3.2
base snow
floor -14 14 3 2 3.6 d7
foe Snowman_Standing -14 15 3.6 e
c -13 15  -14 14
life -12 15
b -8.4 13  -10.4 14.6
# under the island
look cave
hop snow 13 15.8 1.8  14.6 17.8 0.4
floor 14 20 3 2 -0.6 d4
foe Campfire 16 21 -0.6 s
c 15 20  14 21
b 13 15.8  14.6 17.8
# only with a dash
side
hop ground 28 15.2 4
hop snowS 28 18.1 4.4
c 28 18.1
endside
fill
woods 85 40 0 -8 hills 18 giants 8
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Under the Ice. Pipes, hammers and the great hall of ice mushrooms.
level 602 like 302 time 720 face 0 name Under the Ice
mixed
look cave
base snow
floor -1 -1 3 3 2 d8
road 2 0 2 0 4 d8
tube 2.6 0 6 0 10
cap A 0.6 12.3 3.8
cap B 3 13.6 5.2
floor 5 12 5 5 5.8 d10
walk PolarBear 6 15 5.8  8 15 5.8
save 9 12
road 6.6 10 14 14 14 d10
hammer e 12 14 6.6
lift S 16.4 14 6.6  20.6 14 2.6
line Raven_Elevator 18.5 11.5 6.6  18.5 16.5 6.6
# the great hall
floor 23 11 6 6 2 d8
walk Wintertroll 24 15 2  27 15 2
foe Campfire 28 11 2 s
save 25 11
cap B 30.6 13 4.2
cap A 32.6 14.8 6
cap B 31.6 17.4 7.8
cap D 27.6 19.6 10
save 27.6 19.6
tube 10.6 24 19.6 18 19.6
floor 14 18 3 4 11 d12
save 15 19
road 11.6 15 22 15 27 19 27 d12
hammer n 15 24 11.6
walk Yeti_Little 16 27 11.6  19 27 11.6
floor 21 26 4 3 12 d12
save 22 27
tube 12.6 26 27 31 27
cap A 33 27.8 13.8
road 14.4 35 28 35 33 d9
hammer n 35 31 14.4
lift S 35 35.4 14.6  35 39.6 19
line Raven_Elevator 32.5 37.5 18.4  37.5 37.5 18.4
road 19.4 35 42 31 42 d9
walk Yeti_Little 32 42 19.4  31 42 19.4
cap B 28.8 41 20.8
floor 23 39 4 4 21.4 d10
exit 24 40 21.4
# a blind passage
hop snow -2.9 0.6 1  -4.9 2.2 -0.4
floor -9 2 3 3 -1 d5
foe Snowman_Standing -9 4 -1 e
c -8 3  -9 2
life -7 4
b -2.9 0.6  -4.9 2.2
# the high mushrooms
cap A 7 9.8 7  9 8 8.4  11.2 7 9.8
c 9 8  11.2 7
b 7 9.8
# only with a dash
side
hop ground 12 19 11.4
hop snowS 9.1 19 11.8
c 9.1 19
endside
fill
woods 86 30 0 -10 hills 18
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Crystal Tower. A tower of ice, climbed on the outside; a frozen pipe leads away from its top.
level 603 like 303 time 780 face 0 name The Crystal Tower
mixed
look cave
base snow
floor -2 -2 5 5 2 d8
road 2.6 0 3 0 7 d8
walk Yeti_Little 0 4 2.6  0 7 2.6
floor -2 8 5 3 3 d8
foe Campfire 2 10 3 s
save -2 8
floor -3 13 6 6 23.2 ice d22
ring -3 13 6 6 ice 26 5 2 4.2 1.4 d2
floor -6 19 3 3 10.6 d4
save -5 20
tube 11.4 -2 20.2 2 20.2
ring -3 13 6 6 ice 14 8 2 12.8 1.4 d2
line Raven_Elevator 5.4 13 18  5.4 18 18
walk PolarBear 0 18 23.2  2 18 23.2
save 1 16
tube 23.8 4 16 10 16
floor 12 15 3 3 24.2 d12
save 13 16
cap A 16 16.6 25.4
cap B 18.2 18.2 27
floor 20 17 4 4 27.4 d14
foe Wintertroll_Auto 23 20 27.4 s
save 21 18
tube 28 25 18 30 18
cap A 32 17 29.2
look ridge
road 29.8 34 17 38 17 38 13 d10
walk Yeti_Little 37 17 29.8  38 17 29.8  38 14 29.8
look cave
hop iceS 38 10.8 31
hop iceL 36 9.2 32.2
floor 31 7 4 4 32.6 ice d12
exit 32 8 32.6
# below the start
hop snow 4.2 0 1  6 1.6 -0.4
floor 8 1 3 3 -1 d5
foe Snowman_Standing 10 3 -1 w
c 9 2  10 1
life 8 3
b 4.2 0  6 1.6
# two mushrooms
cap A -4.2 -1 3.4  -6.2 0.6 5  -8.2 -0.8 6.6
c -6.2 0.6  -8.2 -0.8
b -4.2 -1
# only with a dash
side
hop ground -8.2 20 11
hop snowS -11.1 20 11.4
c -11.1 20
endside
fill
woods 87 30 0 -9 hills 18
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Back to the Stars. Up out of the caves, lift after lift, until there is only sky left.
level 604 like 304 time 840 face 0 name Back to the Stars
mixed
look cave
base snow
floor -1 -1 3 3 0 d6
road 0 0 2 0 6 d6
hammer n 0 4 0
cap A 1.4 8.2 1.4
cap B 4 9.4 3
cap C 7.3 10 5
floor 10 8 5 5 5.6 d12
walk PolarBear 12 8 5.6  14 8 5.6
save 11 11
look ridge
lift S 12 14.5 5.8  12 14.5 12
line Raven_Elevator 9.5 14.5 10  14.5 14.5 10
road 12.4 12 17 12 20 8 20 d12
walk Wintertroll 11 20 12.4  8 20 12.4
lift S 5.5 20 12.6  5.5 20 19
floor 1 18 3 5 19.4 d16
save 2 19
road 20 2 23 2 27 d14
mill n 2 25 20
look forest
spin L 2 30.4 20.8
hop treeS 5 31.6 22.2  7 33 23.6
log 24.2 9 33 13 33
line Raven_Elevator 11 30.5 25.8  11 35.5 25.8
look clearing
floor 15 31 5 5 24.8 d14
foe Campfire 17 35 24.8 s
walk Yeti_Little 17 33 24.8  19 33 24.8
save 16 31
road 25.6 20 32 24 32 24 35 d12
foe Ice_Prick_A 24 33.6 25.6 s
floor 22 37 5 4 26 d14
save 24 39
look ridge
lift S 28.4 39 26  32.6 39 30
line Raven_Elevator 30.5 36.5 29.4  30.5 41.5 29.4
road 30.4 35 39 39 39 39 43 d10
mill n 39 41 30.4
look forest
hop ground 39 45.2 31.6
hop groundS 37 47 33
spin S 34.6 48.4 34
look clearing
floor 29 46 4 4 34.6 d14
exit 30 48 34.6
# the last cave
look cave
hop snow 2.9 0.4 1  4.9 1.8 2.4
floor 7 1 3 3 3 d7
foe Snowman_Standing 9 1 3 w
c 8 2  9 3
life 7 3
b 2.9 0.4  4.9 1.8
# a ledge in the dark
look ridge
hop ground -1.2 20 18  -3.2 21.4 16.6
floor -7 21 3 3 16 d10
foe Campfire -7 23 16 s
c -6 22  -7 21
b -1.2 20  -3.2 21.4
# only with a dash
side
hop ground 14.2 19 12.8
hop snowS 17.1 19 13.2
c 17.1 19
endside
fill
woods 88 40 0 -10 hills 18 giants 8
)PLAN",
