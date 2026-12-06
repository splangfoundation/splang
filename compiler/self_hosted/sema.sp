// SP 2.0 Self-Hosted Compiler: Semantic Analyzer
module spc.self_hosted.sema;

import ast;

class Symbol {
    string name;
    string typeName;

    Symbol(string name, string typeName) {
        this.name = name;
        this.typeName = typeName;
    }
}

class Scope {
    List<Symbol> symbols;
    Scope? parent;

    Scope(Scope? parent) {
        this.symbols = new List<Symbol>();
        this.parent = parent;
    }

    fn define(string name, string typeName) {
        this.symbols.push(new Symbol(name, typeName));
    }

    fn resolve(string name): Symbol? {
        for (let i = 0; i < this.symbols.length(); i = i + 1) {
            if (this.symbols[i].name == name) {
                return this.symbols[i];
            }
        }
        return this.parent?.resolve(name);
    }
}

class SemanticAnalyzer {
    Scope currentScope;
    int errorCount;

    SemanticAnalyzer() {
        this.currentScope = new Scope(null);
        this.errorCount = 0;
    }

    fn pushScope() {
        this.currentScope = new Scope(this.currentScope);
    }

    fn popScope() {
        this.currentScope = this.currentScope.parent ?? this.currentScope;
    }

    fn reportError(string msg, int line) {
        println("Semantic Error [line " + line + "]: " + msg);
        this.errorCount = this.errorCount + 1;
    }

    fn analyzeStmt(Stmt? maybeStmt) {
        if (maybeStmt == null) return;
        let stmt: Stmt = maybeStmt ?? new Stmt(0);

        if (stmt.kind == "var_decl") {
            this.currentScope.define(stmt.varName, stmt.varType);
            return;
        }

        if (stmt.kind == "block") {
            this.pushScope();
            for (let i = 0; i < stmt.blockStmts.length(); i = i + 1) {
                this.analyzeStmt(stmt.blockStmts[i]);
            }
            this.popScope();
            return;
        }

        if (stmt.kind == "if") {
            this.analyzeStmt(stmt.thenStmt);
            if (stmt.elseStmt != null) {
                this.analyzeStmt(stmt.elseStmt);
            }
            return;
        }
    }

    fn analyzeFunction(FunctionDecl fnDecl) {
        this.pushScope();
        for (let i = 0; i < fnDecl.params.length(); i = i + 1) {
            this.currentScope.define(fnDecl.params[i].name, fnDecl.params[i].typeName);
        }
        this.analyzeStmt(fnDecl.body);
        this.popScope();
    }

    fn analyze(ProgramNode prog): bool {
        // Register top-level functions
        for (let i = 0; i < prog.functions.length(); i = i + 1) {
            this.currentScope.define(prog.functions[i].name, prog.functions[i].returnType);
        }

        // Analyze function bodies
        for (let i = 0; i < prog.functions.length(); i = i + 1) {
            this.analyzeFunction(prog.functions[i]);
        }

        return this.errorCount == 0;
    }
}
