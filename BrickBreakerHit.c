#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <string.h>

// Sabitler
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX_HIGH_SCORES 5
#define BRICK_SIZE 40
#define BRICK_PADDING 5
#define BALL_RADIUS 7
#define INITIAL_BALL_COUNT 12
#define BALL_SPEED_BASE 28.0f
#define BALL_RETURN_BASE_SPEED 15.0f
#define BALL_LAUNCH_DELAY 25.0f
#define LAUNCHER_OFFSET_Y 10
#define BOTTOM_OFFSET 151
#define MAX_LINE_LENGTH 256
#define MAX_ROW 10
#define MAX_COL 10
#define MAX_LEVELS 24
#define STARS_PER_LEVEL 3
#define MAX_STARS 200
#define MAX_BALLS 250
#define BACKGROUND_COLOR (Color){20, 15, 40, 255}
#define MAX_PARTICLES 100

typedef enum
{
    MODE_NORMAL,
    MODE_INFINITE
} GameMode;

typedef struct
{
    int score;
} HighScore;

static HighScore highScores[MAX_HIGH_SCORES];
static int highScoreCount = 0;

// Sesler
Sound plussball;
Sound Brickhitsound;
Music Gamemusic;
Music MenuMusic;
Sound Ballreturnbase;
Sound Levelcompleted;
Sound Gameover;
Sound RowBombSound;
Sound ColumnBombSound;
Sound Clicksound;

static Texture2D ROWtexture;
static Texture2D COLtexture;

static int currentScreenWidth = 1000;
static int currentScreenHeight = 1080;
static float gameAreaWidth = 600;
static float gameAreaHeight = 882;
static float gameAreaX;
static float gameAreaY;
static int defaultWindowWidth = 1000;
static int defaultWindowHeight = 1080;

typedef enum
{
    BRICK_NORMAL = 0,
    BRICK_EXTRA_BALL = 1,
    BRICK_DISTRIBUTOR = 2,
    BRICK_ROW_BOMB = 3,
    BRICK_COL_BOMB = 4
} BrickSpecial;

typedef enum
{
    SHAPE_RECTANGLE = 0,
    SHAPE_CIRCLE = 1,
    SHAPE_TRIANGLE = 2,
} BrickShape;

typedef struct BrickNode
{
    Rectangle rect;
    int lives;
    bool active;
    Color color;
    BrickSpecial special;
    BrickSpecial dist;
    BrickShape shape;
    struct BrickNode *next;
} BrickNode;

typedef struct
{
    BrickNode *head;
    int count;
} BrickList;

typedef struct
{
    Vector2 position;
    Vector2 speed;
    Vector2 launchDir;
    bool active;
    bool waiting;
    float launchTime;
    bool returning;
    Vector2 targetPosition;
    float returnSpeed;
} Ball;

typedef struct
{
    int levelNumber;
    int stars;
    int highScore;
    bool unlocked;
} LevelInfo;

typedef enum
{
    GAME_MENU,
    GAME_START,
    GAME_AIMING,
    GAME_ACTIVE,
    GAME_MOVING_BRICKS,
    GAME_OVER,
    GAME_LEVEL_COMPLETE,
    GAME_INFINITE_START,
    GAME_INFINITE
} GameState;

typedef struct
{
    float musicVolume;
    float soundVolume;
    bool fullscreen;
    bool showFPS;
} GameSettings;

typedef struct
{
    Vector2 position;
    Vector2 velocity;
    Color color;
    float size;
    float lifetime;
    bool active;
} Particle;

static GameState gameState;
static GameMode gameMode;
static Ball balls[MAX_BALLS];
static BrickList brickList = {NULL, 0};
static int ballCount;
static int activeBalls;
static int remainingBricks;
static int score;
static int highScore = 0;
static int level;
static int maxBrickLives;
static bool needNewRow;
static Color backgroundColor;
static bool isPaused = false;
static float turnStartTime = 0.0f;
static int rows, cols;
static LevelInfo levels[MAX_LEVELS];
static int selectedLevel = 1;
static int menuPage = 0;
static const int LEVELS_PER_PAGE = 12;
static Texture2D starTexture;
static Particle particles[MAX_PARTICLES];
static float speedMultiplier = 1.0f;

static float backgroundTime = 0.0f;
static float titleBounceTime = 0.0f;
static struct
{
    Vector2 position;
    float speed;
    float radius;
    float alpha;
} stars[MAX_STARS];

static GameSettings settings = {
    .musicVolume = 0.2f,
    .soundVolume = 1.0f,
    .fullscreen = false,
    .showFPS = false};
static bool showSettings = false;

static float currentLauncherX;
static float nextLauncherX;
static bool shouldUpdateLauncherPosition = false;

static bool speedBoostedThisTurn = false;

// Fonksiyon prototipleri
// Oyun ba�latma ve ba�lang�� fonksiyonlar�
void InitGame(GameMode mode);
void InitBrickList(void);
void InitLevels(void);
void Initsounds(void);
void InitMenu(void);
void InitializeBalls(void);

// Oyun durumu g�ncelleme fonksiyonlar�
void UpdateGame(void);
void UpdateGameOver(void);
void UpdateLevelSelect(void);
void UpdateSettings(void);
void UpdateGameArea(void);

// �izim fonksiyonlar�
void DrawGame(void);
void DrawGameOver(void);
void DrawPaused(void);
void DrawLevelSelect(void);
void DrawSettings(void);
void DrawHighScores(void);
void DrawSpecialBrick(BrickNode *brick);
void DrawParticles(void);

// Partik�l sistemi fonksiyonlar�
void CreateBrickBreakEffect(Vector2 position);
void UpdateParticles(void);

// Tu�la i�lemleri
void AddBrick(float x, float y, int lives, BrickSpecial special, BrickShape shape);
void ClearBrickList(void);
void RemoveBrick(BrickNode *brickToRemove);
void RemoveRow(BrickNode *targetBricks);
void RemoveColumn(BrickNode *targetBricks);
void AddBricksRow(int row, int colCount, int lives, BrickSpecial defaultSpecial);

// Top i�lemleri
void AddBall(void);
void ResetBall(int index, Vector2 position);
Vector2 GetLauncherPosition(void);
Vector2 CalculateLaunchVector(Vector2 targetPos, Vector2 launcherPos);
Vector2 BallDistributor(Vector2 LaunchDir);

// Seviye i�lemleri
bool LoadLevel(int levelNum);
int CalculateStars(int score, int level);
void SaveLevels(void);
void LoadLevelInfo(void);
Vector2 CalculateBrickPosition(int row, int col, int cols);

// Y�ksek skor i�lemleri
void SaveHighScores(void);
void LoadHighScores(void);
void AddHighScore(int newScore);

// Ayarlar i�lemleri
void LoadSettings(void);
void SaveSettings(void);
void ToggleFullscreenMode(void);

// Yard�mc� fonksiyonlar
Color GetColorByLives(int lives, int maxLives);
bool CheckCollisionCircles(Vector2 center1, float radius1, Vector2 center2, float radius2);

int main(void)
{
    srand(time(NULL));

    SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN);
    InitWindow(defaultWindowWidth, defaultWindowHeight, "Bricks Breaker Hit");
    SetTargetFPS(60);

    LoadHighScores();

    UpdateGameArea();

    InitAudioDevice();
    Initsounds();

    InitLevels();
    InitMenu();
    gameState = GAME_MENU;
    LoadSettings();

    if (settings.fullscreen)
    {
        ToggleFullscreenMode();
    }

    while (!WindowShouldClose())
    {
        if (gameState == GAME_MENU)
        {
            if (!IsMusicStreamPlaying(MenuMusic))
            {
                PlayMusicStream(MenuMusic);
            }
            UpdateMusicStream(MenuMusic);

            if (IsKeyPressed(KEY_F11) || (IsKeyPressed(KEY_ENTER) && (IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT))) && gameState == GAME_MENU)
            {
                settings.fullscreen = !settings.fullscreen;
                ToggleFullscreenMode();
                SaveSettings();
            }
            if (showSettings)
            {
                UpdateSettings();
            }
            else
            {
                UpdateLevelSelect();
            }
            BeginDrawing();
            if (showSettings)
            {
                DrawLevelSelect();
                DrawSettings();
            }
            else
            {
                DrawLevelSelect();
            }
            if (settings.showFPS)
            {
                DrawFPS(10, 10);
            }
            EndDrawing();
        }
        else
        {
            UpdateMusicStream(Gamemusic);
            if (IsKeyPressed(KEY_P) && gameState != GAME_OVER)
            {
                isPaused = !isPaused;
            }

            if (isPaused && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            {
                Vector2 mousePos = GetMousePosition();

                Rectangle backButton = {currentScreenWidth / 2 - 100, currentScreenHeight / 2, 200, 40};
                if (CheckCollisionPointRec(mousePos, backButton))
                {
                    isPaused = false;
                    gameState = GAME_MENU;
                }
            }

            if (!isPaused)
            {
                UpdateGame();
            }

            if (gameState == GAME_OVER)
            {
                UpdateGameOver();
            }

            BeginDrawing();

            if (gameState != GAME_OVER)
            {
                DrawGame();
            }
            else
            {
                DrawGame();
                DrawGameOver();
            }

            if (isPaused)
            {
                DrawPaused();
            }

            EndDrawing();
        }
    }

    SaveLevels();
    ClearBrickList();
    UnloadTexture(starTexture);
    UnloadTexture(ROWtexture);
    UnloadTexture(COLtexture);
    UnloadSound(Brickhitsound);
    UnloadSound(plussball);
    UnloadMusicStream(Gamemusic);
    UnloadMusicStream(MenuMusic);
    UnloadSound(Gameover);
    UnloadSound(RowBombSound);
    UnloadSound(ColumnBombSound);
    UnloadSound(Clicksound);
    CloseAudioDevice();

    CloseWindow();
    return 0;
}

