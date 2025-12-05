#include "utils.h"
#include "file_handler.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <vector>
#include <cstdlib>
#include <unistd.h>
#include <limits.h>
#include <limits>
#include <pwd.h>
#include <fstream>
#include <iomanip>
#include <ctime>

// Валидация ввода
bool isValidInteger(const std::string& str) {
    if (str.empty()) return false;
    size_t start = 0;
    if (str[0] == '-' || str[0] == '+') start = 1;
    if (start == str.size()) return false;
    
    for (size_t i = start; i < str.size(); i++) {
        if (!std::isdigit(static_cast<unsigned char>(str[i]))) {
            return false;
        }
    }
    return true;
}

bool isValidKey(const std::string& keyStr, int expectedSize) {
    std::istringstream iss(keyStr);
    int num;
    int count = 0;
    std::vector<int> nums;
    
    while (iss >> num) {
        if (num < 1) return false;
        nums.push_back(num);
        count++;
    }
    
    if (count == 0) return false;
    if (expectedSize > 0 && count != expectedSize) return false;
    
    // Проверка на уникальность и полноту перестановки
    std::vector<int> sorted = nums;
    std::sort(sorted.begin(), sorted.end());
    for (size_t i = 0; i < sorted.size(); i++) {
        if (sorted[i] != static_cast<int>(i + 1)) return false;
    }
    
    return true;
}

// UTF-8 утилиты
size_t getUtf8CharLength(unsigned char firstByte) {
    if ((firstByte & 0x80) == 0) return 1;
    if ((firstByte & 0xE0) == 0xC0) return 2;
    if ((firstByte & 0xF0) == 0xE0) return 3;
    if ((firstByte & 0xF8) == 0xF0) return 4;
    return 1;
}

bool isUtf8Continuation(unsigned char c) {
    return (c & 0xC0) == 0x80;
}

size_t utf8Length(const std::string& str) {
    size_t len = 0;
    for (size_t i = 0; i < str.size();) {
        i += getUtf8CharLength(static_cast<unsigned char>(str[i]));
        len++;
    }
    return len;
}

std::string utf8Substring(const std::string& str, size_t start, size_t len) {
    size_t byteStart = 0;
    size_t charCount = 0;
    
    // Находим начало
    while (byteStart < str.size() && charCount < start) {
        byteStart += getUtf8CharLength(static_cast<unsigned char>(str[byteStart]));
        charCount++;
    }
    
    // Находим конец
    size_t byteEnd = byteStart;
    size_t charsRead = 0;
    while (byteEnd < str.size() && charsRead < len) {
        byteEnd += getUtf8CharLength(static_cast<unsigned char>(str[byteEnd]));
        charsRead++;
    }
    
    return str.substr(byteStart, byteEnd - byteStart);
}

// Вывод сообщений
void printSuccess(const std::string& message) {
    std::cout << "[OK] " << message << std::endl;
}

void printError(const std::string& message) {
    std::cerr << "[Ошибка] " << message << std::endl;
}

void printInfo(const std::string& message) {
    std::cout << "[Info] " << message << std::endl;
}

// Очистка строки
std::string trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

// Преобразование в нижний регистр
std::string toLower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return result;
}

// Раскрытие ~ в полный путь к домашней директории
std::string expandHomePath(const std::string& path) {
    if (path.empty()) return path;
    
    if (path[0] == '~') {
        const char* homeDir = getenv("HOME");
        if (!homeDir) {
            struct passwd* pw = getpwuid(getuid());
            if (pw) {
                homeDir = pw->pw_dir;
            }
        }
        if (homeDir) {
            return std::string(homeDir) + path.substr(1);
        }
    }
    return path;
}

// Получение текущей рабочей директории
std::string getWorkingDirectory() {
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) != nullptr) {
        return std::string(cwd);
    }
    return ".";
}

