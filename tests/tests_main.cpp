#include "test_check.h"
#include "test_smart_ptr.h"
#include "test_enode_tree.h"
#include "test_enode_model.h"
#include "test_emanager.h"
#include "test_eid.h"
#include "test_etimer.h"
#include "test_emainthreadpolling.h"
#include "test_enode_meta.h"
#include "test_autogen.h"
#include "test_reflection_cache.h"
#include "test_file_info.h"
#include "test_plugin_loader.h"
#include "test_matrix_scale.h"
#include "test_string_util.h"
#include "test_default_init.h"
#include "test_i18n.h"
#include "test_ecommand_manager.h"
#include "test_evariant.h"
#include "test_serializer.h"
#include "test_document.h"

#include <cstdio>
#include <type_traits>

#include <Node/ENode.h>
#include <Node/ENodeMeta.h>
#include <Node/ENodeMetaFunction.h>

int g_failures = 0;

static_assert(!std::is_copy_constructible<ENode>::value, "ENode must not be copyable");
static_assert(!std::is_copy_assignable<ENode>::value, "ENode must not be copy-assignable");
static_assert(!std::is_copy_constructible<ENodeMeta>::value, "ENodeMeta must not be copyable");
static_assert(!std::is_copy_assignable<ENodeMeta>::value, "ENodeMeta must not be copy-assignable");
static_assert(!std::is_copy_constructible<ENodeMetaFunction>::value,
              "ENodeMetaFunction must not be copyable");
static_assert(!std::is_copy_assignable<ENodeMetaFunction>::value,
              "ENodeMetaFunction must not be copy-assignable");

int main()
{
    testSmartPtrDynamicCast();
    testENodeTree();
    testEModel();
    testEManager();
    testEID();
    testETimer();
    testEMainThreadPolling();
    testENodeMeta();
    testAutogen();
    testReflectionCache();
    testFileInfo();
    testPluginLoader();
    testMatrixScale();
    testStringUtil();
    testDefaultInit();
    testI18n();
    testECommandManager();
    testEVariant();
    testSerializer();
    testDocument();

    if (g_failures == 0)
    {
        std::printf("ALL TESTS PASSED\n");
        return 0;
    }

    std::printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}