Color GetColorByLives(int lives, int maxLives)
{
    Color neonColors[] = {
        (Color){
            255, 0, 128, 255},
        (Color){
            255, 128, 0, 255},
        (Color){
            0, 255, 255, 255},
        (Color){
            255, 0, 255, 255},
        (Color){
            0, 128, 255, 255}};

    int colorIndex = (lives - 1) % 5;
    return neonColors[colorIndex];
}

Vector2 GetLauncherPosition(void)
{
    return (Vector2){
        currentLauncherX,
        currentScreenHeight - BOTTOM_OFFSET - LAUNCHER_OFFSET_Y};
}

Vector2 CalculateLaunchVector(Vector2 targetPos, Vector2 launcherPos)
{
    float dx = targetPos.x - launcherPos.x;
    float dy = targetPos.y - launcherPos.y;
    float length = sqrtf(dx * dx + dy * dy);
    if (length == 0)
    {
        dx = 0;
        dy = -1;
        length = 1;
    }
    dx /= length;
    dy /= length;

    float angle = atan2f(-dy, dx);

    float angleDegrees = angle * RAD2DEG;

    if (angleDegrees < 10.0f || angleDegrees == 0.0f)
        angleDegrees = 10.0f;
    if (angleDegrees > 170.0f)
        angleDegrees = 170.0f;

    angle = angleDegrees * DEG2RAD;

    dx = cosf(angle);
    dy = -sinf(angle);

    return (Vector2){dx, dy};
}

void UpdateGame(void)
{
    UpdateGameArea();

    UpdateParticles();

    float currentTime = GetTime();

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
    {
        Vector2 mousePos = GetMousePosition();
        Rectangle pauseButton = {currentScreenWidth - 50, 40, 40, 40};
        if (CheckCollisionPointRec(mousePos, pauseButton) && gameState != GAME_OVER && !isPaused)
        {
            isPaused = !isPaused;
        }
    }

    if (isPaused)
        return;

    if (gameMode == MODE_INFINITE && gameState == GAME_ACTIVE)
    {
        LoadHighScores();
    }

    switch (gameState)
    {
    case GAME_START:
    case GAME_INFINITE_START:
        gameState = GAME_AIMING;
        speedMultiplier = 1.0f;
        break;

    case GAME_AIMING:
    {
        Vector2 fixedLaunchPoint = GetLauncherPosition();

        for (int i = 0; i < ballCount; i++)
        {
            if (balls[i].active && balls[i].waiting)
            {
                balls[i].position = fixedLaunchPoint;
            }
        }

        bool canLaunch = true;
        for (int i = 0; i < ballCount; i++)
        {
            if (balls[i].active && !balls[i].waiting)
            {
                canLaunch = false;
                break;
            }
            speedBoostedThisTurn = false;
        }

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && canLaunch)
        {
            Vector2 targetPos = GetMousePosition();
            if (targetPos.y < fixedLaunchPoint.y)
            {
                Vector2 launchVector = CalculateLaunchVector(targetPos, fixedLaunchPoint);
                float launchDelay = 0.0f;
                for (int i = 0; i < ballCount; i++)
                {
                    if (balls[i].active && balls[i].waiting)
                    {
                        balls[i].launchTime = GetTime() + launchDelay;
                        balls[i].launchDir = launchVector;
                        launchDelay += BALL_LAUNCH_DELAY / 1000.0f;
                    }
                }
                turnStartTime = GetTime();
                gameState = GAME_ACTIVE;
            }
        }
        break;
    }

    case GAME_ACTIVE:
    case GAME_INFINITE:
    {
        int activeBallsCount = 0;
        bool allBallsWaiting = true;
        static Vector2 turnReturnPosition;
        static bool turnReturnPositionSet = false;

        if (IsKeyPressed(KEY_T))
        {
            Vector2 currentLauncherPos = GetLauncherPosition();
            for (int i = 0; i < ballCount; i++)
            {
                if (balls[i].active)
                {
                    ResetBall(i, currentLauncherPos);
                }
            }
            if (remainingBricks > 0 || gameMode == MODE_INFINITE)
            {
                activeBalls = 0;
                gameState = GAME_MOVING_BRICKS;
                needNewRow = true;
                turnReturnPositionSet = false;
                speedBoostedThisTurn = false;
            }
            else
            {
                gameState = GAME_LEVEL_COMPLETE;
            }
            break;
        }

        for (int i = 0; i < ballCount; i++)
        {
            if (balls[i].active)
            {
                if (balls[i].waiting && balls[i].launchTime > 0.0f && currentTime >= balls[i].launchTime)
                {
                    balls[i].waiting = false;
                    balls[i].speed.x = balls[i].launchDir.x * BALL_SPEED_BASE;
                    balls[i].speed.y = balls[i].launchDir.y * BALL_SPEED_BASE;
                    balls[i].launchTime = 0.0f;
                }
                if (!balls[i].waiting && !balls[i].returning)
                {
                    activeBallsCount++;

                    if (!speedBoostedThisTurn && currentTime - turnStartTime >= 4.0f)
                    {
                        for (int i = 0; i < ballCount; i++)
                        {
                            if (balls[i].active && !balls[i].waiting && !balls[i].returning)
                            {
                                balls[i].speed.x *= 2.0f;
                                balls[i].speed.y *= 2.0f;
                            }
                        }
                        speedBoostedThisTurn = true;
                    }
                    // --- Hassas �arp��ma i�in substep ---
                    int substeps = 100;
                    for (int step = 0; step < substeps; step++)
                    {
                        float stepX = balls[i].speed.x / substeps;
                        float stepY = balls[i].speed.y / substeps;
                        balls[i].position.x += stepX;
                        balls[i].position.y += stepY;
                        // Oyun s�n�rlar�ndan sekme
                        if (balls[i].position.x <= gameAreaX + BALL_RADIUS)
                        {
                            balls[i].position.x = gameAreaX + BALL_RADIUS;
                            balls[i].speed.x *= -1.0f;
                        }
                        else if (balls[i].position.x >= gameAreaX + gameAreaWidth - BALL_RADIUS)
                        {
                            balls[i].position.x = gameAreaX + gameAreaWidth - BALL_RADIUS;
                            balls[i].speed.x *= -1.0f;
                        }
                        if (balls[i].position.y <= gameAreaY + BALL_RADIUS)
                        {
                            balls[i].position.y = gameAreaY + BALL_RADIUS;
                            balls[i].speed.y *= -1.0f;
                        }
                        if (balls[i].position.y > currentScreenHeight - BOTTOM_OFFSET)
                        {
                            balls[i].returning = true;

                            if (!turnReturnPositionSet)
                            {
                                turnReturnPosition = balls[i].position;
                                turnReturnPositionSet = true;
                            }

                            balls[i].targetPosition = (Vector2){
                                turnReturnPosition.x,
                                currentScreenHeight - BOTTOM_OFFSET - LAUNCHER_OFFSET_Y};
                            balls[i].speed = (Vector2){0.0f, 0.0f};
                            break;
                        }
                        // T�m tu�lalarla �arp��ma kontrol�
                        BrickNode *current = brickList.head;
                        while (current != NULL)
                        {
                            BrickNode *next = current->next;

                            if (current->special == BRICK_EXTRA_BALL)
                            {
                                Vector2 brickCenter = {
                                    current->rect.x + current->rect.width / 2,
                                    current->rect.y + current->rect.height / 2};

                                if (current->active && CheckCollisionCircles(balls[i].position, BALL_RADIUS, brickCenter, current->rect.width / 3))
                                {
                                    if (ballCount < MAX_BALLS)
                                    {
                                        PlaySound(plussball);
                                        AddBall();

                                        current->lives--;
                                        if (current->lives <= 0)
                                        {

                                            RemoveBrick(current);
                                        }
                                    }
                                }
                            }
                            else if (current->special == BRICK_DISTRIBUTOR)
                            {
                                Vector2 brickCenter = {
                                    current->rect.x + current->rect.width / 2,
                                    current->rect.y + current->rect.height / 2};

                                if (current->active && CheckCollisionCircles(balls[i].position, BALL_RADIUS, brickCenter, current->rect.width / 3))
                                {
                                    float angle = GetRandomValue(10, 170) * DEG2RAD;
                                    balls[i].speed.x = cosf(angle) * BALL_SPEED_BASE;
                                    balls[i].speed.y = -sinf(angle) * BALL_SPEED_BASE;
                                    PlaySound(Brickhitsound);
                                }
                            }
                            else if (current->active && CheckCollisionCircleRec(balls[i].position, BALL_RADIUS, current->rect))
                            {
                                float overlapLeft = balls[i].position.x + BALL_RADIUS - current->rect.x;
                                float overlapRight = current->rect.x + current->rect.width - (balls[i].position.x - BALL_RADIUS);
                                float overlapTop = balls[i].position.y + BALL_RADIUS - current->rect.y;
                                float overlapBottom = current->rect.y + current->rect.height - (balls[i].position.y - BALL_RADIUS);
                                float minOverlap = fminf(fminf(overlapLeft, overlapRight), fminf(overlapTop, overlapBottom));
                                if (minOverlap == overlapLeft)
                                {
                                    balls[i].position.x = current->rect.x - BALL_RADIUS;
                                    balls[i].speed.x *= -1.0f;
                                }
                                else if (minOverlap == overlapRight)
                                {
                                    balls[i].position.x = current->rect.x + current->rect.width + BALL_RADIUS;
                                    balls[i].speed.x *= -1.0f;
                                }
                                else if (minOverlap == overlapTop)
                                {
                                    balls[i].position.y = current->rect.y - BALL_RADIUS;
                                    balls[i].speed.y *= -1.0f;
                                }
                                else if (minOverlap == overlapBottom)
                                {
                                    balls[i].position.y = current->rect.y + current->rect.height + BALL_RADIUS;
                                    balls[i].speed.y *= -1.0f;
                                }
                                PlaySound(Brickhitsound);
                                current->lives--;
                                score += 10;
                                switch (current->special)
                                {
                                case BRICK_EXTRA_BALL:
                                    score += 50;
                                    break;
                                case BRICK_DISTRIBUTOR:
                                    break;
                                case BRICK_COL_BOMB:
                                    if (current->lives <= 0)
                                    {
                                        PlaySound(ColumnBombSound);
                                        RemoveColumn(current);
                                    }
                                    break;
                                case BRICK_ROW_BOMB:
                                    if (current->lives <= 0)
                                    {
                                        PlaySound(RowBombSound);
                                        RemoveRow(current);
                                    }
                                    break;
                                default:
                                    if (current->lives <= 0)
                                    {
                                        RemoveBrick(current);
                                        remainingBricks--;
                                        score += 50;
                                    }
                                    else
                                    {
                                        current->color = GetColorByLives(current->lives, maxBrickLives);
                                    }
                                    break;
                                }

                                break;
                            }
                            current = next;
                        }
                    }
                    allBallsWaiting = false;
                }
                else if (balls[i].returning)
                {
                    Vector2 direction = {
                        balls[i].targetPosition.x - balls[i].position.x,
                        balls[i].targetPosition.y - balls[i].position.y};
                    float length = sqrtf(direction.x * direction.x + direction.y * direction.y);
                    if (length > 0.0f)
                    {
                        direction.x /= length;
                        direction.y /= length;
                    }
                    balls[i].position.x += direction.x * balls[i].returnSpeed;
                    balls[i].position.y += direction.y * balls[i].returnSpeed;
                    if (length < balls[i].returnSpeed)
                    {
                        balls[i].position = balls[i].targetPosition;
                        balls[i].returning = false;
                        balls[i].waiting = true;
                    }
                    allBallsWaiting = false;
                }
                else if (balls[i].waiting)
                {
                }
            }
        }
        activeBalls = activeBallsCount;

        if (allBallsWaiting)
        {
            if (turnReturnPositionSet)
            {
                currentLauncherX = turnReturnPosition.x;
            }
            turnReturnPositionSet = false;

            if (remainingBricks <= 0)
            {
                if (gameMode == MODE_INFINITE)
                {
                    gameState = GAME_MOVING_BRICKS;
                    needNewRow = true;
                    maxBrickLives++;
                }
                else
                {
                    PlaySound(Levelcompleted);
                    int newStars = CalculateStars(score, level);
                    if (newStars > levels[level - 1].stars)
                    {
                        levels[level - 1].stars = newStars;
                    }
                    if (score > levels[level - 1].highScore)
                    {
                        levels[level - 1].highScore = score;
                    }

                    if (level < MAX_LEVELS)
                    {
                        levels[level].unlocked = true;
                    }

                    SaveLevels();
                    gameState = GAME_LEVEL_COMPLETE;
                }
            }
            else
            {
                gameState = GAME_MOVING_BRICKS;
                needNewRow = true;
            }
        }
        break;
    }

    case GAME_LEVEL_COMPLETE:
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || IsKeyPressed(KEY_SPACE))
        {
            gameState = GAME_MENU;
            showSettings = false;
        }
        break;

    case GAME_MOVING_BRICKS:
    {
        BrickNode *current = brickList.head;

        bool anyBrickMoved = false;
        while (current != NULL)
        {
            BrickNode *next = current->next;
            if (current->active)
            {
                current->rect.y += BRICK_SIZE + BRICK_PADDING;
                anyBrickMoved = true;

                if (current->rect.y + current->rect.height > currentScreenHeight - BOTTOM_OFFSET)
                {
                    if (current->special == BRICK_NORMAL || current->special == BRICK_COL_BOMB || current->special == BRICK_ROW_BOMB)
                    {
                        StopMusicStream(Gamemusic);
                        PlaySound(Gameover);
                        gameState = GAME_OVER;
                        break;
                    }
                    else
                    {

                        RemoveBrick(current);
                    }
                }
            }
            current = next;
        }

        if (gameState == GAME_OVER)
        {
            break;
        }

        if (needNewRow && gameMode == MODE_INFINITE)
        {
            AddBricksRow(0, 8, maxBrickLives, BRICK_NORMAL);
            needNewRow = false;
        }

        if (anyBrickMoved)
        {
            gameState = GAME_AIMING;
        }
        break;
    }
    default:
        break;
    }
}

