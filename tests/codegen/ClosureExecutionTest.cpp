#include <gtest/gtest.h>
#include "sp/lexer/Lexer.h"
#include "sp/parser/Parser.h"
#include "sp/sema/SemanticAnalyzer.h"
#include "sp/sema/ModuleLoader.h"
#include "sp/ir/IRBuilder.h"
#include "sp/codegen/LLVMGenerator.h"
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;
using namespace sp;

namespace {

fs::path getOutputDir() {
#ifdef SP_PROJECT_ROOT
    fs::path p = fs::path(SP_PROJECT_ROOT) / "build";
    if (fs::exists(p)) return p;
#endif
    return fs::temp_directory_path();
}

std::string runSPProgram(const std::string& source, const std::string& testName) {
    diagnostics::DiagnosticEngine diags(std::cerr);
    lexer::Lexer lexer(source, testName + ".sp", &diags);
    auto tokens = lexer.tokenizeAll();
    if (diags.hasErrors()) return "LEXER_ERROR";

    parser::Parser parser(tokens, testName + ".sp", &diags);
    auto program = parser.parseProgram();
    if (diags.hasErrors() || !program) return "PARSER_ERROR";

    sema::ModuleLoader moduleLoader(diags);
    if (!moduleLoader.loadAndMergeAll(*program, testName + ".sp")) return "MODULE_ERROR";

    sema::SemanticAnalyzer sema(diags);
    if (!sema.analyze(*program) || diags.hasErrors()) return "SEMA_ERROR";

    ir::IRBuilder builder(sema);
    auto module = builder.build(*program, testName);
    if (!module) return "IR_ERROR";

    fs::path exePath = getOutputDir() / (testName + ".exe");
    codegen::CodegenOptions opts;
    codegen::LLVMGenerator generator(opts);

    if (!generator.compileToExecutable(*module, exePath.string())) {
        return "CODEGEN_ERROR: " + generator.getLastError();
    }

    std::string outPath = exePath.string() + ".out.txt";
    std::string cmd = "\"" + exePath.string() + "\" > \"" + outPath + "\" 2>&1";
#if defined(_WIN32)
    std::string fullCmd = "\"" + cmd + "\"";
    int code = std::system(fullCmd.c_str());
#else
    int code = std::system(cmd.c_str());
#endif
    (void)code;
    std::ifstream in(outPath);
    std::ostringstream ss;
    ss << in.rdbuf();
    in.close();

    std::error_code ec;
    fs::remove(outPath, ec);
    fs::remove(exePath, ec);
    return ss.str();
}

} // namespace

TEST(ClosureExecutionTest, CapturePrimitivesIntFloatString) {
    const std::string source = R"(
        fn main() {
            let offset = 100;
            let scale = 2.5;
            let prefix = "val=";
            let formatVal = (int x) => {
                let adj = x + offset;
                println(prefix + adj);
                return adj;
            };
            let mulFloat = (float y) => y * scale;

            println(formatVal(23));
            println(mulFloat(4.0));
        }
    )";

    std::string output = runSPProgram(source, "closure_primitives");
    EXPECT_NE(output.find("val=123"), std::string::npos) << output;
    EXPECT_NE(output.find("123"), std::string::npos) << output;
    EXPECT_NE(output.find("10"), std::string::npos) << output;
}

TEST(ClosureExecutionTest, StatefulCounterClosuresAndReturnedClosure) {
    const std::string source = R"(
        fn makeCounter(int start) -> fn() -> int {
            var count = start;
            return () => {
                count = count + 1;
                return count;
            };
        }

        fn main() {
            let c1 = makeCounter(10);
            let c2 = makeCounter(100);
            println(c1());
            println(c1());
            println(c2());
            println(c1());
            // Immediate invocation of returned closure temporary
            println(makeCounter(50)());
        }
    )";

    std::string output = runSPProgram(source, "closure_counter");
    EXPECT_NE(output.find("11\n"), std::string::npos) << output;
    EXPECT_NE(output.find("12\n"), std::string::npos) << output;
    EXPECT_NE(output.find("101\n"), std::string::npos) << output;
    EXPECT_NE(output.find("13\n"), std::string::npos) << output;
    EXPECT_NE(output.find("51\n"), std::string::npos) << output;
}

