/* Snake game — Web (HTTP server) version
 * Compile: gcc snake_web.c -o snake_web
 * Run:     ./snake_web
 * Play:    http://localhost:5101
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <signal.h>
#include <time.h>

#define PORT 5102
#define BUFSIZE 65536

/* ── HTTP helpers ── */
#define HDR_OK "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\n\r\n"
#define HDR_404 "HTTP/1.1 404 Not Found\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\n404 Not Found\n"

/* ── static HTML/JS/CSS page (embedded) ── */
static const char *HTML_PAGE =
    "<!DOCTYPE html>\n"
    "<html lang=\"zh-CN\">\n"
    "<head>\n"
    "<meta charset=\"UTF-8\">\n"
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
    "<title>Snake</title>\n"
    "<style>\n"
    "  *{margin:0;padding:0;box-sizing:border-box;}\n"
    "  body{background:#14141e;display:flex;justify-content:center;align-items:center;min-height:100vh;\n"
    "       font-family:'Segoe UI','DejaVu Sans',sans-serif;user-select:none;}\n"
    "  .game-wrap{text-align:center;}\n"
    "  canvas{display:block;margin:0 auto;border:2px solid #46465a;border-radius:4px;background:#14141e;}\n"
    "  .info{color:#dcdcdc;margin-top:10px;font-size:15px;letter-spacing:.5px;}\n"
    "  .info span{color:#32dc50;}\n"
    "  @media(max-width:600px){canvas{width:100vw;height:auto;}}\n"
    "</style>\n"
    "</head>\n"
    "<body>\n"
    "<div class=\"game-wrap\">\n"
    "  <canvas id=\"gc\"></canvas>\n"
    "  <div class=\"info\"><span>&#9650;&#9664;&#9668;&#9654;</span> WASD / Arrows &nbsp;|&nbsp; <span>Q</span> Quit</div>\n"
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
    "  /* ── colors ── */\n"
    "  const COL={bg:'#14141e',wall:'#46465a',snake:'#32dc50',head:'#1ef03c',food:'#f03c32',\n"
    "             title:'#32c8ff',text:'#dcdcdc',over:'#f03c32'};\n"
    "\n"
    "  /* ── render helpers ── */\n"
    "  function fill(c,r,color){ctx.fillStyle=color;ctx.fillRect(c*CELL+1,r*CELL+1,CELL-2,CELL-2);}\n"
    "\n"
    "  function drawBorder(){\n"
    "    ctx.fillStyle=COL.wall;\n"
    "    for(let x=0;x<COLS;x++){ctx.fillRect(x*CELL,0,CELL,CELL);ctx.fillRect(x*CELL,(ROWS-1)*CELL,CELL,CELL);}\n"
    "    for(let y=0;y<ROWS;y++){ctx.fillRect(0,y*CELL,CELL,CELL);ctx.fillRect((COLS-1)*CELL,y*CELL,CELL,CELL);}\n"
    "  }\n"
    "\n"
    "  function drawText(text,x,y,color,size){\n"
    "    ctx.fillStyle=color||COL.text;\n"
    "    ctx.font=(size||20)+'px \"Segoe UI\",\"DejaVu Sans\",sans-serif';\n"
    "    ctx.textAlign='center';ctx.textBaseline='middle';\n"
    "    ctx.fillText(text,x,y);\n"
    "  }\n"
    "\n"
    "  /* ── screens ── */\n"
    "  function showMenu(){\n"
    "    ctx.fillStyle=COL.bg;ctx.fillRect(0,0,W,H);\n"
    "    drawBorder();\n"
    "    drawText('S N A K E',W/2,H/3,COL.title,32);\n"
    "    drawText('Click to Start',W/2,H/2,COL.text,22);\n"
    "    drawText('Press Q or ESC to Quit',W/2,H/2+40,COL.text,16);\n"
    "  }\n"
    "\n"
    "  function showGameOver(score){\n"
    "    ctx.fillStyle=COL.bg;ctx.fillRect(0,0,W,H);\n"
    "    drawText('GAME OVER!',W/2,H/3-10,COL.over,28);\n"
    "    drawText('Score: '+score,W/2,H/2-10,COL.title,24);\n"
    "    drawText('Click to restart',W/2,H/2+40,COL.text,18);\n"
    "  }\n"
    "\n"
    "  /* ── food spawning ── */\n"
    "  function spawnFood(body){\n"
    "    let p;\n"
    "    do{p={y:1+Math.random()*(ROWS-2)|0,x:1+Math.random()*(COLS-2)|0};}\n"
    "    while(body.some(b=>eq(b,p)));\n"
    "    return p;\n"
    "  }\n"
    "\n"
    "  /* ── game state ── */\n"
    "  let state='menu'; /* menu|playing|over */\n"
    "  let body,dir,lastDir,food,score;\n"
    "  let lastTick=0,frameId=null;\n"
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
    "    /* collisions */\n"
    "    if(ny<1||ny>=ROWS-1||nx<1||nx>=COLS-1||body.some(b=>eq(b,{y:ny,x:nx}))){\n"
    "      state='over';showGameOver(score);return;\n"
    "    }\n"
    "\n"
    "    /* move */\n"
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
    "  /* ── input ── */\n"
    "  document.addEventListener('keydown',function(e){\n"
    "    const k=e.key;\n"
    "    if(state==='menu'){\n"
    "      if(k==='q'||k==='Escape')return;\n"
    "      initGame();render();frameId=requestAnimationFrame(tick);return;\n"
    "    }\n"
    "    if(state==='over'){\n"
    "      if(k==='q'||k==='Escape'){state='menu';showMenu();return;}\n"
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
    "  /* ── start ── */\n"
    "  showMenu();\n"
    "})();\n"
    "</script>\n"
    "</body>\n"
    "</html>\n";

/* ── handle one HTTP client ── */
static void handle_client(int fd) {
    char buf[BUFSIZE];
    int n = (int)recv(fd, buf, sizeof(buf) - 1, 0);
    if (n <= 0) { close(fd); return; }
    buf[n] = '\0';

    /* parse path (naive but sufficient) */
    char method[16] = {0}, path[256] = {0};
    sscanf(buf, "%15s %255s", method, path);

    if (strcmp(path, "/") == 0) {
        /* build full HTTP response */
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

    printf("\n  \033[1;32mSnake Web Server\033[0m running on http://0.0.0.0:%d\n", PORT);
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
