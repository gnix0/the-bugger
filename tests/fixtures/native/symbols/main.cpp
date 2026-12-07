#include "shared.h"

volatile int symbol_result;

enum class NativeScalarMode : int { cold = -1, warm = 7 };
NativeScalarMode native_scalar_enum = NativeScalarMode::warm;
bool native_scalar_boolean = true;
float native_scalar_single = 1.5f;
double native_scalar_double = -2.5;
volatile int *native_scalar_pointer = &symbol_result;
const volatile long native_scalar_constant = 9;

int main()
{
    symbol_result = symbol_fixture::left_value() + symbol_fixture::right_value() +
                    symbol_fixture::overload(1) + static_cast<int>(symbol_fixture::overload(2.0));
    return symbol_result == 26 ? 0 : 1;
}