void DrawPaused(void)
{
    DrawRectangle(0, 0, currentScreenWidth, currentScreenHeight, (Color){0, 0, 0, 150});

    DrawText("OYUN DURAKLATILDI",
             currentScreenWidth / 2 - MeasureText("OYUN DURAKLATILDI", 30) / 2,
             currentScreenHeight / 2 - 60,
             30,
             WHITE);

    Rectangle backButton = {currentScreenWidth / 2 - 100, currentScreenHeight / 2, 200, 40};
    DrawRectangleRec(backButton, RED);
    DrawText("Ana Menuye",
             currentScreenWidth / 2 - MeasureText("Ana Menuye", 20) / 2,
             currentScreenHeight / 2 + 10,
             20,
             WHITE);

    DrawText("Devam etmek icin P tusuna basin",
             currentScreenWidth / 2 - MeasureText("Devam etmek icin P tusuna basin", 20) / 2,
             currentScreenHeight / 2 + 60,
             20,
             LIGHTGRAY);
}

void UpdateGameOver(void)
{
    if (gameMode == MODE_INFINITE)
    {
        LoadHighScores();
        AddHighScore(score);
        SaveHighScores();
    }

    if (IsKeyPressed(KEY_SPACE))
    {
        gameState = GAME_MENU;
        showSettings = false;
    }
}

void DrawGameOver(void)
{
    DrawRectangle(0, currentScreenHeight / 2 - 60, currentScreenWidth, 120, (Color){0, 0, 0, 200});

    DrawText("OYUN BITTI!",
             currentScreenWidth / 2 - MeasureText("OYUN BITTI!", 40) / 2,
             currentScreenHeight / 2 - 40,
             40,
             RED);

    char finalScoreText[100];
    sprintf(finalScoreText, "Skor: %d - Seviye: %d", score, level);
    DrawText(finalScoreText,
             currentScreenWidth / 2 - MeasureText(finalScoreText, 20) / 2,
             currentScreenHeight / 2 + 10,
             20,
             WHITE);

    DrawText("Ana menuye donmek icin SPACE'e bas.",
             currentScreenWidth / 2 - MeasureText("Ana menuye donmek icin SPACE'e bas.", 20) / 2,
             currentScreenHeight / 2 + 40,
             20,
             WHITE);
}

void InitGame(GameMode mode)
{
    ballCount = INITIAL_BALL_COUNT;
    activeBalls = 0;
    remainingBricks = score = 0;
    needNewRow = false;
    backgroundColor = BACKGROUND_COLOR;
    gameMode = mode;

    currentLauncherX = gameAreaX + gameAreaWidth / 2.0f;
    nextLauncherX = currentLauncherX;
    shouldUpdateLauncherPosition = false;

    maxBrickLives = 3;
    gameState = GAME_START;

    LoadHighScores();

    PlayMusicStream(Gamemusic);

    ClearBrickList();

    if (mode == MODE_INFINITE)
    {
        AddBricksRow(0, 8, 1, BRICK_NORMAL);
        ballCount = INITIAL_BALL_COUNT;
        activeBalls = ballCount;
    }
    else
    {
        if (!LoadLevel(level))
        {
            gameState = GAME_OVER;
            return;
        }
    }

    InitializeBalls();
}

