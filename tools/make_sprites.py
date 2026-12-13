#!/usr/bin/env python3
"""Draw the Lilu cats and write assets/ and src/sprites.h.

Art is made of letters: each cat has a palette that maps a letter to a colour, "." keeps what is
already there and "_" erases. Edit the grids below, then run `make sprites`.
"""

from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SIZE = 24
EFFECT_SIZE = 8
ICON_SIZE = 12
TRANSPARENT = 0xF81F  # magenta
IDLE_FRAME_MS = 400


class Grid:
    def __init__(self, size=SIZE):
        self.size = size
        self.rows = [["."] * size for _ in range(size)]

    def put(self, row, col, text):
        for i, ch in enumerate(text):
            if ch != "." and 0 <= row < self.size and 0 <= col + i < self.size:
                self.rows[row][col + i] = "." if ch == "_" else ch

    def put_rows(self, parts):
        for part in parts:
            self.put(*part)

    def mirrored(self, row, col, rows):
        """Draw rows that are the left half of a symmetric shape."""
        for i, half in enumerate(rows):
            self.put(row + i, col, half + half[::-1])


# Every draw function takes the same pose:
#   dy, dx - head offset, eyes - open/shut/happy, mouth - open mouth, tail / ear - idle movement


# The mood faces of each cat. Each eye style is (row, left half) pairs drawn mirrored from "col";
# "tear", "tongue" and "hiss" are (row, col, text) put as they are. Rows and cols move with the head.
FACES = {
    "ginger": {
        "col": 1,
        "sad": [(6, "....kk.."), (7, "..kk...."), (8, "...kk..."), (9, "...kk...")],
        "angry": [(6, "..kk...."), (7, "....kk.."), (8, "...kk..."), (9, "...kk...")],
        "half": [(8, "..kkkk.."), (9, "...kk...")],
        "x": [(7, "..k.k..."), (8, "...k...."), (9, "..k.k...")],
        "tear": [(10, "...t...."), (11, "...t....")],
        "tongue": [(12, 9, "pp"), (13, 9, "p")],
        "hiss": [(11, 7, "kwwk"), (12, 8, "kk")],
    },
    "lilac": {
        "col": 2,
        "sad": [(6, "......kk.."), (7, "....kk...."), (9, "....kkkk.."), (10, ".....kk...")],
        "angry": [(7, "....kk...."), (8, "......kk.."), (9, "....kkkk.."), (10, ".....kk...")],
        "half": [(9, "...kkkkk.."), (10, "....kkk...")],
        "x": [(8, "....k.k..."), (9, ".....k...."), (10, "....k.k...")],
        "tear": [(11, ".....t...."), (12, ".....t....")],
        "tongue": [(14, 12, "p"), (15, 12, "p")],
        "hiss": [(13, 10, "kwwk"), (14, 10, "kkkk")],
    },
    "calico": {
        "col": 1,
        "sad": [(8, "....kk."), (9, "..kk..."), (10, "...kk.."), (11, "...kk..")],
        "angry": [(8, "..kk..."), (9, "....kk."), (10, "...kk.."), (11, "...kk..")],
        "half": [(10, "..kkk.."), (11, "...k...")],
        "x": [(9, "..k.k.."), (10, "...k..."), (11, "..k.k..")],
        "tear": [(12, "...t..."), (13, "...t...")],
        "tongue": [(14, 8, "p"), (15, 8, "p")],
        "hiss": [(14, 6, "kwwk"), (15, 7, "kk")],
    },
    "tuxedo": {
        "col": 1,
        "sad": [(5, "....ww."), (6, "..ww..."), (7, "..eee.."), (8, "..eke..")],
        "angry": [(5, "..ww..."), (6, "....ww."), (7, "..eee.."), (8, "..eke..")],
        "half": [(7, "..ooo.."), (8, "..eke..")],
        "x": [(6, "..k.k.."), (7, "...k..."), (8, "..k.k..")],
        "tear": [(9, "...t..."), (10, "...t...")],
        "tongue": [(12, 8, "p")],
        "hiss": [(11, 6, "kppk")],
    },
    "kitten": {
        "col": 4,
        "sad": [(4, "....k..."), (5, "..kk...."), (6, "...k....")],
        "angry": [(4, "..k....."), (5, "...kk..."), (6, "...k....")],
        "half": [(5, "..kkk..."), (6, "...k....")],
        "x": [(4, "..k.k..."), (5, "...k...."), (6, "..k.k...")],
        "tear": [(7, "...t...."), (8, "...t....")],
        "tongue": [(8, 11, "pp")],
        "hiss": [(8, 11, "kk")],
    },
}


