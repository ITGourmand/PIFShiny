#include "PIFShiny/Zlib.hpp"

#include <algorithm>
#include <array>
#include <utility>

namespace PIFShiny {

namespace {

constexpr int longestCode = 15;
constexpr std::size_t farthestCopy = 32'768;
constexpr std::size_t longestCopy = 258;

// ─── The symbols ─────────────────────────────────────────────────────────────

// Below 256, a symbol is a byte. Above, it is the length of a copy of bytes that were already given.
constexpr std::uint32_t endOfTheBlock = 256;
constexpr std::uint32_t firstLengthSymbol = 257;

// A symbol gives the smallest value of a range, and some bits after it say which value it is.
struct ValueRange {
    std::uint16_t smallest;
    std::uint8_t extraBits;
};

constexpr std::array<ValueRange, 29> lengthRanges = {{
    {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {8, 0}, {9, 0}, {10, 0}, {11, 1}, {13, 1}, {15, 1}, {17, 1}, {19, 2}, {23, 2}, {27, 2},
    {31, 2}, {35, 3}, {43, 3}, {51, 3}, {59, 3}, {67, 4}, {83, 4}, {99, 4}, {115, 4}, {131, 5}, {163, 5}, {195, 5}, {227, 5}, {258, 0},
}};

constexpr std::array<ValueRange, 30> distanceRanges = {{
    {1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 1}, {7, 1}, {9, 2}, {13, 2}, {17, 3}, {25, 3}, {33, 4}, {49, 4}, {65, 5}, {97, 5}, {129, 6},
    {193, 6}, {257, 7}, {385, 7}, {513, 8}, {769, 8}, {1025, 9}, {1537, 9}, {2049, 10}, {3073, 10}, {4097, 11}, {6145, 11}, {8193, 12},
    {12289, 12}, {16385, 13}, {24577, 13},
}};

std::vector<std::uint8_t> codeLengthsWithoutTable()
{
    std::vector<std::uint8_t> lengths(288, 8);
    std::fill(lengths.begin() + 144, lengths.begin() + 256, std::uint8_t{9});
    std::fill(lengths.begin() + 256, lengths.begin() + 280, std::uint8_t{7});
    return lengths;
}

std::uint32_t reversed(std::uint32_t code, int length)
{
    std::uint32_t reversedCode = 0;
    for (int bit = 0; bit < length; ++bit) {
        reversedCode |= ((code >> bit) & 1U) << (length - 1 - bit);
    }
    return reversedCode;
}

// The codes that these lengths give to the symbols, first bit first. The shorter codes come before the longer ones, and
// the symbols of one length are in order.
std::vector<std::uint32_t> codesOf(std::span<const std::uint8_t> lengths)
{
    std::array<std::uint32_t, longestCode + 1> symbolCount{};
    for (const std::uint8_t length : lengths) {
        ++symbolCount[length];
    }
    std::array<std::uint32_t, longestCode + 1> nextCode{};
    for (std::size_t length = 2; length <= longestCode; ++length) {
        nextCode[length] = (nextCode[length - 1] + symbolCount[length - 1]) * 2;
    }
    std::vector<std::uint32_t> codes(lengths.size());
    for (std::size_t symbol = 0; symbol < lengths.size(); ++symbol) {
        if (lengths[symbol] > 0) {
            codes[symbol] = reversed(nextCode[lengths[symbol]]++, lengths[symbol]);
        }
    }
    return codes;
}

// ─── To decompress ───────────────────────────────────────────────────────────

[[noreturn]] void refuseDamagedBytes()
{
    throw ZlibError("the compressed bytes are damaged");
}

class BitReader {
public:
    explicit BitReader(std::span<const std::uint8_t> itsBytes)
        : bytes(itsBytes)
    {
    }

    // The bits that come after the end are 0.
    std::uint32_t lookAt(int bitCount)
    {
        while (waitingBitCount < bitCount && nextByte < bytes.size()) {
            waitingBits |= std::uint64_t{bytes[nextByte]} << waitingBitCount;
            waitingBitCount += 8;
            ++nextByte;
        }
        return static_cast<std::uint32_t>(waitingBits & ((std::uint64_t{1} << bitCount) - 1));
    }

    void skip(int bitCount)
    {
        if (bitCount > waitingBitCount) {
            refuseDamagedBytes();
        }
        waitingBits >>= bitCount;
        waitingBitCount -= bitCount;
    }

    std::uint32_t read(int bitCount)
    {
        const std::uint32_t bits = lookAt(bitCount);
        skip(bitCount);
        return bits;
    }

    void skipToTheNextByte() { skip(waitingBitCount % 8); }

private:
    std::span<const std::uint8_t> bytes;
    std::size_t nextByte = 0;
    std::uint64_t waitingBits = 0;
    int waitingBitCount = 0;
};

// Finds the symbol of a code with a table that has an answer for every possible series of bits.
class CodeReader {
public:
    explicit CodeReader(std::span<const std::uint8_t> lengths)
        : longestLength(std::ranges::max(lengths))
        , answers(std::size_t{1} << longestLength)
    {
        refuseTooManyCodes(lengths);
        const std::vector<std::uint32_t> codes = codesOf(lengths);
        for (std::size_t symbol = 0; symbol < lengths.size(); ++symbol) {
            const std::uint8_t length = lengths[symbol];
            for (std::size_t bits = codes[symbol]; length > 0 && bits < answers.size(); bits += std::size_t{1} << length) {
                answers[bits] = {static_cast<std::uint16_t>(symbol), length};
            }
        }
    }

    std::uint32_t readASymbol(BitReader& reader) const
    {
        const Answer answer = answers[reader.lookAt(longestLength)];
        if (answer.length == 0) {
            refuseDamagedBytes();
        }
        reader.skip(answer.length);
        return answer.symbol;
    }

private:
    struct Answer {
        std::uint16_t symbol = 0;
        std::uint8_t length = 0;
    };

    // A code of length n takes one part out of 2ⁿ of all the series of bits.
    static void refuseTooManyCodes(std::span<const std::uint8_t> lengths)
    {
        std::size_t takenSeries = 0;
        for (const std::uint8_t length : lengths) {
            takenSeries += length > 0 ? std::size_t{1} << (longestCode - length) : 0;
        }
        if (takenSeries > std::size_t{1} << longestCode) {
            refuseDamagedBytes();
        }
    }

    int longestLength;
    std::vector<Answer> answers;
};

class Decompressor {
public:
    Decompressor(std::span<const std::uint8_t> compressedBytes, std::size_t itsMostBytes)
        : reader(compressedBytes)
        , mostBytes(itsMostBytes)
    {
        constexpr std::size_t mostBytesPerCompressedByte = 1032;
        output.reserve(std::min(mostBytes / mostBytesPerCompressedByte, compressedBytes.size()) * mostBytesPerCompressedByte);
    }

    std::vector<std::uint8_t> readEveryBlock()
    {
        readTheHeader();
        bool isTheLast = false;
        while (!isTheLast) {
            isTheLast = reader.read(1) == 1;
            readABlock(reader.read(2));
        }
        return std::move(output);
    }

private:
    void readTheHeader()
    {
        constexpr std::uint32_t deflate = 8;
        const std::uint32_t method = reader.read(8) & 0x0F;
        const bool hasADictionary = (reader.read(8) & 0x20) != 0;
        if (method != deflate || hasADictionary) {
            refuseDamagedBytes();
        }
    }

    void readABlock(std::uint32_t kind)
    {
        switch (kind) {
        case 0: return readBytesAsTheyAre();
        case 1: return readSymbols(CodeReader(codeLengthsWithoutTable()), CodeReader(std::vector<std::uint8_t>(30, 5)));
        case 2: return readSymbolsAfterTheirTable();
        default: refuseDamagedBytes();
        }
    }

    void readBytesAsTheyAre()
    {
        reader.skipToTheNextByte();
        const std::uint32_t byteCount = reader.read(16);
        const std::uint32_t check = reader.read(16);
        if ((byteCount ^ check) != 0xFFFF) {
            refuseDamagedBytes();
        }
        for (std::uint32_t byte = 0; byte < byteCount; ++byte) {
            give(static_cast<std::uint8_t>(reader.read(8)));
        }
    }

    // The lengths of the codes are themselves written with codes.
    void readSymbolsAfterTheirTable()
    {
        constexpr std::array<std::uint8_t, 19> orderOfTheFirstLengths = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
        const std::size_t symbolCount = reader.read(5) + 257;
        const std::size_t distanceCount = reader.read(5) + 1;
        const std::size_t firstLengthCount = reader.read(4) + 4;
        std::vector<std::uint8_t> firstLengths(orderOfTheFirstLengths.size());
        for (std::size_t place = 0; place < firstLengthCount; ++place) {
            firstLengths[orderOfTheFirstLengths[place]] = static_cast<std::uint8_t>(reader.read(3));
        }
        const std::vector<std::uint8_t> lengths = readLengths(CodeReader(firstLengths), symbolCount + distanceCount);
        const auto everyLength = std::span(lengths);
        readSymbols(CodeReader(everyLength.first(symbolCount)), CodeReader(everyLength.subspan(symbolCount)));
    }

    std::vector<std::uint8_t> readLengths(const CodeReader& codes, std::size_t count)
    {
        std::vector<std::uint8_t> lengths;
        while (lengths.size() < count) {
            const std::uint32_t symbol = codes.readASymbol(reader);
            if (symbol < 16) {
                lengths.push_back(static_cast<std::uint8_t>(symbol));
            } else if (symbol == 16) {
                if (lengths.empty()) {
                    refuseDamagedBytes();
                }
                lengths.insert(lengths.end(), reader.read(2) + 3, std::uint8_t{lengths.back()});
            } else {
                const std::uint32_t zeroCount = symbol == 17 ? reader.read(3) + 3 : reader.read(7) + 11;
                lengths.insert(lengths.end(), zeroCount, std::uint8_t{0});
            }
        }
        if (lengths.size() > count) {
            refuseDamagedBytes();
        }
        return lengths;
    }

    void readSymbols(const CodeReader& symbols, const CodeReader& distances)
    {
        for (std::uint32_t symbol = symbols.readASymbol(reader); symbol != endOfTheBlock; symbol = symbols.readASymbol(reader)) {
            if (symbol < endOfTheBlock) {
                give(static_cast<std::uint8_t>(symbol));
            } else {
                const std::size_t length = readAValue(lengthRanges, symbol - firstLengthSymbol);
                const std::size_t distance = readAValue(distanceRanges, distances.readASymbol(reader));
                copy(length, distance);
            }
        }
    }

    std::size_t readAValue(std::span<const ValueRange> ranges, std::uint32_t rangeNumber)
    {
        if (rangeNumber >= ranges.size()) {
            refuseDamagedBytes();
        }
        return ranges[rangeNumber].smallest + reader.read(ranges[rangeNumber].extraBits);
    }

    // A copy may take bytes that it has just given: it then repeats them.
    void copy(std::size_t length, std::size_t distance)
    {
        const std::size_t start = output.size();
        if (distance > start || length > mostBytes - start) {
            refuseDamagedBytes();
        }
        output.resize(start + length);
        for (std::size_t place = start; place < start + length; ++place) {
            output[place] = output[place - distance];
        }
    }

    void give(std::uint8_t byte)
    {
        if (output.size() == mostBytes) {
            refuseDamagedBytes();
        }
        output.push_back(byte);
    }

    BitReader reader;
    std::size_t mostBytes;
    std::vector<std::uint8_t> output;
};

// ─── To compress ─────────────────────────────────────────────────────────────

class BitWriter {
public:
    void write(std::uint32_t bits, int bitCount)
    {
        waitingBits |= std::uint64_t{bits} << waitingBitCount;
        waitingBitCount += bitCount;
        while (waitingBitCount >= 8) {
            writeAWaitingByte();
        }
    }

    // Fills the last byte with zeros, and gives all the bytes.
    std::vector<std::uint8_t> finish()
    {
        if (waitingBitCount > 0) {
            writeAWaitingByte();
        }
        return std::move(bytes);
    }

private:
    void writeAWaitingByte()
    {
        bytes.push_back(static_cast<std::uint8_t>(waitingBits));
        waitingBits >>= 8;
        waitingBitCount = std::max(waitingBitCount - 8, 0);
    }

    std::vector<std::uint8_t> bytes;
    std::uint64_t waitingBits = 0;
    int waitingBitCount = 0;
};

// Writes a single block: each byte, or a copy when the same bytes came not long ago.
class Compressor {
public:
    explicit Compressor(std::span<const std::uint8_t> itsBytes)
        : bytes(itsBytes)
    {
    }

    std::vector<std::uint8_t> writeEverything()
    {
        writer.write(0x78, 8);
        writer.write(0x01, 8);
        writer.write(1, 1);
        writer.write(1, 2);
        while (position < bytes.size()) {
            writeTheNextBytes();
        }
        writeASymbol(endOfTheBlock);
        return writer.finish();
    }

private:
    static constexpr std::size_t shortestCopy = 4;
    static constexpr std::size_t nowhere = ~std::size_t{0};
    static constexpr int bitsOfAnIndex = 15;

    void writeTheNextBytes()
    {
        const std::size_t earlierPosition = lastPositionOfTheNextBytes();
        const std::size_t length = lengthOfTheSameBytesAt(earlierPosition);
        if (length < shortestCopy) {
            writeASymbol(bytes[position]);
            ++position;
        } else {
            writeACopy(length, position - earlierPosition);
            position += length;
        }
    }

    // Remembers this position for the next time.
    std::size_t lastPositionOfTheNextBytes()
    {
        if (bytes.size() - position < shortestCopy) {
            return nowhere;
        }
        const std::uint32_t fourBytes = bytes[position] | bytes[position + 1] << 8 | bytes[position + 2] << 16 | std::uint32_t{bytes[position + 3]} << 24;
        const std::uint32_t index = fourBytes * 0x9E3779B1U >> (32 - bitsOfAnIndex);
        return std::exchange(lastPositions[index], position);
    }

    std::size_t lengthOfTheSameBytesAt(std::size_t earlierPosition) const
    {
        if (earlierPosition == nowhere || position - earlierPosition > farthestCopy) {
            return 0;
        }
        const std::span<const std::uint8_t> nextBytes = bytes.subspan(position, std::min(longestCopy, bytes.size() - position));
        const std::span<const std::uint8_t> earlierBytes = bytes.subspan(earlierPosition, nextBytes.size());
        return static_cast<std::size_t>(std::ranges::mismatch(nextBytes, earlierBytes).in1 - nextBytes.begin());
    }

    void writeASymbol(std::uint32_t symbol) { writer.write(codes[symbol], lengths[symbol]); }

    void writeACopy(std::size_t length, std::size_t distance)
    {
        constexpr int lengthOfADistanceCode = 5;
        const std::uint32_t lengthRange = rangeOf(length, lengthRanges);
        writeASymbol(firstLengthSymbol + lengthRange);
        writeExtraBits(length, lengthRanges[lengthRange]);
        const std::uint32_t distanceRange = rangeOf(distance, distanceRanges);
        writer.write(reversed(distanceRange, lengthOfADistanceCode), lengthOfADistanceCode);
        writeExtraBits(distance, distanceRanges[distanceRange]);
    }

    static std::uint32_t rangeOf(std::size_t value, std::span<const ValueRange> ranges)
    {
        const auto nextRange = std::ranges::upper_bound(ranges, value, {}, &ValueRange::smallest);
        return static_cast<std::uint32_t>(nextRange - ranges.begin()) - 1;
    }

    void writeExtraBits(std::size_t value, ValueRange range) { writer.write(static_cast<std::uint32_t>(value - range.smallest), range.extraBits); }

    std::span<const std::uint8_t> bytes;
    std::size_t position = 0;
    std::vector<std::size_t> lastPositions = std::vector<std::size_t>(std::size_t{1} << bitsOfAnIndex, nowhere);
    std::vector<std::uint8_t> lengths = codeLengthsWithoutTable();
    std::vector<std::uint32_t> codes = codesOf(lengths);
    BitWriter writer;
};

std::uint32_t adler32(std::span<const std::uint8_t> bytes)
{
    constexpr std::uint32_t largestPrimeBelow65536 = 65'521;
    std::uint32_t sum = 1;
    std::uint32_t sumOfTheSums = 0;
    for (const std::uint8_t byte : bytes) {
        sum = (sum + byte) % largestPrimeBelow65536;
        sumOfTheSums = (sumOfTheSums + sum) % largestPrimeBelow65536;
    }
    return sumOfTheSums << 16 | sum;
}

}

std::vector<std::uint8_t> decompress(std::span<const std::uint8_t> compressedBytes, std::size_t mostBytes)
{
    return Decompressor(compressedBytes, mostBytes).readEveryBlock();
}

std::vector<std::uint8_t> compress(std::span<const std::uint8_t> bytes)
{
    std::vector<std::uint8_t> compressedBytes = Compressor(bytes).writeEverything();
    const std::uint32_t check = adler32(bytes);
    for (const int shift : {24, 16, 8, 0}) {
        compressedBytes.push_back(static_cast<std::uint8_t>(check >> shift));
    }
    return compressedBytes;
}

}
