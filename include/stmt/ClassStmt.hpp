

#ifndef STMT_CLASSSTMT_HPP
#define STMT_CLASSSTMT_HPP

// kroma
#include <errors/RuntimeError.hpp>
#include <expressions/Expr.hpp>
#include <stmt/FunctionStmt.hpp>
#include <stmt/Stmt.hpp>
#include <stmt/VarStmt.hpp>
#include <Token.hpp>

// std
#include <memory>
#include <vector>

/**
 * @class ClassStmt
 * @brief `class Name [< Superclass] { members }`. The interpreter does not execute it yet.
 */
class ClassStmt : public Stmt
{
public:
    ClassStmt(const Token &name,
              std::unique_ptr<Expr> superclass = nullptr,
              std::vector<std::unique_ptr<VarStmt>> fields = {},
              std::vector<std::unique_ptr<FunctionStmt>> methods = {},
              std::vector<Token> modifiers = {})
        : fields_(std::move(fields)),
          methods_(std::move(methods)),
          modifiers_(std::move(modifiers)),
          name_(name),
          superclass_(std::move(superclass)) {}

    std::string accept(const StmtVisitor &visitor) const override;
    void accept(InterpreterVisitor &) const override;

    const std::vector<std::unique_ptr<VarStmt>> &fields() const;
    const std::vector<std::unique_ptr<FunctionStmt>> &methods() const;
    const std::vector<Token> &modifiers() const;
    const Token &name() const;
    const Expr *superclass() const;

private:
    std::vector<std::unique_ptr<VarStmt>> fields_;
    std::vector<std::unique_ptr<FunctionStmt>> methods_;
    std::vector<Token> modifiers_;
    Token name_;
    std::unique_ptr<Expr> superclass_;
};

inline std::string ClassStmt::accept(const StmtVisitor &visitor) const { return visitor.visitClassStmt(*this); }
inline void ClassStmt::accept(InterpreterVisitor &) const { throw RuntimeError("Classes are not supported yet.", name_.line(), name_.column()); }
inline const std::vector<std::unique_ptr<VarStmt>> &ClassStmt::fields() const { return fields_; }
inline const std::vector<std::unique_ptr<FunctionStmt>> &ClassStmt::methods() const { return methods_; }
inline const std::vector<Token> &ClassStmt::modifiers() const { return modifiers_; }
inline const Token &ClassStmt::name() const { return name_; }
inline const Expr *ClassStmt::superclass() const { return superclass_.get(); }

#endif
