#pragma once

#include "metrics_service.hpp"
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/version.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/thread_pool.hpp>
#include <boost/config.hpp>
#include <thread>
#include <atomic>
#include <memory>

namespace serverwatch {

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
using tcp = net::ip::tcp;

class ApiServer {
public:
    ApiServer(MetricsService& metrics_service, unsigned short port = 8080, size_t thread_pool_size = 4);
    ~ApiServer();
    
    void start();
    void stop();
    bool is_running() const;

private:
    void do_accept();
    void handle_request(tcp::socket socket);
    
    http::response<http::string_body> handle_route(
        http::request<http::string_body>&& req);
    
    std::string get_all_metrics();
    std::string get_cpu_metrics();
    std::string get_ram_metrics();
    std::string get_disk_metrics();
    std::string get_uptime_metrics();
    std::string get_process_metrics();
    std::string get_health();
    
    std::string metrics_to_json(const AllMetrics& metrics);
    std::string cpu_to_json(const CpuMetrics& cpu);
    std::string ram_to_json(const RamMetrics& ram);
    std::string disk_to_json(const DiskMetrics& disk);
    std::string uptime_to_json(const UptimeMetrics& uptime);
    std::string processes_to_json(const ProcessMetrics& processes);
    
    MetricsService& metrics_service_;
    net::io_context ioc_;
    tcp::acceptor acceptor_;
    std::atomic<bool> running_;
    std::vector<std::thread> thread_pool_;
    size_t thread_pool_size_;
};

}