#include <catch2/catch_test_macros.hpp>
#include "common/result.hpp"

using namespace captura;

TEST_CASE("Result<T, E> basic operations", "[result]") {
    SECTION("Ok result") {
        auto result = Result<int, Error>::ok(42);
        
        REQUIRE(result.isOk());
        REQUIRE_FALSE(result.isErr());
        REQUIRE(result.value() == 42);
    }
    
    SECTION("Error result") {
        auto result = Result<int, Error>::err(
            Error{ErrorCategory::System, 1, "Test error"});
        
        REQUIRE(result.isErr());
        REQUIRE_FALSE(result.isOk());
        REQUIRE(result.error().message == "Test error");
    }
}

TEST_CASE("Result<T, E> valueOr", "[result]") {
    SECTION("Returns value when Ok") {
        auto result = Result<int, Error>::ok(42);
        REQUIRE(result.valueOr(0) == 42);
    }
    
    SECTION("Returns default when Error") {
        auto result = Result<int, Error>::err(
            Error{ErrorCategory::System, 0, "Error"});
        REQUIRE(result.valueOr(99) == 99);
    }
}

TEST_CASE("Result<T, E> map", "[result]") {
    SECTION("Maps Ok value") {
        auto result = Result<int, Error>::ok(21);
        auto mapped = result.map([](int x) { return x * 2; });
        
        REQUIRE(mapped.isOk());
        REQUIRE(mapped.value() == 42);
    }
    
    SECTION("Propagates Error") {
        auto result = Result<int, Error>::err(
            Error{ErrorCategory::System, 0, "Error"});
        auto mapped = result.map([](int x) { return x * 2; });
        
        REQUIRE(mapped.isErr());
        REQUIRE(mapped.error().message == "Error");
    }
}

TEST_CASE("Result<void, E>", "[result]") {
    SECTION("Ok void result") {
        auto result = Result<void, Error>::ok();
        
        REQUIRE(result.isOk());
        REQUIRE_FALSE(result.isErr());
    }
    
    SECTION("Error void result") {
        auto result = Result<void, Error>::err(
            Error{ErrorCategory::Config, 1, "Config error"});
        
        REQUIRE(result.isErr());
        REQUIRE_FALSE(result.isOk());
        REQUIRE(result.error().message == "Config error");
    }
}
