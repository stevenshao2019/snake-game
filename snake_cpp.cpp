/* Snake game — C++ (HTTP server) version
 * Compile: g++ -std=c++11 -pthread -o snake_cpp snake_cpp.cpp
 * Run:     ./snake_cpp
 * Play:    http://localhost:5123
 */
#include <iostream>
#include <string>
#include <sstream>
#include <thread>
#include <cstring>
#include <csignal>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

static volatile bool keep_running = true;
extern "C" void handle_signal(int) { keep_running = false; }

class ServerSocket {
    int fd_;
public:
    ServerSocket(int port) : fd_(-1) {
        fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
        if (fd_ < 0) throw std::runtime_error("socket");
        int opt = 1;
        ::setsockopt(fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        struct sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port   = htons(port);
        addr.sin_addr.s_addr = INADDR_ANY;
        if (::bind(fd_, (struct sockaddr*)&addr, sizeof(addr)) < 0)
            throw std::runtime_error("bind");
        if (::listen(fd_, 5) < 0)
            throw std::runtime_error("listen");
    }
    ~ServerSocket() { if (fd_ >= 0) ::close(fd_); }
    int accept() {
        struct sockaddr_in cli{};
        socklen_t len = sizeof(cli);
        return ::accept(fd_, (struct sockaddr*)&cli, &len);
    }
};

static void handle_client(int fd) {
    char buf[4096];
    ::recv(fd, buf, sizeof(buf), 0);

    static const std::string PAGE = R"HTML(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Snake -- C++ Edition</title>
<style>
  *{margin:0;padding:0;box-sizing:border-box;}
  body{background:#0c0c0c;display:flex;justify-content:center;align-items:center;min-height:100vh;
       font-family:'Segoe UI','DejaVu Sans',sans-serif;user-select:none;}
  .game-wrap{text-align:center;}
  canvas{display:block;margin:0 auto;border:3px solid #00e5a0;border-radius:6px;background:#0c0c0c;}
  .info{color:#708080;margin-top:10px;font-size:14px;}
  .info span{color:#00e5a0;}
  .subtitle{color:#305050;font-size:11px;margin-top:4px;}
  @media(max-width:600px){canvas{width:100vw;height:auto;}}
</style>
</head>
<body>
<div class="game-wrap">
  <canvas id="gc"></canvas>
  <div class="info"><span>&#x269B;</span> WASD / Arrows | <span>Q</span> Quit</div>
  <div class="subtitle">C++ / std::thread</div>
</div>
<script>
(function(){
  const C=30,R=22,E=28,W=C*E,H=R*E,T=130;
  const U={y:-1,x:0},D={y:1,x:0},L={y:0,x:-1},R2={y:0,x:1};
  function op(a,b){return a.y+b.y===0&&a.x+b.x===0;}
  function eq(a,b){return a.y===b.y&&a.x===b.x;}
  const ca=document.getElementById('gc');ca.width=W;ca.height=H;
  const cx=ca.getContext('2d');
  const CL={bg:'#0c0c0c',wl:'#00e5a0',sk:'#55eeaa',hd:'#00e5a0',
            fd:'#ff6f3c',ti:'#00e5a0',tx:'#708080',ov:'#ff3355',dm:'#204040'};
  function fl(c,r,cl){cx.fillStyle=cl;cx.fillRect(c*E+2,r*E+2,E-4,E-4);}
  function db(){
    cx.fillStyle=CL.wl;
    for(let x=0;x<C;x++){cx.fillRect(x*E,0,E,2);cx.fillRect(x*E,(R-1)*E,E,2);}
    for(let y=0;y<R;y++){cx.fillRect(0,y*E,2,E);cx.fillRect((C-1)*E-2,y*E,2,E);}
    cx.fillStyle=CL.bg;
    [[0,0],[C-1,0],[0,R-1],[C-1,R-1]].forEach(([a,b])=>cx.fillRect(a*E,b*E,E,E));}
  function dt(t,x,y,c,s){cx.fillStyle=c||CL.tx;
    cx.font=(s||20)+'px "Segoe UI","DejaVu Sans",sans-serif';
    cx.textAlign='center';cx.textBaseline='middle';cx.fillText(t,x,y);}
  function sm(){cx.fillStyle=CL.bg;cx.fillRect(0,0,W,H);db();
    dt('S N A K E',W/2,H/3,CL.ti,34);
    dt('1. Start Game',W/2,H/2,CL.tx,22);
    dt('2. Quit',W/2,H/2+30,CL.tx,22);
    dt('WASD / Arrows',W/2,H-40,CL.dm,14);}
  function sg(s){cx.fillStyle=CL.bg;cx.fillRect(0,0,W,H);
    dt('GAME OVER!',W/2,H/3,CL.ov,30);
    dt('Score:'+s,W/2,H/2,CL.ti,24);
    dt('Click to restart',W/2,H/2+50,CL.dm,14);}
  function sf(b){let p;
    do{p={y:1+Math.random()*(R-2)|0,x:1+Math.random()*(C-2)|0};}
    while(b.some(x=>eq(x,p)));return p;}
  let st='menu',bd,di,ld,fd,sc,lt=0,fi=null;
  function ig(){const cy=R/2|0,cx=C/2|0;bd=[];
    for(let i=0;i<3;i++)bd.push({y:cy,x:cx+i});
    di=L;ld=L;sc=0;fd=sf(bd);st='p';lt=performance.now();}
  function re(){cx.fillStyle=CL.bg;cx.fillRect(0,0,W,H);db();
    for(let i=1;i<bd.length;i++)fl(bd[i].x,bd[i].y,CL.sk);
    fl(bd[0].x,bd[0].y,CL.hd);fl(fd.x,fd.y,CL.fd);
    dt('Score:'+sc,W/2,H-14,CL.tx,15);}
  function ti(){
    if(st!=='p')return;const n=performance.now();
    if(n-lt<T){fi=requestAnimationFrame(ti);return;}lt=n;
    const h=bd[0],ny=h.y+di.y,nx=h.x+di.x;
    if(ny<1||ny>=R-1||nx<1||nx>=C-1||bd.some(b=>eq(b,{y:ny,x:nx}))){
      st='o';sg(sc);return;}
    const nh={y:ny,x:nx};bd.unshift(nh);
    const at=eq(nh,fd);if(at){sc++;fd=sf(bd);}else bd.pop();
    ld=di;re();fi=requestAnimationFrame(ti);}
  document.addEventListener('keydown',function(e){
    const k=e.key;
    if(st==='menu'){if(k==='2'||k==='q'||k==='Escape')return;
      ig();re();fi=requestAnimationFrame(ti);return;}
    if(st==='o'){if(k==='2'||k==='q'||k==='Escape'){st='menu';sm();return;}
      ig();re();fi=requestAnimationFrame(ti);return;}
    if(k==='q'||k==='Q'){st='menu';sm();cancelAnimationFrame(fi);return;}
    const nd=(k==='w'||k==='ArrowUp')?U:
             (k==='s'||k==='ArrowDown')?D:
             (k==='a'||k==='ArrowLeft')?L:
             (k==='d'||k==='ArrowRight')?R2:null;
    if(nd&&!op(nd,ld)){e.preventDefault();di=nd;}});
  ca.addEventListener('click',function(){
    if(st==='menu'){ig();re();fi=requestAnimationFrame(ti);}
    else if(st==='o'){ig();re();fi=requestAnimationFrame(ti);}});
  sm();
})();
</script>
</body>
</html>
)HTML";

    std::ostringstream resp;
    resp << "HTTP/1.1 200 OK\r\n"
         << "Content-Type: text/html; charset=utf-8\r\n"
         << "Connection: close\r\n"
         << "Content-Length: " << PAGE.size() << "\r\n"
         << "\r\n"
         << PAGE;
    std::string data = resp.str();
    ::send(fd, data.data(), data.size(), 0);
    ::close(fd);
}

int main() {
    std::signal(SIGINT,  handle_signal);
    std::signal(SIGTERM, handle_signal);
    std::signal(SIGPIPE, SIG_IGN);

    try {
        ServerSocket srv(5123);
        std::cout << "\n  \033[1;32mSnake (C++ Edition)\033[0m on http://0.0.0.0:5123\n"
                  << "  \033[90mPress Ctrl+C to stop\033[0m\n\n";

        while (keep_running) {
            int fd = srv.accept();
            if (fd < 0) continue;
            std::thread(handle_client, fd).detach();
        }
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    std::cout << "\nServer stopped.\n";
    return 0;
}
