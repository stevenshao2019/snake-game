/* Snake game — Web version derived from the FreeBASIC original
 * Compile: gcc snake_basic_web.c -o snake_basic_web
 * Run:     ./snake_basic_web
 * Play:    http://localhost:5103
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <signal.h>
#include <time.h>

#define PORT 5103
#define BUFSIZE 65536

#define HDR_404 "HTTP/1.1 404 Not Found\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\n404 Not Found\n"

/* ── embedded HTML/JS/CSS page (BASIC retro edition) ── */
static const char *HTML_PAGE =
    "<!DOCTYPE html>\n"
    "<html lang=\"zh-CN\">\n"
    "<head>\n"
    "<meta charset=\"UTF-8\">\n"
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
    "<title>Snake — BASIC Edition</title>\n"
    "<style>\n"
    "  *{margin:0;padding:0;box-sizing:border-box;}\n"
    "  body{background:#0a0a0a;display:flex;justify-content:center;align-items:center;min-height:100vh;\n"
    "       font-family:'Courier New','DejaVu Sans Mono',monospace;user-select:none;}\n"
    "  .game-wrap{text-align:center;}\n"
    "  canvas{display:block;margin:0 auto;border:3px solid #33ff33;border-radius:0;background:#000;}\n"
    "  .info{color:#33ff33;margin-top:10px;font-size:14px;font-family:'Courier New',monospace;}\n"
    "  .info span{color:#33ff33;font-weight:bold;}\n"
    "  .subtitle{color:#33ff33;font-size:11px;margin-top:4px;opacity:.6;}\n"
    "  @media(max-width:600px){canvas{width:100vw;height:auto;}}\n"
    "</style>\n"
    "</head>\n"
    "<body>\n"
    "<div class=\"game-wrap\">\n"
    "  <canvas id=\"gc\"></canvas>\n"
    "  <div class=\"info\"><span>&gt;</span> WASD / Arrows &nbsp;|&nbsp; <span>Q</span> Quit</div>\n"
    "  <div class=\"subtitle\">Retro BASIC Edition - 1980s style</div>\n"
    "</div>\n"
    "<script>\n"
    "(function(){\n"
    "  /* ── constants ── */\n"
    "  const COLS=30, ROWS=22, CELL=28;\n"
    "  const W=COLS*CELL, H=ROWS*CELL;\n"
    "  const TICK=130;\n"
    "  const UP={y:-1,x:0}, DOWN={y:1,x:0}, LEFT={y:0,x:-1}, RIGHT={y:0,x:1};\n"
    "  function opp(a,b){return a.y+b.y===0&&a.x+b.x===0;}\n"
    "  function eq(a,b){return a.y===b.y&&a.x===b.x;}\n"
    "\n"
    "  const canvas=document.getElementById('gc');\n"
    "  canvas.width=W; canvas.height=H;\n"
    "  const ctx=canvas.getContext('2d');\n"
    "\n"
    "  /* ── CRTC phosphor-green palette ── */\n"
    "  const COL={\n"
    "    bg:'#000000',wall:'#0a5f0a',snake:'#22cc33',head:'#33ff33',food:'#ff3333',\n"
    "    title:'#33ff33',text:'#33ff33',over:'#ff3333',dim:'#0a3f0a'\n"
    "  };\n"
    "\n"
    "  function fill(c,r,color){\n"
    "    ctx.fillStyle=color;\n"
    "    ctx.fillRect(c*CELL+2,r*CELL+2,CELL-4,CELL-4);\n"
    "    if(color===COL.head||color===COL.snake){\n"
    "      ctx.fillStyle='rgba(51,255,51,0.12)';\n"
    "      ctx.fillRect(c*CELL,r*CELL,CELL,CELL);\n"
    "    }\n"
    "  }\n"
    "\n"
    "  function drawBorder(){\n"
    "    ctx.fillStyle=COL.wall;\n"
    "    for(let x=0;x<COLS;x++){\n"
    "      ctx.fillRect(x*CELL,0,CELL,2);ctx.fillRect(x*CELL,(ROWS-1)*CELL,CELL,2);\n"
    "      ctx.fillRect(x*CELL,0,2,CELL);ctx.fillRect((COLS-1)*CELL-2,0,2,CELL);\n"
    "    }\n"
    "    for(let y=0;y<ROWS;y++){\n"
    "      ctx.fillRect(0,y*CELL,2,CELL);ctx.fillRect((COLS-1)*CELL-2,y*CELL,2,CELL);\n"
    "    }\n"
    "    /* extra CRT scanline effect */\n"
    "    ctx.fillStyle='rgba(0,0,0,0.06)';\n"
    "    for(let y=0;y<ROWS;y+=2)\n"
    "      ctx.fillRect(0,y*CELL,W,CELL);\n"
    "  }\n"
    "\n"
    "  function drawText(text,x,y,color,size){\n"
    "    ctx.fillStyle=color||COL.text;\n"
    "    ctx.font=(size||20)+'px \"Courier New\",\"DejaVu Sans Mono\",monospace';\n"
    "    ctx.textAlign='center';ctx.textBaseline='middle';\n"
    "    ctx.fillText(text,x,y);\n"
    "  }\n"
    "\n"
    "  /* ── screens ── */\n"
    "  function showMenu(){\n"
    "    ctx.fillStyle=COL.bg;ctx.fillRect(0,0,W,H);\n"
    "    drawBorder();\n"
    "    drawText('S N A K E',W/2,H/3-10,COL.title,34);\n"
    "    drawText('1. Start Game',W/2,H/2-10,COL.text,20);\n"
    "    drawText('2. Quit',W/2,H/2+20,COL.text,20);\n"
    "    drawText('WASD / Arrows to move',W/2,H-40,COL.dim,13);\n"
    "  }\n"
    "\n"
    "  function showGameOver(score){\n"
    "    ctx.fillStyle=COL.bg;ctx.fillRect(0,0,W,H);\n"
    "    drawText('GAME OVER!',W/2,H/3,COL.over,28);\n"
    "    drawText('Score: '+score,W/2,H/2,COL.text,24);\n"
    "    drawText('Press 1 or click to restart',W/2,H/2+50,COL.dim,14);\n"
    "  }\n"
    "\n"
    "  function spawnFood(body){\n"
    "    let p;\n"
    "    do{p={y:1+Math.random()*(ROWS-2)|0,x:1+Math.random()*(COLS-2)|0};}\n"
    "    while(body.some(b=>eq(b,p)));\n"
    "    return p;\n"
    "  }\n"
    "\n"
    "  let state='menu', body, dir, lastDir, food, score;\n"
    "  let lastTick=0, frameId=null;\n"
    "\n"
    "  function initGame(){\n"
    "    const cy=ROWS/2|0,cx=COLS/2|0;\n"
    "    body=[];\n"
    "    for(let i=0;i<3;i++)body.push({y:cy,x:cx+i});\n"
    "    dir=LEFT;lastDir=LEFT;score=0;\n"
    "    food=spawnFood(body);\n"
    "    state='playing';\n"
    "    lastTick=performance.now();\n"
    "  }\n"
    "\n"
    "  function render(){\n"
    "    ctx.fillStyle=COL.bg;ctx.fillRect(0,0,W,H);\n"
    "    drawBorder();\n"
    "    for(let i=1;i<body.length;i++)fill(body[i].x,body[i].y,COL.snake);\n"
    "    fill(body[0].x,body[0].y,COL.head);\n"
    "    fill(food.x,food.y,COL.food);\n"
    "    drawText('Score: '+score,W/2,H-14,COL.text,15);\n"
    "  }\n"
    "\n"
    "  function tick(){\n"
    "    if(state!=='playing')return;\n"
    "    const now=performance.now();\n"
    "    if(now-lastTick<TICK){frameId=requestAnimationFrame(tick);return;}\n"
    "    lastTick=now;\n"
    "\n"
    "    const head=body[0];\n"
    "    const ny=head.y+dir.y,nx=head.x+dir.x;\n"
    "\n"
    "    if(ny<1||ny>=ROWS-1||nx<1||nx>=COLS-1||body.some(b=>eq(b,{y:ny,x:nx}))){\n"
    "      state='over';showGameOver(score);return;\n"
    "    }\n"
    "\n"
    "    const newHead={y:ny,x:nx};\n"
    "    body.unshift(newHead);\n"
    "    const ate=eq(newHead,food);\n"
    "    if(ate){score++;food=spawnFood(body);}\n"
    "    else body.pop();\n"
    "    lastDir=dir;\n"
    "\n"
    "    render();\n"
    "    frameId=requestAnimationFrame(tick);\n"
    "  }\n"
    "\n"
    "  /* ── input (BASIC-style: 1=start, 2=quit) ── */\n"
    "  document.addEventListener('keydown',function(e){\n"
    "    const k=e.key;\n"
    "    if(state==='menu'){\n"
    "      if(k==='2'||k==='q'||k==='Escape')return;\n"
    "      initGame();render();frameId=requestAnimationFrame(tick);return;\n"
    "    }\n"
    "    if(state==='over'){\n"
    "      if(k==='2'||k==='q'||k==='Escape'){state='menu';showMenu();return;}\n"
    "      initGame();render();frameId=requestAnimationFrame(tick);return;\n"
    "    }\n"
    "    if(k==='q'||k==='Q'){state='menu';showMenu();cancelAnimationFrame(frameId);return;}\n"
    "    const nd=(k==='w'||k==='ArrowUp')?UP:\n"
    "             (k==='s'||k==='ArrowDown')?DOWN:\n"
    "             (k==='a'||k==='ArrowLeft')?LEFT:\n"
    "             (k==='d'||k==='ArrowRight')?RIGHT:null;\n"
    "    if(nd&&!opp(nd,lastDir)){e.preventDefault();dir=nd;}\n"
    "  });\n"
    "\n"
    "  canvas.addEventListener('click',function(){\n"
    "    if(state==='menu'){initGame();render();frameId=requestAnimationFrame(tick);}\n"
    "    else if(state==='over'){initGame();render();frameId=requestAnimationFrame(tick);}\n"
    "  });\n"
    "\n"
    "  showMenu();\n"
    "})();\n"
    "</script>\n"
    "</body>\n"
    "</html>\n";

