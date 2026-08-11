#define _CRT_SECURE_NO_WARNINGS  
#include <graphics.h>
#include <stdio.h>
#include <time.h>
#include <tchar.h>
#include <conio.h>  
#include <cstring>
#pragma comment(lib, "MSIMG32.LIB")
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

// 窗口尺寸
#define WIN_WIDTH 1018
#define WIN_HEIGHT 650

// 行列 3行3列
#define ROW 3
#define COL 3
//狗
#define DOG_STARTX 220
#define DOG_STARTY 170
#define DOG_GAPX   220
#define DOG_GAPY   160
#define DOG_SIZE   120
// 全局游戏数据
int map[ROW][COL] = { 0 };
int hitTimer[ROW][COL] = { 0 };
int life = 3;
int score = 0;
int combo = 0;
int maxScore = 0;
int finalScore = 0;
int randomTimer = 0;
int stage = 1;
int randomTimerLimit;
int monsterCountMin, monsterCountMax;
IMAGE imgBg;
IMAGE imgDogShow;
IMAGE imgDogHit;
IMAGE imgBomb;
IMAGE imgBombHit;
bool gameStart = false;
bool gameOver = false;
//
bool spaceDown = false;
bool escDown = false;
bool gamePause = false;
bool mDown = false;    // M键防抖
bool musicOpen = true; // 音乐开关标记

// 函数声明
void InitGame();
void DrawUI();
void DrawScene();
void RandomDog();
void MouseHitCheck();
int ReadMaxScore();
void SaveMaxScore();
void SetStageDiff();
void ToggleMusic();

int ReadMaxScore()
{
    FILE* fp = fopen("maxscore.txt", "r");
    int res = 0;
    if (fp != NULL)
    {
        fscanf(fp, "%d", &res);
        fclose(fp);
    }
    return res;
}
// 透明贴图 x,y,目标宽,高,图片
void putimage_alpha_scale(int x, int y, int tw, int th, IMAGE* img)
{
    int w = img->getwidth();
    int h = img->getheight();
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    AlphaBlend(
        GetImageHDC(NULL), x, y, tw, th,
        GetImageHDC(img), 0, 0, w, h, bf
    );
}
void SaveMaxScore()
{
    FILE* fp = fopen("maxscore.txt", "w");
    if (fp != NULL)
    {
        fprintf(fp, "%d", maxScore);
        fclose(fp);
    }
}

