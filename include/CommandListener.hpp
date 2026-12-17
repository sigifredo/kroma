

#ifndef COMMANDLISTENER_HPP
#define COMMANDLISTENER_HPP

// std
#include <string>

class CommandListener
{
public:
    virtual ~CommandListener() = default;

    /// Tells whether `command` is a complete input. If not, the REPL asks for another line and retries.
    virtual bool isComplete(const std::string &command);

    virtual void onCommand(const std::string &command) = 0;
};

inline bool CommandListener::isComplete(const std::string &) { return true; }

#endif
