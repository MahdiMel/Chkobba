#pragma once
// Petite couche de portabilite sockets (POSIX / Winsock).
#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601  // Windows 7+ : WSAPoll, inet_pton, inet_ntop
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using socket_t = SOCKET;
using PollFd = WSAPOLLFD;
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif
constexpr socket_t kInvalidSocket = INVALID_SOCKET;
inline int pollSockets(PollFd* f, unsigned n, int ms) { return WSAPoll(f, n, ms); }
inline void closeSocket(socket_t s) { closesocket(s); }
inline bool setNonBlocking(socket_t s) { u_long m = 1; return ioctlsocket(s, FIONBIO, &m) == 0; }
inline bool wouldBlock() { return WSAGetLastError() == WSAEWOULDBLOCK; }
constexpr int kSendFlags = 0;
struct NetInit { NetInit() { WSADATA d; WSAStartup(MAKEWORD(2, 2), &d); } ~NetInit() { WSACleanup(); } };
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
using socket_t = int;
using PollFd = pollfd;
constexpr socket_t kInvalidSocket = -1;
inline int pollSockets(PollFd* f, unsigned n, int ms) { return poll(f, n, ms); }
inline void closeSocket(socket_t s) { close(s); }
inline bool setNonBlocking(socket_t s) { int fl = fcntl(s, F_GETFL, 0); return fl >= 0 && fcntl(s, F_SETFL, fl | O_NONBLOCK) == 0; }
inline bool wouldBlock() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR; }
#ifdef MSG_NOSIGNAL
constexpr int kSendFlags = MSG_NOSIGNAL;
#else
constexpr int kSendFlags = 0;
#endif
struct NetInit { NetInit() { signal(SIGPIPE, SIG_IGN); } };
#endif