// Проверка безопасности пути (защита от Path Traversal)
bool isPathSafe(const std::string& path) {
    if (path.empty()) return false;
    
    // Проверка на null-байт
    if (path.find('\0') != std::string::npos) {
        return false;
    }
    
    // Раскрываем путь для проверки
    std::string expandedPath = expandHomePath(path);
    
    // Получаем текущую рабочую директорию
    std::string workDir = getWorkingDirectory();
    
    // Получаем домашнюю директорию
    const char* homeDir = getenv("HOME");
    std::string homePath;
    if (homeDir) {
        homePath = homeDir;
    }
    
    // Разрешенные начальные пути
    std::vector<std::string> allowedPaths = {
        "/tmp",
        "/var/tmp"
    };
    
    // Добавляем домашнюю директорию если доступна
    if (!homePath.empty()) {
        allowedPaths.push_back(homePath);
    }
    
    // Добавляем текущую рабочую директорию
    if (!workDir.empty()) {
        allowedPaths.push_back(workDir);
    }
    
    // Относительные пути без ../ в начале разрешены
    if (!expandedPath.empty() && expandedPath[0] != '/') {
        // Проверяем что путь не начинается с ../../../ и т.д. для выхода из текущей директории
        std::string testPath = expandedPath;
        size_t dotdotCount = 0;
        
        // Считаем сколько раз встречается ../ в начале пути
        while (testPath.size() >= 3 && testPath.substr(0, 3) == "../") {
            dotdotCount++;
            testPath = testPath.substr(3);
        }
        if (testPath.size() >= 2 && testPath.substr(0, 2) == "..") {
            dotdotCount++;
        }
        
        // Подсчитываем глубину текущей директории
        size_t dirDepth = 0;
        for (char c : workDir) {
            if (c == '/') dirDepth++;
        }
        
        // Если количество ../ больше глубины, это попытка выхода за пределы
        if (dotdotCount > dirDepth) {
            return false;
        }
        
        // Относительный путь в пределах текущей директории - разрешен
        return true;
    }
    
    // Для абсолютных путей проверяем что они в разрешенных директориях
    for (const auto& allowed : allowedPaths) {
        // Проверяем точное совпадение или что после префикса идет '/'
        if (expandedPath == allowed || 
            (expandedPath.size() > allowed.size() && 
             expandedPath.substr(0, allowed.size()) == allowed &&
             expandedPath[allowed.size()] == '/')) {
            return true;
        }
    }
    
    // Блокируем системные директории
    std::vector<std::string> blockedPaths = {
        "/etc",
        "/root",
        "/bin",
        "/sbin",
        "/usr/bin",
        "/usr/sbin",
        "/boot",
        "/dev",
        "/proc",
        "/sys"
    };
    
    for (const auto& blocked : blockedPaths) {
        // Проверяем точное совпадение или что после префикса идет '/'
        if (expandedPath == blocked || 
            (expandedPath.size() > blocked.size() && 
             expandedPath.substr(0, blocked.size()) == blocked &&
             expandedPath[blocked.size()] == '/')) {
            return false;
        }
    }
    
    return true;
}

// Валидация пути и возврат абсолютного пути
std::string validatePath(const std::string& path) {
    if (path.empty()) return "";
    
    std::string expandedPath = expandHomePath(path);
    
    if (!isPathSafe(expandedPath)) {
        return "";
    }
    
    // Если путь относительный, делаем его абсолютным
    if (!expandedPath.empty() && expandedPath[0] != '/') {
        std::string workDir = getWorkingDirectory();
        if (!workDir.empty() && workDir.back() != '/') {
            workDir += '/';
        }
        expandedPath = workDir + expandedPath;
    }
    
    return expandedPath;
}

// Пауза для вывода - ожидание нажатия Enter
void waitForEnter(const std::string& message) {
    std::cout << "\n" << message;
    std::cin.get();
}

// ========== Новые функции для работы с данными ==========

