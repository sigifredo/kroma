

#ifndef REPL_HPP
#define REPL_HPP

// kroma
#include <CommandListener.hpp>

// std
#include <vector>

class REPL
{
public:
    REPL();

    void addListener(CommandListener *listener);
    void run();

private:
    std::vector<CommandListener *> listeners_;

    std::string readLine();
};

#endif