void InitGame()
{
    srand((unsigned)time(NULL));
    life = 3;
    score = 0;
    combo = 0;
    memset(map, 0, sizeof(map));
    maxScore = ReadMaxScore();
    SetStageDiff();
    // 加载正常大狗
    loadimage(&imgDogShow, _T("D:\\test\\EasyxTest\\BigDOG\\x64\\Debug\\dog_show.png"));
    // 加载被打大狗
    loadimage(&imgDogHit, _T("D:\\test\\EasyxTest\\BigDOG\\x64\\Debug\\dog_hit.png"));
    //背景
    loadimage(&imgBg, _T("D:\\test\\EasyxTest\\BigDOG\\x64\\Debug\\bg_static.png"));
    //加载小狗
    loadimage(&imgBomb, _T("D:\\test\\EasyxTest\\BigDOG\\x64\\Debug\\bomb.png"));
    //被打小狗
    loadimage(&imgBombHit, _T("D:\\test\\EasyxTest\\BigDOG\\x64\\Debug\\bomb_hit.png"));
    //if (imgDogShow.getwidth() == 0)
      //  printf("正常狗加载失败\n");
    //if (imgDogHit.getwidth() == 0)
      //  printf("被打狗加载失败\n");

    //背景乐

}
//开始页面
void DrawStartMenu()
{
    putimage_alpha_scale(0, 0, WIN_WIDTH, WIN_HEIGHT, &imgBg);

    settextstyle(80, 0, _T("幼圆"));
    settextcolor(YELLOW);
    TCHAR title[] = _T("大狗嚼嚼嚼");
    int titleW = textwidth(title);
    outtextxy((WIN_WIDTH - titleW) / 2, WIN_HEIGHT / 3, title);

    settextstyle(30, 0, _T("幼圆"));
    settextcolor(WHITE);
    TCHAR tip[] = _T("鼠标点击任意位置开始游戏");
    int tipW = textwidth(tip);
    outtextxy((WIN_WIDTH - tipW) / 2, WIN_HEIGHT / 2, tip);

    TCHAR maxTip[128];
    _stprintf_s(maxTip, _T("历史最高分：%d"), maxScore);
    int maxW = textwidth(maxTip);
    outtextxy((WIN_WIDTH - maxW) / 2, WIN_HEIGHT / 2 + 60, maxTip);
}
void DrawScene()
{

    putimage_alpha_scale(0, 0, WIN_WIDTH, WIN_HEIGHT, &imgBg);
    //setfillcolor(RGB(170, 130, 50));
    //solidrectangle(0, 0, WIN_WIDTH, WIN_HEIGHT);

    for (int i = 0; i < ROW; i++)
    {
        for (int j = 0; j < COL; j++)
        {
            int drawX = DOG_STARTX + j * DOG_GAPX;
            int drawY = DOG_STARTY + i * DOG_GAPY;
            if (map[i][j] == 1)
            {
                putimage_alpha_scale(drawX, drawY, DOG_SIZE, DOG_SIZE, &imgDogShow);
            }
            else if (map[i][j] == 3)
            {
                // 绘制炸弹图片
                putimage_alpha_scale(drawX, drawY, DOG_SIZE, DOG_SIZE, &imgBomb);
            }
            else if (map[i][j] == 2)
            {
                putimage_alpha_scale(drawX, drawY, DOG_SIZE, DOG_SIZE, &imgDogHit);
            }
            else if (map[i][j] == 4)
            {
                putimage_alpha_scale(drawX, drawY, DOG_SIZE, DOG_SIZE, &imgBombHit);
            }
        }
    }
    //底部状态
    setfillcolor(RGB(170, 130, 50));
    solidrectangle(0, WIN_HEIGHT - 40, WIN_WIDTH, WIN_HEIGHT);
    settextcolor(WHITE);
    TCHAR text[128];
    _stprintf_s(text, _T("剩余生命：%d | 当前连击倍数：%d"), life, combo);
    outtextxy(30, WIN_HEIGHT - 30, text);
    for (int r = 0; r < ROW; r++)
    {
        for (int c = 0; c < COL; c++)
        {
            if (hitTimer[r][c] > 0)
            {
                hitTimer[r][c]--;
                if (hitTimer[r][c] == 0)
                {
                    map[r][c] = 0;
                }
            }
        }
    }
}

