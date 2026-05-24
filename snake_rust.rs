/// Snake game — Rust (HTTP server) version
/// Compile: rustc snake_rust.rs -o snake_rust
/// Run:     ./snake_rust
/// Play:    http://localhost:5119
use std::io::{Read, Write};
use std::net::{TcpListener, TcpStream};
use std::thread;

const PORT: u16 = 5119;

const PAGE: &str = concat!(
    "<!DOCTYPE html>",
    "<html lang=\"zh-CN\">",
    "<head>",
    "<meta charset=\"UTF-8\">",
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">",
    "<title>Snake — Rust Edition</title>",
    "<style>",
    " *{margin:0;padding:0;box-sizing:border-box;}",
    " body{background:#0a0e0f;display:flex;justify-content:center;align-items:center;",
    "  min-height:100vh;font-family:'Segoe UI','DejaVu Sans',sans-serif;user-select:none;}",
    " .game-wrap{text-align:center;}",
    " canvas{display:block;margin:0 auto;border:3px solid #ff6600;",
    "  border-radius:6px;background:#0a0e0f;}",
    " .info{color:#809090;margin-top:10px;font-size:14px;}",
    " .info span{color:#ff6600;}",
    " .subtitle{color:#405050;font-size:11px;margin-top:4px;}",
    "</style></head><body>",
    "<div class=\"game-wrap\">",
    "<canvas id=\"gc\"></canvas>",
    "<div class=\"info\"><span>&#x2699;</span> WASD / Arrows | <span>Q</span> Quit</div>",
    "<div class=\"subtitle\">Rust / std::net::TcpListener</div></div>",
    "<script>",
    "(function(){",
    "const C=30,R=22,E=28,W=C*E,H=R*E,T=130;",
    "const U={y:-1,x:0},D={y:1,x:0},L={y:0,x:-1},R2={y:0,x:1};",
    "function op(a,b){return a.y+b.y===0&&a.x+b.x===0;}",
    "function eq(a,b){return a.y===b.y&&a.x===b.x;}",
    "const ca=document.getElementById('gc');ca.width=W;ca.height=H;",
    "const cx=ca.getContext('2d');",
    "const CL={bg:'#0a0e0f',wl:'#ff6600',sk:'#ff9944',hd:'#ff6600',",
    "  fd:'#33ccff',ti:'#ff6600',tx:'#809090',ov:'#ff3344',dm:'#2a4040'};",
    "function fl(c,r,cl){cx.fillStyle=cl;cx.fillRect(c*E+2,r*E+2,E-4,E-4);}",
    "function db(){",
    "  cx.fillStyle=CL.wl;",
    "  for(let x=0;x<C;x++){cx.fillRect(x*E,0,E,2);cx.fillRect(x*E,(R-1)*E,E,2);}",
    "  for(let y=0;y<R;y++){cx.fillRect(0,y*E,2,E);cx.fillRect((C-1)*E-2,y*E,2,E);}",
    "  cx.fillStyle=CL.bg;",
    "  [[0,0],[C-1,0],[0,R-1],[C-1,R-1]].forEach(([a,b])=>cx.fillRect(a*E,b*E,E,E));}",
    "function dt(t,x,y,c,s){cx.fillStyle=c||CL.tx;",
    "  cx.font=(s||20)+'px \"Segoe UI\",\"DejaVu Sans\",sans-serif';",
    "  cx.textAlign='center';cx.textBaseline='middle';cx.fillText(t,x,y);}",
    "function sm(){cx.fillStyle=CL.bg;cx.fillRect(0,0,W,H);db();",
    "  dt('S N A K E',W/2,H/3,CL.ti,34);",
    "  dt('1. Start Game',W/2,H/2,CL.tx,22);",
    "  dt('2. Quit',W/2,H/2+30,CL.tx,22);",
    "  dt('WASD / Arrows',W/2,H-40,CL.dm,14);}",
    "function sg(s){cx.fillStyle=CL.bg;cx.fillRect(0,0,W,H);",
    "  dt('GAME OVER!',W/2,H/3,CL.ov,30);",
    "  dt('Score:'+s,W/2,H/2,CL.ti,24);",
    "  dt('Click to restart',W/2,H/2+50,CL.dm,14);}",
    "function sf(b){let p;",
    "  do{p={y:1+Math.random()*(R-2)|0,x:1+Math.random()*(C-2)|0};}",
    "  while(b.some(x=>eq(x,p)));return p;}",
    "let st='menu',bd,di,ld,fd,sc,lt=0,fi=null;",
    "function ig(){const cy=R/2|0,cx=C/2|0;bd=[];",
    "  for(let i=0;i<3;i++)bd.push({y:cy,x:cx+i});",
    "  di=L;ld=L;sc=0;fd=sf(bd);st='p';lt=performance.now();}",
    "function re(){cx.fillStyle=CL.bg;cx.fillRect(0,0,W,H);db();",
    "  for(let i=1;i<bd.length;i++)fl(bd[i].x,bd[i].y,CL.sk);",
    "  fl(bd[0].x,bd[0].y,CL.hd);fl(fd.x,fd.y,CL.fd);",
    "  dt('Score:'+sc,W/2,H-14,CL.tx,15);}",
    "function ti(){",
    "  if(st!=='p')return;const n=performance.now();",
    "  if(n-lt<T){fi=requestAnimationFrame(ti);return;}lt=n;",
    "  const h=bd[0],ny=h.y+di.y,nx=h.x+di.x;",
    "  if(ny<1||ny>=R-1||nx<1||nx>=C-1||bd.some(b=>eq(b,{y:ny,x:nx}))){",
    "    st='o';sg(sc);return;}",
    "  const nh={y:ny,x:nx};bd.unshift(nh);",
    "  const at=eq(nh,fd);if(at){sc++;fd=sf(bd);}else bd.pop();",
    "  ld=di;re();fi=requestAnimationFrame(ti);}",
    "document.addEventListener('keydown',function(e){",
    "  const k=e.key;",
    "  if(st==='menu'){if(k==='2'||k==='q'||k==='Escape')return;",
    "    ig();re();fi=requestAnimationFrame(ti);return;}",
    "  if(st==='o'){if(k==='2'||k==='q'||k==='Escape'){st='menu';sm();return;}",
    "    ig();re();fi=requestAnimationFrame(ti);return;}",
    "  if(k==='q'||k==='Q'){st='menu';sm();cancelAnimationFrame(fi);return;}",
    "  const nd=(k==='w'||k==='ArrowUp')?U:",
    "    (k==='s'||k==='ArrowDown')?D:",
    "    (k==='a'||k==='ArrowLeft')?L:",
    "    (k==='d'||k==='ArrowRight')?R2:null;",
    "  if(nd&&!op(nd,ld)){e.preventDefault();di=nd;}});",
    "ca.addEventListener('click',function(){",
    "  if(st==='menu'){ig();re();fi=requestAnimationFrame(ti);}",
    "  else if(st==='o'){ig();re();fi=requestAnimationFrame(ti);}});",
    "sm();})();</script></body></html>"
);

fn handle_client(mut stream: TcpStream) {
    let mut buf = [0u8; 4096];
    let _ = stream.read(&mut buf);

    let response = format!(
        "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\n\r\n{}",
        PAGE
    );
    let _ = stream.write_all(response.as_bytes());
    let _ = stream.flush();
}

fn main() {
    let addr = format!("0.0.0.0:{}", PORT);
    let listener = TcpListener::bind(&addr).expect("Failed to bind");

    println!("\n  \x1b[1;33mSnake (Rust Edition)\x1b[0m on http://0.0.0.0:{}", PORT);
    println!("  \x1b[90mPress Ctrl+C to stop\x1b[0m\n");

    for stream in listener.incoming() {
        match stream {
            Ok(stream) => {
                thread::spawn(|| handle_client(stream));
            }
            Err(_) => break,
        }
    }
}
