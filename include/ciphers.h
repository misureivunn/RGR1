#ifndef CIPHERS_H
#define CIPHERS_H

#include <string>
#include <vector>

// Атбаш - переворачивание алфавита (ключ не требуется)
std::string atbashEncrypt(const std::string& text);
std::string atbashDecrypt(const std::string& text);

// Двойная табличная перестановка (2 ключа: для столбцов и строк)
std::string doubleTabularEncrypt(const std::string& text, 
                                  const std::vector<int>& colKey, 
                                  const std::vector<int>& rowKey);
std::string doubleTabularDecrypt(const std::string& text, 
                                  const std::vector<int>& colKey, 
                                  const std::vector<int>& rowKey);

// Магический квадрат (размер 3-10)
std::string magicSquareEncrypt(const std::string& text, int size);
std::string magicSquareDecrypt(const std::string& text, int size);

// Генерация магического квадрата
std::vector<std::vector<int>> generateMagicSquare(int n);

#endif // CIPHERS_H
