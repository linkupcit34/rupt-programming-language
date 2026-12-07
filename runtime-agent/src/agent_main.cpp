#include "agent.h"
#include <iostream>
#include <string>
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace duzzter;

static void print_usage() {
    std::cout << "Duzzter Runtime Agent v" << AGENT_VERSION << std::endl;
    std::cout << "Использование: duzzter-agent [опции]" << std::endl;
    std::cout << "Опции:" << std::endl;
    std::cout << "  --server URL     URL сервера Duzzter" << std::endl;
    std::cout << "  --hosting-id ID  ID хостинга" << std::endl;
    std::cout << "  --token TOKEN    Access token" << std::endl;
    std::cout << "  --help           Эта справка" << std::endl;
}

int main(int argc, char **argv) {
    AgentConfig config;
    config.server_url = "https://api.duzzter.com";
    config.heartbeat_interval_sec = 30;
    config.reconnect_base_delay_sec = 5;
    config.max_reconnect_delay_sec = 300;
    config.tls_verify = true;
    config.max_cpu_percent = 80;
    config.max_ram_mb = 512;
    config.max_network_kbps = 1024;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            print_usage();
            return 0;
        } else if (arg == "--server" && i + 1 < argc) {
            config.server_url = argv[++i];
        } else if (arg == "--hosting-id" && i + 1 < argc) {
            config.hosting_id = argv[++i];
        } else if (arg == "--token" && i + 1 < argc) {
            config.access_token = argv[++i];
        } else if (arg == "--refresh-token" && i + 1 < argc) {
            config.refresh_token = argv[++i];
        }
    }

    if (config.hosting_id.empty()) {
        std::cerr << "Ошибка: --hosting-id обязателен" << std::endl;
        print_usage();
        return 1;
    }

    std::cout << "Duzzter Runtime Agent v" << AGENT_VERSION << std::endl;
    std::cout << "Hosting ID: " << config.hosting_id << std::endl;
    std::cout << "Server: " << config.server_url << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    auto agent = create_agent();
    if (!agent->start(config)) {
        std::cerr << "Ошибка запуска агента" << std::endl;
        return 1;
    }

#ifdef _WIN32
    std::cout << "Нажмите Ctrl+C для остановки..." << std::endl;
    Sleep(INFINITE);
#else
    std::cout << "Нажмите Ctrl+C для остановки..." << std::endl;
    while (true) {
        sleep(1);
    }
#endif

    agent->stop();
    return 0;
}
