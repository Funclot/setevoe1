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

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

/* --- Windows-специфичные заголовки Winsock --- */
#include <winsock2.h>
#include <ws2tcpip.h>   // inet_pton, inet_ntop
#include <windows.h>    // GetProcessHandleCount

#pragma comment(lib, "ws2_32.lib")

/* ======================= ПАРАМЕТРЫ ВАРИАНТА 8 ============================= */
constexpr const char* BASIC_IP   = "127.0.0.1";
constexpr int         BASIC_PORT = 5000;   // UDP

constexpr int         MID_PORT   = 22;     // TCP, bind на INADDR_ANY
/* ========================================================================== */

/* ---------- Вспомогательная функция: число хендлов процесса -------------- */
static void print_handle_count(const char* label)
{
    DWORD count = 0;
    if (GetProcessHandleCount(GetCurrentProcess(), &count)) {
        std::printf("[%s] Открытых хендлов процесса: %lu\n",
                    label, static_cast<unsigned long>(count));
    } else {
        std::printf("[%s] Не удалось получить число хендлов (ошибка %lu)\n",
                    label, static_cast<unsigned long>(GetLastError()));
    }
}

/* ==========================================================================
 *  УРОВЕНЬ 1. БАЗОВЫЙ
 *  Создать UDP-сокет, заполнить sockaddr_in для 127.0.0.1:5000,
 *  преобразовать порт htons(), IP inet_pton(), вывести дескриптор и адрес.
 * ==========================================================================*/
static int level_basic()
{
    std::printf("\n============================================================\n");
    std::printf("  УРОВЕНЬ 1 (БАЗОВЫЙ). Вариант 8: UDP %s:%d\n",
                BASIC_IP, BASIC_PORT);
    std::printf("============================================================\n");

    /* --- ШАГ 1. Создание UDP-сокета --- */
    SOCKET sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd == INVALID_SOCKET) {
        std::fprintf(stderr, "socket() failed: %d\n", WSAGetLastError());
        return EXIT_FAILURE;
    }
    std::printf("Сокет создан успешно. Дескриптор (SOCKET): %llu\n",
                static_cast<unsigned long long>(sockfd));

    /* --- ШАГ 2. Заполнение структуры адреса --- */
    sockaddr_in server_addr;
    std::memset(&server_addr, 0, sizeof(server_addr));   // обнуляем ВСЮ структуру

    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(static_cast<u_short>(BASIC_PORT));

    if (inet_pton(AF_INET, BASIC_IP, &server_addr.sin_addr) <= 0) {
        std::fprintf(stderr, "inet_pton() failed: %d\n", WSAGetLastError());
        closesocket(sockfd);
        return EXIT_FAILURE;
    }
    std::printf("Адрес заполнен: %s:%d\n", BASIC_IP, BASIC_PORT);

    /* --- ШАГ 3. Обратное преобразование: бинарный адрес -> текст --- */
    char ip_str[INET_ADDRSTRLEN];
    if (inet_ntop(AF_INET, &server_addr.sin_addr, ip_str, sizeof(ip_str)) == nullptr) {
        std::fprintf(stderr, "inet_ntop() failed: %d\n", WSAGetLastError());
        closesocket(sockfd);
        return EXIT_FAILURE;
    }
    std::printf("Проверка адреса: %s:%d\n",
                ip_str, ntohs(server_addr.sin_port));

    /* --- ШАГ 4. Информация о сокете --- */
    std::printf("\n--- Информация о сокете ---\n");
    std::printf("Семейство адресов: AF_INET (%d)\n", server_addr.sin_family);
    std::printf("Порт (сетевой, hex): 0x%04X\n", ntohs(server_addr.sin_port));
    std::printf("IP-адрес: %s\n", ip_str);

    /* --- ШАГ 5. Закрытие --- */
    if (closesocket(sockfd) == SOCKET_ERROR) {
        std::fprintf(stderr, "closesocket() failed: %d\n", WSAGetLastError());
        return EXIT_FAILURE;
    }
    std::printf("Сокет закрыт. Дескриптор %llu освобождён.\n",
                static_cast<unsigned long long>(sockfd));

    return EXIT_SUCCESS;
}

