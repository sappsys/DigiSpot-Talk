// Unit tests for the FEC, CRC and hash helpers shared by the DMR, YSF, M17
// and D-STAR modes. Random payloads use a fixed seed so runs are repeatable.

#include <QtTest>

#include <cstdint>
#include <cstring>
#include <random>
#include <vector>

#include "cbptc19696.h"
#include "cgolay2087.h"
#include "chamming.h"
#include "crs129.h"
#include "Golay24128.h"
#include "CRCenc.h"
#include "SHA256.h"
#include "M17Convolution.h"
#include "YSFFICH.h"
#include "settingsimport.h"
#include "updateswap.h"

namespace {

constexpr uint32_t kSeed = 0x0D5A2026u;

void flipBit(uint8_t *buf, uint32_t bit)
{
    buf[bit >> 3] ^= uint8_t(0x80u >> (bit & 7u));
}

QByteArray hex(const uint8_t *p, int n)
{
    return QByteArray(reinterpret_cast<const char *>(p), n).toHex();
}

// Independent bit-by-bit reference CRCs, used to cross-check the table code.
uint16_t refCrc16Reflected(const uint8_t *p, size_t n, uint16_t init, uint16_t xorOut)
{
    uint16_t crc = init;
    for (size_t i = 0; i < n; ++i) {
        crc ^= p[i];
        for (int b = 0; b < 8; ++b)
            crc = (crc & 1u) ? uint16_t((crc >> 1) ^ 0x8408u) : uint16_t(crc >> 1);
    }
    return crc ^ xorOut;
}

uint16_t refCrc16Normal(const uint8_t *p, size_t n, uint16_t init, uint16_t xorOut)
{
    uint16_t crc = init;
    for (size_t i = 0; i < n; ++i) {
        crc ^= uint16_t(p[i]) << 8;
        for (int b = 0; b < 8; ++b)
            crc = (crc & 0x8000u) ? uint16_t((crc << 1) ^ 0x1021u) : uint16_t(crc << 1);
    }
    return crc ^ xorOut;
}

uint8_t refCrc8(const uint8_t *p, size_t n)
{
    uint8_t crc = 0;
    for (size_t i = 0; i < n; ++i) {
        crc ^= p[i];
        for (int b = 0; b < 8; ++b)
            crc = (crc & 0x80u) ? uint8_t((crc << 1) ^ 0x07u) : uint8_t(crc << 1);
    }
    return crc;
}

// Map a BPTC(196,96) raw bit index to its bit position in the 33-byte DMR burst.
uint32_t bptcRawToBurstBit(uint32_t raw)
{
    if (raw < 98u)
        return raw;
    if (raw < 100u)
        return 20u * 8u + 6u + (raw - 98u);
    return 21u * 8u + (raw - 100u);
}

struct HammingCode {
    const char *name;
    int n;
    int k;
    void (*encode)(bool *);
    bool (*decode)(bool *);
    // True when decode() returns true for a clean word (the 16114 / 17123
    // "check" variants); false when it returns true only after a correction.
    bool trueMeansValid;
};

const HammingCode kHammingCodes[] = {
    {"15113_1", 15, 11, &CHamming::encode15113_1, &CHamming::decode15113_1, false},
    {"15113_2", 15, 11, &CHamming::encode15113_2, &CHamming::decode15113_2, false},
    {"1393",    13,  9, &CHamming::encode1393,    &CHamming::decode1393,    false},
    {"1063",    10,  6, &CHamming::encode1063,    &CHamming::decode1063,    false},
    {"16114",   16, 11, &CHamming::encode16114,   &CHamming::decode16114,   true},
    {"17123",   17, 12, &CHamming::encode17123,   &CHamming::decode17123,   true},
};

} // namespace

class TestCodecs : public QObject
{
    Q_OBJECT

private slots:
    void settings_importsDroidStarExport();
    void update_replacesFiles();
    void update_rollsBackOnFailure();
    // SHA-256
    void sha256_knownAnswers_data();
    void sha256_knownAnswers();
    void sha256_millionA();
    void sha256_incrementalMatchesOneShot();

    // CRCs
    void crcCcitt161_checkValue();
    void crcCcitt161_matchesReference();
    void crcCcitt162_checkValue();
    void crcCcitt162_matchesReference();
    void crcCcitt_detectsSingleBitErrors();
    void crc8_checkValue();
    void crc8_matchesReference();
    void addCrc_isByteSum();

    // Golay
    void golay24128_roundTripAll();
    void golay24128_correctsUpTo3Errors();
    void golay24128_boolVariantFlagsValid();
    void golay23127_correctsUpTo3Errors();
    void golay2087_roundTripAll();
    void golay2087_correctsUpTo3Errors();

