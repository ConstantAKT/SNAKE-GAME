#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 600
#define CELL_SIZE 20
#define MAX_LENGTH 500
#define MAX_PARTICLES 100
#define MAX_OBSTACLES 15

typedef enum { MENU, PLAYING, GAME_OVER, LEVEL_UP } GameState;

typedef struct {
    Vector2 position;
    Vector2 velocity;
    float alpha;
    float lifetime;
} Particle;

typedef struct {
    Vector2 position;
    float rotation;
    float rotationSpeed;
    int type;
    Color color;
} Obstacle;

typedef struct {
    Vector2 snake[MAX_LENGTH];
    int length;
    Vector2 direction;
    Vector2 food;
    int score;
    int level;
    int bestScore;
    float survivalTime;
    float moveTimer;
    float baseSpeed;
    GameState state;
    Particle particles[MAX_PARTICLES];
    Obstacle obstacles[MAX_OBSTACLES];
    float levelUpTimer;
    int selectedLevel;
    float gridOffset;
} Game;

void InitGame(Game *g, int startLevel);
void UpdateParticles(Game *g);
void DrawParticles(Game *g);
void CreateParticles(Game *g, Vector2 pos, Color color);
void InitObstacles(Game *g);
void UpdateObstacles(Game *g);
void DrawObstacles(Game *g);
void DrawAnimatedBackground(Game *g);
void DrawMenu(Game *g);
void DrawHUD(Game *g);
void DrawLevelUpNotification(Game *g);
float GetSpeedForLevel(int level);

