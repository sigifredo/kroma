

// kroma
#include <ArgumentParser.hpp>
#include <ExitCode.hpp>
#include <REPL.hpp>
#include <ReplController.hpp>
#include <SourceRunner.hpp>
#include <Version.hpp>

// std
#include <iostream>

int main(int argc, char **argv)
{
    ArgumentParser args(PROJECT_NAME);

    args.addArgument({"filename"}, "Kroma file to run; the REPL starts if omitted");
    args.addArgument({"-e", "--eval"}, "Run the given code instead of a file");
    args.addArgument({"-d", "--debug"}, "Print the tokens and the syntax tree", false, "", true);
    args.addArgument({"-V", "--version"}, "Print the version and exit", false, "", true);

    try
    {
        args.parse(argc, argv);
    }
    catch (const std::exception &ex)
    {
        std::cerr << "Error: " << ex.what() << "\n\n";
        args.printHelp();
        return ExitUsage;
    }

    if (args.helpRequested())
    {
        args.printHelp();
        return ExitOk;
    }

    if (args.isSet("--version"))
    {
        std::cout << PROJECT_NAME " " PROJECT_VERSION "\n";
        return ExitOk;
    }

    const std::string filename = args.get("filename");
    const bool hasEval = args.isSet("--eval");

    if (hasEval && !filename.empty())
    {
        std::cerr << "Error: --eval and a file name cannot be used together\n";
        return ExitUsage;
    }

    SourceRunner::Options opt;
    opt.debugTokens = args.isSet("-d");
    opt.debugAST = args.isSet("-d");

    if (hasEval)
    {
        SourceRunner runner(opt, &std::cout, &std::cerr);
        return runner.runSource(args.get("--eval"), "<eval>");
    }

    if (!filename.empty())
    {
        SourceRunner runner(opt, &std::cout, &std::cerr);
        return runner.runFile(filename);
    }

    std::cout << PROJECT_NAME " " PROJECT_VERSION "\n";
    std::cout << "Welcome to kroma! Type 'exit' or press Ctrl+D to leave.\n\n";

    REPL repl;
    ReplController controller;

    controller.setShowDebug(args.isSet("-d"));

    repl.addListener(&controller);
    repl.run();

    return ExitOk;
}
