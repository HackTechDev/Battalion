#!/usr/bin/env python3
"""Crée les fichiers d'une ville de Battalion : routes, bâtiments et véhicules.

Exemples, depuis la racine du dépôt :
    tools/makeCity.py random --seed 7 --number 5
    tools/makeCity.py port --number 3        (la ville Port-Vapeur)
    tools/makeCity.py metropolis --number 4  (la ville Monstropolis)
    tools/makeCity.py volcano --number 5     (la ville Volcania)
    tools/makeCity.py polar --number 6       (la ville Base-Polaire)
    tools/makeCity.py future --number 7      (la ville Neopolis)
    tools/makeCity.py lagoon --number 8      (la ville Lacustria)
    tools/makeCity.py desert --number 9      (la ville Sablonia)
    tools/makeCity.py funfair --number 10    (la ville Luna-Park)
    tools/makeCity.py harbour --number 11    (la ville Grand-Large)
    tools/makeCity.py vertical --number 12   (la ville Haute-Ville)
    tools/makeCity.py abyss --number 13      (la ville Abyssia)
    tools/makeCity.py mega --number 14       (la ville Megalopolis)

Il reste ensuite à ajouter le nom de la ville, sans espace, dans
battalion.data/data/battalion.levels, et à augmenter le nombre au début. L'heure et la météo se choisissent dans
battalion.data/data/battalion.skies.
"""
import argparse
import math
import os
import random
import sys

DATA = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'battalion.data', 'data')
MAX_ROADS = 1000        # MAXROADSONPLANE dans battalion.h
MAX_TREES = 700         # MAXTREESONPLANE vaut 1200, mais le jeu ajoute des collines, une montagne et la marée


def read_help(name, start, end=None):
    """L'aide sur le format, à la fin d'un fichier existant."""
    with open(os.path.join(DATA, name), encoding='latin-1', newline='') as f:
        text = f.read().replace('\r', '')
    text = text[text.index(start):]
    return (text[:text.index(end)] if end else text).rstrip()


TREE_HELP = read_help('tree02.data', 'line of all 0s', 'nother possible') + (
    '\n				34  small office building'
    '\n				35  gas tank'
    '\n				36  medium office building'
    '\n				37  large office building'
    '\n				39  bridge along z (not to be destroyed)'
    '\n				42  hut'
    '\n				43  temple'
    '\n				44  igloo'
    '\n				45  polar station'
    '\n				46  neon tower'
    '\n				47  spire'
    '\n				48  garden under glass'
    '\n				52  house on stilts'
    '\n				53  pyramid'
    '\n				54  adobe house'
    '\n				55  big wheel'
    '\n				56  circus tent'
    '\n				57  carousel'
    '\n				63  freighter'
    '\n				64  gantry crane'
    '\n				65  containers'
    '\n				66  skyscraper'
    '\nother types:			0 2  palm tree, 3 20  volcano\n')
ROAD_HELP = 'row of 0s ends the actual data\n\nhorz line	0\nvert line	1\nno line		2\ngrey		3\n'
TANK_HELP = read_help('tank02.data', 'line of all 0s') + '\nlauncher	7\nfighter		8\n'


class City:
    def __init__(s,seed): s.r={};s.t=[];s.k=[];s.sec=None;s.rnd=random.Random(seed);s.lost=0
    def road(s,x,z,ty):
        """Case de route : 0 horizontale, 1 verticale, 2 croisement, 3 grise."""
        k=(round(x*2)/2,round(z*2)/2)
        if ty==3: s.r.setdefault(k,3)
        elif k in s.r and s.r[k] in (0,1) and s.r[k]!=ty: s.r[k]=2
        else: s.r[k]=ty if s.r.get(k)!=2 else 2
    def h(s,z,a,b,ty=0):
        """Route horizontale, de x=a à x=b."""
        for i in range(round((b-a)*2)+1): s.road(a+i/2,z,ty)
    def v(s,x,a,b,ty=1):
        """Route verticale, de z=a à z=b."""
        for i in range(round((b-a)*2)+1): s.road(x,a+i/2,ty)
    def grey(s,x0,x1,z0,z1):
        """Surface goudronnée."""
        for i in range(round((z1-z0)*2)+1): s.h(z0+i/2,x0,x1,3)
    def section(s,n):
        """Saute une ligne dans le fichier."""
        s.t.append(n)
    def free(s,x,z,d):
        """La place est-elle libre ? Le centre est réservé au monstre du joueur."""
        if math.hypot(x,z)<1.6: return False
        for e in s.t:
            if isinstance(e,str): continue
            m=1.3 if e[2]==3 else d
            if abs(e[0]-x)<m-1e-6 and abs(e[1]-z)<m-1e-6: return False
        return not any(ty!=3 and abs(k[0]-x)<.55 and abs(k[1]-z)<.55 for k,ty in s.r.items())
    def put(s,x,z,ty,sh,d=.75,force=False):
        """Pose un élément : type 0 arbre, 1 bâtiment, 2 eau, 3 colline."""
        x,z=round(x,2),round(z,2)
        if not force and not s.free(x,z,1.3 if ty==3 else d):
            if ty==1: print(f'Pas de place en {x}, {z} pour le bâtiment {sh}', file=sys.stderr)
            s.lost+=1; return
        s.t.append((x,z,ty,sh))
    def lake(s,x0,z0,nx,nz,skip=()):
        """Lac de nx sur nz cases, avec des colonnes laissées vides pour les jetées."""
        for i in range(nx):
            if i in skip: continue
            for j in range(nz):
                L=i==0 or i-1 in skip; R=i==nx-1 or i+1 in skip
                c=3 if L and j==0 else 2 if L and j==nz-1 else 4 if R and j==0 else 1 if R and j==nz-1 else 0
                s.put(x0+.6*i,z0+.6*j,2,c,force=True)
    def trees(s,n,x0,x1,z0,z1):
        """Au plus n arbres au hasard dans un rectangle."""
        for _ in range(n): s.put(s.rnd.uniform(x0,x1),s.rnd.uniform(z0,z1),0,s.rnd.randint(0,1),.6)
    def write(s, out, n):
        """Écrit les trois fichiers de la ville numéro n dans le dossier out."""
        def line(*a):
            return '\t'.join(f'{v:g}' for v in a) + '\n'
        trees = [t for t in s.t if not isinstance(t, str)]
        # une case de route horizontale au centre serait la ligne de zéros qui termine le fichier
        assert s.r.get((0, 0)) != 0, 'il faut un croisement au centre'
        for what, count, limit in (('routes', len(s.r), MAX_ROADS), ('éléments', len(trees), MAX_TREES)):
            if count >= limit:
                raise SystemExit(f'Trop de {what} : {count}, la limite du jeu est {limit}')
        roads = sorted(s.r.items(), key=lambda e: (e[0][1], e[0][0]))
        with open(f'{out}/road{n:02}.data', 'w') as f:
            f.writelines(line(x, z, kind) for (x, z), kind in roads)
            f.write('\n0	0	0\n\n' + ROAD_HELP)
        with open(f'{out}/tree{n:02}.data', 'w') as f:
            f.writelines('\n' if isinstance(t, str) else line(*t) for t in s.t)
            f.write('\n0	0	0	0\n\n' + TREE_HELP)
        with open(f'{out}/tank{n:02}.data', 'w') as f:
            f.writelines(line(*k) for k in s.k)
            f.write('\n0	0	0\n\n' + TANK_HELP)
        print(f'Ville {n:02} : {sum(t[2] == 1 for t in trees)} bâtiments, '
              f'{len(trees)} éléments, {len(s.r)} routes, {len(s.k)} véhicules')


