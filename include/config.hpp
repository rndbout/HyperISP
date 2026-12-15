// File: config.hpp
// Description: ISP pipeline configuration types and TOML loader
// Author: Mohamed ElKafafy (m.elsayed4420@gmail.com)
// Licensed under the GNU General Public License v3.0 (GPL-3.0)

#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <toml++/impl/forward_declarations.hpp>

struct HardwareConfig
{
    uint32_t raw_width;
    uint32_t raw_height;
    uint32_t raw_bit_depth;
    std::string bayer_pattern;
};

struct IspConfig
{
    std::unordered_map<std::string, bool> block_enable_status;
    HardwareConfig hardware;

    IspConfig();
    ~IspConfig();
    IspConfig(IspConfig&&) noexcept;
    IspConfig& operator=(IspConfig&&) noexcept;
    IspConfig(const IspConfig&) = delete;
    IspConfig& operator=(const IspConfig&) = delete;

    // for aaf, csc, this function will return a nullptr because they have
    // no params. Otherwise, it will return the module params as a table.
    // Only meaningful to built-in blocks; dereferencing the result requires
    // <toml++/toml.hpp>, which this header does not pull in.
    const toml::table* block_params(const std::string& name) const;

    /*
       Typed lookups of a single key inside a block's table (e.g. [bnf] kernel_size).
       Each returns std::nullopt if the block or key is missing or the value has the wrong type,
       with the same conversions as toml++'s node::value<T>().

       CUDA (.cu) sources must use these instead of including <toml++/toml.hpp>: nvcc's host-code
       rewriting breaks toml++'s generic lambdas ("'__T0' was not declared in this scope"), so
       toml++ is only ever compiled by the host compiler, in config.cpp.
    */
    std::optional<int64_t> param_int(const std::string& block, const std::string& key) const;
    std::optional<uint64_t> param_uint(const std::string& block, const std::string& key) const;
    std::optional<double> param_float(const std::string& block, const std::string& key) const;
    std::optional<std::string> param_string(const std::string& block, const std::string& key) const;

    // An array of arrays of integers (e.g. [ccm] matrix). Returns std::nullopt if the key is not an
    // array. A row that is not an array comes back empty; a non-integer element comes back as 0.
    std::optional<std::vector<std::vector<int64_t>>> param_int_rows(const std::string& block,
                                                                    const std::string& key) const;

    static IspConfig load(const std::string& path);

  private:
    std::unique_ptr<toml::table> raw_;
};
