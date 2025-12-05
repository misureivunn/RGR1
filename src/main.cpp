#include "menu.h"
#include <iostream>
#include <locale>
#include <clocale>
#include <string>
#include <random>

using namespace std;

// Глобальный генератор случайных чисел
static std::random_device rd;
static std::mt19937 gen(rd());

// Константы для генератора капчи
constexpr int CAPTCHA_LENGTH = 6;
constexpr int CAPTCHA_CHAR_RANGE = 62;  // 26 + 26 + 10 = A-Z, a-z, 0-9

// Генерация капчи из 6 случайных символов
// Использует кодовые значения:
// - Прописные буквы: 65-90 (A-Z)
// - Строчные буквы: 97-122 (a-z)
// - Цифры: 48-57 (0-9)
std::string generateCaptcha() {
    std::string captcha;
    std::uniform_int_distribution<int> dist(0, CAPTCHA_CHAR_RANGE - 1);
    
    for (int i = 0; i < CAPTCHA_LENGTH; i++) {
        int r = dist(gen);
        char c;
        if (r < 26) {
            c = static_cast<char>(65 + r);       // A-Z (65-90)
        } else if (r < 52) {
            c = static_cast<char>(97 + (r - 26)); // a-z (97-122)
        } else {
            c = static_cast<char>(48 + (r - 52)); // 0-9 (48-57)
        }
        captcha += c;
    }
    return captcha;
}

// Аутентификация пользователя
bool authenticateUser() {
    try {
        const string PASSWORD = "user";
        const int MAX_ATTEMPTS = 3;
        int countAttempts = 0;
        string userPassword;
        
        cout << "\nВведите пароль чтобы войти: ";
        getline(cin, userPassword);
        countAttempts++;
        
        while (userPassword != PASSWORD) {
            if (countAttempts < MAX_ATTEMPTS) {
                cout << "Неверный пароль!" << endl;
                cout << "Осталось " << MAX_ATTEMPTS - countAttempts << " попыток!" << endl;
                cout << "Введите пароль чтобы войти: ";
                getline(cin, userPassword);
                countAttempts++;
                continue;
            }
            else {
                cout << "\nСлишком много неверных попыток!" << endl;
                cout << "Для продолжения введите капчу:" << endl;
                
                bool captchaSuccess = false;
                
                while (!captchaSuccess) {
                    try {
                        string capcha = generateCaptcha();
                        cout << capcha << endl;
                        
                        string userCapcha;
                        cout << "Введите капчу: ";
                        getline(cin, userCapcha);
                        
                        if (userCapcha == capcha) {
                            cout << "Успешно.  Попыток обнулено." << endl;
                            countAttempts = 0;
                            captchaSuccess = true;
                            cout << "Введите пароль чтобы войти: ";
                            getline(cin, userPassword);
                            countAttempts++;
                        }
                        else {
                            cout << "Неверно.  Попробуйте снова." << endl;
                        }
                    } catch (const exception& e) {
                        cerr << "Ошибка при проверке капчи: " << e.what() << endl;
                        return false;
                    }
                }
            }
        }
        
        cout << "Успешный вход!" << endl;
        return true;
    } catch (const exception& e) {
        cerr << "Ошибка при аутентификации: " << e.what() << endl;
        return false;
    }
}

int main() {
    // Установка локали для поддержки русского языка
    std::setlocale(LC_ALL, "ru_RU.UTF-8");
    
    try {
        std::cout << "\n";
        std::cout << "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n";
        std::cout << "    ENCRYPTION ALGORITHM RGR\n";
        std::cout << "    Приложение для шифрования данных\n";
        std::cout << "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n";
        
        // Аутентификация пользователя
        if (!authenticateUser()) {
            std::cout << "Ошибка аутентификации.\n";
            return 1;
        }
        
        runMenu();
        
    } catch (const std::exception& e) {
        std::cerr << "Критическая ошибка: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
