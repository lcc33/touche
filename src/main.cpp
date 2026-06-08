#include "raylib.h"
#include "raymath.h"

#include <algorithm>
#include <cmath>
#include <array>
#include <string>
#include <vector>

#ifndef TOUCHE_ASSET_ROOT
#define TOUCHE_ASSET_ROOT "assets/"
#endif

namespace
{
    constexpr int ScreenWidth = 1280;
    constexpr int ScreenHeight = 720;
    constexpr int GridWidth = 18;
    constexpr int GridHeight = 18;
    constexpr float CellSize = 1.2f;
    constexpr float GardenWidth = GridWidth * CellSize;
    constexpr float GardenHeight = GridHeight * CellSize;
    constexpr float HalfGardenWidth = GardenWidth * 0.5f;
    constexpr float HalfGardenHeight = GardenHeight * 0.5f;
    constexpr float MaxStamina = 200.0f;
    constexpr float MouseSensitivity = 0.003f;
    constexpr float StickSensitivity = 2.8f;
    constexpr float PlayerRadius = 0.42f;
    constexpr int GardenCount = 3;
    constexpr int MaxCutEffects = 90;

    struct InputState
    {
        Vector2 move{};
        Vector2 look{};
        bool mowHeld = false;
        bool sprintHeld = false;
        bool restPressed = false;
        bool pausePressed = false;
        bool resetPressed = false;
        bool debugPressed = false;
    };

    enum class GamePhase
    {
        Start,
        Playing,
        Finished
    };

    enum class CellSurface
    {
        Grass,
        Path,
        Prop
    };

    struct GrassCell
    {
        float cut = 0.0f;
        bool mowable = true;
        CellSurface surface = CellSurface::Grass;
    };

    struct Obstacle
    {
        Vector3 center{};
        float radius = 1.0f;
    };

    struct GardenStage
    {
        const char *name = "";
        const char *description = "";
        float requiredPercent = 95.0f;
        float staminaDrainScale = 1.0f;
        Color skyColor{};
        Color groundColor{};
    };

    struct CutEffect
    {
        Vector3 position{};
        Vector3 velocity{};
        float life = 0.0f;
        float maxLife = 0.0f;
        Color color{};
    };

    struct RunStats
    {
        float totalTime = 0.0f;
        int totalRests = 0;
        int gardensCleared = 0;
    };

    struct AudioState
    {
        Music ambience{};
        Sound mower{};
        Sound footstep{};
        bool ambienceLoaded = false;
        bool mowerLoaded = false;
        bool footstepLoaded = false;
        float footstepTimer = 0.0f;
    };

    const std::array<GardenStage, GardenCount> GardenStages{{
        {"Morning Patch", "A gentle square of grass to warm up.", 92.0f, 0.9f, {122, 184, 232, 255}, {80, 129, 61, 255}},
        {"Flower Walk", "Mind the beds and cut around the path.", 94.0f, 1.0f, {135, 194, 237, 255}, {74, 123, 67, 255}},
        {"Old Shed Yard", "A tighter garden with more obstacles.", 96.0f, 1.12f, {244, 184, 118, 255}, {78, 116, 66, 255}},
    }};

    std::string AssetPath(const char *relativePath)
    {
        return std::string(TOUCHE_ASSET_ROOT) + relativePath;
    }

    float ClampAxis(float value)
    {
        constexpr float deadzone = 0.18f;
        return std::fabs(value) < deadzone ? 0.0f : value;
    }

    Vector2 NormalizeMove(Vector2 move)
    {
        const float length = Vector2Length(move);
        if (length <= 1.0f)
        {
            return move;
        }

        return Vector2Scale(move, 1.0f / length);
    }

    InputState ReadInput()
    {
        InputState input{};

        if (IsKeyDown(KEY_W))
            input.move.y += 1.0f;
        if (IsKeyDown(KEY_S))
            input.move.y -= 1.0f;
        if (IsKeyDown(KEY_D))
            input.move.x += 1.0f;
        if (IsKeyDown(KEY_A))
            input.move.x -= 1.0f;

        input.move = NormalizeMove(input.move);
        input.mowHeld = IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsKeyDown(KEY_E);
        input.sprintHeld = IsKeyDown(KEY_LEFT_SHIFT);
        input.restPressed = IsKeyPressed(KEY_R);
        input.pausePressed = IsKeyPressed(KEY_ESCAPE);
        input.resetPressed = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
        input.debugPressed = IsKeyPressed(KEY_F1);

        const Vector2 mouseDelta = GetMouseDelta();
        input.look.x += mouseDelta.x * MouseSensitivity;
        input.look.y += mouseDelta.y * MouseSensitivity;

        if (IsGamepadAvailable(0))
        {
            const Vector2 padMove{
                ClampAxis(GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X)),
                -ClampAxis(GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y))};
            if (Vector2Length(padMove) > Vector2Length(input.move))
            {
                input.move = NormalizeMove(padMove);
            }