void DrawUI()
{
   
    settextstyle(20, 0, _T("幼圆"));
    TCHAR text[128];
    settextcolor(BLACK);
    _stprintf_s(text, _T("本局得分：%d"), score);
    outtextxy(270, 114, text);
    settextcolor(WHITE);
    _stprintf_s(text, _T("历史最高分：%d"), maxScore);
    outtextxy(520, 114, text);
    settextcolor(BLACK);
    TCHAR stageTip[128];
    _stprintf_s(stageTip, _T("当前关卡：%d"), stage);
    outtextxy(270, 68, stageTip);
    // 音乐状态提示
    TCHAR musicTip[120];
    if (musicOpen)
    {
        settextcolor(WHITE);
        setbkmode(TRANSPARENT);
        _stprintf_s(musicTip, _T("M键：音乐关"));
    }
    else
    {
        settextcolor(RED);
        setbkmode(TRANSPARENT);
        _stprintf_s(musicTip, _T("M键：音乐开"));
    }
    outtextxy(886, 25, musicTip);
    settextcolor(WHITE);
}
//结束页面
void DrawGameOverMenu()
{
    putimage_alpha_scale(0, 0, WIN_WIDTH, WIN_HEIGHT, &imgBg);

    // 
    setfillcolor(RGB(0, 0, 0));
    fillrectangle(0, 0, WIN_WIDTH, WIN_HEIGHT);

    settextstyle(100, 0, _T("黑体"));
    settextcolor(RGB(240, 160, 160));
    TCHAR overTitle[] = _T("GAME OVER");
    int titleW = textwidth(overTitle);
    outtextxy((WIN_WIDTH - titleW) / 2, WIN_HEIGHT / 4, overTitle);

    settextstyle(36, 0, _T("幼圆"));
    settextcolor(WHITE);
    TCHAR scoreStr[128];
    _stprintf_s(scoreStr, _T("本局得分：%d"), finalScore);
    int sW = textwidth(scoreStr);
    outtextxy((WIN_WIDTH - sW) / 2, WIN_HEIGHT / 2 - 40, scoreStr);

    TCHAR maxStr[128];
    _stprintf_s(maxStr, _T("历史最高分：%d"), maxScore);
    int mW = textwidth(maxStr);
    outtextxy((WIN_WIDTH - mW) / 2, WIN_HEIGHT / 2, maxStr);

    settextstyle(28, 0, _T("幼圆"));
    TCHAR tip[] = _T("点击任意位置返回主菜单");
    int tipW = textwidth(tip);
    outtextxy((WIN_WIDTH - tipW) / 2, WIN_HEIGHT / 2 + 60, tip);
}
void RandomDog()
{
    for (int r = 0; r < ROW; r++)
        for (int c = 0; c < COL; c++)
            if (hitTimer[r][c] == 0)
                map[r][c] = 0;

    // 怪物数量
    int cnt = rand() % (monsterCountMax - monsterCountMin + 1) + monsterCountMin;
    for (int i = 0; i < cnt; i++)
    {
        int r = rand() % ROW;
        int c = rand() % COL;

        if (hitTimer[r][c] == 0 && map[r][c] == 0)
        {
            int rd = rand() % 10;
            if (rd < 7)
                map[r][c] = 1;
            else
                map[r][c] = 3;
        }
    }
}
void MouseHitCheck()
{
    if (gamePause) return;
    MOUSEMSG m = GetMouseMsg();
    if (m.uMsg == WM_LBUTTONDOWN)
    {

        int rowIdx = -1, colIdx = -1;
        for (int i = 0; i < ROW; i++)
        {
            for (int j = 0; j < COL; j++)
            {
                int x1 = DOG_STARTX + j * DOG_GAPX;
                int y1 = DOG_STARTY + i * DOG_GAPY;
                int x2 = x1 + DOG_SIZE;
                int y2 = y1 + DOG_SIZE;
                if (m.x >= x1 && m.x <= x2 && m.y >= y1 && m.y <= y2)
                {
                    rowIdx = i;
                    colIdx = j;
                    break;
                }
            }
            if (rowIdx != -1) break;
        }
        if (rowIdx < 0 || rowIdx >= ROW || colIdx < 0 || colIdx >= COL)
            return;

        if (map[rowIdx][colIdx] == 1)
        {
            combo++;
            int addScore = 10 * combo;
            score += addScore;
            map[rowIdx][colIdx] = 2;
            hitTimer[rowIdx][colIdx] = 60;

        }
        else if (map[rowIdx][colIdx] == 3)
        {
            life--;
            combo = 0;
            map[rowIdx][colIdx] = 4;
            hitTimer[rowIdx][colIdx] = 60;
        }
        else if (map[rowIdx][colIdx] == 0)
        {

        }
    }
}
void SetStageDiff()
{
    if (stage == 1)
    {
        // 第一关
        randomTimerLimit = 88;
        monsterCountMin = 1;
        monsterCountMax = 4;
    }
    else if (stage == 2)
    {
        // 第二关
        randomTimerLimit = 78;
        monsterCountMin = 2;
        monsterCountMax = 5;
    }
    else if (stage == 3)
    {
        // 第三关
        randomTimerLimit = 70;
        monsterCountMin = 3;
        monsterCountMax = 6;
    }
}

