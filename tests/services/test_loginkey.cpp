// test_loginkey.cpp — the password stretch must match the standard, or a
// device and the server's `passwd` command would disagree for ever.

#include "catch.hpp"

#include "services/LoginKey.h"

using namespace ironlog;

TEST_CASE("PBKDF2-HMAC-SHA256 matches the published test vectors", "[auth]") {
    // Vectors for password "password", salt "salt" (widely published; RFC 7914 §11 style).
    CHECK(auth::pbkdf2Sha256("password", "salt", 1).toHex() ==
          "120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b");
    CHECK(auth::pbkdf2Sha256("password", "salt", 2).toHex() ==
          "ae4d0c95af6b46d32d0adff928f06dd02a303f8ef3c251dfd6e2d85a95474c43");
    CHECK(auth::pbkdf2Sha256("password", "salt", 4096).toHex() ==
          "c5e478d59288c841aa530db6845c4c8d962893a001ce4e11a4963873aa98134a");
}

TEST_CASE("The login key depends on the password, the salt and the count", "[auth]") {
    const QString salt = QString::fromLatin1(auth::b64("0123456789abcdef"));
    const QString key = auth::loginKey("correct horse battery staple", salt, 1000);
    CHECK(auth::unb64(key.toLatin1()).size() == 32);
    CHECK(key == auth::loginKey("correct horse battery staple", salt, 1000));   // same in, same out
    CHECK(key != auth::loginKey("correct horse battery stapl3", salt, 1000));
    CHECK(key != auth::loginKey("correct horse battery staple", QString::fromLatin1(auth::b64("fedcba9876543210")), 1000));
    CHECK(key != auth::loginKey("correct horse battery staple", salt, 1001));
}

TEST_CASE("Usernames are lowercase and safe as file names", "[auth]") {
    CHECK(auth::normalUsername("  Arie ") == "arie");
    CHECK(auth::validUsername("arie"));
    CHECK(auth::validUsername("a_b-9"));
    CHECK_FALSE(auth::validUsername("ab"));
    CHECK_FALSE(auth::validUsername("../etc"));
    CHECK_FALSE(auth::validUsername("has space"));
    CHECK_FALSE(auth::validUsername("Arie"));
    CHECK_FALSE(auth::validUsername(QString(33, 'a')));
}

TEST_CASE("sameBytes compares whole values", "[auth]") {
    CHECK(auth::sameBytes("abc", "abc"));
    CHECK_FALSE(auth::sameBytes("abc", "abd"));
    CHECK_FALSE(auth::sameBytes("abc", "abcd"));
}