void DrawGame(void)
{
    BeginMode2D((Camera2D){
        .offset = (Vector2){0, 0},
        .target = (Vector2){0, 0},
        .rotation = 0.0f,
        .zoom = 1.0f});

    ClearBackground(backgroundColor);

    DrawParticles();

    if (gameMode == MODE_INFINITE)
    {
        DrawHighScores();
    }

    Rectangle pauseButton = {currentScreenWidth - 50, 60, 40, 40};
    DrawRectangleRec(pauseButton, (Color){0, 0, 0, 150});
    if (isPaused)
    {
        DrawTriangle(
            (Vector2){
                currentScreenWidth - 35, 60},
            (Vector2){
                currentScreenWidth - 35, 80},
            (Vector2){
                currentScreenWidth - 20, 70},
            WHITE);
    }
    else
    {
        DrawRectangle(currentScreenWidth - 35, 60, 5, 20, WHITE);
        DrawRectangle(currentScreenWidth - 25, 60, 5, 20, WHITE);
    }

    DrawCircleV(GetLauncherPosition(), BALL_RADIUS * 1.5f, RAYWHITE);
    bool canLaunch = true;
    for (int i = 0; i < ballCount; i++)
    {
        if (balls[i].active && !balls[i].waiting)
        {
            canLaunch = false;
            break;
        }
    }

    for (int i = 0; i < ballCount; i++)
    {
        DrawCircleV(balls[i].position, BALL_RADIUS, RED);
    }

    if (gameState == GAME_AIMING)
    {
        if (canLaunch)
        {
            Vector2 fixedLaunchPoint = GetLauncherPosition();
            Vector2 mouse = GetMousePosition();
            DrawLine(
                (int)fixedLaunchPoint.x,
                (int)fixedLaunchPoint.y,
                (int)mouse.x,
                (int)mouse.y,
                WHITE);
        }
    }

    if (gameState == GAME_ACTIVE)
    {
        DrawText("Turu sonlandirmak icin T tusuna basin",
                 currentScreenWidth / 2 - MeasureText("Turu sonlandirmak icin T tusuna basin", 20) / 2,
                 currentScreenHeight - 30,
                 20,
                 LIGHTGRAY);
    }

    BrickNode *current = brickList.head;
    while (current != NULL)
    {
        if (current->active)
        {
            if (current->special == BRICK_NORMAL)
            {
                for (int i = 0; i < 3; i++)
                {
                    DrawRectangleRec((Rectangle){
                                         current->rect.x - i,
                                         current->rect.y - i,
                                         current->rect.width + (i * 2),
                                         current->rect.height + (i * 2)},
                                     (Color){current->color.r, current->color.g, current->color.b, 50 - (i * 10)});
                }
                DrawRectangleRec(current->rect, current->color);
                DrawRectangleLinesEx(current->rect, 2.0f, (Color){255, 255, 255, 200});
                char lifeText[10];
                sprintf(lifeText, "%d", current->lives);
                int textWidth = MeasureText(lifeText, 20);
                DrawText(
                    lifeText,
                    (int)(current->rect.x + current->rect.width / 2 - textWidth / 2),
                    (int)(current->rect.y + current->rect.height / 2 - 10),
                    20,
                    WHITE);
            }
            else
            {
                DrawSpecialBrick(current);
            }
        }
        current = current->next;
    }

    DrawLine(gameAreaX, currentScreenHeight - BOTTOM_OFFSET,
             gameAreaX + gameAreaWidth, currentScreenHeight - BOTTOM_OFFSET,
             (Color){
                 255, 100, 100, 128});
    DrawRectangleLinesEx((Rectangle){gameAreaX, gameAreaY, gameAreaWidth, gameAreaHeight}, 2, RED);

    EndMode2D();

    DrawRectangle(0, 0, currentScreenWidth, 40, (Color){0, 0, 0, 100});
    char scoreText[50];
    sprintf(scoreText, "Skor: %d", score);
    DrawText(scoreText, 10, 10, 20, WHITE);
    char levelText[50];
    sprintf(levelText, "Seviye: %d", level);
    DrawText(levelText, (currentScreenWidth - MeasureText(levelText, 20)) / 2, 10, 20, WHITE);
    char ballsText[50];
    sprintf(ballsText, "Toplar: %d", ballCount);
    DrawText(ballsText, currentScreenWidth - MeasureText(ballsText, 20) - 10, 10, 20, WHITE);

    if (gameState == GAME_LEVEL_COMPLETE)
    {
        float time = GetTime();

        DrawRectangle(0, 0, currentScreenWidth, currentScreenHeight, (Color){0, 0, 0, 200});

        DrawText("LEVEL TAMAMLANDI!",
                 currentScreenWidth / 2 - MeasureText("LEVEL TAMAMLANDI!", 40) / 2,
                 currentScreenHeight / 2 - 100,
                 40,
                 GREEN);

        int scoreBoxWidth = 300;
        int scoreBoxHeight = 60;
        int scoreBoxX = currentScreenWidth / 2 - scoreBoxWidth / 2;
        int scoreBoxY = currentScreenHeight / 2 - 20;

        for (int i = 0; i < 3; i++)
        {
            DrawRectangleLinesEx(
                (Rectangle){
                    scoreBoxX - i,
                    scoreBoxY - i,
                    scoreBoxWidth + i * 2,
                    scoreBoxHeight + i * 2},
                2,
                (Color){
                    0, 255, 255, (unsigned char)(50 - i * 10)});
        }

        char scoreText[100];
        sprintf(scoreText, "Skor: %d", score);
        DrawText(scoreText,
                 currentScreenWidth / 2 - MeasureText(scoreText, 30) / 2,
                 scoreBoxY + scoreBoxHeight / 2 - 15,
                 30,
                 WHITE);

        int starSize = 80;
        int totalStarsWidth = levels[level - 1].stars * (starSize + 20);
        int startX = currentScreenWidth / 2 - totalStarsWidth / 2;
        int starY = currentScreenHeight / 2 + 20;

        for (int i = 0; i < levels[level - 1].stars; i++)
        {
            float scale = 1.0f + sinf(time * 4 + i) * 0.1f;
            float rotation = sinf(time * 2 + i) * 5.0f;

            Vector2 origin = {starTexture.width / 2, starTexture.height / 2};

            Rectangle destRec = {
                startX + i * (starSize + 20) + starSize / 2,
                starY + starSize / 2,
                starSize * scale,
                starSize * scale};

            Rectangle sourceRec = {
                0,
                0,
                starTexture.width,
                starTexture.height};

            DrawTexturePro(starTexture, sourceRec, destRec, origin, rotation, YELLOW);
        }

        Color instructionColor = (Color){200, 200, 200, (unsigned char)(255 * (0.5f + sinf(time * 3) * 0.5f))};
        DrawText("Devam etmek icin tiklayin veya SPACE tusuna basin",
                 currentScreenWidth / 2 - MeasureText("Devam etmek icin tiklayin veya SPACE tusuna basin", 20) / 2,
                 currentScreenHeight / 2 + 160,
                 20,
                 instructionColor);
    }
    if (settings.showFPS)
    {
        DrawFPS(10, currentScreenHeight);
    }
}

// Tu�la listesini ba�lat
void InitBrickList(void)
{
    brickList.head = NULL;
    brickList.count = 0;
}

// Tu�la ekle
void AddBrick(float x, float y, int lives, BrickSpecial special, BrickShape shape)
{
    BrickNode *newBrick = (BrickNode *)malloc(sizeof(BrickNode));
    if (newBrick == NULL)
        return;

    newBrick->rect = (Rectangle){x, y, BRICK_SIZE, BRICK_SIZE};
    newBrick->lives = lives;
    newBrick->active = true;
    newBrick->color = GetColorByLives(lives, maxBrickLives);
    newBrick->special = special;
    newBrick->shape = shape;
    newBrick->next = brickList.head;
    brickList.head = newBrick;
    brickList.count++;
}

// Tu�la listesini temizle
void ClearBrickList(void)
{
    BrickNode *current = brickList.head;
    while (current != NULL)
    {
        BrickNode *next = current->next;
        free(current);
        current = next;
    }
    brickList.head = NULL;
    brickList.count = 0;
}

// Tu�lay� listeden sil
void RemoveBrick(BrickNode *brickToRemove)
{
    if (brickToRemove == NULL || brickList.head == NULL)
        return;

    Vector2 brickCenter = {
        brickToRemove->rect.x + brickToRemove->rect.width / 2,
        brickToRemove->rect.y + brickToRemove->rect.height / 2};
    if (brickToRemove->special == BRICK_NORMAL)
    {
        CreateBrickBreakEffect(brickCenter);
    }

    if (brickList.head == brickToRemove)
    {
        brickList.head = brickToRemove->next;
        free(brickToRemove);
        brickList.count--;
        return;
    }

    BrickNode *current = brickList.head;
    while (current != NULL && current->next != brickToRemove)
    {
        current = current->next;
    }

    if (current != NULL)
    {
        current->next = brickToRemove->next;
        free(brickToRemove);
        brickList.count--;
    }
}

// Level bilgilerini ba�lat
void InitLevels(void)
{
    for (int i = 0; i < MAX_LEVELS; i++)
    {
        levels[i].levelNumber = i + 1;
        levels[i].stars = 0;
        levels[i].highScore = 0;
        levels[i].unlocked = (i == 0);
    }
    LoadLevelInfo();
}

void SaveLevels(void)
{
    FILE *file = fopen("levels.dat", "wb");
    if (file)
    {
        fwrite(levels, sizeof(LevelInfo), MAX_LEVELS, file);
        fclose(file);
    }
}

