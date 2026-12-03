// test_loginkey.cpp — the login key and the password rules (arc42 §8.8, ADR-033).

#include "catch.hpp"

#include "services/LoginKey.h"

using namespace ironlog;

namespace {
const QString kSalt = QStringLiteral("00112233445566778899aabbccddeeff");
}

// The expected keys were computed independently, with Python's hashlib:
//   m = hashlib.pbkdf2_hmac("sha256", NFKC(pw).encode(), salt, 1000, 32)
//   hmac.new(m, b"ironlog login key v1", hashlib.sha256).hexdigest()
// If this test fails, every existing account stops working: the server only
// knows the key, never the password.
TEST_CASE("Login key: PBKDF2 then HMAC, exactly as documented", "[login]") {
    login::Kdf kdf;
    kdf.salt = kSalt;
    kdf.iterations = 1000;
    CHECK(login::loginKey(QStringLiteral("correct horse battery staple"), kdf)
          == "dcc17cf9d6b801ffdfcf15eaa0ea591010d0c096d9cbf71c9ee605bc420e701e");
}

TEST_CASE("Login key: the password is NFKC-normalised first", "[login]") {
    login::Kdf kdf;
    kdf.salt = kSalt;
    kdf.iterations = 1000;
    // "ﬁ" ligature and a full-width "Ｆ" type the same password as plain letters.
    const QString fancy = QString::fromUtf8("\xEF\xAC\x81ve \xEF\xBC\xA6ingers in a row 2024");
    const QString plain = QStringLiteral("five Fingers in a row 2024");
    CHECK(login::loginKey(fancy, kdf) == "6d08325b8abf93a7abaf7f1e60bc5cc686fee8cedc71f4004bd01049d99cf1a5");
    CHECK(login::loginKey(fancy, kdf) == login::loginKey(plain, kdf));
}

TEST_CASE("Login key: an unknown KDF gives no key (the app must be updated)", "[login]") {
    login::Kdf kdf;
    kdf.salt = kSalt;
    kdf.name = QStringLiteral("argon2id");
    CHECK(login::loginKey(QStringLiteral("whatever whatever"), kdf).isEmpty());
}

TEST_CASE("Login key: new salts are random 16-byte hex", "[login]") {
    const QString a = login::newSalt(), b = login::newSalt();
    CHECK(a.size() == 32);
    CHECK(a != b);
}

TEST_CASE("Password rules: 15 to 64 characters, counted as people count them", "[login][password]") {
    const QSet<QString> none;
    CHECK(login::check(QStringLiteral("fourteen chars"), "arie", none) == login::Problem::TooShort);
    CHECK(login::check(QStringLiteral("fifteen chars!!"), "arie", none) == login::Problem::None);
    CHECK(login::check(QString(65, QLatin1Char('x')), "arie", none) == login::Problem::TooLong);
    // 15 emoji are 30 UTF-16 units but 15 characters.
    QString emoji;
    for (int i = 0; i < 14; ++i) emoji += QString::fromUtf8("\xF0\x9F\x92\xAA");   // 💪
    CHECK(login::length(emoji) == 14);
    CHECK(login::check(emoji, "arie", none) == login::Problem::TooShort);
    emoji += QString::fromUtf8("\xF0\x9F\x92\xAA");
    CHECK(login::check(emoji, "arie", none) == login::Problem::None);
}

TEST_CASE("Password rules: leaked passwords are refused, whatever the capitals", "[login][password]") {
    const QSet<QString> leaked = login::loadLeaked(QStringLiteral(IRONLOG_SOURCE_DIR "/data/common-passwords.txt"));
    REQUIRE(leaked.size() > 10000);
    CHECK_FALSE(leaked.contains(QStringLiteral("# common and leaked passwords of 15 to 64 characters, lower-case, one per line.")));
    CHECK(login::check(QStringLiteral("passwordpassword"), "arie", leaked) == login::Problem::Leaked);
    CHECK(login::check(QStringLiteral("PasswordPassword"), "arie", leaked) == login::Problem::Leaked);
    CHECK(login::check(QStringLiteral("123456789012345"), "arie", leaked) == login::Problem::Leaked);
    CHECK(login::check(QStringLiteral("purple lunges before breakfast"), "arie", leaked) == login::Problem::None);
}

TEST_CASE("Password rules: the username repeated is refused", "[login][password]") {
    const QSet<QString> none;
    CHECK(login::check(QStringLiteral("ariearieariearie"), "arie", none) == login::Problem::LooksLikeUsername);
    CHECK(login::check(QStringLiteral("arie arie arie arie"), "Arie", none) == login::Problem::LooksLikeUsername);
    CHECK(login::check(QStringLiteral("arie lifts heavy things"), "arie", none) == login::Problem::None);
}

TEST_CASE("Server address: no scheme means https; paths are dropped", "[login][server]") {
    CHECK(login::normalizeServer("ironlog.example.com") == "https://ironlog.example.com");
    CHECK(login::normalizeServer("  https://ironlog.example.com/ ") == "https://ironlog.example.com");
    CHECK(login::normalizeServer("https://ironlog.example.com/app/") == "https://ironlog.example.com");
    CHECK(login::normalizeServer("http://localhost:8081") == "http://localhost:8081");
    CHECK(login::normalizeServer("ftp://x.com").isEmpty());
    CHECK(login::normalizeServer("").isEmpty());
}

TEST_CASE("Usernames: the same rule as the server", "[login]") {
    CHECK(login::validUsername("arie"));
    CHECK(login::validUsername("Arie.2"));          // lower-cased first
    CHECK_FALSE(login::validUsername("ab"));        // too short
    CHECK_FALSE(login::validUsername(".hidden"));   // can't start with a dot
    CHECK_FALSE(login::validUsername("a/b/c"));
    CHECK_FALSE(login::validUsername(QString(33, QLatin1Char('a'))));
}