def draw_face(g, face, dy, dx, eyes, tongue=False, tear=False, hiss=False):
    col = face["col"] + dx
    for row, half in face.get(eyes, []):
        g.mirrored(row + dy, col, [half])
    if tear:
        for row, half in face["tear"]:
            g.mirrored(row + dy, col, [half])
    for flag, name in ((tongue, "tongue"), (hiss, "hiss")):
        if flag:
            for row, c, text in face[name]:
                g.put(row + dy, c + dx, text)


def draw_ginger(g, dy=0, dx=0, eyes="open", mouth=False, tail=False, ear=False, **face):
    if tail:
        g.put_rows([(12, 21, "oo"), (13, 20, "owwo"), (14, 20, "owfo"), (15, 19, "offo"), (16, 19, "osso"),
                    (17, 18, "offo"), (18, 17, "offo"), (19, 16, "offfo"), (20, 16, "oooo")])
    else:
        g.put_rows([(12, 18, "oo"), (13, 17, "owwo"), (14, 18, "owfo"), (15, 19, "offo"), (16, 19, "osso"),
                    (17, 19, "offo"), (18, 17, "offfo"), (19, 16, "offfo"), (20, 16, "oooo")])
    g.mirrored(12, 1, ["..offfww", "..offfww", "..offfww", ".osfffww", ".offfffw", ".ossffff", ".offffff",
                       ".offofff", ".offowwo", "..oooooo"])
    g.mirrored(1 + dy, 1, [".oo.....", ".ofo....", ".opfo...", ".oppfooo", "offfffsf", "offfffsf", "offfffff",
                           "offfffff", "offfffff", "ossfffwp", "offfffww", "ossfffww", ".offffww", "..oooooo"])
    if eyes == "open":
        g.mirrored(7 + dy, 1, ["...kk...", "...kk...", "...kk..."])
        g.put(7 + dy, 4, "w")
        g.put(7 + dy, 12, "w")
    elif eyes == "happy":
        g.mirrored(8 + dy, 1, ["...kk...", "..k..k.."])
    elif eyes == "shut":
        g.mirrored(9 + dy, 1, ["...kk..."])
    g.put(11 + dy, 7, "k..k")
    if mouth:
        g.put(11 + dy, 8, "kk")
        g.put(12 + dy, 8, "pp")
    draw_face(g, FACES["ginger"], dy, 0, eyes, **face)


def draw_lilac(g, dy=0, dx=0, eyes="open", mouth=False, tail=False, ear=False, **face):
    g.put_rows([(17, 20, "oo"), (18, 18, "offo"), (19, 18, "ffo"), (20, 18, "oo")])
    g.mirrored(15, 2, ["....offfww", "....offfww", "....offfww", "....offfww", "....offoff", "....owwoff",
                       ".....ooooo"])
    g.mirrored(1 + dy, 2 + dx, [".oo.......", ".ofoo.....", ".opffo....", ".oppffoooo", ".opfffffff", "offfffffff",
                                "offfffffff", "offfffffff", "offfffffff", "offfffffff", "offfffffff", "offppffffp",
                                "offfffffff", ".offffffff", "..osssssss", "...ooooooo"])
    if eyes == "open":
        g.mirrored(8 + dy, 2 + dx, [".....kk...", "....kkkk..", "....kkkk..", ".....kk..."])
        for col in (6, 14):
            g.put(9 + dy, col + dx, "ww")
            g.put(10 + dy, col + dx, "w")
    elif eyes == "happy":
        g.mirrored(9 + dy, 2 + dx, [".....kk...", "....k..k.."])
    elif eyes == "shut":
        g.mirrored(10 + dy, 2 + dx, ["....k..k..", ".....kk..."])
    g.put(13 + dy, 10 + dx, "kkkk" if mouth else "kffk")
    g.put(14 + dy, 10 + dx, "kppk" if mouth else ".kk.")
    draw_face(g, FACES["lilac"], dy, dx, eyes, **face)