void LoadLevelInfo(void)
{
    FILE *file = fopen("levels.dat", "rb");
    if (file)
    {
        fread(levels, sizeof(LevelInfo), MAX_LEVELS, file);
        fclose(file);
    }
}

// Level se�im men�s�n� �iz
void DrawLevelSelect(void)
{
    ClearBackground((Color){20, 20, 30, 255});

    backgroundTime += GetFrameTime() * 0.5f;
    Color color1 = ColorFromHSV(backgroundTime * 30, 0.5f, 0.2f);
    Color color2 = ColorFromHSV((backgroundTime + 0.5f) * 30, 0.5f, 0.2f);
    for (int i = 0; i < currentScreenHeight; i++)
    {
        float factor = (float)i / currentScreenHeight;
        Color currentColor = {
            (unsigned char)((1 - factor) * color1.r + factor * color2.r),
            (unsigned char)((1 - factor) * color1.g + factor * color2.g),
            (unsigned char)((1 - factor) * color1.b + factor * color2.b),
            255};
        DrawLine(0, i, currentScreenWidth, i, currentColor);
    }

    for (int i = 0; i < MAX_STARS; i++)
    {
        stars[i].position.y += stars[i].speed;

        if (stars[i].position.y > currentScreenHeight)
        {
            stars[i].position.y = 0;
            stars[i].position.x = (float)GetRandomValue(0, currentScreenWidth);
        }

        Color starColor = {255, 255, 255, (unsigned char)(stars[i].alpha * 255)};
        DrawCircleV(stars[i].position, stars[i].radius, starColor);
    }

    float bounce = sinf(titleBounceTime) * 10.0f;
    titleBounceTime += 0.05f;
    int titleY = 200 + 50 + (int)bounce;
    for (int i = 0; i < 5; i++)
    {
        float glowSize = 52.0f + i * 2.0f;
        Color glowColor = {255, 255, 255, (unsigned char)(50 - i * 10)};
        DrawText("BRICKS BREAKER HIT",
                 currentScreenWidth / 2 - MeasureText("BRICKS BREAKER HIT", (int)glowSize) / 2,
                 titleY,
                 (int)glowSize,
                 glowColor);
    }
    DrawText("BRICKS BREAKER HIT",
             currentScreenWidth / 2 - MeasureText("BRICKS BREAKER HIT", 52) / 2 + 2,
             titleY + 2,
             52,
             BLACK);
    DrawText("BRICKS BREAKER HIT",
             currentScreenWidth / 2 - MeasureText("BRICKS BREAKER HIT", 50) / 2,
             titleY,
             50,
             RAYWHITE);

    int buttonSize = 80;
    int padding = 20;
    int columns = 4;
    int rows = 3;
    int totalWidth = columns * buttonSize + (columns - 1) * padding;
    int totalHeight = rows * buttonSize + (rows - 1) * padding;
    int startX = (currentScreenWidth - totalWidth) / 2;
    int startY = (currentScreenHeight - totalHeight) / 2 + 50;
    int startLevel = menuPage * LEVELS_PER_PAGE;
    int endLevel = startLevel + LEVELS_PER_PAGE;
    if (endLevel > MAX_LEVELS)
        endLevel = MAX_LEVELS;

    for (int i = startLevel; i < endLevel; i++)
    {
        int row = (i - startLevel) / 4;
        int col = (i - startLevel) % 4;
        int x = startX + col * (buttonSize + padding);
        int y = startY + row * (buttonSize + padding);

        Color neonBlue = (Color){0, 200, 255, 255};
        Color neonDark = (Color){40, 40, 40, 255};
        Color glowColor = (Color){0, 200, 255, 100};

        Color buttonColor = levels[i].unlocked ? neonBlue : neonDark;

        for (int j = 0; j < 3; j++)
        {
            DrawRectangleLinesEx(
                (Rectangle){
                    x - j - 2, y - j - 2, buttonSize + (j + 2) * 2, buttonSize + (j + 2) * 2},
                2,
                (Color){
                    glowColor.r, glowColor.g, glowColor.b, (unsigned char)(50 - j * 10)});
        }

        DrawRectangle(x, y, buttonSize, buttonSize, buttonColor);
        DrawRectangleLinesEx((Rectangle){x, y, buttonSize, buttonSize}, 2, (Color){255, 255, 255, 200});

        char levelText[10];
        sprintf(levelText, "%d", i + 1);
        DrawText(levelText,
                 x + buttonSize / 2 - MeasureText(levelText, 30) / 2,
                 y + buttonSize / 2 - 15,
                 30,
                 WHITE);
        for (int star = 0; star < levels[i].stars; star++)
        {
            if (star == 0 || star == 2)
            {
                DrawTexture(starTexture, x + 10 + star * 20, y + buttonSize - 20, YELLOW);
            }
            else
            {
                DrawTexture(starTexture, x + 10 + star * 20, y + buttonSize - 25, YELLOW);
            }
        }
    }

    int infiniteBoxWidth = totalWidth;
    int infiniteBoxHeight = 100;
    int infiniteBoxX = startX;
    int infiniteBoxY = startY + totalHeight + padding * 2;

    Color neonPurple = (Color){200, 0, 255, 255};
    Color glowColor = (Color){200, 0, 255, 100};

    float time = GetTime() * 2;
    float glowIntensity = (sinf(time) + 1.0f) * 0.5f;
    Color animatedGlow = (Color){
        (unsigned char)(glowColor.r * glowIntensity),
        (unsigned char)(glowColor.g * glowIntensity),
        (unsigned char)(glowColor.b * glowIntensity),
        glowColor.a};

    for (int i = 0; i < 3; i++)
    {
        DrawRectangleLinesEx(
            (Rectangle){
                infiniteBoxX - i - 2,
                infiniteBoxY - i - 2,
                infiniteBoxWidth + (i + 2) * 2,
                infiniteBoxHeight + (i + 2) * 2},
            2,
            animatedGlow);
    }

    DrawRectangle(infiniteBoxX, infiniteBoxY, infiniteBoxWidth, infiniteBoxHeight, (Color){60, 0, 80, 255});
    DrawRectangleLinesEx(
        (Rectangle){
            infiniteBoxX, infiniteBoxY, infiniteBoxWidth, infiniteBoxHeight},
        2,
        neonPurple);

    const char *infiniteText = "SONSUZ MOD";
    int textSize = 40;
    Vector2 textPos = {
        infiniteBoxX + infiniteBoxWidth / 2 - MeasureText(infiniteText, textSize) / 2,
        infiniteBoxY + infiniteBoxHeight / 2 - textSize / 2};

    for (int i = 0; i < 3; i++)
    {
        DrawText(infiniteText,
                 textPos.x - i,
                 textPos.y,
                 textSize + i,
                 (Color){
                     255, 255, 255, 50});
    }

    DrawText(infiniteText,
             textPos.x,
             textPos.y,
             textSize,
             WHITE);

    if (menuPage > 0)
    {
        DrawCircle(50, currentScreenHeight / 2 + 50, 25, WHITE);
        DrawText("<", 40, currentScreenHeight / 2 + 35, 30, BLACK);
    }
    if ((menuPage + 1) * LEVELS_PER_PAGE < MAX_LEVELS)
    {
        DrawCircle(currentScreenWidth - 50, currentScreenHeight / 2 + 50, 25, WHITE);
        DrawText(">", currentScreenWidth - 60, currentScreenHeight / 2 + 35, 30, BLACK);
    }
    DrawRectangle(currentScreenWidth - 150, 30, 120, 40, BLUE);
    DrawText("AYARLAR",
             currentScreenWidth - 140,
             40,
             20,
             WHITE);

    DrawRectangle(30, 30, 100, 40, RED);
    DrawText("CIKIS",
             45,
             40,
             20,
             WHITE);
}

