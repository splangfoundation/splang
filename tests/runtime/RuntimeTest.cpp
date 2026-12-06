#include "sp/runtime/Runtime.h"
#include <gtest/gtest.h>

TEST(RuntimeTest, ArrayAllocationAndElementAccess) {
    void* arr = sp_rt_array_alloc(5, sizeof(int64_t));
    ASSERT_NE(arr, nullptr);
    EXPECT_EQ(sp_rt_array_length(arr), 5);

    sp_rt_array_set_i64(arr, 0, 100);
    sp_rt_array_set_i64(arr, 1, 200);
    sp_rt_array_set_i64(arr, 4, 500);

    EXPECT_EQ(sp_rt_array_get_i64(arr, 0), 100);
    EXPECT_EQ(sp_rt_array_get_i64(arr, 1), 200);
    EXPECT_EQ(sp_rt_array_get_i64(arr, 4), 500);

    sp_rt_free(arr);
}

TEST(RuntimeTest, ArrayFloatingPointElements) {
    void* arr = sp_rt_array_alloc(3, sizeof(double));
    ASSERT_NE(arr, nullptr);
    EXPECT_EQ(sp_rt_array_length(arr), 3);

    sp_rt_array_set_f64(arr, 0, 3.14);
    sp_rt_array_set_f64(arr, 1, 2.718);
    sp_rt_array_set_f64(arr, 2, 1.414);

    EXPECT_DOUBLE_EQ(sp_rt_array_get_f64(arr, 0), 3.14);
    EXPECT_DOUBLE_EQ(sp_rt_array_get_f64(arr, 1), 2.718);
    EXPECT_DOUBLE_EQ(sp_rt_array_get_f64(arr, 2), 1.414);

    sp_rt_free(arr);
}

TEST(RuntimeTest, DynamicListOperations) {
    void* list = sp_rt_list_alloc(sizeof(int64_t), 4);
    ASSERT_NE(list, nullptr);
    EXPECT_EQ(sp_rt_list_size(list), 0);

    sp_rt_list_push_i64(list, 10);
    sp_rt_list_push_i64(list, 20);
    sp_rt_list_push_i64(list, 30);
    EXPECT_EQ(sp_rt_list_size(list), 3);

    EXPECT_EQ(sp_rt_list_get_i64(list, 0), 10);
    EXPECT_EQ(sp_rt_list_get_i64(list, 1), 20);
    EXPECT_EQ(sp_rt_list_get_i64(list, 2), 30);

    sp_rt_list_set_i64(list, 1, 99);
    EXPECT_EQ(sp_rt_list_get_i64(list, 1), 99);

    int64_t popped = sp_rt_list_pop_i64(list);
    EXPECT_EQ(popped, 30);
    EXPECT_EQ(sp_rt_list_size(list), 2);
}

TEST(RuntimeTest, MapStringAndIntKeyOperations) {
    void* map = sp_rt_map_alloc();
    ASSERT_NE(map, nullptr);
    EXPECT_EQ(sp_rt_map_size(map), 0);

    // String keys
    sp_rt_map_set_str(map, "Shanto", 21);
    sp_rt_map_set_str(map, "Alice", 25);
    EXPECT_TRUE(sp_rt_map_contains_str(map, "Shanto"));
    EXPECT_TRUE(sp_rt_map_contains_str(map, "Alice"));
    EXPECT_FALSE(sp_rt_map_contains_str(map, "Bob"));

    EXPECT_EQ(sp_rt_map_get_str(map, "Shanto"), 21);
    EXPECT_EQ(sp_rt_map_get_str(map, "Alice"), 25);

    // Int keys
    sp_rt_map_set_i64(map, 101, 500);
    EXPECT_EQ(sp_rt_map_get_i64(map, 101), 500);
    EXPECT_EQ(sp_rt_map_size(map), 3);
}

// ---------------------------------------------------------------------------
// Phase 11: Deterministic ARC and Memory Lifecycle Tests
// ---------------------------------------------------------------------------

static int g_dtor_invocations = 0;
static void test_dtor_callback(void* ptr) {
    (void)ptr;
    g_dtor_invocations++;
}

