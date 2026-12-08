#include "Walrus.h"
#include "runtime/ObjectType.h"

#include <cstdio>

using namespace Walrus;

int main()
{
    const FunctionType signature(0, 0, 0, 0);
    const FunctionType otherSignature(Value::I32);
    const Type element(Value::NullDefinedRef, &signature);
    const Type unresolved(Value::NullDefinedRef, nullptr);

    if (unresolved.matchesExactly(element) || element.matchesExactly(unresolved) || unresolved.matchesExactly(unresolved)) {
        std::fputs("A concrete element type without an identity matched\n", stderr);
        return 1;
    }
    if (!element.matchesExactly(element)
        || element.matchesExactly(Type(Value::NullDefinedRef, &otherSignature))
        || element.matchesExactly(Type(Value::DefinedRef, &signature))) {
        std::fputs("Concrete element types must match in identity and nullability\n", stderr);
        return 1;
    }
    if (!Type(Value::NullFuncRef).matchesExactly(Type(Value::NullFuncRef))) {
        std::fputs("Equal abstract element types must match\n", stderr);
        return 1;
    }
    return 0;
}
