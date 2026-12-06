# Changelog

## [4.1.1] - 2026-12-06

### Language & Compiler
- **Capturing Closures & First-Class Functions (Phase 1):** Lexical variable and `this` capture into ARC-managed `SPClosureObject` environments with automatic destructor cleanup and uniform indirect call dispatch across lambdas, closures, free functions, and functional collection methods (`map`, `filter`, `reduce`, `any`, `all`, `find`).
- **Rich Collections & Typed Literals (Phase 2):** Typed `Map<K, V>` literals (`{"k": v}`, `{1: "a"}`), empty map inference, and typed `double` / `object` map storage with ARC retain/release lifecycle.
- **ARC Leak Closures & Optimizer (Phase 3):** Eliminated leaks on queue/stack/deque/remove/reduce/coalesce/ternary paths, added scope-local `EscapeAnalysis` retain/release elision, and verified zero live-object leaks.
- **Async/Await & Control-Flow Completeness (Phase 4):** Inline `finally` execution for `break`/`continue` inside `try/finally`, `Result<T, E>` & `Option<T>` parameters in `async fn` state machines, `Async.joinAll*`, loser-cancelling `Async.raceCancel*`, and `Async.timeout*` returning `Result<T, AsyncError>`.
- **Native FFI & Self-Hosted Frontend (Phase 7):** Direct `&GLOBAL`, `&Class.staticField`, and `extern "C"` global variable lowering, hardened non-capturing C FFI callbacks (`qsort` verified end-to-end) with capturing-closure guards, and native compilation/execution of `compiler/self_hosted/main.sp`.

### Runtime & Standard Library
- **EventLoop Performance & Cross-Platform Backends (Phase 5):** Persistent dirty-tracked `WSAPoll` descriptor buffer on Windows and native macOS `kqueue`/`kevent` readiness backend.
- **HTTP/1.1 Keep-Alive Connection Pooling (Phase 5):** Per-host idle socket pool (`HttpClientOptions::keepAlive`, TTL, max idle per host, stale-socket retry, `HttpClient::clearConnectionPool`) and non-starving `HttpServer::handleClient` idle polling.
- **Runtime Telemetry (Phase 5):** Atomic heap/ARC counters exposed via `sp_rt_memory_stats()` and `std.mem.stats()` (`MemoryStats`).

### Developer Tooling & SDK
- **LSP (`spls`) (Phase 6):** Compliant RFC 8259 `\uXXXX` and UTF-16 surrogate pair decoding in JSON-RPC parser plus cross-file go-to-definition, workspace indexing, and `stdlib` hover signatures.
- **Package Manager (`spm`) (Phase 6):** Unified `spm test`, `spm fmt [--check]`, and `spm doc` project commands.
- **CMake SDK Export (Phase 6):** Installable `SPConfig.cmake`, `SPCompilerConfig.cmake`, and `SPRuntimeConfig.cmake` package targets (`SP::sp_compiler`, `SP::sp_runtime`).