TEST(ClosureExecutionTest, FirstClassFunctionMixedClosurePlainLambdaAndFreeFunction) {
    const std::string source = R"(
        fn triple(int x) -> int {
            return x * 3;
        }

        fn applyTwice(fn(int) -> int f, int x) -> int {
            return f(f(x));
        }

        fn main() {
            let delta = 5;
            let addDelta = (int x) => x + delta;
            let incOne = (int x) => x + 1;

            println(applyTwice(addDelta, 10));
            println(applyTwice(incOne, 10));
            println(applyTwice(triple, 2));
        }
    )";

    std::string output = runSPProgram(source, "closure_mixed_dispatch");
    EXPECT_NE(output.find("20\n"), std::string::npos) << output;
    EXPECT_NE(output.find("12\n"), std::string::npos) << output;
    EXPECT_NE(output.find("18\n"), std::string::npos) << output;
}

TEST(ClosureExecutionTest, HigherOrderCollectionMethodsWithCapturingClosures) {
    const std::string source = R"(
        fn main() {
            let nums = [1, 2, 3, 4, 5];
            let factor = 10;
            let offset = 3;
            let mapped = nums.map((int x) => x * factor + offset);
            for (v in mapped) {
                println(v);
            }

            let threshold = 3;
            let filtered = nums.filter((int x) => x > threshold);
            for (v in filtered) {
                println(v);
            }

            let bonus = 1;
            let reduced = nums.reduce((int acc, int x) => acc + x + bonus, 0);
            println(reduced);

            let list = new List<int>();
            list.push(2);
            list.push(4);
            let mappedList = list.map((int x) => x + factor);
            for (item in mappedList) {
                println(item);
            }
        }
    )";

    std::string output = runSPProgram(source, "closure_collections");
    EXPECT_NE(output.find("13\n"), std::string::npos) << output;
    EXPECT_NE(output.find("53\n"), std::string::npos) << output;
    EXPECT_NE(output.find("4\n"), std::string::npos) << output;
    EXPECT_NE(output.find("5\n"), std::string::npos) << output;
    EXPECT_NE(output.find("20\n"), std::string::npos) << output;
    EXPECT_NE(output.find("12\n"), std::string::npos) << output;
    EXPECT_NE(output.find("14\n"), std::string::npos) << output;
}

TEST(ClosureExecutionTest, NestedClosuresPropagateMultiLevelCaptures) {
    const std::string source = R"(
        fn makeAffine(int factor) -> fn(int) -> fn(int) -> int {
            return (int bias) => (int x) => x * factor + bias;
        }

        fn main() {
            let f1 = makeAffine(4)(7);
            let builder = makeAffine(3);
            let f2 = builder(2);
            println(f1(5));
            println(f2(10));
        }
    )";

    std::string output = runSPProgram(source, "closure_nested");
    EXPECT_NE(output.find("27\n"), std::string::npos) << output;
    EXPECT_NE(output.find("32\n"), std::string::npos) << output;
}

TEST(ClosureExecutionTest, MethodClosureCapturesThisAndKeepsReceiverAliveNoLeak) {
    const std::string source = R"(
        class Counter {
            int value;
            Counter(int v) { this.value = v; }
            fn makeAdder() -> fn(int) -> int {
                return (int x) => this.value + x;
            }
        }

        fn runScope() -> int {
            let c = new Counter(40);
            let adder = c.makeAdder();
            return adder(2);
        }

        fn makeEscapingAdder() -> fn(int) -> int {
            let c = new Counter(90);
            return c.makeAdder();
        }

        fn runEscaping() -> int {
            let adder = makeEscapingAdder();
            return adder(9);
        }

        fn main() {
            let before = totalLiveObjects();
            println(runScope());
            println(runEscaping());
            let after = totalLiveObjects();
            println(after - before);
        }
    )";

    std::string output = runSPProgram(source, "closure_this_arc");
    EXPECT_NE(output.find("42\n"), std::string::npos) << output;
    EXPECT_NE(output.find("99\n"), std::string::npos) << output;
    EXPECT_NE(output.find("0\n"), std::string::npos) << output;
}

TEST(ClosureExecutionTest, CapturingClassArrayAndMapReleavesZeroLiveObjects) {
    const std::string source = R"(
        class Box {
            int val;
            Box(int v) { this.val = v; }
        }

        fn buildClosure() -> fn(int) -> int {
            let b = new Box(15);
            let arr = [1, 2, 3];
            let m = {"k": 10};
            return (int x) => b.val + arr.length + m["k"] + x;
        }

        fn invokeAndDrop() -> int {
            let f = buildClosure();
            return f(5);
        }

        fn main() {
            let before = totalLiveObjects();
            let res = invokeAndDrop();
            let after = totalLiveObjects();
            println(res);
            println(after - before);
        }
    )";

    std::string output = runSPProgram(source, "closure_arc_zero_leak");
    EXPECT_NE(output.find("33\n"), std::string::npos) << output;
    // Wait: both '33' and exact delta '0' must appear on separate lines
    EXPECT_NE(output.find("\n0"), std::string::npos) << output;
}