int main(void)
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "SNAKE AKT");
    SetTargetFPS(60);
    
    Game game = {0};
    game.state = MENU;
    game.selectedLevel = 1;
    
    InitObstacles(&game);
    
    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        
        if (game.state == MENU)
        {
            // Navigation menu
            if (IsKeyPressed(KEY_UP) && game.selectedLevel < 5) game.selectedLevel++;
            if (IsKeyPressed(KEY_DOWN) && game.selectedLevel > 1) game.selectedLevel--;
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
            {
                InitGame(&game, game.selectedLevel);
                game.state = PLAYING;
            }
        }
        else if (game.state == PLAYING)
        {
            game.survivalTime += dt;
            
            // Input
            if (IsKeyPressed(KEY_UP) && game.direction.y == 0) 
                game.direction = (Vector2){0, -1};
            if (IsKeyPressed(KEY_DOWN) && game.direction.y == 0) 
                game.direction = (Vector2){0, 1};
            if (IsKeyPressed(KEY_LEFT) && game.direction.x == 0) 
                game.direction = (Vector2){-1, 0};
            if (IsKeyPressed(KEY_RIGHT) && game.direction.x == 0) 
                game.direction = (Vector2){1, 0};
            
            game.moveTimer += dt;
            float speed = GetSpeedForLevel(game.level);
            
            if (game.moveTimer >= speed)
            {
                game.moveTimer = 0.0f;
                
                // Déplacer le serpent
                for (int i = game.length; i > 0; i--)
                    game.snake[i] = game.snake[i - 1];
                
                game.snake[0].x += game.direction.x * CELL_SIZE;
                game.snake[0].y += game.direction.y * CELL_SIZE;
                
                // Téléportation
                if (game.snake[0].x < 0) game.snake[0].x = SCREEN_WIDTH - CELL_SIZE;
                if (game.snake[0].x >= SCREEN_WIDTH) game.snake[0].x = 0;
                if (game.snake[0].y < 0) game.snake[0].y = SCREEN_HEIGHT - CELL_SIZE;
                if (game.snake[0].y >= SCREEN_HEIGHT) game.snake[0].y = 0;
                
                // Collision nourriture
                if (game.snake[0].x == game.food.x && game.snake[0].y == game.food.y)
                {
                    if (game.length < MAX_LENGTH) game.length++;
                    game.score += 10 * game.level;
                    
                    CreateParticles(&game, game.food, RED);
                    
                    game.food.x = GetRandomValue(0, SCREEN_WIDTH/CELL_SIZE-1) * CELL_SIZE;
                    game.food.y = GetRandomValue(0, SCREEN_HEIGHT/CELL_SIZE-1) * CELL_SIZE;
                    
                    // Passage au niveau supérieur
                    int newLevel = 1 + game.score / 100;
                    if (newLevel > game.level && newLevel <= 5)
                    {
                        game.level = newLevel;
                        game.state = LEVEL_UP;
                        game.levelUpTimer = 0.0f;
                        CreateParticles(&game, game.snake[0], GOLD);
                    }
                }
                
                // Collision avec soi-même
                for (int i = 1; i < game.length; i++)
                {
                    if (game.snake[0].x == game.snake[i].x && 
                        game.snake[0].y == game.snake[i].y)
                    {
                        if (game.score > game.bestScore) 
                            game.bestScore = game.score;
                        game.state = GAME_OVER;
                        CreateParticles(&game, game.snake[0], RED);
                    }
                }
            }
        }
        else if (game.state == LEVEL_UP)
        {
            game.levelUpTimer += dt;
            if (game.levelUpTimer >= 2.0f)
                game.state = PLAYING;
        }
        else if (game.state == GAME_OVER)
        {
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
                game.state = MENU;
        }
        
        // Mise à jour animations
        game.gridOffset += dt * 20.0f;
        if (game.gridOffset > CELL_SIZE) game.gridOffset = 0;
        
        UpdateParticles(&game);
        UpdateObstacles(&game);
        
        // Dessin
        BeginDrawing();
        ClearBackground((Color){10, 10, 25, 255});
        
        DrawAnimatedBackground(&game);
        DrawObstacles(&game);
        DrawParticles(&game);
        
        if (game.state == MENU)
        {
            DrawMenu(&game);
        }
        else if (game.state == PLAYING || game.state == LEVEL_UP)
        {
            // Dessiner serpent avec effet néon
            for (int i = 0; i < game.length; i++)
            {
                Color headColor = (Color){0, 255, 150, 255};
                Color bodyColor = (Color){0, 200, 100, 200};
                Color c = (i == 0) ? headColor : bodyColor;
                
                // Effet de lueur
                DrawRectangle(game.snake[i].x - 2, game.snake[i].y - 2, 
                             CELL_SIZE + 4, CELL_SIZE + 4, 
                             (Color){c.r, c.g, c.b, 50});
                DrawRectangle(game.snake[i].x, game.snake[i].y, 
                             CELL_SIZE, CELL_SIZE, c);
            }
            
            // Dessiner nourriture avec effet pulsant
            float pulse = fabs(sinf(GetTime() * 5.0f)) * 0.3f + 0.7f;
            DrawRectangle(game.food.x - 4, game.food.y - 4, 
                         CELL_SIZE + 8, CELL_SIZE + 8, 
                         (Color){255, 0, 100, (int)(100 * pulse)});
            DrawRectangle(game.food.x, game.food.y, CELL_SIZE, CELL_SIZE, 
                         (Color){255, 50, 150, 255});
            
            DrawHUD(&game);
            
            if (game.state == LEVEL_UP)
                DrawLevelUpNotification(&game);
        }
        else if (game.state == GAME_OVER)
        {
            DrawText("GAME OVER", SCREEN_WIDTH/2 - 150, SCREEN_HEIGHT/2 - 100, 60, RED);
            DrawText(TextFormat("Score Final: %d", game.score), 
                    SCREEN_WIDTH/2 - 120, SCREEN_HEIGHT/2, 30, WHITE);
            DrawText("Appuyez sur ENTRÉE", SCREEN_WIDTH/2 - 140, 
                    SCREEN_HEIGHT/2 + 50, 25, GRAY);
        }
        
        EndDrawing();
    }
    
    CloseWindow();
    return 0;
}

