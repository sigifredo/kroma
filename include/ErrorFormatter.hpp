

#ifndef ERRORFORMATTER_HPP
#define ERRORFORMATTER_HPP

// kroma
#include <errors/KromaError.hpp>

// std
#include <string>

/**
 * @brief Renders an error as `name:line:column: Kind: message`, followed by the offending
 * source line and a caret under the column when the location is known.
 *
 * @param error The error to render.
 * @param source Full source text the error refers to.
 * @param name Name shown in the location (file path, `<repl>`, `<eval>`).
 */
std::string formatError(const KromaError &error, const std::string &source, const std::string &name);

#endif
