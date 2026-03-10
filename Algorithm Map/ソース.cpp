#include "DxLib.h"
#include <vector>
#include <queue>
#include <utility>
#include <algorithm>  // std::max, std::reverse
#include <ctime>      // time  // ★ 乱数シード用

// ====== 画面色（★ DxLib_Init 後に初期化するため、変数に変更） ======
int WHITE;   // 壁
int BLACK;   // 背景
int RED;     // 柱
int CYAN;    // 経路
int GREEN;   // スタート
int ORANGE;  // ゴール

const int ROWS = 20;  // 行数
const int COLS = 35;  // 列数

const int M_ROAD = 0;    // 道
const int M_WALL = 1;    // 壁
const int M_PILLAR = 2;  // 柱（基点）

std::vector<std::vector<int>> maze(ROWS, std::vector<int>(COLS, M_ROAD));//迷路データ

// ====== （元のまま）ランダム方向に壁を追加 ======
void setWall(int r, int c, bool flg)//ランダムな方向に壁を追加
{
    int max = flg ? 4 : 3;        // 選択肢数
    int rdm = GetRand(max - 1);   // ランダム方向（0〜max-1）

    // 方向分岐
    if (rdm == 0 && c - 1 >= 0)          maze[r][c - 1] = M_WALL;      // 左
    if (rdm == 1 && c + 1 < COLS)       maze[r][c + 1] = M_WALL;      // 右
    if (rdm == 2 && r + 1 < ROWS)       maze[r + 1][c] = M_WALL;      // 下
    if (rdm == 3 && flg && r - 1 >= 0)   maze[r - 1][c] = M_WALL;      // 上（1段目のみ）
}

// ====== ★ 生成ステップ用の状態 ======
std::vector<std::pair<int, int>> g_pillars; // 柱の座標リスト（偶数,偶数）
int  g_pillarIndex = 0;                    // 次に処理する柱
bool g_mazeReady = false;                // 生成完了フラグ

// ====== ★ 一括生成の「1〜2」段だけを行う初期化 ======
void createMazeInit()
{
    // 1. 壁で枠を作成（元のまま）
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            if (r == 0 || c == 0 || r == ROWS - 1 || c == COLS - 1)
                maze[r][c] = M_WALL;
            else
                maze[r][c] = M_ROAD;
        }
    }

    // 2. 柱を配置（元のまま）
    g_pillars.clear();                 // ★ 柱リスト作成
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            if (maze[r][c] == M_WALL) continue; // 外壁は無視
            if (r % 2 == 0 && c % 2 == 0)
            {
                maze[r][c] = M_PILLAR;          // 柱
                g_pillars.emplace_back(r, c);   // ★ 追加
            }
            else
            {
                maze[r][c] = M_ROAD;
            }
        }
    }

    g_pillarIndex = 0;  // ★ 最初の柱から
    g_mazeReady = false;
}

// ====== ★ 棒倒し（3.）を「1柱ぶんだけ」進める ======
void createMazeStep()
{
    if (g_mazeReady) return;
    if (g_pillarIndex >= (int)g_pillars.size())
    {
        g_mazeReady = true;
        return;
    }

    int r = g_pillars[g_pillarIndex].first;
    int c = g_pillars[g_pillarIndex].second;

    // 元の仕様：最初の段（r==2 の列）だけ上下左右、それ以外は下左右
    bool flg = (r == 2);
    setWall(r, c, flg);

    g_pillarIndex++;
    if (g_pillarIndex >= (int)g_pillars.size())
        g_mazeReady = true;
}

// ====== （元のまま）描画 ======
void showMaze()
{
    int screenW, screenH;
    GetScreenState(&screenW, &screenH, nullptr);

    // 迷路のセルサイズ（画面高の 80% を使用）
    int size = (int)((screenH * 0.8) / ROWS);

    // 中央に迷路を配置するオフセット
    int oX = screenW / 2 - (COLS * size) / 2;
    int oY = screenH / 2 - (ROWS * size) / 2;

    // 各セルを描画
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            if (maze[r][c] == M_ROAD) continue; // 道は描画しない

            // 壁と柱で色を切り替え
            int color = WHITE;
            if (maze[r][c] == M_PILLAR) color = RED;

            // 座標計算
            int x1 = oX + c * size;
            int y1 = oY + r * size;
            int x2 = x1 + size;
            int y2 = y1 + size;

            DrawBox(x1, y1, x2, y2, color, TRUE); // 塗りつぶし矩形
        }
    }
}

// 指定セルが「歩ける」か（壁・柱を除外）
inline bool isWalkable(int r, int c)
{
    if (r < 0 || c < 0 || r >= ROWS || c >= COLS) return false;
    return maze[r][c] == M_ROAD;
}