def port(seed):
    """Port-Vapeur : bassins, entrepôts, centre-ville et maisons."""
    c = City(seed)
    c.h(0,-18,18);c.v(0,-10,12);c.h(-10,-18,18);c.h(8,-18,18);c.v(-10,-10,8);c.v(10,-10,8)
    c.grey(-18,18,-12.5,-11)
    c.lake(-12,-17,41,7,skip=(10,20,30))           # bassins séparés par trois jetées
    for x in(-6,0,6): c.grey(x,x,-17,-13)
    c.section('')
    for x in(-6,6): c.put(x,-16.8,1,10,.5)            # grues au bout des jetées
    for x in(-6,0,6): c.put(x,-14.3,1,39,force=True)  # ponts
    c.put(0,-16.8,1,14,.5)                            # phare
    for i,x in enumerate((-16,-14,-12,-8,-4,-2,2,4,8,12,14,16)): c.put(x,-11.7,1,30 if i%3 else 8)
    c.section('')
    for x,z,sh in((-16,-8,11),(-14.5,-8,11),(-16,-6,12),(-14.5,-6,12),(-13,-7,12),(-12,-5,9),(-16,-3.5,30),(-14,-3.5,30)): c.put(x,z,1,sh)
    for x,z,sh in((13,-7,4),(15,-7,4),(14,-5,4),(16.5,-5,12),(12,-3,31),(-12,-1.5,31),(5,-7,32)): c.put(x,z,1,sh)
    c.section('')                                   # centre-ville
    for i,x in enumerate((-8,-6.5,-5,-3.5,-2,2,3.5,5,6.5,8)):
        c.put(x,-1.2,1,(22,1,36,23,2,24,37,1,34,22)[i]); c.put(x,1.3,1,(2,0,24,18,37,36,0,23,18,1)[i])
    for x,z,sh in((-7,-5,15),(-7,-4.25,16),(-7,-3.5,17),(-3,-6,6),(3,-5,7),(3.5,5,29)): c.put(x,z,1,sh)
    c.section('')                                   # quartier d'habitation
    for x in(-17,-15.5,-14,-12.5,-8,-6.5,-5,-3.5,-2,2,5,6.5,8,12.5,14,15.5,17):
        c.put(x,6.9,1,5); c.put(x,9.1,1,13)
    for x in range(-17,18,4): c.put(x+.01,12.5,1,3)   # ligne électrique
    c.section('')
    for x,z in((-5,4),(14,3),(-15,3)): c.put(x,z,3,13)
    c.trees(45,-18,18,2.3,5.8);c.trees(25,-18,18,10,15)
    for x,z in((-14.75,-4.7),(-13,-8.6),(14.5,-3.4),(7.5,-6.5)): c.put(x,z,1,35)   # réservoirs de gaz
    c.k=[(x,24,0) for x in(-6,-3,0,3,6)]+[(x,30,7) for x in(-4,0,4)]+[(26,-4,1),(26,0,1),(-26,4,1),(-14,-26,2),(-8,-28,2),(8,-28,2),(14,-26,2),(20,20,4)]
    return c