def draw_calico(g, dy=0, dx=0, eyes="open", mouth=False, tail=False, ear=False, **face):
    g.put_rows([(9, 11, "oooooooo"), (10, 10, "offaaaaaoo"), (11, 9, "offfaaaaaaafo"), (12, 8, "offffffaaaafffo"),
                (13, 8, "fffffffffaafffo"), (14, 8, "ffffffffffffffso"), (15, 8, "fffffffffffffsso"),
                (16, 6, "ffffffffffffffssso"), (17, 4, "offfffffffffffffssso"), (18, 3, "offfffffffooooooooooo"),
                (19, 3, "offfffffoaaaaaaaaaaao"), (20, 4, "oooooooooooooooooooo")])
    g.mirrored(5 + dy, 1, [".o.....", "ofo....", "opfoooo", "offffff", "offffff", "offffff", "offffff", "offffff",
                           "offfffp", "offfffk", ".offfff", "..ooooo"])
    g.put_rows([(6 + dy, 13, "a"), (7 + dy, 12, "ap"), (8 + dy, 10, "aaaa"), (9 + dy, 10, "aaaa"), (10 + dy, 11, "aaa"),
                (6 + dy, 2, "s"), (7 + dy, 3, "s"), (8 + dy, 2, "sss"), (9 + dy, 2, "ss")])
    if ear:
        g.put_rows([(5, 13, "_"), (6, 12, "___"), (7, 12, "aao")])
    if eyes == "open":
        g.mirrored(10 + dy, 1, ["...kk..", "...kk.."])
    elif eyes == "happy":
        g.mirrored(10 + dy, 1, ["...kk..", "..k..k."])
    elif eyes == "shut":
        g.mirrored(11 + dy, 1, ["..kkk.."])
    if mouth:
        g.put(14 + dy, 6, "kkkk")
        g.put(15 + dy, 7, "pp")
    draw_face(g, FACES["calico"], dy, 0, eyes, **face)


def draw_tuxedo(g, dy=0, dx=0, eyes="open", mouth=False, tail=False, ear=False, **face):
    if tail:
        g.put_rows([(1, 17, "ooo"), (2, 16, "owwfo"), (3, 17, "oofo")])
    else:
        g.put_rows([(1, 20, "ooo"), (2, 19, "ofwwo"), (3, 18, "offoo")])
    g.put_rows([(row, 18, "offo") for row in range(4, 10)])
    g.put_rows([(10, 12, "oooooofffo"), (11, 8, "fffffffffffffo"), (12, 7, "ffffffffffffffo"),
                (13, 5, "owwffffffffffffo"), (14, 5, "owwwfffffffffffo"), (15, 5, "owwwfffffffffffo"),
                (16, 5, "offwffffffffffo"), (17, 5, "offoffoooooffoffo"), (18, 5, "offoffo...offoffo"),
                (19, 5, "offoffo...offoffo"), (20, 5, "owwowwo...owwowwo"), (21, 5, "ooooooo...ooooooo")])
    g.mirrored(2 + dy, 1, [".o.....", "ofo....", "opfoooo", "offffff", "offffff", "offffff", "offffff", "offfffw",
                           "offffwp", "offwwww", ".offwww", "..ooooo"])
    if eyes == "open":
        g.mirrored(7 + dy, 1, ["..eee..", "..eke.."])
    elif eyes == "happy":
        g.mirrored(7 + dy, 1, ["...e...", "..e.e.."])
    elif eyes == "shut":
        g.mirrored(8 + dy, 1, ["..ooo.."])
    if mouth:
        g.put(11 + dy, 7, "kk")
        g.put(12 + dy, 7, "pp")
    draw_face(g, FACES["tuxedo"], dy, 0, eyes, **face)


def draw_kitten(g, dy=0, dx=0, eyes="open", mouth=False, tail=False, ear=False, **face):
    g.mirrored(9, 4, ["..oooooo", "..offfww", "..offfww", "..offfff", "..owwoff", "...ooooo"])
    g.mirrored(dy, 4, [".o......", "ofo.....", "opfooooo", "offfffff", "offfffff", "offfffff", "offfffff", "offffffp",
                       ".offffww", "..oooooo"])
    if eyes == "open":
        g.mirrored(5 + dy, 4, ["...k....", "...k...."])
    elif eyes == "happy":
        g.mirrored(5 + dy, 4, ["...k....", "..k.k..."])
    elif eyes == "shut":
        g.mirrored(6 + dy, 4, ["..kkk..."])
    if mouth:
        g.put(8 + dy, 11, "oo")
    draw_face(g, FACES["kitten"], dy, 0, eyes, **face)


