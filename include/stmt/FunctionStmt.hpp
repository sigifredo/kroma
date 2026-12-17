

#ifndef STMT_FUNCTIONSTMT_HPP
#define STMT_FUNCTIONSTMT_HPP

// kroma
#include <errors/RuntimeError.hpp>
#include <stmt/Stmt.hpp>
#include <stmt/VarStmt.hpp>
#include <Token.hpp>

// std
#include <memory>
#include <vector>

/**
 * @class FunctionStmt
 * @brief `fun name(params) { body }`. The interpreter does not execute it yet.
 */
class FunctionStmt : public Stmt
{
public:
    FunctionStmt(const Token &name,
                 std::vector<std::unique_ptr<VarStmt>> params,
                 std::vector<std::unique_ptr<Stmt>> body,
                 std::vector<Token> modifiers = {},
                 const bool &isOperator = false)
        : body_(std::move(body)),
          isOperator_(isOperator),
          modifiers_(std::move(modifiers)),
          name_(name),
          params_(std::move(params)) {}

    std::string accept(const StmtVisitor &visitor) const override;
    void accept(InterpreterVisitor &) const override;

    const std::vector<std::unique_ptr<Stmt>> &body() const;
    bool isOperator() const;
    const std::vector<Token> &modifiers() const;
    const Token &name() const;
    const std::vector<std::unique_ptr<VarStmt>> &params() const;

private:
    std::vector<std::unique_ptr<Stmt>> body_;
    bool isOperator_;
    std::vector<Token> modifiers_;
    Token name_;
    std::vector<std::unique_ptr<VarStmt>> params_;
};

inline std::string FunctionStmt::accept(const StmtVisitor &visitor) const { return visitor.visitFunctionStmt(*this); }
inline void FunctionStmt::accept(InterpreterVisitor &) const { throw RuntimeError("Functions are not supported yet.", name_.line(), name_.column()); }
inline const std::vector<std::unique_ptr<Stmt>> &FunctionStmt::body() const { return body_; }
inline bool FunctionStmt::isOperator() const { return isOperator_; }
inline const std::vector<Token> &FunctionStmt::modifiers() const { return modifiers_; }
inline const Token &FunctionStmt::name() const { return name_; }
inline const std::vector<std::unique_ptr<VarStmt>> &FunctionStmt::params() const { return params_; }

#endif
