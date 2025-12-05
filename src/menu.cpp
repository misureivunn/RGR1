#include "menu.h"
#include "ciphers.h"
#include "file_handler.h"
#include "utils.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <limits>
#include <cstring>
#include <algorithm>
#include <set>
#include <random>
#include <ctime>
#include <utility>

// Главное меню
void runMenu() {
    while (true) {
        std::cout << "\n~~~~~Encryption Algorithm RGR~~~~~\n"
                  << "1. Зашифровать текст\n"
                  << "2. Расшифровать текст\n"
                  << "3. Зашифровать файл\n"
                  << "4. Расшифровать файл\n"
                  << "5. Генератор ключей\n"
                  << "6. Информация о зашифрованном файле\n"
                  << "7. Справка\n"
                  << "8. Выход\n"
                  << "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"
                  << "Выберите пункт меню: ";
        
        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            printError("Неверный ввод. Введите число от 1 до 8.");
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        
        try {
            switch (choice) {
                case 1:
                    encryptTextMenu();
                    break;
                case 2:
                    decryptTextMenu();
                    break;
                case 3:
                    encryptFileMenu();
                    break;
                case 4:
                    decryptFileMenu();
                    break;
                case 5:
                    keyGeneratorMenu();
                    break;
                case 6:
                    fileInfoMenu();
                    break;
                case 7:
                    showHelp();
                    break;
                case 8:
                    std::cout << "До свидания!\n";
                    return;
                default:
                    printError("Неверный выбор. Введите число от 1 до 8.");
            }
        } catch (const std::exception& e) {
            printError(std::string("Произошла ошибка: ") + e.what());
        }
    }
}

// Выбор алгоритма
int selectAlgorithm() {
    std::cout << "\nВыберите алгоритм шифрования:\n"
              << "1. Атбаш (ключ не требуется)\n"
              << "2. Двойная табличная перестановка (2 ключа)\n"
              << "3. Магический квадрат (размер 3-10)\n"
              << ">> ";
    
    int algo;
    if (!(std::cin >> algo) || algo < 1 || algo > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return -1;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return algo;
}

// Ввод ключа с полной валидацией
std::vector<int> inputKey(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string line;
        std::getline(std::cin, line);
        
        // Проверка 1: ключ не может быть пустым
        if (trim(line).empty()) {
            printError("Ключ не может быть пустым. Повторите ввод.");
            continue;
        }
        
        std::vector<int> key;
        std::istringstream iss(line);
        int num;
        bool hasInvalid = false;
        
        while (iss >> num) {
            key.push_back(num);
        }
        
        if (key.empty()) {
            printError("Ключ должен содержать числа. Повторите ввод.");
            continue;
        }
        
        int keySize = static_cast<int>(key.size());
        
        // Проверка 2: все числа должны быть в диапазоне от 1 до размера ключа
        for (int n : key) {
            if (n < 1 || n > keySize) {
                printError("Все числа должны быть в диапазоне от 1 до " + 
                          std::to_string(keySize) + ". Повторите ввод.");
                hasInvalid = true;
                break;
            }
        }
        if (hasInvalid) continue;
        
        // Проверка 3: все числа должны быть уникальны (нет повторений)
        std::set<int> uniqueNums(key.begin(), key.end());
        if (uniqueNums.size() != key.size()) {
            printError("Все числа должны быть уникальными (без повторений). Повторите ввод.");
            continue;
        }
        
        // Вывод подтверждения
        std::cout << "Ключ принят: ";
        for (size_t i = 0; i < key.size(); i++) {
            std::cout << key[i];
            if (i < key.size() - 1) std::cout << " ";
        }
        std::cout << "\n";
        
        return key;
    }
}

// ========== Новые функции выбора источников ==========

// Выбор источника текста
std::pair<std::string, bool> selectTextSource() {
    while (true) {
        std::cout << "\n~~~~~Выбор источника текста~~~~~\n";
        std::cout << "1. Ввести в терминал (одна строка)\n";
        std::cout << "2. Открыть редактор (многострочный ввод)\n";
        std::cout << ">> ";
        
        int choice;
        if (!(std::cin >> choice) || choice < 1 || choice > 2) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            printError("Неверный выбор. Введите число от 1 до 2.");
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        
        std::string text;
        
        if (choice == 1) {
            // Ввод в терминал
            while (true) {
                std::cout << "Введите текст: ";
                std::getline(std::cin, text);
                
                if (text.empty()) {
                    printError("Текст не может быть пустым. Повторите ввод.");
                    continue;
                }
                break;
            }
            return std::make_pair(text, true);
            
        } else if (choice == 2) {
            // Редактор
            int lineCount;
            text = textEditor(lineCount);
            
            if (text.empty()) {
                printError("Текст не может быть пустым.");
                return std::make_pair("", false);
            }
            
            return std::make_pair(text, true);
        }
    }
}

