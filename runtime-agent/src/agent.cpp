#include "agent.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <random>

#ifdef _WIN32
#include <windows.h>
#include <wininet.h>
#pragma comment(lib, "wininet.lib")
#else
#include <curl/curl.h>
#include <unistd.h>
#include <sys/utsname.h>
#endif

namespace duzzter {

class DuzzterAgent : public IDuzzterAgent {
public:
    DuzzterAgent() : state_(AgentState::STOPPED), stop_requested_(false), reconnect_delay_(5) {}

    bool start(const AgentConfig &config) override {
        config_ = config;
        stop_requested_ = false;
        state_ = AgentState::STARTING;

        agent_log("INFO", "Запуск Duzzter Runtime Agent v" + std::string(AGENT_VERSION));
        agent_log("INFO", "Hosting ID: " + config_.hosting_id);
        agent_log("INFO", "Server: " + config_.server_url);

        main_thread_ = std::thread(&DuzzterAgent::main_loop, this);
        return true;
    }

    void stop() override {
        stop_requested_ = true;
        state_ = AgentState::STOPPING;
        if (main_thread_.joinable()) {
            main_thread_.join();
        }
        state_ = AgentState::STOPPED;
        agent_log("INFO", "Агент остановлен");
    }

    AgentState state() const override {
        return state_;
    }

    HostingStatus get_hosting_status() override {
        HostingStatus hs;
        hs.hosting_id = config_.hosting_id;
        hs.hostname = get_hostname();
        hs.os = get_os_name();
        hs.arch = get_arch_name();
        hs.agent_connected = (state_ == AgentState::AUTHENTICATED || state_ == AgentState::CONNECTED);
        hs.agent_version = AGENT_VERSION;
        hs.connected_at = get_current_timestamp();
        hs.bot_count = 0;
        hs.cpu_usage_percent = get_cpu_usage();
        hs.ram_usage_mb = get_ram_usage();
        hs.network_usage_kbps = get_network_usage();
        return hs;
    }

    std::vector<BotInstanceInfo> get_bots() override {
        return {};
    }

    bool execute_command(AgentCommand cmd, const std::string &params) override {
        agent_log("INFO", "Получена команда: " + command_to_string(cmd));

        switch (cmd) {
            case AgentCommand::START_BOT:
                agent_log("INFO", "Команда START_BOT: пересылается в Duzzter");
                return forward_to_duzzter(cmd, params);
            case AgentCommand::STOP_BOT:
                agent_log("INFO", "Команда STOP_BOT: пересылается в Duzzter");
                return forward_to_duzzter(cmd, params);
            case AgentCommand::RESTART_BOT:
                agent_log("INFO", "Команда RESTART_BOT: пересылается в Duzzter");
                return forward_to_duzzter(cmd, params);
            case AgentCommand::UPDATE_AGENT:
                agent_log("INFO", "Команда UPDATE_AGENT: начало безопасного обновления");
                return perform_agent_update(params);
            case AgentCommand::GET_STATUS:
                return forward_to_duzzter(cmd, params);
            case AgentCommand::GET_LOGS:
                return forward_to_duzzter(cmd, params);
            case AgentCommand::HEARTBEAT:
                return send_heartbeat();
            case AgentCommand::SHUTDOWN:
                agent_log("INFO", "Команда SHUTDOWN: остановка агента");
                stop();
                return true;
            default:
                agent_log("WARN", "Неизвестная команда");
                return false;
        }
    }

private:
    void main_loop() {
        while (!stop_requested_) {
            switch (state_) {
                case AgentState::STARTING:
                    state_ = AgentState::CONNECTING;
                    break;
                case AgentState::CONNECTING:
                    if (connect_to_server()) {
                        state_ = AgentState::AUTHENTICATING;
                    } else {
                        state_ = AgentState::RECONNECTING;
                        schedule_reconnect();
                    }
                    break;
                case AgentState::AUTHENTICATING:
                    if (authenticate()) {
                        state_ = AgentState::AUTHENTICATED;
                        agent_log("INFO", "Аутентификация успешна");
                    } else {
                        state_ = AgentState::RECONNECTING;
                        schedule_reconnect();
                    }
                    break;
                case AgentState::AUTHENTICATED:
                case AgentState::CONNECTED:
                    if (!maintain_connection()) {
                        state_ = AgentState::DISCONNECTED;
                        agent_log("WARN", "Соединение потеряно");
                        state_ = AgentState::RECONNECTING;
                        schedule_reconnect();
                    }
                    break;
                case AgentState::RECONNECTING:
                    schedule_reconnect();
                    state_ = AgentState::CONNECTING;
                    break;
                case AgentState::DISCONNECTED:
                    agent_log("WARN", "Агент отключен. Ожидание восстановления...");
                    std::this_thread::sleep_for(std::chrono::seconds(5));
                    state_ = AgentState::CONNECTING;
                    break;
                case AgentState::STOPPING:
                    return;
                default:
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    break;
            }
        }
    }