def draw_egg(g):
    g.mirrored(0, 4, [".....ooo", "....offf", "...offff", "..offfff", "..offfff", ".offffff", ".offffff", "offfffff",
                      "offfffff", "offfffff", "offfffff", ".offffff", ".offffff", "..offfff", "...offff", "....oooo"])
    g.put_rows([(2, 12, "ss"), (3, 12, "sss"), (6, 7, "sss"), (7, 7, "sss"), (8, 8, "s"), (8, 15, "ss"),
                (9, 14, "sss"), (12, 9, "sss"), (13, 10, "ss")])


KITTEN_IDLE = [{}, {"dy": 1}, {"dy": 1}, {}, {"eyes": "shut"}, {}]

# "young" replaces palette colours for the egg and the kitten.
CATS = [
    {
        "name": "ginger",
        "draw": draw_ginger,
        "palette": {"o": "7a3b10", "f": "ffa02e", "s": "c8641a", "w": "fff0d0", "k": "201008", "p": "ec86ab", "t": "50c8e6"},
        "idle": [{}, {"dy": 1}, {"dy": 1, "tail": True}, {"tail": True}, {"eyes": "shut"}, {}],
    },
    {
        "name": "lilac",
        "draw": draw_lilac,
        "palette": {"o": "3a3aa0", "f": "a8a0ff", "s": "8080ff", "w": "ffffff", "k": "10103c", "p": "ff8fc0", "t": "50c8e6"},
        "idle": [{}, {"dy": 1}, {"dy": 1}, {}, {"dx": 1}, {"dx": 1, "eyes": "shut"}],
    },
    {
        "name": "calico",
        "draw": draw_calico,
        "palette": {"o": "7c6450", "f": "fff4e0", "s": "8a4a24", "a": "ff9a30", "k": "201008", "p": "ec86ab", "t": "50c8e6",
                    "w": "ffffff"},
        "young": {"s": "ff9a30", "w": "ffffff"},
        "idle": [{}, {"dy": 1}, {"dy": 1}, {"ear": True}, {}, {"eyes": "shut"}],
    },
    {
        "name": "tuxedo",
        "draw": draw_tuxedo,
        "palette": {"o": "8890b8", "f": "343850", "s": "50567a", "w": "ffffff", "e": "78e060", "k": "08080c",
                    "p": "ec86ab", "t": "50c8e6"},
        "young": {"k": "78e060"},
        "idle": [{}, {"dy": 1}, {"dy": 1, "tail": True}, {"tail": True}, {"tail": True, "eyes": "shut"}, {}],
    },
]

# Same poses for every cat. The order and lengths must match ANIMATIONS in src/Pet.h.
ACTIONS = {
    "happy": [{"eyes": "happy"}, {"eyes": "happy", "dy": 1}],
    "eat": [{"mouth": True, "dy": 1}, {"eyes": "happy", "dy": 1}],
    "meow": [{"mouth": True}, {}],
    "sleep": [{"eyes": "shut", "dy": 1}, {"eyes": "shut", "dy": 2}],
    "jump": [{"dy": 2}, {"tail": True}, {"tail": True}, {"tail": True}, {"dy": 1}],
    "sick": [{"eyes": "shut", "dy": 2}, {"dy": 2}],
    "hungry": [{"tongue": True}, {"dy": 1}],
    "angry": [{"eyes": "angry"}, {"eyes": "angry", "hiss": True, "tail": True}],
    "sad": [{"eyes": "sad", "dy": 1}, {"eyes": "sad", "dy": 2, "tear": True}],
    "playful": [{"dy": 2}, {"eyes": "happy", "tail": True}],
    "sleepy": [{"eyes": "half", "dy": 1}, {"eyes": "shut", "mouth": True, "dy": 1}],
    "dead": [{"eyes": "x", "ghost": True}, {"eyes": "x", "ghost": True}],
}

MOODS = ["hungry", "angry", "sad", "playful", "sleepy", "dead"]
BEFORE_MOODS = [name for name in ACTIONS if name not in MOODS]

