#include "ToCharsHelperTest.hpp"

int main() {
    Qentem::QTest::PrintInfo();
    const int ret = Qentem::Test::RunToCharsHelperTests();
    Qentem::QTest::PrintMemoryStatus();

    return ret;
}
