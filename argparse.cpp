#include "argparse.hpp"
 
#include <algorithm>
#include <format>
#include <sstream>
 
namespace Croul::Argparse {
 
    ArgParser ArgParserBuilder::build() 
    {
        return ArgParser{std::move(program_name_), std::move(specs_)};
    }
    
    std::expected<std::monostate, arg_error_t> ArgParser::validate_specs() const
    {
        std::vector<std::string> seen;
        seen.reserve(specs_.size());
    
        for (const auto& spec : specs_) {
            if (std::ranges::contains(seen, spec.name))
                return err<std::monostate>(ArgError::duplicate(spec.name));
            seen.push_back(spec.name);
        }
    
        return ok(std::monostate{});
    }
    
    std::expected<ParsedArgs, arg_error_t> ArgParser::parse(int argc, char** argv) const
    {
        return validate_specs()
    
        .and_then([&](std::monostate)
        -> std::expected<std::map<std::string, std::optional<std::string>>, arg_error_t> {
            std::map<std::string, std::optional<std::string>> raw_tokens;
    
            std::map<std::string, std::size_t> spec_index;
            for (std::size_t i = 0; i < specs_.size(); ++i)
                spec_index[specs_[i].name] = i;
    
            for (int i = 1; i < argc; ++i) {
                std::string token(argv[i]);
    
                if (!token.starts_with("--"))
                    return err<std::map<std::string, std::optional<std::string>>>(
                        ArgError::unknown(token));
    
                std::string name;
                std::optional<std::string> value;
    
                if (auto eq = token.find('='); eq != std::string::npos) {
                    name  = token.substr(2, eq - 2);
                    value = token.substr(eq + 1);
                } else {
                    name = token.substr(2);
                }
    
                auto it = spec_index.find(name);
                if (it == spec_index.end())
                    return err<std::map<std::string, std::optional<std::string>>>(
                        ArgError::unknown("--" + name));
    
                const ArgSpec& spec = specs_[it->second];
    
                if (spec.kind == ArgKind::Flag) {
                    raw_tokens[name] = std::nullopt;
                } else {
                    if (!value) {
                        if (i + 1 >= argc)
                            return err<std::map<std::string, std::optional<std::string>>>(
                                ArgError::missing(name));
                        value = std::string(argv[++i]);
                    }
                    raw_tokens[name] = std::move(value);
                }
            }
    
            return ok(std::move(raw_tokens));
        })
        .and_then([&](std::map<std::string, std::optional<std::string>> raw)
            -> std::expected<std::map<std::string, std::any>, arg_error_t>
        {
            std::map<std::string, std::any> values;
    
            for (const auto& spec : specs_) {
                auto it = raw.find(spec.name);
    
                if (it == raw.end()) {
                    if (spec.kind == ArgKind::Required)
                        return err<std::map<std::string, std::any>>(
                            ArgError::missing(spec.name));
    
                    values[spec.name] = spec.default_value;
    
                } else if (spec.kind == ArgKind::Flag) {
                    values[spec.name] = std::any(true);

                } else {
                    auto converted = spec.parse_fn(*it->second);
                    if (!converted)
                        return err<std::map<std::string, std::any>>(converted.error());
                    values[spec.name] = std::move(*converted);
                }
            }
            return ok(std::move(values));
        })
    
        .transform([&](std::map<std::string, std::any> values) -> ParsedArgs
        {
            std::map<std::string, std::type_index> types;
            for (const auto& spec : specs_)
                types.emplace(spec.name, spec.value_type);
    
            return ParsedArgs{std::move(values), std::move(types)};
        });
    }
    
    std::string ArgParser::usage() const
    {
        std::ostringstream ss;
        ss << "Usage: " << program_name_ << " [options]\n\nOptions:\n";
    
        for (const auto& spec : specs_) {
            ss << std::format("  --{:<20}", spec.name);
    
            switch (spec.kind) {
                case ArgKind::Required:
                    ss << std::format("(required)  {}", spec.help);
                    break;
                case ArgKind::Flag:
                    ss << std::format("     {}", spec.help);
                    break;
                case ArgKind::Optional:
                    ss << std::format("(optional)  {}", spec.help);
                    break;
            }
            ss << '\n';
        }
    
        return ss.str();
    }
 
} // namespace argparse
