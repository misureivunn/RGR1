#include "ciphers.h"
#include <algorithm>
#include <cstring>

// Проверка на русскую букву (UTF-8)
static bool isRussianChar(unsigned char byte1, unsigned char byte2) {
    if (byte1 == 0xD0) {
        return (byte2 >= 0x90 && byte2 <= 0xBF) || byte2 == 0x81;  // А-Я, а-п, Ё
    }
    if (byte1 == 0xD1) {
        return (byte2 >= 0x80 && byte2 <= 0x8F) || byte2 == 0x91;  // р-я, ё
    }
    return false;
}

// Получение индекса русской буквы в алфавите (0-32 для А-Я, 33-65 для а-я)
static int getRussianIndex(unsigned char byte1, unsigned char byte2) {
    if (byte1 == 0xD0) {
        if (byte2 == 0x81) return -1; // Ё (обрабатывается отдельно)
        if (byte2 >= 0x90 && byte2 <= 0xAF) return byte2 - 0x90;  // А-Я (0-31)
        if (byte2 >= 0xB0 && byte2 <= 0xBF) return 32 + (byte2 - 0xB0);  // а-п (32-47)
    }
    if (byte1 == 0xD1) {
        if (byte2 == 0x91) return -2; // ё (обрабатывается отдельно)
        if (byte2 >= 0x80 && byte2 <= 0x8F) return 48 + (byte2 - 0x80);  // р-я (48-63)
    }
    return -1;
}

// Преобразование индекса обратно в UTF-8
static void indexToRussian(int idx, unsigned char& byte1, unsigned char& byte2) {
    if (idx < 32) {
        // А-Я
        byte1 = 0xD0;
        byte2 = static_cast<unsigned char>(0x90 + idx);
    } else if (idx < 48) {
        // а-п
        byte1 = 0xD0;
        byte2 = static_cast<unsigned char>(0xB0 + (idx - 32));
    } else {
        // р-я
        byte1 = 0xD1;
        byte2 = static_cast<unsigned char>(0x80 + (idx - 48));
    }
}

// Атбаш шифрование
std::string atbashEncrypt(const std::string& text) {
    std::string result;
    for (size_t i = 0; i < text.size();) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        
        // Проверка на UTF-8 (русские буквы)
        if ((c & 0xE0) == 0xC0 && i + 1 < text.size()) {
            unsigned char byte1 = c;
            unsigned char byte2 = static_cast<unsigned char>(text[i + 1]);
            
            if (isRussianChar(byte1, byte2)) {
                // Атбаш для русского алфавита
                // Без Ё: А-Я (32 буквы, индексы 0-31), а-я (32 буквы, индексы 32-63)
                // Отображение: А<->Я, Б<->Ю, ..., а<->я, б<->ю, ...
                
                if (byte1 == 0xD0 && byte2 == 0x81) {
                    // Ё -> ё (или можно на Е)
                    byte1 = 0xD1;
                    byte2 = 0x91;
                } else if (byte1 == 0xD1 && byte2 == 0x91) {
                    // ё -> Ё
                    byte1 = 0xD0;
                    byte2 = 0x81;
                } else {
                    int idx = getRussianIndex(byte1, byte2);
                    if (idx >= 0 && idx < 32) {
                        // Заглавные: А(0)->Я(31), Б(1)->Ю(30), ...
                        int newIdx = 31 - idx;
                        indexToRussian(newIdx, byte1, byte2);
                    } else if (idx >= 32 && idx < 64) {
                        // Строчные: а(32)->я(63), б(33)->ю(62), ...
                        int newIdx = 32 + (63 - idx);
                        indexToRussian(newIdx, byte1, byte2);
                    }
                }
                result += static_cast<char>(byte1);
                result += static_cast<char>(byte2);
            } else {
                result += text[i];
                result += text[i + 1];
            }
            i += 2;
        }
        // Латинские буквы
        else if (std::isalpha(c)) {
            if (std::isupper(c)) {
                result += static_cast<char>('Z' - (c - 'A'));
            } else {
                result += static_cast<char>('z' - (c - 'a'));
            }
            i++;
        }
        // Остальные символы без изменений
        else {
            result += text[i];
            i++;
        }
    }
    return result;
}

// Атбаш дешифрование (симметричный алгоритм)
std::string atbashDecrypt(const std::string& text) {
    return atbashEncrypt(text);
}

// Вспомогательная функция: разбиение UTF-8 строки на символы
static std::vector<std::string> splitUtf8(const std::string& text) {
    std::vector<std::string> chars;
    for (size_t i = 0; i < text.size();) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        size_t len = 1;
        if ((c & 0x80) == 0) len = 1;
        else if ((c & 0xE0) == 0xC0) len = 2;
        else if ((c & 0xF0) == 0xE0) len = 3;
        else if ((c & 0xF8) == 0xF0) len = 4;
        
        if (i + len <= text.size()) {
            chars.push_back(text.substr(i, len));
        }
        i += len;
    }
    return chars;
}