# Every colour letter of every cat, turned pale for the ghost.
GHOST_PALETTE = {"o": "8890c0", "f": "e8f0ff", "s": "c8d4f0", "a": "c8d4f0", "w": "ffffff", "k": "404060",
                 "p": "c8d4f0", "e": "404060", "t": "c8d4f0"}

ICON_PALETTE = {"v": "1c7a3a", "u": "0e4a22", "h": "c8964a", "j": "8a6030", "t": "e8d8b0", "q": "303048",
                "r": "ff5078", "w": "ffffff", "b": "50c8e6", "d": "2878dc", "y": "ffdc3c", "z": "8080ff", "k": "101018",
                "g": "5adc8c", "n": "a0642a", "m": "784614", "x": "3c3c50", "c": "78788c"}
EFFECTS = {
    "heart": ["........", ".rr..rr.", "rwrrrrrr", "rrrrrrrr", ".rrrrrr.", "..rrrr..", "...rr...", "........"],
    "fish_0": ["........", "..ddd..d", ".dbbbddd", "dbkbbbbd", "dbbbbbbd", ".dbbbddd", "..ddd..d", "........"],
    "fish_1": ["........", "..dd....", ".dbbw.w.", "dbkbw.w.", "dbbbwwww", ".dbbw.w.", "..dd....", "........"],
    "fish_2": ["........", "..w.....", ".ww.w.w.", "wkw.w.w.", "wwwwwwww", ".ww.w.w.", "..w.....", "........"],
    "note": ["...yyyyy", "...yyyyy", "...y...y", "...y...y", "...y...y", ".yyy.yyy", ".yyy.yyy", "........"],
    "sleep": ["....zzzz", "......z.", ".....z..", "....zzzz", "zzz.....", ".z......", "zzz.....", "........"],
    "skull": [".wwwwww.", "wwwwwwww", "wkkwwkkw", "wkkwwkkw", "wwwkkwww", ".wwwwww.", ".w.ww.w.", "........"],
    "cloud": ["...ccc..", "..ccccc.", "cccccccc", "cccccccc", "........", ".d..d..d", "d..d..d.", "........"],
    "mess": ["........", "...nn...", "...nnn..", "..nnnn..", ".nwnnwn.", ".nnnnnn.", "nnnnnnnn", "mmmmmmmm"],
    "no_heart": ["........", ".xx..xx.", "xxxxxxxx", "xxxxxxxx", ".xxxxxx.", "..xxxx..", "...xx...", "........"],
    "bowl": ["........", "........", "........", "........", "dddddddd", ".dbbbbd.", "..dddd..", "........"],
    "ball": ["..rrrr..", ".rwrrrr.", "rrrwrrrr", "rrrrwrrr", "rwrrrwrr", ".rrrrwr.", "..rrrr.w", ".......w"],
    "anger": ["rr....rr", "r.r..r.r", "..r..r..", "........", "........", "..r..r..", "r.r..r.r", "rr....rr"],
    "grave": ["..cccc..", ".cccxcc.", ".ccxxxc.", ".cccxcc.", ".cccxcc.", ".cccccc.", ".cccccc.", "gggggggg"],
}

# The order must match enum class Care in src/Life.h.
ICONS = {
    "food": ["............", "............", "...dddd....d", "..dbbbbd..dd", ".dbbbbbbddbd", "dbkbbbbbbbbd",
             "dbbbbbbbbbbd", ".dbbbbbbddbd", "..dbbbbd..dd", "...dddd....d", "............", "............"],
    "play": ["....rrrr....", "..rrrrrwwr..", ".rrrrrrrwwr.", ".rrrrrrrrwr.", "rrrrrrrrrrrr", "wwwwwwwwwwww",
             "wwwwwwwwwwww", "rrrrrrrrrrrr", ".rrrrrrrrrr.", ".rrrrrrrrrr.", "..rrrrrrrr..", "....rrrr...."],
    "clean": [".........nn.", "........nn..", ".......nn...", "......nn....", ".....nn.....", "...yyn......",
              "..yyyyy.....", ".yyyyyy.....", "yyyyyyy.....", "yyyyyy......", "y.yyy.......", "..y........."],
    "sleep": ["....zzzz....", "..zzzz......", ".zzzz.......", ".zzz........", "zzzz........", "zzzz........",
              "zzzz........", "zzzzz......z", ".zzzzz...zz.", ".zzzzzzzzzz.", "..zzzzzzzz..", "....zzzz...."],
    "heal": ["............", ".......rrrr.", "......rrrrrr", ".....rrrrwrr", "....rrrrrrrr", "...wwrrrrrr.",
             "..wwwwrrrr..", ".wwwwwwrr...", "wwwwwwww....", "wwwwwww.....", ".wwwww......", "............"],
    "stats": ["............", ".........gg.", ".........gg.", ".........gg.", ".....yy..gg.", ".....yy..gg.",
              ".....yy..gg.", ".rr..yy..gg.", ".rr..yy..gg.", ".rr..yy..gg.", ".rr..yy..gg.", "............"],
}


