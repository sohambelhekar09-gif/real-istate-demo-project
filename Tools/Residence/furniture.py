"""Interior pieces for the residence. Coordinates, extents and radii are in cm."""

from math import cos, radians, sin


def furnish(s):
    b, c, ball = s.box, s.cyl, s.ball

    def local(x, y, angle):
        cs, sn = cos(radians(angle)), sin(radians(angle))

        def point(u, v, z):
            return (x + u * cs - v * sn, y + u * sn + v * cs, z)

        return point

    def book(name, cover, x, y, z, w, d, h, angle):
        """A bound volume with a cloth spine and an inset block of pages."""
        p = local(x, y, angle)
        rot = (0, 0, angle)
        for side, level in [('front', h - .2), ('back', .2)]:
            b(name + ' ' + side, cover, p(0, 0, z + level), (w, d, .4), .14, rot)
        b(name + ' spine', cover, p(0, -d / 2 + .4, z + h / 2), (w, .8, h), .3, rot)
        b(name + ' paper', 'Ivory', p(0, .2, z + h / 2), (w - 1, d - 1.2, h - .6), .15, rot)

    def bottle(name, mat, x, y, z, diameter):
        d = diameter
        c(name + ' foot', mat, (x, y, z + d * .08), (d * .6, d * .6, d * .16))
        ball(name + ' body', mat, (x, y, z + d * .60), (d, d, d * 1.14))
        c(name + ' neck', mat, (x, y, z + d * 1.21), (d * .37, d * .37, d * .38))
        c(name + ' mouth', 'Ink', (x, y, z + d * 1.402), (d * .29, d * .29, .14))

    # The chassis is in two pieces so the floor between the table and the
    # extended chaise stays walkable. All upholstery uses the same swatch.
    s.folder = 'Living'

    def sofa(name, center, size, radius, roll=0):
        b('Sectional ' + name, 'Sofa', center, size, radius,
          rot=(roll, 0, 0), group='Sofa')

    b('Handwoven carpet', 'Rug', (723, -190, .65), (426, 284, 1.3), .45, uv=(1, 1))
    for name, x, y, width, depth in [('main', 732, -359, 380, 108),
                                     ('chaise', 843, -265, 110, 84)]:
        b('Recessed plinth ' + name, 'DarkWood', (x, y, 5), (width - 15, depth - 11, 10), 2)
        b('Seat rail ' + name, 'Walnut', (x, y, 11), (width - 3, depth - 3, 5), 2)
        b('Sectional base ' + name, 'Sofa', (x, y, 20.5), (width, depth, 17),
          3.5, solid=True, group='Sofa')
    sofa('back rail', (732, -404, 48), (337, 18, 61), 5)
    for side, x in [('west', 554), ('east', 910)]:
        sofa(side + ' arm', (x, -359, 44), (24.3, 108, 40), 6)
    for i, x in enumerate([621, 732, 843], 1):
        seat_y, depth = (-306, 166) if i == 3 else (-347, 84)
        sofa('seat ' + str(i), (x, seat_y, 37), (110.6, depth, 21), 7)
        sofa('back ' + str(i), (x, -389, 66), (110.4, 24, 51), 9, -10)
    for i, (x, y, z, dims, fabric, angles) in enumerate([
            (588, -364, 69, (48, 20, 49), 'RustFabric', (-18, -9, -18)),
            (618, -359, 64, (41, 19, 40), 'CreamFabric', (-21, 11, 3)),
            (716, -365, 60, (54, 18, 29), 'OliveFabric', (-17, -4, 6)),
            (872, -363, 70, (50, 22, 52), 'OliveFabric', (-19, 12, 19)),
            (841, -353, 64, (42, 19, 41), 'RustFabric', (-22, -7, -3))], 1):
        b('Loose cushion ' + str(i), fabric, (x, y, z), dims, dims[1] * .46, rot=angles)
    # The throw continues over the end of the chaise. A turned hem catches
    # the light at the transition from the seat to the rounded cushion edge.
    b('Chaise throw', 'CreamFabric', (853, -248.6, 48.1), (57, 44, 1.8), .8)
    b('Chaise throw edge', 'CreamFabric', (853, -224.1, 45.6), (57, 7.7, 2), .9, (43, 0, 0))
    b('Chaise throw fall', 'CreamFabric', (853, -221.7, 30.8), (57, 2.1, 25.6), 1)
    for i in range(2):
        b('Throw woven trim ' + str(i), 'RustFabric', (853, -222, 21 + i * 2),
          (57.1, 3, .65), .25)

    # A bronze stem and a linen-coloured glowing drum are visible from the
    # entry. The actual light is placed by the level builder.
    c('Reading lamp marble foot', 'Marble', (481, -365, 3), (39, 39, 6), solid=True)
    c('Reading lamp base trim', 'Brass', (481, -365, 6.5), (33, 33, 1))
    c('Reading lamp column', 'Bronze', (481, -365, 78), (3.1, 3.1, 144), solid=True)
    c('Reading lamp joint', 'Brass', (481, -365, 137), (5, 5, 10))
    c('Reading lamp drum', 'Glow', (481, -365, 157), (48, 48, 33))
    for side, z in [('upper', 173.3), ('lower', 140.7)]:
        c('Reading lamp ' + side + ' welt', 'Brass', (481, -365, z), (48.4, 48.4, .85))

    # A low stone table on two turned wood supports, with a nested tray.
    for side, x in [('left', 624), ('right', 705)]:
        c('Coffee table ' + side + ' foot', 'Bronze', (x, -184, 2.4), (35, 35, 2.4))
        c('Coffee table ' + side + ' pillar', 'Walnut', (x, -184, 17.5), (39, 39, 28.5))
        c('Coffee table ' + side + ' cap', 'Brass', (x, -184, 31.4), (35, 35, 1.6))
    b('Coffee table slab', 'Marble', (664, -184, 35.6), (144, 82, 7), 3.45, solid=True)
    book('Architecture monograph', 'Ink', 634, -176, 39.1, 35, 27, 4.2, -9)
    book('Landscape studies', 'Clay', 635, -177, 43.3, 30, 22, 3.3, 3)
    c('Stoneware saucer', 'Bronze', (636, -177, 47.2), (14, 14, 1.2))
    c('Candle vessel', 'Ivory', (636, -177, 52), (10, 10, 9))
    c('Candle wax', 'Sand', (636, -177, 56.55), (9, 9, .15))
    c('Candle wick', 'Ink', (636, -177, 57), (.35, .35, 1))
    c('Vase tray', 'DarkWood', (694, -191, 40.1), (41, 41, 2))
    bottle('Charcoal bud vase', 'Ink', 702, -194, 41.1, 18)
    bottle('Stone bud vase', 'Sand', 685, -188, 41.1, 13)
    # Stagger the heights and the spread of the stems in the dark vase.
    for i, (a, h) in enumerate([(16, 35), (-13, 27), (4, 39)], 1):
        stem = 'Dried stem ' + str(i)
        p = local(702, -194, i * 95)
        rot = (a, 0, i * 95)
        y, dz = sin(radians(a)) * h, cos(radians(a)) * h
        c(stem, 'Bronze', p(0, y * .5, 65 + dz * .5), (.35, .35, h), rot=rot)
        ball(stem + ' plume', 'Sand', p(0, y, 65 + dz), (2.8, 2.4, 16), rot=rot)
    c('Nesting table foot', 'Bronze', (754, -129, 3), (38, 38, 3))
    c('Nesting table stem', 'Bronze', (754, -129, 14), (6, 6, 21))
    c('Nesting table rim', 'Brass', (754, -129, 25), (63, 63, 3), solid=True)
    c('Nesting table inset', 'DarkWood', (754, -129, 26.5), (60, 60, 1))

    # The raked walnut frame is built in a chair-local coordinate system.
    yaw = 149
    p = local(851, -75, yaw)
    b('Lounge chair deck', 'Walnut', p(0, 0, 29), (79, 76, 8),
      3, (-5, 0, yaw), solid=True)
    b('Lounge chair seat', 'Leather', p(0, 1, 39), (71, 74, 17),
      7, (-5, 0, yaw))
    b('Lounge chair back frame', 'Walnut', p(0, -36, 59), (77, 6, 64),
      2.8, (-17, 0, yaw))
    b('Lounge chair backrest', 'Leather', p(0, -28, 63), (71, 17, 57),
      7, (-17, 0, yaw))
    for side, u in [('left', -39), ('right', 39)]:
        for end, v, angle in [('rear', -31, 8), ('front', 31, -8)]:
            b('Lounge ' + side + ' ' + end + ' leg', 'Walnut', p(u, v, 31.8),
              (5, 6, 61.6), 1.7, (angle, 0, yaw))
            c('Lounge ' + side + ' ' + end + ' pin', 'Brass',
              p(u * 1.066, v, 29), (1.9, 1.9, .8), rot=(0, 90, yaw))
        b('Lounge ' + side + ' arm', 'Walnut', p(u, -3, 62), (8, 76, 5), 2.3, (0, 0, yaw))
        b('Lounge ' + side + ' arm pad', 'Leather', p(u, 0, 65), (7.6, 54, 3.5), 1.7, (0, 0, yaw))
    b('Lounge lumbar pillow', 'CreamFabric', p(-6, -10, 56),
      (48, 16, 26), 7.8, (-17, 6, yaw + 4))

    # A full-height slatted surround frames a bookmatched stone media wall.
    b('Media backing', 'DarkWood', (871, 353.4, 152.5), (306, 3, 305), .5)
    for side, sign in [('west', -1), ('east', 1)]:
        for i in range(8):
            b('Media ' + side + ' batten ' + str(i + 1), 'Walnut',
              (871 + sign * (123 + i * 4), 350, 152.5), (2.65, 4.7, 305), .6)
        b('Media trim ' + side, 'Brass', (871 + sign * 119.8, 349, 152.5), (1.1, 6, 305), .3)
    b('Media wall field', 'Walnut', (871, 350, 152.5), (238.6, 4, 305), .7)
    b('Media stone panel', 'Marble', (871, 346, 146), (237, 5, 184), 1.2)
    b('Display chassis', 'Black', (871, 340, 144), (219, 7.1, 124), 1.6)
    b('Display glass', 'Screen', (871, 336.2, 144.3), (216.5, .7, 121.3), .3)
    b('Suspended media cabinet', 'DarkWood', (871, 324, 38), (298, 43, 38), 1.5, solid=True)
    for i in range(4):
        x = 760 + i * 74
        b('Media door ' + str(i + 1), 'Walnut', (x, 301.8, 37.5), (73.4, 2.3, 35), .7)
        b('Media inset pull ' + str(i + 1), 'Brass', (x, 300.3, 53.3), (25, 1.6, .8), .35)
    b('Media cabinet stone cap', 'Marble', (871, 322, 58), (300, 45, 2.4), .8)
    b('Soundbar', 'Ink', (871, 311, 63.3), (108, 14, 8.2), 3)
    b('Soundbar grille', 'CharcoalFabric', (871, 303.9, 63.3), (103, 1, 6.4), .4)
    b('Soundbar light', 'Glow', (871, 303.3, 62.7), (1.9, .3, .3), .1)
    bottle('Console vessel', 'Clay', 741, 320, 59.2, 23)
    bottle('Console stoneware', 'Ivory', 760, 311, 59.2, 14)
    book('Photography volume', 'Moss', 983, 320, 59.2, 34, 24, 4.2, -3)
    book('Design volume', 'Ivory', 983, 321, 63.4, 30, 21, 3.3, 7)
    ball('Bronze objet', 'Bronze', (982, 318, 73.5), (16, 16, 14))

    s.folder = 'Bedroom'
    # Upholstered panels are inset into a timber headboard spanning both
    # bedside tables. These colours stay constant when changing the sofa.
    b('Headboard joinery', 'Walnut', (800, 799, 61.5), (400, 11.8, 123), 1.4)
    b('Headboard brass cap', 'Brass', (800, 798.8, 123.2), (400, 12, 1.2), .5)
    for i in range(5):
        b('Headboard channel ' + str(i + 1), 'CreamFabric', (702 + i * 49, 788, 72),
          (48.6, 13, 98), 5.5)
    for side, sign in [('left', -1), ('right', 1)]:
        x = 800 + sign * 148
        b('Headboard ' + side + ' trim', 'Brass', (800 + sign * 125, 792, 63),
          (1, 2.5, 115), .4)
        for i in range(6):
            b('Headboard ' + side + ' rib ' + str(i + 1), 'DarkWood',
              (800 + sign * (177 + i * 4), 791.6, 61.5), (2.5, 3.3, 121), .55)
        b(side + ' nightstand', 'DarkWood', (x, 766, 39), (62, 52, 29), 1.4, solid=True)
        b(side + ' drawer', 'Walnut', (x, 739.6, 39), (60.6, 2.5, 27.1), .8)
        b(side + ' drawer handle', 'Brass', (x, 737.8, 48), (18, 2, 1.6), .7)
        b(side + ' nightstand marble', 'Marble', (x, 765, 54.7), (63, 54, 2.6), 1)
        c(side + ' table lamp base', 'Brass', (x, 765, 57.5), (22, 22, 3))
        c(side + ' table lamp column', 'Marble', (x, 765, 68), (11, 11, 19))
        c(side + ' table lamp collar', 'Brass', (x, 765, 78.4), (12, 12, 2.6))
        ball(side + ' bedside globe', 'Glow', (x, 765, 92), (27, 27, 27))
    book('Night reading', 'Clay', 670, 750, 56, 18, 13, 2.6, 8)
    for art, x in [('ArtA', 759), ('ArtB', 841)]:
        b(art + ' bedroom frame', 'DarkWood', (x, 803.1, 194), (73, 3.6, 105), .6)
        b(art + ' bedroom mount', 'Ivory', (x, 801.1, 194), (70.6, .65, 102.6), .2)
        b(art + ' bedroom print', art, (x, 800.7, 194), (63, .35, 94.5), uv=(1, 1))

    b('Bedroom rug', 'Rug', (800, 595, .65), (324, 216, 1.3), .45, uv=(1, 1))
    b('Bed plinth', 'DarkWood', (800, 680, 9), (194, 199, 18), 3)
    b('Bed platform', 'Walnut', (800, 678, 24), (215, 219, 18), 4, solid=True)
    b('Bed mattress', 'CreamFabric', (800, 679, 43), (196, 207, 24), 7)
    b('Flat sheet', 'Linen', (800, 677, 54), (197, 207, 6), 2.5)
    b('Duvet', 'CreamFabric', (800, 647, 58), (211, 155, 14), 6.8)
    b('Duvet turnback', 'Linen', (800, 710, 65), (212, 34, 8), 3.9)
    b('Duvet foot', 'CreamFabric', (800, 571, 45), (210, 8, 32), 3.8)
    b('Olive bed runner', 'OliveFabric', (800, 611, 66), (217, 49, 4.2), 2)
    for i, y in enumerate([593, 596, 626, 629]):
        b('Runner piping ' + str(i + 1), 'CreamFabric', (800, y, 68.1), (214, .75, .4), .16)
    for side, sign in [('left', -1), ('right', 1)]:
        b(side + ' duvet drape', 'CreamFabric', (800 + sign * 102.7, 647, 46),
          (7.5, 155, 31), 3.6, (0, sign * 3, 0))
        b(side + ' runner return', 'OliveFabric', (800 + sign * 107, 611, 46.5),
          (4.2, 49, 40), 2, (0, sign * 3, 0))
        x = 800 + sign * 48
        b(side + ' bed pillow', 'Linen', (x, 760, 72), (92, 27, 59), 12.9,
          rot=(27, sign * 3, sign * 3))
        b(side + ' sham', 'CreamFabric', (x, 738, 74), (84, 21, 48), 10.4,
          rot=(24, -sign * 2, -sign * 4))
        b(side + ' bolster', 'RustFabric', (800 + sign * 33, 716, 82), (54, 20, 38),
          9.9, rot=(20, sign * 5, sign * 6))
    for x in [742, 858]:
        b('Bench trestle ' + str(x), 'Walnut', (x, 528, 16), (9, 41, 29.6), 2)
        b('Bench foot ' + str(x), 'Brass', (x, 528, 2.5), (10, 42, 2.5), .8)
    b('Bench rail', 'DarkWood', (800, 528, 30), (153, 43, 6), 2, solid=True)
    b('Bench cushion', 'Leather', (800, 528, 38.5), (155, 45, 13.5), 6.6)
    for i, x in enumerate([747, 853]):
        b('Bench strap ' + str(i + 1), 'DarkWood', (x, 528, 38.5), (5, 45.6, 14.2), 2)
