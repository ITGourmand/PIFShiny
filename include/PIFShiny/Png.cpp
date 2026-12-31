#include "PIFShiny/Png.hpp"

#include "PIFShiny/Zlib.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>

namespace PIFShiny {

namespace {

constexpr std::array<std::uint8_t, 8> signature = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};

// With more pixels, the size of a row could go beyond 32 bits, which is all that WebAssembly has.
constexpr std::size_t mostPixels = std::size_t{1} << 25;

enum ColorType : std::uint8_t {
    Grey = 0,
    RedGreenBlue = 2,
    PaletteIndex = 3,
    GreyAndOpacity = 4,
    RedGreenBlueAndOpacity = 6,
};

std::uint32_t crc32(std::span<const std::uint8_t> bytes)
{
    static const std::array<std::uint32_t, 256> remainders = [] {
        std::array<std::uint32_t, 256> calculated{};
        for (std::uint32_t byte = 0; byte < calculated.size(); ++byte) {
            std::uint32_t remainder = byte;
            for (int bit = 0; bit < 8; ++bit) {
                remainder = remainder >> 1 ^ (remainder % 2 == 1 ? 0xEDB88320 : 0);
            }
            calculated[byte] = remainder;
        }
        return calculated;
    }();
    std::uint32_t check = 0xFFFFFFFF;
    for (const std::uint8_t byte : bytes) {
        check = remainders[(check ^ byte) & 0xFF] ^ check >> 8;
    }
    return ~check;
}

// ─── To read ─────────────────────────────────────────────────────────────────

[[noreturn]] void refuse(const std::string& reason)
{
    throw PngError("this PNG file cannot be read: " + reason);
}

std::uint32_t readFourBytes(std::span<const std::uint8_t> bytes)
{
    return std::uint32_t{bytes[0]} << 24 | std::uint32_t{bytes[1]} << 16 | std::uint32_t{bytes[2]} << 8 | bytes[3];
}

struct Chunk {
    std::string_view type;
    std::span<const std::uint8_t> content;
};

class ChunkReader {
public:
    explicit ChunkReader(std::span<const std::uint8_t> file)
        : rest(file)
    {
        if (rest.size() < signature.size() || !std::ranges::equal(rest.first(signature.size()), signature)) {
            refuse("it is not a PNG file");
        }
        rest = rest.subspan(signature.size());
    }

    // A chunk is the length of its content, its type, its content, then a check of the last two.
    Chunk readTheNextChunk()
    {
        const std::size_t length = readFourBytes(take(4));
        if (length > rest.size()) {
            refuse("it ends too early");
        }
        const std::span<const std::uint8_t> typeAndContent = take(4 + length);
        if (readFourBytes(take(4)) != crc32(typeAndContent)) {
            refuse("it is damaged");
        }
        return {{reinterpret_cast<const char*>(typeAndContent.data()), 4}, typeAndContent.subspan(4)};
    }

private:
    std::span<const std::uint8_t> take(std::size_t byteCount)
    {
        if (byteCount > rest.size()) {
            refuse("it ends too early");
        }
        const std::span<const std::uint8_t> taken = rest.first(byteCount);
        rest = rest.subspan(byteCount);
        return taken;
    }

    std::span<const std::uint8_t> rest;
};

struct Header {
    std::size_t width = 0;
    std::size_t height = 0;
    std::size_t bitsPerSample = 0;
    std::uint8_t colorType = Grey;
    bool isInterlaced = false;

    [[nodiscard]] std::size_t samplesPerPixel() const
    {
        switch (colorType) {
        case GreyAndOpacity: return 2;
        case RedGreenBlue: return 3;
        case RedGreenBlueAndOpacity: return 4;
        default: return 1;
        }
    }

