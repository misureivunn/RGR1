#include "file_handler.h"
#include "ciphers.h"
#include <fstream>
#include <iostream>
#include <cstring>
#include <sys/stat.h>
#include <algorithm>

#ifdef _WIN32
#include <direct.h>
#define mkdir(path, mode) _mkdir(path)
#endif

// Чтение текстового файла
std::string readFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Не удалось открыть файл: " + filename);
    }
    
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    file.close();
    return content;
}

// Запись текстового файла
bool writeFile(const std::string& filename, const std::string& data) {
    // Создаем директорию если нужно
    std::string dir = getDirectory(filename);
    if (!dir.empty() && !createDirectory(dir)) {
        return false;
    }
    
    std::ofstream file(filename, std::ios::binary);
    if (!file) {
        return false;
    }
    
    file.write(data.c_str(), static_cast<std::streamsize>(data.size()));
    file.close();
    return true;
}

// Чтение бинарного файла
std::vector<unsigned char> readBinaryFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Не удалось открыть файл: " + filename);
    }
    
    file.seekg(0, std::ios::end);
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    std::vector<unsigned char> data(static_cast<size_t>(size));
    file.read(reinterpret_cast<char*>(data.data()), size);
    file.close();
    
    return data;
}

// Запись бинарного файла
bool writeBinaryFile(const std::string& filename, const std::vector<unsigned char>& data) {
    std::string dir = getDirectory(filename);
    if (!dir.empty() && !createDirectory(dir)) {
        return false;
    }
    
    std::ofstream file(filename, std::ios::binary);
    if (!file) {
        return false;
    }
    
    file.write(reinterpret_cast<const char*>(data.data()), 
               static_cast<std::streamsize>(data.size()));
    file.close();
    return true;
}

// Шифрование файла
bool encryptFile(const std::string& inputFile,
                 const std::string& outputFile,
                 EncryptionAlgorithm algorithm,
                 const std::vector<int>& key1,
                 const std::vector<int>& key2) {
    try {
        if (!isValidPath(inputFile) || !isValidPath(outputFile)) {
            std::cerr << "Ошибка: Недопустимый путь к файлу" << std::endl;
            return false;
        }
        
        // Чтение исходного файла
        std::vector<unsigned char> data = readBinaryFile(inputFile);
        std::string content(data.begin(), data.end());
        
        // Шифрование
        std::string encrypted;
        switch (algorithm) {
            case EncryptionAlgorithm::ATBASH:
                encrypted = atbashEncrypt(content);
                break;
            case EncryptionAlgorithm::DOUBLE_TABULAR:
                encrypted = doubleTabularEncrypt(content, key1, key2);
                break;
            case EncryptionAlgorithm::MAGIC_SQUARE: {
                int squareSize = 3;  // Default size
                if (!key1.empty()) {
                    squareSize = key1[0];
                }
                encrypted = magicSquareEncrypt(content, squareSize);
                break;
            }
            default:
                return false;
        }
        
        // Создание заголовка
        FileHeader header;
        header.algorithm = static_cast<uint8_t>(algorithm);
        header.keySize1 = static_cast<uint8_t>(key1.size());
        header.keySize2 = static_cast<uint8_t>(key2.size());
        
        // Запись зашифрованного файла с заголовком
        std::string dir = getDirectory(outputFile);
        if (!dir.empty() && !createDirectory(dir)) {
            return false;
        }
        
        std::ofstream outFile(outputFile, std::ios::binary);
        if (!outFile) {
            return false;
        }
        
        outFile.write(reinterpret_cast<const char*>(&header), sizeof(header));
        outFile.write(encrypted.c_str(), static_cast<std::streamsize>(encrypted.size()));
        outFile.close();
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Ошибка шифрования: " << e.what() << std::endl;
        return false;
    }
}

// Дешифрование файла
bool decryptFile(const std::string& inputFile,
                 const std::string& outputFile,
                 const std::vector<int>& key1,
                 const std::vector<int>& key2) {
    try {
        if (!isValidPath(inputFile) || !isValidPath(outputFile)) {
            std::cerr << "Ошибка: Недопустимый путь к файлу" << std::endl;
            return false;
        }
        
        std::ifstream inFile(inputFile, std::ios::binary);
        if (!inFile) {
            std::cerr << "Ошибка: Не удалось открыть файл" << std::endl;
            return false;
        }
        
        // Чтение заголовка
        FileHeader header;
        inFile.read(reinterpret_cast<char*>(&header), sizeof(header));
        
        // Проверка магической сигнатуры
        if (std::memcmp(header.magic, "ENCR", 4) != 0) {
            std::cerr << "Ошибка: Файл не зашифрован или поврежден" << std::endl;
            return false;
        }
        
        // Чтение данных
        std::string content((std::istreambuf_iterator<char>(inFile)),
                            std::istreambuf_iterator<char>());
        inFile.close();
        
        // Дешифрование
        std::string decrypted;
        EncryptionAlgorithm algorithm = static_cast<EncryptionAlgorithm>(header.algorithm);
        
        switch (algorithm) {
            case EncryptionAlgorithm::ATBASH:
                decrypted = atbashDecrypt(content);
                break;
            case EncryptionAlgorithm::DOUBLE_TABULAR:
                decrypted = doubleTabularDecrypt(content, key1, key2);
                break;
            case EncryptionAlgorithm::MAGIC_SQUARE: {
                int squareSize = 3;  // Default size
                if (!key1.empty()) {
                    squareSize = key1[0];
                }
                decrypted = magicSquareDecrypt(content, squareSize);
                break;
            }
            default:
                std::cerr << "Ошибка: Неизвестный алгоритм" << std::endl;
                return false;
        }
        
        // Запись расшифрованного файла
        return writeFile(outputFile, decrypted);
    } catch (const std::exception& e) {
        std::cerr << "Ошибка дешифрования: " << e.what() << std::endl;
        return false;
    }
}

// Валидация пути
bool isValidPath(const std::string& path) {
    if (path.empty()) return false;
    
    // Проверка на Path Traversal
    if (path.find("..") != std::string::npos) {
        return false;
    }
    
    // Проверка на null-байт
    if (path.find('\0') != std::string::npos) {
        return false;
    }
    
    return true;
}

// Создание директории
bool createDirectory(const std::string& path) {
    if (path.empty()) return true;
    
    std::string currentPath;
    for (size_t i = 0; i < path.size(); i++) {
        currentPath += path[i];
        if (path[i] == '/' || path[i] == '\\' || i == path.size() - 1) {
            struct stat st;
            if (stat(currentPath.c_str(), &st) != 0) {
#ifdef _WIN32
                mkdir(currentPath.c_str());
#else
                mkdir(currentPath.c_str(), 0755);
#endif
            }
        }
    }
    return true;
}

// Получение директории из пути
std::string getDirectory(const std::string& filepath) {
    size_t pos = filepath.find_last_of("/\\");
    if (pos == std::string::npos) {
        return "";
    }
    return filepath.substr(0, pos);
}

// Проверка существования файла
bool fileExists(const std::string& filename) {
    struct stat st;
    return stat(filename.c_str(), &st) == 0;
}

// Запись текстового содержимого в файл (для сохранения ключей)
bool writeFileContent(const std::string& filename, const std::string& content) {
    std::string dir = getDirectory(filename);
    if (!dir.empty() && !createDirectory(dir)) {
        return false;
    }
    
    std::ofstream file(filename, std::ios::out);
    if (!file) {
        return false;
    }
    
    file << content;
    file.close();
    return file.good();
}