// Текстовый редактор с многострочным вводом
std::string textEditor(int& lineCount) {
    std::cout << "\n--- Текстовый редактор ---\n";
    std::cout << "Введите текст. Для завершения введите '. save' на отдельной строке.\n";
    std::cout << "----------------------------------------\n";
    
    std::string result;
    std::string line;
    lineCount = 0;
    
    while (true) {
        std::cout << std::setw(4) << (lineCount + 1) << " | ";
        std::getline(std::cin, line);
        
        // Проверка команды завершения
        std::string trimmedLine = trim(line);
        if (trimmedLine == ". save") {
            break;
        }
        
        if (lineCount > 0) {
            result += "\n";
        }
        result += line;
        lineCount++;
    }
    
    std::cout << "----------------------------------------\n";
    std::cout << "Редактирование завершено. Введено строк: " << lineCount << "\n";
    
    return result;
}

// Преобразование данных в шестнадцатеричный формат
std::string toHexString(const std::string& data, size_t maxBytes) {
    std::ostringstream oss;
    size_t bytesToShow = std::min(data.size(), maxBytes);
    
    for (size_t i = 0; i < bytesToShow; i++) {
        if (i > 0 && i % 16 == 0) {
            oss << "\n";
        } else if (i > 0) {
            oss << " ";
        }
        oss << std::hex << std::uppercase << std::setw(2) << std::setfill('0')
            << (static_cast<unsigned int>(static_cast<unsigned char>(data[i])));
    }
    
    if (data.size() > maxBytes) {
        oss << "\n... (" << (data.size() - maxBytes) << " байт не показано)";
    }
    
    return oss.str();
}

// Показ превью файла
void showFilePreview(const std::string& data, bool showHex) {
    std::cout << "\n--- Превью данных ---\n";
    
    if (showHex) {
        std::cout << "Формат: шестнадцатеричный (первые 256 байт)\n";
        std::cout << "Размер данных: " << data.size() << " байт\n\n";
        std::cout << toHexString(data, 256) << "\n";
    } else {
        std::cout << "Формат: текстовый (первые 100 строк)\n";
        std::cout << "Размер данных: " << data.size() << " байт\n\n";
        
        std::istringstream iss(data);
        std::string line;
        int lineNum = 0;
        const int maxLines = 100;
        
        while (std::getline(iss, line) && lineNum < maxLines) {
            lineNum++;
            std::cout << std::setw(4) << lineNum << " | " << line << "\n";
        }
        
        // Подсчёт оставшихся строк
        int remainingLines = 0;
        while (std::getline(iss, line)) {
            remainingLines++;
        }
        
        if (remainingLines > 0) {
            std::cout << "... (" << remainingLines << " строк не показано)\n";
        }
    }
    std::cout << "---------------------\n";
}

// Меню вывода результата
int displayOutputOptions(const std::string& result, const std::string& defaultFilename) {
    while (true) {
        std::cout << "\n--- Меню вывода результата ---\n";
        std::cout << "1. Показать на экране\n";
        std::cout << "2. Сохранить в файл\n";
        std::cout << "3. Показать И сохранить\n";
        std::cout << "4. Отмена (не сохранять)\n";
        std::cout << ">> ";
        
        int choice;
        if (!(std::cin >> choice) || choice < 1 || choice > 4) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            printError("Неверный выбор. Введите число от 1 до 4.");
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        
        if (choice == 1) {
            // Показать на экране
            std::cout << "\n--- Результат ---\n" << result << "\n";
        } else if (choice == 2 || choice == 3) {
            // Сохранить в файл
            std::string filename;
            std::string expandedPath;
            
            while (true) {
                std::cout << "Введите имя файла для сохранения [" << defaultFilename << "]: ";
                std::getline(std::cin, filename);
                
                if (filename.empty()) {
                    filename = defaultFilename;
                }
                
                expandedPath = validatePath(filename);
                if (expandedPath.empty()) {
                    printError("Недопустимый путь. Повторите ввод.");
                    continue;
                }
                break;
            }
            
            if (writeFileContent(expandedPath, result)) {
                printSuccess("Результат сохранён в файл: " + filename);
            } else {
                printError("Ошибка при сохранении файла");
            }
            
            if (choice == 3) {
                // Показать и сохранить
                std::cout << "\n--- Результат ---\n" << result << "\n";
            }
        }
        
        return choice;
    }
}