void InitGame(Game *g, int startLevel)
{
    g->length = 1;
    g->snake[0] = (Vector2){SCREEN_WIDTH/2, SCREEN_HEIGHT/2};
    g->direction = (Vector2){1, 0};
    g->score = 0;
    g->level = startLevel;
    g->survivalTime = 0.0f;
    g->moveTimer = 0.0f;
    g->food.x = GetRandomValue(0, SCREEN_WIDTH/CELL_SIZE-1) * CELL_SIZE;
    g->food.y = GetRandomValue(0, SCREEN_HEIGHT/CELL_SIZE-1) * CELL_SIZE;
    
    for (int i = 0; i < MAX_PARTICLES; i++)
        g->particles[i].alpha = 0;
}

float GetSpeedForLevel(int level)
{
    float baseSpeed = 0.15f;
    float speedMultiplier = 0.03f;
    return baseSpeed - (level - 1) * speedMultiplier;
}

void CreateParticles(Game *g, Vector2 pos, Color color)
{
    for (int i = 0; i < 20; i++)
    {
        for (int j = 0; j < MAX_PARTICLES; j++)
        {
            if (g->particles[j].alpha <= 0)
            {
                float angle = (float)GetRandomValue(0, 360) * DEG2RAD;
                float speed = (float)GetRandomValue(50, 150);
                g->particles[j].position = pos;
                g->particles[j].velocity = (Vector2){
                    cosf(angle) * speed, sinf(angle) * speed
                };
                g->particles[j].alpha = 1.0f;
                g->particles[j].lifetime = (float)GetRandomValue(10, 20) / 10.0f;
                break;
            }
        }
    }
}

void UpdateParticles(Game *g)
{
    float dt = GetFrameTime();
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (g->particles[i].alpha > 0)
        {
            g->particles[i].position.x += g->particles[i].velocity.x * dt;
            g->particles[i].position.y += g->particles[i].velocity.y * dt;
            g->particles[i].alpha -= dt / g->particles[i].lifetime;
            if (g->particles[i].alpha < 0) g->particles[i].alpha = 0;
        }
    }
}

void DrawParticles(Game *g)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (g->particles[i].alpha > 0)
        {
            DrawCircle(g->particles[i].position.x, g->particles[i].position.y, 
                      3, (Color){100, 255, 200, (int)(g->particles[i].alpha * 255)});
        }
    }
}

void InitObstacles(Game *g)
{
    for (int i = 0; i < MAX_OBSTACLES; i++)
    {
        g->obstacles[i].position = (Vector2){
            GetRandomValue(0, SCREEN_WIDTH), 
            GetRandomValue(0, SCREEN_HEIGHT)
        };
        g->obstacles[i].rotation = (float)GetRandomValue(0, 360);
        g->obstacles[i].rotationSpeed = (float)GetRandomValue(-20, 20) / 10.0f;
        g->obstacles[i].type = GetRandomValue(0, 2);
        
        Color colors[] = {
            (Color){50, 150, 255, 30},
            (Color){255, 50, 150, 30},
            (Color){150, 255, 50, 30}
        };
        g->obstacles[i].color = colors[i % 3];
    }
}

void UpdateObstacles(Game *g)
{
    for (int i = 0; i < MAX_OBSTACLES; i++)
    {
        g->obstacles[i].rotation += g->obstacles[i].rotationSpeed;
    }
}

void DrawObstacles(Game *g)
{
    for (int i = 0; i < MAX_OBSTACLES; i++)
    {
        Vector2 pos = g->obstacles[i].position;
        float rot = g->obstacles[i].rotation;
        
        if (g->obstacles[i].type == 0)
        {
            // Cristal
            Vector2 points[6];
            for (int j = 0; j < 6; j++)
            {
                float angle = (rot + j * 60) * DEG2RAD;
                points[j] = (Vector2){
                    pos.x + cosf(angle) * 30,
                    pos.y + sinf(angle) * 30
                };
            }
            for (int j = 0; j < 6; j++)
                DrawLineEx(points[j], points[(j+1)%6], 2, g->obstacles[i].color);
        }
        else if (g->obstacles[i].type == 1)
        {
            // Carré holographique
            DrawRectanglePro(
                (Rectangle){pos.x, pos.y, 40, 40},
                (Vector2){20, 20}, rot, g->obstacles[i].color
            );
        }
        else
        {
            // Cercle runique
            DrawCircleLines(pos.x, pos.y, 25, g->obstacles[i].color);
            DrawCircleLines(pos.x, pos.y, 20, g->obstacles[i].color);
        }
    }
}