// Двойная табличная перестановка - шифрование одного блока
static std::string encryptBlock(const std::vector<std::string>& block,
                                 const std::vector<int>& colKey,
                                 const std::vector<int>& rowKey) {
    size_t cols = colKey.size();
    size_t rows = rowKey.size();
    
    // Создаем таблицу
    std::vector<std::vector<std::string>> table(rows, std::vector<std::string>(cols));
    size_t idx = 0;
    for (size_t i = 0; i < rows; i++) {
        for (size_t j = 0; j < cols; j++) {
            table[i][j] = block[idx++];
        }
    }
    
    // Перестановка столбцов (выбираем по ключу)
    std::vector<std::vector<std::string>> afterColSwap(rows, std::vector<std::string>(cols));
    for (size_t i = 0; i < rows; i++) {
        for (size_t j = 0; j < cols; j++) {
            size_t srcCol = static_cast<size_t>(colKey[j] - 1);
            afterColSwap[i][j] = table[i][srcCol];
        }
    }
    
    // Перестановка строк (выбираем по ключу)
    std::vector<std::vector<std::string>> afterRowSwap(rows, std::vector<std::string>(cols));
    for (size_t i = 0; i < rows; i++) {
        size_t srcRow = static_cast<size_t>(rowKey[i] - 1);
        afterRowSwap[i] = afterColSwap[srcRow];
    }
    
    // Читаем по столбцам
    std::string result;
    for (size_t j = 0; j < cols; j++) {
        for (size_t i = 0; i < rows; i++) {
            result += afterRowSwap[i][j];
        }
    }
    
    return result;
}

// Двойная табличная перестановка - дешифрование одного блока
static std::string decryptBlock(const std::vector<std::string>& block,
                                 const std::vector<int>& colKey,
                                 const std::vector<int>& rowKey) {
    size_t cols = colKey.size();
    size_t rows = rowKey.size();
    
    // Создаем таблицу, заполняя по столбцам
    std::vector<std::vector<std::string>> table(rows, std::vector<std::string>(cols));
    size_t idx = 0;
    for (size_t j = 0; j < cols; j++) {
        for (size_t i = 0; i < rows; i++) {
            table[i][j] = block[idx++];
        }
    }
    
    // Обратная перестановка строк
    std::vector<std::vector<std::string>> afterRowSwap(rows, std::vector<std::string>(cols));
    for (size_t i = 0; i < rows; i++) {
        size_t destRow = static_cast<size_t>(rowKey[i] - 1);
        afterRowSwap[destRow] = table[i];
    }
    
    // Обратная перестановка столбцов
    std::vector<std::vector<std::string>> afterColSwap(rows, std::vector<std::string>(cols));
    for (size_t i = 0; i < rows; i++) {
        for (size_t j = 0; j < cols; j++) {
            size_t destCol = static_cast<size_t>(colKey[j] - 1);
            afterColSwap[i][destCol] = afterRowSwap[i][j];
        }
    }
    
    // Читаем по строкам
    std::string result;
    for (size_t i = 0; i < rows; i++) {
        for (size_t j = 0; j < cols; j++) {
            result += afterColSwap[i][j];
        }
    }
    
    return result;
}

// Двойная табличная перестановка - шифрование
std::string doubleTabularEncrypt(const std::string& text,
                                  const std::vector<int>& colKey,
                                  const std::vector<int>& rowKey) {
    if (colKey.empty() || rowKey.empty()) return text;
    
    std::vector<std::string> chars = splitUtf8(text);
    size_t cols = colKey.size();
    size_t rows = rowKey.size();
    size_t blockSize = cols * rows;
    
    // Дополняем пробелами до кратного размера блока
    while (chars.size() % blockSize != 0) {
        chars.push_back(" ");
    }
    
    std::string result;
    for (size_t blockStart = 0; blockStart < chars.size(); blockStart += blockSize) {
        std::vector<std::string> block(chars.begin() + static_cast<long>(blockStart),
                                        chars.begin() + static_cast<long>(blockStart + blockSize));
        result += encryptBlock(block, colKey, rowKey);
    }
    
    return result;
}

