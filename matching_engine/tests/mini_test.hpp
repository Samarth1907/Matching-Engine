#pragma once
// Tiny dependency-free test harness.
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct TestCase { std::string name; std::function<void()> fn; };
inline std::vector<TestCase>& registry() { static std::vector<TestCase> r; return r; }
struct Registrar {
    Registrar(const char* n, std::function<void()> f) { registry().push_back({n, std::move(f)}); }
};
struct CheckFailed { std::string msg; };

#define TEST(name)                                                  \
    static void name();                                             \
    static Registrar reg_##name(#name, name);                       \
    static void name()

#define CHECK(cond)                                                                      \
    do { if (!(cond)) { std::ostringstream _o;                                           \
        _o << __FILE__ << ":" << __LINE__ << "  CHECK(" #cond ") failed";                \
        throw CheckFailed{_o.str()}; } } while (0)

#define CHECK_EQ(a, b)                                                                   \
    do { auto _a = (a); auto _b = (b); if (!(_a == _b)) { std::ostringstream _o;         \
        _o << __FILE__ << ":" << __LINE__ << "  CHECK_EQ(" #a ", " #b ") failed\n"       \
           << "    left : " << _a << "\n    right: " << _b;                               \
        throw CheckFailed{_o.str()}; } } while (0)

inline int runAllTests() {
    int failed = 0;
    for (auto& t : registry()) {
        try { t.fn(); std::cout << "[ OK ] " << t.name << "\n"; }
        catch (const CheckFailed& f) { ++failed; std::cout << "[FAIL] " << t.name << "\n  " << f.msg << "\n"; }
        catch (const std::exception& e) { ++failed; std::cout << "[FAIL] " << t.name << "\n  exception: " << e.what() << "\n"; }
    }
    std::cout << "\n" << (registry().size() - failed) << "/" << registry().size() << " tests passed\n";
    return failed == 0 ? 0 : 1;
}
