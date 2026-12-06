#include <gtest/gtest.h>
#include "sp/lexer/Lexer.h"
#include "sp/parser/Parser.h"
#include "sp/sema/SemanticAnalyzer.h"

using namespace sp::diagnostics;
using namespace sp::lexer;
using namespace sp::parser;
using namespace sp::sema;

namespace {

bool analyzeSource(const std::string& source, DiagnosticEngine& diag) {
    Lexer lexer(source, "test.sp", &diag);
    auto tokens = lexer.tokenizeAll();
    if (diag.hasErrors()) return false;

    Parser parser(tokens, "test.sp", &diag);
    auto program = parser.parseProgram();
    if (diag.hasErrors() || !program) return false;

    SemanticAnalyzer sema(diag);
    return sema.analyze(*program);
}

} // namespace

TEST(TypeCheckerTest, ValidVariableDeclarationAndInference) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        fn main() {
            var x = 42;
            let msg = "Hello SP";
            const double PI = 3.14159;
            bool active = true;
        }
    )";
    EXPECT_TRUE(analyzeSource(source, diag));
    EXPECT_FALSE(diag.hasErrors());
}

TEST(TypeCheckerTest, TypeMismatchInAssignmentReportsE1001) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        fn main() {
            int x = "incompatible string";
        }
    )";
    EXPECT_FALSE(analyzeSource(source, diag));
    EXPECT_TRUE(diag.hasErrors());
    EXPECT_EQ(diag.errorCount(), 1);
}

TEST(TypeCheckerTest, UndefinedVariableReportsE1002) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        fn main() {
            println(unknownVariable);
        }
    )";
    EXPECT_FALSE(analyzeSource(source, diag));
    EXPECT_TRUE(diag.hasErrors());
    EXPECT_GE(diag.errorCount(), 1);
}

TEST(TypeCheckerTest, UndefinedFunctionReportsE1003) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        fn main() {
            nonExistentFunction(42);
        }
    )";
    EXPECT_FALSE(analyzeSource(source, diag));
    EXPECT_TRUE(diag.hasErrors());
    EXPECT_GE(diag.errorCount(), 1);
}

TEST(TypeCheckerTest, DuplicateDeclarationReportsE1004) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        fn main() {
            int a = 10;
            int a = 20;
        }
    )";
    EXPECT_FALSE(analyzeSource(source, diag));
    EXPECT_TRUE(diag.hasErrors());
    EXPECT_GE(diag.errorCount(), 1);
}

TEST(TypeCheckerTest, ReturnTypeMismatchReportsE1005) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        fn getNumber() -> int {
            return "not a number";
        }
    )";
    EXPECT_FALSE(analyzeSource(source, diag));
    EXPECT_TRUE(diag.hasErrors());
    EXPECT_GE(diag.errorCount(), 1);
}

TEST(TypeCheckerTest, MissingReturnInNonVoidFunctionReportsE1005) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        fn calculate(int x) -> int {
            if (x > 0) {
                return 1;
            }
            // Missing else return branch
        }
    )";
    EXPECT_FALSE(analyzeSource(source, diag));
    EXPECT_TRUE(diag.hasErrors());
    EXPECT_GE(diag.errorCount(), 1);
}

TEST(TypeCheckerTest, NullSafetyAssignNullToNonNullableReportsE1008) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        fn main() {
            string s = null; // Error: string is non-nullable
        }
    )";
    EXPECT_FALSE(analyzeSource(source, diag));
    EXPECT_TRUE(diag.hasErrors());
    EXPECT_GE(diag.errorCount(), 1);
}

TEST(TypeCheckerTest, NullSafetyNullableTypeAllowed) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        fn main() {
            string? s = null; // Valid
            int? count = 42;  // Valid
        }
    )";
    EXPECT_TRUE(analyzeSource(source, diag));
    EXPECT_FALSE(diag.hasErrors());
}

TEST(TypeCheckerTest, NullSafetyDotAccessRequiresSafeNavReportsE1008) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        class Person {
            public string name;
        }

        fn check(Person? p) {
            println(p.name); // Error: access on nullable without ?.
        }
    )";
    EXPECT_FALSE(analyzeSource(source, diag));
    EXPECT_TRUE(diag.hasErrors());
    EXPECT_GE(diag.errorCount(), 1);
}

TEST(TypeCheckerTest, ValidSafeNavigationAndNullCoalescing) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        class Person {
            public string name;
        }

        fn check(Person? p) {
            string name = p?.name ?? "Anonymous";
            println(name);
        }
    )";
    EXPECT_TRUE(analyzeSource(source, diag));
    EXPECT_FALSE(diag.hasErrors());
}

