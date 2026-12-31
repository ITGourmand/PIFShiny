import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { test } from 'node:test';
import { pathToFileURL } from 'node:url';

const module = pathToFileURL(process.env.WEB_MODULE);
const { default: createModule } = await import(module.href);
const library = await createModule();
const page = await readFile(new URL('index.html', module), 'utf8');

const everyMatch = (expression) => [...new Set(Array.from(page.matchAll(expression), ([, found]) => found))];
const heldIn = (name) => page.split(`<script type="text/plain" id="${name}">`)[1].split('</script>')[0];

test('the page asks the library for what it has', () => {
    const asked = everyMatch(/library\.(\w+)/g);
    assert.ok(asked.length > 5);
    for (const name of asked) {
        assert.equal(typeof library[name], 'function', name);
    }
});

test('the page finds its elements and the files that it holds', async () => {
    const elements = everyMatch(/ id="([\w.]+)"/g);
    const asked = [...everyMatch(/element\('(\w+)'\)/g), ...everyMatch(/contentOf\('([\w.]+)'\)/g)];
    assert.ok(asked.length > 10);
    for (const name of asked) {
        assert.ok(elements.includes(name), name);
    }
    const nameOfTheModule = module.pathname.split('/').at(-1);
    assert.equal(heldIn(nameOfTheModule), await readFile(module, 'utf8'));
});

test('every Pokémon of the page has a rule and a name of its own', () => {
    const rules = new library.RuleBook(heldIn('SHINY_ZONES.rb') + heldIn('SHINY_ZONES_NOT_YET_IN_THE_GAME.rb'));
    const everyPokemon = heldIn('pokemon.csv').trim().split('\n').slice(1).map((line) => line.split(','));
    assert.ok(everyPokemon.length > 1500);
    for (const [, name, english, french] of everyPokemon) {
        assert.ok(rules.find(name), name);
        assert.ok(english && french, name);
    }
    assert.equal(new Set(everyPokemon.map(([, , english]) => english)).size, everyPokemon.length);
});
