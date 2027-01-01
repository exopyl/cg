#include "LineConsole.h"

#define _WINSOCKAPI_ // avoid winsock.h pulled from windows.h
#include <winsock2.h>
#include <ws2tcpip.h>

#include <chrono>

namespace cgnet {

namespace {

bool sendAll(SOCKET s, const std::string& data)
{
    size_t sent = 0;
    while (sent < data.size())
    {
        int n = send(s, data.data() + sent, static_cast<int>(data.size() - sent), 0);
        if (n <= 0)
            return false;
        sent += static_cast<size_t>(n);
    }
    return true;
}

void handleClient(SOCKET client,
                  const std::string& banner,
                  const LineHandler& handler,
                  const std::atomic<bool>& running)
{
    if (!banner.empty())
        sendAll(client, banner);

    std::string buffer;
    char chunk[1024];
    while (running.load())
    {
        const int n = recv(client, chunk, sizeof(chunk), 0);
        if (n <= 0) break;
        buffer.append(chunk, chunk + n);

        for (;;)
        {
            const size_t pos = buffer.find('\n');
            if (pos == std::string::npos) break;
            std::string line = buffer.substr(0, pos);
            buffer.erase(0, pos + 1);
            if (!line.empty() && line.back() == '\r')
                line.pop_back();

            Reply reply = handler(line);
            if (!sendAll(client, reply.text)) return;
            if (reply.close) return;
        }
    }
}

} // namespace

LineConsole::~LineConsole()
{
    Stop();
}

void LineConsole::Start(unsigned short port, std::string banner, LineHandler handler)
{
    if (m_running.exchange(true))
        return; // already running
    m_port    = port;
    m_banner  = std::move(banner);
    m_handler = std::move(handler);
    m_thread  = std::thread([this]() { Loop(); });
}

void LineConsole::Stop()
{
    // The worker may have ended by itself (bind failure): it still has to be joined.
    m_running.store(false);
    const intptr_t s = m_listenerSocket.exchange(0);
    if (s != 0)
        closesocket(static_cast<SOCKET>(s));
    {
        // shutdown() makes the worker's NEXT recv() or send() fail, but leaves one
        // already blocked waiting: that one is cancelled. Repeated, because the
        // worker may be entering it between the two calls.
        std::unique_lock<std::mutex> lock(m_clientMutex);
        if (m_clientSocket != 0)
            shutdown(static_cast<SOCKET>(m_clientSocket), SD_BOTH);
        do
        {
            if (m_clientSocket != 0)
                CancelIoEx(reinterpret_cast<HANDLE>(m_clientSocket), nullptr);
        }
        while (!m_clientGone.wait_for(lock, std::chrono::milliseconds(50),
                                      [this] { return m_clientSocket == 0; }));
    }
    if (m_thread.joinable())
        m_thread.join();
}

void LineConsole::Loop()
{
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        m_running.store(false);
        return;
    }

    SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET)
    {
        WSACleanup();
        m_running.store(false);
        return;
    }

    int reuse = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&reuse), sizeof(reuse));

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(m_port);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // 127.0.0.1 only

    if (::bind(listener, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR)
    {
        closesocket(listener);
        WSACleanup();
        m_running.store(false);
        return;
    }

    if (listen(listener, 1) == SOCKET_ERROR)
    {
        closesocket(listener);
        WSACleanup();
        m_running.store(false);
        return;
    }

    m_listenerSocket.store(static_cast<intptr_t>(listener));

    while (m_running.load())
    {
        sockaddr_in cli{};
        int cliLen = sizeof(cli);
        SOCKET client = accept(listener, reinterpret_cast<sockaddr*>(&cli), &cliLen);
        if (client == INVALID_SOCKET)
            break; // listener closed by Stop() or genuine error

        {
            const std::lock_guard<std::mutex> lock(m_clientMutex);
            m_clientSocket = static_cast<intptr_t>(client);
        }
        // Checked AFTER publishing the socket: Stop() either sees it or is seen here.
        if (m_running.load())
            handleClient(client, m_banner, m_handler, m_running);
        const std::lock_guard<std::mutex> lock(m_clientMutex);
        m_clientSocket = 0;
        closesocket(client);
        m_clientGone.notify_all();
    }

    if (m_listenerSocket.load() != 0)
        closesocket(static_cast<SOCKET>(m_listenerSocket.exchange(0)));
    WSACleanup();
}

} // namespace cgnet
