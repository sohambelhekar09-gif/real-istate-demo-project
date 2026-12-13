"""Kitchen, dining room, entry console and bathroom furniture."""

from math import cos, radians, sin


def furnish_kitchen(s):
    b, c, ball = s.box, s.cyl, s.ball
    s.folder = 'Kitchen'

    def tap(name, x, y, z, reach, height, angle=0):
        cs, sn = cos(radians(angle)), sin(radians(angle))
        c(name + ' stem', 'Brass', (x, y, z + height / 2), (3.8, 3.8, height))
        c(name + ' spout', 'Brass', (x + cs * reach / 2, y + sn * reach / 2, z + height - 1.6),
          (3.2, 3.2, reach + 3.5), rot=(0, -90, angle))
        c(name + ' nozzle', 'Brass', (x + cs * reach, y + sn * reach, z + height - 4),
          (3.2, 3.2, 7))

    # A shadow gap above the floor continues around the inside corner.
    b('Range plinth', 'Ink', (26, -170, 5), (51, 418, 10))
    # Leave a real opening between the stone slabs, with a recessed basin.
    for side, y, width in [('prep', -274.45, 206.9), ('end', -75.55, 70.9)]:
        b(side + ' casing', 'DarkWood', (30, y, 48), (59, width, 78), solid=True)
        b(side + ' slab', 'Marble', (32, y, 88.5), (63.8, width, 3.2), .7)
    b('Sink unit', 'DarkWood', (30, -141, 39), (59, 60, 60), solid=True)
    b('Stone behind sink', 'Marble', (8.55, -141, 88.5), (16.9, 60, 3.2), .4)
    b('Stone in front of sink', 'Marble', (60.45, -141, 88.5), (6.9, 60, 3.2), .4)
    b('Range backsplash', 'Marble', (1.5, -209, 121), (2.6, 337.8, 62), .3)
    b('Upper cabinets', 'DarkWood', (18, -209, 200), (35.8, 337.8, 96), .4)
    b('Upper capping', 'Walnut', (19, -209, 261), (37.8, 337.8, 26), .3)
    b('Under cabinet strip', 'Glow', (35, -209, 151.6), (2.1, 330, 1.2), .35)
    span = 338 / 5
    for i in range(5):
        y = -378 + (i + .5) * span
        b('Walnut overhead ' + str(i), 'Walnut', (36.5, y, 200),
          (2.8, span - .55, 95.2), .45)
        if i != 1:
            for j, z in enumerate([28.5, 66.4]):
                b('Drawer %s %s' % (i, j), 'Ivory', (60.7, y, z),
                  (2.8, span - .6, 36.9), .5)
    # Full-height two-door fridge, located outside the triangle of the worktops.
    b('Cold storage surround', 'Walnut', (31, 5, 140), (61.8, 90, 268), .5, solid=True)
    for side, y, sign in [('left', -17.2, 1), ('right', 27.2, -1)]:
        b(side + ' refrigerator door', 'Ink', (63, y, 149), (6.5, 43.7, 145), 1)
        b(side + ' refrigerator pull', 'Bronze', (68, y + sign * 17, 139), (5.2, 2, 85), .95)
    b('Freezer compartment', 'Ink', (63, 5, 42), (6.5, 88, 67), 1)
    b('Freezer pull', 'Bronze', (68, 5, 69), (5.2, 65, 2), .95)
    b('Fridge control', 'Screen', (66.4, -20, 160), (.6, 17, 27), .25)
    b('Fridge upper door', 'Walnut', (63, 5, 248), (2.5, 88, 50), .5)

    y = -378 + 1.5 * span
    b('Oven door', 'Black', (61, y, 48), (4.5, span - .65, 76), .8)
    b('Oven glass', 'Screen', (63.5, y, 41), (1, 59, 47), .4)
    b('Oven pull', 'Bronze', (65.5, y, 67), (6, 56, 3), 1.2)
    b('Oven clock', 'Screen', (63.5, y, 77), (1, 23, 10), .4)
    for side, sign in [('near', 1), ('far', -1)]:
        c('Oven ' + side + ' dial', 'Brass', (64.5, y + sign * 23, 77), (6, 6, 4),
          rot=(0, 90, 0))
    b('Induction panel', 'Screen', (34, y, 90.6), (49, 63, 1.1), .5)
    for i, (x, offset, d) in enumerate([(23, -15, 20), (44, -15, 17), (33, 14, 25)]):
        c('Hob zone ' + str(i), 'Bronze', (x, y + offset, 91.2), (d, d, .2))
        c('Hob glass ' + str(i), 'Screen', (x, y + offset, 91.33), (d - .8, d - .8, .18))
    b('Extractor fascia', 'Ink', (27, y, 150), (47, 67, 4), 1)
    for sign in [-1, 1]:
        b('Sink side rim ' + str(sign), 'Bronze', (37 + sign * 20.5, -141, 90.4),
          (2.6, 64, 1), .45)
        b('Sink end rim ' + str(sign), 'Bronze', (37, -141 + sign * 30.75, 90.4),
          (39, 2.5, 1), .45)
        b('Sink side ' + str(sign), 'Ink', (37 + sign * 20, -141, 79.5),
          (1.5, 60, 21), .5)
        b('Sink end ' + str(sign), 'Ink', (37, -141 + sign * 30, 79.5),
          (40, 1.5, 21), .5)
    b('Sink base', 'Ink', (37, -141, 70), (40, 60, 2.5), .8)
    c('Sink drain', 'Bronze', (37, -141, 71.4), (9, 9, .7), r=.2)
    tap('Kitchen mixer', 10, -141, 90, 23, 42)
    for i, (cy, h) in enumerate([(-82, 17), (-66, 22)]):
        c('Canister ' + str(i), 'Ivory', (18, cy, 90 + h / 2), (14, 14, h), r=1)
        c('Canister lid ' + str(i), 'Walnut', (18, cy, 91 + h), (14.5, 14.5, 2), r=.6)

    # The return holds the espresso maker and an open display shelf.
    b('Return plinth', 'Ink', (148, -413, 5), (295, 53, 10))
    b('Return casing', 'DarkWood', (148, -410, 48), (295, 59.7, 78), .4, solid=True)
    b('Return slab', 'Marble', (149, -409, 88.5), (297, 61.8, 3.2), .7)
    b('Waterfall edge', 'Marble', (296, -409, 44), (3.2, 61.8, 88), .7)
    for i in range(4):
        b('Return cabinet ' + str(i), 'Ivory', (92.5 + i * 57.5, -380, 48),
          (56.9, 2.8, 76), .45)
    b('Return splash', 'Marble', (168, -438, 122), (258, 3.5, 64), .5)
    b('Floating gallery', 'Walnut', (184, -425, 155), (226, 29, 4), 1)
    for i, (x, d, mat) in enumerate([(99, 21, 'Clay'), (121, 15, 'Ink'), (256, 18, 'Sand')]):
        ball('Ceramic ' + str(i), mat, (x, -424, 157 + .55 * d), (d, d, 1.2 * d))
        c('Ceramic neck ' + str(i), mat, (x, -424, 157 + 1.2 * d), (.48 * d, .48 * d, .4 * d))
    b('Espresso chassis', 'Ink', (229, -421, 108), (39, 19, 36), 3)
    b('Espresso head', 'Bronze', (229, -408, 119), (39, 29, 13), 3)
    b('Drip tray', 'Ink', (229, -405, 92), (39, 34, 4), 1.9)
    c('Portafilter', 'Black', (229, -402, 111), (11, 11, 4))
    c('Espresso cup', 'White', (229, -402, 98.5), (10, 10, 9), r=1.4)
    b('Cutting board', 'Walnut', (145, -415, 111.4), (40, 3.5, 43), 1.6, (-11, 0, 0))

    s.folder = 'Dining'
    b('Dining table', 'Walnut', (242, -137, 75), (106, 198, 6), 2.95, solid=True)
    for i, y in enumerate([-191, -83]):
        c('Dining trestle ' + str(i), 'DarkWood', (242, y, 36), (56, 31, 72), r=3)
        c('Dining kick ' + str(i), 'Brass', (242, y, 2), (57, 32, 4), r=.8)

    # Chairs face along local +Y, so the backrest and leg rake are identical
    # on all four sides of the table.
    seats = [(176, -183, -90), (176, -91, -90), (308, -183, 90),
             (308, -91, 90), (242, -249, 0), (242, -25, 180)]
    for i, (x, y, yaw) in enumerate(seats, 1):
        cs, sn = cos(radians(yaw)), sin(radians(yaw))
        name = 'Seat %s ' % i

        def point(u, v, z):
            return (x + u * cs - v * sn, y + u * sn + v * cs, z)

        b(name + 'cushion', 'CreamFabric', point(0, 0, 45), (46, 46, 9), 4.4,
          rot=(0, 0, yaw), solid=True)
        b(name + 'backrest', 'OliveFabric', point(0, -21, 70), (47, 9, 32), 4.4,
          rot=(-8, 0, yaw))
        for sign in [-1, 1]:
            b(name + 'front ' + str(sign), 'Walnut', point(sign * 17, 17, 21.09),
              (4, 4, 42), 1.2, (-4, 0, yaw))
            b(name + 'rear ' + str(sign), 'Walnut', point(sign * 17, -20, 33),
              (4, 4, 66), 1.2, (0, 0, yaw))
        place = 33 if i <= 4 else 34
        c(name + 'charger', 'Sand', point(0, place, 78.37), (31, 31, .8), r=.35)
        c(name + 'plate', 'White', point(0, place, 79.1), (26, 26, 1.25), r=.6)
        b(name + 'napkin', 'Linen', point(-2, place, 80.2), (11, 22, 1.2), .58, (0, 0, yaw))
        c(name + 'tumbler', 'Glass', point(12, place + 14, 83), (7, 7, 10), r=.5)
        b(name + 'spoon handle', 'Brass', point(-2, place - 2.5, 81.15), (1.45, 13, .8),
          .38, (0, 0, yaw))
        ball(name + 'spoon bowl', 'Brass', point(-2, place + 6, 81.55), (4, 6, 1.6),
             rot=(0, 0, yaw))
    c('Fruit platter', 'Ivory', (242, -137, 80), (37, 37, 4), r=1.9)
    for i, (u, v) in enumerate([(-5, 5), (5, 6), (-8, -5), (4, -5), (0, 0)]):
        ball('Pear ' + str(i), 'Moss' if i % 2 else 'Clay',
             (242 + u, -137 + v, 86 + 7 * (i == 4)), (10, 10, 10))
    b('Pendant canopy', 'Bronze', (242, -137, 303.5), (11, 128, 3), 1.4)
    for i, y in enumerate([-191, -83]):
        c('Pendant suspension ' + str(i), 'Bronze', (242, y, 243), (1.2, 1.2, 120))
    b('Pendant spine', 'Brass', (242, -137, 184), (4, 144, 4), 1.9)
    for i, y in enumerate([-191, -137, -83]):
        c('Pendant socket ' + str(i), 'Bronze', (242, y, 183), (11, 11, 8), r=1)
        ball('Opaline shade ' + str(i), 'Glow', (242, y, 168), (28, 28, 28))

    b('Entrance console', 'Walnut', (20, 205, 72), (39, 144, 20), 2, solid=True)
    b('Entrance marble', 'Marble', (20, 205, 83), (40, 145, 2.5), .8)
    c('Hall mirror rim', 'Brass', (3, 205, 167), (111, 111, 5), rot=(0, 90, 0), r=1)
    c('Hall mirror', 'Mirror', (5.6, 205, 167), (106, 106, 1), rot=(0, 90, 0))
    c('Keys dish', 'Bronze', (21, 174, 85.5), (24, 24, 2.5), r=1.1)
    ball('Entry vessel', 'Clay', (19, 248, 98), (24, 24, 30))
    c('Entry vessel neck', 'Clay', (19, 248, 114), (12, 12, 10), r=1)

    s.folder = 'Bath'
    # The double vanity has a single, tall inset mirror flanked by pendants.
    b('Vanity lining', 'Marble', (14.2, 596, 135), (4, 228, 270), .6)
    b('Vanity carcass', 'DarkWood', (43, 596, 54), (56, 220, 46), 1.2, solid=True)
    b('Vanity slab', 'Marble', (46, 596, 79), (61, 224, 4.5), 1.3)
    b('Vanity mirror backing', 'Brass', (19, 596, 173), (6, 168, 137), 2)
    b('Vanity mirror', 'Mirror', (22.3, 596, 173), (1.2, 164, 133), .5)
    for i, y in enumerate([504, 688]):
        c('Sconce wire ' + str(i), 'Bronze', (59, y, 239), (1.4, 1.4, 132))
        c('Sconce ferrule ' + str(i), 'Brass', (59, y, 174), (10, 10, 12), r=.6)
        c('Sconce tube ' + str(i), 'Glow', (59, y, 149), (10, 10, 40), r=4.9)
    for i, y in enumerate([543, 649]):
        for j, z in enumerate([42.5, 65]):
            b('Vanity front %s %s' % (i, j), 'Walnut', (71, y, z), (3, 105, 22), .6)
            b('Vanity pull %s %s' % (i, j), 'Brass', (73.4, y, z + 8), (3, 30, 1.7), .8)
        c('Porcelain bowl ' + str(i), 'White', (51, y, 87), (39, 58, 12), r=4)
        c('Basin inset ' + str(i), 'Ivory', (51, y, 93.05), (33, 52, .5))
        c('Basin drain ' + str(i), 'Bronze', (51, y, 93.4), (5, 5, .4))
        tap('Basin ' + str(i), 26, y, 81, 17, 24)
    c('Soap flask', 'Ink', (45, 596, 89), (9, 9, 16), r=1.6)
    c('Soap cap', 'Brass', (45, 596, 99), (4, 4, 5))
    b('Woven bathmat', 'CreamFabric', (117, 596, .7), (68, 191, 1.4), .6)

    # A wall-hung pan is kept clear of the vanity approach and bath steps.
    b('Concealed cistern', 'Marble', (104, 794, 61), (112, 21.8, 122), 1.1)
    b('Flush plate', 'Brass', (104, 782.5, 99), (26, 2, 17), .9)
    for i, x in enumerate([99, 109]):
        c('Flush button ' + str(i), 'Bronze', (x, 781, 99), (8 - 2 * i, 8 - 2 * i, 1), rot=(90, 0, 0))
    b('Ceramic carrier', 'White', (104, 771, 30), (37, 30, 26), 6)
    c('Toilet bowl', 'White', (104, 756, 30), (41, 58, 25), r=11, solid=True)
    c('Seat rim', 'Ivory', (104, 756, 43), (40, 58, 2.3), r=1.1)
    c('Seat lid', 'White', (104, 756, 45.4), (41, 59, 3), r=1.3)
    b('Wet wall', 'Marble', (346, 802, 129), (367, 5.6, 258), .4)
    c('Bath plinth', 'Bronze', (266, 733, 5), (134, 61, 10), r=4)
    c('Freestanding bath', 'White', (266, 733, 32), (177, 84, 55), r=20, solid=True)
    c('Rolled rim', 'White', (266, 733, 58), (177, 84, 8), r=3.8)
    c('Bath interior', 'Sand', (266, 733, 62.2), (161, 68, .9))
    c('Bath surface', 'Glass', (266, 733, 62.8), (158, 65, .9))
    tap('Bath filler', 257, 785, 0, 28, 84, -90)
    b('Bath bridge', 'Walnut', (310, 733, 64.8), (24, 89, 3), .95)
    for i in range(2):
        c('Bath candle ' + str(i), 'Ivory', (310, 709 + 13 * i, 73 - i), (9, 9, 14 - 2 * i), r=1)

    b('Shower splash', 'Marble', (527, 700, 129), (5.6, 201, 258), .6)
    b('Shower pan', 'Marble', (454, 700, 2), (144, 201, 4), 1)
    b('Shower channel', 'Bronze', (514, 700, 4.1), (5, 150, .5))
    b('Shower glass', 'Glass', (384, 701, 115), (1.8, 197, 222), .6, solid=True)
    b('Shower return', 'Glass', (499, 601, 115), (52, 1.8, 222), .6, solid=True)
    for i, x in enumerate([384, 473]):
        b('Glass edge ' + str(i), 'Bronze', (x, 601, 115), (2.5, 2.5, 222), .5)
    b('Glass support', 'Bronze', (454, 601, 227), (143, 3, 3), .6)
    c('Rain arm', 'Brass', (492, 703, 229), (3.4, 3.4, 69), rot=(0, 90, 0))
    c('Rain riser', 'Brass', (460, 703, 224), (3.4, 3.4, 12))
    c('Rain head', 'Brass', (460, 703, 218), (35, 35, 3.5), r=1.6)
    c('Rain diffuser', 'Ink', (460, 703, 216.2), (32, 32, .5))
    b('Mixer panel', 'Brass', (522.8, 669, 128), (3, 17, 35), 1.4)
    for i, z in enumerate([120, 136]):
        c('Mixer knob ' + str(i), 'Ink', (519, 669, z), (8, 8, 7), rot=(0, 90, 0), r=.7)
    b('Shower shelf', 'Bronze', (456, 790, 112), (67, 19, 2.2), .7)
    for i, mat in enumerate(['Ink', 'Ivory', 'Ink']):
        c('Shower flask ' + str(i), mat, (444 + i * 12, 790, 124),
          (9, 9, 22), r=1.5)
        c('Shower stopper ' + str(i), 'Brass', (444 + i * 12, 790, 136),
          (4.8, 4.8, 3), r=.5)
    b('Bath linen shelf', 'Walnut', (509, 495, 76), (41, 126, 6), 1, solid=True)
    for i in range(4):
        c('Rolled towel ' + str(i), 'CreamFabric' if i % 2 else 'Linen',
          (507, 454 + 23 * i, 89), (20, 20, 34), rot=(0, 90, 0), r=2)
    b('Towel rail', 'Brass', (520, 495, 153), (3, 99, 3), 1.45)
    for i, y in enumerate([446, 544]):
        b('Rail standoff ' + str(i), 'Brass', (525, y, 153), (10, 3, 3), 1.3)
    b('Hanging towel', 'CreamFabric', (520, 495, 125), (4.8, 52, 61), 2.2)
    b('Towel hem', 'OliveFabric', (520, 495, 101), (5, 52.1, 2), .7)