TEST(TypeCheckerTest, PrivateMemberAccessViolationReportsE1006) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        class Secret {
            private int code;

            Secret(int c) {
                this.code = c;
            }
        }

        fn main() {
            Secret s = new Secret(1234);
            int leaked = s.code; // Error: private field access
        }
    )";
    EXPECT_FALSE(analyzeSource(source, diag));
    EXPECT_TRUE(diag.hasErrors());
    EXPECT_GE(diag.errorCount(), 1);
}

TEST(TypeCheckerTest, ClassInheritanceAndMethodOverrideSuccess) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        class Animal {
            protected string name;

            Animal(string name) {
                this.name = name;
            }

            public fn speak() -> string {
                return "sound";
            }
        }

        class Dog extends Animal {
            Dog(string name) {
                super(name);
            }

            override fn speak() -> string {
                return "woof";
            }
        }

        fn main() {
            Dog d = new Dog("Buddy");
            Animal a = d;
            println(a.speak());
        }
    )";
    EXPECT_TRUE(analyzeSource(source, diag));
    EXPECT_FALSE(diag.hasErrors());
}

TEST(TypeCheckerTest, InterfaceImplementationCompleteness) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        interface Greeter {
            fn greet() -> string;
        }

        class IncompleteGreeter : Greeter {
            // Error: does not implement greet()
        }
    )";
    EXPECT_FALSE(analyzeSource(source, diag));
    EXPECT_TRUE(diag.hasErrors());
    EXPECT_GE(diag.errorCount(), 1);
}

TEST(TypeCheckerTest, GenericClassInstantiationAndFieldMethodChecking) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        class Box<T> {
            T value;

            Box(T val) {
                this.value = val;
            }

            fn get() -> T {
                return this.value;
            }

            fn set(T newVal) {
                this.value = newVal;
            }
        }

        fn main() {
            Box<int> intBox = new Box<int>(42);
            int v = intBox.get();
            intBox.set(100);

            Box<string> strBox = new Box<string>("SP");
            string s = strBox.get();
        }
    )";
    EXPECT_TRUE(analyzeSource(source, diag));
    EXPECT_FALSE(diag.hasErrors());
}

TEST(TypeCheckerTest, GenericFunctionsAndCollectionIndexingChecking) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        fn max<T>(T a, T b) -> T {
            return a;
        }

        fn main() {
            int m = max<int>(10, 20);

            int[] arr = [10, 20, 30];
            int first = arr[0];
            int len = arr.length;

            Map<string, int> ages = new Map<string, int>();
            int? age = ages["Shanto"];
            int sz = ages.size();
        }
    )";
    EXPECT_TRUE(analyzeSource(source, diag));
    EXPECT_FALSE(diag.hasErrors());
}

TEST(TypeCheckerTest, CannotAssignToConstantReportsE1005) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        fn main() {
            const int MAX_USERS = 1000;
            MAX_USERS = 2000;
        }
    )";
    EXPECT_FALSE(analyzeSource(source, diag));
    EXPECT_TRUE(diag.hasErrors());
    EXPECT_GE(diag.errorCount(), 1);
}

TEST(TypeCheckerTest, CannotAssignToInferredConstantReportsE1005) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        fn main() {
            const PI = 3.14159;
            PI = 3.14;
        }
    )";
    EXPECT_FALSE(analyzeSource(source, diag));
    EXPECT_TRUE(diag.hasErrors());
    EXPECT_GE(diag.errorCount(), 1);
}

TEST(TypeCheckerTest, WeakReferenceAllowedOnClassTypes) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        class Node {
            weak Node parent;
            Node child;
        }

        fn main() {
            var n = new Node();
            weak Node p = n;
        }
    )";
    EXPECT_TRUE(analyzeSource(source, diag));
    EXPECT_FALSE(diag.hasErrors());
}

TEST(TypeCheckerTest, WeakReferenceForbiddenOnValueTypesReportsE1015) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        fn main() {
            weak int count = 0;
        }
    )";
    EXPECT_FALSE(analyzeSource(source, diag));
    EXPECT_TRUE(diag.hasErrors());
    EXPECT_GE(diag.errorCount(), 1);
}

