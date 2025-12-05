# Makefile for Encryption Algorithm RGR
# Поддержка динамической и статической сборки

CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -fPIC
INCLUDES = -I./include

# Директории
SRC_DIR = src
BUILD_DIR = build
INCLUDE_DIR = include

# Исходные файлы
SRCS = $(SRC_DIR)/ciphers.cpp $(SRC_DIR)/file_handler.cpp $(SRC_DIR)/utils.cpp $(SRC_DIR)/menu.cpp
MAIN_SRC = $(SRC_DIR)/main.cpp

# Объектные файлы
OBJS = $(BUILD_DIR)/ciphers.o $(BUILD_DIR)/file_handler.o $(BUILD_DIR)/utils.o $(BUILD_DIR)/menu.o
MAIN_OBJ = $(BUILD_DIR)/main.o

# Библиотеки
LIBS = $(BUILD_DIR)/libciphers.so $(BUILD_DIR)/libfilehandler.so $(BUILD_DIR)/libutils.so
STATIC_LIBS = $(BUILD_DIR)/libciphers.a $(BUILD_DIR)/libfilehandler.a $(BUILD_DIR)/libutils.a

# Исполняемый файл
TARGET = $(BUILD_DIR)/encryption_app
TARGET_STATIC = $(BUILD_DIR)/encryption_app_static

# По умолчанию - динамическая сборка
all: dirs libs $(TARGET)
	@echo "Сборка завершена: $(TARGET)"

# Создание директорий
dirs:
	@mkdir -p $(BUILD_DIR)

# Сборка динамических библиотек
libs: dirs $(LIBS)

$(BUILD_DIR)/libciphers.so: $(SRC_DIR)/ciphers.cpp $(INCLUDE_DIR)/ciphers.h
	$(CXX) $(CXXFLAGS) $(INCLUDES) -shared -o $@ $(SRC_DIR)/ciphers.cpp

$(BUILD_DIR)/libfilehandler.so: $(SRC_DIR)/file_handler.cpp $(INCLUDE_DIR)/file_handler.h
	$(CXX) $(CXXFLAGS) $(INCLUDES) -shared -o $@ $(SRC_DIR)/file_handler.cpp -L$(BUILD_DIR) -lciphers

$(BUILD_DIR)/libutils.so: $(SRC_DIR)/utils.cpp $(INCLUDE_DIR)/utils.h
	$(CXX) $(CXXFLAGS) $(INCLUDES) -shared -o $@ $(SRC_DIR)/utils.cpp

# Сборка объектных файлов для меню
$(BUILD_DIR)/menu.o: $(SRC_DIR)/menu.cpp $(INCLUDE_DIR)/menu.h
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -o $@ $(SRC_DIR)/menu.cpp

$(BUILD_DIR)/main.o: $(SRC_DIR)/main.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -o $@ $(SRC_DIR)/main.cpp

# Сборка основной программы (динамическая)
$(TARGET): $(BUILD_DIR)/main.o $(BUILD_DIR)/menu.o $(LIBS)
	$(CXX) $(CXXFLAGS) -o $@ $(BUILD_DIR)/main.o $(BUILD_DIR)/menu.o \
		-L$(BUILD_DIR) -lciphers -lfilehandler -lutils \
		-Wl,-rpath,'$$ORIGIN'

# Статическая сборка
static: dirs static_libs $(TARGET_STATIC)
	@echo "Статическая сборка завершена: $(TARGET_STATIC)"

# Сборка статических библиотек
static_libs: dirs $(STATIC_LIBS)

$(BUILD_DIR)/ciphers.o: $(SRC_DIR)/ciphers.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -o $@ $(SRC_DIR)/ciphers.cpp

$(BUILD_DIR)/file_handler.o: $(SRC_DIR)/file_handler.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -o $@ $(SRC_DIR)/file_handler.cpp

$(BUILD_DIR)/utils.o: $(SRC_DIR)/utils.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -o $@ $(SRC_DIR)/utils.cpp

$(BUILD_DIR)/libciphers.a: $(BUILD_DIR)/ciphers.o
	ar rcs $@ $<

$(BUILD_DIR)/libfilehandler.a: $(BUILD_DIR)/file_handler.o
	ar rcs $@ $<

$(BUILD_DIR)/libutils.a: $(BUILD_DIR)/utils.o
	ar rcs $@ $<

$(TARGET_STATIC): $(BUILD_DIR)/main.o $(BUILD_DIR)/menu.o $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(BUILD_DIR)/main.o $(BUILD_DIR)/menu.o \
		$(BUILD_DIR)/ciphers.o $(BUILD_DIR)/file_handler.o $(BUILD_DIR)/utils.o

# Запуск программы
run: all
	@cd $(BUILD_DIR) && LD_LIBRARY_PATH=. ./encryption_app

run_static: static
	@./$(TARGET_STATIC)

# Очистка
clean:
	rm -rf $(BUILD_DIR)

# Полная пересборка
rebuild: clean all

# Помощь
help:
	@echo "Доступные команды:"
	@echo "  make          - сборка с динамическими библиотеками"
	@echo "  make static   - сборка со статическими библиотеками"
	@echo "  make run      - запуск программы (динамическая версия)"
	@echo "  make run_static - запуск программы (статическая версия)"
	@echo "  make clean    - очистка каталога сборки"
	@echo "  make rebuild  - полная пересборка"
	@echo "  make help     - эта справка"

.PHONY: all dirs libs static static_libs run run_static clean rebuild help