// Выбор источника файла
std::pair<std::string, bool> selectFileSource() {
    while (true) {
        std::cout << "\n~~~~~Выбор источника файла~~~~~\n";
        std::cout << "1. Выбрать существующий файл\n";
        std::cout << "2. Создать новый файл в приложении (через редактор)\n";
        std::cout << ">> ";
        
        int choice;
        if (!(std::cin >> choice) || choice < 1 || choice > 2) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            printError("Неверный выбор. Введите число от 1 до 2.");
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        
        if (choice == 1) {
            // Существующий файл
            std::string filename;
            std::string expandedPath;
            
            while (true) {
                std::cout << "Введите путь к файлу: ";
                std::getline(std::cin, filename);
                
                if (filename.empty()) {
                    printError("Путь не может быть пустым. Повторите ввод.");
                    continue;
                }
                
                expandedPath = validatePath(filename);
                if (expandedPath.empty()) {
                    printError("Недопустимый путь. Повторите ввод.");
                    continue;
                }
                
                if (!fileExists(expandedPath)) {
                    printError("Файл не найден. Повторите ввод.");
                    continue;
                }
                
                break;
            }
            
            return std::make_pair(expandedPath, true);
            
        } else if (choice == 2) {
            // Создать в редакторе
            int lineCount;
            std::string content = textEditor(lineCount);
            
            if (content.empty()) {
                printError("Содержимое файла не может быть пустым.");
                return std::make_pair("", false);
            }
            
            // Сохраняем во временный файл
            std::string tempFilename = "/tmp/encryption_app_temp_" + std::to_string(std::time(nullptr)) + ".txt";
            
            if (writeFileContent(tempFilename, content)) {
                printSuccess("Файл создан: " + tempFilename);
                return std::make_pair(tempFilename, true);
            } else {
                printError("Ошибка при создании временного файла");
                return std::make_pair("", false);
            }
        }
    }
}

// Выбор источника ключа
std::pair<std::vector<int>, bool> selectKeySource(const std::string& keyName) {
    while (true) {
        std::cout << "\n~~~~~Выбор источника ключа (" << keyName << ")~~~~~\n";
        std::cout << "1. Загрузить ключ из файла\n";
        std::cout << "2. Ввести ключ вручную\n";
        std::cout << ">> ";
        
        int choice;
        if (!(std::cin >> choice) || choice < 1 || choice > 2) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            printError("Неверный выбор. Введите число от 1 до 2.");
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        
        if (choice == 1) {
            // Из файла
            std::string filename;
            while (true) {
                std::cout << "Введите путь к файлу с ключом: ";
                std::getline(std::cin, filename);
                
                if (filename.empty()) {
                    printError("Путь не может быть пустым. Повторите ввод.");
                    continue;
                }
                break;
            }
            
            KeyLoadResult result = loadKeyFromFile(filename);
            if (result.success) {
                std::cout << "Ключ загружен: ";
                for (size_t i = 0; i < result.key.size(); i++) {
                    std::cout << result.key[i];
                    if (i < result.key.size() - 1) std::cout << " ";
                }
                std::cout << "\n";
                return std::make_pair(result.key, true);
            } else {
                printError(result.errorMessage);
                // Попробовать снова
                continue;
            }
            
        } else if (choice == 2) {
            // Ввод вручную
            std::vector<int> key = inputKey("Введите " + keyName + " (числа через пробел): ");
            return std::make_pair(key, true);
        }
    }
}