def metropolis(seed):
    """Monstropolis : un damier de tours, avec un thème pour certains quartiers."""
    c = City(seed); A=(-12,-6,0,6,12)
    for a in A: c.h(a,-12,12);c.v(a,-12,12)
    c.h(0,12,20);c.h(0,-20,-12)
    c.grey(-8,8,-18,-17)                             # piste de l'aéroport
    tall=[1,22,23,24,37]; low=[2,0,18,34,36,24]
    special={(-12,-12):'centrale',(6,6):'parc',(-6,0):'mairie',(6,-12):'usines',(-12,6):'maisons'}
    for bx in A[:-1]:
        for bz in A[:-1]:
            c.section(''); sp=special.get((bx,bz)); O=(1,3,5)
            P=[(bx+i,bz+j) for i in O for j in O if (i,j)!=(3,3)]
            if sp=='parc':
                c.lake(bx+2.1,bz+2.4,4,3); c.put(bx+5,bz+1,1,29);c.put(bx+1,bz+5,1,7); c.trees(26,bx+.8,bx+5.2,bz+.8,bz+5.2)
            elif sp=='mairie':
                for x,z,h in((2.4,2.4,19),(2.4,3,20),(2.4,3.6,19),(3,3,21)): c.put(bx+x,bz+z,1,h,force=True)
                for i,(x,z) in enumerate(P): 
                    if i in(0,2,5,7): c.put(x,z,1,(24,29,29,24)[(0,2,5,7).index(i)])
                c.trees(8,bx+3.8,bx+5.2,bz+1.7,bz+4.3)
            else:
                K={'centrale':(4,4,4,12,3,3,9,31),'usines':(11,12,11,30,8,12,30,31),'maisons':(5,)*8}.get(sp)
                for i,(x,z) in enumerate(P):
                    near=max(abs(bx+3),abs(bz+3))<4
                    c.put(x,z,1,K[i] if K else c.rnd.choice(tall if near or c.rnd.random()<.3 else low))
                if not K: 
                    if c.rnd.random()<.6: c.put(bx+3,bz+3,1,c.rnd.choice((6,9,10,25,28)))
                    else: c.trees(3,bx+2.3,bx+3.7,bz+2.3,bz+3.7)
                elif sp=='maisons': c.trees(6,bx+1.8,bx+4.2,bz+1.8,bz+4.2)
    c.section('')
    for x,z,h in((-6,-15,14),(-4,-15,8),(-2,-15,8),(0,-15,30),(2,-15,8),(4.5,-15,32),(-15,-3,31),(15,3,31),(15,-3,32),(-15,3,32)): c.put(x,z,1,h)
    for x,z in((-17,-9),(17,-9),(-17,10),(17,10)): c.put(x,z,3,13)
    c.trees(20,-19,-14,-14,14);c.trees(20,14,19,-14,14);c.trees(20,-12,12,13.5,17)
    for x,z in((-9,-9),(9,-9)): c.put(x,z,1,35)                                     # réservoirs de gaz
    c.k=[(x,26,0) for x in(-8,-4,0,4,8)]+[(x,-26,7) for x in(-6,-2,2,6)]+[(26,z,1) for z in(-6,0,6)]+[(-26,z,1) for z in(-6,0,6)]+[(-20,-24,2),(20,-24,2),(-20,24,2),(20,24,2),(24,14,4),(-24,-14,4),(0,30,3),(-28,0,3),(17,17,5)]
    return c


HUT, TEMPLE, IGLOO, STATION, NEON, SPIRE, BIODOME = range(42, 49)


def volcano(seed):
    """Volcania : une île volcanique, avec la mer tout autour."""
    c = City(seed)
    c.h(6, -12, 12); c.v(0, -9, 15); c.h(-9, -9, 9)     # une digue mène à la terre, au sud
    c.lake(-14.4, -16.7, 49, 5)                       # la mer, au nord, où croise le cuirassé
    c.section('')
    c.lake(-14.4, 13.3, 23, 1); c.lake(1.2, 13.3, 23, 1)
    c.lake(-15, -14.3, 1, 47); c.lake(15, -14.3, 1, 47)
    c.section('')
    c.put(-7, -1.5, 3, 20, force=True)              # le volcan
    for x, z in ((6, -2), (9, -6), (-4, 9.5)):
        c.put(x, z, 1, TEMPLE)
    c.section('')
    for x in (-11, -9.5, -8, -6.5, -5, -3.5, -2, 2, 3.5, 5, 6.5, 8, 9.5, 11):
        c.put(x, 4.9, 1, HUT); c.put(x, 7.1, 1, HUT)
    for x in (-8.4, -6.6, -4.8, -3, -1.4, 1.4, 3, 4.8, 6.6, 8.4):
        c.put(x, -10.1, 1, 10 if x == 4.8 else 8 if abs(x) == 3 else HUT)
    for x, z, sh in ((3, -4, 6), (4.5, -5.5, 29), (11.5, -1, 12), (13, -1, 30), (11.5, 1, 35), (13, 1, 4),
                     (12, 10, 31), (-13, 10, 32), (2.2, 1.5, HUT), (3.7, 1.5, HUT), (5.2, 1.5, HUT), (-1.6, -5.5, 28),
                     (-13, -6, 14)):
        c.put(x, z, 1, sh)
    c.section('')
    def palms(n, x0, x1, z0, z1):
        for _ in range(n):
            x, z = c.rnd.uniform(x0, x1), c.rnd.uniform(z0, z1)
            if math.hypot(x + 7, z + 1.5) > 3.2:
                c.put(x, z, 0, 2, .6)
    palms(45, -14.5, 14.5, 8.2, 12.6); palms(40, -14.5, 14.5, -8, 4)
    c.k = [(x, 20, 0) for x in (-6, 0, 6)] + [(-3, 24, 7), (3, 24, 7), (20, 0, 1), (20, 6, 1), (-14, -26, 2), (0, -28, 2),
                                            (14, -26, 2), (22, 14, 2), (-22, 10, 4), (0, 30, 5)]
    return c