    // Hamming
    void hamming_roundTrip_data();
    void hamming_roundTrip();
    void hamming_correctsSingleBit_data();
    void hamming_correctsSingleBit();
    void hamming16114_detectsDoubleBit();

    // BPTC(196,96)
    void bptc19696_roundTrip();
    void bptc19696_correctsSingleBit();
    void bptc19696_correctsDoubleBit();

    // RS(12,9)
    void rs129_roundTrip();
    void rs129_detectsByteErrors();

    // YSF FICH (Golay + convolution + CRC)
    void ysfFich_roundTrip();
    void ysfFich_correctsBitErrors();
    void ysfFich_rejectsNoise();

    // M17 convolutional code
    void m17_linkSetupRoundTrip();
    void m17_linkSetupCorrectsSingleBit();
    void m17_linkSetupCorrectsSingleBitAtFrameStart();
    void m17_dataRoundTrip();
    void m17_dataCorrectsSingleBit();
};

// ---------------------------------------------------------------- SHA-256

void TestCodecs::sha256_knownAnswers_data()
{
    QTest::addColumn<QByteArray>("input");
    QTest::addColumn<QByteArray>("digest");
    // FIPS 180-2 / NIST example vectors.
    QTest::newRow("empty") << QByteArray()
        << QByteArray("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    QTest::newRow("abc") << QByteArray("abc")
        << QByteArray("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    QTest::newRow("448-bit") << QByteArray("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq")
        << QByteArray("248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    QTest::newRow("896-bit") << QByteArray("abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu")
        << QByteArray("cf5b16a778af8380036ce59e7b0492370b249b11e8f07a51afac45037afee9d1");
}

void TestCodecs::sha256_knownAnswers()
{
    QFETCH(QByteArray, input);
    QFETCH(QByteArray, digest);
    CSHA256 sha;
    uint8_t out[32];
    sha.buffer(reinterpret_cast<const uint8_t *>(input.constData()), uint32_t(input.size()), out);
    QCOMPARE(hex(out, 32), digest);
}

void TestCodecs::sha256_millionA()
{
    const QByteArray chunk(1000, 'a');
    CSHA256 sha;
    for (int i = 0; i < 1000; ++i)
        sha.processBytes(reinterpret_cast<const uint8_t *>(chunk.constData()), uint32_t(chunk.size()));
    uint8_t out[32];
    sha.finish(out);
    QCOMPARE(hex(out, 32), QByteArray("cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"));
}

void TestCodecs::sha256_incrementalMatchesOneShot()
{
    std::mt19937 rng(kSeed);
    for (int iter = 0; iter < 200; ++iter) {
        std::vector<uint8_t> data(1 + rng() % 700);
        for (auto &b : data)
            b = uint8_t(rng());

        uint8_t oneShot[32];
        CSHA256 a;
        a.buffer(data.data(), uint32_t(data.size()), oneShot);

        CSHA256 b;
        size_t pos = 0;
        while (pos < data.size()) {
            size_t len = std::min<size_t>(data.size() - pos, 1 + rng() % 130);
            b.processBytes(data.data() + pos, uint32_t(len));
            pos += len;
        }
        uint8_t incremental[32];
        b.finish(incremental);
        QCOMPARE(hex(incremental, 32), hex(oneShot, 32));
    }
}

// ---------------------------------------------------------------- CRCs

void TestCodecs::crcCcitt161_checkValue()
{
    // CCITT161 is CRC-16/X-25 (reflected 0x1021, init/xorout 0xFFFF), check 0x906E,
    // stored low byte first.
    uint8_t buf[11];
    std::memcpy(buf, "123456789", 9);
    CCRC::addCCITT161(buf, 11);
    QCOMPARE(int(buf[9]), 0x6E);
    QCOMPARE(int(buf[10]), 0x90);
    QVERIFY(CCRC::checkCCITT161(buf, 11));
}

void TestCodecs::crcCcitt161_matchesReference()
{
    std::mt19937 rng(kSeed + 1);
    for (int iter = 0; iter < 2000; ++iter) {
        const uint32_t len = 3 + rng() % 60;
        std::vector<uint8_t> buf(len);
        for (auto &b : buf)
            b = uint8_t(rng());
        CCRC::addCCITT161(buf.data(), len);
        const uint16_t ref = refCrc16Reflected(buf.data(), len - 2, 0xFFFF, 0xFFFF);
        QCOMPARE(int(buf[len - 2]), int(ref & 0xFF));
        QCOMPARE(int(buf[len - 1]), int(ref >> 8));
        QVERIFY(CCRC::checkCCITT161(buf.data(), len));
    }
}

void TestCodecs::crcCcitt162_checkValue()
{
    // CCITT162 is CRC-16/GSM (0x1021, init 0, xorout 0xFFFF), check 0xCE3C,
    // stored high byte first.
    uint8_t buf[11];
    std::memcpy(buf, "123456789", 9);
    CCRC::addCCITT162(buf, 11);
    QCOMPARE(int(buf[9]), 0xCE);
    QCOMPARE(int(buf[10]), 0x3C);
    QVERIFY(CCRC::checkCCITT162(buf, 11));
}

void TestCodecs::crcCcitt162_matchesReference()
{
    std::mt19937 rng(kSeed + 2);
    for (int iter = 0; iter < 2000; ++iter) {
        const uint32_t len = 3 + rng() % 60;
        std::vector<uint8_t> buf(len);
        for (auto &b : buf)
            b = uint8_t(rng());
        CCRC::addCCITT162(buf.data(), len);
        const uint16_t ref = refCrc16Normal(buf.data(), len - 2, 0x0000, 0xFFFF);
        QCOMPARE(int(buf[len - 2]), int(ref >> 8));
        QCOMPARE(int(buf[len - 1]), int(ref & 0xFF));
        QVERIFY(CCRC::checkCCITT162(buf.data(), len));
    }
}

void TestCodecs::crcCcitt_detectsSingleBitErrors()
{
    std::mt19937 rng(kSeed + 3);
    for (int iter = 0; iter < 50; ++iter) {
        const uint32_t len = 3 + rng() % 40;
        std::vector<uint8_t> a(len), b(len);
        for (uint32_t i = 0; i < len; ++i)
            a[i] = b[i] = uint8_t(rng());
        CCRC::addCCITT161(a.data(), len);
        CCRC::addCCITT162(b.data(), len);
        for (uint32_t bit = 0; bit < len * 8; ++bit) {
            flipBit(a.data(), bit);
            flipBit(b.data(), bit);
            QVERIFY2(!CCRC::checkCCITT161(a.data(), len), qPrintable(QString("161 bit %1").arg(bit)));
            QVERIFY2(!CCRC::checkCCITT162(b.data(), len), qPrintable(QString("162 bit %1").arg(bit)));
            flipBit(a.data(), bit);
            flipBit(b.data(), bit);
        }
    }
}

void TestCodecs::crc8_checkValue()
{
    // CRC-8 (poly 0x07, init 0, no reflection, no xorout), check 0xF4.
    const uint8_t msg[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    QCOMPARE(int(CCRC::crc8(msg, 9)), 0xF4);
}

void TestCodecs::crc8_matchesReference()
{
    std::mt19937 rng(kSeed + 4);
    for (int iter = 0; iter < 2000; ++iter) {
        std::vector<uint8_t> buf(1 + rng() % 64);
        for (auto &b : buf)
            b = uint8_t(rng());
        QCOMPARE(int(CCRC::crc8(buf.data(), uint32_t(buf.size()))),
                 int(refCrc8(buf.data(), buf.size())));
    }
}

void TestCodecs::addCrc_isByteSum()
{
    const uint8_t msg[] = {0xFF, 0x02, 0x10, 0x80};
    QCOMPARE(int(CCRC::addCRC(msg, 4)), (0xFF + 0x02 + 0x10 + 0x80) & 0xFF);
}

// ---------------------------------------------------------------- Golay

void TestCodecs::golay24128_roundTripAll()
{
    for (uint32_t data = 0; data < 4096; ++data) {
        const uint32_t code = CGolay24128::encode24128(data);
        QVERIFY(code < (1u << 24));
        QCOMPARE(CGolay24128::decode24128(code), data);

        uint8_t bytes[3] = {uint8_t(code >> 16), uint8_t(code >> 8), uint8_t(code)};
        QCOMPARE(CGolay24128::decode24128(bytes), data);

        // Every Golay(24,12) codeword has even weight.
        QCOMPARE(CGolay24128::countBits(code) & 1u, 0u);
    }
}

void TestCodecs::golay24128_correctsUpTo3Errors()
{
    // All error patterns of weight 1..3 over 24 bits, on every 7th data word.
    for (uint32_t data = 0; data < 4096; data += 7) {
        const uint32_t code = CGolay24128::encode24128(data);
        for (int a = 0; a < 24; ++a) {
            const uint32_t e1 = code ^ (1u << a);
            QCOMPARE(CGolay24128::decode24128(e1), data);
            for (int b = a + 1; b < 24; ++b) {
                const uint32_t e2 = e1 ^ (1u << b);
                QCOMPARE(CGolay24128::decode24128(e2), data);
                for (int c = b + 1; c < 24; ++c) {
                    const uint32_t e3 = e2 ^ (1u << c);
                    if (CGolay24128::decode24128(e3) != data)
                        QFAIL(qPrintable(QString("data %1 errors %2,%3,%4").arg(data).arg(a).arg(b).arg(c)));
                }
            }
        }
    }
}

void TestCodecs::golay24128_boolVariantFlagsValid()
{
    for (uint32_t data = 0; data < 4096; data += 3) {
        const uint32_t code = CGolay24128::encode24128(data);
        uint32_t out = 0;
        QVERIFY(CGolay24128::decode24128(code, out));
        QCOMPARE(out, data);
        // Up to 3 errors within the 23-bit inner code are corrected and flagged valid.
        for (int a = 1; a < 24; ++a) {
            for (int b = a + 1; b < 24; b += 3) {
                for (int c = b + 1; c < 24; c += 5) {
                    const uint32_t e = code ^ (1u << a) ^ (1u << b) ^ (1u << c);
                    QVERIFY(CGolay24128::decode24128(e, out));
                    QCOMPARE(out, data);
                }
            }
        }
    }
}

void TestCodecs::golay23127_correctsUpTo3Errors()
{
    for (uint32_t data = 0; data < 4096; data += 11) {
        // encode23127() returns the 23-bit codeword left-aligned in 24 bits (bit 0
        // always clear); ysf.cpp relies on that by writing 24 bits and advancing 23.
        const uint32_t aligned = CGolay24128::encode23127(data);
        QCOMPARE(aligned & 1u, 0u);
        QCOMPARE(aligned, CGolay24128::encode24128(data) & ~1u);
        const uint32_t code = aligned >> 1;
        QVERIFY(code < (1u << 23));
        QCOMPARE(CGolay24128::decode23127(code), data);
        for (int a = 0; a < 23; ++a)
            for (int b = a + 1; b < 23; ++b)
                for (int c = b + 1; c < 23; ++c) {
                    const uint32_t e = code ^ (1u << a) ^ (1u << b) ^ (1u << c);
                    if (CGolay24128::decode23127(e) != data)
                        QFAIL(qPrintable(QString("data %1 errors %2,%3,%4").arg(data).arg(a).arg(b).arg(c)));
                }
    }
}

void TestCodecs::golay2087_roundTripAll()
{
    for (uint32_t value = 0; value < 256; ++value) {
        uint8_t data[3] = {uint8_t(value), 0, 0};
        CGolay2087::encode(data);
        QCOMPARE(uint32_t(CGolay2087::decode(data)), value);
    }
}

void TestCodecs::golay2087_correctsUpTo3Errors()
{
    // Golay(20,8,7): decode() reads the first 19 bits; any pattern of up to three
    // errors in those bits must be corrected.
    for (uint32_t value = 0; value < 256; ++value) {
        uint8_t clean[3] = {uint8_t(value), 0, 0};
        CGolay2087::encode(clean);
        for (int a = 0; a < 19; ++a)
            for (int b = a; b < 19; ++b)
                for (int c = b; c < 19; ++c) {
                    uint8_t d[3] = {clean[0], clean[1], clean[2]};
                    flipBit(d, uint32_t(a));
                    if (b != a)
                        flipBit(d, uint32_t(b));
                    if (c != b)
                        flipBit(d, uint32_t(c));
                    if (CGolay2087::decode(d) != value)
                        QFAIL(qPrintable(QString("value %1 errors %2,%3,%4").arg(value).arg(a).arg(b).arg(c)));
                }
    }
}

// ---------------------------------------------------------------- Hamming

void TestCodecs::hamming_roundTrip_data()
{
    QTest::addColumn<int>("index");
    for (int i = 0; i < int(sizeof(kHammingCodes) / sizeof(kHammingCodes[0])); ++i)
        QTest::newRow(kHammingCodes[i].name) << i;
}

void TestCodecs::hamming_roundTrip()
{
    QFETCH(int, index);
    const HammingCode &h = kHammingCodes[index];
    for (uint32_t data = 0; data < (1u << h.k); ++data) {
        bool word[17] = {};
        for (int i = 0; i < h.k; ++i)
            word[i] = (data >> i) & 1u;
        h.encode(word);
        bool copy[17];
        std::memcpy(copy, word, sizeof(word));
        const bool r = h.decode(copy);
        QCOMPARE(r, h.trueMeansValid);
        QVERIFY(std::memcmp(copy, word, sizeof(word)) == 0);
    }
}

void TestCodecs::hamming_correctsSingleBit_data()
{
    hamming_roundTrip_data();
}

void TestCodecs::hamming_correctsSingleBit()
{
    QFETCH(int, index);
    const HammingCode &h = kHammingCodes[index];
    for (uint32_t data = 0; data < (1u << h.k); ++data) {
        bool word[17] = {};
        for (int i = 0; i < h.k; ++i)
            word[i] = (data >> i) & 1u;
        h.encode(word);
        for (int bit = 0; bit < h.n; ++bit) {
            bool copy[17];
            std::memcpy(copy, word, sizeof(word));
            copy[bit] = !copy[bit];
            const bool r = h.decode(copy);
            QVERIFY2(r, qPrintable(QString("%1: data %2 bit %3 not reported").arg(h.name).arg(data).arg(bit)));
            QVERIFY2(std::memcmp(copy, word, sizeof(word)) == 0,
                     qPrintable(QString("%1: data %2 bit %3 not corrected").arg(h.name).arg(data).arg(bit)));
        }
    }
}

void TestCodecs::hamming16114_detectsDoubleBit()
{
    // (16,11,4) has minimum distance 4: no double error may be accepted as valid.
    for (uint32_t data = 0; data < (1u << 11); data += 5) {
        bool word[16] = {};
        for (int i = 0; i < 11; ++i)
            word[i] = (data >> i) & 1u;
        CHamming::encode16114(word);
        for (int a = 0; a < 16; ++a)
            for (int b = a + 1; b < 16; ++b) {
                bool copy[16];
                std::memcpy(copy, word, sizeof(word));
                copy[a] = !copy[a];
                copy[b] = !copy[b];
                QVERIFY2(!CHamming::decode16114(copy),
                         qPrintable(QString("data %1 bits %2,%3 accepted").arg(data).arg(a).arg(b)));
            }
    }
}

// ---------------------------------------------------------------- BPTC(196,96)

void TestCodecs::bptc19696_roundTrip()
{
    std::mt19937 rng(kSeed + 5);
    CBPTC19696 bptc;
    for (int iter = 0; iter < 2000; ++iter) {
        uint8_t in[12], burst[33] = {}, out[12] = {};
        for (auto &b : in)
            b = uint8_t(rng());
        bptc.encode(in, burst);
        bptc.decode(burst, out);
        QCOMPARE(hex(out, 12), hex(in, 12));
    }
}

void TestCodecs::bptc19696_correctsSingleBit()
{
    std::mt19937 rng(kSeed + 6);
    CBPTC19696 bptc;
    for (int iter = 0; iter < 40; ++iter) {
        uint8_t in[12], burst[33] = {};
        for (auto &b : in)
            b = uint8_t(rng());
        bptc.encode(in, burst);
        for (uint32_t raw = 0; raw < 196; ++raw) {
            uint8_t damaged[33];
            std::memcpy(damaged, burst, 33);
            flipBit(damaged, bptcRawToBurstBit(raw));
            uint8_t out[12] = {};
            bptc.decode(damaged, out);
            QVERIFY2(std::memcmp(out, in, 12) == 0, qPrintable(QString("raw bit %1").arg(raw)));
        }
    }
}

void TestCodecs::bptc19696_correctsDoubleBit()
{
    // Any two errors land in different rows or different columns, so the
    // iterative row/column Hamming decode must clear them.
    std::mt19937 rng(kSeed + 7);
    CBPTC19696 bptc;
    for (int iter = 0; iter < 5000; ++iter) {
        uint8_t in[12], burst[33] = {};
        for (auto &b : in)
            b = uint8_t(rng());
        bptc.encode(in, burst);
        const uint32_t a = rng() % 196;
        uint32_t b = rng() % 196;
        while (b == a)
            b = rng() % 196;
        flipBit(burst, bptcRawToBurstBit(a));
        flipBit(burst, bptcRawToBurstBit(b));
        uint8_t out[12] = {};
        bptc.decode(burst, out);
        QVERIFY2(std::memcmp(out, in, 12) == 0, qPrintable(QString("raw bits %1,%2").arg(a).arg(b)));
    }
}

// ---------------------------------------------------------------- RS(12,9)

void TestCodecs::rs129_roundTrip()
{
    std::mt19937 rng(kSeed + 8);
    for (int iter = 0; iter < 5000; ++iter) {
        uint8_t frame[12];
        for (int i = 0; i < 9; ++i)
            frame[i] = uint8_t(rng());
        uint8_t parity[4] = {};
        CRS129::encode(frame, 9, parity);
        frame[9] = parity[2];
        frame[10] = parity[1];
        frame[11] = parity[0];
        QVERIFY(CRS129::check(frame));
    }
}

void TestCodecs::rs129_detectsByteErrors()
{
    // RS(12,9) has distance 4: every error of up to three bytes is detected.
    std::mt19937 rng(kSeed + 9);
    for (int iter = 0; iter < 500; ++iter) {
        uint8_t frame[12];
        for (int i = 0; i < 9; ++i)
            frame[i] = uint8_t(rng());
        uint8_t parity[4] = {};
        CRS129::encode(frame, 9, parity);
        frame[9] = parity[2];
        frame[10] = parity[1];
        frame[11] = parity[0];
        for (int pos = 0; pos < 12; ++pos) {
            uint8_t damaged[12];
            std::memcpy(damaged, frame, 12);
            damaged[pos] ^= uint8_t(1 + rng() % 255);
            QVERIFY2(!CRS129::check(damaged), qPrintable(QString("byte %1").arg(pos)));
        }
        uint8_t damaged[12];
        std::memcpy(damaged, frame, 12);
        const int p1 = int(rng() % 12);
        int p2 = int(rng() % 12);
        while (p2 == p1)
            p2 = int(rng() % 12);
        damaged[p1] ^= uint8_t(1 + rng() % 255);
        damaged[p2] ^= uint8_t(1 + rng() % 255);
        QVERIFY(!CRS129::check(damaged));
    }
}

// ---------------------------------------------------------------- YSF FICH

namespace {
struct FichFields {
    uint8_t fi, cs, cm, bn, bt, fn, ft, dt, mr, sq;
    bool voip, dev, sql;
};

FichFields randomFich(std::mt19937 &rng)
{
    FichFields f;
    f.fi = rng() % 4;
    f.cs = rng() % 4;
    f.cm = rng() % 4;
    f.bn = rng() % 4;
    f.bt = rng() % 4;
    f.fn = rng() % 8;
    f.ft = rng() % 8;
    f.dt = rng() % 4;
    f.mr = rng() % 4;
    f.sq = rng() % 128;
    f.voip = rng() & 1;
    f.dev = rng() & 1;
    f.sql = rng() & 1;
    return f;
}

void encodeFich(const FichFields &f, uint8_t *frame)
{
    CYSFFICH fich;
    fich.setFI(f.fi);
    fich.setCS(f.cs);
    fich.setCM(f.cm);
    fich.setBN(f.bn);
    fich.setBT(f.bt);
    fich.setFN(f.fn);
    fich.setFT(f.ft);
    fich.setDT(f.dt);
    fich.setMR(f.mr);
    fich.setVoIP(f.voip);
    fich.setDev(f.dev);
    fich.setSQL(f.sql);
    fich.setSQ(f.sq);
    fich.encode(frame);
}

bool fichMatches(const CYSFFICH &d, const FichFields &f)
{
    return d.getFI() == f.fi && d.getCS() == f.cs && d.getCM() == f.cm && d.getBN() == f.bn &&
           d.getBT() == f.bt && d.getFN() == f.fn && d.getFT() == f.ft && d.getDT() == f.dt &&
           d.getMR() == f.mr && d.getVoIP() == f.voip && d.getDev() == f.dev &&
           d.getSQL() == f.sql && d.getSQ() == f.sq;
}

constexpr uint32_t kFichSyncBytes = 5;
constexpr uint32_t kFichBits = 200;
} // namespace

void TestCodecs::ysfFich_roundTrip()
{
    std::mt19937 rng(kSeed + 10);
    for (int iter = 0; iter < 1000; ++iter) {
        const FichFields f = randomFich(rng);
        uint8_t frame[64] = {};
        encodeFich(f, frame);
        CYSFFICH d;
        QVERIFY(d.decode(frame));
        QVERIFY(fichMatches(d, f));
    }
}

void TestCodecs::ysfFich_correctsBitErrors()
{
    std::mt19937 rng(kSeed + 11);
    for (int iter = 0; iter < 20; ++iter) {
        const FichFields f = randomFich(rng);
        uint8_t frame[64] = {};
        encodeFich(f, frame);
        // Every single-bit error in the FICH field.
        for (uint32_t bit = 0; bit < kFichBits; ++bit) {
            uint8_t damaged[64];
            std::memcpy(damaged, frame, sizeof(frame));
            flipBit(damaged + kFichSyncBytes, bit);
            CYSFFICH d;
            QVERIFY2(d.decode(damaged) && fichMatches(d, f), qPrintable(QString("bit %1").arg(bit)));
        }
        // Random pairs of bit errors.
        for (int k = 0; k < 200; ++k) {
            uint8_t damaged[64];
            std::memcpy(damaged, frame, sizeof(frame));
            const uint32_t a = rng() % kFichBits;
            uint32_t b = rng() % kFichBits;
            while (b == a)
                b = rng() % kFichBits;
            flipBit(damaged + kFichSyncBytes, a);
            flipBit(damaged + kFichSyncBytes, b);
            CYSFFICH d;
            QVERIFY2(d.decode(damaged) && fichMatches(d, f), qPrintable(QString("bits %1,%2").arg(a).arg(b)));
        }
    }
}

void TestCodecs::ysfFich_rejectsNoise()
{
    std::mt19937 rng(kSeed + 12);
    int accepted = 0;
    for (int iter = 0; iter < 500; ++iter) {
        uint8_t frame[64];
        for (auto &b : frame)
            b = uint8_t(rng());
        CYSFFICH d;
        if (d.decode(frame))
            ++accepted;
    }
    // CRC-16 false accepts should be ~1 in 65536; allow none in this fixed sample.
    QCOMPARE(accepted, 0);
}

// ---------------------------------------------------------------- M17

void TestCodecs::m17_linkSetupRoundTrip()
{
    std::mt19937 rng(kSeed + 13);
    CM17Convolution conv;
    for (int iter = 0; iter < 500; ++iter) {
        uint8_t lsf[30], coded[46] = {}, out[30] = {};
        for (auto &b : lsf)
            b = uint8_t(rng());
        conv.encodeLinkSetup(lsf, coded);
        conv.decodeLinkSetup(coded, out);
        QCOMPARE(hex(out, 30), hex(lsf, 30));
    }
}

namespace {
// Returns the coded bit positions in [first, last) whose single-bit error the
// link-setup decoder fails to correct for at least one of `frames` random LSFs.
QList<uint32_t> m17LsfUncorrectedBits(uint32_t first, uint32_t last, int frames)
{
    std::mt19937 rng(kSeed + 14);
    CM17Convolution conv;
    QList<uint32_t> failed;
    for (int iter = 0; iter < frames; ++iter) {
        uint8_t lsf[30], coded[46] = {};
        for (auto &b : lsf)
            b = uint8_t(rng());
        conv.encodeLinkSetup(lsf, coded);
        for (uint32_t bit = first; bit < last; ++bit) {
            uint8_t damaged[46];
            std::memcpy(damaged, coded, 46);
            flipBit(damaged, bit);
            uint8_t out[30] = {};
            conv.decodeLinkSetup(damaged, out);
            if (std::memcmp(out, lsf, 30) != 0 && !failed.contains(bit))
                failed.append(bit);
        }
    }
    return failed;
}
} // namespace

void TestCodecs::m17_linkSetupCorrectsSingleBit()
{
    // Past the first few symbols every single-bit error is corrected.
    const QList<uint32_t> failed = m17LsfUncorrectedBits(16, 368, 20);
    QVERIFY2(failed.isEmpty(), qPrintable(QString("uncorrected bits: %1").arg(
                 QStringList([&] { QStringList l; for (auto b : failed) l << QString::number(b); return l; }()).join(','))));
}

void TestCodecs::m17_linkSetupCorrectsSingleBitAtFrameStart()
{
    // Regression test: CM17Convolution::start() must pin the encoder's known
    // start state 0, otherwise single-bit errors near the start of the heavily
    // punctured LSF (coded bits 6, 8, 9, 11) are not corrected.
    const QList<uint32_t> failed = m17LsfUncorrectedBits(0, 16, 20);
    QVERIFY2(failed.isEmpty(), qPrintable(QString("uncorrected bits: %1").arg(
                 QStringList([&] { QStringList l; for (auto b : failed) l << QString::number(b); return l; }()).join(','))));
}

void TestCodecs::m17_dataRoundTrip()
{
    std::mt19937 rng(kSeed + 15);
    CM17Convolution conv;
    for (int iter = 0; iter < 500; ++iter) {
        uint8_t data[18], coded[34] = {}, out[18] = {};
        for (auto &b : data)
            b = uint8_t(rng());
        conv.encodeData(data, coded);
        conv.decodeData(coded, out);
        QCOMPARE(hex(out, 18), hex(data, 18));
    }
}

void TestCodecs::m17_dataCorrectsSingleBit()
{
    std::mt19937 rng(kSeed + 16);
    CM17Convolution conv;
    for (int iter = 0; iter < 10; ++iter) {
        uint8_t data[18], coded[34] = {};
        for (auto &b : data)
            b = uint8_t(rng());
        conv.encodeData(data, coded);
        for (uint32_t bit = 0; bit < 272; ++bit) {
            uint8_t damaged[34];
            std::memcpy(damaged, coded, 34);
            flipBit(damaged, bit);
            uint8_t out[18] = {};
            conv.decodeData(damaged, out);
            QVERIFY2(std::memcmp(out, data, 18) == 0, qPrintable(QString("bit %1").arg(bit)));
        }
    }
}

// DroidStar users move to DigiSpot Talk with an exported settings file, passwords included.
void TestCodecs::settings_importsDroidStarExport()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString file = dir.filePath(QStringLiteral("DroidStar-config.conf"));
    const QString pass = QStringLiteral("p,a ss;\"w=1%\u00e9");
    {
        QSettings old(file, QSettings::IniFormat);   // what DroidStar's export wrote
        old.setValue("CALLSIGN", "M0ABC");
        old.setValue("DMRID", "2340001");
        old.setValue("MODE", "DMR");
        old.setValue("AUDIO_VOICE_ISOLATION", false);
        old.setValue("TRANSCRIPTION_ENGINE", "apple");
        old.setValue("FAVOURITE_TGIDS", QStringList{ "2350", "91" });
        old.setValue("LOCALHOSTS", "DMR,Mine,host.example,62031,pw\nYSF,Two,host2.example,42000");
        old.setValue("BMPASSWORD", pass);
        old.setValue("BMPASSWORD_B64", QString::fromLatin1(pass.toUtf8().toBase64()));
        old.setValue("NOT_A_DROIDSTAR_KEY", "x");
    }
    QSettings dest(dir.filePath(QStringLiteral("DigiSpotTalk.conf")), QSettings::IniFormat);
    dest.setValue("BMPASSWORD_SEC", "sealed-on-this-device");
    const auto result = SettingsImport::applySettingsMerge(&dest, file);
    QVERIFY(result.ok);
    QCOMPARE(result.skipped, 1);
    QCOMPARE(result.customHosts, 2);
    QCOMPARE(dest.value("CALLSIGN").toString(), QStringLiteral("M0ABC"));
    QCOMPARE(dest.value("DMRID").toString(), QStringLiteral("2340001"));
    QCOMPARE(dest.value("FAVOURITE_TGIDS").toStringList(), (QStringList{ "2350", "91" }));
    QCOMPARE(dest.value("BMPASSWORD").toString(), pass);
    QVERIFY(!dest.contains("BMPASSWORD_SEC"));
    QVERIFY(!dest.contains("NOT_A_DROIDSTAR_KEY"));
}

static void writeFile(const QString &path, const QByteArray &text)
{
    QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(text);
}

static QByteArray readFile(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<missing>");
}

void TestCodecs::update_replacesFiles()
{
    QTemporaryDir dir;
    const QString app = dir.filePath("app \u00e9"), fresh = app + "/.update/new/rel", old = app + "/.update/old";
    writeFile(app + "/app.exe", "old");
    writeFile(app + "/qml/a/x.dll", "old");
    writeFile(app + "/mine.txt", "user file");
    writeFile(fresh + "/app.exe", "new");
    writeFile(fresh + "/qml/a/x.dll", "new");
    writeFile(fresh + "/plugins/added.dll", "new");
    QString error;
    QVERIFY2(UpdateSwap::apply(fresh, app, old, &error), qPrintable(error));
    QCOMPARE(readFile(app + "/app.exe"), QByteArray("new"));
    QCOMPARE(readFile(app + "/qml/a/x.dll"), QByteArray("new"));
    QCOMPARE(readFile(app + "/plugins/added.dll"), QByteArray("new"));
    QCOMPARE(readFile(app + "/mine.txt"), QByteArray("user file"));
    QCOMPARE(readFile(old + "/app.exe"), QByteArray("old"));
}

void TestCodecs::update_rollsBackOnFailure()
{
    QTemporaryDir dir;
    const QString app = dir.filePath("app"), fresh = app + "/.update/new/rel", old = app + "/.update/old";
    const QStringList names{ "a.dll", "b/b.dll", "c.dll", "d.dll" };
    for (const QString &n : names) {
        writeFile(app + "/" + n, "old");
        writeFile(fresh + "/" + n, "new");
    }
    writeFile(fresh + "/blocked/z.dll", "new");
    writeFile(app + "/blocked", "a file where the update needs a folder");
    QString error;
    QVERIFY(!UpdateSwap::apply(fresh, app, old, &error));
    QVERIFY(error.contains("blocked"));
    for (const QString &n : names)
        QCOMPARE(readFile(app + "/" + n), QByteArray("old"));
    QVERIFY(!UpdateSwap::hasFiles(old));
    QVERIFY(!UpdateSwap::apply(dir.filePath("nothing"), app, old, &error));
}

QTEST_APPLESS_MAIN(TestCodecs)
#include "tst_codecs.moc"
