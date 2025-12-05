#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <string>
#include <vector>
#include <cstdint>

// Перечисление алгоритмов шифрования
enum class EncryptionAlgorithm {
    ATBASH = 1,
    DOUBLE_TABULAR = 2,
    MAGIC_SQUARE = 3
};

// Заголовок зашифрованного файла для автоопределения алгоритма
struct FileHeader {
    char magic[4] = {'E', 'N', 'C', 'R'};  // Магическая сигнатура
    uint8_t algorithm;                       // Алгоритм шифрования
    uint8_t keySize1;                        // Размер первого ключа
    uint8_t keySize2;                        // Размер второго ключа (для двойной перестановки)
    uint8_t reserved;                        // Зарезервировано
};

// Чтение файла (текстовый или бинарный)
std::string readFile(const std::string& filename);

// Запись файла (текстовый или бинарный)
bool writeFile(const std::string& filename, const std::string& data);

// Чтение бинарного файла
std::vector<unsigned char> readBinaryFile(const std::string& filename);

// Запись бинарного файла
bool writeBinaryFile(const std::string& filename, const std::vector<unsigned char>& data);

// Шифрование файла с записью заголовка
bool encryptFile(const std::string& inputFile, 
                 const std::string& outputFile,
                 EncryptionAlgorithm algorithm,
                 const std::vector<int>& key1,
                 const std::vector<int>& key2 = {});

// Дешифрование файла с автоопределением алгоритма
bool decryptFile(const std::string& inputFile, 
                 const std::string& outputFile,
                 const std::vector<int>& key1 = {},
                 const std::vector<int>& key2 = {});

// Валидация пути (защита от Path Traversal)
bool isValidPath(const std::string& path);

// Создание директории (если не существует)
bool createDirectory(const std::string& path);

// Получение директории из пути к файлу
std::string getDirectory(const std::string& filepath);

// Проверка существования файла
bool fileExists(const std::string& filename);

// Запись текстового содержимого в файл (для сохранения ключей)
bool writeFileContent(const std::string& filename, const std::string& content);

#endif // FILE_HANDLER_H