def polar(seed):
    """Base-Polaire : des stations sur pilotis, des igloos et une mer gelée."""
    c = City(seed)
    c.h(0, -13, 13); c.v(0, -4, 3); c.v(-7, -9, 9); c.v(7, -9, 9)
    c.grey(-3, 3, 4, 5); c.grey(-13, 13, -15, -14.5)       # héliport et piste
    c.lake(-6, 12, 21, 5)
    c.section('')
    for x in (-11, -9, -5, -3, 3, 5, 9, 11):
        c.put(x, -1.6, 1, STATION); c.put(x, 1.6, 1, STATION)
    for x in (-11, -9, 9, 11):
        for z in (-7, -5, -3.4):
            c.put(x, z, 1, STATION if z == -5 else 36)
    c.section('')
    for cx, cz in ((-10.5, 6), (10.5, 6), (0, -7)):         # trois villages d'igloos
        for i in range(8):
            c.put(cx + 2 * math.sin(i * math.pi / 4), cz + 2 * math.cos(i * math.pi / 4), 1, IGLOO)
        c.put(cx, cz, 1, 9)
    c.section('')
    for x, z, sh in ((-4, -10.5, 4), (4, -10.5, 4), (-1.5, 6.5, 32), (1.5, 6.5, 31), (-4.6, 5, 35), (4.6, 5, 35),
                     (-10, -11.5, 8), (-8, -11.5, 8), (8, -11.5, 30), (10, -11.5, 30), (0, -12, 14), (-4.5, 8, 12),
                     (4.5, 8, 12), (0, 9.5, BIODOME)):
        c.put(x, z, 1, sh)
    for x in range(-14, 15, 4):
        c.put(x, -17, 1, 3)
    for x, z in ((-15, -4), (15, -4), (-15, 11), (15, 11), (-16, 3), (16, 3)):
        c.put(x, z, 3, 13)
    c.trees(12, -15, -9, 9, 14)
    c.k = [(x, 24, 0) for x in (-8, -4, 0, 4, 8)] + [(x, -26, 7) for x in (-5, 0, 5)] + [(24, z, 1) for z in (-4, 0, 4)] + \
          [(-24, z, 1) for z in (-4, 0, 4)] + [(-16, -24, 2), (16, -24, 2), (0, 30, 3), (-26, 12, 4), (26, 12, 4), (20, -20, 5)]
    return c


def future(seed):
    """Neopolis : des tours de néon en cercles autour d'une place."""
    c = City(seed)
    for a in (-10, 0, 10):
        c.h(a, -14, 14); c.v(a, -14, 14)
    c.section('')
    for n, r, shapes in ((8, 4.2, (SPIRE, NEON)), (16, 7.3, (NEON, 37, NEON, BIODOME)), (24, 12.4, (NEON, 24, SPIRE, NEON, 22, 36))):
        for i in range(n):
            a = (i + .5) * 2 * math.pi / n
            x, z = r * math.sin(a), r * math.cos(a)
            if c.free(round(x, 2), round(z, 2), .75):
                c.put(x, z, 1, shapes[i % len(shapes)])
        c.section('')
    for sx in (-1, 1):
        for sz in (-1, 1):
            for x, z in ((2, 2), (12, 12), (14, 12), (12, 14), (14, 14), (5.5, 13.2), (13.2, 5.5), (2, 13), (13, 2), (8.5, 8.5), (11.5, 8.5), (8.5, 11.5)):
                c.put(sx * x, sz * z, 1, BIODOME if x == z == 2 else c.rnd.choice((NEON, NEON, SPIRE, 37, 23, 36)))
    for x, z, sh in ((-17, 0, 31), (17, 0, 32), (0, -17, 12), (2, -17, 4), (-2, -17, 4), (0, 17, 35), (17, 3, 31)):
        c.put(x, z, 1, sh)
    c.lake(4, 1.6, 4, 2); c.lake(-5.8, -2.2, 4, 2)
    c.trees(50, -17, 17, -17, 17)
    c.k = [(x, 26, 0) for x in (-8, -4, 0, 4, 8)] + [(x, -26, 7) for x in (-6, -2, 2, 6)] + [(26, z, 1) for z in (-6, 0, 6)] + \
          [(-26, z, 1) for z in (-6, 0, 6)] + [(-20, -24, 2), (20, -24, 2), (-20, 24, 2), (20, 24, 2), (24, 14, 4),
                                             (-24, -14, 4), (0, 30, 3), (-28, 0, 3), (17, 20, 5), (-17, -20, 5)]
    return c


STILTS, PYRAMID, ADOBE, WHEEL, TENT, CAROUSEL = range(52, 58)


def lagoon(seed):
    """Lacustria : quatre bassins couverts de maisons sur pilotis, autour d'une croisée de digues."""
    c = City(seed)
    c.h(0, -13, 13); c.v(0, -12, 14); c.h(10, -12, 12); c.h(-9, -12, 12)
    c.grey(-1, 1, -13, -12.5)
    c.lake(-3, -16.9, 21, 5)                        # la mer, où croise le cuirassé
    c.section('')
    for x0 in (-8, 2):
        for z0 in (-6.6, 1.8):
            c.lake(x0, z0, 11, 8)
            for i in range(4):
                for j in range(3):
                    c.put(x0 + .6 + 1.6 * i, z0 + .5 + 1.6 * j, 1, 9 if (i, j) == (1, 1) and x0 > 0 else STILTS, force=True)
            c.section('')
    for x in (-10, -8, -6, -4, -2, 2, 4, 6, 8, 10):
        c.put(x, 11.2, 1, c.rnd.choice((5, 13, 6, 28, STILTS)))
        c.put(x, -10.2, 1, 10 if x in (-6, 6) else c.rnd.choice((8, 30, STILTS)))
    for x, z, sh in ((0, 15.2, 14), (-2.5, 13.2, 29), (2.5, 13.2, 7), (-14, 0, 31), (14.5, 0, 32), (-13, 4, 12), (13.5, 4, 35),
                     (-13, -5, 34), (13.5, -5, 36), (-5, 13.2, 22), (5, 13.2, 24)):
        c.put(x, z, 1, sh)
    c.section('')
    c.trees(20, -14, 14, 12.2, 17)
    c.k = [(x, 22, 0) for x in (-6, -2, 2, 6)] + [(-3, 26, 7), (3, 26, 7), (22, 2, 1), (-22, 2, 1), (-14, -26, 2), (-5, -28, 2),
                                                (5, -28, 2), (14, -26, 2), (-22, 12, 4), (24, 14, 2), (0, 30, 5)]
    return c


