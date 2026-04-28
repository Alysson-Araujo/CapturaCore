#pragma once

#include <variant>
#include <stdexcept>
#include <type_traits>
#include "error.hpp"

namespace captura {

template<typename T, typename E = Error>
class Result {
public:
    // Constructors
    static Result ok(T value) {
        return Result(std::move(value));
    }
    
    static Result err(E error) {
        return Result(std::move(error));
    }
    
    // State queries
    bool isOk() const { return std::holds_alternative<T>(data_); }
    bool isErr() const { return std::holds_alternative<E>(data_); }
    
    // Value accessors (throw if wrong state)
    T& value() & {
        if (isErr()) throw std::runtime_error("Called value() on error Result");
        return std::get<T>(data_);
    }
    
    const T& value() const & {
        if (isErr()) throw std::runtime_error("Called value() on error Result");
        return std::get<T>(data_);
    }
    
    T&& value() && {
        if (isErr()) throw std::runtime_error("Called value() on error Result");
        return std::move(std::get<T>(data_));
    }
    
    E& error() & {
        if (isOk()) throw std::runtime_error("Called error() on ok Result");
        return std::get<E>(data_);
    }
    
    const E& error() const & {
        if (isOk()) throw std::runtime_error("Called error() on ok Result");
        return std::get<E>(data_);
    }
    
    // Value or default
    T valueOr(T defaultValue) const & {
        return isOk() ? std::get<T>(data_) : std::move(defaultValue);
    }
    
    T valueOr(T defaultValue) && {
        return isOk() ? std::move(std::get<T>(data_)) : std::move(defaultValue);
    }
    
    // Monadic operations
    template<typename F>
    auto map(F&& f) -> Result<std::invoke_result_t<F, T>, E> {
        if (isOk()) {
            return Result<std::invoke_result_t<F, T>, E>::ok(f(std::get<T>(data_)));
        } else {
            return Result<std::invoke_result_t<F, T>, E>::err(std::get<E>(data_));
        }
    }
    
    template<typename F>
    auto andThen(F&& f) -> std::invoke_result_t<F, T> {
        if (isOk()) {
            return f(std::get<T>(data_));
        } else {
            return std::invoke_result_t<F, T>::err(std::get<E>(data_));
        }
    }
    
private:
    explicit Result(T value) : data_(std::move(value)) {}
    explicit Result(E error) : data_(std::move(error)) {}
    
    std::variant<T, E> data_;
};

// Specialization for void
template<typename E>
class Result<void, E> {
public:
    static Result ok() { return Result(true); }
    static Result err(E error) { return Result(std::move(error)); }
    
    bool isOk() const { return isOk_; }
    bool isErr() const { return !isOk_; }
    
    E& error() {
        if (isOk()) throw std::runtime_error("Called error() on ok Result");
        return error_.value();
    }
    
    const E& error() const {
        if (isOk()) throw std::runtime_error("Called error() on ok Result");
        return error_.value();
    }
    
private:
    explicit Result(bool ok) : isOk_(ok) {}
    explicit Result(E error) : isOk_(false), error_(std::move(error)) {}
    
    bool isOk_;
    std::optional<E> error_;
};

} // namespace captura