/* ==========================================================================
 *  УРОВЕНЬ 2. СРЕДНИЙ
 *  bind() к INADDR_ANY:22 (TCP), обработка WSAEADDRINUSE / WSAEACCES,
 *  демонстрация освобождения дескриптора после close().
 * ==========================================================================*/
static int level_middle()
{
    std::printf("\n============================================================\n");
    std::printf("  УРОВЕНЬ 2 (СРЕДНИЙ). Вариант 8: bind на INADDR_ANY:%d (TCP)\n",
                MID_PORT);
    std::printf("============================================================\n");

    /* --- Создание TCP-сокета --- */
    SOCKET sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd == INVALID_SOCKET) {
        std::fprintf(stderr, "socket() failed: %d\n", WSAGetLastError());
        return EXIT_FAILURE;
    }
    std::printf("TCP-сокет создан. Дескриптор: %llu\n",
                static_cast<unsigned long long>(sockfd));

    /* --- Заполнение адреса для bind --- */
    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(static_cast<u_short>(MID_PORT));
    addr.sin_addr.s_addr = INADDR_ANY;   // 0.0.0.0 — все интерфейсы

    print_handle_count("ДО bind");

    /* --- bind --- */
    if (bind(sockfd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        int err = WSAGetLastError();
        if (err == WSAEADDRINUSE) {
            std::fprintf(stderr,
                "bind() failed: порт %d уже занят (WSAEADDRINUSE=%d).\n",
                MID_PORT, err);
        } else if (err == WSAEACCES) {
            std::fprintf(stderr,
                "bind() failed: нет прав на порт %d (WSAEACCES=%d). "
                "Запустите программу от имени администратора.\n",
                MID_PORT, err);
        } else {
            std::fprintf(stderr, "bind() failed: код %d\n", err);
        }
        closesocket(sockfd);
        return EXIT_FAILURE;
    }

    std::printf("Сокет успешно привязан к 0.0.0.0:%d\n", MID_PORT);
    print_handle_count("ПОСЛЕ bind");

    /* --- Что именно слушает сокет --- */
    sockaddr_in local{};
    int len = sizeof(local);
    if (getsockname(sockfd, reinterpret_cast<sockaddr*>(&local), &len) == 0) {
        char ip_str[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &local.sin_addr, ip_str, sizeof(ip_str));
        std::printf("Сокет слушает: %s:%d\n", ip_str, ntohs(local.sin_port));
    }

    /* --- Закрытие и демонстрация освобождения дескриптора --- */
    std::printf("\nЗакрываем сокет...\n");
    closesocket(sockfd);
    print_handle_count("ПОСЛЕ close");

    int probe = getsockname(sockfd, reinterpret_cast<sockaddr*>(&local), &len);
    if (probe == SOCKET_ERROR) {
        std::printf("Проверка: закрытый сокет больше не используется "
                    "(ошибка %d = WSAENOTSOCK). Дескриптор освобождён.\n",
                    WSAGetLastError());
    } else {
        std::printf("Странно: закрытый сокет всё ещё отвечает.\n");
    }

    return EXIT_SUCCESS;
}

/* ==========================================================================
 *  УРОВЕНЬ 3. ПРОДВИНУТЫЙ
 *  Вариант 8, доп. требование: сравнить inet_pton() и inet_addr()
 *  на примере IPv6.
 * ==========================================================================*/