TEST(RuntimeTest, ARCAllocationRetainReleaseLifecycle) {
    g_dtor_invocations = 0;
    uint64_t initial_arc_objs = sp_rt_mem_active_arc_objects();

    // Allocate an ARC object with 64 bytes payload
    void* obj = sp_rt_arc_alloc(64, test_dtor_callback);
    ASSERT_NE(obj, nullptr);
    EXPECT_EQ(sp_rt_strong_count(obj), 1u);
    EXPECT_EQ(sp_rt_weak_count(obj), 1u);
    EXPECT_EQ(sp_rt_mem_active_arc_objects(), initial_arc_objs + 1);

    // Retain object
    void* retained = sp_rt_retain(obj);
    EXPECT_EQ(retained, obj);
    EXPECT_EQ(sp_rt_strong_count(obj), 2u);

    // Release once: destructor should NOT run yet
    sp_rt_release(obj);
    EXPECT_EQ(sp_rt_strong_count(obj), 1u);
    EXPECT_EQ(g_dtor_invocations, 0);

    // Release second time: destructor MUST run immediately
    sp_rt_release(obj);
    EXPECT_EQ(g_dtor_invocations, 1);
    EXPECT_EQ(sp_rt_mem_active_arc_objects(), initial_arc_objs);
}

TEST(RuntimeTest, WeakReferenceCycleBreakingLifecycle) {
    g_dtor_invocations = 0;

    void* strong = sp_rt_arc_alloc(32, test_dtor_callback);
    ASSERT_NE(strong, nullptr);

    // Create weak pointer
    void* weak = sp_rt_weak_create(strong);
    ASSERT_NE(weak, nullptr);
    EXPECT_EQ(sp_rt_strong_count(strong), 1u);
    EXPECT_EQ(sp_rt_weak_count(strong), 2u); // 1 internal for strong + 1 external weak

    // Upgrade weak reference while strong is still alive: succeeds
    void* upgraded = sp_rt_weak_upgrade(weak);
    ASSERT_NE(upgraded, nullptr);
    EXPECT_EQ(upgraded, strong);
    EXPECT_EQ(sp_rt_strong_count(strong), 2u);

    // Release the upgraded strong reference
    sp_rt_release(upgraded);
    EXPECT_EQ(sp_rt_strong_count(strong), 1u);
    EXPECT_EQ(g_dtor_invocations, 0);

    // Drop the primary strong reference
    sp_rt_release(strong);
    EXPECT_EQ(g_dtor_invocations, 1); // Destructor ran!

    // Try to upgrade after strong destruction: MUST return nullptr
    void* dead_upgrade = sp_rt_weak_upgrade(weak);
    EXPECT_EQ(dead_upgrade, nullptr);

    // Finally drop the weak reference
    sp_rt_weak_release(weak);
}

TEST(RuntimeTest, MemoryArenaAllocationAndReset) {
    void* arena = sp_rt_arena_create(1024); // 1 KB arena
    ASSERT_NE(arena, nullptr);
    EXPECT_EQ(sp_rt_arena_allocated(arena), 0u);

    // Allocate 100 bytes
    void* p1 = sp_rt_arena_alloc(arena, 100, 8);
    ASSERT_NE(p1, nullptr);
    EXPECT_EQ(sp_rt_arena_allocated(arena), 100u);

    // Allocate 200 bytes
    void* p2 = sp_rt_arena_alloc(arena, 200, 8);
    ASSERT_NE(p2, nullptr);
    EXPECT_GE(sp_rt_arena_allocated(arena), 300u);

    // Reset arena: allocations reset to 0 with zero free overhead
    sp_rt_arena_reset(arena);
    EXPECT_EQ(sp_rt_arena_allocated(arena), 0u);

    // Reallocate after reset
    void* p3 = sp_rt_arena_alloc(arena, 50, 8);
    ASSERT_NE(p3, nullptr);
    EXPECT_EQ(sp_rt_arena_allocated(arena), 50u);

    sp_rt_arena_destroy(arena);
}

static int g_closure_env_dtors = 0;
static int64_t g_last_closure_env_value = 0;
static void test_closure_env_dtor(void* env) {
    g_closure_env_dtors++;
    if (env) {
        g_last_closure_env_value = *static_cast<int64_t*>(env);
    }
}

static int64_t plain_add_ten(int64_t x) { return x + 10; }
static int64_t closure_add_env(void* env, int64_t x) {
    return *static_cast<int64_t*>(env) + x;
}

