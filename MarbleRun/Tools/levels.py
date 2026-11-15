"""The three levels, told as the way of the pen and what stands on it.

What the marble can do (Assets/Parts/Marble.world): it rolls to 10 metres a second by itself, jumps
2.4 metres up and, at full speed, 13 metres far. A step up stays under 1.8 and a gap under 9, so
there is room for a mistake; a longer gap has a pad before it."""


def morning(course):
    """The first roll: wide, with a curb all along, and something to knock over at the end."""
    course.go(12)
    course.go(12).gems(3)
    course.go(18, turn=60, bank=6).gems(3, side=-1.5)
    course.go(20, turn=-100, bank=-8).gems(3, side=1.5)
    course.go(10, turn=40, bank=0)
    course.go(12, rise=-2.5)
    course.go(8).put("Checkpoint", 0.5)
    course.jump(4.5, rise=-1.2).gems(3, first=0.1, last=0.9, up=1.2, arc=0.8)
    course.go(12)
    course.go(12, rise=1.8, width=4).gems(2)
    course.go(14, turn=70).gems(3)
    course.go(10, width=6, turn=20)
    # A chute: the marble runs up its walls.
    course.go(10, rise=-2, curl=0.75)
    course.go(26, turn=-90, rise=-6).gems(5)
    course.go(22, turn=70, rise=-4).gems(4, side=1.2)
    course.go(10, curl=0, turn=20)
    course.go(8).put("Checkpoint", 0.5)
    course.go(10).put("BoostPad", 0.5)
    course.go(14).put("Pins", 0.8)
    course.go(8)
    course.go(8).put("Goal", 0.5)


def sunset(course):
    """Things that move: platforms, arms, bumpers, and a beam without a curb."""
    course.go(12)
    course.go(10).gems(3, side=1.5)
    course.go(12).put("Spinner", 0.5, up=0.55)
    course.go(12, turn=45).gems(3)
    course.go(4)
    ride(course, 12, travels=3.0)
    course.go(8).put("Checkpoint", 0.6)
    course.go(16, turn=-90, width=8)
    course.go(14, curb=0.35)
    for share, side in ((0.15, -2.2), (0.15, 2.2), (0.5, 0), (0.85, -2.2), (0.85, 2.2)):
        course.put("Bumper", share, side)
    course.gems(2, first=0.32, last=0.68)
    course.go(8, width=1.4, curb=0)
    course.go(12).gems(3)
    course.go(12, turn=60).gems(3)
    course.go(8, width=6, curb=0.35)
    course.go(6).put("Checkpoint", 0.6)
    course.go(4)
    tiles(course, 4)
    course.go(10, turn=-40)
    course.go(14, rise=2).put("Spinner", 1.0, up=0.55, scripts={"Spinner": {"turns": -95.0}})
    course.go(12, turn=-50).gems(3, side=-1.5)
    course.go(4)
    ride(course, 14, travels=3.4, rise=3)
    course.go(8).gems(2)
    course.go(8).put("Goal", 0.5)


def night(course):
    """Fast: chutes, pads and long jumps under the stars."""
    course.go(10)
    course.go(8).put("BoostPad", 0.5)
    course.go(12, curl=0.6, rise=-1)
    course.go(30, turn=120, rise=-7).gems(6)
    course.go(26, turn=-120, rise=-5).gems(5)
    course.go(8, curl=0)
    course.go(8).put("BoostPad", 0.4)
    course.jump(13, rise=-1.5).gems(5, first=0.1, last=0.9, up=1.0, arc=2.4)
    course.go(12)
    course.go(8).put("Checkpoint", 0.5)
    course.go(8, turn=-45).gems(2)
    course.go(6).put("SpringPad", 0.8)
    course.jump(4, rise=5)
    course.go(10).gems(3)
    course.go(10, width=3, curb=0, turn=45)
    course.go(12, turn=45).gems(3)
    course.go(8, width=6, curb=0.35)
    course.go(6).put("Checkpoint", 0.5)
    tiles(course, 5)
    course.go(10)
    course.go(12, curl=0.8, rise=-2)
    # Down and around: the track goes under itself.
    course.go(52, turn=-300, rise=-11).gems(9)
    course.go(12, curl=0, turn=-20)
    course.go(8).put("BoostPad", 0.4)
    course.go(14).put("Pins", 0.75)
    course.go(6)
    course.go(8).put("Goal", 0.5)


def ride(course, metres, travels, rise=0.0):
    """A gap that a platform goes over: it waits at the near edge first."""
    side = 4.0  # of the platform
    gap = 0.15
    course.jump(metres + side + 2 * gap, rise=rise)
    share = (side / 2 + gap) / (metres + side + 2 * gap)
    # It sets off from the near edge, level with the floor there.
    course.put("Platform", 0.0, up=-0.27, scripts={"Mover": {"ahead": metres, "up": rise, "travels": travels, "rests": 1.2}})
    course.nudge(ahead=share * (metres + side + 2 * gap))
    course.gems(1)


def tiles(course, count):
    """A row of tiles that drop: the marble has to keep going."""
    step = 2.7
    course.jump(count * step + 0.3)
    for index in range(count):
        course.put("FallingTile", (index + 0.5) / count, up=-0.22)
