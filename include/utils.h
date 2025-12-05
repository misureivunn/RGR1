#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>

// Структура для результата загрузки ключа из файла
struct KeyLoadResult {
    bool success;
    std::vector<int> key;
    std::string errorMessage;
};

// Валидация ввода
bool isValidInteger(const std::string& str);
bool isValidKey(const std::string& keyStr, int expectedSize = -1);

// UTF-8 утилиты
size_t utf8Length(const std::string& str);
std::string utf8Substring(const std::string& str, size_t start, size_t len);
bool isUtf8Continuation(unsigned char c);
size_t getUtf8CharLength(unsigned char firstByte);

// Вывод сообщений
void printSuccess(const std::string& message);
void printError(const std::string& message);
void printInfo(const std::string& message);

// Очистка строки от пробелов
std::string trim(const std::string& str);

// Преобразование в нижний регистр
std::string toLower(const std::string& str);

// Работа с путями
std::string expandHomePath(const std::string& path);
std::string getWorkingDirectory();
bool isPathSafe(const std::string& path);
std::string validatePath(const std::string& path);

// Пауза для вывода
void waitForEnter(const std::string& message = "Нажмите Enter для возврата в главное меню...");

// ========== Новые функции для работы с данными ==========

// Текстовый редактор с многострочным вводом
// Завершение редактирования командой ". save"
// Возвращает введённый текст и количество строк
std::string textEditor(int& lineCount);

// Преобразование данных в шестнадцатеричный формат
// Группировка по 16 байт в строке
std::string toHexString(const std::string& data, size_t maxBytes = 256);

// Показ превью файла
// showHex = true для шифрованных файлов (первые 256 байт в hex)
// showHex = false для текстовых файлов (первые 100 строк)
void showFilePreview(const std::string& data, bool showHex = false);

// Меню вывода результата
// Возвращает: 1 = показать на экране, 2 = сохранить в файл,
// 3 = показать и сохранить, 4 = отмена
int displayOutputOptions(const std::string& result, const std::string& defaultFilename = "output.txt");

// Загрузка ключа из файла
// Парсит файлы с ключами в формате "числа через пробел"
KeyLoadResult loadKeyFromFile(const std::string& filename);

// Загрузка размера магического квадрата из файла
// Возвращает размер (3-10) или -1 при ошибке
int loadMagicSquareSizeFromFile(const std::string& filename);

#endif // UTILS_H
