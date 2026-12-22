// Homeward, chapter 2, "Midnight Below": a silent lake, the caves beneath it, and up again under the stars.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Silent Lake. Wide ice, hardly a soul, and an old light tower on the far shore.
level 601 like 301 time 1380 face 0 name The Silent Lake
mixed
lamps 0.04
look forest
base snow
floor -1 -1 3 3 3 d8
road 3 0 2 0 5 -3 5 -3 8 d8
spike dark -3 6.4 3 s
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
save 38.0 16.0 7.0
save 37 21
look ridge
base snow
road 15.2 40 21 47 21 47 17 d4
walk Yeti_Little 44 21 15.2  47 21 15.2  47 19.5 15.2
look cave
hop iceS 47 14.8 16.2
hop iceL 49 13.2 17
cap A 51.4 12 18.2
cap B 53.8 10.6 19.4
floor 56 8 4 4 20 ice d10
save 47.0 17.0 15.2
save 59 9
# ---- the second act (v51)
look cave
base snow
hop iceL 61.4 9.3 20.4
hop iceS 63.7 8.7 20.8
floor 65.8 7 5 5 21.2 d8 ice
save 66.8 9
walk Penguin_Walk_Only 69.8 11 21.2  69.8 8 21.2
walk Penguin_Walk_Only 68.8 8 21.2  68.8 11 21.2
lift L 72 9 21.4  81 9 21.2
line Raven_Elevator 76.5 11.5 22.7  76.5 6.5 22.7
look clearing
floor 83.3 7 5 5 21.6 d8
save 84.3 10
walk Yeti_Little 87.3 11 21.6  87.3 8 21.6
foe Campfire 87.3 7 21.6 s
look cave
cap A 85.9 12.8 22.8
cap B 86.7 15.6 24
tube 24.6 86.3 18.4 86.3 23.4
road 25.2 86.3 25.4 86.3 28.4 d6
walk Yeti_Little 86.3 26.4 25.2  86.3 28.4 25.2
road 25.2 87.3 28.4 89.3 28.4 d6
hop iceL 91.6 28.8 25.8
hop iceL 94.2 28.1 26.4
floor 96.5 26.4 5 5 26.8 d8 ice
save 86.3 23.4 24.6
save 97.5 28.4
save 109.5 28.4 28.0
save 121.5 25.4 29.4
walk Penguin_Walk_Only 100.5 30.4 26.8  100.5 27.4 26.8
tube 27.4 102.5 28.4 107.5 28.4
road 28 109.5 28.4 113.5 28.4 d6
walk Yeti_Little 111.5 28.4 28  113.5 28.4 28
fan 117.2 28.4 28.8
road 29.4 119.5 28.4 121.5 28.4 121.5 25.4 d6
spike dark 121.5 27.4 29.4 s
cap A 121.5 23.0 30.6
cap B 123.5 21.0 31.8
cap A 125.5 23.0 32.8
look clearing
floor 124.0 25.4 5 5 33.4 d8
prop DECO_Lantern 128.3 29.7 34.4
prop DECO_Lantern 128.3 25.1 34.4
exit 126.0 27.4 33.4
look cave
base snow
look clearing
base snow
# v93: a side path
hop ground 89.7 9 22.6
floor 91.2 8 3 3 23.4 d6
prop DECO_Lantern 90.85 10.35 24.4
b 89.7 9  92.2 9
c 93.2 9
look cave
base snow
# v93: a secret, only with a dash
clear 85.3 12.55
side
hop ground 85.3 14.1 22
c 85.3 14.1
endside
look cave
base snow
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
# v97: more fights on the wide places
walk Yeti_Little 128 25.4 33.4  128 27.4 33.4
walk Penguin_Walk_Only 93.2 8 23.4  93.2 10 23.4
line Raven_Elevator -1 2.5 4.3  -1 7.5 4.3
walk Yeti_Little 124 27.4 33.4  124 29.4 33.4
walk Penguin_Walk_Only 83.3 7 21.6  83.3 8 21.6
walk PolarBear 11 10 3  12 10 3
fill
sign e 88.3 28.7 25.2
sign s 45.3 21.0 15.2
sign e 37.0 23.3 14.7
sign n 37.7 16.0 7.0
sign e 3.8 14.9 2.4
sign n -3.3 7.0 3.0
woods 85 40 0 -8 hills 18 giants 8
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Under the Ice. Pipes, hammers and the great hall of ice mushrooms.
level 602 like 302 time 1200 face 0 name Under the Ice
mixed
lamps 0.05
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
look bare
road 6.6 10 14 14 14 d10
hammer e 12 14 6.6
look cave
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
look bare
road 11.6 15 22 15 27 19 27 d12
hammer n 15 24 11.6
look cave
walk Yeti_Little 16 27 11.6  19 27 11.6
floor 21 26 4 3 12 d12
save 16.0 21.0 11.0
save 22 27
tube 12.6 26 27 31 27
cap A 33 27.8 13.8
look bare
road 14.4 35 28 35 33 d9
hammer n 35 31 14.4
look cave
lift S 35 35.4 14.6  35 39.6 19
line Raven_Elevator 32.5 37.5 18.4  37.5 37.5 18.4
road 19.4 35 42 31 42 d9
walk Yeti_Little 32 42 19.4  31 42 19.4
cap B 28.8 41 20.8
floor 23 39 4 4 21.4 d10
# ---- the second act (v51)
look cave
base snow
tube 22 24 44 24 49
cap A 23.6 50.9 23.2
cap B 24.4 53.6 24.4
floor 22 56.5 5 5 25 d8
save 35.0 33.0 14.4
save 24.0 45.0 22.0
save 25 57.5
walk PolarBear 22 60.5 25  25 60.5 25
look bare
road 25 27 59.5 31 59.5 d6
hammer e 29 59.5 25
look cave
lift S 33.2 59.5 25.2  38.2 59.5 29.4
line Raven_Elevator 35.7 62 28.7  35.7 57 28.7
road 29.8 40.5 59.5 42.5 59.5 d6
cap B 44.9 59.9 31
cap D 48.3 59.5 32.2
save 40.5 59.5 29.8
save 48.3 59.5 32.2
tube 32.8 51.4 59.5 56.4 59.5
road 33.4 58.4 59.5 61.4 59.5 d6
walk Yeti_Little 59.4 59.5 33.4  61.4 59.5 33.4
look bare
road 33.4 61.4 60.5 61.4 64.5 d6
hammer n 61.4 62.5 33.4
look cave
floor 59.4 65.5 5 5 33.4 d8
save 61.4 66.5
walk Wintertroll 59.4 69.5 33.4  62.4 69.5 33.4
foe Campfire 63.4 69.5 33.4 s
cap A 61 71.3 34.6
cap B 61.8 74 35.8
tube 36.4 61.4 76.9 61.4 80.9
floor 59.4 83 5 5 37 d8
prop DECO_Lantern 59.1 87.3 38
prop DECO_Lantern 63.7 87.3 38
exit 61.4 85 37
look cave
base snow
look clearing
base snow
# v93: a side path
hop ground 19.6 58.5 26
floor 16.1 57.5 3 3 26.8 d6
prop DECO_Lantern 18.45 59.85 27.8
b 19.6 58.5  17.1 58.5
c 16.1 58.5
look cave
base snow
# v93: a secret, only with a dash
clear 24 61.95
side
hop ground 24 63.4 25.4
c 24 63.4
endside
look cave
base snow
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
# v97: more fights on the wide places
walk Yeti_Little 59.4 85 37  59.4 87 37
walk Penguin_Walk_Only 48.8 59 21.8  48.8 60 21.8
line Raven_Elevator 32.5 28 15.7  37.5 28 15.7
walk Yeti_Little 23 39 21.4  23 41 21.4
walk Penguin_Walk_Only 14 18 11  14 20 11
walk PolarBear 16.1 57.5 26.8  16.1 59.5 26.8
walk Yeti_Little 27.1 20.1 -0.4  28.1 20.1 -0.4
walk Penguin_Walk_Only 24 26 12  24 28 12
line Raven_Elevator 31 57 26.3  31 62 26.3
line Raven_Elevator 13 11.5 7.9  13 16.5 7.9
walk Penguin_Walk_Only 63.4 83 37  63.4 85 37
fill
sign n 59.1 59.5 33.4
sign e 28.0 59.8 25.0
sign n 25.7 42.0 21.4
sign w 35.0 39.3 19.0
sign n 32.7 27.8 13.8
sign e 15.0 25.3 11.6
sign e 0.6 12.6 3.8
woods 86 30 0 -10 hills 18
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Crystal Tower. A tower of ice, climbed on the outside; a frozen pipe leads away from its top.
level 603 like 303 time 1560 face 0 name The Crystal Tower
mixed
lamps 0.06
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
cap A 16 16.6 25.4
cap B 18.2 18.2 27
floor 20 17 4 4 27.4 d14
foe Wintertroll_Auto 23 20 27.4 s
save 21 18
tube 28 25 18 30 18
cap A 32 17 29.2
look ridge
road 29.8 34 17 38 17 38 13 d10
walk Yeti_Little 37.5 15.5 29.8  38.5 15.5 29.8  38.5 12.5 29.8
look cave
hop iceS 38 10.8 31
hop iceL 36 9.2 32.2
floor 31 7 4 4 32.6 ice d12
save 36.0 17.0 29.8
save 32 7
# ---- the second act (v51)
look cave
base snow
tube 33.2 32 5 32 0
cap A 32.4 -1.9 34.4
cap B 31.6 -4.6 35.6
floor 30 -10.5 5 4 36.2 d8 ice
walk Penguin_Walk_Only 34 -9.5 36.2  31 -9.5 36.2
road 36.2 32 -11.5 32 -13.5 d6
hop ice d2 32 -14.5 37.4
hop ice d2 30 -14.5 38.6
fan 29 -15.5 39.8   # v93: fan steps
fan 29 -17.5 41   # v93: fan steps
fan 29 -19.5 42.2   # v93: fan steps
fan 30 -20.5 43.4   # v93: fan steps
hop ice d2 32 -20.5 44.6
hop ice d2 34 -20.5 45.8
row a 29 -15.5 39.8  29 -19.5 42.2 5
row a 30 -20.5 43.4  34 -20.5 45.8 5
floor 30 -19.5 5 5 47 d16.8 ice
foe Wintertroll_Auto 30 -15.5 47 s
save 32.0 -11.5 36.2
save 30 -17.5
tube 47.6 28 -17.5 23 -17.5
road 48.2 21 -17.5 18 -17.5 d6
walk Yeti_Little 20 -17.5 48.2  18 -17.5 48.2
hop iceL 15.7 -17.9 49.2
hop iceL 13.1 -17.1 50.2
cap A 11.1 -17.9 51.4
cap B 8.4 -17.1 52.6
floor 1.4 -19.5 5 5 53.2 d8 ice
save 23.0 -17.5 47.6
save 4.4 -18.5
save 2.4 -34.0 58.4
walk Penguin_Walk_Only 1.4 -19.5 53.2  1.4 -16.5 53.2
look bare
road 53.2 2.4 -20.5 2.4 -24.5 d6
hammer n 2.4 -22.5 53.2
look cave
lift S 2.4 -26.7 53.4  2.4 -31.7 57.6
line Raven_Elevator 4.9 -29.2 56.9  -0.1 -29.2 56.9
tube 58.4 2.4 -34 2.4 -39
cap A 2.8 -40.9 59.6
cap B 2 -43.6 60.8
floor 0.4 -50.5 5 5 61.4 d8 ice
prop DECO_Lantern 4.7 -50.8 62.4
prop DECO_Lantern 0.1 -50.8 62.4
exit 2.4 -48.5 61.4
look cave
base snow
look clearing
base snow
# v93: a side path
hop ground 36.4 -17.5 48
floor 37.9 -18.5 3 3 48.8 d6
prop DECO_Lantern 37.55 -16.15 49.8
b 36.4 -17.5  38.9 -17.5
c 39.9 -17.5
look cave
base snow
# v93: a secret, only with a dash
clear 32 -14.05
side
hop ground 32 -12.6 47.4
c 32 -12.6
endside
look cave
base snow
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
# v97: more fights on the wide places
walk Yeti_Little 14 15 24.2  14 17 24.2
walk Penguin_Walk_Only 39.9 -18.5 48.8  39.9 -16.5 48.8
line Raven_Elevator -0.1 -24.5 54.5  4.9 -24.5 54.5
walk Yeti_Little -2 10 3  0 10 3
walk Penguin_Walk_Only 8 1 -1  10 1 -1
line Raven_Elevator -0.1 -21.5 54.5  4.9 -21.5 54.5
fill
sign s 38.3 15.0 29.8
sign s 3.3 19.0 12.6
sign e -4.0 19.3 10.6
woods 87 30 0 -9 hills 18
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# Back to the Stars. Up out of the caves, lift after lift, until there is only sky left.
level 604 like 304 time 1500 face 0 name Back to the Stars
mixed
lamps 0.06
look cave
base snow
floor -1 -1 3 3 0 d6
look bare
road 0 0 2 0 6 d6
hammer n 0 4 0
look cave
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
save 12.0 18.0 12.4
save 2 19
look bare
road 20 2 23 2 27 d14
mill n 2 25 20 clear
look ridge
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
spike dark 24 33.6 25.6 s
floor 22 37 5 4 26 d14
save 24 39
look ridge
lift S 28.4 39 26  32.6 39 30
line Raven_Elevator 30.5 36.5 29.4  30.5 41.5 29.4
look bare
road 30.4 35 39 39 39 39 43 d10
mill n 39 41 30.4 clear
look ridge
look forest
hop ground 39 45.2 31.6
hop groundS 37 47 33
spin S 34.6 48.4 34
look clearing
floor 29 46 4 4 34.6 d14
save 39.0 41.0 30.4
save 30 49
# ---- the second act (v51)
look ridge
base snow
lift S 30 51.2 34.8  30 51.2 40.6
road 41 30 53.5 30 56.5 d6
walk Wintertroll 30 54.5 41  30 56.5 41
lift S 32.2 56.5 41.2  32.2 56.5 47
road 47.4 34.5 56.5 36.5 56.5 d6
look clearing
floor 37.5 54.5 5 5 47.4 d8
save 38.5 57.5
walk Yeti_Little 41.5 58.5 47.4  41.5 55.5 47.4
foe Campfire 41.5 54.5 47.4 s
look forest
spin S 40.5 61.3 48.2
hop ground 40.1 64.3 49.4
hop ground 40.9 66.8 50.6
save 40.9 66.8 50.6
lift S 40.5 69.2 50.8  40.5 74.2 55
line Raven_Elevator 38 71.8 54.3  43 71.8 54.3
log 55.8 40.5 76.5 40.5 80.5
line Raven_Elevator 38 78.5 57.4  43 78.5 57.4
look clearing
floor 38.5 82.6 5 5 56.4 d8
save 40.5 83.6
walk PolarBear 38.5 86.6 56.4  41.5 86.6 56.4
look ridge
road 56.4 40.5 87.6 40.5 89.6 d6
base stone
hop stone d2 40.5 90.6 57.6
hop stone d2 42.5 90.6 58.8
lift S 43.5 91.6 60  43.5 95.6 62.4   # v93: up the side
hop stone d2 42.5 96.6 63.6
hop stone d2 40.5 96.6 64.8
row a 43.5 91.6 60  43.5 95.6 62.4 5
floor 38.5 91.6 5 5 66 d15.6
save 42.5 93.6
save 50.5 109.8 69.6
base snow
fan 46.2 94.0 66.8
fan 48.0 99.6 67.8
road 68.4 49.5 102.6 50.5 102.6 50.5 106.6 d6
walk Wintertroll 49.5 102.6 68.4  50.5 102.6 68.4
swing n 1 50.5 109.8 69.2
road 69.6 50.5 113.0 50.5 116.0 46.5 116.0 d6
spike dark 48.5 116.0 69.6 s
fan 43.0 116.0 70.4
floor 36.5 114.0 4 4 71.2 d8
prop DECO_Lantern 36.2 117.3 72.2
prop DECO_Lantern 39.8 117.3 72.2
prop Torch 37.0 114.6 71.4
exit 38.5 116.0 71.2
look clearing
base snow
look clearing
base snow
# v93: a side path
hop ground 36.1 84.6 57.4
floor 32.6 83.6 3 3 58.2 d6
prop DECO_Lantern 34.95 85.95 59.2
b 36.1 84.6  33.6 84.6
c 32.6 84.6
look clearing
base snow
# v93: a secret, only with a dash
clear 43.95 84.6
side
hop ground 45.4 84.6 56.8
c 45.4 84.6
endside
look clearing
base snow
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
# v97: more fights on the wide places
walk Yeti_Little 36.5 114 71.2  36.5 116 71.2
walk Penguin_Walk_Only 38.5 92.6 66  38.5 94.6 66
line Raven_Elevator 49.5 113.5 70.9  49.5 118.5 70.9
walk Yeti_Little 1 22 19.4  3 22 19.4
line Raven_Elevator -2.5 6 1.3  2.5 6 1.3
walk PolarBear 29 47 34.6  31 47 34.6
walk Yeti_Little 32.6 83.6 58.2  32.6 85.6 58.2
walk Penguin_Walk_Only 26 38 26  26 40 26
floor 37 38 3 1 30.4 d7
walk PolarBear 37 39 30.4  39 39 30.4
fill
sign w 50.5 113.7 69.6
sign e 42.5 95.9 66.0
sign n 29.7 51.2 34.8
sign n 38.7 41.0 30.4
sign n 21.7 32.0 25.6
sign e 2.0 30.7 20.9
sign n 2.7 21.0 19.4
sign w 12.0 17.7 12.4
woods 88 40 0 -10 hills 18 giants 8
)PLAN",