/* ── HTTP handler ── */
static void handle_client(int fd) {
    char buf[BUFSIZE];
    int n = (int)recv(fd, buf, sizeof(buf) - 1, 0);
    if (n <= 0) { close(fd); return; }
    buf[n] = '\0';

    char method[16] = {0}, path[256] = {0};
    sscanf(buf, "%15s %255s", method, path);

    if (strcmp(path, "/") == 0) {
        char resp[BUFSIZE];
        int len = snprintf(resp, sizeof(resp),
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html; charset=utf-8\r\n"
            "Connection: close\r\n"
            "Content-Length: %zu\r\n"
            "\r\n"
            "%s",
            strlen(HTML_PAGE), HTML_PAGE);
        send(fd, resp, len, 0);
    } else {
        send(fd, HDR_404, strlen(HDR_404), 0);
    }
    close(fd);
}

static volatile int keep_running = 1;
static void handle_signal(int sig) {
    (void)sig;
    keep_running = 0;
}

/* ── main ── */
int main(void) {
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    signal(SIGPIPE, SIG_IGN);

    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) { perror("socket"); return 1; }

    int opt = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(srv, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind"); close(srv); return 1;
    }
    if (listen(srv, 5) < 0) {
        perror("listen"); close(srv); return 1;
    }

    printf("\n  \033[1;32mSnake (BASIC Edition) Web Server\033[0m running on http://0.0.0.0:%d\n", PORT);
    printf("  \033[90mPress Ctrl+C to stop\033[0m\n\n");

    while (keep_running) {
        struct sockaddr_in cli;
        socklen_t cli_len = sizeof(cli);
        int fd = accept(srv, (struct sockaddr*)&cli, &cli_len);
        if (fd < 0) {
            if (keep_running) perror("accept");
            continue;
        }
        handle_client(fd);
    }

    close(srv);
    printf("\nServer stopped.\n");
    return 0;
}