def desert(seed):
    """Sablonia : une ville de terre autour d'une oasis, et trois pyramides."""
    c = City(seed)
    c.h(0, -14, 14); c.v(0, -9, 9); c.v(-8, -9, 9); c.v(8, -9, 9); c.h(9, -8, 8); c.h(-9, -8, 8)
    for x, z in ((-4, -13), (0, -14.5), (4.5, -13)):
        c.put(x, z, 1, PYRAMID)
    c.section('')
    c.lake(2.4, 2.6, 6, 6)                            # l'oasis
    for i in range(16):
        a = i * math.pi / 8
        c.put(3.9 + 2.5 * math.sin(a), 4.1 + 2.5 * math.cos(a), 0, 2, .5)
    c.section('')
    for x0 in (-8, 0):
        for z0 in (-9, 0):
            if (x0, z0) == (0, 0):
                continue
            for i in range(4):
                for j in range(4):
                    if c.rnd.random() < .85:
                        c.put(x0 + 1.2 + 1.85 * i, z0 + 1.4 + 2.05 * j, 1, c.rnd.choice((ADOBE, ADOBE, ADOBE, ADOBE, HUT, 10, 28)))
    c.section('')
    for x, z, sh in ((-10, -5, ADOBE), (-10, -3, ADOBE), (-10, 3, ADOBE), (-10, 5, ADOBE), (10, -5, ADOBE), (10, -3, ADOBE),
                     (10, 3, ADOBE), (10, 5, ADOBE), (-12, -4, ADOBE), (12, -4, ADOBE), (12, 4, ADOBE), (-12, 4, 9),
                     (-16, 0, 31), (16, 0, 32), (13, 8, 35), (14.5, 8, 35), (13, 10, 12), (-13, 9, 4), (-3, 11, 6),
                     (3, 11, TEMPLE), (0, 12, 22)):
        c.put(x, z, 1, sh)
    c.section('')
    for x, z in ((-15, -8), (15, -9), (-16, 7), (9, 14)):
        c.put(x, z, 3, 13)                          # des dunes
    for _ in range(26):
        c.put(c.rnd.uniform(-17, 17), c.rnd.uniform(-17, 17), 0, 2, .6)
    c.k = [(x, 24, 0) for x in (-8, -4, 0, 4, 8)] + [(x, -26, 7) for x in (-6, 0, 6)] + [(24, z, 1) for z in (-5, 0, 5)] + \
          [(-24, z, 1) for z in (-5, 0, 5)] + [(-18, -24, 2), (18, -24, 2), (0, 28, 3), (20, 20, 5)]
    return c


def funfair(seed):
    """Luna-Park : les manèges au milieu, les hôtels et les parkings autour."""
    c = City(seed)
    for a in (-9, 0, 9):
        c.h(a, -13, 13); c.v(a, -13, 13)
    for x, z in ((-4.5, -4.5), (4.5, -4.5), (4.5, 4.5)):
        c.put(x, z, 1, WHEEL)
    c.section('')
    c.lake(-5.7, 3.3, 5, 5)                           # l'étang aux cygnes
    for sx in (-1, 1):
        for sz in (-1, 1):
            for x, z, sh in ((2, 2, CAROUSEL), (7, 7, TENT), (2, 7, 28), (7, 2, 6), (4.5, 1.6, TENT), (1.6, 4.5, CAROUSEL),
                             (4.5, 7.4, 10), (7.4, 4.5, CAROUSEL)):
                c.put(sx * x, sz * z, 1, sh)
    c.section('')
    for a in (-7, -5, -3, 3, 5, 7):
        for side in (-1, 1):
            c.put(a, side * 10.6, 1, c.rnd.choice((24, 22, 37, 18, 2, 36)))
            c.put(side * 10.6, a, 1, c.rnd.choice((24, 23, 37, 34, 6, 36)))
    for x, z, sh in ((-11, -11, WHEEL), (11, 11, WHEEL), (11, -11, 14), (-11, 11, SPIRE), (-15, 0, 31), (15, 0, 32), (0, -15, 12),
                     (2, -15, 4), (-2, -15, 35), (0, 15, 7), (-3, 14.5, TENT), (3, 14.5, TENT)):
        c.put(x, z, 1, sh)
    c.section('')
    c.trees(30, -8, 8, -8, 8); c.trees(35, -17, 17, -17, 17)
    c.k = [(x, 26, 0) for x in (-8, -4, 0, 4, 8)] + [(x, -26, 7) for x in (-6, -2, 2, 6)] + [(26, z, 1) for z in (-6, 0, 6)] + \
          [(-26, z, 1) for z in (-6, 0, 6)] + [(-20, -24, 2), (20, -24, 2), (-20, 24, 2), (20, 24, 2), (24, 14, 4),
                                             (-24, -14, 4), (0, 30, 3), (-28, 0, 3), (17, 20, 5), (-17, -20, 5)]
    return c


CARGO, GANTRY, STACK, SKY = range(63, 67)


