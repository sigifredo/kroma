

#ifndef EXITCODE_HPP
#define EXITCODE_HPP

/// Process exit codes (following the BSD `sysexits.h` convention).
inline constexpr int ExitOk = 0;
inline constexpr int ExitUsage = 64;        ///< Invalid command line.
inline constexpr int ExitSyntaxError = 65;  ///< The source has lexical or syntax errors.
inline constexpr int ExitNoInput = 66;      ///< The input file cannot be read.
inline constexpr int ExitRuntimeError = 70; ///< The program failed while running.

#endif
