#pragma once

#include "sp/ast/ASTVisitor.h"
#include "sp/ast/Declaration.h"
#include "sp/ast/Expression.h"
#include "sp/ast/Statement.h"
#include "sp/ast/Edition.h"
#include "sp/diagnostics/DiagnosticEngine.h"
#include "sp/sema/SymbolTable.h"
#include "sp/sema/Type.h"
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace sp::sema {

struct LambdaCaptureInfo {
    std::string name;
    TypePtr type;
};

class TypeChecker : public ast::ASTVisitor {
public:
    TypeChecker(TypeContext& typeCtx, SymbolTable& symbolTable, diagnostics::DiagnosticEngine& diagnostics)
        : m_typeCtx(typeCtx), m_symbolTable(symbolTable), m_diagnostics(diagnostics) {}

    void check(const ast::Program& program);

    TypePtr checkExpr(const ast::ExpressionNode& expr);
    void checkStmt(const ast::StatementNode& stmt);

    [[nodiscard]] TypePtr getNodeType(const ast::ExpressionNode* expr) const {
        auto it = m_nodeTypes.find(expr);
        if (it != m_nodeTypes.end()) return it->second;
        return m_typeCtx.getError();
    }

    [[nodiscard]] TypePtr getVarDeclType(const ast::VarDeclStmt* decl) const {
        auto it = m_varDeclTypes.find(decl);
        if (it != m_varDeclTypes.end()) return it->second;
        return nullptr;
    }

    // Phase 3: overload resolution target recorded for a CallExpr, so IRBuilder
    // can emit the mangled name of the overload sema picked (the callee name
    // alone is ambiguous once same-name overloads exist). Nullptr when the
    // call resolved to a builtin, a variable holding a function, or nothing.
    [[nodiscard]] std::shared_ptr<FunctionSymbol> getCallTarget(const ast::CallExpr* expr) const {
        auto it = m_nodeCallTargets.find(expr);
        if (it != m_nodeCallTargets.end()) return it->second;
        return nullptr;
    }

    // Phase 1 (v4.1.1): ordered list of variables captured from enclosing
    // scopes by a LambdaExpr (empty for non-capturing lambdas).
    [[nodiscard]] const std::vector<LambdaCaptureInfo>& getLambdaCaptures(const ast::LambdaExpr* expr) const {
        static const std::vector<LambdaCaptureInfo> kEmpty;
        auto it = m_lambdaCaptures.find(expr);
        return (it != m_lambdaCaptures.end()) ? it->second : kEmpty;
    }

    // Expressions
    void visit(const ast::LiteralExpr& node) override;
    void visit(const ast::IdentifierExpr& node) override;
    void visit(const ast::BinaryExpr& node) override;
    void visit(const ast::UnaryExpr& node) override;
    void visit(const ast::CallExpr& node) override;
    void visit(const ast::MemberExpr& node) override;
    void visit(const ast::IndexExpr& node) override;
    void visit(const ast::ArrayExpr& node) override;
    void visit(const ast::MapExpr& node) override;
    void visit(const ast::LambdaExpr& node) override;
    void visit(const ast::TernaryExpr& node) override;
    void visit(const ast::AssignExpr& node) override;
    void visit(const ast::NewExpr& node) override;
    void visit(const ast::TryExpr& node) override;
    void visit(const ast::AwaitExpr& node) override;
    void visit(const ast::ComptimeExpr& node) override;

    void setEdition(ast::Edition edition) noexcept { m_edition = edition; }
    [[nodiscard]] ast::Edition getEdition() const noexcept { return m_edition; }

    // Statements
    void visit(const ast::BlockStmt& node) override;
    void visit(const ast::ExprStmt& node) override;
    void visit(const ast::VarDeclStmt& node) override;
    void visit(const ast::IfStmt& node) override;
    void visit(const ast::WhileStmt& node) override;
    void visit(const ast::DoWhileStmt& node) override;
    void visit(const ast::ForStmt& node) override;
    void visit(const ast::ForInStmt& node) override;
    void visit(const ast::SwitchStmt& node) override;
    void visit(const ast::MatchStmt& node) override;
    void visit(const ast::ReturnStmt& node) override;
    void visit(const ast::BreakStmt& node) override;
    void visit(const ast::ContinueStmt& node) override;
    void visit(const ast::TryCatchStmt& node) override;
    void visit(const ast::ThrowStmt& node) override;

    // Declarations
    void visit(const ast::FunctionDecl& node) override;
    void visit(const ast::ClassDecl& node) override;
    void visit(const ast::InterfaceDecl& node) override;
    void visit(const ast::StructDecl& node) override;
    void visit(const ast::EnumDecl& node) override;
    void visit(const ast::ModuleDecl& node) override;
    void visit(const ast::ImportDecl& node) override;
    void visit(const ast::Program& node) override;

private:
    bool hasGuaranteedReturn(const ast::StatementNode& stmt);
    void verifyInterfaceImplementations(const ast::ClassDecl& decl, const std::shared_ptr<ClassType>& clsType);

    // Phase 3 slice C: if `sym` is an `async fn`, a call to it yields
    // Task<ret> (the caller gets the task, not the value); otherwise
    // returns `ret` unchanged. `ret` must be non-null.
    TypePtr wrapAsyncReturn(const std::shared_ptr<FunctionSymbol>& sym, TypePtr ret);

    // Phase 6 slice A: reportErrors lets a caller try overload
    // resolution quietly and fall back to another candidate set (the
    // free-function call site uses it so a same-named builtin cannot
    // shadow an enclosing-class method). When false, no diagnostic is
    // emitted and the caller is responsible for reporting the failure.
    std::shared_ptr<FunctionSymbol> resolveOverload(
        const std::vector<std::shared_ptr<FunctionSymbol>>& candidates,
        const std::vector<TypePtr>& argTypes,
        const diagnostics::SourceLocation& loc,
        const std::string& name,
        bool reportErrors = true
    );

    void recordCaptureIfOuter(const std::string& name, const TypePtr& type, bool isThis = false);

    struct LambdaScopeFrame {
        const ast::LambdaExpr* expr{nullptr};
        ScopePtr lambdaScope;
        std::vector<LambdaCaptureInfo> captures;
        std::unordered_set<std::string> capturedNames;
    };

    TypeContext& m_typeCtx;
    SymbolTable& m_symbolTable;
    diagnostics::DiagnosticEngine& m_diagnostics;

    TypePtr m_currentExprType{nullptr};
    TypePtr m_currentFunctionReturnType{nullptr};
    std::shared_ptr<ClassType> m_currentEnclosingClass{nullptr};
    int m_loopDepth{0};
    int m_switchDepth{0};
    bool m_inUnsafeContext{false};
    bool m_inAsyncContext{false};
    ast::Edition m_edition{ast::Edition::Edition2026};

    std::unordered_map<const ast::ExpressionNode*, TypePtr> m_nodeTypes;
    std::unordered_map<const ast::VarDeclStmt*, TypePtr> m_varDeclTypes;
    std::unordered_map<const ast::CallExpr*, std::shared_ptr<FunctionSymbol>> m_nodeCallTargets;
    std::vector<LambdaScopeFrame> m_lambdaCaptureStack;
    std::unordered_map<const ast::LambdaExpr*, std::vector<LambdaCaptureInfo>> m_lambdaCaptures;
};

} // namespace sp::sema