TEST(RuntimeTest, ClosureAllocationLifecycleAndHigherOrderDispatch) {
    g_closure_env_dtors = 0;
    g_last_closure_env_value = 0;
    uint64_t initial_arc = sp_rt_mem_active_arc_objects();

    // Plain function pointer must safely return false for sp_rt_is_closure
    void* raw_fn = reinterpret_cast<void*>(&plain_add_ten);
    EXPECT_FALSE(sp_rt_is_closure(raw_fn));
    EXPECT_EQ(sp_rt_closure_fn(raw_fn), raw_fn);
    EXPECT_EQ(sp_rt_closure_env(raw_fn), nullptr);

    void* cl = sp_rt_closure_alloc(reinterpret_cast<void*>(&closure_add_env), sizeof(int64_t), test_closure_env_dtor);
    ASSERT_NE(cl, nullptr);
    EXPECT_TRUE(sp_rt_is_closure(cl));
    EXPECT_EQ(sp_rt_closure_fn(cl), reinterpret_cast<void*>(&closure_add_env));
    void* env = sp_rt_closure_env(cl);
    ASSERT_NE(env, nullptr);
    *static_cast<int64_t*>(env) = 42;
    EXPECT_EQ(sp_rt_mem_active_arc_objects(), initial_arc + 1);

    // Higher-order array map with closure
    void* arr = sp_rt_array_alloc(3, sizeof(int64_t));
    sp_rt_array_set_i64(arr, 0, 1);
    sp_rt_array_set_i64(arr, 1, 2);
    sp_rt_array_set_i64(arr, 2, 3);
    void* mapped = sp_rt_array_map(arr, reinterpret_cast<int64_t (*)(int64_t)>(cl));
    ASSERT_NE(mapped, nullptr);
    EXPECT_EQ(sp_rt_array_get_i64(mapped, 0), 43);
    EXPECT_EQ(sp_rt_array_get_i64(mapped, 1), 44);
    EXPECT_EQ(sp_rt_array_get_i64(mapped, 2), 45);
    sp_rt_free(arr);
    sp_rt_free(mapped);

    // Retain + release twice -> env destructor runs exactly once
    sp_rt_retain(cl);
    sp_rt_release(cl);
    EXPECT_EQ(g_closure_env_dtors, 0);
    sp_rt_release(cl);
    EXPECT_EQ(g_closure_env_dtors, 1);
    EXPECT_EQ(g_last_closure_env_value, 42);
    EXPECT_EQ(sp_rt_mem_active_arc_objects(), initial_arc);
}

static int g_map_obj_dtors = 0;
static void test_map_obj_dtor(void* p) {
    (void)p;
    g_map_obj_dtors++;
}

static bool pred_gt_threshold(void* env, int64_t x) {
    return x > *static_cast<int64_t*>(env);
}

static bool pred_all_positive(int64_t x) {
    return x > 0;
}