    [[nodiscard]] std::size_t bitsPerPixel() const { return samplesPerPixel() * bitsPerSample; }
    [[nodiscard]] std::size_t bytesPerRow(std::size_t pixelCount) const { return (pixelCount * bitsPerPixel() + 7) / 8; }
};

bool existsWith(std::uint8_t colorType, std::size_t bitsPerSample)
{
    switch (colorType) {
    case Grey: return bitsPerSample == 1 || bitsPerSample == 2 || bitsPerSample == 4 || bitsPerSample == 8 || bitsPerSample == 16;
    case PaletteIndex: return bitsPerSample == 1 || bitsPerSample == 2 || bitsPerSample == 4 || bitsPerSample == 8;
    case RedGreenBlue:
    case GreyAndOpacity:
    case RedGreenBlueAndOpacity: return bitsPerSample == 8 || bitsPerSample == 16;
    default: return false;
    }
}

Header readTheHeader(const Chunk& chunk)
{
    if (chunk.type != "IHDR" || chunk.content.size() != 13) {
        refuse("it has no header");
    }
    Header header;
    header.width = readFourBytes(chunk.content);
    header.height = readFourBytes(chunk.content.subspan(4));
    header.bitsPerSample = chunk.content[8];
    header.colorType = chunk.content[9];
    header.isInterlaced = chunk.content[12] == 1;
    if (header.width == 0 || header.height == 0 || header.width > mostPixels / header.height) {
        refuse("its size is not reasonable");
    }
    if (!existsWith(header.colorType, header.bitsPerSample) || chunk.content[10] != 0 || chunk.content[11] != 0 || chunk.content[12] > 1) {
        refuse("its header is wrong");
    }
    return header;
}

// An interlaced picture is stored as seven smaller ones, that each hold some of its pixels.
struct Pass {
    std::size_t left;
    std::size_t top;
    std::size_t horizontalStep;
    std::size_t verticalStep;

    [[nodiscard]] std::size_t width(const Header& header) const { return (header.width + horizontalStep - 1 - left) / horizontalStep; }
    [[nodiscard]] std::size_t height(const Header& header) const { return (header.height + verticalStep - 1 - top) / verticalStep; }
    // Before each row, a byte says how it was filtered.
    [[nodiscard]] std::size_t byteCount(const Header& header) const { return width(header) == 0 ? 0 : height(header) * (1 + header.bytesPerRow(width(header))); }
};

constexpr std::array<Pass, 1> onlyPass = {{{0, 0, 1, 1}}};
constexpr std::array<Pass, 7> interlacedPasses = {{{0, 0, 8, 8}, {4, 0, 8, 8}, {0, 4, 4, 8}, {2, 0, 4, 4}, {0, 2, 2, 4}, {1, 0, 2, 2}, {0, 1, 1, 2}}};

std::span<const Pass> passesOf(const Header& header)
{
    return header.isInterlaced ? std::span<const Pass>(interlacedPasses) : std::span<const Pass>(onlyPass);
}

// The one of the three that is the closest to left + above - aboveLeft.
std::uint8_t closestNeighbour(int left, int above, int aboveLeft)
{
    const int leftGap = std::abs(above - aboveLeft);
    const int aboveGap = std::abs(left - aboveLeft);
    const int aboveLeftGap = std::abs(left + above - 2 * aboveLeft);
    const int leftOrAbove = leftGap <= aboveGap ? left : above;
    return static_cast<std::uint8_t>(std::min(leftGap, aboveGap) <= aboveLeftGap ? leftOrAbove : aboveLeft);
}

// A row holds what must be added to its neighbours: the bytes of the pixel on its left and those of the row above.
void addTheNeighbours(std::uint8_t filter, std::span<std::uint8_t> row, std::span<const std::uint8_t> rowAbove, std::size_t bytesPerPixel)
{
    const auto addToEachByte = [&](const auto& neighbour) {
        for (std::size_t place = 0; place < bytesPerPixel; ++place) {
            row[place] += neighbour(0, rowAbove[place], 0);
        }
        for (std::size_t place = bytesPerPixel; place < row.size(); ++place) {
            row[place] += neighbour(row[place - bytesPerPixel], rowAbove[place], rowAbove[place - bytesPerPixel]);
        }
    };
    switch (filter) {
    case 0: return;
    case 1: return addToEachByte([](int left, int, int) { return static_cast<std::uint8_t>(left); });
    case 2: return addToEachByte([](int, int above, int) { return static_cast<std::uint8_t>(above); });
    case 3: return addToEachByte([](int left, int above, int) { return static_cast<std::uint8_t>((left + above) / 2); });
    case 4: return addToEachByte(closestNeighbour);
    default: refuse("one of its rows is damaged");
    }
}

class PixelReader {
public:
    PixelReader(const Header& itsHeader, std::span<const std::uint8_t> paletteColors, std::span<const std::uint8_t> transparency)
        : header(itsHeader)
    {
        if (header.colorType == PaletteIndex) {
            readThePalette(paletteColors, transparency);
        } else {
            readTheInvisibleColor(transparency);
        }
    }