def harbour(seed):
    """Grand-Large : un port à conteneurs, sa mer et ses marées (voir tide.c), et une île."""
    c = City(seed)
    for a in (-8, 0, 8):
        c.h(a, -14, 14)
    for a in (-9, 0, 9):
        c.v(a, -8, 8)
    c.grey(-10, 10, -10.5, -8.5)                      # les quais, que la marée haute recouvre en partie
    # la mer ; la rive et le chemin de l'île sont ajoutés par placeTides()
    for i in range(31):
        for j in range(7):
            x, z = round(-9 + .6 * i, 2), round(-17 + .6 * j, 2)
            if not (-6.1 < x < -4.7 and z > -16):
                c.put(x, z, 2, 0, force=True)
    c.section('')
    c.put(-5.4, -15, 1, 14, .3)                       # le phare de l'île
    for x in (-7, -2.4, 2.4, 6.6):
        c.put(x, -11.7, 1, CARGO, force=True)
        c.put(x, -9.7, 1, GANTRY, force=True)
    c.section('')
    for i, x in enumerate((-13, -11.5, -7.5, -6, -4.5, -3, -1.5, 1.5, 3, 4.5, 6, 7.5, 11.5, 13)):
        c.put(x, -6.7, 1, STACK if i % 3 else 30)
        c.put(x, -5, 1, (STACK, 8, 30, STACK, 12)[i % 5])
    c.section('')                                     # les bureaux et les hôtels
    for i, x in enumerate((-13, -11, -7.4, -5.6, -3.8, -2, 2, 3.8, 5.6, 7.4, 11, 13)):
        c.put(x, -1.3, 1, (24, 36, 22, 34, 2, 23)[i % 6])
        c.put(x, 1.3, 1, (18, 1, 0, 37, 36, 24)[i % 6])
    c.section('')                                     # les maisons des marins
    for x in (-13, -11.5, -7.5, -6, -4.5, -3, -1.5, 1.5, 3, 4.5, 6, 7.5, 11.5, 13):
        c.put(x, 6.9, 1, c.rnd.choice((5, 13, 6, 28)))
        c.put(x, 9.2, 1, c.rnd.choice((5, 5, 13)))
    for x, z, sh in ((-5, 4, 29), (5, 4, 7), (-16, 0, 31), (16, 0, 32), (12, 4.5, 35), (13.2, 4.5, 35), (-12, 4.5, 4)):
        c.put(x, z, 1, sh)
    c.section('')
    c.trees(45, -17, 17, 2.3, 14)
    c.k = [(x, 24, 0) for x in (-8, -4, 0, 4, 8)] + [(x, 28, 7) for x in (-5, 0, 5)] + [(24, z, 1) for z in (-4, 0, 4)] + \
          [(-24, z, 1) for z in (-4, 0, 4)] + [(-16, -26, 2), (-6, -28, 2), (6, -28, 2), (16, -26, 2), (0, 32, 3), (22, 12, 4),
                                             (-20, 18, 5)]
    return c


def vertical(seed):
    """Haute-Ville : des gratte-ciel en damier, que des passerelles relient (voir sky.c)."""
    c = City(seed)
    for a in (-9, 0, 9):
        c.h(a, -14, 14); c.v(a, -14, 14)
    for sx in (-1, 1):
        for sz in (-1, 1):
            for x in (1.7, 3.9, 6.1):
                for z in (1.7, 3.9, 6.1):
                    c.put(sx * x, sz * z, 1, SKY if (x, z) != (3.9, 3.9) else 29 if sx == sz else BIODOME)
            c.section('')
            c.put(sx * 7.8, sz * 2.8, 0, 1, .6); c.put(sx * 7.8, sz * 5, 0, 0, .6); c.put(sx * 2.8, sz * 7.8, 0, 1, .6)
    for a in (-7, -5, -3, 3, 5, 7):
        for side in (-1, 1):
            c.put(a, side * 10.7, 1, c.rnd.choice((24, 22, 37, 36, 2, 34)))
            c.put(side * 10.7, a, 1, c.rnd.choice((24, 23, 37, 36, 0, 34)))
    c.section('')
    for x, z, sh in ((-11, -11, 1), (11, 11, 1), (11, -11, 14), (-11, 11, 23), (-15.5, 0, 31), (15.5, 0, 32), (0, -15.5, 12),
                     (2, -15.5, 4), (-2, -15.5, 35), (0, 15.5, 7), (-3, 15, 6), (3, 15, 10), (-13, -12, 36), (13, 12, 36)):
        c.put(x, z, 1, sh)
    c.section('')
    c.trees(45, -17, 17, -17, 17)
    c.k = [(x, 26, 0) for x in (-8, -4, 0, 4, 8)] + [(x, -26, 7) for x in (-6, -2, 2, 6)] + [(26, z, 1) for z in (-6, 0, 6)] + \
          [(-26, z, 1) for z in (-6, 0, 6)] + [(-20, -24, 2), (20, -24, 2), (-20, 24, 2), (20, 24, 2), (24, 14, 4),
                                             (-24, -14, 4), (0, 30, 3), (17, 20, 5), (-17, -20, 5), (26, 26, 8)]
    return c


DOMES = ((-6, -6), (6, -6), (-6, 6), (6, 6), (0, -13), (0, 13))     # places[] de sea.c


def abyss(seed):
    """Abyssia : au fond de la mer, six quartiers sous des dômes (voir sea.c)."""
    c = City(seed)
    c.h(0, -13, 13); c.v(0, -14.5, 14.5); c.h(-6, -8, 8); c.h(6, -8, 8); c.v(-6, -8, 8); c.v(6, -8, 8)
    themes = ((SPIRE, 22, 24, 37, 36, 23), (5, 13, 6, 5, 28, 10), (24, 1, 34, 22, 36, 2), (BIODOME, 0, 18, 34, 29, 5),
              (NEON, 37, SPIRE, 24, 1, 23), (12, 30, 35, 8, 4, 12))
    for (dx, dz), shapes in zip(DOMES, themes):
        n = 0
        for x, z in ((-.9, -.9), (.9, -.9), (-.9, .9), (.9, .9), (-1.9, -.8), (1.9, -.8), (-1.9, .8), (1.9, .8), (-.8, -1.9),
                     (.8, -1.9), (-.8, 1.9), (.8, 1.9)):
            c.put(dx + x, dz + z, 1, shapes[n % len(shapes)]); n += 1
        c.section('')
    # hors des dômes : des stations, des serres, des réservoirs et des épaves
    for x, z, sh in ((-11.5, -1.6, STATION), (-11.5, 1.6, STATION), (11.5, -1.6, STATION), (11.5, 1.6, STATION), (-3, -1.6, BIODOME),
                     (3, 1.6, BIODOME), (-13.5, -1.5, 35), (-13.5, 1.5, 35), (13.5, -1.5, 35), (13.5, 1.5, 35), (-11, -11, CARGO),
                     (11, 11, CARGO), (10.5, -11, 11), (-10.5, 11, 25), (-15.5, 0, 31), (15.5, 0, 32), (-12.5, -6, IGLOO),
                     (-12.5, 6, IGLOO), (12.5, -6, IGLOO), (12.5, 6, IGLOO), (5.5, -13, STATION), (-5.5, -13, STATION),
                     (5.5, 13, STATION), (-5.5, 13, STATION), (-8, -13, TEMPLE), (8, 13, TEMPLE), (3, -1.7, 9), (-3, 1.7, 9)):
        c.put(x, z, 1, sh)
    c.section('')
    for x, z in ((-16, -9), (16, 9), (15, -11), (-15, 11)):
        c.put(x, z, 3, 13)
    for _ in range(150):                              # les algues et les coraux
        x, z = c.rnd.uniform(-18, 18), c.rnd.uniform(-18, 18)
        if all(math.hypot(x - a, z - b) > 3.5 for a, b in DOMES):
            c.put(x, z, 0, c.rnd.randint(0, 1), .6)
    c.k = [(x, 24, 0) for x in (-8, -4, 0, 4, 8)] + [(x, -26, 7) for x in (-6, 0, 6)] + [(24, z, 1) for z in (-5, 0, 5)] + \
          [(-24, z, 1) for z in (-5, 0, 5)] + [(-18, -24, 2), (18, -24, 2), (-18, 24, 2), (18, 24, 2), (0, 28, 3), (24, 14, 4),
                                             (20, 20, 5)]
    return c