void UpdateLevelSelect(void)
{
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
    {
        Vector2 mousePos = GetMousePosition();

        if (mousePos.x >= 30 && mousePos.x <= 130 &&
            mousePos.y >= 30 && mousePos.y <= 70)
        {
            PlaySound(Clicksound);
            SaveLevels();
            ClearBrickList();
            UnloadTexture(starTexture);
            UnloadSound(Brickhitsound);
            UnloadSound(plussball);
            UnloadMusicStream(Gamemusic);
            UnloadSound(Gameover);
            CloseAudioDevice();
            CloseWindow();
            exit(0);
            return;
        }

        if (mousePos.x >= currentScreenWidth - 150 &&
            mousePos.x <= currentScreenWidth - 30 &&
            mousePos.y >= 30 &&
            mousePos.y <= 70)
        {
            PlaySound(Clicksound);
            showSettings = true;
            return;
        }

        int buttonSize = 80;
        int padding = 20;
        int columns = 4;
        int rows = 3;
        int totalWidth = columns * buttonSize + (columns - 1) * padding;
        int totalHeight = rows * buttonSize + (rows - 1) * padding;
        int startX = (currentScreenWidth - totalWidth) / 2;
        int startY = (currentScreenHeight - totalHeight) / 2 + 50;

        int infiniteBoxWidth = totalWidth;
        int infiniteBoxHeight = 100;
        int infiniteBoxX = startX;
        int infiniteBoxY = startY + totalHeight + padding * 2;

        if (mousePos.x >= infiniteBoxX && mousePos.x <= infiniteBoxX + infiniteBoxWidth &&
            mousePos.y >= infiniteBoxY && mousePos.y <= infiniteBoxY + infiniteBoxHeight)
        {
            PlaySound(Clicksound);
            gameState = GAME_INFINITE_START;
            InitGame(MODE_INFINITE);
            return;
        }

        if (menuPage > 0)
        {
            float dx = mousePos.x - 50;
            float dy = mousePos.y - (currentScreenHeight / 2 + 50);
            if (dx * dx + dy * dy <= 625)
            {
                PlaySound(Clicksound);
                menuPage--;
                return;
            }
        }
        if ((menuPage + 1) * LEVELS_PER_PAGE < MAX_LEVELS)
        {
            float dx = mousePos.x - (currentScreenWidth - 50);
            float dy = mousePos.y - (currentScreenHeight / 2 + 50);
            if (dx * dx + dy * dy <= 625)
            {
                PlaySound(Clicksound);
                menuPage++;
                return;
            }
        }

        int startLevel = menuPage * LEVELS_PER_PAGE;
        int endLevel = startLevel + LEVELS_PER_PAGE;
        if (endLevel > MAX_LEVELS)
            endLevel = MAX_LEVELS;

        for (int i = startLevel; i < endLevel; i++)
        {
            int row = (i - startLevel) / columns;
            int col = (i - startLevel) % columns;
            int x = startX + col * (buttonSize + padding);
            int y = startY + row * (buttonSize + padding);

            if (mousePos.x >= x && mousePos.x <= x + buttonSize &&
                mousePos.y >= y && mousePos.y <= y + buttonSize)
            {
                PlaySound(Clicksound);
                if (levels[i].unlocked)
                {
                    selectedLevel = i + 1;
                    level = selectedLevel;
                    gameState = GAME_START;
                    InitGame(MODE_NORMAL);
                    return;
                }
            }
        }
    }
}

int CalculateStars(int score, int level)
{
    int baseScore = 1000;
    if (score >= baseScore * 3)
        return 3;
    if (score >= baseScore * 2)
        return 2;
    if (score >= baseScore)
        return 1;
    return 0;
}

// Level y�kle
bool LoadLevel(int levelNum)
{
    char filename[32];
    sprintf(filename, "levels/level%d.txt", levelNum);

    FILE *file = fopen(filename, "r");
    if (!file)
        return false;

    ClearBrickList();
    remainingBricks = 0;

    char line[MAX_LINE_LENGTH];
    int lineNum = 0;
    int initialBalls = INITIAL_BALL_COUNT;

    while (fgets(line, MAX_LINE_LENGTH, file))
    {
        if (line[0] == '#')
            continue;

        if (line[0] == '\n' || line[0] == '\r')
            continue;

        if (lineNum == 0)
        {
            if (sscanf(line, "%d %d %d", &rows, &cols, &initialBalls) < 2)
            {
                fclose(file);
                return false;
            }
            lineNum++;
            continue;
        }

        int row = lineNum - 1;
        if (row >= rows)
            break;

        if (line[0] == '-' && line[1] == '\n')
        {
            lineNum++;
            continue;
        }

        char *token = strtok(line, ",");
        int col = 0;

        while (token != NULL && col < cols)
        {
            while (*token == ' ')
                token++;

            if (*token == 'X' || *token == '\n' || *token == '\r')
            {
                col++;
                token = strtok(NULL, ",");
                continue;
            }

            Vector2 brickPos = CalculateBrickPosition(row, col, cols);

            if (*token == 'P')
            {
                AddBrick(brickPos.x, brickPos.y, 1, BRICK_EXTRA_BALL, SHAPE_RECTANGLE);
            }
            else if (*token == 'R')
            {
                char *livesStr = strchr(token, '-');
                if (livesStr != NULL)
                {
                    livesStr++;
                    int lives = atoi(livesStr);
                    AddBrick(brickPos.x, brickPos.y, lives, BRICK_ROW_BOMB, SHAPE_RECTANGLE);
                    remainingBricks++;
                }
            }
            else if (*token == 'C')
            {
                char *livesStr = strchr(token, '-');
                if (livesStr != NULL)
                {
                    livesStr++;
                    int lives = atoi(livesStr);
                    AddBrick(brickPos.x, brickPos.y, lives, BRICK_COL_BOMB, SHAPE_RECTANGLE);
                    remainingBricks++;
                }
            }
            else if (*token == 'D')
            {
                AddBrick(brickPos.x, brickPos.y, 1, BRICK_DISTRIBUTOR, SHAPE_RECTANGLE);
            }
            else
            {
                int lives = atoi(token);
                if (lives > 0)
                {
                    AddBrick(brickPos.x, brickPos.y, lives, BRICK_NORMAL, SHAPE_RECTANGLE);
                    remainingBricks++;
                }
            }

            col++;
            token = strtok(NULL, ",");
        }

        lineNum++;
    }

    fclose(file);

    ballCount = initialBalls;
    activeBalls = ballCount;

    return remainingBricks > 0;
}

Vector2 CalculateBrickPosition(int row, int col, int cols)
{
    float availableWidth = gameAreaWidth - 2 * BRICK_PADDING;
    float brickAreaWidth = cols * (BRICK_SIZE + BRICK_PADDING);
    float offsetX = (availableWidth - brickAreaWidth) / 2;

    float x = gameAreaX + offsetX + col * (BRICK_SIZE + BRICK_PADDING) + BRICK_PADDING;
    float y = gameAreaY + BRICK_PADDING + row * (BRICK_SIZE + BRICK_PADDING);

    return (Vector2){x, y};
}

void Initsounds(void)
{
    Clicksound = LoadSound("assets/clicksound.wav");
    plussball = LoadSound("assets/plus_ball.wav");
    Brickhitsound = LoadSound("assets/brick_hit.wav");
    Levelcompleted = LoadSound("assets/win_sound.wav");
    Gameover = LoadSound("assets/game_over.wav");
    Gamemusic = LoadMusicStream("assets/game_sound.mp3");
    MenuMusic = LoadMusicStream("assets/menu_music.mp3");
    RowBombSound = LoadSound("assets/row_bomb.wav");
    ColumnBombSound = LoadSound("assets/column_bomb.wav");

    SetMusicVolume(Gamemusic, 0.2);
    SetMusicVolume(MenuMusic, 0.2);

    ROWtexture = LoadTexture("assets/row_bomb.png");
    COLtexture = LoadTexture("assets/column_bomb.png");
}

void InitMenu(void)
{
    for (int i = 0; i < MAX_STARS; i++)
    {
        stars[i].position = (Vector2){
            (float)GetRandomValue(0, currentScreenWidth),
            (float)GetRandomValue(0, currentScreenHeight)};
        stars[i].speed = (float)GetRandomValue(50, 150) / 100.0f;
        stars[i].radius = (float)GetRandomValue(1, 3);
        stars[i].alpha = (float)GetRandomValue(50, 100) / 100.0f;
    }

    starTexture = LoadTexture("assets/star.png");
}

void DrawSettings(void)
{
    DrawRectangle(0, 0, currentScreenWidth, currentScreenHeight, (Color){0, 0, 0, 200});

    DrawText("AYARLAR",
             currentScreenWidth / 2 - MeasureText("AYARLAR", 40) / 2,
             50,
             40,
             YELLOW);

    int labelFontSize = 28;
    int valueFontSize = 28;
    int barHeight = 30;
    int labelX = currentScreenWidth / 2 - 260;
    int barX = currentScreenWidth / 2 - 100;
    int valueX = currentScreenWidth / 2 + 120;

    int barY = 165;
    int textY = barY + (barHeight - labelFontSize) / 2;
    int valueY = barY + (barHeight - valueFontSize) / 2;
    DrawText("Muzik Sesi", labelX, textY, labelFontSize, WHITE);
    DrawRectangle(barX, barY, 200, barHeight, GRAY);
    DrawRectangle(barX, barY, 200 * settings.musicVolume, barHeight, BLUE);
    DrawText(TextFormat("%d%%", (int)(settings.musicVolume * 100)), valueX, valueY, valueFontSize, WHITE);

    barY = 215;
    textY = barY + (barHeight - labelFontSize) / 2;
    valueY = barY + (barHeight - valueFontSize) / 2;
    DrawText("Efekt Sesi", labelX, textY, labelFontSize, WHITE);
    DrawRectangle(barX, barY, 200, barHeight, GRAY);
    DrawRectangle(barX, barY, 200 * settings.soundVolume, barHeight, BLUE);
    DrawText(TextFormat("%d%%", (int)(settings.soundVolume * 100)), valueX, valueY, valueFontSize, WHITE);

    barY = 265;
    textY = barY + (barHeight - labelFontSize) / 2;
    valueY = barY + (barHeight - valueFontSize) / 2;
    DrawText("Tam Ekran", labelX, textY, labelFontSize, WHITE);
    DrawRectangle(barX, barY, 30, 30, settings.fullscreen ? GREEN : GRAY);
    DrawText(settings.fullscreen ? "Acik" : "Kapali", valueX, valueY, valueFontSize, WHITE);

    barY = 315;
    textY = barY + (barHeight - labelFontSize) / 2;
    valueY = barY + (barHeight - valueFontSize) / 2;
    DrawText("FPS Goster", labelX, textY, labelFontSize, WHITE);
    DrawRectangle(barX, barY, 30, 30, settings.showFPS ? GREEN : GRAY);
    DrawText(settings.showFPS ? "Acik" : "Kapali", valueX, valueY, valueFontSize, WHITE);

    DrawRectangle(currentScreenWidth / 2 - 100, 400, 200, 50, BLUE);
    DrawText("Kaydet",
             currentScreenWidth / 2 - MeasureText("Kaydet", 30) / 2,
             415,
             30,
             WHITE);

    DrawRectangle(currentScreenWidth / 2 - 100, 470, 200, 50, RED);
    DrawText("Geri Don",
             currentScreenWidth / 2 - MeasureText("Geri Don", 30) / 2,
             485,
             30,
             WHITE);
}