    // Gives the pixels of a row, one place out of step.
    void readARow(std::span<const std::uint8_t> row, std::span<Pixel> places, std::size_t step) const
    {
        const bool holdsPixels = header.colorType == RedGreenBlueAndOpacity && header.bitsPerSample == 8 && step == 1;
        if (holdsPixels) {
            std::memcpy(places.data(), row.data(), row.size());
            return;
        }
        for (std::size_t column = 0; column * step < places.size(); ++column) {
            places[column * step] = readAPixel(row, column);
        }
    }

private:
    [[nodiscard]] Pixel readAPixel(std::span<const std::uint8_t> row, std::size_t column) const
    {
        const std::size_t firstSample = column * header.samplesPerPixel();
        if (header.colorType == PaletteIndex) {
            const std::size_t index = readASample(row, firstSample);
            return index < palette.size() ? palette[index] : Pixel{{}, 255};
        }
        const bool isGrey = header.samplesPerPixel() < 3;
        const std::array<std::uint32_t, 3> samples = {
            readASample(row, firstSample),
            readASample(row, isGrey ? firstSample : firstSample + 1),
            readASample(row, isGrey ? firstSample : firstSample + 2),
        };
        const bool hasOpacity = header.colorType == GreyAndOpacity || header.colorType == RedGreenBlueAndOpacity;
        const std::uint8_t opacity = hasOpacity ? levelOf(readASample(row, firstSample + (isGrey ? 1 : 3))) : samples == invisibleColor ? std::uint8_t{0} : std::uint8_t{255};
        return {{levelOf(samples[0]), levelOf(samples[1]), levelOf(samples[2])}, opacity};
    }

    void readThePalette(std::span<const std::uint8_t> colors, std::span<const std::uint8_t> opacities)
    {
        for (std::size_t index = 0; index < colors.size() / 3; ++index) {
            const std::uint8_t opacity = index < opacities.size() ? opacities[index] : std::uint8_t{255};
            palette.push_back({{colors[3 * index], colors[3 * index + 1], colors[3 * index + 2]}, opacity});
        }
    }

    // A picture without opacity can have one invisible color.
    void readTheInvisibleColor(std::span<const std::uint8_t> samples)
    {
        const auto sampleAt = [&](std::size_t place) { return std::uint32_t{samples[2 * place]} << 8 | samples[2 * place + 1]; };
        if (header.colorType == Grey && samples.size() >= 2) {
            invisibleColor = {sampleAt(0), sampleAt(0), sampleAt(0)};
        } else if (header.colorType == RedGreenBlue && samples.size() >= 6) {
            invisibleColor = {sampleAt(0), sampleAt(1), sampleAt(2)};
        }
    }

    [[nodiscard]] std::uint32_t readASample(std::span<const std::uint8_t> row, std::size_t place) const
    {
        if (header.bitsPerSample == 8) {
            return row[place];
        }
        if (header.bitsPerSample == 16) {
            return std::uint32_t{row[2 * place]} << 8 | row[2 * place + 1];
        }
        const std::size_t samplesPerByte = 8 / header.bitsPerSample;
        const std::size_t samplesAfterIt = samplesPerByte - 1 - place % samplesPerByte;
        return static_cast<std::uint32_t>(row[place / samplesPerByte] >> samplesAfterIt * header.bitsPerSample) & highestSample();
    }

    [[nodiscard]] std::uint32_t highestSample() const { return (std::uint32_t{1} << header.bitsPerSample) - 1; }

    [[nodiscard]] std::uint8_t levelOf(std::uint32_t sample) const
    {
        return static_cast<std::uint8_t>(header.bitsPerSample == 16 ? sample >> 8 : sample * 255 / highestSample());
    }

