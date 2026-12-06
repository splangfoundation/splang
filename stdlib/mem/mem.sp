module std.mem;

// Runtime memory management and arena allocator bindings
extern "C" {
    fn sp_rt_arena_create(int initialCapacity) -> int;
    fn sp_rt_arena_alloc(int arena, int size) -> int;
    fn sp_rt_arena_reset(int arena);
    fn sp_rt_arena_destroy(int arena);
    fn sp_rt_arena_allocated_bytes(int arena) -> int;
    fn sp_rt_mem_allocated_bytes() -> int;
    fn sp_rt_mem_live_objects() -> int;
    fn sp_rt_mem_live_allocations() -> int;
    fn sp_rt_mem_total_allocations() -> int;
    fn sp_rt_mem_total_frees() -> int;
    fn sp_rt_mem_live_bytes() -> int;
    fn sp_rt_mem_peak_bytes() -> int;
    fn sp_rt_mem_arc_retains() -> int;
    fn sp_rt_mem_arc_releases() -> int;
}

/**
 * High-performance regional memory arena for request-scoped batch allocations.
 * Enables O(1) bulk allocation and fast bulk reset without individual free overhead.
 */
public class Arena {
    private int handle;

    public Arena() {
        this.handle = sp_rt_arena_create(65536);
    }

    public Arena(int initialCapacity) {
        this.handle = sp_rt_arena_create(initialCapacity);
    }

    public fn alloc(int size) -> int {
        return sp_rt_arena_alloc(this.handle, size);
    }

    public fn reset() {
        sp_rt_arena_reset(this.handle);
    }

    public fn destroy() {
        if (this.handle != 0) {
            sp_rt_arena_destroy(this.handle);
            this.handle = 0;
        }
    }

    public fn allocatedBytes() -> int {
        return sp_rt_arena_allocated_bytes(this.handle);
    }
}

/**
 * Returns total currently tracked heap memory allocated across the SP runtime in bytes.
 */
public fn totalAllocatedBytes() -> int {
    return sp_rt_mem_allocated_bytes();
}

/**
 * Returns total count of live reference-counted objects currently managed by the SP runtime.
 */
public fn totalLiveObjects() -> int {
    return sp_rt_mem_live_objects();
}

/**
 * Snapshot of runtime heap allocation and ARC reference-counting telemetry.
 */
public class MemoryStats {
    public int liveAllocations;
    public int totalAllocations;
    public int totalFrees;
    public int liveBytes;
    public int peakBytes;
    public int arcRetains;
    public int arcReleases;

    public MemoryStats() {
        this.liveAllocations = 0;
        this.totalAllocations = 0;
        this.totalFrees = 0;
        this.liveBytes = 0;
        this.peakBytes = 0;
        this.arcRetains = 0;
        this.arcReleases = 0;
    }
}

/**
 * Returns a consistent snapshot of atomic runtime memory and ARC counters.
 */
public fn stats() -> MemoryStats {
    let s = new MemoryStats();
    s.liveAllocations = sp_rt_mem_live_allocations();
    s.totalAllocations = sp_rt_mem_total_allocations();
    s.totalFrees = sp_rt_mem_total_frees();
    s.liveBytes = sp_rt_mem_live_bytes();
    s.peakBytes = sp_rt_mem_peak_bytes();
    s.arcRetains = sp_rt_mem_arc_retains();
    s.arcReleases = sp_rt_mem_arc_releases();
    return s;
}
