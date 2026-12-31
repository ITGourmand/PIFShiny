#include "PIFShiny/Eye.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace PIFShiny {

namespace {

using ThreeNumbers = std::array<double, 3>;

// Each of its lines says how much of each of the three numbers to take.
using Recipes = std::array<ThreeNumbers, 3>;

constexpr double highestLevel = 255;

// The eye has three kinds of cones. What each kind receives from red, green and blue light:
constexpr Recipes conesFromLight = {{
    {0.4122214708, 0.5363325363, 0.0514459929},
    {0.2119034982, 0.6806995451, 0.1073969566},
    {0.0883024619, 0.2817188376, 0.6299787005},
}};
constexpr Recipes lightFromCones = {{
    {4.0767416621, -3.3077115913, 0.2309699292},
    {-1.2684380046, 2.6097574011, -0.3413193965},
    {-0.0041960863, -0.7034186147, 1.7076147010},
}};

// What we see from these cones: the lightness, the red side and the yellow side of a color.
constexpr Recipes sightFromCones = {{
    {0.2104542553, 0.7936177850, -0.0040720468},
    {1.9779984951, -2.4285922050, 0.4505937099},
    {0.0259040371, 0.7827717662, -0.8086757660},
}};
constexpr Recipes conesFromSight = {{
    {1, 0.3963377774, 0.2158037573},
    {1, -0.1055613458, -0.0638541728},
    {1, -0.0894841775, -1.2914855480},
}};

double mix(const ThreeNumbers& numbers, const ThreeNumbers& recipe)
{
    return recipe[0] * numbers[0] + recipe[1] * numbers[1] + recipe[2] * numbers[2];
}

ThreeNumbers mix(const ThreeNumbers& numbers, const Recipes& recipes)
{
    return {mix(numbers, recipes[0]), mix(numbers, recipes[1]), mix(numbers, recipes[2])};
}

// On a screen, the level 128 gives much less than half of the light of the level 255. These two follow its curve.
double lightOfLevel(double level)
{
    const double part = level / highestLevel;
    return part <= 0.04045 ? part / 12.92 : std::pow((part + 0.055) / 1.055, 2.4);
}

std::uint8_t levelOfLight(double light)
{
    light = std::clamp(light, 0.0, 1.0);
    const double part = light <= 0.0031308 ? light * 12.92 : 1.055 * std::pow(light, 1 / 2.4) - 0.055;
    return static_cast<std::uint8_t>(std::lround(part * highestLevel));
}

const std::array<double, 256>& lightOfEveryLevel()
{
    static const std::array<double, 256> lights = [] {
        std::array<double, 256> calculated{};
        for (std::size_t level = 0; level < calculated.size(); ++level) {
            calculated[level] = lightOfLevel(static_cast<double>(level));
        }
        return calculated;
    }();
    return lights;
}

double cube(double number)
{
    return number * number * number;
}

}

Color colorOf(Levels levels)
{
    const std::array<double, 256>& lights = lightOfEveryLevel();
    const ThreeNumbers cones = mix({lights[levels.red], lights[levels.green], lights[levels.blue]}, conesFromLight);
    const ThreeNumbers sight = mix({std::cbrt(cones[0]), std::cbrt(cones[1]), std::cbrt(cones[2])}, sightFromCones);
    return {sight[0], sight[1], sight[2]};
}

Levels levelsOf(const Color& color)
{
    const ThreeNumbers cones = mix({color.lightness, color.redSide, color.yellowSide}, conesFromSight);
    const ThreeNumbers light = mix({cube(cones[0]), cube(cones[1]), cube(cones[2])}, lightFromCones);
    return {levelOfLight(light[0]), levelOfLight(light[1]), levelOfLight(light[2])};
}

}
