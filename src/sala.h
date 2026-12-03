// sala.h — ensayo en red: dos Freon conectadas que suenan igual.
//
// No viaja audio: viajan los cambios de parámetros, las notas y el reloj, y cada máquina genera el sonido.
// Una hace de anfitriona (escucha en un puerto) y la otra se une a su dirección; las dos llevan el mismo código de sala.
// Conexión TCP con líneas de texto:
//   hi <código> <versión> <nombre>     saludo (si el código no coincide, se cierra)
//   m <estado> <d1> <d2>               MIDI (notas, reloj): lo inyecta este hilo directamente en el audio
//   ping <t> / pong <t>                para medir el retardo
//   el resto (set, sset, state, bpm)   lo atiende el hilo de control (Control::salaIn)
// Todo el trabajo de red va en su propio hilo: el hilo de control y el de MIDI solo dejan mensajes en colas.
#pragma once
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace sala {

constexpr int kVer = 1;

class Link {
public:
    // mode: 0 apagado, 1 anfitrión (escucha en port), 2 unirse a host:port
    std::function<void(unsigned char, unsigned char, unsigned char)> onMidi;   // (hilo de red)
    std::function<bool(unsigned char&, unsigned char&, unsigned char&)> takeMidi;   // MIDI local para mandar (hilo de red)

    ~Link() { stop(); }
    void start(int mode, const std::string& host, int port, const std::string& code, const std::string& name) {
        stop();
        mode_ = mode; host_ = host; port_ = port; code_ = code; name_ = name;
        if (mode_ == 0) { setStatus("off", ""); return; }
        quit_ = false; th_ = std::thread([this] { run(); });
    }
    void stop() {
        quit_ = true; if (th_.joinable()) th_.join();
        closeFd(peer_); closeFd(lis_); connected_ = false; greeted_ = false; mode_ = 0;
    }
    bool connected() const { return connected_.load(); }
    int mode() const { return mode_; }
    void send(const std::string& line) {   // (cualquier hilo) — solo si hay alguien al otro lado
        if (!connected_.load()) return;
        std::lock_guard<std::mutex> lk(outMx_); if (outQ_.size() < 20000) outQ_.push_back(line);
    }
    std::vector<std::string> takeIn() { std::lock_guard<std::mutex> lk(inMx_); std::vector<std::string> v; v.swap(inQ_); return v; }
    // estado para la pantalla
    std::string status() const { std::lock_guard<std::mutex> lk(stMx_); return st_; }
    std::string peerName() const { std::lock_guard<std::mutex> lk(stMx_); return peerName_; }
    float rttMs() const { return rtt_.load(); }
    unsigned statusGen() const { return gen_.load(); }

private:
    int mode_ = 0, port_ = 8090; std::string host_, code_, name_;
    std::thread th_; std::atomic<bool> quit_{true}, connected_{false};
    int lis_ = -1, peer_ = -1; bool greeted_ = false; std::string rbuf_, wbuf_;
    std::mutex outMx_, inMx_; std::vector<std::string> outQ_, inQ_;
    mutable std::mutex stMx_; std::string st_ = "off", peerName_; std::atomic<float> rtt_{0}; std::atomic<unsigned> gen_{0};

    static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
    static void closeFd(int& fd) { if (fd >= 0) { ::close(fd); fd = -1; } }
    void setStatus(const std::string& s, const std::string& peer) {
        { std::lock_guard<std::mutex> lk(stMx_); if (st_ == s && peerName_ == peer) return; st_ = s; peerName_ = peer; }
        gen_.fetch_add(1);
    }
    static void tune(int fd) {
        int one = 1; setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
#ifdef SO_NOSIGPIPE
        setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
        fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
    }
    bool listenOn() {
        lis_ = ::socket(AF_INET, SOCK_STREAM, 0); if (lis_ < 0) return false;
        int one = 1; setsockopt(lis_, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
        sockaddr_in a{}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_ANY); a.sin_port = htons(static_cast<uint16_t>(port_));
        if (::bind(lis_, reinterpret_cast<sockaddr*>(&a), sizeof a) < 0 || ::listen(lis_, 2) < 0) { closeFd(lis_); return false; }
        fcntl(lis_, F_SETFL, fcntl(lis_, F_GETFL, 0) | O_NONBLOCK);
        return true;
    }
    bool dial() {
        addrinfo hints{}, *res = nullptr; hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
        if (getaddrinfo(host_.c_str(), std::to_string(port_).c_str(), &hints, &res) != 0 || !res) return false;
        const int fd = ::socket(res->ai_family, res->ai_socktype, res->ai_protocol);
        if (fd < 0) { freeaddrinfo(res); return false; }
        fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
        int r = ::connect(fd, res->ai_addr, res->ai_addrlen); freeaddrinfo(res);
        if (r < 0 && errno != EINPROGRESS) { ::close(fd); return false; }
        pollfd p{fd, POLLOUT, 0};
        if (r < 0 && (::poll(&p, 1, 3000) <= 0 || !(p.revents & POLLOUT))) { ::close(fd); return false; }
        int err = 0; socklen_t el = sizeof err; getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &el); if (err) { ::close(fd); return false; }
        peer_ = fd; tune(peer_); return true;
    }
    void dropPeer(const char* why) {
        if (peer_ >= 0) std::printf("Sala: conexión cerrada (%s)\n", why);
        closeFd(peer_); connected_ = false; greeted_ = false; rbuf_.clear(); wbuf_.clear();
        { std::lock_guard<std::mutex> lk(outMx_); outQ_.clear(); }
        setStatus(mode_ == 1 ? "waiting" : (why_.empty() ? std::string("connecting") : "retrying: " + why_), "");
    }
    std::string why_;   // por qué se cortó la última vez (para la pantalla, en inglés)
    void raw(const std::string& line) { wbuf_ += line; wbuf_ += '\n'; }
    void onLine(const std::string& l) {
        if (!greeted_) {
            // hi <código> <versión> <nombre>
            char code[128] = {}, nm[128] = {}; int ver = 0;
            if (std::sscanf(l.c_str(), "hi %127s %d %127[^\n]", code, &ver, nm) < 2 || code_ != code) { why_ = "the session codes don't match"; raw("bye code"); flush(); dropPeer("código de sala distinto"); return; }
            if (ver != kVer) { why_ = "the other Freon has another version"; raw("bye version"); flush(); dropPeer("otra versión de la Freon"); return; }
            why_.clear();
            greeted_ = true; connected_ = true; setStatus("connected", nm);
            std::printf("Sala: conectada con «%s»\n", nm);
            std::lock_guard<std::mutex> lk(inMx_); inQ_.push_back("joined");   // el anfitrión manda su estado
            return;
        }
        if (l.size() > 2 && l[0] == 'm' && l[1] == ' ') {
            int a = 0, b = 0, c = 0; if (std::sscanf(l.c_str() + 2, "%d %d %d", &a, &b, &c) == 3 && onMidi) onMidi(static_cast<unsigned char>(a), static_cast<unsigned char>(b), static_cast<unsigned char>(c));
            return;
        }
        if (l.rfind("ping ", 0) == 0) { raw("pong " + l.substr(5)); return; }
        if (l.rfind("pong ", 0) == 0) { const double t = std::atof(l.c_str() + 5); rtt_ = static_cast<float>((now() - t) * 1000.0); return; }
        if (l.rfind("bye", 0) == 0) {
            const std::string r = l.size() > 4 ? l.substr(4) : "";
            why_ = r == "code" ? "the session codes don't match" : r == "version" ? "the other Freon has another version" : r == "busy" ? "someone else is already connected" : "the other Freon left";
            dropPeer(r.c_str()); return; }
        std::lock_guard<std::mutex> lk(inMx_); if (inQ_.size() < 20000) inQ_.push_back(l);
    }
    void flush() {
        while (!wbuf_.empty() && peer_ >= 0) {
#ifdef MSG_NOSIGNAL
            const ssize_t n = ::send(peer_, wbuf_.data(), wbuf_.size(), MSG_NOSIGNAL);
#else
            const ssize_t n = ::send(peer_, wbuf_.data(), wbuf_.size(), 0);
#endif
            if (n > 0) { wbuf_.erase(0, static_cast<size_t>(n)); continue; }
            if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
            dropPeer("error al enviar"); return;
        }
        if (wbuf_.size() > (8u << 20)) dropPeer("el otro lado no recibe");
    }
    void run() {
        greeted_ = false; connected_ = false; rbuf_.clear(); wbuf_.clear(); why_.clear(); rtt_ = 0;   // nada de la conexión anterior (pulsar Host o Join otra vez)
        { std::lock_guard<std::mutex> lk(outMx_); outQ_.clear(); }
        if (mode_ == 1) {
            if (!listenOn()) { setStatus("error: port " + std::to_string(port_) + " busy", ""); std::printf("Sala: no puedo escuchar en el puerto %d\n", port_); return; }
            setStatus("waiting", ""); std::printf("Sala: esperando en el puerto %d\n", port_);
        } else setStatus("connecting", "");
        double nextDial = 0, nextPing = 0;
        while (!quit_) {
            const double t = now();
            if (peer_ < 0) {
                if (mode_ == 2 && t >= nextDial) {
                    nextDial = t + 2.0;
                    if (dial()) { std::printf("Sala: conectando con %s:%d\n", host_.c_str(), port_); raw("hi " + code_ + " " + std::to_string(kVer) + " " + name_); }
                }
                if (mode_ == 1) {
                    const int fd = ::accept(lis_, nullptr, nullptr);
                    if (fd >= 0) { peer_ = fd; tune(peer_); raw("hi " + code_ + " " + std::to_string(kVer) + " " + name_); }
                }
                if (peer_ < 0) { unsigned char a, b, c; if (takeMidi) while (takeMidi(a, b, c)) {} std::this_thread::sleep_for(std::chrono::milliseconds(20)); continue; }
            } else if (mode_ == 1) {   // ya hay alguien: un segundo que llame se rechaza
                const int fd = ::accept(lis_, nullptr, nullptr); if (fd >= 0) { const char m[] = "bye busy\n"; (void)!::write(fd, m, sizeof m - 1); ::close(fd); }
            }
            // MIDI local → al otro lado, en cuanto llega (cada 1 ms como mucho)
            if (takeMidi) {   // sin nadie al otro lado se tira (al conectar no deben llegar notas viejas)
                unsigned char a, b, c; int n = 0;
                while (n++ < 512 && takeMidi(a, b, c)) if (connected_) raw("m " + std::to_string(a) + " " + std::to_string(b) + " " + std::to_string(c));
            }
            { std::vector<std::string> q; { std::lock_guard<std::mutex> lk(outMx_); q.swap(outQ_); } for (auto& s : q) raw(s); }
            if (connected_ && t >= nextPing) { nextPing = t + 1.0; char b[48]; std::snprintf(b, sizeof b, "ping %.6f", t); raw(b); }
            flush(); if (peer_ < 0) continue;
            pollfd p{peer_, POLLIN, 0};
            const int r = ::poll(&p, 1, 1);
            if (r > 0 && (p.revents & (POLLIN | POLLHUP | POLLERR))) {
                char buf[16384]; const ssize_t n = ::recv(peer_, buf, sizeof buf, 0);
                if (n == 0) { dropPeer("el otro lado se ha ido"); continue; }
                if (n < 0) { if (errno != EAGAIN && errno != EWOULDBLOCK) dropPeer("error al recibir"); continue; }
                rbuf_.append(buf, static_cast<size_t>(n));
                size_t s = 0, e;
                while ((e = rbuf_.find('\n', s)) != std::string::npos) { std::string line = rbuf_.substr(s, e - s); s = e + 1; if (!line.empty() && line.back() == '\r') line.pop_back(); onLine(line); if (peer_ < 0) break; }
                if (peer_ >= 0) rbuf_.erase(0, s);
                if (rbuf_.size() > (16u << 20)) dropPeer("línea demasiado larga");
            }
        }
        if (peer_ >= 0) { raw("bye off"); flush(); }
        closeFd(peer_); closeFd(lis_); connected_ = false; setStatus("off", "");
    }
};

}  // namespace sala
