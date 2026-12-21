# Tests

Unit tests for the FEC, CRC and hash helpers shared by the DMR, YSF, M17 and
D-STAR modes (`cbptc19696`, `cgolay2087`, `chamming`, `crs129`, `Golay24128`,
`CRCenc`, `SHA256`, `YSFFICH`/`YSFConvolution`, `M17Convolution`). They compile
the repo sources directly and need only Qt Core and Qt Test on the host.

```bash
tests/run-tests.sh              # build in build/tests and run
SANITIZE=1 tests/run-tests.sh   # AddressSanitizer + UBSan build in build/tests-asan
QT_HOST=/path/to/Qt/6.x/gcc_64 tests/run-tests.sh
```

The script exits non-zero if the build or any test fails. Random payloads use a
fixed seed, so runs are repeatable.

## What is covered

- SHA-256: FIPS 180-2 vectors (empty, "abc", 448-bit, 896-bit, one million "a")
  and incremental hashing.
- CRCs: CCITT161 = CRC-16/X-25 (check 0x906E), CCITT162 = CRC-16/GSM
  (check 0xCE3C), crc8 = CRC-8 poly 0x07 (check 0xF4), each cross-checked
  against a bitwise reference, plus single-bit error detection.
- Golay(24,12), Golay(23,12) and Golay(20,8): every data word round-trips, and
  every error pattern of up to three bits is corrected.
- Hamming (15,11) x2, (13,9), (10,6), (16,11), (17,12): every data word, every
  single-bit error; (16,11,4) also rejects every double error.
- BPTC(196,96): round trip, every single-bit error, random double errors.
- RS(12,9): round trip and detection of one- and two-byte errors.
- YSF FICH: round trip, every single-bit error, random double errors, noise rejected.
- Settings import: a file exported by DroidStar restores, passwords included.
- App update: files are replaced, and put back if any of them cannot be.
- M17 convolutional code: LSF and data frames round-trip, single-bit errors corrected.

## Bugs found by this suite (fixed)

- `CM17Convolution::start()` did not pin the encoder's start state 0, so
  single-bit errors at coded LSF bits 6, 8, 9 and 11 were missed about half the
  time. `m17_linkSetupCorrectsSingleBitAtFrameStart` guards the fix.
- The M17 puncture-list loops read one entry past the end of their tables
  (caught by `SANITIZE=1`), and the puncture counts were half the real list
  lengths. The counts are now derived from the tables.