// Двойная табличная перестановка - дешифрование
std::string doubleTabularDecrypt(const std::string& text,
                                  const std::vector<int>& colKey,
                                  const std::vector<int>& rowKey) {
    if (colKey.empty() || rowKey.empty()) return text;
    
    std::vector<std::string> chars = splitUtf8(text);
    size_t cols = colKey.size();
    size_t rows = rowKey.size();
    size_t blockSize = cols * rows;
    
    std::string result;
    for (size_t blockStart = 0; blockStart < chars.size(); blockStart += blockSize) {
        size_t actualBlockSize = std::min(blockSize, chars.size() - blockStart);
        std::vector<std::string> block(chars.begin() + static_cast<long>(blockStart),
                                        chars.begin() + static_cast<long>(blockStart + actualBlockSize));
        // Pad if needed
        while (block.size() < blockSize) {
            block.push_back(" ");
        }
        result += decryptBlock(block, colKey, rowKey);
    }
    
    // Убираем trailing пробелы
    while (!result.empty() && result.back() == ' ') {
        result.pop_back();
    }
    
    return result;
}

// Генерация магического квадрата (метод сиамский/de la Loubère для нечетных)
std::vector<std::vector<int>> generateMagicSquare(int n) {
    std::vector<std::vector<int>> square(n, std::vector<int>(n, 0));
    
    if (n % 2 == 1) {
        // Сиамский метод для нечетных размеров
        int row = 0;
        int col = n / 2;
        
        for (int num = 1; num <= n * n; num++) {
            square[row][col] = num;
            int newRow = (row - 1 + n) % n;
            int newCol = (col + 1) % n;
            
            if (square[newRow][newCol] != 0) {
                row = (row + 1) % n;
            } else {
                row = newRow;
                col = newCol;
            }
        }
    } else if (n % 4 == 0) {
        // Метод для размеров, кратных 4
        int num = 1;
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                square[i][j] = num++;
            }
        }
        
        // Меняем элементы на диагоналях
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                if ((i % 4 == j % 4) || ((i % 4) + (j % 4) == 3)) {
                    square[i][j] = n * n + 1 - square[i][j];
                }
            }
        }
    } else {
        // Метод LUX для размеров 4k+2 (6, 10)
        int half = n / 2;
        auto smallSquare = generateMagicSquare(half);
        
        for (int i = 0; i < half; i++) {
            for (int j = 0; j < half; j++) {
                int base = (smallSquare[i][j] - 1) * 4;
                square[i][j] = base + 4;
                square[i][j + half] = base + 1;
                square[i + half][j] = base + 2;
                square[i + half][j + half] = base + 3;
            }
        }
        
        // Обмен элементов для выравнивания
        int k = (n - 2) / 4;
        for (int i = 0; i < half; i++) {
            for (int j = 0; j < k; j++) {
                if (i == half / 2) {
                    std::swap(square[i][j + k], square[i + half][j + k]);
                } else {
                    std::swap(square[i][j], square[i + half][j]);
                }
            }
            for (int j = n - k; j < n; j++) {
                std::swap(square[i][j], square[i + half][j]);
            }
        }
    }
    
    return square;
}

// Магический квадрат - шифрование
std::string magicSquareEncrypt(const std::string& text, int size) {
    if (size < 3 || size > 10) return text;
    
    std::vector<std::string> chars = splitUtf8(text);
    auto square = generateMagicSquare(size);
    size_t blockSize = static_cast<size_t>(size * size);
    
    // Дополняем пробелами
    while (chars.size() % blockSize != 0) {
        chars.push_back(" ");
    }
    
    std::string result;
    for (size_t block = 0; block < chars.size(); block += blockSize) {
        // Создаем отображение позиция -> символ
        std::vector<std::string> encrypted(blockSize);
        for (size_t i = 0; i < blockSize; i++) {
            int row = static_cast<int>(i) / size;
            int col = static_cast<int>(i) % size;
            int pos = square[row][col] - 1;
            if (block + i < chars.size()) {
                encrypted[pos] = chars[block + i];
            } else {
                encrypted[pos] = " ";
            }
        }
        for (const auto& ch : encrypted) {
            result += ch;
        }
    }
    
    return result;
}

// Магический квадрат - дешифрование
std::string magicSquareDecrypt(const std::string& text, int size) {
    if (size < 3 || size > 10) return text;
    
    std::vector<std::string> chars = splitUtf8(text);
    auto square = generateMagicSquare(size);
    size_t blockSize = static_cast<size_t>(size * size);
    
    std::string result;
    for (size_t block = 0; block < chars.size(); block += blockSize) {
        std::vector<std::string> decrypted(blockSize);
        for (size_t i = 0; i < blockSize; i++) {
            int row = static_cast<int>(i) / size;
            int col = static_cast<int>(i) % size;
            int pos = square[row][col] - 1;
            if (block + static_cast<size_t>(pos) < chars.size()) {
                decrypted[i] = chars[block + static_cast<size_t>(pos)];
            } else {
                decrypted[i] = " ";
            }
        }
        for (const auto& ch : decrypted) {
            result += ch;
        }
    }
    
    // Убираем trailing пробелы
    while (!result.empty() && result.back() == ' ') {
        result.pop_back();
    }
    
    return result;
}