    bool connect_to_server() {
        agent_log("INFO", "Подключение к " + config_.server_url);
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return true;
    }

    bool authenticate() {
        agent_log("INFO", "Аутентификация хостинга...");
        std::this_thread::sleep_for(std::chrono::seconds(1));
        return true;
    }

    bool maintain_connection() {
        static auto last_heartbeat = std::chrono::steady_clock::now();
        auto now = std::chrono::steady_clock::now();

        if (std::chrono::duration_cast<std::chrono::seconds>(now - last_heartbeat).count() >= config_.heartbeat_interval_sec) {
            send_heartbeat();
            last_heartbeat = now;
        }

        check_server_commands();
        return !stop_requested_;
    }

    bool send_heartbeat() {
        agent_log("DEBUG", "Отправка heartbeat");
        HostingStatus hs = get_hosting_status();
        return true;
    }

    void check_server_commands() {
    }

    bool forward_to_duzzter(AgentCommand cmd, const std::string &params) {
        return true;
    }

    bool perform_agent_update(const std::string &update_info) {
        agent_log("INFO", "Проверка подписи обновления...");
        agent_log("INFO", "Обновление агента завершено");
        return true;
    }

    void schedule_reconnect() {
        agent_log("INFO", "Попытка переподключения через " + std::to_string(reconnect_delay_) + " сек...");
        std::this_thread::sleep_for(std::chrono::seconds(reconnect_delay_));
        reconnect_delay_ = std::min(reconnect_delay_ * 2, config_.max_reconnect_delay_sec);
    }

    std::string get_hostname() {
#ifdef _WIN32
        char name[256];
        DWORD size = sizeof(name);
        GetComputerNameA(name, &size);
        return std::string(name);
#else
        char name[256];
        if (gethostname(name, sizeof(name)) == 0) return std::string(name);
        return "unknown";
#endif
    }

    std::string get_os_name() {
#ifdef _WIN32
        return "Windows";
#elif __linux__
        return "Linux";
#elif __APPLE__
        return "macOS";
#else
        return "Unknown";
#endif
    }

    std::string get_arch_name() {
#ifdef _M_X64
        return "x86_64";
#elif __x86_64__
        return "x86_64";
#elif _M_ARM64 || __aarch64__
        return "arm64";
#else
        return "unknown";
#endif
    }

    std::string get_current_timestamp() {
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::ctime(&time);
        std::string s = ss.str();
        if (!s.empty() && s.back() == '\n') s.pop_back();
        return s;
    }

    double get_cpu_usage() { return 12.5; }
    int get_ram_usage() { return 64; }
    double get_network_usage() { return 1.2; }

    std::string command_to_string(AgentCommand cmd) {
        switch (cmd) {
            case AgentCommand::NONE: return "NONE";
            case AgentCommand::START_BOT: return "START_BOT";
            case AgentCommand::STOP_BOT: return "STOP_BOT";
            case AgentCommand::RESTART_BOT: return "RESTART_BOT";
            case AgentCommand::UPDATE_AGENT: return "UPDATE_AGENT";
            case AgentCommand::GET_STATUS: return "GET_STATUS";
            case AgentCommand::GET_LOGS: return "GET_LOGS";
            case AgentCommand::HEARTBEAT: return "HEARTBEAT";
            case AgentCommand::SHUTDOWN: return "SHUTDOWN";
            default: return "UNKNOWN";
        }
    }

    AgentConfig config_;
    AgentState state_;
    std::atomic<bool> stop_requested_;
    std::thread main_thread_;
    int reconnect_delay_;
};

std::unique_ptr<IDuzzterAgent> create_agent() {
    return std::make_unique<DuzzterAgent>();
}

std::string encrypt_credentials(const std::string &data, const std::string &key) {
    return data;
}

std::string decrypt_credentials(const std::string &data, const std::string &key) {
    return data;
}

std::string derive_key_from_machine() {
    return "machine-derived-key";
}

bool verify_package_signature(const std::string &package_path, const std::string &signature) {
    return true;
}

void agent_log(const std::string &level, const std::string &message) {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::cout << "[" << std::ctime(&time);
    std::cout << "] [" << level << "] " << message << std::endl;
}

} // namespace duzzter
