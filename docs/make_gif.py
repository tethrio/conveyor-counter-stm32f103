#!/usr/bin/env python3
"""Draws docs/system.gif, an animation of the counting line. Needs Pillow.

    python3 docs/make_gif.py
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

W, H = 800, 380
SPACING = 100          # cleat spacing in pixels (one compartment)
SPEED = 4              # belt travel per frame
COUNTS = [2, 5, 3, 4]  # objects per compartment, repeating
FRAMES = SPACING * len(COUNTS) // SPEED
BELT_X0, BELT_X1, BELT_Y = 40, 640, 240
FEED_X = 95
SENSOR_X = 300
CAM_X = SENSOR_X + SPACING + SPACING // 2  # a compartment is centred under the camera when a cleat passes the sensor
BIN_X0, BIN_X1, BIN_Y = 650, 780, 290
CTRL = (585, 40, 770, 160)

GREY, DARK, LIGHT = (91, 101, 115), (51, 51, 51), (244, 246, 248)
BLUE, AMBER, LAMP = (47, 111, 159), (176, 125, 42), (224, 168, 0)

FONT = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 13)
MONO = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 13)

# Object offsets inside a compartment (from its leading cleat), per count.
LAYOUT = {2: [30, 62], 3: [22, 48, 74], 4: [18, 38, 58, 80], 5: [16, 32, 48, 64, 82]}


def compartments(frame):
    """Leading-cleat x positions and their compartment index, for every compartment on screen."""
    shift = frame * SPEED
    out = []
    for k in range(-4, 12):
        x = SENSOR_X + shift + (k - 4) * SPACING
        idx = (k - len(COUNTS)) % len(COUNTS)
        out.append((x, idx))
    return out


def draw(frame, total):
    img = Image.new("RGB", (W, H), "white")
    d = ImageDraw.Draw(img)

    # Feed chute and belt
    d.polygon([(FEED_X - 25, 120), (FEED_X + 25, 120), (FEED_X + 10, 160), (FEED_X - 10, 160)], fill=LIGHT, outline=GREY)
    d.text((FEED_X - 15, 100), "Feed", fill=DARK, font=FONT)
    d.rounded_rectangle([BELT_X0, BELT_Y, BELT_X1, BELT_Y + 18], radius=9, fill=(217, 221, 227), outline=GREY)
    for cx in (BELT_X0 + 18, BELT_X1 - 18):
        d.ellipse([cx - 17, BELT_Y - 8, cx + 17, BELT_Y + 26], fill=LIGHT, outline=GREY)
    # Encoder disc with a turning mark
    import math
    a = frame * SPEED / 17.0
    ex, ey = BELT_X0 + 18, BELT_Y + 9
    d.line([ex, ey, ex + 12 * math.cos(a), ey + 12 * math.sin(a)], fill=GREY, width=3)
    d.text((BELT_X0, BELT_Y + 40), "Encoder", fill=DARK, font=FONT)

    # Cleats and objects
    for x, idx in compartments(frame):
        if BELT_X0 + 30 <= x <= BELT_X1 - 30:
            d.rectangle([x - 2, BELT_Y - 14, x + 2, BELT_Y], fill=GREY)
        for off in LAYOUT[COUNTS[idx]]:
            ox = x + off
            if ox < FEED_X:
                continue
            oy = BELT_Y - 6
            if ox < FEED_X + 24:  # still falling from the chute
                oy = 165 + (ox - FEED_X) * (BELT_Y - 6 - 165) / 24
            if ox > BELT_X1 - 10:  # past the end: drop into the bin
                t = (ox - (BELT_X1 - 10)) / 40.0
                ox = BELT_X1 - 10 + t * 40
                oy = BELT_Y - 6 + 60 * t * t
                if oy > BIN_Y + 60 or ox > BIN_X1 - 10:
                    continue
            d.ellipse([ox - 6, oy - 6, ox + 6, oy + 6], fill=AMBER)

    # Phase within one compartment: 0 when a cleat is under the sensor
    phase = (frame * SPEED) % SPACING
    pulse = phase < 3 * SPEED
    captured = None
    if pulse:
        captured = next(idx for x, idx in compartments(frame) if CAM_X - SPACING // 2 < x + SPACING // 2 <= CAM_X + SPACING // 2)

    # Sensor and wiring
    d.rectangle([SENSOR_X - 6, 150, SENSOR_X + 6, 172], fill=BLUE if not pulse else (90, 170, 230))
    if pulse:
        d.line([SENSOR_X, 172, SENSOR_X, BELT_Y - 14], fill=(90, 170, 230), width=2)
    d.text((SENSOR_X + 12, 152), "Sensor", fill=BLUE, font=FONT)
    wire = (90, 170, 230) if pulse else BLUE
    d.line([SENSOR_X, 150, SENSOR_X, 20, CTRL[0] + 90, 20, CTRL[0] + 90, CTRL[1]], fill=wire, width=2, joint="curve")
    d.line([CAM_X, 20, CAM_X, 58], fill=wire, width=2)

    # Lit enclosure with the camera, over the belt
    ex0, ex1 = CAM_X - 75, CAM_X + 75
    inner = (255, 248, 220) if pulse else (250, 250, 250)
    d.rectangle([ex0, 50, ex1, 175], fill=inner, outline=DARK, width=2)
    d.line([ex0, 175, ex1, 175], fill=inner, width=2)  # open bottom
    d.line([ex0, 175, ex0 + 1, 175], fill=DARK)
    d.line([ex0 + 8, 60, ex0 + 26, 72], fill=LAMP, width=3)
    d.line([ex1 - 8, 60, ex1 - 26, 72], fill=LAMP, width=3)
    d.rounded_rectangle([CAM_X - 20, 58, CAM_X + 20, 82], radius=3, fill=DARK)
    d.ellipse([CAM_X - 7, 80, CAM_X + 7, 94], fill=DARK)
    d.text((ex0, 30), "Camera in lit enclosure", fill=DARK, font=FONT)
    if pulse:  # count markers on the compartment under the camera
        for x, idx in compartments(frame):
            if CAM_X - SPACING // 2 < x + SPACING // 2 <= CAM_X + SPACING // 2:
                for off in LAYOUT[COUNTS[idx]]:
                    ox = x + off
                    d.rectangle([ox - 9, BELT_Y - 15, ox + 9, BELT_Y + 3], outline=BLUE, width=2)
        d.line([ex1, 70, CTRL[0], 70], fill=(90, 170, 230), width=2)
        d.text((ex1 + 4, 74), f"count={COUNTS[captured]}", fill=BLUE, font=FONT)

    # Controller with LCD
    d.rounded_rectangle(CTRL, radius=6, fill=LIGHT, outline=GREY)
    d.text((CTRL[0] + 12, CTRL[1] + 8), "Controller (STM32F103)", fill=DARK, font=FONT)
    d.rectangle([CTRL[0] + 12, CTRL[1] + 30, CTRL[2] - 12, CTRL[1] + 90], fill=(206, 226, 196), outline=GREY)
    d.text((CTRL[0] + 20, CTRL[1] + 36), f"Count: {total:5d}", fill=DARK, font=MONO)
    d.text((CTRL[0] + 20, CTRL[1] + 56), "Set:     500", fill=DARK, font=MONO)
    for i in range(4):
        bx = CTRL[0] + 30 + i * 36
        d.rectangle([bx, CTRL[3] - 22, bx + 20, CTRL[3] - 10], fill=(200, 204, 210), outline=GREY)

    # Collector bin
    d.line([BIN_X0, BIN_Y, BIN_X0, H - 15, BIN_X1, H - 15, BIN_X1, BIN_Y], fill=GREY, width=3)
    d.text((BIN_X0 + 20, BIN_Y - 22), "Collector bin", fill=DARK, font=FONT)
    d.text((10, H - 20), "Illustration of the counting line, not to scale", fill=GREY, font=FONT)
    return img, (COUNTS[captured] if pulse and phase == 0 else 0)


def main():
    total = 120
    frames = []
    for f in range(FRAMES):
        img, add = draw(f, total)
        total += add
        frames.append(img.convert("P", palette=Image.ADAPTIVE, colors=32))
    out = Path(__file__).with_name("system.gif")
    frames[0].save(out, save_all=True, append_images=frames[1:], duration=60, loop=0, optimize=True)
    print(out, len(frames), "frames")


if __name__ == "__main__":
    main()
