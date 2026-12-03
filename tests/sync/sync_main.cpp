// Catch2's runner with a QCoreApplication around it: the sync tests use the
// network, and Qt's network classes need an application object.
#define CATCH_CONFIG_RUNNER
#include "catch.hpp"

#include <QCoreApplication>

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    return Catch::Session().run(argc, argv);
}
