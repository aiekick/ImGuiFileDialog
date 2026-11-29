#pragma once

#include <memory>
#include <mutex>
#include <streambuf>
#include <string>

namespace ImGui {
namespace Mcp {

class Server;

// gives std::cout and std::cerr to the logs tool of a Server : each line still goes to the console, and to Server::addLog
// (std::cerr lines with an "[cerr] " prefix). Optional : an app that has its own logger calls addLog itself.
//
//   ImGui::Mcp::ImGuiMcpCoutCapture coutCapture;
//   coutCapture.start(server);  // from there, the std::cout / std::cerr lines reach the logs tool
//   ...
//   coutCapture.stop();         // before the server goes away : the streams get their buffers back
class ImGuiMcpCoutCapture {
private:
    // writes to the buffer of the stream, and gives each complete line to the server
    class TeeBuffer : public std::streambuf {
    private:
        std::streambuf* m_originalPtr = nullptr;  // observing : the buffer of the stream, given back by stop()
        Server* m_serverPtr           = nullptr;  // observing : the server outlives the capture
        std::string m_prefix;
        std::string m_line;  // the line being written
        std::mutex m_mutex;  // a stream may be written by several threads

    public:
        TeeBuffer(std::streambuf* apOriginal, Server* apServer, const std::string& aPrefix);
        std::streambuf* getOriginal() const;
        void giveLine();  // a line not ended yet is given to the server

    protected:
        int_type overflow(int_type aChar) override;
        std::streamsize xsputn(const char* aText, std::streamsize aCount) override;
        int sync() override;

    private:
        void m_takeChar(char aChar);  // under the lock : a line ends on '\n'
    };

private:
    std::unique_ptr<TeeBuffer> mp_coutTee = nullptr;
    std::unique_ptr<TeeBuffer> mp_cerrTee = nullptr;

public:
    ~ImGuiMcpCoutCapture();
    bool start(Server& aoServer);  // false when already started
    void stop();                   // the streams get their buffers back, a line not ended yet is given
    bool isStarted() const;
};

}  // namespace Mcp
}  // namespace ImGui
