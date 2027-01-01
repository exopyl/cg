//
// Arret de la console TCP (cgnet::LineConsole) selon l'etat de son client.
//
#ifdef _WIN32

#include <gtest/gtest.h>

#include <chrono>
#include <future>
#include <string>

#include "cgnet/LineConsole.h"

#define _WINSOCKAPI_
#include <winsock2.h>
#include <ws2tcpip.h>

namespace {

class TEST_cgnet_LineConsole : public ::testing::Test
{
protected:
    void SetUp() override
    {
        WSADATA wsa;
        ASSERT_EQ(WSAStartup(MAKEWORD(2, 2), &wsa), 0);
        m_port = FreePort();
        m_console.Start(m_port, "banner\n", [](const std::string& line) {
            return cgnet::Reply{ "echo " + line + "\n", false };
        });
    }

    void TearDown() override
    {
        CloseClient();
        m_console.Stop();
        WSACleanup();
    }

    static sockaddr_in Loopback(unsigned short port)
    {
        sockaddr_in addr{};
        addr.sin_family      = AF_INET;
        addr.sin_port        = htons(port);
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        return addr;
    }

    static unsigned short FreePort()
    {
        const SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        sockaddr_in addr = Loopback(0);
        int len = sizeof(addr);
        bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
        getsockname(s, reinterpret_cast<sockaddr*>(&addr), &len);
        closesocket(s);
        return ntohs(addr.sin_port);
    }

    bool Connect()
    {
        const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        const sockaddr_in addr = Loopback(m_port);
        while (std::chrono::steady_clock::now() < end)
        {
            m_client = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
            const DWORD timeoutMs = 5000;
            setsockopt(m_client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeoutMs), sizeof(timeoutMs));
            if (connect(m_client, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) == 0)
                return ReadLine() == "banner";
            CloseClient();
        }
        return false;
    }

    std::string ReadLine()
    {
        std::string line;
        char c = 0;
        while (recv(m_client, &c, 1, 0) == 1 && c != '\n')
            line += c;
        return line;
    }

    void CloseClient()
    {
        if (m_client != INVALID_SOCKET)
            closesocket(m_client);
        m_client = INVALID_SOCKET;
    }

    // Un arret bloque est libere en fermant le client, pour que le test echoue au
    // lieu de ne jamais finir.
    bool StopsBy(std::chrono::seconds limit)
    {
        auto stopped = std::async(std::launch::async, [this] { m_console.Stop(); });
        const bool inTime = stopped.wait_for(limit) == std::future_status::ready;
        CloseClient();
        stopped.get();
        return inTime;
    }

    cgnet::LineConsole m_console;
    unsigned short     m_port   = 0;
    SOCKET             m_client = INVALID_SOCKET;
};

} // namespace

TEST_F(TEST_cgnet_LineConsole, stops_without_client)
{
    ASSERT_TRUE(Connect());   // le fil ecoute
    CloseClient();
    EXPECT_TRUE(StopsBy(std::chrono::seconds(3)));
    EXPECT_FALSE(m_console.IsRunning());
}

TEST_F(TEST_cgnet_LineConsole, stops_with_an_idle_client)
{
    ASSERT_TRUE(Connect());
    EXPECT_TRUE(StopsBy(std::chrono::seconds(3)));
}

TEST_F(TEST_cgnet_LineConsole, stops_with_a_client_that_has_sent_a_command)
{
    ASSERT_TRUE(Connect());
    ASSERT_EQ(send(m_client, "hello\n", 6, 0), 6);
    ASSERT_EQ(ReadLine(), "echo hello");
    EXPECT_TRUE(StopsBy(std::chrono::seconds(3)));
}

// Le client ne lit pas : la console est arretee dans send(), tampons pleins.
TEST_F(TEST_cgnet_LineConsole, stops_while_sending_to_a_client_that_does_not_read)
{
    ASSERT_TRUE(Connect());
    u_long nonBlocking = 1;
    ioctlsocket(m_client, FIONBIO, &nonBlocking);
    const std::string line = std::string(60000, 'x') + "\n";
    int refused = 0;
    for (int i = 0; i < 20000 && refused < 20; ++i)
    {
        if (send(m_client, line.data(), static_cast<int>(line.size()), 0) > 0)
            refused = 0;
        else
        {
            ++refused;
            Sleep(20);
        }
    }
    ASSERT_EQ(refused, 20);
    EXPECT_TRUE(StopsBy(std::chrono::seconds(3)));
}

TEST_F(TEST_cgnet_LineConsole, a_client_can_reconnect)
{
    ASSERT_TRUE(Connect());
    CloseClient();
    ASSERT_TRUE(Connect());
    EXPECT_TRUE(StopsBy(std::chrono::seconds(3)));
}

#endif // _WIN32
