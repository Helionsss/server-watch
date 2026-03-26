#include "api_server.hpp"
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/version.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/config.hpp>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <iostream>

namespace serverwatch {

ApiServer::ApiServer(MetricsService& metrics_service, unsigned short port, size_t thread_pool_size)
    : metrics_service_(metrics_service)
    , acceptor_(ioc_, tcp::endpoint(tcp::v4(), port))
    , running_(false)
    , thread_pool_size_(thread_pool_size) {
}

ApiServer::~ApiServer() {
    stop();
}

void ApiServer::start() {
    if (running_) return;
    
    running_ = true;
    do_accept();
    
    for (size_t i = 0; i < thread_pool_size_; ++i) {
        thread_pool_.emplace_back([this]() {
            ioc_.run();
        });
    }
}

void ApiServer::stop() {
    if (!running_) return;
    
    running_ = false;
    ioc_.stop();
    
    for (auto& thread : thread_pool_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
    thread_pool_.clear();
}

bool ApiServer::is_running() const {
    return running_;
}

void ApiServer::do_accept() {
    acceptor_.async_accept(
        [this](boost::system::error_code ec, tcp::socket socket) {
            if (!ec) {
                handle_request(std::move(socket));
            }
            
            if (running_) {
                do_accept();
            }
        });
}

void ApiServer::handle_request(tcp::socket socket) {
    beast::flat_buffer buffer;
    http::request<http::string_body> req;
    
    http::read(socket, buffer, req);
    
    auto response = handle_route(std::move(req));
    
    http::write(socket, response);
    
    socket.shutdown(tcp::socket::shutdown_send);
}

http::response<http::string_body> ApiServer::handle_route(
    http::request<http::string_body>&& req) {
    
    http::response<http::string_body> res;
    res.set(http::field::content_type, "application/json");
    res.set(http::field::access_control_allow_origin, "*");
    
    std::string target = std::string(req.target());
    
    if (req.method() == http::verb::get) {
        if (target == "/api/metrics") {
            res.body() = get_all_metrics();
            res.result(http::status::ok);
        } else if (target == "/api/cpu") {
            res.body() = get_cpu_metrics();
            res.result(http::status::ok);
        } else if (target == "/api/ram") {
            res.body() = get_ram_metrics();
            res.result(http::status::ok);
        } else if (target == "/api/disk") {
            res.body() = get_disk_metrics();
            res.result(http::status::ok);
        } else if (target == "/api/uptime") {
            res.body() = get_uptime_metrics();
            res.result(http::status::ok);
        } else if (target == "/api/processes") {
            res.body() = get_process_metrics();
            res.result(http::status::ok);
        } else if (target == "/api/health") {
            res.body() = get_health();
            res.result(http::status::ok);
        } else {
            res.body() = R"({"error": "Not found"})";
            res.result(http::status::not_found);
        }
    } else {
        res.body() = R"({"error": "Method not allowed"})";
        res.result(http::status::method_not_allowed);
    }
    
    res.prepare_payload();
    return res;
}

std::string ApiServer::get_all_metrics() {
    auto metrics = metrics_service_.get_latest_metrics();
    return metrics_to_json(metrics);
}

std::string ApiServer::get_cpu_metrics() {
    auto metrics = metrics_service_.get_latest_metrics();
    return cpu_to_json(metrics.cpu);
}

std::string ApiServer::get_ram_metrics() {
    auto metrics = metrics_service_.get_latest_metrics();
    return ram_to_json(metrics.ram);
}

std::string ApiServer::get_disk_metrics() {
    auto metrics = metrics_service_.get_latest_metrics();
    return disk_to_json(metrics.disk);
}

std::string ApiServer::get_uptime_metrics() {
    auto metrics = metrics_service_.get_latest_metrics();
    return uptime_to_json(metrics.uptime);
}

std::string ApiServer::get_process_metrics() {
    auto metrics = metrics_service_.get_latest_metrics();
    return processes_to_json(metrics.processes);
}

std::string ApiServer::get_health() {
    return R"({"status": "ok", "service": "server-watch"})";
}

std::string ApiServer::metrics_to_json(const AllMetrics& metrics) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2);
    
    auto timestamp = std::chrono::system_clock::to_time_t(metrics.timestamp);
    
    ss << "{";
    ss << "\"cpu\":" << cpu_to_json(metrics.cpu) << ",";
    ss << "\"ram\":" << ram_to_json(metrics.ram) << ",";
    ss << "\"disk\":" << disk_to_json(metrics.disk) << ",";
    ss << "\"uptime\":" << uptime_to_json(metrics.uptime) << ",";
    ss << "\"processes\":" << processes_to_json(metrics.processes) << ",";
    ss << "\"timestamp\":" << timestamp;
    ss << "}";
    
    return ss.str();
}

std::string ApiServer::cpu_to_json(const CpuMetrics& cpu) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2);
    
    ss << "{";
    ss << "\"average_usage\":" << cpu.average_usage << ",";
    ss << "\"core_usage\":[";
    
    for (size_t i = 0; i < cpu.core_usage.size(); ++i) {
        if (i > 0) ss << ",";
        ss << cpu.core_usage[i];
    }
    
    ss << "]";
    ss << "}";
    
    return ss.str();
}

std::string ApiServer::ram_to_json(const RamMetrics& ram) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2);
    
    ss << "{";
    ss << "\"used_mb\":" << ram.used_mb << ",";
    ss << "\"total_mb\":" << ram.total_mb << ",";
    ss << "\"used_percent\":" << ram.used_percent;
    ss << "}";
    
    return ss.str();
}

std::string ApiServer::disk_to_json(const DiskMetrics& disk) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2);
    
    ss << "{";
    ss << "\"used_gb\":" << disk.used_gb << ",";
    ss << "\"total_gb\":" << disk.total_gb << ",";
    ss << "\"used_percent\":" << disk.used_percent;
    ss << "}";
    
    return ss.str();
}

std::string ApiServer::uptime_to_json(const UptimeMetrics& uptime) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2);
    
    ss << "{";
    ss << "\"uptime_seconds\":" << uptime.uptime_seconds << ",";
    ss << "\"uptime_percent\":" << uptime.uptime_percent;
    ss << "}";
    
    return ss.str();
}

std::string ApiServer::processes_to_json(const ProcessMetrics& processes) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2);
    
    ss << "{\"top_processes\":[";
    
    for (size_t i = 0; i < processes.top_processes.size(); ++i) {
        if (i > 0) ss << ",";
        
        const auto& proc = processes.top_processes[i];
        ss << "{";
        ss << "\"pid\":" << proc.pid << ",";
        ss << "\"name\":\"" << proc.name << "\",";
        ss << "\"cpu_percent\":" << proc.cpu_percent << ",";
        ss << "\"memory_bytes\":" << proc.memory_bytes;
        ss << "}";
    }
    
    ss << "]}";
    
    return ss.str();
}

}