FLOORS = {1: (-2, -1, 0, 0, 1, 2, 3, 5), 22: (-1, 0, 0, 1, 1, 2, 3, 4), 23: (-1, 0, 0, 1, 1, 2, 3, 4),
          24: (-1, 0, 0, 1, 1, 2, 3, 4), 34: (0, 0, 0, 0, 0, 1, 1, 1), 36: (-1, 0, 0, 0, 0, 1, 1, 2),
          37: (-1, 0, 0, 0, 1, 1, 2, 3), NEON: (-1, 0, 0, 0, 1, 1, 2, 3)}


def floors(shape, x, z):
    """Les étages en plus d'un immeuble à cette place : le même calcul que chooseFloors() (floors.c)."""
    n = (math.floor(10 * x + .5) * 7919 + math.floor(10 * z + .5) * 104729 + 31) & 0xffffffff
    n = ((n ^ (n >> 7)) * 2654435761) & 0xffffffff
    return FLOORS[shape][(n >> 16) % 8]


def mega(seed):
    """Megalopolis : toutes les formes de bâtiments, de toutes les hauteurs, et toutes les infrastructures."""
    c = City(seed)
    for a in (-8, 0, 8):
        c.h(a, -14, 14)
    for a in (-9, 0, 9):
        c.v(a, -8, 10)
    c.grey(-10, 10, -10.5, -8.5)                      # les quais et la mer de harbour() : tide.c ajoute la rive
    for i in range(31):
        for j in range(7):
            x, z = round(-9 + .6 * i, 2), round(-17 + .6 * j, 2)
            if not (-6.1 < x < -4.7 and z > -16):
                c.put(x, z, 2, 0, force=True)
    c.section('')
    c.put(-5.4, -15, 1, 14, .3)
    for x in (-7, -2.4, 2.4, 6.6):
        c.put(x, -11.7, 1, CARGO, force=True)
        c.put(x, -9.7, 1, GANTRY, force=True)
    c.section('')
    X = (-13.4, -11.9, -10.3, -7.8, -6.4, -4.8, -3.2, -1.6, 1.6, 3.2, 4.8, 6.4, 7.8, 10.3, 11.9, 13.4)
    # aux places marquées T, chaque sorte d'immeuble avec chacune de ses hauteurs (floors.c)
    T, wanted = None, {(sh, f) for sh, choice in FLOORS.items() for f in choice}

    def tower(x, z):
        """L'immeuble et sa place, décalée un peu pour obtenir d'abord les hauteurs les plus rares."""
        here = [(FLOORS[sh].count(floors(sh, x + dx, z)), c.rnd.random(), sh, x + dx) for sh in FLOORS for dx in (0, -.1, .1)]
        sh, x = min([p for p in here if (p[2], floors(p[2], p[3], z)) in wanted] or here[c.rnd.randrange(len(here)):])[2:]
        wanted.discard((sh, floors(sh, x, z)))
        return x, z, 1, sh

    rows = {
        -6.7: (STACK, 30, 12, STACK, 8, STACK, 30, STACK, STACK, 12, STACK, 8, STACK, 11, 12, 4),
        -5.1: (35, 11, 30, 10, T, T, 2, 18, 0, T, T, 10, 30, 12, 35, 4),
        -3.3: (T,) * 16,
        -1.5: (T,) * 16,
        1.5: (T, T, T, T, T, T, T, T, SKY, 0, SKY, 2, SKY, T, T, T),
        3.6: (6, 28, 7, 0, 0, 0, 0, 0, SKY, 29, SKY, 18, SKY, SPIRE, BIODOME, SPIRE),
        5.4: (5, 13, 5, 0, 0, 0, 0, 0, T, T, 25, T, T, T, TEMPLE, T),
        6.9: (5, 5, 13, 9, 5, 13, 28, 6, 10, 5, 13, 5, 9, HUT, HUT, ADOBE),
        9.3: (STILTS, HUT, ADOBE, 5, 13, 5, 13, 5, 13, 5, 13, 5, 13, IGLOO, IGLOO, STATION)}
    for z, shapes in rows.items():
        for x, sh in zip(X, shapes):
            if z in (3.6, 5.4) and -9 < x < 0:
                continue                              # le parc
            c.put(*tower(x, z) if sh is T else (x, z, 1, sh))
        c.section('')
    c.lake(-6.4, 3, 9, 4, skip=(4,)); c.grey(-4, -4, 3, 5)      # l'étang et son pont
    c.put(-4, 3.9, 1, 39, force=True)
    for i, h in enumerate((19, 20, 21)):              # l'hôtel de ville
        c.put(-7.9, 3 + .6 * i, 1, h, force=True)
    c.section('')                                     # à l'est, les loisirs
    for x, z, sh in ((16.6, -7, PYRAMID), (16.6, -3.6, WHEEL), (16.6, -.6, TENT), (16.6, 1.6, CAROUSEL), (15, 3.4, 26), (16.6, 3.4, 27),
                     (15, -5.2, 15), (15, -4.45, 16), (15, -3.7, 17), (-15.6, 1.4, 31), (-15.6, 3.4, 32), (-15.6, 5, 4)):
        c.put(x, z, 1, sh)
    c.section('')
    for x in range(-14, 15, 4):
        c.put(x, 10.4, 1, 3)                          # la ligne électrique
    c.trees(12, -8.5, -.8, 2.4, 6)
    missing = {*range(33), *range(34, 38), 39, *range(42, 49), *range(52, 58), *range(63, 67)} - {t[3] for t in c.t if t and t[2] == 1}
    assert not missing and not wanted, f'il manque les formes {missing} et les hauteurs {wanted}'
    c.k = [(x, 26, 0) for x in (-8, -4, 0, 4, 8)] + [(x, -28, 2) for x in (-6, 6)] + [(26, z, 1) for z in (-6, 0, 6)] + \
          [(-26, z, 1) for z in (-6, 0, 6)] + [(x, 30, 7) for x in (-6, 0, 6)] + [(-20, 24, 2), (20, 24, 2), (24, 14, 4), (-24, -14, 4),
                                             (0, 32, 3), (20, 20, 5), (-17, 20, 5), (26, 26, 8)]
    return c


