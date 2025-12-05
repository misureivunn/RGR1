#ifndef MENU_H
#define MENU_H

#include <string>
#include <vector>

// Главное меню приложения
void runMenu();

// Шифрование текста
void encryptTextMenu();

// Дешифрование текста
void decryptTextMenu();

// Шифрование файла
void encryptFileMenu();

// Дешифрование файла
void decryptFileMenu();

// Генератор ключей
void keyGeneratorMenu();

// Информация о зашифрованном файле
void fileInfoMenu();

// Справка по программе
void showHelp();

// Ввод ключа от пользователя с полной валидацией
std::vector<int> inputKey(const std::string& prompt);

// Выбор алгоритма шифрования
int selectAlgorithm();

// ========== Новые функции выбора источников ==========

// Выбор источника текста
// Возвращает текст и флаг успеха
// Опции: 1 = терминал (одна строка), 2 = из файла, 3 = редактор
std::pair<std::string, bool> selectTextSource();

// Выбор источника файла
// Возвращает путь к файлу и флаг успеха
// Опции: 1 = существующий файл, 2 = создать новый в редакторе
std::pair<std::string, bool> selectFileSource();

// Выбор источника ключа
// Возвращает ключ и флаг успеха
// Опции: 1 = из файла, 2 = ввод вручную
std::pair<std::vector<int>, bool> selectKeySource(const std::string& keyName);

// Выбор размера магического квадрата
// Возвращает размер (3-10) или -1 при ошибке
// Опции: 1 = из файла, 2 = ввод вручную
int selectMagicSquareSize();

#endif // MENU_H
