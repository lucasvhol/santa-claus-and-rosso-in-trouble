// Hard 2, chapter 1, "Whispering Woods" (v30): narrow trails, trunks and treetops, in the originals' own colours.
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Winding Trail. Grass turns to snow as the trail climbs; clearings hide behind the trees.
level 601 like 201 time 600 face 0 name The Winding Trail
lamps 0.12
look forest
base grass
floor -1 -1 3 3 1 d7
road 1 0 2 0 5 3 5 3 8 d6
walk Hedgehog 1 5 1  3 5 1
road 2 3 9 3 11 -1 11 d7
look clearing
floor -4 10 3 3 2 d8
save -3 11
sign n -3 12 2
look forest
road 2 -3 13 -3 15 d7
hop treeS -3 17.2 3  -1.2 18.8 4.2
floor 1 18 2 3 4.6 d9
road 4.6 3 19 7 19 7 16 d9
walk Hedgehog 4 19 4.6  7 19 4.6
base snow
road 4.6 7 15 7 12 10 12 d9
floor 11 12 3 2 4.6 d10
walk Yeti_Little 7 16 4.6  7 13 4.6
save 1.0 19.0 4.6
save 13 13
log 5 12 15 12 19
line Raven_Elevator 10 17 6  14 17 6
road 5.4 12 21 17 21 17 24 d9
walk Yeti_Little 15 21 5.4  17 21 5.4
road 6.4 17 25 17 27 14 27 d10
save 14 27
hop tree 11.4 28 7.6
spin S 8.6 27 8.6
hop treeS 6 28.4 9.6
road 10 4 28 0 28 0 31 d12
walk Yeti_Little 3 28 10  0 28 10
floor -3 31 3 2 10 d12
save -2 32
road 11 -4 32 -7 32 -7 29 d12
spike dark -7 30.4 11 s
hop treeS -9.2 28 12
spin S -11.8 27 12.6
floor -16 26 3 2 13 d14
exit -15 27 13
# hidden behind the first clearing
look forest
hop ground -6.4 11 2.6  -8.4 12.6 3.4
look clearing
base grass
floor -12 12 3 3 4 d8
foe Snowman_Standing -12 14 4 e
c -11 13
life -12 12
# down by the stream, and back up with a jump pad
look forest
base snow
hop snow 15.8 11.4 3  17.8 12.8 1.4
road 0.6 20 13 20 17 d4
jump 20 17 0.6
b 15.8 11.4  17.8 12.8  20 15
hop snow 19.6 20 5.4
# only with a dash
side
hop ground -3.9 19.8 5.4
hop snowS -6.6 19.6 6
c -6.6 19.6
endside
fill
sign w -3.0 30.7 10.0
sign w 17.0 24.7 6.4
sign n 10.7 13.0 4.6
sign s 5.3 19.0 4.6
sign w 3.0 8.7 2.0
woods 31 60 0 -9 hills 16 giants 14
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Ravine. Fallen trunks over a deep gorge; some of them turn.
level 602 like 202 time 660 face 0 name The Ravine
lamps 0.12
look forest
base snow
floor -1 -1 3 3 10 d16
log 10 0 3 0 8
line Raven_Elevator -2 5.5 11  2 5.5 11
road 10 0 10 0 12 d14
hop treeS 2 13.8 10.6
spin S 4.6 14.8 11.2
spin S 7.2 13.6 11.8
floor 9 12 3 2 12 d18
save 10 13
road 12 12 13 14 13 14 9 17 9 d12
walk Yeti_Little 14 12 12  14 9 12
log 12.6 19 9 24 9
line Raven_Elevator 21.5 11 13.6  21.5 7 13.6
hop tree 26.4 10 13.6
hop treeS 30.4 14 16.4
foe Snowman_Standing 30.4 14 16.4 s
log 14 26.4 12.6 26.4 17
road 14.6 26 19 26 21 23 21 d14
walk Yeti_Little 26 21 14.6  24 21 14.6
floor 20 20 3 2 14.6 d18
save 17.0 9.0 12.0
save 26.0 19.0 14.6
save 21 21
sign w 20 21 14.6
spin L 17.4 21 15.2
hop treeS 14.4 22.4 16.2
log 17 12 22.6 7 22.6
line Raven_Elevator 9.5 20.4 18  9.5 24.8 18
road 17 5 22 3 22 3 25 d14
walk Hedgehog 3 22 17  3 25 17
road 18 3 26 d14
road 19 3 27 d15
road 20 3 28 d16
floor 2 29 3 2 21 d20
save 5.0 22.0 17.0
save 3 30
log 21 0 30 -4 30
spin S -6.4 29.4 21
trap A -9 29 21
hop treeS -11.2 28 21.4
floor -15 27 3 2 22 d20
exit -14 28 22
# down on the floor of the gorge
hop ground -2.6 12 8  -4.6 13.8 6
look clearing
base grass
floor -9 13 3 3 4.4 d8
walk Hedgehog -9 13 4.4  -7 13 4.4
jump -9 15 4.4
c -8 14
road 4.4 -10 14 -13 14 -13 18 -10 18 d8
walk Hedgehog -13 15 4.4  -13 18 4.4
b -13 16  -11 18
look forest
hop snow -8 17.6 10  -5.4 17 10.4  -3 15.4 10.4  -1.6 13.8 10.2
b -8 17.6  -5.4 17  -3 15.4
# only with a dash
side
hop ground 10.4 16.6 13
hop snowS 10.4 19.6 13.6
c 10.4 19.6
endside
life -13 27
fill
sign w 2.0 28.7 21.0
sign n 4.7 22.0 17.0
sign w 24.0 20.7 14.6
sign n 26.1 10.0 13.6
sign e 2.0 14.1 10.6
woods 32 60 0 -9 hills 16 giants 14
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Maze of Firs. Paths between the trees, with dead ends worth finding. The way out leads home over the treetops.
level 603 like 203 time 720 face 0 name The Maze of Firs
lamps 0.12
look forest
base grass
floor -1 -1 3 3 1 d6
road 1 0 2 0 4 4 4 4 6 d6
road 1 -1 4 -8 4 -8 1 d6
road 1 5 4 12 4 12 1 d6
walk Hedgehog -2 4 1  -6 4 1
walk Hedgehog 6 4 1  10 4 1
base snow
road 1 4 7 4 8 -4 8 -4 12 d6
walk Yeti_Little 3 8 1  -3 8 1
save -4 12
road 1 -3 12 0 12 d6
road 2 0 13 d6
road 3 0 14 0 16 8 16 d7
walk Yeti_Little 2 16 3  6 16 3
road 3 8 15 8 8 ice d7
walk Penguin_Walk_Only 8 14 3  8 10 3
road 3 9 8 12 8 12 11 d7
save 11 8
trap A 12 13 3
road 3.4 12 15 12 20 4 20 d7
spike dark 12 17.5 3.4 s
walk Yeti_Little 11 20 3.4  6 20 3.4
save 4 20
hop tree 4 23 4.6
hop treeS 1.5 24.4 6.6
floor -2 24 2 3 8 d12
save -2 25
log 8.6 -2 22 -2 17
line Raven_Elevator -5 19.5 9.6  1 19.5 9.6
hop snow -2 14.4 9.4
trap B -2 11.9 10
road 10.6 -2 10 -2 4 d1
walk Hedgehog -2 8 10.6  -2 6 10.6
floor -3 1 3 2 11.2 d5
exit -2 1 11.2
# dead ends
look clearing
base grass
floor -9 -1 3 2 1 d6
foe Snowman_Standing -9 -1 1 n
c -8 -1  -7 0
b -9 0  -8 4  -5 4
floor 11 -1 3 2 1 d6
foe Snowman_Standing 13 -1 1 w
c 12 -1
life 11 -1
b 12 2  9 4
look forest
base snow
road 1 -5 12 -8 12 -8 19 d6
walk Yeti_Little -8 14 1  -8 17 1
look clearing
floor -9 20 3 2 1 d6
c -9 21  -7 21
b -8 21  -8 16  -8 12
# only with a dash
side
hop ground -12.2 21 1.6
hop snowS -15.1 21 2.0
c -15.1 21
endside
fill
sign s -0.7 24.0 8.0
sign n 4.7 20.0 3.4
sign w 12.0 17.7 3.4
sign n 9.7 8.0 3.0
sign s 6.3 16.0 3.0
sign e -4.0 10.3 1.0
sign w 4.0 5.7 1.0
woods 33 50 0 -9 hills 16 giants 12
)PLAN",
R"PLAN(
# ------------------------------------------------------------------------------------------------------------------
# The Treetops. Around one great trunk into the crowns, a walk up there, and down the other side.
level 604 like 204 time 720 face 0 name The Treetops
lamps 0.12
look forest
base grass
floor -1 -1 3 3 1 d7
road 1 0 2 0 4 2 4 2 7 0 7 0 8 d7
walk Hedgehog 2 5 1  2 7 1
save 0 8
hop treeS 0 10.8 2.6
hop snow 2.3 11.8 4.4
spin S 3.2 14 6.2
hop treeS 2.3 16.2 8
trap A 0 17.2 9.6
hop treeS -2.3 16.2 11.4
spin S -3.2 14 13.2
hop snow -2.3 11.8 15
save -2.3 11.8 15
hop treeB 0 14 16.8
log 17.4 0 17 0 22
line Raven_Elevator -2.6 19.5 18.4  2.6 19.5 18.4
base snow
floor -1 24 3 2 18 d9
walk Yeti_Little -1 25 18  1 25 18
road 18 2 25 6 25 6 28 d8
walk Yeti_Little 4 25 18  6 25 18
spin L 6 30.6 18.8
hop tree 3 32.2 20
log 20.6 0.6 32.4 -4.4 32.4
floor -8 31 3 2 21 d12
foe Snowman_Standing -8 31 21 e
save 6.0 28.0 18.0
save -6 32
save -11 25 18.4
save -10.0 4.0 13.6
road 20 -7 30 -7 29 d10
road 19 -7 28 -7 26 -10 26 d10
walk Yeti_Little -7 28 19  -7 26 19
road 18.4 -11 26 -11 25 d8
road 18.4 -11 24 -11 22 ice d8
walk Penguin_Walk_Only -11 23 18.4  -11 22 18.4
hop iceL -11 19.4 17
hop iceS -12.2 17 15.6
hop treeB -10 14 14.4
foe Ice_Prick_A -10.6 14.6 14.4 s
log 14 -10 11.2 -10 6.2
line Raven_Elevator -12.6 9 15  -7.4 9 15
road 13.6 -10 4 -10 1 -7 1 d10
walk Yeti_Little -10 1 13.6  -8 1 13.6
floor -6 0 3 2 13 d14
exit -5 1 13
# through the undergrowth
look clearing
base grass
road 1 3 7 6 7 6 10 d6
floor 5 11 3 2 1 d7
foe Snowman_Standing 7 12 1 s
c 5 12
road 1 5 13 5 17 8 17 d7
walk Hedgehog 5 14 1  5 17 1
b 5 15  8 17
b 4 7  6 8  6 11
look forest
hop ground 8.6 10.4 2.2  10.6 12 3.6
hop treeS 12.6 13.6 5
c 12.6 13.6
b 8.6 10.4  10.6 12
# only with a dash
side
hop ground 3.8 22.8 18.6
hop snowS 6.4 21.8 18.8
c 6.4 21.8
b 3.8 22.8
endside
life 1 24
fill
sign e -10.0 3.3 13.6
sign s -5.7 31.0 21.0
sign w 6.0 30.3 18.9
sign n -0.3 14.0 16.8
woods 34 50 0 -9 hills 14 giants 16
)PLAN",
