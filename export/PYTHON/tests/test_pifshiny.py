import unittest

from pifshiny import Rule, RuleBook, RuleError, Shiny, shine

FOX = '''  FOX: {
    orange: "#CD5241 > #5A5A6A, #EE8329 > #837B94",
    black:  "#101010 > #101010",
    lends:  "#EE8329 > #837B94",
  },
'''
FROG = 'FROG: { green: "#6AAC31 > #AC4173" }'


def pixels_of(*codes: str) -> bytes:
    return b"".join(bytes.fromhex(code[1:]) + b"\xff" for code in codes)


class RuleTests(unittest.TestCase):
    def test_holds_what_is_written(self) -> None:
        rule = Rule(FOX)
        self.assertEqual(rule.pokemon, "FOX")
        self.assertEqual(rule.zones, {"orange": [("#CD5241", "#5A5A6A"), ("#EE8329", "#837B94")], "black": [("#101010", "#101010")]})
        self.assertEqual(rule.lends, [("#EE8329", "#837B94")])
        self.assertEqual(str(rule), FOX)

    def test_refuses_what_is_not_a_rule(self) -> None:
        with self.assertRaisesRegex(RuleError, "line 1: a : is missing before { }"):
            Rule("FOX { }")
        self.assertTrue(issubclass(RuleError, ValueError))

    def test_a_book_has_the_rules_of_a_file(self) -> None:
        rules = RuleBook(f"SHINY_ZONES = {{\n{FOX}}}\nSAME = {{ KIT: :FOX }}")
        self.assertEqual(rules.every_pokemon(), ["FOX", "KIT"])
        self.assertEqual(rules["KIT"].zones, rules["FOX"].zones)
        self.assertIn("FOX", rules)
        self.assertNotIn("FROG", rules)
        with self.assertRaises(KeyError):
            rules["FROG"]


class ShineTests(unittest.TestCase):
    def test_a_shiny_half_gives_its_colors(self) -> None:
        pixels = pixels_of("#EE8329", "#EE8329", "#6AAC31", "#6AAC31", "#101010")
        shiny_head = pixels_of("#837B94", "#837B94", "#6AAC31", "#6AAC31", "#101010")
        shiny_body = pixels_of("#EE8329", "#EE8329", "#AC4173", "#AC4173", "#101010")
        both = pixels_of("#837B94", "#837B94", "#AC4173", "#AC4173", "#101010")
        self.assertEqual(shine(pixels, Rule(FOX), Rule(FROG), Shiny.HEAD), shiny_head)
        self.assertEqual(shine(pixels, Rule(FOX), Rule(FROG), Shiny.BODY), shiny_body)
        self.assertEqual(shine(pixels, Rule(FOX), Rule(FROG), Shiny.BOTH), both)

    def test_a_pokemon_that_is_not_fused_shines_as_a_whole(self) -> None:
        self.assertEqual(shine(pixels_of("#EE8329"), Rule(FOX), Rule(FOX), Shiny.BOTH), pixels_of("#837B94"))

    def test_an_invisible_pixel_stays_as_it_is(self) -> None:
        self.assertEqual(shine(b"\x01\x02\x03\x00", Rule(FOX), Rule(FROG), Shiny.BOTH), b"\x01\x02\x03\x00")
        self.assertEqual(shine(b"", Rule(FOX), Rule(FROG), Shiny.BOTH), b"")

    def test_refuses_what_is_not_pixels(self) -> None:
        with self.assertRaises(ValueError):
            shine(b"\x01\x02\x03", Rule(FOX), Rule(FROG), Shiny.BOTH)


if __name__ == "__main__":
    unittest.main()