namespace {
void collectLambdas(const sp::ast::ASTNode* node, std::vector<const sp::ast::LambdaExpr*>& out) {
    if (!node) return;
    if (const auto* lam = dynamic_cast<const sp::ast::LambdaExpr*>(node)) {
        out.push_back(lam);
        if (lam->hasBody()) collectLambdas(&lam->getBody(), out);
        return;
    }
    if (const auto* prog = dynamic_cast<const sp::ast::Program*>(node)) {
        for (const auto& d : prog->getDeclarations()) collectLambdas(d.get(), out);
    } else if (const auto* fn = dynamic_cast<const sp::ast::FunctionDecl*>(node)) {
        if (fn->hasBody()) collectLambdas(fn->getBody(), out);
        if (fn->isShortForm()) collectLambdas(fn->getShortBody(), out);
    } else if (const auto* cls = dynamic_cast<const sp::ast::ClassDecl*>(node)) {
        for (const auto& m : cls->getMembers()) collectLambdas(m.get(), out);
    } else if (const auto* blk = dynamic_cast<const sp::ast::BlockStmt*>(node)) {
        for (const auto& s : blk->getStatements()) collectLambdas(s.get(), out);
    } else if (const auto* vd = dynamic_cast<const sp::ast::VarDeclStmt*>(node)) {
        if (vd->hasInitializer()) collectLambdas(vd->getInitializer(), out);
    } else if (const auto* es = dynamic_cast<const sp::ast::ExprStmt*>(node)) {
        if (es->hasExpr()) collectLambdas(&es->getExpr(), out);
    } else if (const auto* rs = dynamic_cast<const sp::ast::ReturnStmt*>(node)) {
        if (rs->hasValue()) collectLambdas(rs->getValue(), out);
    }
}
} // namespace

TEST(TypeCheckerTest, LambdaCaptureAnalysisRecordsOuterLocalsAndPropagatesNesting) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        const int GLOBAL_OFFSET = 100;
        fn main() {
            let a = 10;
            let plain = (int x) => x + GLOBAL_OFFSET;
            let outer = (int b) => {
                let inner = (int c) => a + b + c;
                return inner(5);
            };
        }
    )";
    Lexer lexer(source, "test.sp", &diag);
    auto tokens = lexer.tokenizeAll();
    Parser parser(tokens, "test.sp", &diag);
    auto program = parser.parseProgram();
    ASSERT_NE(program, nullptr);
    SemanticAnalyzer sema(diag);
    ASSERT_TRUE(sema.analyze(*program)) << "sema errors";

    std::vector<const sp::ast::LambdaExpr*> lambdas;
    collectLambdas(program.get(), lambdas);
    ASSERT_EQ(lambdas.size(), 3u);

    // plain: references only param x and global const GLOBAL_OFFSET -> 0 captures
    EXPECT_TRUE(sema.getLambdaCaptures(lambdas[0]).empty());

    // outer: must capture 'a' so it can forward it to 'inner'
    const auto& outerCaps = sema.getLambdaCaptures(lambdas[1]);
    ASSERT_EQ(outerCaps.size(), 1u);
    EXPECT_EQ(outerCaps[0].name, "a");

    // inner: must capture both 'a' and 'b'
    const auto& innerCaps = sema.getLambdaCaptures(lambdas[2]);
    ASSERT_EQ(innerCaps.size(), 2u);
    EXPECT_EQ(innerCaps[0].name, "a");
    EXPECT_EQ(innerCaps[1].name, "b");
}

TEST(TypeCheckerTest, LambdaInsideMethodCapturesThisImplicitlyAndExplicitly) {
    DiagnosticEngine diag(std::cerr);
    std::string source = R"(
        class Counter {
            int value;
            Counter(int v) { this.value = v; }
            fn makeAdder() -> fn(int) -> int {
                return (int x) => this.value + x;
            }
        }
        fn main() {}
    )";
    Lexer lexer(source, "test.sp", &diag);
    auto tokens = lexer.tokenizeAll();
    Parser parser(tokens, "test.sp", &diag);
    auto program = parser.parseProgram();
    ASSERT_NE(program, nullptr);
    SemanticAnalyzer sema(diag);
    ASSERT_TRUE(sema.analyze(*program)) << "sema errors";

    std::vector<const sp::ast::LambdaExpr*> lambdas;
    collectLambdas(program.get(), lambdas);
    ASSERT_EQ(lambdas.size(), 1u);
    const auto& caps = sema.getLambdaCaptures(lambdas[0]);
    ASSERT_EQ(caps.size(), 1u);
    EXPECT_EQ(caps[0].name, "this");
}