def random_city(seed):
    """Un damier irrégulier, avec un thème tiré au sort pour chaque quartier."""
    c = City(seed)
    r = c.rnd

    def streets():
        lines = [0]
        for sign in (-1, 1):
            at = 0
            for _ in range(r.randint(1, 2)):
                at += sign * r.choice((6, 7, 8))
                lines.append(at)
        return sorted(lines)

    xs, zs = streets(), streets()
    for x in xs:
        c.v(x, zs[0], zs[-1])
    for z in zs:
        c.h(z, xs[0], xs[-1])

    themes = {
        'tours': (1, 22, 23, 24, 37), 'bureaux': (0, 2, 18, 34, 36, 25), 'maisons': (5, 5, 13),
        'usines': (4, 11, 12, 30, 8, 9, 35), 'commerces': (6, 7, 10, 28, 29, 34)}
    names = ['tours', 'bureaux', 'maisons', 'usines', 'commerces', 'parc']
    for x0, x1 in zip(xs, xs[1:]):
        for z0, z1 in zip(zs, zs[1:]):
            c.section('')
            theme = r.choice(names)
            if theme == 'parc':
                c.lake(x0 + 2.1, z0 + 2.1, r.randint(3, 5), r.randint(3, 5))
                c.trees(25, x0 + .8, x1 - .8, z0 + .8, z1 - .8)
                continue
            for i in range(int((x1 - x0) / 2)):
                for j in range(int((z1 - z0) / 2)):
                    if r.random() < .85 and math.hypot(x0 + 1 + 2 * i, z0 + 1 + 2 * j) >= 1.6:
                        c.put(x0 + 1 + 2 * i, z0 + 1 + 2 * j, 1, r.choice(themes[theme]))
            c.trees(6, x0 + .8, x1 - .8, z0 + .8, z1 - .8)

    c.section('')
    west, east, north, south = xs[0], xs[-1], zs[0], zs[-1]
    for x in range(west, east + 1, 4):
        c.put(x, south + 2.5, 1, 3)             # ligne électrique
    c.put(west - 3, 0, 1, 31)                   # batterie de masers
    c.put(east + 3, 0, 1, 32)                   # hélistation
    c.put(west - 4, north - 3, 3, 13)
    c.put(east + 4, south + 5, 3, 13)
    c.trees(40, west - 5, east + 5, north - 6, north - 1)
    c.trees(20, west - 5, east + 5, south + 4, south + 8)

    for _ in range(r.randint(8, 16)):
        c.k.append((r.randint(-15, 15), r.choice((-1, 1)) * r.randint(24, 32), r.choice((0, 0, 0, 7, 1, 2))))
    return c


CITIES = {'port': (port, 3), 'metropolis': (metropolis, 4), 'volcano': (volcano, 5), 'polar': (polar, 6),
          'future': (future, 7), 'lagoon': (lagoon, 8),
          'desert': (desert, 9), 'funfair': (funfair, 10), 'harbour': (harbour, 11), 'vertical': (vertical, 12),
          'abyss': (abyss, 13), 'mega': (mega, 14), 'random': (random_city, None)}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('city', choices=CITIES)
    parser.add_argument('--number', type=int, required=True, help='numéro de la ville, la première étant 0')
    parser.add_argument('--seed', type=int, help='tirage au sort : le même nombre redonne la même ville')
    parser.add_argument('--output', default=DATA, help='dossier des fichiers (par défaut celui du jeu)')
    parser.add_argument('--force', action='store_true', help='remplace une ville existante')
    args = parser.parse_args()

    if os.path.exists(f'{args.output}/tree{args.number:02}.data') and not args.force:
        raise SystemExit(f'La ville {args.number:02} existe déjà : ajoutez --force pour la remplacer.')

    build, seed = CITIES[args.city]
    if args.seed is not None:
        seed = args.seed
    elif seed is None:
        seed = random.randrange(10000)
        print(f'Tirage : --seed {seed}')
    build(seed).write(args.output, args.number)


if __name__ == '__main__':
    main()