// Выбор размера магического квадрата
int selectMagicSquareSize() {
    while (true) {
        std::cout << "\n~~~~~Выбор размера магического квадрата~~~~~\n";
        std::cout << "1. Загрузить размер из файла\n";
        std::cout << "2. Ввести размер вручную\n";
        std::cout << ">> ";
        
        int choice;
        if (!(std::cin >> choice) || choice < 1 || choice > 2) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            printError("Неверный выбор. Введите число от 1 до 2.");
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        
        if (choice == 1) {
            // Из файла
            std::string filename;
            while (true) {
                std::cout << "Введите путь к файлу с размером: ";
                std::getline(std::cin, filename);
                
                if (filename.empty()) {
                    printError("Путь не может быть пустым. Повторите ввод.");
                    continue;
                }
                break;
            }
            
            int size = loadMagicSquareSizeFromFile(filename);
            if (size >= 3 && size <= 10) {
                std::cout << "Размер загружен: " << size << "\n";
                return size;
            } else {
                printError("Не удалось загрузить размер (должен быть от 3 до 10)");
                continue;
            }
            
        } else if (choice == 2) {
            // Ввод вручную
            std::cout << "Введите размер магического квадрата (3-10): ";
            int size;
            if (!(std::cin >> size) || size < 3 || size > 10) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                printError("Размер должен быть от 3 до 10");
                continue;
            }
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return size;
        }
    }
}

// Шифрование текста
void encryptTextMenu() {
    std::cout << "\n~~~~~Шифрование текста~~~~~\n";
    
    int algo = selectAlgorithm();
    if (algo < 1) {
        printError("Неверный выбор алгоритма");
        waitForEnter();
        return;
    }
    
    std::vector<int> colKey, rowKey;
    int squareSize = 0;
    
    switch (algo) {
        case 2: {
            // Выбор источника ключей
            auto colResult = selectKeySource("ключ столбцов");
            if (!colResult.second) {
                waitForEnter();
                return;
            }
            colKey = colResult.first;
            
            auto rowResult = selectKeySource("ключ строк");
            if (!rowResult.second) {
                waitForEnter();
                return;
            }
            rowKey = rowResult.first;
            break;
        }
        case 3: {
            squareSize = selectMagicSquareSize();
            if (squareSize < 3 || squareSize > 10) {
                waitForEnter();
                return;
            }
            break;
        }
    }
    
    // Выбор источника текста
    auto textResult = selectTextSource();
    if (!textResult.second || textResult.first.empty()) {
        printError("Не удалось получить текст");
        waitForEnter();
        return;
    }
    std::string text = textResult.first;
    
    std::string result;
    switch (algo) {
        case 1:
            result = atbashEncrypt(text);
            break;
        case 2:
            result = doubleTabularEncrypt(text, colKey, rowKey);
            break;
        case 3:
            result = magicSquareEncrypt(text, squareSize);
            break;
    }
    
    // Меню вывода результата
    displayOutputOptions(result, "encrypted_text.txt");
    waitForEnter();
}

// Дешифрование текста
void decryptTextMenu() {
    std::cout << "\n~~~~~Расшифровка текста~~~~~\n";
    
    int algo = selectAlgorithm();
    if (algo < 1) {
        printError("Неверный выбор алгоритма");
        waitForEnter();
        return;
    }
    
    std::vector<int> colKey, rowKey;
    int squareSize = 0;
    
    switch (algo) {
        case 2: {
            // Выбор источника ключей
            auto colResult = selectKeySource("ключ столбцов");
            if (!colResult.second) {
                waitForEnter();
                return;
            }
            colKey = colResult.first;
            
            auto rowResult = selectKeySource("ключ строк");
            if (!rowResult.second) {
                waitForEnter();
                return;
            }
            rowKey = rowResult.first;
            break;
        }
        case 3: {
            squareSize = selectMagicSquareSize();
            if (squareSize < 3 || squareSize > 10) {
                waitForEnter();
                return;
            }
            break;
        }
    }
    
    // Выбор источника текста
    auto textResult = selectTextSource();
    if (!textResult.second || textResult.first.empty()) {
        printError("Не удалось получить текст");
        waitForEnter();
        return;
    }
    std::string text = textResult.first;
    
    std::string result;
    switch (algo) {
        case 1:
            result = atbashDecrypt(text);
            break;
        case 2:
            result = doubleTabularDecrypt(text, colKey, rowKey);
            break;
        case 3:
            result = magicSquareDecrypt(text, squareSize);
            break;
    }
    
    // Меню вывода результата
    displayOutputOptions(result, "decrypted_text.txt");
    waitForEnter();
}

