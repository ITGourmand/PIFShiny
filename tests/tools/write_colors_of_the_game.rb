# Writes again the shiny colors of tests/data/colors_of_the_game.txt, with the scripts of the game.
# To run after a change of these scripts, then "make test" tells what the C++ library must change too:
#
#   ruby tests/tools/write_colors_of_the_game.rb path/of/the/game/Data/Scripts/052_InfiniteFusion/ImprovedShinies
FILE = File.expand_path("../data/colors_of_the_game.txt", __dir__)
SHINY_HALVES = [[true, false], [false, true], [true, true]]

# Enough of the engine of the game to load its scripts.
class Bitmap
end

def load_the_scripts_of(folder)
  Dir["#{folder}/*.rb"].sort.each { |script| load script }
end

def write_the_file_again
  cases = File.read(FILE).split("\n\n").map { |lines| lines.split("\n") }
  File.write(FILE, cases.map { |names, *lines| write_a_case(names, lines) }.join("\n"))
end

def write_a_case(names, lines)
  colors = lines.map { |line| line.split.first(2) }
  drawing = drawing_of(colors)
  painter = ShinyPainter.new(drawing, *palettes_of(names))
  shinies = SHINY_HALVES.map { |head_shiny, body_shiny| drawing.repaint(painter.shiny_colors(head_shiny, body_shiny)) }
  places = places_of(colors)
  new_lines = colors.each_with_index.map do |(code, count), number|
    codes = shinies.map { |pixels| code_of(pixels[places[number]]) }
    [code, count.rjust(5), *codes].join(" ")
  end
  "#{names}\n#{new_lines.join("\n")}\n"
end

# "CHARIZARD + GARCHOMP", or "ARTICUNO, ZAPDOS, MOLTRES" for a Pokemon that is not a fusion of two.
def palettes_of(names)
  halves = names.split(" + ").map { |half| ShinyPalette.of(half.split(", ").map(&:to_sym)) }
  [halves.first, halves.last]
end

def drawing_of(colors)
  ShinyDrawing.new(colors.flat_map { |code, count| [pixel_of(code)] * count.to_i })
end

# The place of the first pixel of each color.
def places_of(colors)
  place = 0
  colors.map { |_code, count| (place += count.to_i) - count.to_i }
end

def pixel_of(code)
  red, green, blue = code.delete("#").scan(/../).map(&:hex)
  ShinyPixel.join_into_one_number(red, green, blue, 255)
end

def code_of(pixel)
  format("#%02X%02X%02X", ShinyPixel.red_of(pixel), ShinyPixel.green_of(pixel), ShinyPixel.blue_of(pixel))
end

load_the_scripts_of(ARGV.fetch(0) { abort "Which folder has the scripts?" })
write_the_file_again