# Things in the runner game, drawn at the bottom left of a 12x12 grid. The order must match RunnerGame::Kind
# in src/RunnerGame.h, without NOTHING and FISH (the fish is an effect), then the sky's cloud.
OBJECTS = {
    "cucumber": ["............"] * 5 + ["...vvvvvv...", "..vggggggvv.", ".vgugggguggv", "vgggggugggg v".replace(" ", ""),
                                       "vguggggggguv", ".vggggugggg.", "..vvvvvvvv.."],
    "box": ["............"] * 3 + ["jjjjjjjjjj..", "jhhhhtthhj..", "jhhhhtthhj..", "jjjjjjjjjj..", "jhhhhhhhhj..",
                                  "jhhhhhhhhj..", "jhhhhhhhhj..", "jhhhhhhhhj..", "jjjjjjjjjj.."],
    "crow_up": ["............"] * 6 + ["..q.........", "..qq........", "qqqqqqqyy...", ".qqwqqq.....",
                                     ".qqqqq......", "............"],
    "crow_down": ["............"] * 6 + ["............", "............", "qqqqqqqyy...", ".qqwqqq.....",
                                       "..qqq.......", ".qq........."],
    "cloud": ["............"] * 7 + ["....xxx.....", "..xxxxxxx...", ".xxxxxxxxxx.", "xxxxxxxxxxxx", "............"],
}