// Шифрование файла
void encryptFileMenu() {
    std::cout << "\n~~~~~Шифрование файла~~~~~\n";
    
    int algo = selectAlgorithm();
    if (algo < 1) {
        printError("Неверный выбор алгоритма");
        waitForEnter();
        return;
    }
    
    std::vector<int> key1, key2;
    
    switch (algo) {
        case 2: {
            // Выбор источника ключей
            auto colResult = selectKeySource("ключ столбцов");
            if (!colResult.second) {
                waitForEnter();
                return;
            }
            key1 = colResult.first;
            
            auto rowResult = selectKeySource("ключ строк");
            if (!rowResult.second) {
                waitForEnter();
                return;
            }
            key2 = rowResult.first;
            break;
        }
        case 3: {
            int size = selectMagicSquareSize();
            if (size < 3 || size > 10) {
                waitForEnter();
                return;
            }
            key1.push_back(size);
            break;
        }
    }
    
    // Выбор источника файла
    auto fileResult = selectFileSource();
    if (!fileResult.second || fileResult.first.empty()) {
        printError("Не удалось получить файл");
        waitForEnter();
        return;
    }
    std::string expandedInputPath = fileResult.first;
    
    // Цикл переввода пути для сохранения
    std::string outputFile;
    std::string expandedOutputPath;
    while (true) {
        std::cout << "Введите путь для сохранения зашифрованного файла: ";
        std::getline(std::cin, outputFile);
        
        if (outputFile.empty()) {
            printError("Путь не может быть пустым. Повторите ввод.");
            continue;
        }
        
        expandedOutputPath = validatePath(outputFile);
        if (expandedOutputPath.empty()) {
            printError("Недопустимый путь для сохранения. Повторите ввод.");
            continue;
        }
        
        break;
    }
    
    bool success = encryptFile(expandedInputPath, expandedOutputPath, 
                               static_cast<EncryptionAlgorithm>(algo), key1, key2);
    
    if (success) {
        printSuccess("Файл успешно зашифрован: " + outputFile);
        
        // Показать превью результата
        std::cout << "\nПоказать превью зашифрованного файла?\n";
        std::cout << "1. Да (шестнадцатеричный формат)\n";
        std::cout << "2. Нет\n";
        std::cout << ">> ";
        
        int previewChoice;
        if (std::cin >> previewChoice && previewChoice == 1) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            try {
                std::string encryptedData = readFile(expandedOutputPath);
                showFilePreview(encryptedData, true);
            } catch (const std::exception& e) {
                printError(std::string("Ошибка чтения файла: ") + e.what());
            }
        } else {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    } else {
        printError("Ошибка при шифровании файла");
    }
    waitForEnter();
}

