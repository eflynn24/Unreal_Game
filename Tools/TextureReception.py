"""Create the reception's tile, plaster, plaid and original printed graphics."""
from pathlib import Path
import argparse
import random
import numpy as np
from PIL import Image, ImageDraw, ImageFont

SIZE = 1024
RNG = np.random.default_rng(39)
FONTS = Path("/usr/share/fonts/truetype/dejavu")


def noise(size, width, height):
    pixels = np.uint8(RNG.random((height, width)) * 255)
    return np.asarray(Image.fromarray(pixels).resize((size, size), Image.Resampling.BICUBIC)) / 255.0 - 0.5


def save_color(path, levels, base):
    rgb = np.clip(np.asarray(base)[None, None, :] + levels[:, :, None], 0, 255)
    Image.fromarray(rgb.astype(np.uint8)).save(path)


def save_normal(path, heights, depth):
    y, x = np.gradient(heights * depth)
    normals = np.stack([-x, y, np.ones_like(x)], -1)
    normals /= np.linalg.norm(normals, axis=2, keepdims=True)
    Image.fromarray(np.uint8((normals * .5 + .5) * 255)).save(path)


def surfaces(output):
    y, x = np.mgrid[:SIZE, :SIZE]
    chips = noise(SIZE, 56, 61)
    clay = noise(SIZE, 7, 8) * 21 + noise(SIZE, 52, 49) * 13 + noise(SIZE, 384, 384) * 9
    edge = np.minimum.reduce([x % 256, 255 - x % 256, y % 256, 255 - y % 256])
    grout = edge < 4
    tile = np.repeat(np.repeat(RNG.normal(0.0, 5.0, (4, 4)), 256, 0), 256, 1)
    save_color(output/"Tile.png", np.where(grout, -29 + chips * 11, clay + tile), (104, 76, 58))
    save_normal(output/"Tile_N.png", np.minimum(edge / 7, 1) + chips * .11, 3.5)
    grain = noise(SIZE, 51, 9) * 22 + noise(SIZE, 256, 11) * 11 + noise(SIZE, 470, 25) * 7
    wood = grain + 6 * np.sin(x / 4.6 + 3 * noise(SIZE, 12, 5))
    save_color(output/"Wood.png", wood, (106, 69, 43))
    save_normal(output/"Wood_N.png", wood / 38.0, 1.5)
    stucco = chips * 12 + noise(SIZE, 210, 224) * 7 + noise(SIZE, 7, 6) * 10
    save_color(output/"Plaster.png", stucco, (153, 140, 115))
    save_color(output/"Accent.png", stucco * .54, (51, 66, 46))
    save_color(output/"Asphalt.png", noise(SIZE, 240, 240) * 24 + noise(SIZE, 16, 17) * 12, (75, 76, 72))
    save_normal(output/"Plaster_N.png", stucco / 36.0, 1.6)
    textile = np.sin(x * np.pi / 2) * 1.9 + np.sin(y * np.pi / 2) * 2.1 + chips * 8
    save_color(output/"Fabric.png", textile, (76, 80, 48))
    save_normal(output/"Fabric_N.png", textile / 14.0, .62)
    warp = ((x % 512 > 110) & (x % 512 < 252)).astype(float) * 34 + ((x % 128) < 12) * 18
    weft = ((y % 512 > 110) & (y % 512 < 252)).astype(float) * 30 + ((y % 128) < 12) * 17
    save_color(output/"Plaid.png", textile + warp + weft, (48, 39, 27))
    save_color(output/"Counter.png", noise(SIZE, 8, 9) * 16 + chips * 15, (50, 60, 42))
    save_color(output/"Cork.png", noise(SIZE, 320, 300) * 36 + chips * 10, (138, 97, 58))
    save_color(output/"Paper.png", noise(SIZE, 90, 90) * 11, (206, 193, 157))


def pine(draw, x, y, height, color):
    width = height * .37
    draw.polygon([(x, y-height), (x-width*.33, y-height*.55), (x-width*.17, y-height*.57),
                  (x-width*.49, y-height*.26), (x-width*.25, y-height*.29),
                  (x-width*.60, y-height*.09), (x-2, y-height*.10), (x-2,y), (x+2,y),
                  (x+2,y-height*.10), (x+width*.60,y-height*.09), (x+width*.27,y-height*.30),
                  (x+width*.47,y-height*.25), (x+width*.17,y-height*.58), (x+width*.33,y-height*.55)], fill=color)