    Header header;
    std::vector<Pixel> palette;
    std::optional<std::array<std::uint32_t, 3>> invisibleColor;
};

Picture drawThePixels(const Header& header, std::vector<std::uint8_t> filteredRows, const PixelReader& pixelReader)
{
    Picture picture{header.width, header.height, std::vector<Pixel>(header.width * header.height)};
    const std::size_t bytesPerPixel = std::max<std::size_t>(header.bitsPerPixel() / 8, 1);
    std::span<std::uint8_t> rest = filteredRows;
    for (const Pass& pass : passesOf(header)) {
        const std::size_t width = pass.width(header);
        const std::size_t bytesPerRow = header.bytesPerRow(width);
        const std::vector<std::uint8_t> nothingAbove(bytesPerRow);
        std::span<const std::uint8_t> rowAbove = nothingAbove;
        for (std::size_t line = 0; width > 0 && line < pass.height(header); ++line) {
            const std::uint8_t filter = rest.front();
            const std::span<std::uint8_t> row = rest.subspan(1, bytesPerRow);
            addTheNeighbours(filter, row, rowAbove, bytesPerPixel);
            const std::size_t startOfTheLine = (pass.top + line * pass.verticalStep) * header.width;
            pixelReader.readARow(row, std::span(picture.pixels).subspan(startOfTheLine + pass.left, header.width - pass.left), pass.horizontalStep);
            rowAbove = row;
            rest = rest.subspan(1 + bytesPerRow);
        }
    }
    return picture;
}

std::vector<std::uint8_t> decompressTheRows(const Header& header, std::span<const std::uint8_t> compressedRows)
{
    std::size_t byteCount = 0;
    for (const Pass& pass : passesOf(header)) {
        byteCount += pass.byteCount(header);
    }
    std::vector<std::uint8_t> rows;
    try {
        rows = decompress(compressedRows, byteCount);
    } catch (const ZlibError& error) {
        refuse(error.what());
    }
    if (rows.size() != byteCount) {
        refuse("some of its rows are missing");
    }
    return rows;
}

// ─── To write ────────────────────────────────────────────────────────────────

void writeFourBytes(std::vector<std::uint8_t>& file, std::size_t number)
{
    for (const int shift : {24, 16, 8, 0}) {
        file.push_back(static_cast<std::uint8_t>(number >> shift));
    }
}

void writeAChunk(std::vector<std::uint8_t>& file, std::string_view type, std::span<const std::uint8_t> content)
{
    writeFourBytes(file, content.size());
    const std::size_t startOfTheType = file.size();
    file.insert(file.end(), type.begin(), type.end());
    file.insert(file.end(), content.begin(), content.end());
    writeFourBytes(file, crc32(std::span(file).subspan(startOfTheType)));
}

std::vector<std::uint8_t> headerOf(const Picture& picture)
{
    std::vector<std::uint8_t> header;
    writeFourBytes(header, picture.width);
    writeFourBytes(header, picture.height);
    header.insert(header.end(), {8, RedGreenBlueAndOpacity, 0, 0, 0});
    return header;
}

std::vector<std::uint8_t> rowsOf(const Picture& picture)
{
    constexpr std::uint8_t withoutFilter = 0;
    std::vector<std::uint8_t> rows;
    rows.reserve(picture.height * (1 + picture.width * sizeof(Pixel)));
    for (std::size_t place = 0; place < picture.pixels.size(); ++place) {
        if (place % picture.width == 0) {
            rows.push_back(withoutFilter);
        }
        const Pixel& pixel = picture.pixels[place];
        rows.insert(rows.end(), {pixel.levels.red, pixel.levels.green, pixel.levels.blue, pixel.opacity});
    }
    return rows;
}

}

Picture pictureOf(std::span<const std::uint8_t> pngFile)
{
    ChunkReader chunks(pngFile);
    const Header header = readTheHeader(chunks.readTheNextChunk());
    std::span<const std::uint8_t> palette;
    std::span<const std::uint8_t> transparency;
    std::vector<std::uint8_t> compressedRows;
    for (Chunk chunk = chunks.readTheNextChunk(); chunk.type != "IEND"; chunk = chunks.readTheNextChunk()) {
        if (chunk.type == "PLTE") {
            palette = chunk.content;
        } else if (chunk.type == "tRNS") {
            transparency = chunk.content;
        } else if (chunk.type == "IDAT") {
            compressedRows.insert(compressedRows.end(), chunk.content.begin(), chunk.content.end());
        }
    }
    return drawThePixels(header, decompressTheRows(header, compressedRows), PixelReader(header, palette, transparency));
}

std::vector<std::uint8_t> pngFileOf(const Picture& picture)
{
    std::vector<std::uint8_t> file(signature.begin(), signature.end());
    writeAChunk(file, "IHDR", headerOf(picture));
    writeAChunk(file, "IDAT", compress(rowsOf(picture)));
    writeAChunk(file, "IEND", {});
    return file;
}

}