// Дешифрование файла
void decryptFileMenu() {
    std::cout << "\n~~~~~Расшифровка файла~~~~~\n";
    
    // Цикл переввода пути к зашифрованному файлу
    std::string inputFile;
    std::string expandedInputPath;
    while (true) {
        std::cout << "Введите путь к зашифрованному файлу: ";
        std::getline(std::cin, inputFile);
        
        if (inputFile.empty()) {
            printError("Путь не может быть пустым. Повторите ввод.");
            continue;
        }
        
        expandedInputPath = validatePath(inputFile);
        if (expandedInputPath.empty()) {
            printError("Недопустимый путь к файлу. Повторите ввод.");
            continue;
        }
        
        if (!fileExists(expandedInputPath)) {
            printError("Файл не найден. Повторите ввод.");
            continue;
        }
        
        break;
    }
    
    // Читаем заголовок для определения алгоритма
    std::ifstream file(expandedInputPath, std::ios::binary);
    if (!file) {
        printError("Не удалось открыть файл");
        waitForEnter();
        return;
    }
    
    FileHeader header;
    file.read(reinterpret_cast<char*>(&header), sizeof(header));
    file.close();
    
    if (std::memcmp(header.magic, "ENCR", 4) != 0) {
        printError("Файл не зашифрован или поврежден");
        waitForEnter();
        return;
    }
    
    std::vector<int> key1, key2;
    int algo = static_cast<int>(header.algorithm);
    
    std::cout << "Обнаружен алгоритм: ";
    switch (algo) {
        case 1:
            std::cout << "Атбаш\n";
            break;
        case 2: {
            std::cout << "Двойная табличная перестановка\n";
            // Выбор источника ключей
            auto colResult = selectKeySource("ключ столбцов");
            if (!colResult.second) {
                waitForEnter();
                return;
            }
            key1 = colResult.first;
            
            auto rowResult = selectKeySource("ключ строк");
            if (!rowResult.second) {
                waitForEnter();
                return;
            }
            key2 = rowResult.first;
            break;
        }
        case 3: {
            std::cout << "Магический квадрат\n";
            int size = selectMagicSquareSize();
            if (size < 3 || size > 10) {
                waitForEnter();
                return;
            }
            key1.push_back(size);
            break;
        }
        default:
            printError("Неизвестный алгоритм");
            waitForEnter();
            return;
    }
    
    // Цикл переввода пути для сохранения
    std::string outputFile;
    std::string expandedOutputPath;
    while (true) {
        std::cout << "Введите путь для сохранения расшифрованного файла: ";
        std::getline(std::cin, outputFile);
        
        if (outputFile.empty()) {
            printError("Путь не может быть пустым. Повторите ввод.");
            continue;
        }
        
        expandedOutputPath = validatePath(outputFile);
        if (expandedOutputPath.empty()) {
            printError("Недопустимый путь для сохранения. Повторите ввод.");
            continue;
        }
        
        break;
    }
    
    bool success = decryptFile(expandedInputPath, expandedOutputPath, key1, key2);
    
    if (success) {
        printSuccess("Файл успешно расшифрован: " + outputFile);
        
        // Показать превью результата
        std::cout << "\nПоказать превью расшифрованного файла?\n";
        std::cout << "1. Да (текстовый формат)\n";
        std::cout << "2. Да (шестнадцатеричный формат)\n";
        std::cout << "3. Нет\n";
        std::cout << ">> ";
        
        int previewChoice;
        if (std::cin >> previewChoice && (previewChoice == 1 || previewChoice == 2)) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            try {
                std::string decryptedData = readFile(expandedOutputPath);
                showFilePreview(decryptedData, previewChoice == 2);
            } catch (const std::exception& e) {
                printError(std::string("Ошибка чтения файла: ") + e.what());
            }
        } else {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    } else {
        printError("Ошибка при расшифровке файла");
    }
    waitForEnter();
}