# Achievement icons, 12x12. The order must match enum class Achievement in src/Achievements.h.
ACHIEVEMENT_PALETTE = {**ICON_PALETTE, "o": "ffa02e", "p": "ec86ab", "e": "fff0d0", "l": "b48cf0", "a": "8890c0"}
ACHIEVEMENTS = {
    "hatched": ["...o....o...", "..oo....oo..", "..oooooooo..", "..okooooko..", "..ooooppoo..", ".enenenenene",
                ".eeeeeeeeee.", ".eeeeeeeeee.", ".eeeeeeeeee.", "..eeeeeeee..", "...eeeeee...", "............"],
    "grown": [".o........o.", ".oo......oo.", ".opo....opo.", ".oooooooooo.", "oooooooooooo", "ookkooookkoo",
              "ookkooookkoo", "oooooppooooo", "oooowwwwoooo", ".oooooooooo.", "..oooooooo..", "............"],
    "collector": ["o...o.l...l.", "ooooo.lllll.", "okoko.lklkl.", "ooooo.lllll.", ".ooo...lll..", "............",
                  "w...w.x...x.", "wwwww.xxxxx.", "wkwkw.xyxyx.", "wwwww.xxxxx.", ".www...xxx..", "............"],
    "day": [".....y......", ".y...y...y..", "..y.....y...", "....yyy.....", "...yyyyy....", "yy.yyyyy.yy.",
            "...yyyyy....", "....yyy.....", "..y.....y...", ".y...y...y..", ".....y......", "............"],
    "week": ["...x....x...", "..rxrrrrxrr.", "..rrrrrrrrr.", "..wwwwwwwww.", "..wkkkkkkww.", "..wwwwwwkww.",
             "..wwwwwkwww.", "..wwwwkwwww.", "..wwwkwwwww.", "..wwwkwwwww.", "..wwwwwwwww.", "............"],
    "winner": ["............", "............", "............", "y....y....y.", "yy..yyy..yy.", "yyy.yyy.yyy.",
               "yyyyyyyyyyy.", "yryyybyyyry.", "yyyyyyyyyyy.", ".yyyyyyyyy..", "............", "............"],
    "runner": ["............", "............", "............", "............", "....rr......", "c...rrr.....",
               "....rwrr....", "cc..rwrrr...", "...rrrrrrrr.", "c.rrrrrrrrrr", "..wwwwwwwwww", "............"],
    "champion": ["..yyyyyyyy..", "yyyyyyyyyyyy", "y.yyyyyyyy.y", "y.yyywyyyy.y", ".yyyywyyyyy.", "..yyyyyyyy..",
                 "...yyyyyy...", ".....yy.....", ".....yy.....", "....yyyy....", "...nnnnnn...", "...nnnnnn..."],
    "fisher": ["......c.....", "......c.....", "......c.....", "......c.....", "....d.c.....", "...dbbbd...d",
               "..dbkbbbd.dd", "..dbbbbbbddd", "...dbbbd...d", "....d.......", "............", "............"],
    "clean": ["........w...", ".......www..", "........w...", "....n.......", ".....n......", "......n.....",
              ".......n....", "......yyy...", ".....yyyyy..", "....yyyyyyy.", "....y.y.y.y.", "............"],
    "fatty": ["............", "............", ".....r......", "....wwww....", "..wwwwwwww..", ".pppppppppp.",
              ".hhhhhhhhhh.", ".wwwwwwwwww.", ".hhhhhhhhhh.", ".hhhhhhhhhh.", ".jjjjjjjjjj.", "............"],
    "doctor": ["............", "...wwwwww...", "..wwwwwwww..", ".wwwwrrwwww.", ".wwwwrrwwww.", ".wwrrrrrrww.",
               ".wwrrrrrrww.", ".wwwwrrwwww.", ".wwwwrrwwww.", "..wwwwwwww..", "...wwwwww...", "............"],
    "night_owl": [".n........n.", ".nn......nn.", ".nnnnnnnnnn.", "nwwwnnnnwwwn", "nwkwnnnnwkwn", "nwwwnyynwwwn",
                  ".nnnnyynnnn.", ".nhhhhhhhhn.", ".nhnhnhnhhn.", ".nhhhhhhhhn.", "..nnnnnnnn..", "...y....y..."],
    "cuddles": ["...rr..rr...", "..rrrrrrrr..", "..rwrrrrrr..", "...rrrrrr...", "....rrrr....", ".....rr.....",
                "............", "..o.o.o.o...", "..o.o.o.o...", "..ooooooo...", "..ooopooo...", "...ooooo...."],
    "ghost": ["....aaaa....", "...awwwwa...", "..awwwwwwa..", "..awkwwkwa..", "..awwwwwwa..", "..awwkkwwa..",
              "..awwwwwwa..", "..awwwwwwa..", "..awwwwwwa..", "..awawawwa..", "..a.a.a.aa..", "............"],
}

def floor_offset(draw):
    """Rows to shift a drawing down so it stands on the last row."""
    grid = Grid()
    draw(grid)
    return SIZE - 1 - max(i for i, row in enumerate(grid.rows) if any(ch != "." for ch in row))


def render(rows, palette):
    img = Image.new("RGBA", (len(rows[0]), len(rows)))
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            if ch != ".":
                img.putpixel((x, y), tuple(bytes.fromhex(palette[ch])) + (255,))
    return img


def render_standing(draw, palette, ghost=False, **pose):
    if ghost:
        palette = GHOST_PALETTE
    grid = Grid()
    draw(grid, **pose)
    shift = floor_offset(draw)
    rows = [["."] * SIZE for _ in range(shift)] + grid.rows[: SIZE - shift]
    return render(rows, palette)


def render_frames(draw, palette, idle):
    poses = idle + [pose for action in ACTIONS.values() for pose in action]
    return [render_standing(draw, palette, **pose) for pose in poses]


def enlarged(img, scale):
    black = Image.new("RGBA", img.size, "black")
    black.alpha_composite(img)
    return black.convert("RGB").resize((img.width * scale, img.height * scale), Image.NEAREST)


def rgb565(pixel):
    r, g, b, a = pixel
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3) if a else TRANSPARENT


def c_frames(name, size, frames):
    lines = [f"const uint16_t {name}[][{size} * {size}] = {{"]
    for img in frames:
        pixels = [f"0x{rgb565(img.getpixel((x, y))):04x}" for y in range(size) for x in range(size)]
        lines.append("    {")
        lines += ["        " + ", ".join(pixels[i : i + size]) + "," for i in range(0, len(pixels), size)]
        lines.append("    },")
    return lines + ["};"]