void GameOver()
{
    finalScore = score;
    if (finalScore > maxScore)
    {
        maxScore = finalScore;
        FILE* fp;
        fopen_s(&fp, "maxscore.txt", "w");
        fprintf(fp, "%d", maxScore);
        fclose(fp);
    }
    gameOver = true;
}
// M键切换背景音乐
void ToggleMusic()
{
    if (musicOpen)
    {
        // 停止播放
        PlaySound(NULL, NULL, 0);
        musicOpen = false;
    }
    else
    {
        // 异步+循环播放
        PlaySound(_T("D:\\test\\EasyxTest\\BigDOG\\x64\\Debug\\bgm.wav"), NULL, SND_FILENAME | SND_LOOP | SND_ASYNC);
        musicOpen = true;
    }
}
int _tmain(int argc, TCHAR* argv[])
{
    initgraph(WIN_WIDTH, WIN_HEIGHT, EW_SHOWCONSOLE);
    InitGame();
    musicOpen = false;
    ToggleMusic(); // 启动自动播放音乐
    while (1)
    {
        if (GetKeyState(VK_SPACE) & 0x8000)
        {
            if (!spaceDown)
            {
                gamePause = !gamePause;
                spaceDown = true;
                if (gamePause)
                {
                    PlaySound(NULL, NULL, 0);
                    musicOpen = false;
                }
                else
                {
                    PlaySound(_T("D:\\test\\EasyxTest\\BigDOG\\x64\\Debug\\bgm.wav"), NULL, SND_FILENAME | SND_LOOP | SND_ASYNC);
                    musicOpen = true;
                }
            }
        }
        else
        {
            spaceDown = false;
        }
        if (GetKeyState(VK_ESCAPE) & 0x8000)
        {
            if (!escDown)
            {
                escDown = true;
                PlaySound(NULL, NULL, 0); // 停止音乐
                closegraph();
                return 0;
            }
        }
        else
        {
            escDown = false;
        }
        // M键控制音乐开关
        if (GetKeyState('M') & 0x8000)
        {
            if (!mDown)
            {
                mDown = true;
                ToggleMusic();
            }
        }
        else
        {
            mDown = false;
        }
        if (!gameStart)
        {
            // 开始菜单界面
            DWORD frameStart = GetTickCount();
            DrawStartMenu();
            FlushBatchDraw();
            if (MouseHit())
            {
                MOUSEMSG m = GetMouseMsg();
                if (m.uMsg == WM_LBUTTONDOWN)
                {
                    gameStart = true;
                    gameOver = false;
                    gamePause = false;
                    maxScore = ReadMaxScore();
                    life = 3;
                    score = 0;
                    combo = 0;
                    memset(map, 0, sizeof(map));
                    memset(hitTimer, 0, sizeof(hitTimer));
                    stage = 1;
                    randomTimer = 0;
                    SetStageDiff();
                }
            }
            DWORD frameCost = GetTickCount() - frameStart;
            if (frameCost < 8) Sleep(8 - frameCost);
        }
        else if (gameOver)
        {
            // 游戏结束结算界面
            DWORD frameStart = GetTickCount();
            DrawGameOverMenu();
            FlushBatchDraw();
            // 点击返回开始菜单
            if (MouseHit())
            {
                MOUSEMSG m = GetMouseMsg();
                if (m.uMsg == WM_LBUTTONDOWN)
                {
                    gameStart = false;
                    gameOver = false;
                    gamePause = false;
                    maxScore = ReadMaxScore();
                    stage = 1;
                    SetStageDiff();
                }
            }
            DWORD frameCost = GetTickCount() - frameStart;
            if (frameCost < 8) Sleep(8 - frameCost);
        }
        else
        {
            DWORD frameStart = GetTickCount();
            if (gamePause)
            {
                DrawScene();
                DrawUI();
                // 绘制暂停文字
                settextstyle(60, 0, _T("黑体"));
                settextcolor(RGB(240, 160, 160));
                TCHAR pauseTip[] = _T("游戏已暂停，按空格继续");
                int pauseW = textwidth(pauseTip);
                outtextxy((WIN_WIDTH - pauseW) / 2, WIN_HEIGHT / 2, pauseTip);
                FlushBatchDraw();
                Sleep(16);
                continue;
            }

            DrawScene();
            DrawUI();
            FlushBatchDraw();

            if (MouseHit())
                MouseHitCheck();
            randomTimer++;
            if (randomTimer >= randomTimerLimit)
            {
                RandomDog();
                randomTimer = 0;
            }

            if (life <= 0)
            {
                GameOver();
            }
            if (stage == 1 && score >= 200)
            {
                //printf("到达3000，进入第二关\n");
                stage = 2;
                SetStageDiff();
                life = 3;
                combo = 0;
                memset(map, 0, sizeof(map));
                memset(hitTimer, 0, sizeof(hitTimer));
                randomTimer = 0;
            }
            if (stage == 2 && score >= 300)
            {
                stage = 3;
                SetStageDiff();
                life = 3;
                combo = 0;
                memset(map, 0, sizeof(map));
                memset(hitTimer, 0, sizeof(hitTimer));
                randomTimer = 0;
            }
            DWORD frameCost = GetTickCount() - frameStart;
            if (frameCost < 8)
            {
                Sleep(8 - frameCost);
            }
        }
    }

    PlaySound(NULL, NULL, 0);
    closegraph();
    return 0;
}