#ifndef AUTH_SERVICE_H
#define AUTH_SERVICE_H
#include <string>

// Настройка пароля и проверка входа
class AuthService {
    std::string path;
public:
    explicit AuthService(const std::string& folder);
    bool needsSetup() const;
    bool registerPassword(const std::string& password, std::string& error);
    bool verify(const std::string& login, const std::string& password, std::string& error) const;
};
#endif