void UpdateSettings(void)
{
    Vector2 mousePos = GetMousePosition();

    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) &&
        mousePos.x >= currentScreenWidth / 2 - 100 &&
        mousePos.x <= currentScreenWidth / 2 + 100 &&
        mousePos.y >= 165 &&
        mousePos.y <= 195)
    {
        settings.musicVolume = (mousePos.x - (currentScreenWidth / 2 - 100)) / 200.0f;
        if (settings.musicVolume < 0)
            settings.musicVolume = 0;
        if (settings.musicVolume > 1)
            settings.musicVolume = 1;
        SetMusicVolume(Gamemusic, settings.musicVolume);
        SetMusicVolume(MenuMusic, settings.musicVolume / 2);
        SaveSettings();
    }

    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) &&
        mousePos.x >= currentScreenWidth / 2 - 100 &&
        mousePos.x <= currentScreenWidth / 2 + 100 &&
        mousePos.y >= 215 &&
        mousePos.y <= 245)
    {
        settings.soundVolume = (mousePos.x - (currentScreenWidth / 2 - 100)) / 200.0f;
        if (settings.soundVolume < 0)
            settings.soundVolume = 0;
        if (settings.soundVolume > 1)
            settings.soundVolume = 1;
        SetSoundVolume(Brickhitsound, settings.soundVolume);
        SetSoundVolume(plussball, settings.soundVolume);
        SetSoundVolume(Levelcompleted, settings.soundVolume);
        SetSoundVolume(Gameover, settings.soundVolume);
        SetSoundVolume(Clicksound, settings.soundVolume);
        SaveSettings();
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
        mousePos.x >= currentScreenWidth / 2 - 100 &&
        mousePos.x <= currentScreenWidth / 2 - 70 &&
        mousePos.y >= 265 &&
        mousePos.y <= 295)
    {
        PlaySound(Clicksound);
        settings.fullscreen = !settings.fullscreen;
        ToggleFullscreenMode();
        SaveSettings();
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
        mousePos.x >= currentScreenWidth / 2 - 100 &&
        mousePos.x <= currentScreenWidth / 2 - 70 &&
        mousePos.y >= 315 &&
        mousePos.y <= 345)
    {
        PlaySound(Clicksound);
        settings.showFPS = !settings.showFPS;
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
        mousePos.x >= currentScreenWidth / 2 - 100 &&
        mousePos.x <= currentScreenWidth / 2 + 100 &&
        mousePos.y >= 400 &&
        mousePos.y <= 450)
    {
        PlaySound(Clicksound);
        SaveSettings();
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
        mousePos.x >= currentScreenWidth / 2 - 100 &&
        mousePos.x <= currentScreenWidth / 2 + 100 &&
        mousePos.y >= 470 &&
        mousePos.y <= 520)
    {
        PlaySound(Clicksound);
        showSettings = false;
    }
}

// Yard�mc� fonksiyonlar
bool CheckCollisionCircles(Vector2 center1, float radius1, Vector2 center2, float radius2)
{
    float dx = center2.x - center1.x;
    float dy = center2.y - center1.y;
    float distance = sqrtf(dx * dx + dy * dy);
    return distance <= (radius1 + radius2);
}

Vector2 BallDistributor(Vector2 LaunchDir)
{
    Vector2 newDir;
    float angle = GetRandomValue(10, 170) * DEG2RAD;

    // Yeni y�n� hesapla
    newDir.x = cosf(angle);
    newDir.y = -sinf(angle);

    // Vekt�r� normalize et
    float length = sqrtf(newDir.x * newDir.x + newDir.y * newDir.y);
    if (length > 0)
    {
        newDir.x /= length;
        newDir.y /= length;
    }

    return newDir;
}

void RemoveBricksByCoordinate(BrickNode *targetBricks, bool isRow)
{
    if (targetBricks == NULL || brickList.head == NULL)
        return;

    float targetCoord = isRow ? targetBricks->rect.y : targetBricks->rect.x;

    BrickNode *current = brickList.head;
    BrickNode *previous = NULL;

    while (current != NULL)
    {
        BrickNode *next = current->next;
        float currentCoord = isRow ? current->rect.y : current->rect.x;

        if (currentCoord == targetCoord && current->special != BRICK_EXTRA_BALL && current->special != BRICK_DISTRIBUTOR)
        {
            if (previous == NULL)
            {
                brickList.head = next;
            }
            else
            {
                previous->next = next;
            }
            if (current->special == BRICK_NORMAL || current->special == BRICK_COL_BOMB || current->special == BRICK_ROW_BOMB)
            {
                Vector2 brickCenter = {
                    current->rect.x + current->rect.width / 2,
                    current->rect.y + current->rect.height / 2};
                score += 50;
                remainingBricks--;
                CreateBrickBreakEffect(brickCenter);
                free(current);
                brickList.count--;
            }
        }
        else
        {
            previous = current;
        }

        current = next;
    }
}

void RemoveRow(BrickNode *targetBricks)
{
    RemoveBricksByCoordinate(targetBricks, true);
}

void RemoveColumn(BrickNode *targetBricks)
{
    RemoveBricksByCoordinate(targetBricks, false);
}

void DrawSpecialBrick(BrickNode *brick)
{
    // Ortak de�i�kenler
    Vector2 center = {
        brick->rect.x + brick->rect.width / 2,
        brick->rect.y + brick->rect.height / 2};
    float radius = brick->rect.height / 4;

    switch (brick->special)
    {
    case BRICK_EXTRA_BALL:
    case BRICK_DISTRIBUTOR:
    {
        DrawCircle((int)center.x, (int)center.y, radius, RAYWHITE);
        DrawCircle((int)center.x, (int)center.y, radius - 1, backgroundColor);

        const char *text = brick->special == BRICK_EXTRA_BALL ? "+1" : "D";
        int textX = (int)(center.x - MeasureText(text, 12) / 2);
        int textY = (int)(center.y - 6);
        DrawText(text, textX, textY, 12, RED);
        break;
    }

    case BRICK_COL_BOMB:
    case BRICK_ROW_BOMB:
    {
        for (int i = 0; i < 3; i++)
        {
            DrawRectangleRec((Rectangle){
                                 brick->rect.x - i,
                                 brick->rect.y - i,
                                 brick->rect.width + (i * 2),
                                 brick->rect.height + (i * 2)},
                             (Color){brick->color.r, brick->color.g, brick->color.b, 50 - (i * 10)});
        }

        float scale = 0.1f;
        Rectangle sourceRec = {0, 0, 0, 0};
        Rectangle destRec = {0, 0, 0, 0};

        if (brick->special == BRICK_ROW_BOMB)
        {
            sourceRec = (Rectangle){0, 0, ROWtexture.width, ROWtexture.height};
            destRec = (Rectangle){
                brick->rect.x + (brick->rect.width - ROWtexture.width * scale) / 2,
                brick->rect.y + (brick->rect.height - ROWtexture.height * scale) / 2,
                ROWtexture.width * scale,
                ROWtexture.height * scale};
            DrawTexturePro(ROWtexture, sourceRec, destRec, (Vector2){0, 0}, 0.0f, WHITE);
        }
        else // BRICK_COL_BOMB
        {
            sourceRec = (Rectangle){0, 0, COLtexture.width, COLtexture.height};
            destRec = (Rectangle){
                brick->rect.x + (brick->rect.width - COLtexture.width * scale) / 2,
                brick->rect.y + (brick->rect.height - COLtexture.height * scale) / 2,
                COLtexture.width * scale,
                COLtexture.height * scale};
            DrawTexturePro(COLtexture, sourceRec, destRec, (Vector2){0, 0}, 0.0f, WHITE);
        }

        DrawRectangleLinesEx(brick->rect, 2.0f, WHITE);

        char lifeText[10];
        sprintf(lifeText, "%d", brick->lives);
        DrawText(lifeText,
                 (int)(center.x - MeasureText(lifeText, 20) / 2),
                 (int)(center.y - 10),
                 20,
                 WHITE);
        break;
    }
    }
}