def font(size, family="DejaVuSerif-Bold"):
    return ImageFont.truetype(str(FONTS / (family + ".ttf")), size)


def artwork(output):
    sign = Image.open(output/"Wood.png").resize((1400, 512)).convert("RGB")
    draw = ImageDraw.Draw(sign)
    cream = (222, 186, 122)
    draw.rounded_rectangle((16, 16, 1384, 496), radius=54, outline=(171, 112, 58), width=12)
    draw.rounded_rectangle((38, 37, 1362, 474), radius=44, outline=(126, 88, 49), width=4)
    draw.arc((625, 42, 775, 190), 188, 352, fill=cream, width=7)
    draw.rounded_rectangle((671, 99, 729, 181), radius=12, outline=cream, width=8)
    draw.polygon([(684,150),(700,127),(715,150),(710,168),(689,168)], fill=cream)
    draw.line((654,187,746,187), fill=cream, width=6)
    for x, height in [(92,242),(161,172),(1285,216),(1335,161)]:
        pine(draw,x,421,height,cream)
    draw.text((700, 298), "Desert Lantern", font=font(124), anchor="mm", fill=cream, stroke_width=1)
    draw.text((700, 413), "M O T E L", font=font(74), anchor="mm", fill=(234,202,147))
    sign.save(output/"Sign.png")

    forest = Image.new("RGB", (768, 1024), (181,196,190))
    draw = ImageDraw.Draw(forest)
    draw.rectangle((0,470,768,1024),fill=(111,135,119))
    draw.polygon([(0,476),(90,341),(198,308),(287,184),(412,332),(496,258),(650,366),(768,278),(768,519),(0,590)],
                 fill=(79,109,114))
    draw.polygon([(133,409),(287,184),(413,332),(338,301),(302,282),(286,323),(263,286)],fill=(213,217,205))
    draw.polygon([(0,655),(180,557),(466,569),(768,491),(768,749),(0,741)],fill=(73,101,76))
    draw.polygon([(0,763),(240,674),(435,667),(768,733),(768,941),(0,947)],fill=(135,158,148))
    rand = random.Random(15)
    for i in range(90):
        y = rand.randint(642,1019)
        x = rand.choice([rand.randint(0,205),rand.randint(556,767)])
        pine(draw,x,y,rand.randint(24,125),rand.choice([(39,68,54),(50,78,65),(61,87,65)]))
    forest.save(output/"ForestArt.png")
    poster = Image.new("RGB", (768,1024),(211,186,135))
    poster.paste(forest.resize((696, 745)), (36,36))
    draw = ImageDraw.Draw(poster)
    draw.rectangle((35,35,732,986), outline=(64,74,48),width=7)
    draw.rectangle((41,726,726,980), fill=(45,65,50))
    draw.text((384,809),"Pine Valley",font=font(86),fill=(231,201,137),anchor="mm")
    draw.text((384,921),"NATIONAL FOREST",font=font(35,"DejaVuSans-Bold"),fill=(231,201,137),anchor="mm")
    poster.save(output/"Poster.png")

    rug = Image.new("RGB",(1024,640),(162,141,102))
    draw = ImageDraw.Draw(rug)
    for margin, color, stroke in [(12,(61,65,46),21),(40,(124,75,55),18),(67,(55,71,46),8),(89,(199,170,115),11)]:
        draw.rectangle((margin,margin,1024-margin,640-margin),outline=color,width=stroke)
    for x,y,h in [(218,475,275),(384,501,307),(508,466,370),(655,515,302),(804,484,302)]:
        pine(draw,x,y,h,(65,84,56))
    pixels = np.asarray(rug).astype(float)
    pixels += (noise(1024,450,450)[:640,:] * 27)[:,:,None]
    Image.fromarray(np.clip(pixels,0,255).astype(np.uint8)).save(output/"Rug.png")

    crt = Image.new("RGB",(640,480),(16,31,21))
    draw = ImageDraw.Draw(crt)
    for y in range(0,480,4):
        draw.line((0,y,640,y),fill=(22,40,24))
    lines=("DESERT LANTERN MOTEL", "", "[1] Reservations", "[2] Check in", "[3] Checkout", "[4] Rooms", "[5] Reports")
    for index,line in enumerate(lines):
        draw.text((38,35+index*53),line,font=font(32,"DejaVuSansMono"),fill=(122,171,85))
    crt.save(output/"Screen.png")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    surfaces(args.output)
    artwork(args.output)