// Вспомогательная функция: проверка, что строка содержит только цифры (положительное целое)
static bool isPositiveIntegerString(const std::string& word) {
    if (word.empty()) return false;
    for (char c : word) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    return true;
}

// Загрузка ключа из файла
KeyLoadResult loadKeyFromFile(const std::string& filename) {
    KeyLoadResult result;
    result.success = false;
    
    std::string expandedPath = validatePath(filename);
    if (expandedPath.empty()) {
        result.errorMessage = "Недопустимый путь к файлу";
        return result;
    }
    
    if (!fileExists(expandedPath)) {
        result.errorMessage = "Файл не найден";
        return result;
    }
    
    try {
        std::ifstream file(expandedPath);
        if (!file) {
            result.errorMessage = "Не удалось открыть файл";
            return result;
        }
        
        std::string content((std::istreambuf_iterator<char>(file)),
                            std::istreambuf_iterator<char>());
        file.close();
        
        // Парсим числа из содержимого файла
        std::istringstream iss(content);
        std::string word;
        
        while (iss >> word) {
            // Пропускаем нечисловые слова (метки, комментарии)
            if (isPositiveIntegerString(word)) {
                try {
                    int num = std::stoi(word);
                    if (num > 0) {
                        result.key.push_back(num);
                    }
                } catch (const std::out_of_range&) {
                    // Число слишком большое, пропускаем
                    continue;
                }
            }
        }
        
        if (result.key.empty()) {
            result.errorMessage = "В файле не найдены числа для ключа";
            return result;
        }
        
        // Проверяем что ключ валидный (перестановка от 1 до N)
        int keySize = static_cast<int>(result.key.size());
        std::vector<bool> used(static_cast<size_t>(keySize), false);
        
        for (int n : result.key) {
            if (n < 1 || n > keySize) {
                result.errorMessage = "Числа должны быть от 1 до " + std::to_string(keySize);
                result.key.clear();
                return result;
            }
            if (used[static_cast<size_t>(n - 1)]) {
                result.errorMessage = "Найдены повторяющиеся числа в ключе";
                result.key.clear();
                return result;
            }
            used[static_cast<size_t>(n - 1)] = true;
        }
        
        result.success = true;
        
    } catch (const std::exception& e) {
        result.errorMessage = std::string("Ошибка чтения файла: ") + e.what();
        result.key.clear();
    }
    
    return result;
}

// Загрузка размера магического квадрата из файла
int loadMagicSquareSizeFromFile(const std::string& filename) {
    std::string expandedPath = validatePath(filename);
    if (expandedPath.empty() || !fileExists(expandedPath)) {
        return -1;
    }
    
    try {
        std::ifstream file(expandedPath);
        if (!file) {
            return -1;
        }
        
        std::string content((std::istreambuf_iterator<char>(file)),
                            std::istreambuf_iterator<char>());
        file.close();
        
        // Ищем число от 3 до 10 в содержимом
        std::istringstream iss(content);
        std::string word;
        
        while (iss >> word) {
            if (isPositiveIntegerString(word)) {
                try {
                    int num = std::stoi(word);
                    if (num >= 3 && num <= 10) {
                        return num;
                    }
                } catch (const std::out_of_range&) {
                    // Число слишком большое, пропускаем
                    continue;
                }
            }
        }
        
    } catch (const std::exception&) {
        return -1;
    }
    
    return -1;
}
