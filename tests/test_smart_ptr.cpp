#include "test_smart_ptr.h"
#include "test_check.h"

#include <Node/ENode.h>
#include <SmartPtr/ESmartPtr.h>

namespace
{
class DerivedNode : public ENode
{
public:
    int value = 0;
};
}

void testSmartPtrDynamicCast()
{
    ESmartPtr<DerivedNode> derived(new DerivedNode());
    derived->value = 42;

    ESmartPtr<ENode> base = derived;
    ESmartPtr<DerivedNode> back = ESmartPtr<ENode>::dynamicCast<DerivedNode>(base);

    CHECK(back.get() == derived.get());
    CHECK(back->value == 42);
    CHECK(derived->getRefCount() == 3);

    ESmartPtr<ENode> plain(new ENode());
    ESmartPtr<DerivedNode> invalid = ESmartPtr<ENode>::dynamicCast<DerivedNode>(plain);
    CHECK(invalid.get() == nullptr);
}
