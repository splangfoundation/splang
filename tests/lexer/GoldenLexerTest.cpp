#include <gtest/gtest.h>
#include "sp/lexer/Lexer.h"
#include "sp/diagnostics/DiagnosticEngine.h"
#include <fstream>
#include <sstream>
#include <filesystem>

#ifndef SP_PROJECT_ROOT
#define SP_PROJECT_ROOT "."
#endif

namespace sp::lexer::test {

namespace {

std::filesystem::path resolveTestFilePath(const std::string& relPath) {
    // 1. Check from SP_PROJECT_ROOT definition
    std::filesystem::path fromRoot = std::filesystem::path(SP_PROJECT_ROOT) / relPath;
    if (std::filesystem::exists(fromRoot)) {
        return fromRoot;
    }

    // 2. Check from current working directory
    std::filesystem::path fromCwd = std::filesystem::current_path() / relPath;
    if (std::filesystem::exists(fromCwd)) {
        return fromCwd;
    }

    // 3. Check one directory up (if running from build/)
    std::filesystem::path oneUp = std::filesystem::current_path() / ".." / relPath;
    if (std::filesystem::exists(oneUp)) {
        return oneUp;
    }

    // 4. Check two directories up (if running from build/bin/ or build/tests/)
    std::filesystem::path twoUp = std::filesystem::current_path() / ".." / ".." / relPath;
    if (std::filesystem::exists(twoUp)) {
        return twoUp;
    }

    return fromRoot;
}

std::string readFileContent(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return "";
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

void assertFileTokenizesWithoutErrors(const std::string& relPath) {
    std::filesystem::path filePath = resolveTestFilePath(relPath);
    ASSERT_TRUE(std::filesystem::exists(filePath)) << "File does not exist: " << filePath << " (resolved from " << relPath << ")";

    std::string content = readFileContent(filePath);
    ASSERT_FALSE(content.empty()) << "File is empty: " << filePath;

    std::ostringstream errStream;
    diagnostics::DiagnosticEngine diag(errStream);

    Lexer lexer(content, filePath.filename().string(), &diag);
    std::vector<Token> tokens = lexer.tokenizeAll();

    EXPECT_FALSE(tokens.empty());
    EXPECT_EQ(tokens.back().type, TokenType::EndOfFile);

    // Verify no Invalid tokens were emitted
    for (const auto& tok : tokens) {
        EXPECT_NE(tok.type, TokenType::Invalid) << "Invalid token encountered: " << tok.toString() << " in " << filePath;
    }

    EXPECT_FALSE(diag.hasErrors()) << "Diagnostics error in " << filePath << ": " << errStream.str();
}

} // namespace

TEST(GoldenLexerTest, TokenizeHelloExample) {
    assertFileTokenizesWithoutErrors("tests/fixtures/hello.sp");
}

TEST(GoldenLexerTest, TokenizeFibonacciExample) {
    assertFileTokenizesWithoutErrors("tests/fixtures/fibonacci.sp");
}

TEST(GoldenLexerTest, TokenizeClassesExample) {
    assertFileTokenizesWithoutErrors("tests/fixtures/classes.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibIO) {
    assertFileTokenizesWithoutErrors("stdlib/io/io.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibMath) {
    assertFileTokenizesWithoutErrors("stdlib/math/math.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibString) {
    assertFileTokenizesWithoutErrors("stdlib/string/string.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibCollections) {
    assertFileTokenizesWithoutErrors("stdlib/collections/collections.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibFS) {
    assertFileTokenizesWithoutErrors("stdlib/fs/fs.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibTime) {
    assertFileTokenizesWithoutErrors("stdlib/time/time.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibOS) {
    assertFileTokenizesWithoutErrors("stdlib/os/os.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibProcess) {
    assertFileTokenizesWithoutErrors("stdlib/process/process.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibSync) {
    assertFileTokenizesWithoutErrors("stdlib/sync/sync.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibNet) {
    assertFileTokenizesWithoutErrors("stdlib/net/net.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibCrypto) {
    assertFileTokenizesWithoutErrors("stdlib/crypto/crypto.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibJson) {
    assertFileTokenizesWithoutErrors("stdlib/json/json.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibHttp) {
    assertFileTokenizesWithoutErrors("stdlib/http/http.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibPassword) {
    assertFileTokenizesWithoutErrors("stdlib/crypto/password.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibJwt) {
    assertFileTokenizesWithoutErrors("stdlib/security/jwt.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibSession) {
    assertFileTokenizesWithoutErrors("stdlib/security/session.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibSecurityMiddleware) {
    assertFileTokenizesWithoutErrors("stdlib/security/middleware.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibSecurity) {
    assertFileTokenizesWithoutErrors("stdlib/security/security.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibWebContext) {
    assertFileTokenizesWithoutErrors("stdlib/web/context.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibWebDi) {
    assertFileTokenizesWithoutErrors("stdlib/web/di.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibWebApp) {
    assertFileTokenizesWithoutErrors("stdlib/web/app.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibWeb) {
    assertFileTokenizesWithoutErrors("stdlib/web/web.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibWebSocket) {
    assertFileTokenizesWithoutErrors("stdlib/net/websocket.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibWs) {
    assertFileTokenizesWithoutErrors("stdlib/net/ws.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibWebSse) {
    assertFileTokenizesWithoutErrors("stdlib/web/sse.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibRedis) {
    assertFileTokenizesWithoutErrors("stdlib/redis/redis.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibLog) {
    assertFileTokenizesWithoutErrors("stdlib/log/log.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibMetrics) {
    assertFileTokenizesWithoutErrors("stdlib/metrics/metrics.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibHealth) {
    assertFileTokenizesWithoutErrors("stdlib/health/health.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibQueue) {
    assertFileTokenizesWithoutErrors("stdlib/queue/queue.sp");
}

TEST(GoldenLexerTest, TokenizeObservabilityDevopsExample) {
    assertFileTokenizesWithoutErrors("tests/fixtures/observability_devops.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibTestHttp) {
    assertFileTokenizesWithoutErrors("stdlib/test/http.sp");
}

TEST(GoldenLexerTest, TokenizeStdlibTest) {
    assertFileTokenizesWithoutErrors("stdlib/test/test.sp");
}

TEST(GoldenLexerTest, TokenizeEnterpriseShowcase) {
    assertFileTokenizesWithoutErrors("tests/fixtures/sp3_enterprise_showcase.sp");
}

} // namespace sp::lexer::test
