// SP 2.0 Self-Hosted Compiler: Abstract Syntax Tree Nodes
module spc.self_hosted.ast;

import tokens;

class ASTNode {
    int line;
    ASTNode(int line) {
        this.line = line;
    }
}

// Expressions
class Expr : ASTNode {
    Expr(int line) {
        this.line = line;
    }
}

class LiteralExpr : Expr {
    string value;
    string typeName;

    LiteralExpr(string value, string typeName, int line) {
        this.line = line;
        this.value = value;
        this.typeName = typeName;
    }
}

class IdentifierExpr : Expr {
    string name;

    IdentifierExpr(string name, int line) {
        this.line = line;
        this.name = name;
    }
}

class BinaryExpr : Expr {
    Expr left;
    string op;
    Expr right;

    BinaryExpr(Expr left, string op, Expr right, int line) {
        this.line = line;
        this.left = left;
        this.op = op;
        this.right = right;
    }
}

class CallExpr : Expr {
    Expr callee;
    List<Expr> args;

    CallExpr(Expr callee, List<Expr> args, int line) {
        this.line = line;
        this.callee = callee;
        this.args = args;
    }
}

class ComptimeExpr : Expr {
    Expr expr;

    ComptimeExpr(Expr expr, int line) {
        this.line = line;
        this.expr = expr;
    }
}

class AwaitExpr : Expr {
    Expr expr;

    AwaitExpr(Expr expr, int line) {
        this.line = line;
        this.expr = expr;
    }
}

// Statements
class Stmt : ASTNode {
    string kind;
    string varName;
    string varType;
    List<Stmt> blockStmts;
    Stmt? thenStmt;
    Stmt? elseStmt;

    Stmt(int line) {
        this.line = line;
        this.kind = "stmt";
        this.varName = "";
        this.varType = "";
        this.blockStmts = new List<Stmt>();
        this.thenStmt = null;
        this.elseStmt = null;
    }
}

class BlockStmt : Stmt {
    List<Stmt> statements;

    BlockStmt(List<Stmt> statements, int line) {
        this.line = line;
        this.kind = "block";
        this.varName = "";
        this.varType = "";
        this.statements = statements;
        this.blockStmts = statements;
        this.thenStmt = null;
        this.elseStmt = null;
    }
}

class VarDeclStmt : Stmt {
    string name;
    string typeName;
    Expr? initializer;
    bool isConst;

    VarDeclStmt(string name, string typeName, Expr? initializer, bool isConst, int line) {
        this.line = line;
        this.kind = "var_decl";
        this.name = name;
        this.typeName = typeName;
        this.varName = name;
        this.varType = typeName;
        this.initializer = initializer;
        this.isConst = isConst;
        this.blockStmts = new List<Stmt>();
        this.thenStmt = null;
        this.elseStmt = null;
    }
}

class IfStmt : Stmt {
    Expr condition;
    Stmt thenBranch;
    Stmt? elseBranch;

    IfStmt(Expr condition, Stmt thenBranch, Stmt? elseBranch, int line) {
        this.line = line;
        this.kind = "if";
        this.varName = "";
        this.varType = "";
        this.condition = condition;
        this.thenBranch = thenBranch;
        this.elseBranch = elseBranch;
        this.blockStmts = new List<Stmt>();
        this.thenStmt = thenBranch;
        this.elseStmt = elseBranch;
    }
}

class ReturnStmt : Stmt {
    Expr? value;

    ReturnStmt(Expr? value, int line) {
        this.line = line;
        this.kind = "return";
        this.varName = "";
        this.varType = "";
        this.value = value;
        this.blockStmts = new List<Stmt>();
        this.thenStmt = null;
        this.elseStmt = null;
    }
}

class ExprStmt : Stmt {
    Expr expr;

    ExprStmt(Expr expr, int line) {
        this.line = line;
        this.kind = "expr";
        this.varName = "";
        this.varType = "";
        this.expr = expr;
        this.blockStmts = new List<Stmt>();
        this.thenStmt = null;
        this.elseStmt = null;
    }
}

// Declarations
class Parameter {
    string name;
    string typeName;

    Parameter(string name, string typeName) {
        this.name = name;
        this.typeName = typeName;
    }
}

class FunctionDecl : ASTNode {
    string name;
    List<Parameter> params;
    string returnType;
    BlockStmt body;
    bool isAsync;
    bool isComptime;

    FunctionDecl(string name, List<Parameter> params, string returnType, BlockStmt body, bool isAsync, bool isComptime, int line) {
        this.line = line;
        this.name = name;
        this.params = params;
        this.returnType = returnType;
        this.body = body;
        this.isAsync = isAsync;
        this.isComptime = isComptime;
    }
}

class ProgramNode : ASTNode {
    List<FunctionDecl> functions;

    ProgramNode(List<FunctionDecl> functions) {
        this.line = 1;
        this.functions = functions;
    }
}
