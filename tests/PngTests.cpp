#include "tools/ShinyTesting.hpp"

#include <algorithm>
#include <bit>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <random>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace ShinyTesting;
using Testing::expectEqual;
using Testing::expectTrue;

namespace {

using Bytes = std::vector<std::uint8_t>;

struct PngFile {
    std::string kind;
    Bytes bytes;
};

Bytes bytesOf(std::string_view hexadecimalDigits)
{
    Bytes bytes(hexadecimalDigits.size() / 2);
    for (std::size_t place = 0; place < bytes.size(); ++place) {
        std::from_chars(hexadecimalDigits.data() + 2 * place, hexadecimalDigits.data() + 2 * place + 2, bytes[place], 16);
    }
    return bytes;
}

// Each line is a kind of PNG file, then a file of this kind. They all hold the same picture.
std::vector<PngFile> everyKindOfPngFile()
{
    std::vector<PngFile> files;
    std::istringstream lines(contentOf("tests/data/png_files.txt"));
    for (std::string line; std::getline(lines, line);) {
        const std::size_t colon = line.find(": ");
        files.push_back({line.substr(0, colon), bytesOf(std::string_view(line).substr(colon + 2))});
    }
    return files;
}

Picture theirPicture()
{
    return pictureOf({{'#', "#000000"}, {'+', "#AAAAAA"}, {'o', "#FFFFFF"}}, {
        ".....####.....",
        "...##++++##...",
        "..#+++oo+++#..",
        ".#+++oooo+++#.",
        ".#+++oooo+++#.",
        "..#+++oo+++#..",
        "...##++++##...",
        ".....####.....",
    });
}

// The color of an invisible pixel can be anything.
bool looksTheSame(const Picture& picture, const Picture& other)
{
    return picture.width == other.width && picture.height == other.height
        && std::ranges::equal(picture.pixels, other.pixels, [](const Pixel& pixel, const Pixel& otherPixel) { return pixel == otherPixel || (pixel.isInvisible() && otherPixel.isInvisible()); });
}

bool isRefused(const Bytes& file)
{
    try {
        return pictureOf(file).pixels.empty();
    } catch (const PngError&) {
        return true;
    }
}

Picture pictureDrawnAtRandom(std::size_t width, std::size_t height, unsigned colorCount, std::mt19937& random)
{
    Picture picture{width, height, {}};
    while (picture.pixels.size() < width * height) {
        const auto pixel = std::bit_cast<Pixel>(static_cast<std::uint32_t>(random() % colorCount * 2'654'435'761U));
        picture.pixels.insert(picture.pixels.end(), std::min<std::size_t>(1 + random() % 9, width * height - picture.pixels.size()), pixel);
    }
    return picture;
}

std::uint32_t checkOf(std::span<const std::uint8_t> bytes)
{
    std::uint32_t check = 0xFFFFFFFF;
    for (const std::uint8_t byte : bytes) {
        check ^= byte;
        for (int bit = 0; bit < 8; ++bit) {
            check = check >> 1 ^ (check % 2 == 1 ? 0xEDB88320 : 0);
        }
    }
    return ~check;
}

// Without it, a file that was changed at random would always be refused because of its checks.
void writeTheChecksAgain(Bytes& file)
{
    std::size_t place = 8;
    while (place + 12 <= file.size()) {
        const std::size_t length = std::size_t{file[place]} << 24 | file[place + 1] << 16 | file[place + 2] << 8 | file[place + 3];
        if (length > file.size() - place - 12) {
            return;
        }
        const std::uint32_t check = checkOf(std::span(file).subspan(place + 4, 4 + length));
        for (std::size_t byte = 0; byte < 4; ++byte) {
            file[place + 8 + length + byte] = static_cast<std::uint8_t>(check >> (24 - 8 * byte));
        }
        place += 12 + length;
    }
}

}

TEST_CASE(everyKindOfPngFileIsRead)
{
    const std::vector<PngFile> files = everyKindOfPngFile();
    expectEqual(files.size(), std::size_t{26});
    for (const PngFile& file : files) {
        expectTrue(looksTheSame(pictureOf(file.bytes), theirPicture()), file.kind);
    }
}

TEST_CASE(aPictureComesBackFromItsPngFile)
{
    std::mt19937 random(1);
    for (const auto& [width, height] : {std::pair{1, 1}, {1, 40}, {40, 1}, {96, 96}, {300, 7}, {257, 129}}) {
        for (const unsigned colorCount : {1U, 2U, 30U, 1'000'000U}) {
            const Picture picture = pictureDrawnAtRandom(static_cast<std::size_t>(width), static_cast<std::size_t>(height), colorCount, random);
            expectTrue(pictureOf(pngFileOf(picture)) == picture, "every pixel is the same, even the invisible ones");
        }
    }
}

TEST_CASE(aSpriteMakesASmallPngFile)
{
    std::mt19937 random(1);
    const Picture picture = pictureDrawnAtRandom(96, 96, 30, random);
    expectTrue(pngFileOf(picture).size() < 96 * 96, "less than a byte for each pixel");
}

TEST_CASE(aFileThatIsNotAPngFileIsRefused)
{
    expectTrue(isRefused({}), "nothing");
    expectTrue(isRefused({'G', 'I', 'F', '8', '9', 'a', 1, 0, 1, 0}), "another kind of file");
}

TEST_CASE(aPngFileThatIsCutIsRefused)
{
    for (const PngFile& file : everyKindOfPngFile()) {
        for (std::size_t length = 0; length < file.bytes.size(); ++length) {
            expectTrue(isRefused(Bytes(file.bytes.begin(), file.bytes.begin() + static_cast<std::ptrdiff_t>(length))), file.kind);
        }
    }
}

// The library must refuse it or read something: the sanitizers of "make DEBUG=1 test" watch what it does.
TEST_CASE(aPngFileThatIsDamagedDoesNoHarm)
{
    std::mt19937 random(1);
    for (const PngFile& file : everyKindOfPngFile()) {
        for (int trial = 0; trial < 400; ++trial) {
            Bytes damaged = file.bytes;
            for (std::uint32_t change = 0; change <= trial % 3U; ++change) {
                damaged[8 + random() % (damaged.size() - 8)] = static_cast<std::uint8_t>(random());
            }
            writeTheChecksAgain(damaged);
            static_cast<void>(isRefused(damaged));
        }
    }
}
