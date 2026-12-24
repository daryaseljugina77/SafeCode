#include "AuthService.h"
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
using namespace std;
namespace fs = std::filesystem;

namespace {
struct Credentials {
    char magic[8];
    int iterations;
    char login[16];
    unsigned char salt[16];
    unsigned char hash[32];
};
constexpr char MAGIC[8] = {'S','C','A','U','T','H','1','\0'};
constexpr int ROUNDS = 120000;
bool derive(const string& pass, const Credentials& c, array<unsigned char,32>& hash) {
    return PKCS5_PBKDF2_HMAC(pass.c_str(), static_cast<int>(pass.size()),
        c.salt, 16, c.iterations, EVP_sha256(), 32, hash.data()) == 1;
}
}
AuthService::AuthService(const string& folder) : path(folder + "/auth.dat") {}
bool AuthService::needsSetup() const {
	return !fs::exists(path);
}
bool AuthService::registerPassword(const string& password, string& error) {
    error.clear();
    if (!needsSetup()) {
	    error = "Учётная запись уже настроена";
	    return false;
    }
    if (password.size() < 8 || password.size() > 128) {
        error = "Пароль должен содержать от 8 до 128 символов";
	return false;
    }
    Credentials data{};
    memcpy(data.magic, MAGIC, sizeof(MAGIC));
    data.iterations = ROUNDS;
    memcpy(data.login, "admin", sizeof("admin"));
    if (RAND_bytes(data.salt, sizeof(data.salt)) != 1) {
        error = "Не удалось получить случайную соль";
    return false;
    }
    array<unsigned char, 32> hash{};
    if (!derive(password, data, hash)) {
	    error = "Ошибка вычисления проверочного значения";
	    return false;
    }
    memcpy(data.hash, hash.data(), hash.size());
    const string tmp = path + ".tmp";
    ofstream out(tmp, ios::binary | ios::trunc);
    if (!out) {
	    error = "Не удалось создать файл учётных данных";
	    return false;
    }
    out.write(reinterpret_cast<const char*>(&data), sizeof(data));
    out.flush();
    bool ok = static_cast<bool>(out);
    out.close();

    if (!ok || !out) {
	    fs::remove(tmp);
	    error = "Ошибка сохранения учётных данных";
	    return false;
    }
    error_code ec;
    fs::rename(tmp, path, ec);
    if (ec) { fs::remove(tmp);
	    error = "Не удалось сохранить учётные данные: " + ec.message();
	    return false;
    }
    return true;
}
bool AuthService::verify(const string& login, const string& password, string& error) const {
    error.clear();
    if (!fs::exists(path)) {
	    error = "Сначала настройте пароль";
	    return false;
    }
    error_code ec;
    if (fs::file_size(path, ec) != sizeof(Credentials) || ec) {
        error = "Повреждён файл учётных данных";
	return false;
    }
    Credentials data{};
    ifstream in(path, ios::binary);
    in.read(reinterpret_cast<char*>(&data), sizeof(data));
    if (!in || memcmp(data.magic, MAGIC, sizeof(MAGIC)) != 0 ||
        data.iterations != ROUNDS || memcmp(data.login, "admin", sizeof("admin")) != 0) {
        error = "Неверный формат файла учётных данных";
	return false;
    }
    array<unsigned char, 32> candidate{};
    if (!derive(password, data, candidate)) {
	    error = "Ошибка проверки пароля";
	    return false; }

    if (login != "admin" || CRYPTO_memcmp(data.hash, candidate.data(), candidate.size()) != 0) {
        error = "Неверный логин или пароль";
	return false;
    }
    return true;
}