            input.look.x += ClampAxis(GetGamepadAxisMovement(0, GAMEPAD_AXIS_RIGHT_X)) * StickSensitivity * GetFrameTime();
            input.look.y += ClampAxis(GetGamepadAxisMovement(0, GAMEPAD_AXIS_RIGHT_Y)) * StickSensitivity * GetFrameTime();
            input.mowHeld = input.mowHeld ||
                            IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_TRIGGER_2) ||
                            IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
            input.sprintHeld = input.sprintHeld || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_TRIGGER_1);
            input.restPressed = input.restPressed || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_UP);
            input.pausePressed = input.pausePressed || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT);
            input.resetPressed = input.resetPressed || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
            input.debugPressed = input.debugPressed || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_LEFT);
        }

        return input;
    }

    Vector3 ClampToGarden(Vector3 position)
    {
        position.x = std::clamp(position.x, -HalfGardenWidth + 0.6f, HalfGardenWidth - 0.6f);
        position.z = std::clamp(position.z, -HalfGardenHeight + 0.6f, HalfGardenHeight - 0.6f);
        return position;
    }

    std::vector<Obstacle> GetStageObstacles(int gardenIndex)
    {
        std::vector<Obstacle> obstacles{
            {{-7.8f, 0.0f, -7.1f}, 0.92f},
            {{7.4f, 0.0f, -6.8f}, 0.78f},
            {{-6.4f, 0.0f, 6.5f}, 0.74f},
            {{6.5f, 0.0f, 5.9f}, 0.66f},
            {{-6.8f, 0.0f, 2.8f}, 1.36f},
            {{6.6f, 0.0f, 2.8f}, 1.36f}};

        if (gardenIndex >= 1)
        {
            obstacles.push_back({{0.0f, 0.0f, -4.4f}, 1.18f});
            obstacles.push_back({{-2.8f, 0.0f, -1.8f}, 0.72f});
            obstacles.push_back({{3.0f, 0.0f, -1.2f}, 0.72f});
        }

        if (gardenIndex >= 2)
        {
            obstacles.push_back({{-3.9f, 0.0f, 5.0f}, 1.0f});
            obstacles.push_back({{3.9f, 0.0f, 5.0f}, 1.0f});
            obstacles.push_back({{0.0f, 0.0f, 2.0f}, 1.28f});
        }

        return obstacles;
    }

    Vector3 ResolveGardenCollision(Vector3 position, int gardenIndex)
    {
        position = ClampToGarden(position);
        const std::vector<Obstacle> obstacles = GetStageObstacles(gardenIndex);

        for (const Obstacle &obstacle : obstacles)
        {
            Vector2 away{position.x - obstacle.center.x, position.z - obstacle.center.z};
            const float distance = Vector2Length(away);
            const float minimumDistance = obstacle.radius + PlayerRadius;

            if (distance > 0.001f && distance < minimumDistance)
            {
                away = Vector2Scale(away, minimumDistance / distance);
                position.x = obstacle.center.x + away.x;
                position.z = obstacle.center.z + away.y;
            }
        }

        return ClampToGarden(position);
    }

    Vector3 DirectionFromYaw(float yaw)
    {
        return {std::sin(yaw), 0.0f, std::cos(yaw)};
    }

    Vector3 RightFromYaw(float yaw)
    {
        return {-std::cos(yaw), 0.0f, std::sin(yaw)};
    }

    void TryLoadTexture(Model &model, const char *relativePath)
    {
        const std::string path = AssetPath(relativePath);
        if (FileExists(path.c_str()))
        {
            model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = LoadTexture(path.c_str());
        }
    }

    void UnloadModelTexture(Model &model)
    {
        const Texture2D texture = model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture;
        if (texture.id != 0)
        {
            UnloadTexture(texture);
        }
    }

    AudioState LoadGameAudio()
    {
        AudioState audio{};

        const std::string ambiencePath = AssetPath("audio/370976__waweee__summer-ambience.wav");
        const std::string mowerPath = AssetPath("audio/440589__ursenfuns__electric-lawn-mower-loop.wav");
        const std::string footstepPath = AssetPath("audio/464609__d001447733__grass_footsteps.wav");

        if (FileExists(ambiencePath.c_str()))
        {
            audio.ambience = LoadMusicStream(ambiencePath.c_str());
            audio.ambienceLoaded = true;
            SetMusicVolume(audio.ambience, 0.25f);
            PlayMusicStream(audio.ambience);
        }

        if (FileExists(mowerPath.c_str()))
        {
            audio.mower = LoadSound(mowerPath.c_str());
            audio.mowerLoaded = true;
            SetSoundVolume(audio.mower, 0.55f);
        }

        if (FileExists(footstepPath.c_str()))
        {
            audio.footstep = LoadSound(footstepPath.c_str());
            audio.footstepLoaded = true;
            SetSoundVolume(audio.footstep, 0.35f);
        }

        return audio;
    }

    void UnloadGameAudio(AudioState &audio)
    {
        if (audio.ambienceLoaded)
            UnloadMusicStream(audio.ambience);
        if (audio.mowerLoaded)
            UnloadSound(audio.mower);
        if (audio.footstepLoaded)
            UnloadSound(audio.footstep);
    }

    int CellIndex(int x, int y)
    {
        return y * GridWidth + x;
    }

    Vector3 CellCenter(int x, int y)
    {
        return {
            -HalfGardenWidth + CellSize * 0.5f + static_cast<float>(x) * CellSize,
            0.0f,
            -HalfGardenHeight + CellSize * 0.5f + static_cast<float>(y) * CellSize};
    }

    bool IsInsideRect(Vector3 point, Vector3 center, float width, float depth)
    {
        return std::fabs(point.x - center.x) <= width * 0.5f &&
               std::fabs(point.z - center.z) <= depth * 0.5f;
    }

    bool IsInsideCircle(Vector3 point, Vector3 center, float radius)
    {
        return Vector2Distance({point.x, point.z}, {center.x, center.z}) <= radius;
    }

    void InitializeGardenGrass(std::vector<GrassCell> &grass, int gardenIndex)
    {
        for (int y = 0; y < GridHeight; ++y)
        {
            for (int x = 0; x < GridWidth; ++x)
            {
                GrassCell &cell = grass[CellIndex(x, y)];
                const Vector3 center = CellCenter(x, y);

                cell = GrassCell{};

                if (IsInsideRect(center, {0.0f, 0.0f, HalfGardenHeight * 0.55f}, 3.0f, 8.0f) ||
                    (gardenIndex >= 1 && IsInsideRect(center, {0.0f, 0.0f, -3.2f}, 9.0f, 1.45f)) ||
                    (gardenIndex >= 2 && IsInsideRect(center, {-4.8f, 0.0f, 0.0f}, 1.45f, 8.0f)))
                {
                    cell.cut = 1.0f;
                    cell.mowable = false;
                    cell.surface = CellSurface::Path;
                }

                if (IsInsideRect(center, {-6.8f, 0.0f, 2.8f}, 2.4f, 1.2f) ||
                    IsInsideRect(center, {6.6f, 0.0f, 2.8f}, 2.4f, 1.2f) ||
                    IsInsideCircle(center, {-7.8f, 0.0f, -7.1f}, 1.0f) ||
                    IsInsideCircle(center, {7.4f, 0.0f, -6.8f}, 0.9f) ||
                    IsInsideCircle(center, {-6.4f, 0.0f, 6.5f}, 0.8f) ||
                    IsInsideCircle(center, {6.5f, 0.0f, 5.9f}, 0.72f) ||
                    (gardenIndex >= 1 && IsInsideCircle(center, {0.0f, 0.0f, -4.4f}, 1.25f)) ||
                    (gardenIndex >= 1 && IsInsideCircle(center, {-2.8f, 0.0f, -1.8f}, 0.8f)) ||
                    (gardenIndex >= 1 && IsInsideCircle(center, {3.0f, 0.0f, -1.2f}, 0.8f)) ||
                    (gardenIndex >= 2 && IsInsideCircle(center, {-3.9f, 0.0f, 5.0f}, 1.08f)) ||
                    (gardenIndex >= 2 && IsInsideCircle(center, {3.9f, 0.0f, 5.0f}, 1.08f)) ||
                    (gardenIndex >= 2 && IsInsideCircle(center, {0.0f, 0.0f, 2.0f}, 1.36f)))
                {
                    cell.cut = 1.0f;
                    cell.mowable = false;
                    cell.surface = CellSurface::Prop;
                }
            }
        }
    }

    int CountMowableCells(const std::vector<GrassCell> &grass)
    {
        int count = 0;
        for (const GrassCell &cell : grass)
        {
            if (cell.mowable)
            {
                ++count;
            }
        }

        return count;
    }

    void AddCutEffect(std::vector<CutEffect> &effects, Vector3 position, int seed)
    {
        if (static_cast<int>(effects.size()) >= MaxCutEffects)
        {
            effects.erase(effects.begin());
        }

        const float side = static_cast<float>((seed % 5) - 2) * 0.18f;
        const float forward = static_cast<float>(((seed / 3) % 5) - 2) * 0.12f;
        effects.push_back({position,
                           {side, 0.85f + static_cast<float>(seed % 4) * 0.08f, forward},
                           0.45f,
                           0.45f,
                           {173, 216, 112, 255}});
    }

    void UpdateCutEffects(std::vector<CutEffect> &effects, float dt)
    {
        for (CutEffect &effect : effects)
        {
            effect.life -= dt;
            effect.position = Vector3Add(effect.position, Vector3Scale(effect.velocity, dt));
            effect.velocity.y -= 2.8f * dt;
        }

        effects.erase(std::remove_if(effects.begin(), effects.end(), [](const CutEffect &effect)
                                     { return effect.life <= 0.0f; }),
                      effects.end());
    }

    void DrawCutEffects(const std::vector<CutEffect> &effects)
    {
        for (const CutEffect &effect : effects)
        {
            const float alpha = std::clamp(effect.life / effect.maxLife, 0.0f, 1.0f);
            Color color = effect.color;
            color.a = static_cast<unsigned char>(180.0f * alpha);
            DrawCube(effect.position, 0.06f, 0.035f, 0.12f, color);
        }
    }

    void CutGrass(std::vector<GrassCell> &grass, std::vector<CutEffect> &effects, Vector3 mowerPosition, float amount)
    {
        for (int y = 0; y < GridHeight; ++y)
        {
            for (int x = 0; x < GridWidth; ++x)
            {
                const Vector3 center = CellCenter(x, y);
                const float distance = Vector2Distance({center.x, center.z}, {mowerPosition.x, mowerPosition.z});
                if (distance < CellSize * 0.7f)
                {
                    GrassCell &cell = grass[CellIndex(x, y)];
                    if (cell.mowable)
                    {
                        const float before = cell.cut;
                        cell.cut = std::clamp(cell.cut + amount, 0.0f, 1.0f);
                        if (before < 0.95f && cell.cut > before + 0.006f)
                        {
                            AddCutEffect(effects, {center.x, 0.24f, center.z}, x * 19 + y * 7);
                        }
                    }
                }
            }
        }
    }

    float MowedPercent(const std::vector<GrassCell> &grass)
    {
        float total = 0.0f;
        int mowableCells = 0;
        for (const GrassCell &cell : grass)
        {
            if (cell.mowable)
            {
                total += cell.cut;
                ++mowableCells;
            }
        }

        return mowableCells == 0 ? 0.0f : (total / static_cast<float>(mowableCells)) * 100.0f;
    }

    void ResetGarden(std::vector<GrassCell> &grass, std::vector<CutEffect> &effects, int gardenIndex, Vector3 &playerPosition, float &playerYaw, float &stamina, bool &resting, float &runTime, int &restsTaken)
    {
        InitializeGardenGrass(grass, gardenIndex);
        effects.clear();
        playerPosition = {0.0f, 0.6f, 0.0f};
        playerYaw = 0.0f;
        stamina = MaxStamina;
        resting = false;
        runTime = 0.0f;
        restsTaken = 0;
    }

    Color MixColor(Color from, Color to, float amount)
    {
        amount = std::clamp(amount, 0.0f, 1.0f);
        return {
            static_cast<unsigned char>(Lerp(static_cast<float>(from.r), static_cast<float>(to.r), amount)),
            static_cast<unsigned char>(Lerp(static_cast<float>(from.g), static_cast<float>(to.g), amount)),
            static_cast<unsigned char>(Lerp(static_cast<float>(from.b), static_cast<float>(to.b), amount)),
            static_cast<unsigned char>(Lerp(static_cast<float>(from.a), static_cast<float>(to.a), amount))};
    }

    void DrawGrassGrid(const std::vector<GrassCell> &grass)
    {
        for (int y = 0; y < GridHeight; ++y)
        {
            for (int x = 0; x < GridWidth; ++x)
            {
                const GrassCell &cell = grass[CellIndex(x, y)];
                const Vector3 center = CellCenter(x, y);
                float height = Lerp(0.05f, 0.22f, 1.0f - cell.cut);
                Color color = MixColor({118, 176, 82, 255}, {47, 119, 52, 255}, 1.0f - cell.cut);

                if (!cell.mowable)
                {
                    height = 0.035f;
                    color = cell.surface == CellSurface::Path ? Color{181, 164, 132, 255} : Color{83, 118, 69, 255};
                }

                DrawCube({center.x, height * 0.5f, center.z}, CellSize * 0.95f, height, CellSize * 0.95f, color);
                if (cell.mowable)
                {
                    DrawCubeWires({center.x, height * 0.5f, center.z}, CellSize * 0.95f, height, CellSize * 0.95f, {33, 76, 41, 35});
                }
            }
        }
    }

    void DrawGardenFence()
    {
        const Color fenceColor{122, 84, 48, 255};
        DrawCube({0.0f, 0.45f, -HalfGardenHeight - 0.15f}, GardenWidth + 0.8f, 0.9f, 0.25f, fenceColor);
        DrawCube({0.0f, 0.45f, HalfGardenHeight + 0.15f}, GardenWidth + 0.8f, 0.9f, 0.25f, fenceColor);
        DrawCube({-HalfGardenWidth - 0.15f, 0.45f, 0.0f}, 0.25f, 0.9f, GardenHeight + 0.8f, fenceColor);
        DrawCube({HalfGardenWidth + 0.15f, 0.45f, 0.0f}, 0.25f, 0.9f, GardenHeight + 0.8f, fenceColor);
    }

    void DrawTree(Vector3 base, float scale)
    {
        DrawCylinder(base, 0.18f * scale, 0.24f * scale, 1.5f * scale, 10, {108, 72, 38, 255});
        DrawSphere(Vector3Add(base, {0.0f, 1.55f * scale, 0.0f}), 0.78f * scale, {48, 126, 54, 255});
        DrawSphere(Vector3Add(base, {-0.42f * scale, 1.32f * scale, 0.08f * scale}), 0.5f * scale, {63, 146, 64, 255});
        DrawSphere(Vector3Add(base, {0.36f * scale, 1.34f * scale, -0.18f * scale}), 0.48f * scale, {58, 135, 59, 255});
    }

    void DrawFlowerBed(Vector3 center, Color flowerColor)
    {
        DrawCube({center.x, 0.08f, center.z}, 2.1f, 0.12f, 0.9f, {96, 61, 38, 255});
        for (int i = 0; i < 6; ++i)
        {
            const float x = center.x - 0.75f + static_cast<float>(i % 3) * 0.75f;
            const float z = center.z - 0.22f + static_cast<float>(i / 3) * 0.44f;
            DrawCylinder({x, 0.25f, z}, 0.025f, 0.025f, 0.32f, 6, {44, 118, 47, 255});
            DrawSphere({x, 0.46f, z}, 0.12f, flowerColor);
        }
    }

    void DrawGardenProps(int gardenIndex)
    {
        DrawTree({-7.8f, 0.0f, -7.1f}, 1.0f);
        DrawTree({7.4f, 0.0f, -6.8f}, 0.82f);

        DrawCylinder({-6.4f, 0.2f, 6.5f}, 0.55f, 0.45f, 0.4f, 12, {93, 103, 83, 255});
        DrawCylinder({6.5f, 0.18f, 5.9f}, 0.45f, 0.36f, 0.36f, 12, {104, 111, 91, 255});

        DrawFlowerBed({-6.8f, 0.0f, 2.8f}, {237, 112, 126, 255});
        DrawFlowerBed({6.6f, 0.0f, 2.8f}, {241, 202, 73, 255});

        DrawCube({0.0f, 0.95f, -HalfGardenHeight - 1.65f}, 4.5f, 1.9f, 2.0f, {145, 91, 56, 255});
        DrawCube({0.0f, 2.1f, -HalfGardenHeight - 1.65f}, 5.0f, 0.55f, 2.4f, {92, 62, 52, 255});
        DrawCube({0.0f, 0.78f, -HalfGardenHeight - 0.62f}, 1.1f, 1.55f, 0.08f, {77, 58, 45, 255});

        if (gardenIndex >= 1)
        {
            DrawFlowerBed({0.0f, 0.0f, -4.4f}, {177, 116, 235, 255});
            DrawCylinder({-2.8f, 0.18f, -1.8f}, 0.45f, 0.34f, 0.36f, 12, {112, 118, 101, 255});
            DrawCylinder({3.0f, 0.18f, -1.2f}, 0.45f, 0.34f, 0.36f, 12, {112, 118, 101, 255});
        }

        if (gardenIndex >= 2)
        {
            DrawTree({-3.9f, 0.0f, 5.0f}, 0.72f);
            DrawTree({3.9f, 0.0f, 5.0f}, 0.72f);
            DrawFlowerBed({0.0f, 0.0f, 2.0f}, {245, 156, 83, 255});
        }
    }

    void DrawUi(const GardenStage &stage, int gardenIndex, float stamina, float mowed, float runTime, int restsTaken, bool paused, bool resting, bool tired, bool dayComplete)
    {
        DrawRectangle(0, 0, GetScreenWidth(), 92, {18, 30, 25, 185});
        DrawText("TOUCHE", 24, 18, 28, RAYWHITE);
        DrawText(TextFormat("Garden %d/%d: %s", gardenIndex + 1, GardenCount, stage.name), 148, 24, 20, {211, 226, 207, 255});

        DrawText("Stamina", 24, 54, 18, {211, 226, 207, 255});
        DrawRectangle(112, 56, 220, 18, {46, 64, 55, 255});
        DrawRectangle(112, 56, static_cast<int>(220.0f * (stamina / MaxStamina)), 18, {131, 218, 112, 255});
        DrawRectangleLines(112, 56, 220, 18, {226, 238, 218, 255});

        DrawText(TextFormat("Mowed: %02.0f%% / %.0f%%", mowed, stage.requiredPercent), 370, 54, 18, {211, 226, 207, 255});
        DrawText(TextFormat("Time: %02d:%02d", static_cast<int>(runTime) / 60, static_cast<int>(runTime) % 60), 510, 54, 18, {211, 226, 207, 255});
        DrawText(TextFormat("Rests: %d", restsTaken), 640, 54, 18, {211, 226, 207, 255});

        if (IsGamepadAvailable(0))
        {
            DrawText("Controller connected", GetScreenWidth() - 238, 58, 18, {211, 226, 207, 255});
        }

        if (dayComplete)
            if (!IsGamepadAvailable)
            {
                DrawText("Garden done - press Enter to continue", GetScreenWidth() / 2 - 222, 110, 22, {220, 248, 196, 255});
            }
            else
            {
                DrawText("Garden done - press  X to continue", GetScreenWidth() / 2 - 222, 110, 22, {220, 248, 196, 255});
            }
        else if (tired)
        {
            DrawText("Tired - press R or Y to rest", GetScreenWidth() / 2 - 160, 110, 22, {250, 235, 160, 255});
        }
        else if (resting)
        {
            DrawText("Resting", GetScreenWidth() / 2 - 42, 110, 22, {190, 225, 255, 255});
        }

        if (paused)
        {
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), {5, 10, 8, 160});
            DrawText("Paused", GetScreenWidth() / 2 - 58, GetScreenHeight() / 2 - 34, 36, RAYWHITE);
            DrawText("Esc / Start to resume", GetScreenWidth() / 2 - 108, GetScreenHeight() / 2 + 10, 20, {219, 231, 216, 255});
        }
    }

    void DrawStartScreen()
    {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), {7, 18, 14, 190});
        DrawText("TOUCHE", GetScreenWidth() / 2 - 94, GetScreenHeight() / 2 - 118, 48, RAYWHITE);
        DrawText("Mow the garden. Rest when you're tired.", GetScreenWidth() / 2 - 213, GetScreenHeight() / 2 - 54, 22, {222, 236, 216, 255});
        DrawText("Clear three gardens in a soft little mowing shift.", GetScreenWidth() / 2 - 240, GetScreenHeight() / 2 + 6, 20, {222, 236, 216, 255});
        DrawText(IsGamepadAvailable? "Press  A to begin" : "Press Enter / Space to begin" , GetScreenWidth() / 2 - 166, GetScreenHeight() / 2 + 52, 22, {220, 248, 196, 255});
        DrawText("F1 toggles debug info", GetScreenWidth() / 2 - 102, GetScreenHeight() / 2 + 94, 18, {184, 205, 180, 255});
    }

    void DrawDaySummary(const GardenStage &stage, int gardenIndex, float runTime, int restsTaken, bool finalGarden)
    {
        const int panelWidth = 520;
        const int panelHeight = 210;
        const int x = GetScreenWidth() / 2 - panelWidth / 2;
        const int y = GetScreenHeight() / 2 - panelHeight / 2;

        DrawRectangle(x, y, panelWidth, panelHeight, {12, 28, 22, 226});
        DrawRectangleLines(x, y, panelWidth, panelHeight, {220, 248, 196, 255});
        DrawText(TextFormat("%s complete", stage.name), x + 42, y + 26, 30, RAYWHITE);
        DrawText(TextFormat("Time: %02d:%02d", static_cast<int>(runTime) / 60, static_cast<int>(runTime) % 60), x + 42, y + 78, 22, {222, 236, 216, 255});
        DrawText(TextFormat("Rests taken: %d", restsTaken), x + 42, y + 108, 22, {222, 236, 216, 255});
        DrawText(finalGarden ? "Enter / Space / A to see shift summary" : TextFormat("Enter / Space / A for garden %d", gardenIndex + 2), x + 42, y + 148, 20, {220, 248, 196, 255});
        DrawText(stage.description, x + 42, y + 176, 18, {184, 205, 180, 255});
    }

    void DrawCampaignSummary(const RunStats &stats)
    {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), {7, 18, 14, 220});
        DrawText("Shift complete", GetScreenWidth() / 2 - 156, GetScreenHeight() / 2 - 128, 42, RAYWHITE);
        DrawText(TextFormat("Gardens cleared: %d/%d", stats.gardensCleared, GardenCount), GetScreenWidth() / 2 - 126, GetScreenHeight() / 2 - 62, 24, {222, 236, 216, 255});
        DrawText(TextFormat("Total time: %02d:%02d", static_cast<int>(stats.totalTime) / 60, static_cast<int>(stats.totalTime) % 60), GetScreenWidth() / 2 - 106, GetScreenHeight() / 2 - 24, 24, {222, 236, 216, 255});
        DrawText(TextFormat("Total rests: %d", stats.totalRests), GetScreenWidth() / 2 - 78, GetScreenHeight() / 2 + 14, 24, {222, 236, 216, 255});
        DrawText("Press Enter / Space / A to restart", GetScreenWidth() / 2 - 170, GetScreenHeight() / 2 + 74, 22, {220, 248, 196, 255});
    }

    void DrawDebugOverlay(Vector3 playerPosition, float playerYaw, float cameraYaw, bool tractorLoaded, int mowableCells, int cutEffects)
    {
        DrawRectangle(16, 110, 350, 186, {9, 18, 16, 205});
        DrawText("Debug", 30, 124, 20, RAYWHITE);
        DrawText(TextFormat("FPS: %d", GetFPS()), 30, 152, 17, {220, 231, 217, 255});
        DrawText(TextFormat("Player: %.2f, %.2f", playerPosition.x, playerPosition.z), 30, 176, 17, {220, 231, 217, 255});
        DrawText(TextFormat("Yaw: %.2f | Camera: %.2f", playerYaw, cameraYaw), 30, 200, 17, {220, 231, 217, 255});
        DrawText(tractorLoaded ? "Mower model: loaded" : "Mower model: fallback cube", 30, 224, 17, {220, 231, 217, 255});
        DrawText(TextFormat("Mowable cells: %d", mowableCells), 30, 248, 17, {220, 231, 217, 255});
        DrawText(TextFormat("Cut effects: %d", cutEffects), 30, 272, 17, {220, 231, 217, 255});
    }
} // namespace

