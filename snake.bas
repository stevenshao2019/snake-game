' Snake game in FreeBASIC
' Compile: fbc -s console snake.bas

Type Point
    y As Integer
    x As Integer
End Type

Const MAX_BODY = 4096
Const TICK_MS = 120

Dim Shared As Point body(0 To MAX_Body)
Dim Shared As Integer slen
Dim Shared As Point dvec, lastDir
Dim Shared As Point foodPt
Dim Shared As Integer score
Dim Shared As Integer GH, GW

Dim Shared As Point DIR_U, DIR_D, DIR_L, DIR_R
DIR_U = Type(-1,  0)
DIR_D = Type( 1,  0)
DIR_L = Type( 0, -1)
DIR_R = Type( 0,  1)

Declare Sub fb_ConsoleGetSize CDecl Alias "fb_ConsoleGetSize" (ByRef cols As Long, ByRef rows As Long)

Declare Function eqPt(a As Point, b As Point) As Integer
Declare Function opp(a As Point, b As Point) As Integer
Declare Sub drawBorder()
Declare Function inBody(y As Integer, x As Integer) As Integer
Declare Sub spawnFood()
Declare Sub showGameOver()
Declare Function showMenu() As Integer
Declare Sub gameLoop()

' ---- helpers ----

Function eqPt(a As Point, b As Point) As Integer
    Return a.y = b.y And a.x = b.x
End Function

Function opp(a As Point, b As Point) As Integer
    Return a.y + b.y = 0 And a.x + b.x = 0
End Function

Function inBody(y As Integer, x As Integer) As Integer
    For i As Integer = 0 To slen - 1
        If body(i).y = y And body(i).x = x Then Return -1
    Next
    Return 0
End Function

Sub drawBorder()
    For x As Integer = 0 To GW + 1
        Locate 1, x + 1: Print "#";
        Locate GH + 2, x + 1: Print "#";
    Next
    For y As Integer = 1 To GH + 1
        Locate y + 1, 1: Print "#";
        Locate y + 1, GW + 2: Print "#";
    Next
End Sub

Sub spawnFood()
    Do
        foodPt.y = Int(Rnd * GH) + 1
        foodPt.x = Int(Rnd * GW) + 1
    Loop While inBody(foodPt.y, foodPt.x)
End Sub

Sub showGameOver()
    Cls
    Dim cols As Long, rows As Long
    fb_ConsoleGetSize(cols, rows)
    Dim h As Integer = rows, w As Integer = cols

    Dim lines(0 To 6) As String
    lines(0) = "+----------------------+"
    lines(1) = "|     GAME OVER!       |"
    lines(2) = "|   Score: " & Right(Space(4) & Str(score), 4) & "       |"
    lines(3) = "|                      |"
    lines(4) = "| Press any key to     |"
    lines(5) = "| return to menu...    |"
    lines(6) = "+----------------------+"

    Dim sy As Integer = h \ 2 - 3
    For i As Integer = 0 To 6
        Locate sy + i, w \ 2 - Len(lines(i)) \ 2
        Print lines(i);
    Next
    Sleep
End Sub

Function showMenu() As Integer
    Cls
    Dim cols As Long, rows As Long
    fb_ConsoleGetSize(cols, rows)
    Dim h As Integer = rows, w As Integer = cols

    Locate h \ 3, w \ 2 - 4
    Print "S N A K E";
    Locate h \ 2, w \ 2 - 6
    Print "1. Start Game";
    Locate h \ 2 + 1, w \ 2 - 4
    Print "2. Quit";
    Locate h - 2, w \ 2 - 14
    Print "Use 1/2 or Enter/Space to select";

    Do
        Dim k As String = InKey$
        If Len(k) > 0 Then
            If k = "1" Or k = Chr(13) Or k = " " Then Return -1
            If k = "2" Or k = "q" Or k = "Q" Or k = Chr(27) Then Return 0
        End If
        Sleep 50
    Loop
End Function

