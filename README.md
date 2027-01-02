# PIFShiny

[![CI](https://github.com/ITGourmand/PIFShiny/actions/workflows/ci.yml/badge.svg)](https://github.com/ITGourmand/PIFShiny/actions/workflows/ci.yml)

The shiny versions of the sprites of Pokémon Infinite Fusion, with the same colors as the scripts of the game, pixel for
pixel. A C++23 library without dependencies, a program, a Python module and a WebAssembly module.

**[Try it in your browser](https://itgourmand.github.io/PIFShiny/)**: choose a sprite of the game, or a picture of yours,
change the colors of its head or of its body, and see its shiny versions, with those of its two Pokémon.

## The rules

The colors of a Pokémon are its rule in `SHINY_ZONES.rb`, the file of the game. The library reads this file as it is, and
writes rules that can be pasted back into it.

```ruby
CHARIZARD: {
  orange: "#833118 > #313941, #CD5241 > #5A5A6A, #EE8329 > #837B94",
  teal:   "#084152 > #831029, #207394 > #BD2041",
  black:  "#000000 > #000000",
  lends:  "#EE8329 > #837B94, #084152 > #831029",
},
```

- `#EE8329 > #837B94`: this usual color becomes this shiny color, and the colors close to it follow.
- `orange`, `teal`, `black`: the zones of the Pokémon. Their names are only labels, but keep its blacks and its dark greys
  together in a zone of their own: in another zone, the black parts of a fusion would change with it.
- `lends`: some fusions hardly show one of their halves. When this half is shiny, it lends the zones of these colors: the
  first one to the largest part of the sprite, the second one to the next. The color goes to the middle of the part, and
  the other colors of its zone go to its shadows and its lights. A black part refuses a light color and a light part
  refuses a black one: the color goes to the next part. The best choice is the main color of each large zone, from the
  largest zone to the smallest: the bright color of a vivid zone, not its shadow. When one zone makes most of the
  Pokémon, a second color of this zone can come before the small zones.

When both halves are shiny, a color that both of them change becomes the mix of its two shiny colors.

## Using it

```sh
$ PIFShiny assets/SHINY_ZONES.rb CHARIZARD GARCHOMP 6.299.png    # a fusion: its head, its body, its picture
6.299_head_shiny.png
6.299_body_shiny.png
6.299_both_shiny.png
$ PIFShiny assets/SHINY_ZONES.rb GARCHOMP 299.png                # a Pokémon that is not fused
299_shiny.png
```

```cpp
#include "PIFShiny/PIFShiny.hpp"
using namespace PIFShiny;

const RuleBook rules(textOfShinyZones);
const Rule& charizard = *rules.find("CHARIZARD");
const Rule& garchomp = *rules.find("GARCHOMP");

const Picture sprite = pictureOf(bytesOfThePngFile);
const Picture shinySprite = shine(sprite, charizard, garchomp, Shiny::Head);    // Shiny::Body, Shiny::Both
const std::vector<std::uint8_t> shinyPngFile = pngFileOf(shinySprite);
```

```python
from pifshiny import RuleBook, Shiny, shine
from PIL import Image

rules = RuleBook(open("SHINY_ZONES.rb").read())
sprite = Image.open("6.299.png").convert("RGBA")
pixels = shine(sprite.tobytes(), rules["CHARIZARD"], rules["GARCHOMP"], Shiny.HEAD)
Image.frombytes("RGBA", sprite.size, pixels).save("6.299_head_shiny.png")
```

```js
import createModule from 'pifshiny';

const library = await createModule();
const rules = new library.RuleBook(textOfShinyZones);
const { width, height, pixels } = library.readPng(bytesOfThePngFile);
const shinyPixels = library.shine(pixels, rules.find('CHARIZARD'), rules.find('GARCHOMP'), 'head');    // 'body', 'both'
```

To use the library in another C++ project: add `include/` to the include path, and compile `include/PIFShiny/*.cpp` or link
`libPIFShiny.a`. GCC 13, Clang 18, or later. A sprite of 96 × 96 pixels takes about 0.05 ms.

## How it works

It has the same parts as the scripts of the game, under the same names: `Shinies_Zone.rb` is `Zone.cpp`. To read it, follow a
sprite:

| | |
|---|---|
| `Rule`, `RuleReader`, `RuleBook` | what `SHINY_ZONES.rb` says |
| `Palette`, `Zone` | the zones of a Pokémon and those that it lends, as the eye sees them |
| `Drawing` | the colors of the sprite, and how many pixels have each of them |
| `AreaFinder`, `Area` | each color goes to the zone of the head or of the body that it looks like |
| `Painter`, `Half` | what a shiny half changes, or both |
| `Lender`, `LentZone`, `LentColor` | the zones that a half lends when nobody would see that it is shiny |
| `Color`, `Eye` | what a color is ([OKLab](https://bottosson.github.io/posts/oklab/)) |
| `Png`, `Zlib` | the files |

`tests/data/colors_of_the_game.txt` holds the colors of 178 sprites of the game, and what its scripts make of them: the tests
check that the library gives the same ones. After a change of these scripts, `tests/tools/write_colors_of_the_game.rb` writes this
file again, and `make test` tells what the library must change too. After a change of the colors only, copy the two
`SHINY_ZONES` files of the game into `assets/`.

## Build and test

```sh
nix develop                # or: direnv allow
make                       # everything this machine can build: linux or macos, windows, python, web
make test                  # builds, then runs every test suite
make benchmark             # builds, then runs the program of tests/bench
```

The page is `.build/Web/<os>/bin/index.html`: a double-click opens it, without a server. Every push to `main` publishes it once
GitHub Pages is on (Settings > Pages > Source: GitHub Actions), and every release has it too.

The project follows [ITGourmand/.Template](https://github.com/ITGourmand/.Template), whose README describes the options of the
Makefile, the CI and the releases.

The page loads the sprites, which belong to their artists, from
[the repository of the game](https://github.com/infinitefusion/infinitefusion-e18). Those that it misses come from the branch
`sprites` of this one, which Actions > Missing sprites > Run workflow makes, then makes again each month. The picture of a
sprite that is nowhere can be pasted.