// （元のまま）BFS で最短経路
std::vector<std::pair<int, int>> bfsPath(int sr, int sc, int gr, int gc)
{
    std::vector<std::vector<int>> visited(ROWS, std::vector<int>(COLS, 0));
    std::vector<std::vector<std::pair<int, int>>> prev(
        ROWS, std::vector<std::pair<int, int>>(COLS, std::make_pair(-1, -1))
    );

    std::queue<std::pair<int, int>> q;
    if (!isWalkable(sr, sc) || !isWalkable(gr, gc))
    {
        return {}; // 開始/目的地が歩けない場合
    }

    visited[sr][sc] = 1;
    q.push(std::make_pair(sr, sc));

    const int dr[4] = { 1, -1, 0, 0 };
    const int dc[4] = { 0, 0, 1, -1 };

    while (!q.empty())
    {
        std::pair<int, int> front = q.front();
        int r = front.first;
        int c = front.second;
        q.pop();

        if (r == gr && c == gc) break; // ゴール到達

        for (int i = 0; i < 4; ++i)
        {
            int nr = r + dr[i];
            int nc = c + dc[i];

            if (nr < 0 || nc < 0 || nr >= ROWS || nc >= COLS) continue;
            if (maze[nr][nc] != M_ROAD) continue;
            if (visited[nr][nc]) continue;

            visited[nr][nc] = 1;
            prev[nr][nc] = std::make_pair(r, c);
            q.push(std::make_pair(nr, nc));
        }
    }

    // 経路復元（ゴールから逆辿り）
    std::vector<std::pair<int, int>> path;
    if (!visited[gr][gc]) return path; // 到達不可（念のため）

    for (std::pair<int, int> cur = std::make_pair(gr, gc);
        cur.first != -1; )
    {
        path.push_back(cur);
        cur = prev[cur.first][cur.second];
    }
    std::reverse(path.begin(), path.end());
    return path;
}

// （元のまま）経路を水色丸で、Start/Goal を別色で重ね描画
void drawPath(const std::vector<std::pair<int, int>>& path,
    std::pair<int, int> start,
    std::pair<int, int> goal)
{
    if (path.empty()) return;

    int screenW, screenH;
    GetScreenState(&screenW, &screenH, nullptr);
    int size = (int)((screenH * 0.8) / ROWS);
    int oX = screenW / 2 - (COLS * size) / 2;
    int oY = screenH / 2 - (ROWS * size) / 2;

    const int rCircle = (std::max)(2, size / 3);

    // 経路（淡い水色の丸）
    for (size_t i = 0; i < path.size(); ++i)
    {
        int r = path[i].first;
        int c = path[i].second;
        int cx = oX + c * size + size / 2;
        int cy = oY + r * size + size / 2;
        DrawCircle(cx, cy, rCircle, CYAN, TRUE);
    }

    // Start/Goal を上描き（視認性UP）
    auto drawCellBox = [&](int r, int c, int color)
        {
            int x1 = (int)(oX + c * size + size * 0.15);
            int y1 = (int)(oY + r * size + size * 0.15);
            int x2 = (int)(oX + c * size + size * 0.85);
            int y2 = (int)(oY + r * size + size * 0.85);
            DrawBox(x1, y1, x2, y2, color, TRUE);
        };

    drawCellBox(start.first, start.second, GREEN);  // Start
    drawCellBox(goal.first, goal.second, ORANGE);   // Goal
}

// ====== ★ メイン：ループで「生成→探索→描画」を同時進行 ======
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    // 画面サイズとウィンドウモード設定
    SetGraphMode(800, 600, 32);
    ChangeWindowMode(TRUE);

    // DxLib 初期化
    if (DxLib_Init() == -1) return -1;

    // ★ 色は Init 後に初期化
    WHITE = GetColor(238, 238, 238);  // 壁の色
    BLACK = GetColor(51, 51, 51);     // 背景の色
    RED = GetColor(221, 102, 36);   // 柱の色
    CYAN = GetColor(0, 200, 255);    // 経路表示の色
    GREEN = GetColor(46, 204, 64);    // スタート
    ORANGE = GetColor(231, 76, 60);    // ゴール

    // 背景色設定（暗いグレー）
    SetBackgroundColor(51, 51, 51);

    // ★ 乱数シード（毎回違う迷路に）
    SRand((unsigned int)time(nullptr));

    // ★ 迷路生成の初期化（1〜2段）
    createMazeInit();

    // スタートとゴール（どちらも「道」になる位置）
    std::pair<int, int> start = std::make_pair(1, 1);
    std::pair<int, int> goal = std::make_pair(ROWS - 2, COLS - 2);

    // ★ ループで同時進行
    while (ProcessMessage() == 0)
    {
        ClearDrawScreen();

        // 生成を1ステップ進める（できる間は進め続ける）
        if (!g_mazeReady) {
            createMazeStep();  // ★ 1柱だけ棒を倒す
        }

        // 現在の盤面で BFS（到達不可なら空）
        std::vector<std::pair<int, int>> path;
        if (isWalkable(start.first, start.second) && isWalkable(goal.first, goal.second)) {
            path = bfsPath(start.first, start.second, goal.first, goal.second);
        }

        // 描画
        showMaze();
        drawPath(path, start, goal);

        // 進捗表示（お好みで）
        //DrawFormatString(10, 10, GetColor(240, 240, 240),
        //    "Maze: %s  (%d/%d pillars)",
        //    g_mazeReady ? "Done" : "Building",
        //    (int)std::min((int)g_pillars.size(), g_pillarIndex),
        //    (int)g_pillars.size());
        //DrawString(10, 30, "ESC: Exit", GetColor(180, 180, 180));

        // 画面反映
        ScreenFlip();

        // ESC で終了
        if (CheckHitKey(KEY_INPUT_ESCAPE)) break;

        // 少し待ってアニメーションに（~60fps）
        WaitTimer(16);
    }

    // DxLib 終了処理
    DxLib_End();
    return 0;
}