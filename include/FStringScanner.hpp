

#ifndef FSTRINGSCANNER_HPP
#define FSTRINGSCANNER_HPP

// kroma
#include <BaseScanner.hpp>

// std
#include <list>

class FStringScanner : public BaseScanner
{
public:
    explicit FStringScanner(const std::string &src) : BaseScanner(src) {}

    std::vector<std::vector<Token>> scanTokens();

private:
    std::list<Token> tokens;
};

#endif