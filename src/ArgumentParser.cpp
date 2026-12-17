

// own
#include <ArgumentParser.hpp>

// std
#include <iostream>
#include <stdexcept>

ArgumentParser::ArgumentParser(const std::string &programName)
    : programName_(programName)
{
    registerBuiltinHelp();
}

void ArgumentParser::addArgument(const std::vector<std::string> &names,
                                 const std::string &help,
                                 bool required,
                                 const std::string &defaultValue,
                                 bool isFlag)
{
    auto arg = std::make_shared<Argument>(Argument{names, help, required, defaultValue, isFlag, false, ""});

    for (const auto &name : names)
    {
        if (aliasMap_.count(name))
        {
            throw std::invalid_argument("Duplicate argument name: " + name);
        }

        aliasMap_[name] = arg;
    }

    argumentList_.push_back(arg);
}

std::string ArgumentParser::get(const std::string &name) const
{
    auto it = aliasMap_.find(name);

    if (it == aliasMap_.end())
    {
        throw std::runtime_error("Unknown argument: " + name);
    }

    const auto &arg = it->second;
    if (arg->isFlag)
    {
        return arg->set ? "true" : "false";
    }
    else if (arg->set)
    {
        return arg->value;
    }
    else
    {
        return arg->defaultValue;
    }
}

bool ArgumentParser::isSet(const std::string &name) const
{
    auto it = aliasMap_.find(name);
    return it != aliasMap_.end() && it->second->set;
}

void ArgumentParser::parse(int argc, char *argv[])
{
    bool onlyPositionals = false;

    for (int i = 1; i < argc; ++i)
    {
        std::string token = argv[i];

        if (!onlyPositionals && token == "--")
        {
            onlyPositionals = true;
            continue;
        }

        auto known = aliasMap_.find(token);

        if (!onlyPositionals && known != aliasMap_.end())
        {
            auto &arg = known->second;
            arg->set = true;

            if (!arg->isFlag)
            {
                if (i + 1 >= argc)
                {
                    throw std::runtime_error("Missing value for argument: " + token);
                }

                arg->value = argv[++i];
            }
        }
        else if (!onlyPositionals && token.size() > 1 && token[0] == '-')
        {
            throw std::runtime_error("Unknown option: " + token);
        }
        else
        {
            // Assign to the first positional (non-dash) argument that is still unset.
            bool matched = false;

            for (auto &arg : argumentList_)
            {
                if (arg->names.size() == 1 && !arg->names[0].empty() && arg->names[0][0] != '-' && !arg->set)
                {
                    arg->value = token;
                    arg->set = true;
                    matched = true;

                    break;
                }
            }

            if (!matched)
            {
                throw std::runtime_error("Unknown argument: " + token);
            }
        }
    }

    helpRequested_ = isSet("-h") || isSet("--help");

    if (helpRequested_)
        return;

    for (const auto &arg : argumentList_)
    {
        if (arg->required && !arg->set)
        {
            throw std::runtime_error("Missing required argument: " + arg->names[0]);
        }
    }
}

void ArgumentParser::printHelp() const
{
    std::cout << "Usage: " << programName_ << " [options] [args]\n\n";
    std::cout << "Arguments:\n";

    for (const auto &arg : argumentList_)
    {
        std::string names;

        for (size_t i = 0; i < arg->names.size(); ++i)
        {
            names += arg->names[i];

            if (i + 1 < arg->names.size())
                names += ", ";
        }

        if (!arg->isFlag && arg->names[0][0] == '-')
            names += " <value>";

        std::cout << "  " << names;

        if (names.size() < 24)
            std::cout << std::string(24 - names.size(), ' ');
        else
            std::cout << "  ";

        std::cout << arg->help;

        if (!arg->defaultValue.empty())
            std::cout << " (default: " << arg->defaultValue << ")";
        if (arg->required)
            std::cout << " [required]";

        std::cout << "\n";
    }
}

void ArgumentParser::registerBuiltinHelp()
{
    addArgument({"-h", "--help"}, "Show this help message and exit", false, "", true);
}