Sub gameLoop()
    Locate ,,0  ' hide cursor

    Dim cols As Long, rows As Long
    fb_ConsoleGetSize(cols, rows)
    Dim maxH As Integer = rows, maxW As Integer = cols
    GH = maxH - 3
    GW = maxW - 2

    If GH < 10 Or GW < 15 Then
        Locate 1, 1
        Print "Window too small! Need at least 12x17."
        Sleep
        Exit Sub
    End If

    ' Init snake: 3 segments, head at right (moving LEFT)
    Dim cy As Integer = GH \ 2, cx As Integer = GW \ 2
    slen = 3
    For i As Integer = 0 To 2
        body(i).y = cy
        body(i).x = cx + i
    Next
    dvec = DIR_L
    lastDir = DIR_L
    score = 0

    spawnFood()

    ' Full initial frame
    Cls
    drawBorder()
    For i As Integer = 1 To slen - 1
        Locate body(i).y + 1, body(i).x + 1
        Print "o";
    Next
    Locate body(0).y + 1, body(0).x + 1
    Print "@";
    Locate foodPt.y + 1, foodPt.x + 1
    Print "*";
    Locate GH + 3, 1
    Print "Score: " & Str(score) & "  |  Q: Quit";

    Dim nextTick As Double = Timer + TICK_MS / 1000.0

    Do
        ' Drain keyboard buffer, keep last direction
        Do
            Dim k As String = InKey$
            If Len(k) = 0 Then Exit Do

            If Len(k) = 1 Then
                If k = "q" Or k = "Q" Then Exit Sub
                Dim nd As Point = dvec
                Select Case LCase(k)
                Case "w": nd = DIR_U
                Case "s": nd = DIR_D
                Case "a": nd = DIR_L
                Case "d": nd = DIR_R
                End Select
                If Not opp(nd, lastDir) Then dvec = nd
            ElseIf Len(k) = 2 Then
                Dim sc As Integer = Asc(Right(k, 1))
                Select Case sc
                Case 72: If Not opp(DIR_U, lastDir) Then dvec = DIR_U
                Case 80: If Not opp(DIR_D, lastDir) Then dvec = DIR_D
                Case 75: If Not opp(DIR_L, lastDir) Then dvec = DIR_L
                Case 77: If Not opp(DIR_R, lastDir) Then dvec = DIR_R
                End Select
            End If
        Loop

        ' Timing
        If Timer < nextTick Then
            Sleep 5
            Continue Do
        End If
        nextTick = Timer + TICK_MS / 1000.0

        ' New head position
        Dim ny As Integer = body(0).y + dvec.y
        Dim nx As Integer = body(0).x + dvec.x

        ' Collisions
        If ny <= 0 Or ny >= GH + 1 Or nx <= 0 Or nx >= GW + 1 Then
            showGameOver()
            Exit Sub
        End If
        If inBody(ny, nx) Then
            showGameOver()
            Exit Sub
        End If

        ' Move snake
        Dim nh As Point = Type(ny, nx)
        Dim oldTail As Point = body(slen - 1)   ' save before shift
        For i As Integer = slen To 1 Step -1
            body(i) = body(i - 1)
        Next
        body(0) = nh

        Dim ate As Integer = eqPt(nh, foodPt)
        If ate Then
            score += 1
            slen += 1
            spawnFood()
        End If
        lastDir = dvec

        ' Incremental draw
        If Not ate Then
            Locate oldTail.y + 1, oldTail.x + 1
            Print " ";
        End If
        If slen > 1 Then
            Locate body(1).y + 1, body(1).x + 1
            Print "o";
        End If
        Locate body(0).y + 1, body(0).x + 1
        Print "@";
        If ate Then
            Locate foodPt.y + 1, foodPt.x + 1
            Print "*";
        End If

        Locate GH + 3, 1
        Print "Score: " & Str(score) & "  |  Q: Quit    ";
    Loop
End Sub

' ---- main ----

Randomize Timer

Do
    If Not showMenu() Then Exit Do
    gameLoop()
    Cls
Loop
