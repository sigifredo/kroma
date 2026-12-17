

#ifndef REPL_HPP
#define REPL_HPP

// kroma
#include <CommandListener.hpp>

// std
#include <string>
#include <vector>

/**
 * @class REPL
 * @brief Interactive read-eval-print loop built on GNU readline.
 *
 * Input that is not complete yet (for example an unclosed `{`) is continued on the next
 * line with the `... ` prompt. `exit` and `quit` leave the loop, `Ctrl+C` discards the
 * current input and `Ctrl+D` exits.
 */
class REPL
{
public:
    REPL();

    void addListener(CommandListener *listener);
    void run();

private:
    std::vector<CommandListener *> listeners_;

    bool isComplete(const std::string &command) const;
    bool readLine(const char *prompt, std::string &line) const;
};

#endif
