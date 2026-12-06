#include <gtest/gtest.h>
#include "sp/lexer/Lexer.h"
#include "sp/parser/Parser.h"
#include "sp/sema/SemanticAnalyzer.h"
#include "sp/sema/ModuleLoader.h"
#include "sp/ir/IRBuilder.h"
#include "sp/codegen/LLVMGenerator.h"
#include "sp/diagnostics/DiagnosticEngine.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;
using namespace sp;

static std::string readSourceFile(const fs::path& path) {
    std::ifstream file(path);
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

static void assertLexAndParse(const fs::path& path) {
    std::string content = readSourceFile(path);
    ASSERT_FALSE(content.empty()) << "File is empty: " << path.string();

    diagnostics::DiagnosticEngine diag;
    lexer::Lexer lexer(content, path.string(), &diag);
    auto tokens = lexer.tokenizeAll();
    EXPECT_FALSE(tokens.empty());
    EXPECT_EQ(diag.errorCount(), 0);

    parser::Parser parser(tokens, path.string(), &diag);
    auto program = parser.parseProgram();
    EXPECT_NE(program, nullptr);
    EXPECT_EQ(diag.errorCount(), 0);
}

TEST(SelfHostedTest, SourceFilesExist) {
    fs::path baseDir = SP_PROJECT_ROOT;
    fs::path selfHostedDir = baseDir / "compiler" / "self_hosted";

    EXPECT_TRUE(fs::exists(selfHostedDir / "tokens.sp"));
    EXPECT_TRUE(fs::exists(selfHostedDir / "lexer.sp"));
    EXPECT_TRUE(fs::exists(selfHostedDir / "ast.sp"));
    EXPECT_TRUE(fs::exists(selfHostedDir / "parser.sp"));
    EXPECT_TRUE(fs::exists(selfHostedDir / "sema.sp"));
    EXPECT_TRUE(fs::exists(selfHostedDir / "main.sp"));
}

TEST(SelfHostedTest, LexAndParseTokensSp) {
    assertLexAndParse(fs::path(SP_PROJECT_ROOT) / "compiler" / "self_hosted" / "tokens.sp");
}

TEST(SelfHostedTest, LexAndParseLexerSp) {
    assertLexAndParse(fs::path(SP_PROJECT_ROOT) / "compiler" / "self_hosted" / "lexer.sp");
}

TEST(SelfHostedTest, LexAndParseAstSp) {
    assertLexAndParse(fs::path(SP_PROJECT_ROOT) / "compiler" / "self_hosted" / "ast.sp");
}

TEST(SelfHostedTest, LexAndParseParserSp) {
    assertLexAndParse(fs::path(SP_PROJECT_ROOT) / "compiler" / "self_hosted" / "parser.sp");
}

TEST(SelfHostedTest, LexAndParseSemaSp) {
    assertLexAndParse(fs::path(SP_PROJECT_ROOT) / "compiler" / "self_hosted" / "sema.sp");
}

TEST(SelfHostedTest, LexAndParseMainSp) {
    assertLexAndParse(fs::path(SP_PROJECT_ROOT) / "compiler" / "self_hosted" / "main.sp");
}

TEST(SelfHostedTest, CompileAndExecuteSelfHostedFrontend) {
    fs::path baseDir = SP_PROJECT_ROOT;
    fs::path mainPath = baseDir / "compiler" / "self_hosted" / "main.sp";
    std::string content = readSourceFile(mainPath);
    ASSERT_FALSE(content.empty());

    diagnostics::DiagnosticEngine diag(std::cerr);
    lexer::Lexer lexer(content, mainPath.string(), &diag);
    auto tokens = lexer.tokenizeAll();
    ASSERT_FALSE(diag.hasErrors());

    parser::Parser parser(tokens, mainPath.string(), &diag);
    auto program = parser.parseProgram();
    ASSERT_NE(program, nullptr);
    ASSERT_FALSE(diag.hasErrors());

    sema::ModuleLoader loader(diag);
    loader.setStdlibPath(baseDir / "stdlib");
    ASSERT_TRUE(loader.loadAndMergeAll(*program, mainPath.string()));

    sema::SemanticAnalyzer sema(diag);
    ASSERT_TRUE(sema.analyze(*program));
    ASSERT_FALSE(diag.hasErrors());

    ir::IRBuilder builder(sema);
    auto module = builder.build(*program, "self_hosted_main");
    ASSERT_NE(module, nullptr);

    fs::path outDir = fs::exists(baseDir / "build") ? (baseDir / "build") : fs::temp_directory_path();
    fs::path exePath = outDir / "self_hosted_main_test.exe";
    codegen::LLVMGenerator generator;
    ASSERT_TRUE(generator.compileToExecutable(*module, exePath.string())) << generator.getLastError();

    fs::path outPath = outDir / "self_hosted_main_test.out.txt";
#if defined(_WIN32)
    std::string cmd = "\"\"" + exePath.string() + "\" > \"" + outPath.string() + "\" 2>&1\"";
#else
    std::string cmd = "\"" + exePath.string() + "\" > \"" + outPath.string() + "\" 2>&1";
#endif
    int exitCode = std::system(cmd.c_str());
    EXPECT_EQ(exitCode, 0);

    std::string output = readSourceFile(outPath);
    EXPECT_NE(output.find("Tokenized 16 tokens successfully."), std::string::npos) << output;
    EXPECT_NE(output.find("Parsed 1 top-level functions."), std::string::npos) << output;
    EXPECT_NE(output.find("Compilation finished with 0 errors!"), std::string::npos) << output;

    std::error_code ec;
    fs::remove(outPath, ec);
    fs::remove(exePath, ec);
}
