import struct
from pathlib import Path

from PIL import Image, ImageDraw

pcDir = Path(__file__).resolve().parent.parent
assetsDir = pcDir / "assets"
androidResDir = pcDir / "android" / "app" / "src" / "main" / "res"
master = Image.open(assetsDir / "WolfSymbol.png").convert("RGBA")
wolf = master.crop(master.getchannel("A").getbbox())
black = (0, 0, 0, 255)
linuxIconName = "org.linifadomra.courage_reborn"


def resizeWithAlpha(image, size):
    return image.convert("RGBa").resize(size, Image.Resampling.LANCZOS).convert("RGBA")


def placeWolf(size, wolfHeight, background=None):
    canvas = Image.new("RGBA", (size, size), background or (0, 0, 0, 0))
    height = round(size * wolfHeight)
    width = round(height * wolf.width / wolf.height)
    scaled = resizeWithAlpha(wolf, (width, height))
    canvas.alpha_composite(scaled, ((size - width) // 2, (size - height) // 2))
    return canvas


def roundedTile(size, tileFraction, cornerFraction, wolfHeight):
    tile = round(size * tileFraction)
    offset = (size - tile) // 2
    canvas = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    ImageDraw.Draw(canvas).rounded_rectangle(
        (offset, offset, offset + tile - 1, offset + tile - 1),
        radius=round(tile * cornerFraction),
        fill=black,
    )
    canvas.alpha_composite(placeWolf(size, tileFraction * wolfHeight))
    return canvas


def saveBmp(image, path):
    width, height = image.size
    pixels = image.transpose(Image.Transpose.FLIP_TOP_BOTTOM).tobytes("raw", "BGRA")
    headerSize = 108
    offset = 14 + headerSize
    fileHeader = struct.pack("<2sIHHI", b"BM", offset + len(pixels), 0, 0, offset)
    infoHeader = struct.pack("<IiiHHIIiiII", headerSize, width, height, 1, 32, 3, len(pixels), 2835, 2835, 0, 0)
    masks = struct.pack("<IIII", 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000)
    colorSpace = struct.pack("<I", 0x73524742) + bytes(48)
    path.write_bytes(fileHeader + infoHeader + masks + colorSpace + pixels)


def writeWindows():
    sizes = [16, 24, 32, 48, 64, 128, 256]
    images = [placeWolf(size, 0.94) for size in sizes]
    outDir = assetsDir / "windows"
    outDir.mkdir(parents=True, exist_ok=True)
    images[-1].save(outDir / "CourageReborn.ico", sizes=[(size, size) for size in sizes], append_images=images[:-1])


def writeLinux():
    outDir = assetsDir / "linux"
    outDir.mkdir(parents=True, exist_ok=True)
    saveBmp(placeWolf(128, 0.94), outDir / "window_icon.bmp")
    for size in [16, 32, 48, 64, 128, 256, 512]:
        appsDir = outDir / "hicolor" / f"{size}x{size}" / "apps"
        appsDir.mkdir(parents=True, exist_ok=True)
        placeWolf(size, 0.94).save(appsDir / f"{linuxIconName}.png", optimize=True)


def writeMacos():
    outDir = assetsDir / "macos"
    outDir.mkdir(parents=True, exist_ok=True)
    roundedTile(1024, 824 / 1024, 0.2237, 0.8).save(outDir / "CourageReborn.icns")


def writeIos():
    outDir = assetsDir / "ios"
    outDir.mkdir(parents=True, exist_ok=True)
    icons = {
        "AppIcon60x60@2x.png": 120,
        "AppIcon60x60@3x.png": 180,
        "AppIcon76x76@2x~ipad.png": 152,
        "AppIcon83.5x83.5@2x~ipad.png": 167,
    }
    for name, size in icons.items():
        placeWolf(size, 0.8, black).convert("RGB").save(outDir / name, optimize=True)


def writeAndroid():
    densities = {"mdpi": 1, "hdpi": 1.5, "xhdpi": 2, "xxhdpi": 3, "xxxhdpi": 4}
    for density, scale in densities.items():
        outDir = androidResDir / f"mipmap-{density}"
        outDir.mkdir(parents=True, exist_ok=True)
        placeWolf(round(108 * scale), 0.52).save(outDir / "ic_launcher_foreground.png", optimize=True)


def writeSwitch():
    placeWolf(256, 0.94, black).convert("RGB").save(assetsDir / "switch" / "icon.jpg", quality=95)


writeWindows()
writeLinux()
writeMacos()
writeIos()
writeAndroid()
writeSwitch()
