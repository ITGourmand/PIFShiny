```sh
PIFShiny SHINY_ZONES.rb CHARIZARD GARCHOMP 6.299.png    # 6.299_head_shiny.png, 6.299_body_shiny.png, 6.299_both_shiny.png
```

```cpp
#include "PIFShiny/PIFShiny.hpp"
using namespace PIFShiny;

const RuleBook rules(textOfShinyZones);
const Picture shinySprite = shine(sprite, *rules.find("CHARIZARD"), *rules.find("GARCHOMP"), Shiny::Head);
```

```python
from pifshiny import RuleBook, Shiny, shine

rules = RuleBook(open("SHINY_ZONES.rb").read())
pixels = shine(sprite.tobytes(), rules["CHARIZARD"], rules["GARCHOMP"], Shiny.HEAD)    # sprite: an RGBA image of Pillow
```

```js
import createModule from 'pifshiny';

const library = await createModule();
const rules = new library.RuleBook(textOfShinyZones);
const shinyPixels = library.shine(pixels, rules.find('CHARIZARD'), rules.find('GARCHOMP'), 'head');
```