// Генератор ключей
void keyGeneratorMenu() {
    std::cout << "\n~~~~~Генератор ключей~~~~~\n"
              << "1. Сгенерировать ключи для двойной табличной перестановки\n"
              << "2. Сгенерировать и показать магический квадрат\n"
              << ">> ";
    
    int choice;
    if (!(std::cin >> choice) || choice < 1 || choice > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        printError("Неверный выбор");
        waitForEnter();
        return;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    
    if (choice == 1) {
        // Генерация ключей для двойной табличной перестановки
        std::cout << "Введите размер ключа столбцов: ";
        int colSize;
        if (!(std::cin >> colSize) || colSize < 2 || colSize > 20) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            printError("Размер должен быть от 2 до 20");
            waitForEnter();
            return;
        }
        
        std::cout << "Введите размер ключа строк: ";
        int rowSize;
        if (!(std::cin >> rowSize) || rowSize < 2 || rowSize > 20) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            printError("Размер должен быть от 2 до 20");
            waitForEnter();
            return;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        
        // Генерируем случайные перестановки
        std::vector<int> colKey(colSize), rowKey(rowSize);
        for (int i = 0; i < colSize; i++) colKey[i] = i + 1;
        for (int i = 0; i < rowSize; i++) rowKey[i] = i + 1;
        
        // Перемешиваем с использованием std::shuffle
        std::random_device rd;
        std::mt19937 g(rd());
        std::shuffle(colKey.begin(), colKey.end(), g);
        std::shuffle(rowKey.begin(), rowKey.end(), g);
        
        std::cout << "\n--- Сгенерированные ключи ---\n";
        std::cout << "Ключ столбцов: ";
        for (int n : colKey) std::cout << n << " ";
        std::cout << "\nКлюч строк: ";
        for (int n : rowKey) std::cout << n << " ";
        std::cout << "\n";
        
        // Опция сохранения в файл
        std::cout << "\nСохранить ключи в файл? (y/n): ";
        char saveChoice;
        std::cin >> saveChoice;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        
        if (saveChoice == 'y' || saveChoice == 'Y') {
            std::string filename;
            std::string expandedPath;
            while (true) {
                std::cout << "Введите имя файла для сохранения: ";
                std::getline(std::cin, filename);
                
                if (filename.empty()) {
                    printError("Имя файла не может быть пустым. Повторите ввод.");
                    continue;
                }
                
                expandedPath = validatePath(filename);
                if (expandedPath.empty()) {
                    printError("Недопустимый путь. Повторите ввод.");
                    continue;
                }
                break;
            }
            
            std::ostringstream content;
            content << "~~~~~Ключи для двойной табличной перестановки~~~~~\n\n";
            content << "Ключ столбцов (" << colSize << " элементов):\n";
            for (int n : colKey) content << n << " ";
            content << "\n\nКлюч строк (" << rowSize << " элементов):\n";
            for (int n : rowKey) content << n << " ";
            content << "\n";
            
            if (writeFileContent(expandedPath, content.str())) {
                printSuccess("Ключи сохранены в файл: " + filename);
            } else {
                printError("Ошибка при сохранении файла");
            }
        }
        
    } else {
        // Генерация магического квадрата
        std::cout << "Введите размер магического квадрата (3-10): ";
        int size;
        if (!(std::cin >> size) || size < 3 || size > 10) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            printError("Размер должен быть от 3 до 10");
            waitForEnter();
            return;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        
        auto square = generateMagicSquare(size);
        
        std::cout << "\n~~~~~Магический квадрат " << size << "x" << size << " ~~~~~\n";
        for (int i = 0; i < size; i++) {
            for (int j = 0; j < size; j++) {
                std::cout.width(4);
                std::cout << square[i][j];
            }
            std::cout << "\n";
        }
        
        // Вычисляем магическую константу
        int magicConst = size * (size * size + 1) / 2;
        std::cout << "Магическая константа: " << magicConst << "\n";
        
        // Опция сохранения в файл
        std::cout << "\nСохранить квадрат в файл? (y/n): ";
        char saveChoice;
        std::cin >> saveChoice;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        
        if (saveChoice == 'y' || saveChoice == 'Y') {
            std::string filename;
            std::string expandedPath;
            while (true) {
                std::cout << "Введите имя файла для сохранения: ";
                std::getline(std::cin, filename);
                
                if (filename.empty()) {
                    printError("Имя файла не может быть пустым. Повторите ввод.");
                    continue;
                }
                
                expandedPath = validatePath(filename);
                if (expandedPath.empty()) {
                    printError("Недопустимый путь. Повторите ввод.");
                    continue;
                }
                break;
            }
            
            std::ostringstream content;
            content << "~~~~~Магический квадрат " << size << "x" << size << " ~~~~~\n\n";
            for (int i = 0; i < size; i++) {
                for (int j = 0; j < size; j++) {
                    content.width(4);
                    content << square[i][j];
                }
                content << "\n";
            }
            content << "\nМагическая константа: " << magicConst << "\n";
            content << "\nДля использования в шифровании укажите размер: " << size << "\n";
            
            if (writeFileContent(expandedPath, content.str())) {
                printSuccess("Магический квадрат сохранен в файл: " + filename);
            } else {
                printError("Ошибка при сохранении файла");
            }
        }
    }
    
    waitForEnter();
}