void LoadSettings(void)
{
    FILE *file = fopen("settings.dat", "rb");
    if (file)
    {
        fread(&settings, sizeof(GameSettings), 1, file);
        fclose(file);

        SetMusicVolume(Gamemusic, settings.musicVolume / 2);
        SetMusicVolume(MenuMusic, settings.musicVolume / 2);
        SetSoundVolume(Brickhitsound, settings.soundVolume);
        SetSoundVolume(Levelcompleted, settings.soundVolume);
        SetSoundVolume(Gameover, settings.soundVolume);
        SetSoundVolume(Clicksound, settings.soundVolume);
        SetSoundVolume(RowBombSound, settings.soundVolume);
        SetSoundVolume(ColumnBombSound, settings.soundVolume);
        SetSoundVolume(plussball, settings.soundVolume);
    }
    else
    {
        settings.musicVolume = 0.2f;
        settings.soundVolume = 1.0f;
        settings.fullscreen = false;
        settings.showFPS = false;
    }
}

void UpdateGameArea(void)
{
    currentScreenWidth = GetScreenWidth();
    currentScreenHeight = GetScreenHeight();
    gameAreaX = (currentScreenWidth - gameAreaWidth) / 2;
    gameAreaY = (currentScreenHeight - gameAreaHeight) / 2;

    if (gameState != GAME_MENU && gameState != GAME_OVER)
    {
        Vector2 newLauncherPos = GetLauncherPosition();
        for (int i = 0; i < ballCount; i++)
        {
            if (balls[i].active && balls[i].waiting)
            {
                balls[i].position = newLauncherPos;
            }
        }
    }
}

void ToggleFullscreenMode(void)
{
    int display = GetCurrentMonitor();
    int monitorWidth = GetMonitorWidth(display);
    int monitorHeight = GetMonitorHeight(display);

    if (settings.fullscreen)
    {
        SetWindowSize(monitorWidth, monitorHeight);
        UpdateGameArea();
        SetWindowPosition(0, 0);
    }
    else
    {
        SetWindowSize(defaultWindowWidth, defaultWindowHeight);
        UpdateGameArea();
        SetWindowPosition(
            (monitorWidth - defaultWindowWidth) / 2,
            (monitorHeight - defaultWindowHeight) / 2);
    }

    Vector2 newLauncherPos = GetLauncherPosition();
    for (int i = 0; i < ballCount; i++)
    {
        if (balls[i].active && balls[i].waiting)
        {
            balls[i].position = newLauncherPos;
        }
    }

    SaveSettings();
}

void SaveSettings(void)
{
    FILE *file = fopen("settings.dat", "wb");
    if (file)
    {
        fwrite(&settings, sizeof(GameSettings), 1, file);
        fclose(file);
    }
}

void SaveHighScores(void)
{
    FILE *file = fopen("highscores.txt", "w");
    if (file)
    {
        for (int i = 0; i < highScoreCount; i++)
        {
            fprintf(file, "%d\n", highScores[i].score);
        }
        fclose(file);
    }
}

void LoadHighScores(void)
{
    FILE *file = fopen("highscores.txt", "r");
    highScoreCount = 0;

    if (file)
    {
        while (highScoreCount < MAX_HIGH_SCORES &&
               fscanf(file, "%d", &highScores[highScoreCount].score) == 1)
        {
            highScoreCount++;
        }
        fclose(file);
    }
}

void AddHighScore(int newScore)
{
    LoadHighScores();

    if (highScoreCount == 0)
    {
        highScores[0].score = newScore;
        highScoreCount = 1;
        SaveHighScores();
        return;
    }

    for (int i = 0; i < highScoreCount; i++)
    {
        if (highScores[i].score == newScore)
        {
            return;
        }
    }

    if (highScoreCount == MAX_HIGH_SCORES && newScore <= highScores[highScoreCount - 1].score)
    {
        return;
    }

    int insertPos = highScoreCount;
    for (int i = 0; i < highScoreCount; i++)
    {
        if (newScore > highScores[i].score)
        {
            insertPos = i;
            break;
        }
    }

    if (insertPos < MAX_HIGH_SCORES)
    {
        for (int i = MIN(highScoreCount, MAX_HIGH_SCORES - 1); i > insertPos; i--)
        {
            highScores[i] = highScores[i - 1];
        }

        highScores[insertPos].score = newScore;

        if (highScoreCount < MAX_HIGH_SCORES)
        {
            highScoreCount++;
        }

        SaveHighScores();
    }
}

void DrawHighScores(void)
{
    int startX = 20;
    int startY = 100;
    int spacing = 30;

    DrawText("INFINITY MOD", startX, startY - 50, 30, YELLOW);
    DrawText("EN YUKSEK SKORLAR", startX, startY - 20, 20, WHITE);

    LoadHighScores();

    if (highScoreCount == 0)
    {
        DrawText("Henuz yuksek skor yok!", startX, startY + spacing, 20, GRAY);
        return;
    }

    for (int i = 0; i < highScoreCount; i++)
    {
        Color textColor = (i == 0) ? GOLD : (i == 1) ? LIGHTGRAY
                                        : (i == 2)   ? ORANGE
                                                     : WHITE;
        char scoreText[50];
        sprintf(scoreText, "%d. %d", i + 1, highScores[i].score);
        DrawText(scoreText, startX, startY + i * spacing, 20, textColor);
    }
}

void AddBall(void)
{
    if (ballCount < MAX_BALLS)
    {
        balls[ballCount].position = GetLauncherPosition();
        balls[ballCount].speed = (Vector2){0.0f, 0.0f};
        balls[ballCount].launchDir = (Vector2){0.0f, -1.0f};
        balls[ballCount].active = true;
        balls[ballCount].waiting = true;
        balls[ballCount].launchTime = 0.0f;
        balls[ballCount].returning = false;
        balls[ballCount].returnSpeed = BALL_RETURN_BASE_SPEED;
        ballCount++;
    }
}

void ResetBall(int index, Vector2 position)
{
    balls[index].position = position;
    balls[index].waiting = true;
    balls[index].returning = false;
    balls[index].speed = (Vector2){0.0f, 0.0f};
    balls[index].launchDir = (Vector2){0.0f, -1.0f};
    balls[index].launchTime = 0.0f;
}

void InitializeBalls(void)
{
    Vector2 startPos = GetLauncherPosition();
    for (int i = 0; i < MAX_BALLS; i++)
    {
        balls[i].position = startPos;
        balls[i].speed = (Vector2){0.0f, 0.0f};
        balls[i].launchDir = (Vector2){0.0f, -1.0f};
        balls[i].active = i < ballCount;
        balls[i].waiting = balls[i].active;
        balls[i].launchTime = 0.0f;
        balls[i].returning = false;
        balls[i].returnSpeed = BALL_RETURN_BASE_SPEED;
    }
}

void AddBricksRow(int row, int colCount, int lives, BrickSpecial defaultSpecial)
{
    if (gameMode == MODE_INFINITE)
    {
        maxBrickLives = MIN(maxBrickLives + 1, 100);
    }

    for (int col = 0; col < colCount; col++)
    {
        Vector2 brickPos = CalculateBrickPosition(row, col, colCount);

        BrickSpecial special = defaultSpecial;
        int brickLives = lives;

        if (gameMode == MODE_INFINITE)
        {
            int specialChance = GetRandomValue(1, 100);

            if (specialChance <= 3)
            {
                special = BRICK_EXTRA_BALL;
                brickLives = 1;
            }

            else if (specialChance > 4 && specialChance <= 6)
            {
                special = GetRandomValue(0, 1) ? BRICK_ROW_BOMB : BRICK_COL_BOMB;
                brickLives = 12;
            }

            else
            {
                special = BRICK_NORMAL;
                brickLives = GetRandomValue(1, maxBrickLives);
            }
        }

        AddBrick(brickPos.x, brickPos.y, brickLives, special, SHAPE_RECTANGLE);
        remainingBricks++;
    }
}

void CreateBrickBreakEffect(Vector2 position)
{
    for (int i = 0; i < 10; i++)
    {
        float angle = GetRandomValue(0, 360) * DEG2RAD;
        float speed = GetRandomValue(50, 150);
        Vector2 velocity = {
            cosf(angle) * speed,
            sinf(angle) * speed};

        for (int j = 0; j < MAX_PARTICLES; j++)
        {
            if (!particles[j].active)
            {
                particles[j].position = position;
                particles[j].velocity = velocity;
                particles[j].color = GetColorByLives(GetRandomValue(0, 5), 5);
                particles[j].size = GetRandomValue(2, 4);
                particles[j].lifetime = 0.5f;
                particles[j].active = true;
                break;
            }
        }
    }
}

void UpdateParticles(void)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (particles[i].active)
        {
            float deltaTime = GetFrameTime();
            particles[i].position.x += particles[i].velocity.x * deltaTime;
            particles[i].position.y += particles[i].velocity.y * deltaTime;
            particles[i].lifetime -= deltaTime;

            if (particles[i].lifetime <= 0)
            {
                particles[i].active = false;
            }
        }
    }
}

void DrawParticles(void)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (particles[i].active)
        {
            Color particleColor = particles[i].color;
            particleColor.a = (unsigned char)(255 * (particles[i].lifetime / 0.5f));

            float size = particles[i].size;
            DrawRectangleV(
                (Vector2){
                    particles[i].position.x - size / 2,
                    particles[i].position.y - size / 2},
                (Vector2){
                    size, size},
                particleColor);
        }
    }
}