TEST(RuntimeTest, TypedMapDoubleAndObjectARCStorageAndCombinators) {
    g_map_obj_dtors = 0;
    uint64_t initial_arc = sp_rt_mem_active_arc_objects();

    // 1. Double values preserve exact IEEE-754 bits
    void* fmap = sp_rt_map_alloc();
    ASSERT_NE(fmap, nullptr);
    sp_rt_map_set_str_f64(fmap, "pi", 3.14159);
    sp_rt_map_set_i64_f64(fmap, 7, 2.71828);
    EXPECT_DOUBLE_EQ(sp_rt_map_get_str_f64(fmap, "pi"), 3.14159);
    EXPECT_DOUBLE_EQ(sp_rt_map_get_i64_f64(fmap, 7), 2.71828);
    EXPECT_DOUBLE_EQ(sp_rt_map_get_str_f64(fmap, "missing"), 0.0);
    sp_rt_release(fmap);

    // 2. ARC object values retain on store and release on overwrite, remove, and map destroy
    void* omap = sp_rt_map_alloc();
    void* o1 = sp_rt_arc_alloc(16, test_map_obj_dtor);
    void* o2 = sp_rt_arc_alloc(16, test_map_obj_dtor);
    sp_rt_map_set_str_obj(omap, "a", o1);
    EXPECT_EQ(sp_rt_strong_count(o1), 2u);

    // Release caller share of o1 -> still kept alive by omap
    sp_rt_release(o1);
    EXPECT_EQ(g_map_obj_dtors, 0);

    // Overwrite key "a" with o2 -> o1 is released & destroyed!
    sp_rt_map_set_str_obj(omap, "a", o2);
    EXPECT_EQ(g_map_obj_dtors, 1);
    EXPECT_EQ(sp_rt_strong_count(o2), 2u);
    sp_rt_release(o2);
    EXPECT_EQ(g_map_obj_dtors, 1);

    // keys() & values()
    void* keys = sp_rt_map_keys(omap);
    EXPECT_EQ(sp_rt_array_length(keys), 1);
    void* vals = sp_rt_map_values(omap);
    EXPECT_EQ(sp_rt_array_length(vals), 1);
    EXPECT_EQ(sp_rt_strong_count(o2), 2u); // retained in vals
    sp_rt_release(keys);
    sp_rt_release(vals);
    EXPECT_EQ(sp_rt_strong_count(o2), 1u);

    // Destroy omap -> o2 destroyed
    sp_rt_release(omap);
    EXPECT_EQ(g_map_obj_dtors, 2);
    EXPECT_EQ(sp_rt_mem_active_arc_objects(), initial_arc);

    // 3. any/all/find combinators with capturing closure predicate
    void* list = sp_rt_list_alloc(sizeof(int64_t), 4);
    sp_rt_list_push_i64(list, 2);
    sp_rt_list_push_i64(list, 5);
    sp_rt_list_push_i64(list, 8);

    void* cl = sp_rt_closure_alloc(reinterpret_cast<void*>(&pred_gt_threshold), sizeof(int64_t), nullptr);
    *static_cast<int64_t*>(sp_rt_closure_env(cl)) = 4;
    EXPECT_TRUE(sp_rt_list_any(list, reinterpret_cast<int64_t (*)(int64_t)>(cl)));
    EXPECT_FALSE(sp_rt_list_all(list, reinterpret_cast<int64_t (*)(int64_t)>(cl)));
    EXPECT_EQ(sp_rt_list_find(list, reinterpret_cast<int64_t (*)(int64_t)>(cl)), 5);
    EXPECT_TRUE(sp_rt_list_all(list, reinterpret_cast<int64_t (*)(int64_t)>(&pred_all_positive)));

    sp_rt_release(cl);
    sp_rt_release(list);
    EXPECT_EQ(sp_rt_mem_active_arc_objects(), initial_arc);
}

TEST(RuntimeTest, MemoryStatsTracksAllocFreePeakAndArcTelemetry) {
    SPMemoryStats before = sp_rt_memory_stats();

    void* p1 = sp_rt_alloc(256);
    ASSERT_NE(p1, nullptr);
    void* a1 = sp_rt_arc_alloc(128, nullptr);
    ASSERT_NE(a1, nullptr);
    sp_rt_retain(a1);
    sp_rt_release(a1);

    SPMemoryStats mid = sp_rt_memory_stats();
    EXPECT_GE(mid.totalAllocations, before.totalAllocations + 2);
    EXPECT_EQ(mid.liveAllocations, before.liveAllocations + 2);
    EXPECT_GT(mid.liveBytes, before.liveBytes);
    EXPECT_GE(mid.peakBytes, mid.liveBytes);
    EXPECT_GE(mid.arcRetains, before.arcRetains + 1);
    EXPECT_GE(mid.arcReleases, before.arcReleases + 1);

    EXPECT_EQ(sp_rt_mem_live_allocations(), mid.liveAllocations);
    EXPECT_EQ(sp_rt_mem_total_allocations(), mid.totalAllocations);
    EXPECT_EQ(sp_rt_mem_live_bytes(), mid.liveBytes);
    EXPECT_EQ(sp_rt_mem_peak_bytes(), mid.peakBytes);
    EXPECT_EQ(sp_rt_mem_arc_retains(), mid.arcRetains);
    EXPECT_EQ(sp_rt_mem_arc_releases(), mid.arcReleases);

    sp_rt_free(p1);
    sp_rt_release(a1);

    SPMemoryStats after{};
    sp_rt_mem_get_stats(&after);
    EXPECT_EQ(after.liveAllocations, before.liveAllocations);
    EXPECT_EQ(after.liveBytes, before.liveBytes);
    EXPECT_GE(after.totalFrees, before.totalFrees + 2);
    EXPECT_GE(after.peakBytes, mid.liveBytes);
    EXPECT_EQ(sp_rt_mem_total_frees(), after.totalFrees);
}