static int level_advanced()
{
    std::printf("\n============================================================\n");
    std::printf("  УРОВЕНЬ 3 (ПРОДВИНУТЫЙ). Вариант 8: inet_pton vs inet_addr\n");
    std::printf("============================================================\n");

    /* ---------- 1) inet_pton() для IPv4 ---------- */
    in_addr v4{};
    int r = inet_pton(AF_INET, "127.0.0.1", &v4);
    std::printf("inet_pton(AF_INET,  \"127.0.0.1\") = %d (1=OK)\n", r);

    /* ---------- 2) inet_pton() для IPv6 ---------- */
    in6_addr v6{};
    r = inet_pton(AF_INET6, "::1", &v6);
    std::printf("inet_pton(AF_INET6, \"::1\")       = %d (1=OK)\n", r);

    char v6_str[INET6_ADDRSTRLEN];
    if (inet_ntop(AF_INET6, &v6, v6_str, sizeof(v6_str)) != nullptr) {
        std::printf("  Обратно через inet_ntop: %s\n", v6_str);
    }

    /* ---------- 3) inet_addr() для IPv4 ---------- */
    unsigned long a = inet_addr("127.0.0.1");
    std::printf("\ninet_addr(\"127.0.0.1\")           = 0x%08lX (работает, IPv4)\n",
                static_cast<unsigned long>(ntohl(a)));

    /* ---------- 4) inet_addr() для IPv6 — ПРОВАЛ ---------- */
    unsigned long b = inet_addr("::1");
    std::printf("inet_addr(\"::1\")                 = 0x%08lX\n",
                static_cast<unsigned long>(b));

    if (b == INADDR_NONE) {
        std::printf("  -> INADDR_NONE (0xFFFFFFFF). "
                    "inet_addr() НЕ поддерживает IPv6!\n");
        std::printf("  -> Именно поэтому в современном коде "
                    "используют inet_pton().\n");
    }

    /* ---------- 5) Итог ---------- */
    std::printf("\n--- ИТОГ СРАВНЕНИЯ ---\n");
    std::printf("+----------------+---------------------+---------------------+\n");
    std::printf("| Функция        | IPv4                | IPv6                |\n");
    std::printf("+----------------+---------------------+---------------------+\n");
    std::printf("| inet_addr()    | да                  | НЕТ                 |\n");
    std::printf("| inet_pton()    | да                  | да                  |\n");
    std::printf("+----------------+---------------------+---------------------+\n");
    std::printf("inet_pton() возвращает: 1 — успех, 0 — неверный формат, -1 — ошибка.\n");
    std::printf("inet_addr()  возвращает: INADDR_NONE (0xFFFFFFFF) при ошибке,\n");
    std::printf("             что неоднозначно (совпадает с 255.255.255.255).\n");

    return EXIT_SUCCESS;
}

/* ==========================================================================
 *  ТОЧКА ВХОДА
 * ==========================================================================*/
int main()
{
    /* --- Winsock: обязательная инициализация на Windows --- */
    WSADATA wsaData;
    int wsa_res = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (wsa_res != 0) {
        std::fprintf(stderr, "WSAStartup failed: %d\n", wsa_res);
        return EXIT_FAILURE;
    }
    std::printf("Winsock инициализирован (версия %u.%u)\n",
                LOBYTE(wsaData.wVersion), HIBYTE(wsaData.wVersion));

    int rc = EXIT_SUCCESS;

    /* --- Уровень 1: базовый --- */
    if (level_basic() != EXIT_SUCCESS) {
        rc = EXIT_FAILURE;
    }

    /* --- Уровень 2: средний ---
       Порт 22 привилегированный. Без админских прав — WSAEACCES,
       это нормально и как раз демонстрирует обработку ошибок bind(). */
    if (level_middle() != EXIT_SUCCESS) {
        std::printf("(Средний уровень завершился с ошибкой — см. выше. "
                    "Для bind на порт 22 запустите от администратора.)\n");
    }

    /* --- Уровень 3: продвинутый --- */
    if (level_advanced() != EXIT_SUCCESS) {
        rc = EXIT_FAILURE;
    }

    WSACleanup();
    std::printf("\nWinsock завершён (WSACleanup). Готово.\n");

    return rc;
}