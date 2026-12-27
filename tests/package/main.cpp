// SPDX-License-Identifier: MIT

/**
 * @file
 * @brief Consumes the library through its CMake package, relocated to another namespace.
 */

#define CPP_RESULT_NAMESPACE acme::outcome
#include <cpp/result/result.hpp>

int main()
{
    acme::outcome::Result<int, int> result = acme::outcome::Ok(0);
    return result.unwrap();
}
