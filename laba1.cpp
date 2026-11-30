/* ============================================================================
 *  Лабораторная работа №1. Вариант 8.
 *  Язык: C++17. Среда: Windows + MinGW-w64 (GCC).
 *
 *  Уровни:
 *    1) Базовый     : AF_INET / SOCK_DGRAM (UDP) / 127.0.0.1 : 5000
 *    2) Средний     : bind() на INADDR_ANY : 22 (SOCK_STREAM/TCP),
 *                     обработка EADDRINUSE/WSAEACCES,
 *                     демонстрация освобождения дескриптора
 *    3) Продвинутый : сравнение inet_pton() и inet_addr() на примере IPv6
 * ==========================================================================*/


#include <iostream>
#include <iomanip>
#include <cstring>
#include <cerrno>
#include <cstdlib>
#include <vector>
#include <algorithm>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <dirent.h>

// Вывод открытых файловых дескрипторов процесса
void show_open_descriptors(const char* message) {
    std::cout << "\n" << message << "\n";

    DIR* dir = opendir("/proc/self/fd");

    if (dir == nullptr) {
        perror("opendir");
        return;
    }

    int directory_fd = dirfd(dir);
    std::vector<std::string> descriptors;

    struct dirent* entry;

    while ((entry = readdir(dir)) != nullptr) {
        // Пропускаем служебные записи и сам дескриптор каталога
        if (entry->d_name[0] == '.') {
            continue;
        }

        int fd = std::atoi(entry->d_name);

        if (fd == directory_fd) {
            continue;
        }

        char path[512];
        char target[512];

        snprintf(path, sizeof(path), "/proc/self/fd/%s", entry->d_name);

        ssize_t length = readlink(path, target, sizeof(target) - 1);

        if (length >= 0) {
            target[length] = '\0';

            descriptors.push_back(
                std::string(entry->d_name) + " -> " + target
            );
        }
    }

    closedir(dir);

    std::sort(descriptors.begin(), descriptors.end());

    for (const auto& descriptor : descriptors) {
        std::cout << descriptor << "\n";
    }
}

// Базовый уровень, вариант 15
void basic_level() {
    std::cout << "\n========== БАЗОВЫЙ УРОВЕНЬ ==========\n";

    // Создаём TCP-сокет IPv4
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);

    if (sockfd < 0) {
        perror("socket");
        return;
    }

    std::cout << "Сокет создан успешно.\n";
    std::cout << "Файловый дескриптор: " << sockfd << "\n";

    // Заполняем структуру адреса
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8443);

    // Преобразуем IP-адрес из текстового формата в бинарный
    const char* ip = "10.0.0.2";

    int result = inet_pton(AF_INET, ip, &server_addr.sin_addr);

    if (result == 0) {
        std::cerr << "Некорректный IP-адрес.\n";
        close(sockfd);
        return;
    }

    if (result < 0) {
        perror("inet_pton");
        close(sockfd);
        return;
    }

    // Преобразуем бинарный IP обратно в текстовый формат
    char ip_str[INET_ADDRSTRLEN];

    if (inet_ntop(AF_INET, &server_addr.sin_addr,
                  ip_str, sizeof(ip_str)) == nullptr) {
        perror("inet_ntop");
        close(sockfd);
        return;
    }

    std::cout << "\nИнформация о сокете:\n";
    std::cout << "Семейство адресов: AF_INET\n";
    std::cout << "Тип сокета: SOCK_STREAM (TCP)\n";
    std::cout << "IP-адрес: " << ip_str << "\n";
    std::cout << "Порт: " << ntohs(server_addr.sin_port) << "\n";

    std::cout << "Порт в сетевом порядке байт: 0x"
              << std::hex << std::uppercase
              << ntohs(server_addr.sin_port)
              << std::dec << "\n";

    // Закрываем сокет
    if (close(sockfd) < 0) {
        perror("close");
        return;
    }

    std::cout << "\nСокет успешно закрыт.\n";
}

// Средний уровень, вариант 15
void middle_level() {
    std::cout << "\n========== СРЕДНИЙ УРОВЕНЬ ==========\n";

    // Создаём UDP-сокет IPv4
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0) {
        perror("socket");
        return;
    }

    std::cout << "UDP-сокет создан успешно.\n";
    std::cout << "Файловый дескриптор: " << sockfd << "\n";

    // Настраиваем локальный адрес для bind()
    sockaddr_in local_addr{};
    local_addr.sin_family = AF_INET;
    local_addr.sin_port = htons(65000);
    local_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    std::cout << "Адрес для привязки: 0.0.0.0:65000\n";

    // Привязываем сокет к локальному порту
    if (bind(sockfd, reinterpret_cast<sockaddr*>(&local_addr),
             sizeof(local_addr)) < 0) {

        if (errno == EADDRINUSE) {
            std::cerr << "Ошибка: порт 65000 уже используется.\n";
        } else {
            perror("bind");
        }

        close(sockfd);
        return;
    }

    std::cout << "Сокет успешно привязан к порту 65000.\n";

    // Показываем открытые дескрипторы до закрытия сокета
    show_open_descriptors(
        "\nОткрытые дескрипторы ДО close():"
    );

    // Закрываем сокет
    if (close(sockfd) < 0) {
        perror("close");
        return;
    }

    std::cout << "\nСокет закрыт. Дескриптор "
              << sockfd << " освобождён.\n";

    // Показываем дескрипторы после закрытия сокета
    show_open_descriptors(
        "\nОткрытые дескрипторы ПОСЛЕ close():"
    );
}

int main() {
    std::cout << "Лабораторная работа №1\n";
    std::cout << "Вариант 15\n";

    basic_level();
    middle_level();

    std::cout << "\n========== ПРОГРАММА ЗАВЕРШЕНА ==========\n";

    return 0;
}
