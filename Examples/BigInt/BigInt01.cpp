#include "Qentem/BigInt.hpp"
#include "Qentem/StringStream.hpp"
#include "Qentem/QConsole.hpp"

/*
mkdir Build
c++ -g ./Examples/BigInt/BigInt01.cpp -I ./Include -o ./Build/QTest.bin
./Build/QTest.bin
*/

///////////////////////////////////////
using Qentem::BigInt;
using Qentem::QConsole;
using Qentem::StringStream;
///////////////////////////////////////
template <typename BigInt_T>
QENTEM_NOINLINE static void BigIntToStream(StringStream<char> &stream, BigInt_T b_int) {
    using namespace Qentem;

    stream.Clear();

    if (b_int.IsNotZero()) {
        Digit::BigIntToString(stream, b_int);

        StringUtils::Reverse(stream.Storage(), SizeT{0}, static_cast<SizeT>(stream.Length()),
                             static_cast<SizeT>(stream.Length()));
    } else {
        stream.Write('0');
    }
}

///////////////////////////////////////
int main() {
    StringStream<char> stream{};

    // 1024 is the number of bits, and it can be much bigger.
    BigInt<unsigned long long, 1024U> b_int{};
    // or
    // BigInt<unsigned long long, 2048U> b_int;

    b_int = 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;
    b_int <<= 64U;
    b_int |= 0xFFFFFFFFFFFFFFFFULL;

    BigIntToStream(stream, b_int);
    QConsole::Print(stream, "\n\n");

    // Output:
    // 179769313486231590772930519078902473361797697894230657273430081157732675805500963132708477322407536021120113879871393357658789768814416622492847430639474124377767893424865485276302219601246094119453082952085005768838150682342462881473913110540827237163350510684586298239947245938479716304835356329624224137215

    ////////// unsigned short 128-bit /////////////

    BigInt<unsigned short, 128U> b_int2 = 0xFFFFU;
    b_int2 <<= 16U;
    b_int2 |= 0xFFFFU;
    b_int2 <<= 16U;
    b_int2 |= 0xFFFFU;
    b_int2 <<= 16U;
    b_int2 |= 0xFFFFU;
    b_int2 <<= 16U;
    b_int2 |= 0xFFFFU;
    b_int2 <<= 16U;
    b_int2 |= 0xFFFFU;
    b_int2 <<= 16U;
    b_int2 |= 0xFFFFU;
    b_int2 <<= 16U;
    b_int2 |= 0xFFFFU;

    BigIntToStream(stream, b_int2);
    QConsole::Print(stream, "\n\n");

    // Output: 340282366920938463463374607431768211455

    ////////// unsigned int 128-bit /////////////

    BigInt<unsigned int, 128U> b_int3 = 0xFFFFFFFFU;
    b_int3 <<= 32U;
    b_int3 |= 0xFFFFFFFFU;

    BigIntToStream(stream, b_int3);
    QConsole::Print(stream, "\n\n");

    // Output: 18446744073709551615

    b_int3 *= 4294967295U;
    b_int3 *= 4294967295U;

    BigIntToStream(stream, b_int3);
    QConsole::Print(stream, "\n\n");

    // Output: 340282366762482138434845932253270245375

    QConsole::Print("Remaining: ", b_int3.Divide(1000000000U), '\n');
    // Output: Remaining: 270245375
    BigIntToStream(stream, b_int3);
    QConsole::Print(stream, "\n\n");

    // Output: 340282366762482138434845932253

    // Also
    // b_int3 += number;
    // b_int3 -= number;
    // b_int3 &= number;
    // b_int3 /= number;
}
