#ifndef DUZZTER_AGENT_H
#define DUZZTER_AGENT_H

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <cstdint>

namespace duzzter {

static const char *AGENT_VERSION = "1.0.0";

enum class AgentState {
    STOPPED,
    STARTING,
    CONNECTING,
    CONNECTED,
    AUTHENTICATING,
    AUTHENTICATED,
    DISCONNECTED,
    RECONNECTING,
    STOPPING,
    ERROR
};

enum class AgentCommand {
    NONE,
    START_BOT,
    STOP_BOT,
    RESTART_BOT,
    UPDATE_AGENT,
    GET_STATUS,
    GET_LOGS,
    HEARTBEAT,
    SHUTDOWN
};

struct AgentConfig {
    std::string server_url;
    std::string hosting_id;
    std::string access_token;
    std::string refresh_token;
    int heartbeat_interval_sec = 30;
    int reconnect_base_delay_sec = 5;
    int max_reconnect_delay_sec = 300;
    bool tls_verify = true;
    std::string ca_cert_path;
    std::string client_cert_path;
    std::string client_key_path;
    int max_cpu_percent = 80;
    int max_ram_mb = 512;
    int max_network_kbps = 1024;
};

struct HostingStatus {
    std::string hosting_id;
    std::string hostname;
    std::string os;
    std::string arch;
    bool agent_connected;
    std::string agent_version;
    std::string connected_at;
    int bot_count;
    double cpu_usage_percent;
    int ram_usage_mb;
    double network_usage_kbps;
};

struct BotInstanceInfo {
    std::string bot_id;
    std::string name;
    std::string status;
    std::string version;
    int64_t uptime_sec;
};

class IDuzzterAgent {
public:
    virtual ~IDuzzterAgent() = default;
    virtual bool start(const AgentConfig &config) = 0;
    virtual void stop() = 0;
    virtual AgentState state() const = 0;
    virtual HostingStatus get_hosting_status() = 0;
    virtual std::vector<BotInstanceInfo> get_bots() = 0;
    virtual bool execute_command(AgentCommand cmd, const std::string &params) = 0;
};

std::unique_ptr<IDuzzterAgent> create_agent();

std::string encrypt_credentials(const std::string &data, const std::string &key);
std::string decrypt_credentials(const std::string &data, const std::string &key);
std::string derive_key_from_machine();
bool verify_package_signature(const std::string &package_path, const std::string &signature);

void agent_log(const std::string &level, const std::string &message);

} // namespace duzzter

#endif
