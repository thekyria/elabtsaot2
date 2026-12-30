// Helper functions: binary digits, SHA-1 digests, and names and units. Also
// what decides whether crashes are reported, and with what.

#include "auxiliary.h"
#include "crashreporter.h"
#include "physics.h"
#include "tdresultsidentifier.h"

#include <QtTest> // IWYU pragma: keep
#include <QChar>
#include <QObject>
#include <QSettings>
#include <QString>
#include <QTemporaryDir>

#include <cstdint>
#include <string>
#include <string_view>

using namespace elabtsaot;

// Checked by the compiler, which also shows that these run at compile time
static_assert(auxiliary::lowBits<uint32_t>(12) == 0xFFF);
static_assert(auxiliary::lowBits<uint32_t>(32) == 0xFFFFFFFF);
static_assert(auxiliary::lowBits<int32_t>(31) == INT32_MAX);
static_assert(auxiliary::lowBits<int64_t>(32) == 0xFFFFFFFF);
static_assert(std::string_view(physics::variableToString(physics::POWER)) == "power");
static_assert(physics::defaultUnitOfVariable(physics::ANGLE) == physics::RAD);
static_assert(!TDResultIdentifier::isValid(TDRESULTS_BUS, TDRESULTS_ANGLE));
static_assert(TDResultIdentifier::variableType(TDRESULTS_SPEED) == physics::ANGULAR_SPEED);
static_assert(std::string_view(TDResultIdentifier::defaultName(TDRESULTS_BUS, TDRESULTS_ACTIVE_POWER))
              == "active power injected at bus");
static_assert(std::string_view(TDResultIdentifier::defaultUnits(TDRESULTS_OTHER, TDRESULTS_TIME))
              == "second");

class TestAuxiliary : public QObject {
  Q_OBJECT

 private slots:
  void dec2binDigits();
  void sha1Digest_data();
  void sha1Digest();
  void sha1DigestStopsAtNull();
  void crashReportsNeedAgreement();
  void crashReportsKeepOnlyKnownVariables();
};

void TestAuxiliary::dec2binDigits() {
  QCOMPARE(auxiliary::dec2bin(0), std::string("0"));
  QCOMPARE(auxiliary::dec2bin(1), std::string("1"));
  QCOMPARE(auxiliary::dec2bin(5), std::string("101"));
  QCOMPARE(auxiliary::dec2bin(0x80000000u), "1" + std::string(31, '0'));
  QCOMPARE(auxiliary::dec2bin(0xFFFFFFFFu), std::string(32, '1'));
}

// The SHA-1 digest in the form results files store it: the FIPS 180-1 test
// vectors, the empty string, and one with leading zeros in two of its words,
// which are left out
void TestAuxiliary::sha1Digest_data() {
  QTest::addColumn<QString>("input");
  QTest::addColumn<QString>("digest");
  QTest::newRow("abc") << "abc"
      << "A9993E36 4706816A BA3E2571 7850C26C 9CD0D89D \n";
  QTest::newRow("448 bits")
      << "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"
      << "84983E44 1C3BD26E BAAE4AA1 F95129E5 E54670F1 \n";
  QTest::newRow("empty") << ""
      << "DA39A3EE 5E6B4B0D 3255BFEF 95601890 AFD80709 \n";
  QTest::newRow("leading zeros") << "elab-tsaot2 43"
      << "AF7DD1E4 FCDC0BE CF9A2522 30494B9B A78E07 \n";
  // Around the 64-byte block size: 55 bytes still fit the padding in one
  // block, 56 do not, 64 fill a block. Then FIPS 180-1's third vector.
  QTest::newRow("55 bytes") << QString(55, QLatin1Char('a'))
      << "C1C8BBDC 22796E28 C0E15163 D20899B6 5621D65A \n";
  QTest::newRow("56 bytes") << QString(56, QLatin1Char('a'))
      << "C2DB330F 6083854C 99D4B5BF B6E8F29F 201BE699 \n";
  QTest::newRow("64 bytes") << QString(64, QLatin1Char('a'))
      << "98BA82 4B5C1642 7BD7A112 2A5A442A 25EC644D \n";
  QTest::newRow("a million a") << QString(1000000, QLatin1Char('a'))
      << "34AA973C D4C4DAA4 F61EEB2B DBAD2731 6534016F \n";
}

void TestAuxiliary::sha1Digest() {
  QFETCH(QString const, input);
  QFETCH(QString const, digest);
  QCOMPARE(QString::fromStdString(auxiliary::sha1Digest(input.toStdString())),
           digest);
}

// Like the implementation before it, the digest stops at a null character
void TestAuxiliary::sha1DigestStopsAtNull() {
  std::string const withNull("abc\0def", 7);
  QCOMPARE(auxiliary::sha1Digest(withNull), auxiliary::sha1Digest("abc"));
}

// No answer means no
void TestAuxiliary::crashReportsNeedAgreement() {
  QTemporaryDir const dir;
  QVERIFY(dir.isValid());
  QSettings settings(dir.filePath("settings.ini"), QSettings::IniFormat);
  QVERIFY(!crashreporter::userAnswered(settings));
  QVERIFY(!crashreporter::userAgreed(settings));
  crashreporter::storeAnswer(settings, true);
  QVERIFY(crashreporter::userAnswered(settings));
  QVERIFY(crashreporter::userAgreed(settings));
  crashreporter::storeAnswer(settings, false);
  QVERIFY(crashreporter::userAnswered(settings));
  QVERIFY(!crashreporter::userAgreed(settings));
}

// A crash dump contains the environment, so secrets must not be left in it
void TestAuxiliary::crashReportsKeepOnlyKnownVariables() {
  for (char const* name : {"Path", "SystemRoot", "TEMP", "QT_QPA_PLATFORM", "ELABTSAOT2_TEST_CRASH"})
    QVERIFY2(crashreporter::keepsVariable(name), name);
  for (char const* name : {"AWS_SECRET_ACCESS_KEY", "GITHUB_TOKEN", "HTTPS_PROXY", "USERNAME",
                           "PATH_TOKEN", "MY_QT_KEY", ""})
    QVERIFY2(!crashreporter::keepsVariable(name), name);
}

QTEST_GUILESS_MAIN(TestAuxiliary)
#include "tst_auxiliary.moc"