int main()
{
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(ScreenWidth, ScreenHeight, "Touche");
    InitAudioDevice();
    SetTargetFPS(60);
    DisableCursor();

    Camera3D camera{};
    camera.fovy = 55.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    int gardenIndex = 0;
    std::vector<GrassCell> grass(GridWidth * GridHeight);
    std::vector<CutEffect> cutEffects;
    InitializeGardenGrass(grass, gardenIndex);

    Model tractor{};
    bool tractorLoaded = false;
    const std::string tractorPath = AssetPath("models/Tractor.glb");
    if (FileExists(tractorPath.c_str()))
    {
        tractor = LoadModel(tractorPath.c_str());
        tractorLoaded = true;
    }

    Model pathModel = LoadModelFromMesh(GenMeshCube(1.0f, 1.0f, 1.0f));
    TryLoadTexture(pathModel, "textures/PavingStones148_1K-JPG_Color.jpg");

    AudioState audio = LoadGameAudio();

    Vector3 playerPosition{0.0f, 0.6f, 0.0f};
    float playerYaw = 0.0f;
    float cameraYaw = 0.0f;
    float cameraPitch = 0.32f;
    float stamina = MaxStamina;
    float runTime = 0.0f;
    int restsTaken = 0;
    bool resting = false;
    bool paused = false;
    bool showDebug = false;
    GamePhase phase = GamePhase::Start;
    RunStats stats{};

    while (!WindowShouldClose())
    {
        const float dt = GetFrameTime();
        InputState input = ReadInput();
        const GardenStage &stage = GardenStages[gardenIndex];

        if (input.debugPressed)
        {
            showDebug = !showDebug;
        }

        if (phase == GamePhase::Start && input.resetPressed)
        {
            phase = GamePhase::Playing;
        }

        if (phase == GamePhase::Finished && input.resetPressed)
        {
            gardenIndex = 0;
            stats = RunStats{};
            ResetGarden(grass, cutEffects, gardenIndex, playerPosition, playerYaw, stamina, resting, runTime, restsTaken);
            phase = GamePhase::Playing;
        }

        if (input.pausePressed)
        {
            paused = !paused;
        }

        if (audio.ambienceLoaded)
        {
            UpdateMusicStream(audio.ambience);
        }

        float mowed = MowedPercent(grass);
        bool dayComplete = mowed >= stage.requiredPercent;
        if (phase == GamePhase::Playing && dayComplete && input.resetPressed)
        {
            stats.totalTime += runTime;
            stats.totalRests += restsTaken;
            stats.gardensCleared = std::max(stats.gardensCleared, gardenIndex + 1);

            if (gardenIndex + 1 >= GardenCount)
            {
                phase = GamePhase::Finished;
            }
            else
            {
                ++gardenIndex;
                ResetGarden(grass, cutEffects, gardenIndex, playerPosition, playerYaw, stamina, resting, runTime, restsTaken);
                mowed = 0.0f;
                dayComplete = false;
            }
        }

        if (!paused && phase == GamePhase::Playing)
        {
            UpdateCutEffects(cutEffects, dt);
            cameraYaw -= input.look.x;
            cameraPitch = std::clamp(cameraPitch + input.look.y, -0.15f, 1.15f);

            if (!dayComplete)
            {
                runTime += dt;
            }

            const bool tired = stamina <= 0.0f;
            const bool shouldStartResting = (input.restPressed || tired) && !resting && !dayComplete;
            if (shouldStartResting)
            {
                ++restsTaken;
                resting = true;
            }
            else if ((input.restPressed || tired) && !dayComplete)
            {
                resting = true;
            }

            if (resting)
            {
                stamina = std::min(MaxStamina, stamina + 28.0f * dt);
                if (stamina >= MaxStamina && (Vector2Length(input.move) > 0.1f || input.mowHeld || dayComplete))
                {
                    resting = false;
                }
            }
            else
            {
                const Vector3 forward = DirectionFromYaw(cameraYaw);
                const Vector3 right = RightFromYaw(cameraYaw);
                Vector3 moveDirection = Vector3Add(Vector3Scale(forward, input.move.y), Vector3Scale(right, input.move.x));

                const bool moving = Vector3Length(moveDirection) > 0.01f;
                const bool canMow = input.mowHeld && stamina > 0.0f && !dayComplete;
                const bool sprinting = input.sprintHeld && moving && stamina > 0.0f;
                const float speed = sprinting ? 5.0f : 3.0f;

                if (moving)
                {
                    moveDirection = Vector3Normalize(moveDirection);
                    playerPosition = ResolveGardenCollision(Vector3Add(playerPosition, Vector3Scale(moveDirection, speed * dt)), gardenIndex);
                    playerYaw = std::atan2(moveDirection.x, moveDirection.z);

                    audio.footstepTimer -= dt;
                    if (audio.footstepLoaded && audio.footstepTimer <= 0.0f)
                    {
                        PlaySound(audio.footstep);
                        audio.footstepTimer = sprinting ? 0.22f : 0.38f;
                    }
                }

                if (canMow)
                {
                    const Vector3 mowerPosition = Vector3Add(playerPosition, Vector3Scale(DirectionFromYaw(playerYaw), 1.05f));
                    CutGrass(grass, cutEffects, mowerPosition, 0.9f * dt);
                    stamina = std::max(0.0f, stamina - 18.0f * stage.staminaDrainScale * dt);

                    if (audio.mowerLoaded && !IsSoundPlaying(audio.mower))
                    {
                        PlaySound(audio.mower);
                    }
                }
                else if (audio.mowerLoaded && IsSoundPlaying(audio.mower))
                {
                    StopSound(audio.mower);
                }

                if (moving)
                {
                    stamina = std::max(0.0f, stamina - (sprinting ? 10.0f : 2.5f) * stage.staminaDrainScale * dt);
                }
            }
        }

        const Vector3 target = resting ? Vector3Add(playerPosition, {0.0f, 1.2f, 0.0f}) : Vector3Add(playerPosition, {0.0f, 0.8f, 0.0f});
        const float distance = resting ? 3.0f : 7.0f;
        const float height = resting ? 1.0f : 4.3f;
        const Vector3 cameraBack = Vector3Scale(DirectionFromYaw(cameraYaw), -distance);
        const Vector3 desiredCameraPosition = resting
                                                  ? Vector3Add(playerPosition, {0.0f, 1.0f, -1.2f})
                                                  : Vector3Add(Vector3Add(target, cameraBack), {0.0f, height + std::sin(cameraPitch) * 1.5f, 0.0f});
        camera.position = Vector3Lerp(camera.position, desiredCameraPosition, 8.0f * dt);
        camera.target = Vector3Lerp(camera.target, resting ? Vector3Add(playerPosition, {0.0f, 10.0f, 2.0f}) : target, 8.0f * dt);
        camera.up = {0.0f, 1.0f, 0.0f};

        BeginDrawing();
        ClearBackground(stage.skyColor);

        BeginMode3D(camera);
        DrawPlane({0.0f, -0.02f, 0.0f}, {GardenWidth + 4.0f, GardenHeight + 4.0f}, stage.groundColor);
        DrawGrassGrid(grass);
        DrawGardenFence();
        DrawGardenProps(gardenIndex);
        DrawCutEffects(cutEffects);

        DrawCube({0.0f, 0.025f, HalfGardenHeight * 0.55f}, 3.0f, 0.05f, 8.0f, WHITE);
        DrawModelEx(pathModel, {0.0f, 0.03f, HalfGardenHeight * 0.55f}, {0.0f, 1.0f, 0.0f}, 0.0f, {3.0f, 0.05f, 8.0f}, WHITE);

        if (resting)
        {
            DrawCapsule(Vector3Add(playerPosition, {-0.55f, -0.35f, 0.0f}), Vector3Add(playerPosition, {0.55f, -0.35f, 0.0f}), 0.28f, 12, 8, {236, 219, 180, 255});
        }
        else
        {
            DrawCapsule(Vector3Add(playerPosition, {0.0f, -0.45f, 0.0f}), Vector3Add(playerPosition, {0.0f, 0.45f, 0.0f}), 0.28f, 12, 8, {236, 219, 180, 255});
            DrawSphere(Vector3Add(playerPosition, {0.0f, 0.82f, 0.0f}), 0.24f, {246, 211, 172, 255});
        }

        const Vector3 mowerPosition = Vector3Add(playerPosition, Vector3Scale(DirectionFromYaw(playerYaw), 1.05f));
        if (tractorLoaded)
        {
            DrawModelEx(tractor, mowerPosition, {0.0f, 1.0f, 0.0f}, playerYaw * RAD2DEG, {0.35f, 0.35f, 0.35f}, WHITE);
        }
        else
        {
            DrawCube(mowerPosition, 0.8f, 0.35f, 1.0f, {203, 52, 65, 255});
        }

        DrawGrid(24, 1.0f);
        EndMode3D();

        DrawUi(stage, gardenIndex, stamina, mowed, runTime, restsTaken, paused, resting, stamina <= 0.0f, dayComplete);

        if (phase == GamePhase::Start)
        {
            DrawStartScreen();
        }
        else if (phase == GamePhase::Playing && dayComplete)
        {
            DrawDaySummary(stage, gardenIndex, runTime, restsTaken, gardenIndex + 1 >= GardenCount);
        }
        else if (phase == GamePhase::Finished)
        {
            DrawCampaignSummary(stats);
        }

        if (showDebug)
        {
            DrawDebugOverlay(playerPosition, playerYaw, cameraYaw, tractorLoaded, CountMowableCells(grass), static_cast<int>(cutEffects.size()));
        }

        DrawText(IsGamepadAvailable? "controller left analog to move | controller right mouse look | X button to mow | avoid beds/trees/rocks | Triangle rest | Share button debug" :"WASD move | mouse look | E/Left Mouse mow | avoid beds/trees/rocks | R rest | F1 debug" , 24, GetScreenHeight() - 34, 18, {20, 32, 26, 230});
        EndDrawing();
    }

    if (audio.mowerLoaded && IsSoundPlaying(audio.mower))
    {
        StopSound(audio.mower);
    }

    UnloadGameAudio(audio);
    if (tractorLoaded)
    {
        UnloadModel(tractor);
    }
    UnloadModelTexture(pathModel);
    UnloadModel(pathModel);

    CloseAudioDevice();
    CloseWindow();
    return 0;
}