void DrawAnimatedBackground(Game *g)
{
    // Grille lumineuse
    for (int x = 0; x < SCREEN_WIDTH; x += CELL_SIZE)
    {
        DrawLine(x - (int)g->gridOffset, 0, x - (int)g->gridOffset, 
                SCREEN_HEIGHT, (Color){30, 30, 60, 100});
    }
    for (int y = 0; y < SCREEN_HEIGHT; y += CELL_SIZE)
    {
        DrawLine(0, y - (int)g->gridOffset, SCREEN_WIDTH, y - (int)g->gridOffset, 
                (Color){30, 30, 60, 100});
    }
}

void DrawMenu(Game *g)
{
    DrawText("SNAKE AKT", SCREEN_WIDTH/2 - 180, 80, 60, 
            (Color){0, 255, 200, 255});
    
    // Sélecteur de niveau
    DrawText("Sélectionnez le niveau:", SCREEN_WIDTH/2 - 140, 200, 25, WHITE);
    
    for (int i = 1; i <= 5; i++)
    {
        Color c = (i == g->selectedLevel) ? 
                 (Color){0, 255, 150, 255} : (Color){100, 100, 150, 200};
        int yPos = 250 + (i - 1) * 50;
        
        if (i == g->selectedLevel)
        {
            DrawRectangle(SCREEN_WIDTH/2 - 120, yPos - 5, 240, 40, 
                         (Color){0, 255, 150, 50});
        }
        
        const char *speeds[] = {"Lent", "Moyen", "Rapide", "Très rapide", "Extrême"};
        DrawText(TextFormat("Niveau %d - %s", i, speeds[i-1]), 
                SCREEN_WIDTH/2 - 100, yPos, 25, c);
    }
    
    // Bouton jouer
    float pulse = fabs(sinf(GetTime() * 3.0f)) * 0.3f + 0.7f;
    DrawRectangle(SCREEN_WIDTH/2 - 100, 500, 200, 60, 
                 (Color){0, 255, 150, (int)(100 * pulse)});
    DrawText("JOUER", SCREEN_WIDTH/2 - 50, 515, 30, 
            (Color){0, 255, 150, 255});
    
    if (g->bestScore > 0)
    {
        DrawText(TextFormat("Meilleur Score: %d", g->bestScore), 
                SCREEN_WIDTH/2 - 120, 460, 20, GOLD);
    }
}

void DrawHUD(Game *g)
{
    // Panneau statistiques
    DrawRectangle(10, 10, 250, 120, (Color){0, 0, 0, 150});
    DrawRectangleLines(10, 10, 250, 120, (Color){0, 255, 150, 200});
    
    DrawText(TextFormat("Score: %d", g->score), 20, 20, 20, 
            (Color){0, 255, 200, 255});
    DrawText(TextFormat("Niveau: %d", g->level), 20, 45, 20, 
            (Color){255, 200, 0, 255});
    DrawText(TextFormat("Temps: %.1fs", g->survivalTime), 20, 70, 20, WHITE);
    DrawText(TextFormat("Meilleur: %d", g->bestScore), 20, 95, 20, GOLD);
}

void DrawLevelUpNotification(Game *g)
{
    float alpha = 1.0f - (g->levelUpTimer / 2.0f);
    if (alpha > 0)
    {
        float scale = 1.0f + sinf(g->levelUpTimer * 5.0f) * 0.1f;
        int fontSize = (int)(50 * scale);
        
        DrawText("NIVEAU SUPÉRIEUR !", 
                SCREEN_WIDTH/2 - 180, SCREEN_HEIGHT/2 - 30, fontSize, 
                (Color){255, 215, 0, (int)(alpha * 255)});
    }
}