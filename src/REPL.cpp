

// own
#include <REPL.hpp>

// readline
#include <readline/history.h>
#include <readline/readline.h>

// std
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <unistd.h>

namespace
{
    constexpr const char *PromptMessage = "kroma> ";
    constexpr const char *ContinuationPrompt = "... ";

    volatile std::sig_atomic_t interrupted = 0;

    void handleSigint(int)
    {
        interrupted = 1;

        // Only async-signal-safe calls here: write(2) and a flag that `endIfInterrupted` turns into `rl_done`.
        const char message[] = "\n[Interrupted] Input discarded.\n";
        const ssize_t written = write(STDOUT_FILENO, message, sizeof(message) - 1);
        (void)written;
    }

    /// Called by readline while it waits for input: ends the current read after a Ctrl+C.
    int endIfInterrupted()
    {
        if (interrupted)
            rl_done = 1;

        return 0;
    }
}

REPL::REPL()
{
    struct sigaction action = {};
    action.sa_handler = handleSigint;
    sigemptyset(&action.sa_mask);

    // No SA_RESTART: the interrupted read must return so that readline runs its event hook.
    sigaction(SIGINT, &action, nullptr);

    rl_event_hook = endIfInterrupted;
}

void REPL::addListener(CommandListener *listener)
{
    listeners_.push_back(listener);
}

void REPL::run()
{
    std::string buffer;
    bool continuing = false;

    while (true)
    {
        std::string line;

        if (!readLine(continuing ? ContinuationPrompt : PromptMessage, line))
        {
            std::cout << "\nGood bye.\n";
            break;
        }

        // Ctrl+C was pressed while this line was being typed: drop it and any pending multi-line input.
        if (interrupted)
        {
            interrupted = 0;
            buffer.clear();
            continuing = false;
            continue;
        }

        if (!line.empty())
            add_history(line.c_str());

        if (!continuing && (line == "exit" || line == "quit"))
            break;

        buffer += (continuing ? "\n" : "") + line;

        if (!isComplete(buffer))
        {
            continuing = true;
            continue;
        }

        for (auto *listener : listeners_)
            listener->onCommand(buffer);

        buffer.clear();
        continuing = false;
    }
}

bool REPL::isComplete(const std::string &command) const
{
    for (auto *listener : listeners_)
    {
        if (!listener->isComplete(command))
            return false;
    }

    return true;
}

bool REPL::readLine(const char *prompt, std::string &line) const
{
    char *input = readline(prompt);

    if (input == nullptr)
        return false;

    line = input;
    std::free(input);

    return true;
}