def write_header(sheets, eggs):
    lines = [
        "#pragma once",
        "// This is a generated file, do not edit. Run `make sprites`.",
        "// clang-format off",
        "#include <stdint.h>",
        f"const int SPRITE_SIZE = {SIZE};",
        f"const int SPRITE_FRAMES = {len(next(iter(sheets.values())))};",
        f"const int EFFECT_SIZE = {EFFECT_SIZE};",
        f"const int ICON_SIZE = {ICON_SIZE};",
        f"const uint16_t SPRITE_TRANSPARENT = 0x{TRANSPARENT:04x};",
        "enum Effect { " + ", ".join(f"EFFECT_{name.upper()}" for name in EFFECTS) + " };",
    ]
    for name, frames in sheets.items():
        lines += c_frames(f"{name}_frames", SIZE, frames)
    lines += c_frames("egg_frames", SIZE, eggs)
    lines += c_frames("effect_frames", EFFECT_SIZE, [render(rows, ICON_PALETTE) for rows in EFFECTS.values()])
    lines += c_frames("icon_frames", ICON_SIZE, [render(rows, ICON_PALETTE) for rows in ICONS.values()])
    lines.append("enum Object { " + ", ".join(f"OBJECT_{name.upper()}" for name in OBJECTS) + " };")
    lines += c_frames("object_frames", ICON_SIZE, [render(rows, ICON_PALETTE) for rows in OBJECTS.values()])
    lines += c_frames("achievement_frames", ICON_SIZE, achievement_images())
    lines.append("// clang-format on")
    (ROOT / "src/sprites.h").write_text("\n".join(lines) + "\n")


def save_moods(sheets, path):
    """The first frame of every mood, one row for each grown cat."""
    first = len(CATS[0]["idle"]) + sum(len(poses) for name, poses in ACTIONS.items() if name in BEFORE_MOODS)
    moods = range(first, first + 2 * len(MOODS), 2)
    adults = [sheets[cat["name"]] for cat in CATS]
    img = Image.new("RGB", (SIZE * 4 * len(MOODS), SIZE * 4 * len(adults)))
    for row, frames in enumerate(adults):
        for col, i in enumerate(moods):
            img.paste(enlarged(frames[i], 4), (col * SIZE * 4, row * SIZE * 4))
    img.save(path)



def achievement_images():
    return [render(rows, ACHIEVEMENT_PALETTE) for rows in ACHIEVEMENTS.values()]


def save_achievements(path):
    """Every achievement icon in a row, at 6x."""
    icons = achievement_images()
    img = Image.new("RGB", (ICON_SIZE * 6 * len(icons), ICON_SIZE * 6))
    for i, icon in enumerate(icons):
        img.paste(enlarged(icon, 6), (i * ICON_SIZE * 6, 0))
    img.save(path)

def main():
    assets = ROOT / "assets"
    assets.mkdir(exist_ok=True)
    preview = Image.new("RGB", (SIZE * 6 * len(CATS), SIZE * 6 * 3))
    sheets = {}
    eggs = []
    for i, cat in enumerate(CATS):
        name = cat["name"]
        young = {**cat["palette"], **cat.get("young", {})}
        adult = render_frames(cat["draw"], cat["palette"], cat["idle"])
        kitten = render_frames(draw_kitten, young, KITTEN_IDLE)
        egg = render_standing(draw_egg, young)
        sheets[name] = adult
        sheets[f"{name}_kitten"] = kitten
        eggs.append(egg)

        adult[0].save(assets / f"{name}.png")
        big = [enlarged(img, 8) for img in adult[: len(cat["idle"])]]
        big[0].save(assets / f"{name}_idle.gif", save_all=True, append_images=big[1:], duration=IDLE_FRAME_MS, loop=0)
        for row, img in enumerate([egg, kitten[0], adult[0]]):
            preview.paste(enlarged(img, 6), (i * SIZE * 6, row * SIZE * 6))
    preview.save(assets / "preview.png")
    save_moods(sheets, assets / "moods.png")
    save_achievements(assets / "achievements.png")
    write_header(sheets, eggs)


if __name__ == "__main__":
    main()
