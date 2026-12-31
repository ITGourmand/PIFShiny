#!/usr/bin/env python3
# Cuts the sprites that the sheets of the game on GitHub miss out of the sheets that the game downloads.
#
#   missing-sprites.py <the folder "spritesheets" of the game> <folder to write>
#
# Each sprite has the name that it has in the game, in the folder of its head: 439/439.341a.png, 364/364b.png.
# Needs Pillow.
import io
import re
import sys
import time
import urllib.error
import urllib.request
from collections import defaultdict
from pathlib import Path

from PIL import Image

LISTS = "https://raw.githubusercontent.com/infinitefusion/pif-downloadables/master/"
NEWEST_SHEETS = "https://infinitefusion.net/customsprites/spritesheets/"
WHO_ASKS = "PIFShiny (https://github.com/ITGourmand/PIFShiny)"
SIDE_OF_A_SPRITE = 96
TRIES = 5
SECONDS_BETWEEN_TWO_TRIES = 30


def main(sheets_on_github, folder):
    if download(NEWEST_SHEETS + "spritesheets_base/1.png") is None:
        sys.exit(f"{NEWEST_SHEETS} does not let this program read its sheets")
    not_found = []
    for path, sprites in sorted(sprites_of_each_sheet().items()):
        missing = sprites_that_are_not_in(sheet_in_the_file(sheets_on_github / path), sprites)
        if missing:
            newest_sheet = sheet_on_the_server(path)
            still_missing = sprites_that_are_not_in(newest_sheet, missing)
            for place in missing.keys() - still_missing.keys():
                write(sprite_at(newest_sheet, place), folder, missing[place])
            not_found += still_missing.values()
            print(f"{path}: {len(missing) - len(still_missing)} of {len(missing)}", flush=True)
    print(f"{len(list(folder.rglob('*.png')))} sprites written, {len(not_found)} not found: {' '.join(sorted(not_found)[:20])}")


def sprites_of_each_sheet():
    """{"spritesheets_custom/439/439a.png": {341: "439.341a"}, "spritesheets_base/364.png": {2: "364b"}}"""
    sheets = defaultdict(dict)
    for name in names_in_the_lists_of_the_game():
        head, body, letters = re.fullmatch(r"(\d+)(?:\.(\d+))?([a-z]*)", name).groups()
        if body:
            sheets[f"spritesheets_custom/{head}/{head}{letters}.png"][int(body)] = name
        else:
            sheets[f"spritesheets_base/{head}.png"][number_of_the_version(letters)] = name
    return sheets


def names_in_the_lists_of_the_game():
    lists = download(LISTS + "CUSTOM_SPRITES") + b"\n" + download(LISTS + "BASE_SPRITES")
    return re.findall(r"^(\d+(?:\.\d+)?[a-z]*)\.png\r?$", lists.decode(), re.MULTILINE)


def number_of_the_version(letters):
    """"" is 0, "a" is 1, "z" is 26, "aa" is 27."""
    number = 0
    for letter in letters:
        number = 26 * number + ord(letter) - ord("a") + 1
    return number


def sprites_that_are_not_in(sheet, sprites):
    return {place: name for place, name in sprites.items() if sheet is None or is_empty(sprite_at(sheet, place))}


def sprite_at(sheet, place):
    row, column = divmod(place, sheet.width // SIDE_OF_A_SPRITE)
    left, top = column * SIDE_OF_A_SPRITE, row * SIDE_OF_A_SPRITE
    return sheet.crop((left, top, left + SIDE_OF_A_SPRITE, top + SIDE_OF_A_SPRITE))


def is_empty(sprite):
    return sprite.getchannel("A").getbbox() is None


def sheet_in_the_file(path):
    return Image.open(path).convert("RGBA") if path.exists() else None


def sheet_on_the_server(path):
    content = download(NEWEST_SHEETS + path)
    return Image.open(io.BytesIO(content)).convert("RGBA") if content else None


def write(sprite, folder, name):
    file = folder / re.match(r"\d+", name)[0] / f"{name}.png"
    file.parent.mkdir(parents=True, exist_ok=True)
    sprite.save(file, optimize=True, icc_profile=None)


def download(address):
    """None when there is no such file."""
    request = urllib.request.Request(address, headers={"User-Agent": WHO_ASKS})
    for _ in range(TRIES):
        try:
            with urllib.request.urlopen(request, timeout=60) as answer:
                return answer.read()
        except urllib.error.HTTPError as error:
            if error.code in (403, 404):
                return None
            print(f"{address}: answer {error.code}, another try in {SECONDS_BETWEEN_TWO_TRIES} s", flush=True)
        except OSError as error:
            print(f"{address}: {error}, another try in {SECONDS_BETWEEN_TWO_TRIES} s", flush=True)
        time.sleep(SECONDS_BETWEEN_TWO_TRIES)
    sys.exit(f"{address} cannot be downloaded")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit('usage: missing-sprites.py <the folder "spritesheets" of the game> <folder to write>')
    main(Path(sys.argv[1]), Path(sys.argv[2]))
