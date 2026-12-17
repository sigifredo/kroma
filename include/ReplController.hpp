

#ifndef REPLCONTROLLER_HPP
#define REPLCONTROLLER_HPP

// kroma
#include <CommandListener.hpp>
#include <Interpreter.hpp>

// std
#include <iostream>
#include <memory>

/**
 * @class ReplController
 * @brief Evaluates the commands typed in the REPL, keeping variables between commands.
 */
class ReplController : public CommandListener
{
public:
    /// @param out Stream for program output (default: `std::cout`).
    /// @param err Stream for diagnostics (default: `std::cerr`).
    explicit ReplController(std::ostream &out = std::cout, std::ostream &err = std::cerr);

    /// A command is complete when all its braces, parentheses and brackets are closed.
    bool isComplete(const std::string &command) override final;

    void onCommand(const std::string &command) override final;
    void setShowDebug(const bool &showDebug);

private:
    std::ostream *err_;
    std::unique_ptr<Interpreter> interpreter_;
    std::ostream *out_;
    bool showDebug_;
};

inline void ReplController::setShowDebug(const bool &showDebug) { showDebug_ = showDebug; }

#endif
