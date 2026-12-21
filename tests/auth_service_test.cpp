#include "../AuthService.h"
#include <cassert>
#include <filesystem>
#include <iostream>
int main() {
    const std::string folder = "auth_service_test_data";
    std::filesystem::remove_all(folder);
    std::filesystem::create_directories(folder);
    AuthService a(folder); std::string error;
    assert(a.needsSetup());
    assert(!a.registerPassword("123", error));
    assert(a.registerPassword("testPassword8!", error));
    assert(!a.needsSetup());
    assert(a.verify("admin", "testPassword8!", error));
    assert(!a.verify("admin", "wrong password", error));
    assert(!a.verify("other", "testPassword8!", error));
    assert(!a.registerPassword("newpassword", error));
    std::filesystem::remove_all(folder);
    std::cout << "OK: auth tests\n";
}
