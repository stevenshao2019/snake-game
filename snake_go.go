/* Snake game — Go (HTTP server) version
 * Run: go run snake_go.go   (or: go build -o snake_go && ./snake_go)
 * Play: http://localhost:5109
 */
package main

import (
	"fmt"
	"log"
	"net/http"
	"os"
	"os/signal"
	"syscall"
)

const page = `<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Snake — Go Edition</title>
<style>
  *{margin:0;padding:0;box-sizing:border-box;}
  body{background:#0f1923;display:flex;justify-content:center;align-items:center;min-height:100vh;
       font-family:'Segoe UI','DejaVu Sans',sans-serif;user-select:none;}
  .game-wrap{text-align:center;}
  canvas{display:block;margin:0 auto;border:3px solid #00add8;border-radius:6px;background:#0f1923;}
  .info{color:#8098a8;margin-top:10px;font-size:14px;}
  .info span{color:#00add8;}
  .subtitle{color:#506878;font-size:11px;margin-top:4px;}
  .gopher{color:#00add8;font-size:32px;margin-bottom:6px;}
  @media(max-width:600px){canvas{width:100vw;height:auto;}}
</style>
</head>
<body>
<div class="game-wrap">
  <div class="gopher">&curren;&curren;&curren;</div>
  <canvas id="gc"></canvas>
  <div class="info"><span>&#x26A1;</span> WASD / Arrows &nbsp;|&nbsp; <span>Q</span> Quit</div>
  <div class="subtitle">Go / goroutine inspired</div>
</div>
<script>
(function(){
  const COLS=30, ROWS=22, CELL=28;
  const W=COLS*CELL, H=ROWS*CELL;
  const TICK=130;
  const UP={y:-1,x:0}, DOWN={y:1,x:0}, LEFT={y:0,x:-1}, RIGHT={y:0,x:1};
  function opp(a,b){return a.y+b.y===0&&a.x+b.x===0;}
  function eq(a,b){return a.y===b.y&&a.x===b.x;}

  const canvas=document.getElementById('gc');
  canvas.width=W; canvas.height=H;
  const ctx=canvas.getContext('2d');

  const COL={
    bg:'#0f1923',wall:'#00add8',snake:'#7fdbf3',head:'#00add8',food:'#ff6f3c',
    title:'#00add8',text:'#8098a8',over:'#ff4136',dim:'#2d4a5e'
  };

  function fill(c,r,color){ctx.fillStyle=color;ctx.fillRect(c*CELL+2,r*CELL+2,CELL-4,CELL-4);}

  function drawBorder(){
    ctx.fillStyle=COL.wall;
    for(let x=0;x<COLS;x++){
      ctx.fillRect(x*CELL,0,CELL,2);ctx.fillRect(x*CELL,(ROWS-1)*CELL,CELL,2);
    }
    for(let y=0;y<ROWS;y++){
      ctx.fillRect(0,y*CELL,2,CELL);ctx.fillRect((COLS-1)*CELL-2,y*CELL,2,CELL);
    }
  }

  function drawText(text,x,y,color,size){
    ctx.fillStyle=color||COL.text;
    ctx.font=(size||20)+'px "Segoe UI","DejaVu Sans",sans-serif';
    ctx.textAlign='center';ctx.textBaseline='middle';
    ctx.fillText(text,x,y);
  }

  function showMenu(){
    ctx.fillStyle=COL.bg;ctx.fillRect(0,0,W,H);
    drawBorder();
    drawText('S N A K E',W/2,H/3,COL.title,34);
    drawText('1. Start Game',W/2,H/2,COL.text,22);
    drawText('2. Quit',W/2,H/2+30,COL.text,22);
    drawText('WASD / Arrows to move',W/2,H-40,COL.dim,14);
  }

  function showGameOver(score){
    ctx.fillStyle=COL.bg;ctx.fillRect(0,0,W,H);
    drawText('GAME OVER!',W/2,H/3,COL.over,30);
    drawText('Score: '+score,W/2,H/2,COL.title,24);
    drawText('Click or press key to restart',W/2,H/2+50,COL.dim,14);
  }

  function spawnFood(body){
    let p;
    do{p={y:1+Math.random()*(ROWS-2)|0,x:1+Math.random()*(COLS-2)|0};}
    while(body.some(b=>eq(b,p)));
    return p;
  }

  let state='menu', body, dir, lastDir, food, score;
  let lastTick=0, frameId=null;

  function initGame(){
    const cy=ROWS/2|0,cx=COLS/2|0;
    body=[];
    for(let i=0;i<3;i++)body.push({y:cy,x:cx+i});
    dir=LEFT;lastDir=LEFT;score=0;
    food=spawnFood(body);
    state='playing';
    lastTick=performance.now();
  }

  function render(){
    ctx.fillStyle=COL.bg;ctx.fillRect(0,0,W,H);
    drawBorder();
    for(let i=1;i<body.length;i++)fill(body[i].x,body[i].y,COL.snake);
    fill(body[0].x,body[0].y,COL.head);
    fill(food.x,food.y,COL.food);
    drawText('Score: '+score,W/2,H-14,COL.text,15);
  }

  function tick(){
    if(state!=='playing')return;
    const now=performance.now();
    if(now-lastTick<TICK){frameId=requestAnimationFrame(tick);return;}
    lastTick=now;

    const head=body[0];
    const ny=head.y+dir.y,nx=head.x+dir.x;

    if(ny<1||ny>=ROWS-1||nx<1||nx>=COLS-1||body.some(b=>eq(b,{y:ny,x:nx}))){
      state='over';showGameOver(score);return;
    }

    const newHead={y:ny,x:nx};
    body.unshift(newHead);
    const ate=eq(newHead,food);
    if(ate){score++;food=spawnFood(body);}
    else body.pop();
    lastDir=dir;

    render();
    frameId=requestAnimationFrame(tick);
  }

  document.addEventListener('keydown',function(e){
    const k=e.key;
    if(state==='menu'){
      if(k==='2'||k==='q'||k==='Escape')return;
      initGame();render();frameId=requestAnimationFrame(tick);return;
    }
    if(state==='over'){
      if(k==='2'||k==='q'||k==='Escape'){state='menu';showMenu();return;}
      initGame();render();frameId=requestAnimationFrame(tick);return;
    }
    if(k==='q'||k==='Q'){state='menu';showMenu();cancelAnimationFrame(frameId);return;}
    const nd=(k==='w'||k==='ArrowUp')?UP:
             (k==='s'||k==='ArrowDown')?DOWN:
             (k==='a'||k==='ArrowLeft')?LEFT:
             (k==='d'||k==='ArrowRight')?RIGHT:null;
    if(nd&&!opp(nd,lastDir)){e.preventDefault();dir=nd;}
  });

  canvas.addEventListener('click',function(){
    if(state==='menu'){initGame();render();frameId=requestAnimationFrame(tick);}
    else if(state==='over'){initGame();render();frameId=requestAnimationFrame(tick);}
  });

  showMenu();
})();
</script>
</body>
</html>`

func main() {
	mux := http.NewServeMux()
	mux.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
		if r.URL.Path != "/" {
			http.NotFound(w, r)
			return
		}
		w.Header().Set("Content-Type", "text/html; charset=utf-8")
		fmt.Fprint(w, page)
	})

	port := "5109"

	sig := make(chan os.Signal, 1)
	signal.Notify(sig, syscall.SIGINT, syscall.SIGTERM)

	go func() {
		fmt.Printf("\n  \033[1;36mSnake (Go Edition) Web Server\033[0m running on http://0.0.0.0:%s\n", port)
		fmt.Printf("  \033[90mPress Ctrl+C to stop\033[0m\n\n")
		if err := http.ListenAndServe(":"+port, mux); err != nil {
			log.Fatalf("ListenAndServe: %v", err)
		}
	}()

	<-sig
	fmt.Println("\nServer stopped.")
}
