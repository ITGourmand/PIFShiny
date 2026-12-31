import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { suite, test } from 'node:test';
import { pathToFileURL } from 'node:url';
import { crc32 } from 'node:zlib';

const { default: createModule } = await import(pathToFileURL(process.env.WEB_MODULE).href);
const library = await createModule();

const project = new URL('../../../', import.meta.url);
const contentOf = (path) => readFile(new URL(path, project), 'utf8');
const rules = new library.RuleBook(await contentOf('assets/SHINY_ZONES.rb') + await contentOf('assets/SHINY_ZONES_NOT_YET_IN_THE_GAME.rb'));

const foxText = `  FOX: {
    orange: "#CD5241 > #5A5A6A, #EE8329 > #837B94",
    black:  "#101010 > #101010",
    lends:  "#EE8329 > #837B94",
  },
`;
const fox = {
    pokemon: 'FOX',
    zones: [
        { name: 'orange', shades: [{ usual: '#CD5241', shiny: '#5A5A6A' }, { usual: '#EE8329', shiny: '#837B94' }] },
        { name: 'black', shades: [{ usual: '#101010', shiny: '#101010' }] },
    ],
    lends: [{ usual: '#EE8329', shiny: '#837B94' }],
};
const frog = { pokemon: 'FROG', zones: [{ name: 'green', shades: [{ usual: '#6AAC31', shiny: '#AC4173' }] }], lends: [] };

const levelsOf = (code) => [1, 3, 5].map((start) => parseInt(code.slice(start, start + 2), 16));
const pixelsOf = (codes) => Uint8ClampedArray.from(codes.flatMap((code) => [...levelsOf(code), 255]));
const codesOf = (pixels) => Array.from({ length: pixels.length / 4 }, (_, place) => `#${[0, 1, 2].map((level) => pixels[4 * place + level].toString(16).padStart(2, '0')).join('').toUpperCase()}`);

suite('rules', () => {
    test('a rule is a plain object, and a text of SHINY_ZONES.rb', () => {
        assert.deepEqual(library.readRule(foxText), fox);
        assert.equal(library.textOf(fox), foxText);
    });

    test('a text that is not a rule gives an Error', () => {
        assert.throws(() => library.readRule('FOX: {\n  orange: "#CD52"\n}'), { name: 'Error', message: 'line 2: a color like #EE8329 is missing before #CD52"' });
        assert.throws(() => library.textOf({ ...fox, lends: [{ usual: 'orange', shiny: '#837B94' }] }), Error);
        assert.throws(() => new library.RuleBook('SHINY_ZONES = { FOX }'), Error);
    });

    test('the book has the rules of the game', () => {
        assert.ok(rules.everyPokemon().length > 1500);
        assert.equal(rules.find('CHARIZARD').zones[0].name, 'orange');
        assert.equal(rules.find('CHARIZARDO'), null);
    });
});

suite('pictures', () => {
    test('a shiny half gives its colors', () => {
        const pixels = pixelsOf(['#EE8329', '#EE8329', '#6AAC31', '#6AAC31', '#101010']);
        assert.deepEqual(codesOf(library.shine(pixels, fox, frog, 'head')), ['#837B94', '#837B94', '#6AAC31', '#6AAC31', '#101010']);
        assert.deepEqual(codesOf(library.shine(pixels, fox, frog, 'body')), ['#EE8329', '#EE8329', '#AC4173', '#AC4173', '#101010']);
        assert.deepEqual(codesOf(library.shine(pixels, fox, frog, 'both')), ['#837B94', '#837B94', '#AC4173', '#AC4173', '#101010']);
    });

    test('what cannot be painted gives an Error', () => {
        assert.throws(() => library.shine(pixelsOf(['#EE8329']), fox, frog, 'tail'), /'head', 'body' or 'both'/);
        assert.throws(() => library.shine(new Uint8Array(5), fox, frog, 'head'), /four bytes/);
    });

    test('each pixel has the zone that it looks like', () => {
        const withAnEmptyZone = { ...fox, zones: [{ name: 'empty', shades: [] }, ...fox.zones] };
        const pixels = pixelsOf(['#6AAC31', '#EE8329', '#101010', '#EE8329']);
        const { zones, zoneOfEachPixel } = library.findTheZones(Uint8ClampedArray.from([...pixels, 0, 0, 0, 0]), withAnEmptyZone, frog);
        assert.deepEqual(zones, [{ half: 'body', place: 0 }, { half: 'head', place: 1 }, { half: 'head', place: 2 }]);
        assert.deepEqual([...zoneOfEachPixel], [1, 2, 3, 2, 0]);
    });

    test('a picture comes back from its PNG file', () => {
        const pixels = pixelsOf(['#EE8329', '#6AAC31', '#101010', '#EE8329', '#EE8329', '#EE8329']);
        const file = library.writePng(3, 2, pixels);
        assert.deepEqual(library.readPng(file), { width: 3, height: 2, pixels });
        assert.throws(() => library.readPng(file.subarray(0, 40)), /it ends too early/);
        assert.throws(() => library.writePng(3, 3, pixels), /do not fill the picture/);
    });

    // Here a size has 32 bits: these would make rows without any byte.
    test('a picture that is too large is refused', () => {
        for (const [width, height, bitsPerSample] of [[65536, 65536, 8], [2 ** 28, 1, 16], [0, 1, 8]]) {
            const file = library.writePng(1, 1, pixelsOf(['#EE8329']));
            const header = new DataView(file.buffer);
            header.setUint32(16, width);
            header.setUint32(20, height);
            header.setUint8(24, bitsPerSample);
            header.setUint32(29, crc32(file.subarray(12, 29)));
            assert.throws(() => library.readPng(file), /its size is not reasonable/);
        }
    });
});

// tests/SameAsTheGameTests.cpp does the same with the native library.
test('every sprite has the same shiny colors as in the game', async () => {
    const sprites = (await contentOf('tests/data/colors_of_the_game.txt')).trim().split('\n\n').map((lines) => lines.split('\n'));
    const fusionsOfTwo = sprites.filter(([names]) => !names.includes(','));
    assert.ok(fusionsOfTwo.length > 100);
    for (const [names, ...lines] of fusionsOfTwo) {
        const colors = lines.map((line) => line.split(/\s+/));
        const [head, body] = [names.split(' + ')[0], names.split(' + ').at(-1)].map((name) => rules.find(name));
        const pixels = pixelsOf(colors.flatMap(([usual, pixelCount]) => Array(Number(pixelCount)).fill(usual)));
        ['head', 'body', 'both'].forEach((halves, column) => {
            const shinies = codesOf(library.shine(pixels, head, body, halves));
            let place = 0;
            for (const color of colors) {
                assert.equal(shinies[place], color[2 + column], `${names}, ${color[0]}, ${halves}`);
                place += Number(color[1]);
            }
        });
    }
});