// Информация о зашифрованном файле
void fileInfoMenu() {
    std::cout << "\n~~~~~Информация о зашифрованном файле ~~~~~\n";
    
    // Цикл переввода пути
    std::string inputFile;
    std::string expandedPath;
    while (true) {
        std::cout << "Введите путь к зашифрованному файлу: ";
        std::getline(std::cin, inputFile);
        
        if (inputFile.empty()) {
            printError("Путь не может быть пустым. Повторите ввод.");
            continue;
        }
        
        expandedPath = validatePath(inputFile);
        if (expandedPath.empty()) {
            printError("Недопустимый путь к файлу. Повторите ввод.");
            continue;
        }
        
        if (!fileExists(expandedPath)) {
            printError("Файл не найден. Повторите ввод.");
            continue;
        }
        
        break;
    }
    
    // Читаем заголовок файла
    std::ifstream file(expandedPath, std::ios::binary);
    if (!file) {
        printError("Не удалось открыть файл");
        waitForEnter();
        return;
    }
    
    // Получаем размер файла
    file.seekg(0, std::ios::end);
    std::streamsize fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    
    FileHeader header;
    file.read(reinterpret_cast<char*>(&header), sizeof(header));
    file.close();
    
    std::cout << "\n~~~~~Информация о файле ~~~~~\n";
    std::cout << "Путь: " << inputFile << "\n";
    std::cout << "Размер: " << fileSize << " байт\n";
    
    if (std::memcmp(header.magic, "ENCR", 4) != 0) {
        std::cout << "Статус: Файл НЕ зашифрован этим приложением\n";
        std::cout << "        (отсутствует сигнатура ENCR)\n";
    } else {
        std::cout << "Статус: Зашифрован\n";
        std::cout << "Сигнатура: ENCR\n";
        
        std::cout << "Алгоритм: ";
        switch (header.algorithm) {
            case 1:
                std::cout << "Атбаш (1)\n";
                break;
            case 2:
                std::cout << "Двойная табличная перестановка (2)\n";
                std::cout << "Размер ключа столбцов: " << static_cast<int>(header.keySize1) << "\n";
                std::cout << "Размер ключа строк: " << static_cast<int>(header.keySize2) << "\n";
                break;
            case 3:
                std::cout << "Магический квадрат (3)\n";
                if (header.keySize1 > 0) {
                    std::cout << "Размер квадрата: " << static_cast<int>(header.keySize1) << "x" 
                              << static_cast<int>(header.keySize1) << "\n";
                }
                break;
            default:
                std::cout << "Неизвестный (" << static_cast<int>(header.algorithm) << ")\n";
        }
        
        std::cout << "Размер данных (без заголовка): " << (fileSize - sizeof(FileHeader)) << " байт\n";
    }
    
    waitForEnter();
}

// Справка
void showHelp() {
    std::cout << R"(
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
                         ENCRYPTION ALGORITHM RGR
                              Справка
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~


ОПИСАНИЕ:
  Приложение для шифрования и дешифрования текста и файлов с использованием
  различных алгоритмов шифрования. Поддерживает работу с текстовыми и
  бинарными файлами (изображения, видео, архивы).

АЛГОРИТМЫ ШИФРОВАНИЯ:

  1. АТБАШ
     Древний метод шифрования, основанный на замене букв алфавита в обратном
     порядке (А->Я, Б->Ю, и т.д.). Ключ не требуется.
     Поддерживает: русский алфавит, латинский алфавит
     
  2. ДВОЙНАЯ ТАБЛИЧНАЯ ПЕРЕСТАНОВКА
     Текст записывается в таблицу, затем выполняется перестановка столбцов
     и строк согласно двум ключам.
     Формат ключей: числа через пробел, образующие перестановку (1 2 3...)
     Пример: "3 1 2" - переставить 1-й элемент на 3-е место, 2-й на 1-е, 3-й на 2-е
     
  3. МАГИЧЕСКИЙ КВАДРАТ
     Текст шифруется с использованием магического квадрата заданного размера.
     Магический квадрат - таблица, где сумма чисел в каждой строке, столбце
     и диагонали одинакова.
     Ключ: размер квадрата (от 3 до 10)

РАБОТА С ФАЙЛАМИ:
  - Поддерживаются текстовые и бинарные файлы
  - Автоматическое определение алгоритма при дешифровании (через заголовок)
  - Защита от Path Traversal атак
  - Автоматическое создание директорий
  - Поддержка UTF-8 и русского языка
  - Поддержка ~ в путях к файлам

МЕНЮ ПРИЛОЖЕНИЯ:
  1. Зашифровать текст   - шифрование введенного текста
  2. Расшифровать текст  - расшифровка введенного текста
  3. Зашифровать файл    - шифрование файла с сохранением в новый файл
  4. Расшифровать файл   - расшифровка файла с сохранением в новый файл
  5. Генератор ключей    - генерация случайных ключей с опцией сохранения
  6. Информация о файле  - просмотр информации о зашифрованном файле
  7. Справка             - эта справка
  8. Выход               - завершение работы программы

ГЕНЕРАТОР КЛЮЧЕЙ:
  - Генерация случайных ключей для двойной табличной перестановки
  - Генерация и отображение магического квадрата любого размера
  - Сохранение ключей и квадратов в файл

ПРИМЕРЫ КЛЮЧЕЙ:
  Двойная перестановка:
    Ключ столбцов: 3 1 2
    Ключ строк: 2 1
    
  Магический квадрат:
    Размер: 5

================================================================================
)" << std::endl;
    waitForEnter();
}
