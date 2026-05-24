      *> Snake game - COBOL (HTTP server) version
      *> Compile: cobc -x -free -o snake_cobol snake_cobol.cbl snake_cobol_helper.c
      *> Run:     ./snake_cobol
      *> Play:    http://localhost:5115
       IDENTIFICATION DIVISION.
       PROGRAM-ID. SNAKESRV.

       DATA DIVISION.
       WORKING-STORAGE SECTION.
       01 SRV-SOCK         PIC S9(9) COMP-5.
       01 CLI-SOCK         PIC S9(9) COMP-5.
       01 WS-PORT          PIC S9(9) COMP-5 VALUE 5115.
       01 RET              PIC S9(9) COMP-5.
       01 RECV-LEN         PIC S9(9) COMP-5.
       01 SEND-LEN         PIC S9(9) COMP-5.
       01 WS-RESP          PIC X(8192).
       01 WS-BUF           PIC X(4096).
       01 HTTP-HDR.
          05 HDR-TEXT      PIC X(109) VALUE
            "HTTP/1.1 200 OK" &
            X"0D0A" &
            "Content-Type: text/html; charset=utf-8" &
            X"0D0A" &
            "Connection: close" &
            X"0D0A0D0A".
       01 WS-HTML          PIC X(4900) VALUE
            "<!DOCTYPE html><html lang=""zh-CN"">" &
            "<head><meta charset=""UTF-8"">" &
            "<meta name=""viewport"" content=""width=device-width,initial-scale=1.0"">" &
            "<title>Snake -- COBOL Edition</title>" &
            "<style>" &
            " *{margin:0;padding:0;box-sizing:border-box;}" &
            " body{background:#0a1628;display:flex;justify-content:center;" &
            " align-items:center;min-height:100vh;" &
            " font-family:'Courier New','DejaVu Sans Mono',monospace;}" &
            " .game-wrap{text-align:center;}" &
            " canvas{display:block;margin:0 auto;" &
            " border:3px solid #00bcd4;background:#0a1628;}" &
            " .info{color:#00bcd4;margin-top:10px;font-size:14px;}" &
            " .info span{color:#80deea;}" &
            " .subtitle{color:#3a6a7a;font-size:11px;margin-top:4px;}" &
            "</style></head><body>" &
            "<div class=""game-wrap"">" &
            "<canvas id=""gc""></canvas>" &
            "<div class=""info""><span>#</span> WASD / Arrows" &
            " | <span>Q</span> Quit</div>" &
            "<div class=""subtitle"">COBOL / GnuCOBOL</div></div>" &
            "<script>" &
            "var C=30,R=22,E=28,W=C*E,H=R*E,T=130;" &
            "var U={y:-1,x:0},D={y:1,x:0},L={y:0,x:-1},R2={y:0,x:1};" &
            "function op(a,b){return a.y+b.y===0&&a.x+b.x===0;}" &
            "function eq(a,b){return a.y===b.y&&a.x===b.x;}" &
            "var ca=document.getElementById('gc');ca.width=W;ca.height=H;" &
            "var cx=ca.getContext('2d');" &
            "var CL={bg:'#0a1628',wl:'#00bcd4',sk:'#4dd0e1',hd:'#00bcd4'," &
            "fd:'#ff6f3c',ti:'#00bcd4',tx:'#80deea',ov:'#ff4136',dm:'#1a4a5a'};" &
            "function fl(c,r,cl){cx.fillStyle=cl;" &
            "cx.fillRect(c*E+2,r*E+2,E-4,E-4);}" &
            "function db(){cx.fillStyle=CL.wl;" &
            "for(var x=0;x<C;x++){cx.fillRect(x*E,0,E,2);" &
            "cx.fillRect(x*E,(R-1)*E,E,2);}" &
            "for(var y=0;y<R;y++){cx.fillRect(0,y*E,2,E);" &
            "cx.fillRect((C-1)*E-2,y*E,2,E);}}" &
            "function dt(t,x,y,c,s){cx.fillStyle=c||CL.tx;" &
            "cx.font=(s||20)+'px ""Courier New"",monospace';" &
            "cx.textAlign='center';cx.textBaseline='middle';" &
            "cx.fillText(t,x,y);}" &
            "function sm(){cx.fillStyle=CL.bg;cx.fillRect(0,0,W,H);db();" &
            "dt('S N A K E',W/2,H/3,CL.ti,34);" &
            "dt('1. Start Game',W/2,H/2,CL.tx,22);" &
            "dt('2. Quit',W/2,H/2+30,CL.tx,22);" &
            "dt('WASD / Arrows',W/2,H-40,CL.dm,14);}" &
            "function sg(s){cx.fillStyle=CL.bg;cx.fillRect(0,0,W,H);" &
            "dt('GAME OVER!',W/2,H/3,CL.ov,30);" &
            "dt('Score:'+s,W/2,H/2,CL.ti,24);" &
            "dt('Click to restart',W/2,H/2+50,CL.dm,14);}" &
            "function sf(b){var p;" &
            "do{p={y:1+Math.random()*(R-2)|0,x:1+Math.random()*(C-2)|0};}" &
            "while(b.some(function(x){return eq(x,p)}));return p;}" &
            "var st='menu',bd,di,ld,fd,sc,lt=0,fi=null;" &
            "function ig(){" &
            "var cy=R/2|0,cx=C/2|0;bd=[];" &
            "for(var i=0;i<3;i++)bd.push({y:cy,x:cx+i});" &
            "di=L;ld=L;sc=0;fd=sf(bd);st='p';lt=performance.now();}" &
            "function re(){cx.fillStyle=CL.bg;cx.fillRect(0,0,W,H);db();" &
            "for(var i=1;i<bd.length;i++)fl(bd[i].x,bd[i].y,CL.sk);" &
            "fl(bd[0].x,bd[0].y,CL.hd);fl(fd.x,fd.y,CL.fd);" &
            "dt('Score:'+sc,W/2,H-14,CL.tx,15);}" &
            "function ti(){" &
            "if(st!=='p')return;var n=performance.now();" &
            "if(n-lt<T){fi=requestAnimationFrame(ti);return;}lt=n;" &
            "var h=bd[0],ny=h.y+di.y,nx=h.x+di.x;" &
            "if(ny<1||ny>=R-1||nx<1||nx>=C-1||" &
            "bd.some(function(b){return eq(b,{y:ny,x:nx})})){" &
            "st='o';sg(sc);return;}" &
            "var nh={y:ny,x:nx};bd.unshift(nh);" &
            "var at=eq(nh,fd);if(at){sc++;fd=sf(bd);}else bd.pop();" &
            "ld=di;re();fi=requestAnimationFrame(ti);}" &
            "document.addEventListener('keydown',function(e){" &
            "var k=e.key;" &
            "if(st==='menu'){if(k==='2'||k==='q'||k==='Escape')return;" &
            "ig();re();fi=requestAnimationFrame(ti);return;}" &
            "if(st==='o'){if(k==='2'||k==='q'||k==='Escape')" &
            "{st='menu';sm();return;}" &
            "ig();re();fi=requestAnimationFrame(ti);return;}" &
            "if(k==='q'||k==='Q'){st='menu';sm();" &
            "cancelAnimationFrame(fi);return;}" &
            "var nd=(k==='w'||k==='ArrowUp')?U:" &
            "(k==='s'||k==='ArrowDown')?D:" &
            "(k==='a'||k==='ArrowLeft')?L:" &
            "(k==='d'||k==='ArrowRight')?R2:null;" &
            "if(nd&&!op(nd,ld)){e.preventDefault();di=nd;}});" &
            "ca.addEventListener('click',function(){" &
            "if(st==='menu'){ig();re();fi=requestAnimationFrame(ti);}" &
            "else if(st==='o'){ig();re();fi=requestAnimationFrame(ti);}});" &
            "sm();" &
            "</script></body></html>".

       PROCEDURE DIVISION.
       MAIN SECTION.
           DISPLAY "  Snake (COBOL Edition) on http://0.0.0.0:5115"
           DISPLAY "  Press Ctrl+C to stop"
           DISPLAY " ".

           CALL "create_server" USING BY VALUE WS-PORT RETURNING SRV-SOCK
           IF SRV-SOCK < 0 THEN
               DISPLAY "ERROR: create_server failed"
               STOP RUN RETURNING 1
           END-IF.

           PERFORM FOREVER
               CALL "accept_client" USING BY VALUE SRV-SOCK
                   RETURNING CLI-SOCK
               IF CLI-SOCK >= 0 THEN
                   CALL "recv_data" USING BY VALUE CLI-SOCK
                       BY REFERENCE WS-BUF BY VALUE 4096
                       RETURNING RECV-LEN

                   STRING HDR-TEXT WS-HTML DELIMITED BY SIZE
                       INTO WS-RESP
                   END-STRING
                   MOVE FUNCTION LENGTH(FUNCTION TRIM(WS-RESP))
                       TO SEND-LEN

                   CALL "send_data" USING BY VALUE CLI-SOCK
                       BY REFERENCE WS-RESP
                       BY VALUE SEND-LEN
                       RETURNING RET

                   CALL "close_socket" USING BY VALUE CLI-SOCK
               END-IF
           END-PERFORM.

           STOP RUN.
       END PROGRAM SNAKESRV.
