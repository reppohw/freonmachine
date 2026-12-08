// plataforma.h — lo poco que cambia entre Mac, Linux (la Pi) y Windows: la red (sockets), el guardado seguro y la consola.
// En Mac y Linux cada función es exactamente la llamada de siempre; solo en Windows hace otra cosa.
#pragma once
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <string>
#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <io.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace plat {

#if defined(_WIN32)
// --- red: Winsock se pone en marcha una vez, antes del primer socket
inline void netInit() { static const bool ok = [] { WSADATA w; return WSAStartup(MAKEWORD(2, 2), &w) == 0; }(); (void)ok; }
inline int openSocket(int family, int type, int proto) {
    netInit(); const SOCKET s = ::socket(family, type, proto);
    if (s == INVALID_SOCKET) return -1;
    SetHandleInformation(reinterpret_cast<HANDLE>(s), HANDLE_FLAG_INHERIT, 0);   // que no lo herede la Freon que se relanza
    return static_cast<int>(s);
}
inline int acceptSocket(int lis) {
    const SOCKET s = ::accept(static_cast<SOCKET>(lis), nullptr, nullptr);
    if (s == INVALID_SOCKET) return -1;
    SetHandleInformation(reinterpret_cast<HANDLE>(s), HANDLE_FLAG_INHERIT, 0);
    return static_cast<int>(s);
}
inline void closeSocket(int fd) { ::closesocket(static_cast<SOCKET>(fd)); }
inline void nonBlocking(int fd) { u_long one = 1; ::ioctlsocket(static_cast<SOCKET>(fd), FIONBIO, &one); }
// En Windows SO_REUSEADDR deja que dos programas escuchen en el mismo puerto: ahí se pide lo contrario (puerto en exclusiva)
inline void reuseAddr(int fd) { BOOL one = TRUE; ::setsockopt(static_cast<SOCKET>(fd), SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&one), sizeof one); }
inline void noDelay(int fd) { BOOL one = TRUE; ::setsockopt(static_cast<SOCKET>(fd), IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&one), sizeof one); }
inline int pollFds(pollfd* p, size_t n, int ms) { return ::WSAPoll(p, static_cast<ULONG>(n), ms); }
inline bool wouldBlock() { return ::WSAGetLastError() == WSAEWOULDBLOCK; }
inline bool connectPending() { return ::WSAGetLastError() == WSAEWOULDBLOCK; }
inline int sockError(int fd) { int err = 0; int el = sizeof err; ::getsockopt(static_cast<SOCKET>(fd), SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&err), &el); return err; }
inline long sendSome(int fd, const char* p, size_t n) { return ::send(static_cast<SOCKET>(fd), p, static_cast<int>(n), 0); }
inline long recvSome(int fd, char* p, size_t n) { return ::recv(static_cast<SOCKET>(fd), p, static_cast<int>(n), 0); }

// --- archivos: Windows guarda las rutas en UTF-16; la Freon las lleva en UTF-8
inline std::wstring wide(const std::string& s) {
    if (s.empty()) return std::wstring();
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0'); MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n); return w;
}
inline std::string narrow(const std::wstring& w) {
    if (w.empty()) return std::string();
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(n), '\0'); WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), &s[0], n, nullptr, nullptr); return s;
}
inline int fsync(int fd) { return ::_commit(fd); }
// renombrar sustituyendo el archivo que ya hubiera (en Windows, std::rename falla si el destino existe)
inline int rename(const char* from, const char* to) { return MoveFileExW(wide(from).c_str(), wide(to).c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 0 : -1; }
inline int truncateFd(int fd, uint64_t size) { return ::_chsize_s(fd, static_cast<long long>(size)); }
inline int seek(std::FILE* f, uint64_t pos) { return ::_fseeki64(f, static_cast<long long>(pos), SEEK_SET); }   // tomas de más de 2 GB
inline void localTime(const std::time_t* t, std::tm* out) { ::localtime_s(out, t); }
// consola en UTF-8 (las tildes de los mensajes)
inline void consoleInit() { SetConsoleOutputCP(CP_UTF8); }
#else
inline void netInit() {}
inline int openSocket(int family, int type, int proto) { return ::socket(family, type, proto); }
inline int acceptSocket(int lis) { return ::accept(lis, nullptr, nullptr); }
inline void closeSocket(int fd) { ::close(fd); }
inline void nonBlocking(int fd) { fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK); }
inline void reuseAddr(int fd) { int one = 1; setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one); }
inline void noDelay(int fd) { int one = 1; setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one); }
inline int pollFds(pollfd* p, size_t n, int ms) { return ::poll(p, static_cast<nfds_t>(n), ms); }
inline bool wouldBlock() { return errno == EAGAIN || errno == EWOULDBLOCK; }
inline bool connectPending() { return errno == EINPROGRESS; }
inline int sockError(int fd) { int err = 0; socklen_t el = sizeof err; getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &el); return err; }
inline long sendSome(int fd, const char* p, size_t n) {
#ifdef MSG_NOSIGNAL
    return ::send(fd, p, n, MSG_NOSIGNAL);
#else
    return ::send(fd, p, n, 0);
#endif
}
inline long recvSome(int fd, char* p, size_t n) { return ::recv(fd, p, n, 0); }
inline int fsync(int fd) { return ::fsync(fd); }
inline int rename(const char* from, const char* to) { return std::rename(from, to); }
inline int truncateFd(int fd, uint64_t size) { return ::ftruncate(fd, static_cast<off_t>(size)); }
inline int seek(std::FILE* f, uint64_t pos) { return std::fseek(f, static_cast<long>(pos), SEEK_SET); }
inline void localTime(const std::time_t* t, std::tm* out) { ::localtime_r(t, out); }
inline void consoleInit() {}
#endif

}  // namespace plat
