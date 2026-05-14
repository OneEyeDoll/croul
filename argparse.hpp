#pragma once
 
#include <algorithm>
#include <any>
#include <expected>
#include <format>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <typeindex>
#include <variant>
#include <vector>
 
namespace Croul::Argparse {
 
    /**
    * @brief Argument handling error struct.
    * 
    */
    struct ArgError {
        enum class Kind {
            MissingRequired,
            UnknownArgument,
            BadCast,
            ParseFailure,
            DuplicateSpec,
        };
    
        Kind        kind;
        std::string message;
    
        //Default Pattern instances
        static ArgError missing(std::string name)
        { return {Kind::MissingRequired, "Missing required argument: --" + name}; }
    
        static ArgError unknown(std::string token)
        { return {Kind::UnknownArgument, "Unknown argument: " + token}; }
    
        static ArgError bad_cast(std::string name, std::string target_type)
        { return {Kind::BadCast,
                std::format("Argument '{}' cannot be cast to {}", name, target_type)}; }
    
        static ArgError parse_failure(std::string name, std::string raw)
        { return {Kind::ParseFailure,
                std::format("Cannot parse '{}' for argument '--{}'", raw, name)}; }
    
        static ArgError duplicate(std::string name)
        { return {Kind::DuplicateSpec, "Duplicate argument spec: --" + name}; }
    } typedef arg_error_t;
    
    
    template <typename T>
    constexpr std::expected<T, arg_error_t> ok(T&& v) { return std::forward<T>(v); }
    
    template <typename T>
    constexpr std::expected<T, arg_error_t> err(ArgError e) { return std::unexpected(std::move(e)); }
    
    template <typename T>
    struct Converter {
        std::expected<T, arg_error_t> operator()(const std::string& name, const std::string& raw) const
        {
            T value;
            std::istringstream ss(raw);
            ss >> value;
            if (ss.fail() || !ss.eof())
                return err<T>(ArgError::parse_failure(name, raw));
            return ok(std::move(value));
        }
    };
    
    template <>
    struct Converter<std::string> {
        std::expected<std::string, arg_error_t> operator()(const std::string&, const std::string& raw) const
        { return ok(std::string(raw)); }
    };
    
    template <>
    struct Converter<bool> {
        std::expected<bool, arg_error_t> operator()(const std::string& name, const std::string& raw) const
        {
            if (raw == "true"  || raw == "1") return ok(true);
            if (raw == "false" || raw == "0") return ok(false);
            return err<bool>(ArgError::parse_failure(name, raw));
        }
    };
    enum class ArgKind { Required, Optional, Flag };
    
    struct ArgSpec {
        using ParseFn = std::function<std::expected<std::any, arg_error_t>(const std::string& raw)>;
    
        std::string  name;
        std::string  help;
        ArgKind      kind;
        std::any     default_value;   // empty for required / flag
        ParseFn      parse_fn;        // type-erased Converter<T>
        std::type_index value_type;
    
        template <typename T>
        static ArgSpec required(std::string name, std::string help)
        {
            return ArgSpec{
                std::move(name), std::move(help),
                ArgKind::Required, {},
                [n = name](const std::string& raw) -> std::expected<std::any, arg_error_t> {
                    return Converter<T>{}(n, raw)
                        .transform([](T v) -> std::any { return std::any(std::move(v)); });
                },
                typeid(T)
            };
        }
    
        template <typename T>
        static ArgSpec optional(std::string name, std::string help, T default_val)
        {
            return ArgSpec{
                std::move(name), std::move(help),
                ArgKind::Optional, std::any(std::move(default_val)),
                [n = name](const std::string& raw) -> std::expected<std::any, arg_error_t> {
                    return Converter<T>{}(n, raw)
                        .transform([](T v) -> std::any { return std::any(std::move(v)); });
                },
                typeid(T)
            };
        }
        template<typename T>

        static ArgSpec flag(std::string name, std::string help)
        {
            return ArgSpec{
                std::move(name), std::move(help),
                ArgKind::Flag, std::any(false),
                [](const std::string) -> std::expected<std::any, arg_error_t> {
                    return ok(std::any(true));
                },
                typeid(bool)
            };
        }
    };
    
    class ParsedArgs {
    public:
        explicit ParsedArgs(std::map<std::string, std::any> values,
                            std::map<std::string, std::type_index> types)
            : values_(std::move(values)), types_(std::move(types)) {}
        template <typename T>
        std::expected<T, arg_error_t> get(const std::string& name) const
        {
            auto it = values_.find(name);
            if (it == values_.end())
                return err<T>(ArgError::missing(name));
    
            auto type_it = types_.find(name);
            if (type_it == types_.end() || type_it->second != typeid(T))
                return err<T>(ArgError::bad_cast(name, typeid(T).name()));
    
            try {
                return ok(std::any_cast<T>(it->second));
            } catch (const std::bad_any_cast&) {
                return err<T>(ArgError::bad_cast(name, typeid(T).name()));
            }
        }

        template <typename T>
        std::expected<T, arg_error_t> help(const std::string& name) const
        {
            auto it = values_.find(name);
            if (it == values_.end())
                return err<T>(ArgError::missing(name));
    
            auto type_it = types_.find(name);
            if (type_it == types_.end() || type_it->second != typeid(T))
                return err<T>(ArgError::bad_cast(name, typeid(T).name()));
    
            try {
                return ok(std::any_cast<T>(it->second));
            } catch (const std::bad_any_cast&) {
                return err<T>(ArgError::bad_cast(name, typeid(T).name()));
            }
        }
    
        bool has(const std::string& name) const
        { return values_.contains(name); }
    
        bool flag(const std::string& name) const
        {
            return get<bool>(name).value_or(false);
        }
    
    private:
        std::map<std::string, std::any>         values_;
        std::map<std::string, std::type_index>  types_;
    };
    
    class ArgParser;
    
    class ArgParserBuilder {
    public:
        explicit ArgParserBuilder(std::string program_name)
            : program_name_(std::move(program_name)) {}
    
        ArgParserBuilder& add(ArgSpec spec)
        {
            specs_.push_back(std::move(spec));
            return *this;
        }
    
        ArgParser build();
    
    private:
        std::string           program_name_;
        std::vector<ArgSpec>  specs_;
    
        friend class ArgParser;
    };
    
    class ArgParser {
    public:
        static ArgParserBuilder make(std::string program_name)
        { return ArgParserBuilder{std::move(program_name)}; }
    
        std::expected<ParsedArgs, arg_error_t> parse(int argc, char** argv) const;
    
        std::string usage() const;
    
    private:
        explicit ArgParser(std::string name, std::vector<ArgSpec> specs)
            : program_name_(std::move(name)), specs_(std::move(specs)) {}
    
        std::expected<std::monostate, arg_error_t> validate_specs() const;
    
        std::string           program_name_;
        std::vector<ArgSpec>  specs_;
    
        friend class ArgParserBuilder;
    };
 
}