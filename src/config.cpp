// File: config.cpp
// Description: IspConfig TOML loading implementation
// Author: Mohamed ElKafafy (m.elsayed4420@gmail.com)
// Licensed under the GNU General Public License v3.0 (GPL-3.0)

#include <stdexcept>
#include <string>

#include <toml++/toml.hpp>

#include <config.hpp>

IspConfig::IspConfig() = default;
IspConfig::~IspConfig() = default;
IspConfig::IspConfig(IspConfig&&) noexcept = default;
IspConfig& IspConfig::operator=(IspConfig&&) noexcept = default;

const toml::table*
IspConfig::block_params(const std::string& name) const
{
    if (!raw_)
    {
        return nullptr;
    }

    if (auto* node = raw_->get(name))
    {
        return node->as_table();
    }
    return nullptr;
}

namespace
{

template <typename T>
std::optional<T>
lookup(const toml::table* tbl, const std::string& key)
{
    if (!tbl)
    {
        return std::nullopt;
    }
    return (*tbl)[key].value<T>();
}

}  // namespace

std::optional<int64_t>
IspConfig::param_int(const std::string& block, const std::string& key) const
{
    return lookup<int64_t>(block_params(block), key);
}

std::optional<uint64_t>
IspConfig::param_uint(const std::string& block, const std::string& key) const
{
    return lookup<uint64_t>(block_params(block), key);
}

std::optional<double>
IspConfig::param_float(const std::string& block, const std::string& key) const
{
    return lookup<double>(block_params(block), key);
}

std::optional<std::string>
IspConfig::param_string(const std::string& block, const std::string& key) const
{
    return lookup<std::string>(block_params(block), key);
}

std::optional<std::vector<std::vector<int64_t>>>
IspConfig::param_int_rows(const std::string& block, const std::string& key) const
{
    const toml::table* tbl = block_params(block);
    if (!tbl)
    {
        return std::nullopt;
    }

    const toml::array* outer = (*tbl)[key].as_array();
    if (!outer)
    {
        return std::nullopt;
    }

    std::vector<std::vector<int64_t>> rows;
    rows.reserve(outer->size());
    for (const toml::node& row_node : *outer)
    {
        std::vector<int64_t> row;
        if (const toml::array* inner = row_node.as_array())
        {
            row.reserve(inner->size());
            for (const toml::node& v : *inner)
            {
                row.push_back(v.value<int64_t>().value_or(0));
            }
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

IspConfig
IspConfig::load(const std::string& path)
{
    toml::table tbl;

    try
    {
        tbl = toml::parse_file(path);
    }
    catch (const toml::parse_error& e)
    {
        throw std::runtime_error(std::string("Failed to parse config: ") + std::string(e.what()));
    }

    IspConfig cfg;

    if (auto* status = tbl["block_enable_status"].as_table())
    {
        for (auto& [key, val] : *status)
        {
            if (auto* b = val.as_boolean())
                cfg.block_enable_status[std::string(key)] = b->get();
        }
    }
    else
    {
        throw std::runtime_error("Config missing [block_enable_status]");
    }

    auto hw = tbl["hardware"];
    auto require_uint = [&](const toml::node_view<toml::node> node, const char* key) -> uint32_t
    {
        if (auto v = node[key].value<int64_t>())
        {
            return static_cast<uint32_t>(*v);
        }
        throw std::runtime_error(std::string("Config missing hardware.") + key);
    };

    cfg.hardware.raw_width = require_uint(hw, "raw_width");
    cfg.hardware.raw_height = require_uint(hw, "raw_height");
    cfg.hardware.raw_bit_depth = require_uint(hw, "raw_bit_depth");

    if (auto v = hw["bayer_pattern"].value<std::string>())
    {
        cfg.hardware.bayer_pattern = *v;
    }
    else
    {
        throw std::runtime_error("Config missing hardware.bayer_pattern");
    }

    cfg.raw_ = std::make_unique<toml::table>(std::move(tbl));

    return cfg;
}
