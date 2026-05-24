/* Snake game — Web version derived from the Java/lanterna original
 * Compile: gcc snake_java_web.c -o snake_java_web
 * Run:     ./snake_java_web
 * Play:    http://localhost:5105
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <signal.h>
#include <time.h>

#define PORT 5105
#define BUFSIZE 65536

#define HDR_404 "HTTP/1.1 404 Not Found\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\n404 Not Found\n"

/* ── embedded HTML/JS/CSS (Java/lanterna inspired) ── */
static const char *HTML_PAGE =
    "<!DOCTYPE html>\n"
    "<html lang=\"zh-CN\">\n"
    "<head>\n"
    "<meta charset=\"UTF-8\">\n"
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
    "<title>Snake — Java Edition</title>\n"
    "<style>\n"
    "  *{margin:0;padding:0;box-sizing:border-box;}\n"
    "  body{background:#1c1c1e;display:flex;justify-content:center;align-items:center;min-height:100vh;\n"
    "       font-family:'Segoe UI','DejaVu Sans',sans-serif;user-select:none;}\n"
    "  .game-wrap{text-align:center;}\n"
    "  canvas{display:block;margin:0 auto;border:2px solid #ff9500;border-radius:8px;background:#2c2c2e;}\n"
    "  .info{color:#aeaeb2;margin-top:10px;font-size:14px;}\n"
    "  .info span{color:#ff9500;}\n"
    "  .subtitle{color:#636366;font-size:11px;margin-top:4px;}\n"
    "  @media(max-width:600px){canvas{width:100vw;height:auto;}}\n"
    "</style>\n"
    "</head>\n"
    "<body>\n"
    "<div class=\"game-wrap\">\n"
    "  <canvas id=\"gc\"></canvas>\n"
    "  <div class=\"info\"><span>&#x2618;</span> WASD / Arrows &nbsp;|&nbsp; <span>Q</span> Quit</div>\n"
    "  <div class=\"subtitle\">Java / lanterna inspired</div>\n"
    "</div>\n"
    "<script>\n"
    "(function(){\n"
    "  /* ── constants (matching Java original) ── */\n"
    "  const COLS=30, ROWS=22, CELL=28;\n"
    "  const W=COLS*CELL, H=ROWS*CELL;\n"
    "  const TICK=120;\n"
    "  const UP={y:-1,x:0}, DOWN={y:1,x:0}, LEFT={y:0,x:-1}, RIGHT={y:0,x:1};\n"
    "  function opp(a,b){return a.y+b.y===0&&a.x+b.x===0;}\n"
    "  function eq(a,b){return a.y===b.y&&a.x===b.x;}\n"
    "\n"
    "  const canvas=document.getElementById('gc');\n"
    "  canvas.width=W; canvas.height=H;\n"
    "  const ctx=canvas.getContext('2d');\n"
    "\n"
    "  /* ── lanterna-inspired palette ── */\n"
    "  const COL={\n"
    "    bg:'#2c2c2e',wall:'#636366',snake:'#30d158',head:'#34c759',food:'#ff453a',\n"
    "    title:'#ff9f0a',text:'#aeaeb2',over:'#ff453a',dim:'#48484a'\n"
    "  };\n"
    "\n"
    "  function fill(c,r,color,radius){\n"
    "    if(radius){\n"
    "      ctx.beginPath();\n"
    "      ctx.roundRect(c*CELL+2,r*CELL+2,CELL-4,CELL-4,radius);\n"
    "      ctx.fillStyle=color;ctx.fill();\n"
    "    } else {\n"
    "      ctx.fillStyle=color;\n"
    "      ctx.fillRect(c*CELL+2,r*CELL+2,CELL-4,CELL-4);\n"
    "    }\n"
    "  }\n"
    "\n"
    "  function drawBorder(){\n"
    "    ctx.fillStyle=COL.wall;\n"
    "    for(let x=0;x<COLS;x++){\n"
    "      ctx.fillRect(x*CELL,0,CELL,3);\n"
    "      ctx.fillRect(x*CELL,(ROWS-1)*CELL,CELL,3);\n"
    "    }\n"
    "    for(let y=0;y<ROWS;y++){\n"
    "      ctx.fillRect(0,y*CELL,3,CELL);\n"
    "      ctx.fillRect((COLS-1)*CELL-3,y*CELL,3,CELL);\n"
    "    }\n"
    "    /* corner squares for terminal feel */\n"
    "    ctx.fillStyle=COL.bg;\n"
    "    [[0,0],[COLS-1,0],[0,ROWS-1],[COLS-1,ROWS-1]].forEach(([cx,cy]) =>\n"
    "      ctx.fillRect(cx*CELL,cy*CELL,CELL,CELL));\n"
    "  }\n"
    "\n"
    "  function drawText(text,x,y,color,size){\n"
    "    ctx.fillStyle=color||COL.text;\n"
    "    ctx.font=(size||20)+'px \"Segoe UI\",\"DejaVu Sans\",sans-serif';\n"
    "    ctx.textAlign='center';ctx.textBaseline='middle';\n"
    "    ctx.fillText(text,x,y);\n"
    "  }\n"
    "\n"
    "  function showMenu(){\n"
    "    ctx.fillStyle=COL.bg;ctx.fillRect(0,0,W,H);\n"
    "    drawBorder();\n"
    "    drawText('S N A K E',W/2,H/3,COL.title,34);\n"
    "    drawText('1. Start Game',W/2,H/2,COL.text,22);\n"
    "    drawText('2. Quit',W/2,H/2+32,COL.text,22);\n"
    "    drawText('WASD / Arrows  |  Q to quit',W/2,H-40,COL.dim,14);\n"
    "  }\n"
    "\n"
    "  function showGameOver(score){\n"
    "    ctx.fillStyle=COL.bg;ctx.fillRect(0,0,W,H);\n"
    "    drawText('GAME OVER!',W/2,H/3,COL.over,30);\n"
    "    drawText('Score: '+score,W/2,H/2,COL.title,24);\n"
    "    drawText('Click or press key to restart',W/2,H/2+50,COL.dim,14);\n"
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
    "    fill(body[0].x,body[0].y,COL.head,4);\n"
    "    fill(food.x,food.y,COL.food,4);\n"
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

    printf("\n  \033[1;33mSnake (Java Edition) Web Server\033[0m running on http://0.0.0.0:%d\n", PORT);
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
