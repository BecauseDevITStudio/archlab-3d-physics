#include "raylib.h"
#include "rlgl.h"
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <numeric>

enum class PartShape { Block, Beam, Pillar, Slab };

struct MaterialSpec {
    const char* name;
    Color color;
    float density;   // масса на 1 м^3
    float maxLoad;   // какую нагрузку выдерживает до разрушения
};

static const MaterialSpec MATERIALS[] = {
    {"Concrete", {148, 163, 184, 255}, 2.4f, 160.0f},
    {"Steel",    {71,  85,  105, 255}, 7.8f, 340.0f},
    {"Brick",    {220, 76,  68,  255}, 1.9f, 95.0f},
    {"Timber",   {180, 122, 68,  255}, 0.7f, 65.0f},
    {"Glass",    {96,  195, 224, 195}, 2.5f, 22.0f},
    {"Blue",     {59,  130, 246, 255}, 1.5f, 120.0f}
};
static const int MATERIAL_COUNT = (int)(sizeof(MATERIALS) / sizeof(MATERIALS[0]));

struct Part {
    int id = 0;
    std::string name;
    PartShape shape = PartShape::Block;
    Vector3 pos{0.0f, 1.0f, 0.0f};
    Vector3 size{2.0f, 2.0f, 2.0f};
    float rotY = 0.0f;
    float velY = 0.0f;
    int matIndex = 0;
    bool anchored = true;
    float mass = 1.0f;
    float load = 0.0f;
    float stress = 0.0f;
    bool broken = false;
};

enum class Tool { Move, Scale, Rotate };

const char* ShapeName(PartShape s) {
    switch (s) {
        case PartShape::Block:  return "Block";
        case PartShape::Beam:   return "Beam";
        case PartShape::Pillar: return "Pillar";
        case PartShape::Slab:   return "Slab";
    }
    return "Block";
}

Vector3 PresetSizeForShape(PartShape s) {
    switch (s) {
        case PartShape::Block:  return {2.0f, 2.0f, 2.0f};
        case PartShape::Beam:   return {6.0f, 0.5f, 0.6f};
        case PartShape::Pillar: return {1.0f, 4.0f, 1.0f};
        case PartShape::Slab:   return {6.0f, 0.5f, 6.0f};
    }
    return {2.0f, 2.0f, 2.0f};
}

void UpdateMass(Part& p) {
    float volume = p.size.x * p.size.y * p.size.z;
    p.mass = std::max(0.5f, volume * MATERIALS[p.matIndex].density);
}

bool UiButton(Rectangle r, const char* label, bool active = false, bool danger = false, bool success = false) {
    Vector2 m = GetMousePosition();
    bool hover = CheckCollisionPointRec(m, r);

    Color bg = danger  ? (hover ? Color{185, 52, 52, 255} : Color{140, 40, 40, 255})
             : success ? (hover ? Color{34, 165, 94, 255} : Color{25, 132, 74, 255})
             : active  ? Color{46, 114, 232, 255}
             : hover   ? Color{62, 68, 82, 255}
                       : Color{43, 47, 57, 255};
    Color border = active  ? Color{110, 164, 255, 255}
                 : success ? Color{86, 222, 146, 255}
                           : Color{74, 80, 96, 255};

    DrawRectangleRounded(r, 0.22f, 6, bg);
    DrawRectangleRoundedLinesEx(r, 0.22f, 6, 1.0f, border);
    int fontSize = 14;
    int tw = MeasureText(label, fontSize);
    DrawText(label, (int)(r.x + (r.width - tw) * 0.5f), (int)(r.y + (r.height - fontSize) * 0.5f), fontSize, RAYWHITE);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void DrawStepperRow(float x, float y, float w, const char* axis, float& value, float step, float minVal, bool clampMin) {
    DrawText(axis, (int)x, (int)(y + 6), 14, Color{180, 188, 204, 255});
    if (UiButton({x + 26, y, 28, 25}, "-")) {
        value -= step;
        if (clampMin && value < minVal) value = minVal;
    }
    const char* valText = TextFormat("%.2f", value);
    int tw = MeasureText(valText, 14);
    DrawRectangleRounded({x + 60, y, w - 120, 25}, 0.2f, 4, Color{24, 27, 34, 255});
    DrawText(valText, (int)(x + 60 + (w - 120 - tw) * 0.5f), (int)(y + 6), 14, RAYWHITE);
    if (UiButton({x + w - 54, y, 28, 25}, "+")) {
        value += step;
    }
}

Color StressWireColor(const Part& p, bool selected, bool showStress) {
    if (selected) return Color{250, 204, 21, 255};
    if (p.broken) return Color{255, 50, 50, 255};
    if (showStress) {
        if (p.stress >= 0.85f) return Color{239, 68, 68, 255};
        if (p.stress >= 0.50f) return Color{245, 158, 11, 255};
        return Color{34, 197, 94, 255};
    }
    return Color{20, 24, 32, 255};
}

void DrawRotatedPart(const Part& p, bool selected, bool showStress) {
    Color fill = MATERIALS[p.matIndex].color;
    if (p.broken) {
        fill = Color{120, 38, 38, 220};
    } else if (showStress && p.stress >= 0.85f) {
        fill = Color{220, 72, 62, 235};
    } else if (showStress && p.stress >= 0.50f) {
        fill = Color{232, 162, 48, 235};
    }

    rlPushMatrix();
        rlTranslatef(p.pos.x, p.pos.y, p.pos.z);
        rlRotatef(p.rotY, 0.0f, 1.0f, 0.0f);
        DrawCube({0.0f, 0.0f, 0.0f}, p.size.x, p.size.y, p.size.z, fill);
        DrawCubeWires({0.0f, 0.0f, 0.0f}, p.size.x, p.size.y, p.size.z,
                      StressWireColor(p, selected, showStress));
    rlPopMatrix();
}

bool OverlapXZ(const Part& a, const Part& b) {
    float dx = std::fabs(a.pos.x - b.pos.x);
    float dz = std::fabs(a.pos.z - b.pos.z);
    return dx < (a.size.x + b.size.x) * 0.5f - 0.02f &&
           dz < (a.size.z + b.size.z) * 0.5f - 0.02f;
}

void StepStructuralPhysics(std::vector<Part>& parts, float dt, bool quake, float timeSec) {
    for (Part& p : parts) {
        UpdateMass(p);
        p.load = p.mass;
    }

    // Сортируем индексы сверху вниз, чтобы верхние этажи передавали вес нижним опорам
    std::vector<int> order(parts.size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        return parts[a].pos.y > parts[b].pos.y;
    });

    for (int idx : order) {
        Part& upper = parts[idx];
        float upperBottom = upper.pos.y - upper.size.y * 0.5f;
        std::vector<int> supports;

        for (int j = 0; j < (int)parts.size(); ++j) {
            if (j == idx || parts[j].broken) continue;
            const Part& lower = parts[j];
            if (!OverlapXZ(upper, lower)) continue;
            float lowerTop = lower.pos.y + lower.size.y * 0.5f;
            if (std::fabs(upperBottom - lowerTop) <= 0.35f) {
                supports.push_back(j);
            }
        }

        if (!supports.empty()) {
            float share = upper.load / (float)supports.size();
            for (int s : supports) {
                parts[s].load += share;
            }
        }
    }

    // Проверяем предел прочности каждого элемента
    float quakeMultiplier = quake ? (1.35f + 0.35f * std::fabs(std::sin(timeSec * 14.0f))) : 1.0f;
    for (Part& p : parts) {
        float limit = MATERIALS[p.matIndex].maxLoad;
        p.stress = (p.load * quakeMultiplier) / limit;
        if (p.stress >= 1.0f && !p.broken) {
            p.broken = true;
            p.anchored = false;
            p.pos.x += 0.15f;
        }
    }

    // Гравитация и падение на пол или на целые нижние блоки
    const float gravity = 18.0f;
    for (size_t i = 0; i < parts.size(); ++i) {
        Part& p = parts[i];
        if (p.anchored) {
            p.velY = 0.0f;
            continue;
        }

        p.velY -= gravity * dt;
        float nextY = p.pos.y + p.velY * dt;
        float minCenterY = p.size.y * 0.5f;

        for (size_t j = 0; j < parts.size(); ++j) {
            if (i == j || parts[j].broken) continue;
            const Part& other = parts[j];
            if (!OverlapXZ(p, other)) continue;
            float otherTop = other.pos.y + other.size.y * 0.5f;
            float prevBottom = p.pos.y - p.size.y * 0.5f;
            if (prevBottom >= otherTop - 0.25f) {
                minCenterY = std::max(minCenterY, otherTop + p.size.y * 0.5f);
            }
        }

        if (nextY <= minCenterY) {
            p.pos.y = minCenterY;
            p.velY = 0.0f;
        } else {
            p.pos.y = nextY;
        }
    }
}

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_MAXIMIZED | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "ArchLab 3D - Physics & Structural Test");
    MaximizeWindow();
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    float camYaw = 0.72f;
    float camPitch = 0.42f;
    float camDist = 16.0f;
    Vector3 camTarget{0.0f, 2.2f, 0.0f};

    Camera3D cam{};
    cam.up = {0.0f, 1.0f, 0.0f};
    cam.fovy = 50.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    std::vector<Part> parts;
    std::vector<Part> savedSnapshot;
    int nextId = 1;
    auto addPart = [&](PartShape shape, Vector3 pos, int matIdx, bool anchored) {
        Part p;
        p.id = nextId++;
        p.shape = shape;
        p.name = std::string(ShapeName(shape)) + "_" + std::to_string(p.id);
        p.pos = pos;
        p.size = PresetSizeForShape(shape);
        p.matIndex = matIdx % MATERIAL_COUNT;
        p.anchored = anchored;
        UpdateMass(p);
        parts.push_back(p);
    };

    // Стартовый стенд: две опоры (левая стеклянная, правая бетонная), балка и тяжёлый блок сверху
    addPart(PartShape::Pillar, {-2.5f, 2.0f, 0.0f}, 4, true); // Glass
    addPart(PartShape::Pillar, { 2.5f, 2.0f, 0.0f}, 0, true); // Concrete
    addPart(PartShape::Beam,   { 0.0f, 4.25f, 0.0f}, 1, false); // Steel
    addPart(PartShape::Block,  { 0.0f, 6.5f, 0.0f}, 1, false); // Тяжёлый стальной груз в воздухе

    int selected = 3;
    Tool tool = Tool::Move;
    const float snapSteps[] = {0.25f, 0.5f, 1.0f};
    int snapIdx = 1;
    bool simRunning = false;
    bool quakeActive = false;
    bool showStress = true;
    bool shouldClose = false;
    float simTime = 0.0f;

    Vector2 lmbDownPos{0.0f, 0.0f};
    bool lmbStartedInViewport = false;
    bool lmbDragged = false;

    while (!WindowShouldClose() && !shouldClose) {
        float dt = std::min(GetFrameTime(), 0.05f);
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();
        const float topH = 56.0f;
        const float leftW = 220.0f;
        const float rightW = 276.0f;
        const float bottomH = 32.0f;
        Rectangle viewport{leftW, topH, (float)sw - leftW - rightW, (float)sh - topH - bottomH};

Vector2 mouse = GetMousePosition();
bool inViewport = CheckCollisionPointRec(mouse, viewport);
float gridStep = snapSteps[snapIdx];
// Зажатие ЛКМ вращает камеру, короткий клик ЛКМ выбирает предмет
if (inViewport && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
lmbDownPos = mouse;
lmbStartedInViewport = true;
lmbDragged = false;
}
if (lmbStartedInViewport && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
Vector2 d = GetMouseDelta();
float distFromStart = std::hypot(mouse.x - lmbDownPos.x, mouse.y - lmbDownPos.y);
if (distFromStart > 4.0f) lmbDragged = true;
if (lmbDragged) {
camYaw -= d.x * 0.0065f;
camPitch = std::clamp(camPitch + d.y * 0.0065f, 0.08f, 1.42f);
}
}
if (lmbStartedInViewport && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
if (!lmbDragged && !parts.empty()) {
Ray ray = GetScreenToWorldRay(mouse, cam);
float bestDist = 1e9f;
int hitIndex = -1;
for (int i = 0; i < (int)parts.size(); ++i) {
const Part& p = parts[i];
BoundingBox box{
{p.pos.x - p.size.x * 0.5f, p.pos.y - p.size.y * 0.5f, p.pos.z - p.size.z * 0.5f},
{p.pos.x + p.size.x * 0.5f, p.pos.y + p.size.y * 0.5f, p.pos.z + p.size.z * 0.5f}
};
RayCollision col = GetRayCollisionBox(ray, box);
if (col.hit && col.distance < bestDist) {
bestDist = col.distance;
hitIndex = i;
}
}
if (hitIndex != -1) selected = hitIndex;
}
lmbStartedInViewport = false;
}
Vector3 activeTarget = camTarget;
if (!parts.empty()) {
activeTarget = parts[selected].pos;
}
Vector3 forward{
-std::cos(camPitch) * std::sin(camYaw),
-std::sin(camPitch),
-std::cos(camPitch) * std::cos(camYaw)
};
float fLen = std::sqrt(forward.x * forward.x + forward.y * forward.y + forward.z * forward.z);
if (fLen > 0.0001f) {
forward.x /= fLen;
forward.y /= fLen;
forward.z /= fLen;
}
// Колёсико мыши: приближает/отдаляет выбранный предмет вдоль луча камеры
// (с зажатым Shift — приближает/отдаляет саму камеру)
float wheel = GetMouseWheelMove();
if (inViewport && wheel != 0.0f) {
if (!simRunning && !parts.empty() && !IsKeyDown(KEY_LEFT_SHIFT)) {
Part& p = parts[selected];
float push = -wheel * gridStep;
p.pos.x += forward.x * push;
p.pos.y = std::max(p.size.y * 0.5f, p.pos.y + forward.y * push);
p.pos.z += forward.z * push;
} else {
camDist = std::clamp(camDist - wheel * 1.2f, 3.5f, 52.0f);
}
}
float shakeX = (simRunning && quakeActive) ? std::sin(simTime * 36.0f) * 0.14f : 0.0f;
cam.target = {activeTarget.x + shakeX, activeTarget.y, activeTarget.z};
cam.position = {
cam.target.x + camDist * std::cos(camPitch) * std::sin(camYaw),
cam.target.y + camDist * std::sin(camPitch),
cam.target.z + camDist * std::cos(camPitch) * std::cos(camYaw)
};
if (simRunning) {
simTime += dt;
StepStructuralPhysics(parts, dt, quakeActive, simTime);
} else if (!parts.empty()) {
Part& p = parts[selected];
UpdateMass(p);
if (IsKeyPressed(KEY_TAB)) {
selected = (selected + 1) % (int)parts.size();
}
float moveSpeed = 6.0f * dt;
float scaleSpeed = 3.0f * dt;
float rotSpeed = 90.0f * dt;
if (tool == Tool::Move) {
if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) p.pos.x += moveSpeed;
if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) p.pos.x -= moveSpeed;
if (IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W)) p.pos.z -= moveSpeed;
if (IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S)) p.pos.z += moveSpeed;
if (IsKeyDown(KEY_E)) p.pos.y += moveSpeed;
if (IsKeyDown(KEY_Q)) p.pos.y = std::max(p.size.y * 0.5f, p.pos.y - moveSpeed);
} else if (tool == Tool::Scale) {
if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) p.size.x += scaleSpeed;
if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) p.size.x = std::max(0.25f, p.size.x - scaleSpeed);
if (IsKeyDown(KEY_E)) p.size.y += scaleSpeed;
if (IsKeyDown(KEY_Q)) p.size.y = std::max(0.25f, p.size.y - scaleSpeed);
if (IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W)) p.size.z += scaleSpeed;
if (IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S)) p.size.z = std::max(0.25f, p.size.z - scaleSpeed);
} else if (tool == Tool::Rotate) {
if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D) || IsKeyDown(KEY_E)) p.rotY += rotSpeed;
if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A) || IsKeyDown(KEY_Q)) p.rotY -= rotSpeed;
}
}
BeginDrawing();
ClearBackground(Color{22, 26, 35, 255});
BeginMode3D(cam);
DrawPlane({shakeX, -0.02f, 0.0f}, {32.0f, 32.0f}, Color{31, 37, 49, 255});
DrawGrid(32, 1.0f);
for (int i = 0; i < (int)parts.size(); ++i) {
DrawRotatedPart(parts[i], i == selected, simRunning && showStress);
}
EndMode3D();
// Верхняя панель: Start / Stop сразу слева
DrawRectangle(0, 0, sw, (int)topH, Color{30, 33, 41, 255});
DrawLine(0, (int)topH, sw, (int)topH, Color{56, 62, 76, 255});
DrawText("ARCHLAB 3D", 14, 19, 16, Color{115, 169, 255, 255});
float bx = 128.0f;
if (!simRunning) {
if (UiButton({bx, 11, 74, 34}, "Start", false, false, true)) {
savedSnapshot = parts;
for (Part& p : parts) {
p.velY = 0.0f;
p.broken = false;
p.stress = 0.0f;
}
simTime = 0.0f;
simRunning = true;
}
} else {
if (UiButton({bx, 11, 74, 34}, "Stop", false, true)) {
parts = savedSnapshot;
simRunning = false;
quakeActive = false;
}
}
bx += 80.0f;
if (UiButton({bx, 11, 64, 34}, "Quake", quakeActive)) {
quakeActive = !quakeActive;
}
bx += 70.0f;
if (UiButton({bx, 11, 64, 34}, "+Block") && !simRunning) {
addPart(PartShape::Block, {0.0f, 5.0f, 0.0f}, 0, false);
selected = (int)parts.size() - 1;
}
bx += 70.0f;
if (UiButton({bx, 11, 60, 34}, "+Beam") && !simRunning) {
addPart(PartShape::Beam, {0.0f, 6.0f, 0.0f}, 1, false);
selected = (int)parts.size() - 1;
}
bx += 66.0f;
if (UiButton({bx, 11, 62, 34}, "+Pillar") && !simRunning) {
addPart(PartShape::Pillar, {0.0f, 2.0f, 0.0f}, 0, true);
selected = (int)parts.size() - 1;
}
bx += 68.0f;
if (UiButton({bx, 11, 56, 34}, "+Slab") && !simRunning) {
addPart(PartShape::Slab, {0.0f, 5.5f, 0.0f}, 0, false);
selected = (int)parts.size() - 1;
}
bx += 62.0f;
if (UiButton({bx, 11, 54, 34}, "Move", tool == Tool::Move)) tool = Tool::Move;
bx += 60.0f;
if (UiButton({bx, 11, 54, 34}, "Scale", tool == Tool::Scale)) tool = Tool::Scale;
bx += 60.0f;
if (UiButton({bx, 11, 58, 34}, "Rotate", tool == Tool::Rotate)) tool = Tool::Rotate;
bx += 64.0f;
if (UiButton({bx, 11, 74, 34}, TextFormat("Snap %.2f", gridStep))) {
snapIdx = (snapIdx + 1) % 3;
}
bx += 80.0f;
if (UiButton({bx, 11, 48, 34}, "Copy") && !simRunning && !parts.empty()) {
Part copy = parts[selected];
copy.id = nextId++;
copy.name = std::string(ShapeName(copy.shape)) + "_" + std::to_string(copy.id);
copy.pos.x += 2.0f;
parts.push_back(copy);
selected = (int)parts.size() - 1;
}
bx += 54.0f;
if (UiButton({bx, 11, 44, 34}, "Del", false, true) && !simRunning && !parts.empty()) {
parts.erase(parts.begin() + selected);
selected = parts.empty() ? 0 : std::min(selected, (int)parts.size() - 1);
}
if (UiButton({(float)sw - 68, 11, 54, 34}, "Exit", false, true)) {
shouldClose = true;
}
// Левая панель STRUCTURE TREE
DrawRectangle(0, (int)topH, (int)leftW, sh - (int)topH - (int)bottomH, Color{27, 30, 38, 255});
DrawLine((int)leftW, (int)topH, (int)leftW, sh - (int)bottomH, Color{56, 62, 76, 255});
DrawText("STRUCTURE TREE", 14, (int)topH + 14, 13, Color{150, 158, 174, 255});
for (int i = 0; i < (int)parts.size(); ++i) {
Rectangle row{10, topH + 38 + i * 32.0f, leftW - 20, 28};
if (row.y + row.height > sh - bottomH - 8) break;
if (UiButton(row, parts[i].name.c_str(), i == selected, parts[i].broken)) {
selected = i;
}
}
// Правая панель INSPECTOR
float rx = (float)sw - rightW;
DrawRectangle((int)rx, (int)topH, (int)rightW, sh - (int)topH - (int)bottomH, Color{27, 30, 38, 255});
DrawLine((int)rx, (int)topH, (int)rx, sh - (int)bottomH, Color{56, 62, 76, 255});
DrawText("INSPECTOR", (int)rx + 16, (int)topH + 14, 13, Color{150, 158, 174, 255});
if (!parts.empty()) {
Part& p = parts[selected];
float px = rx + 16;
float pw = rightW - 12;
float y = topH + 36;
DrawText(p.name.c_str(), (int)px, (int)y, 17, RAYWHITE);
y += 26;
if (UiButton({px, y, rightW - 32, 26}, TextFormat("Shape: %s", ShapeName(p.shape))) && !simRunning) {
p.shape = (PartShape)(((int)p.shape + 1) % 4);
p.size = PresetSizeForShape(p.shape);
p.name = std::string(ShapeName(p.shape)) + "_" + std::to_string(p.id);
UpdateMass(p);
}
y += 32;
DrawText("Position (m)", (int)px, (int)y, 13, Color{150, 158, 174, 255});
y += 17;
DrawStepperRow(px, y, pw, "X", p.pos.x, gridStep, 0.0f, false); y += 29;
DrawStepperRow(px, y, pw, "Y", p.pos.y, gridStep, 0.25f, true); y += 29;
DrawStepperRow(px, y, pw, "Z", p.pos.z, gridStep, 0.0f, false); y += 34;
DrawText("Dimensions (m)", (int)px, (int)y, 13, Color{150, 158, 174, 255});
y += 17;
DrawStepperRow(px, y, pw, "X", p.size.x, gridStep, 0.25f, true); y += 29;
DrawStepperRow(px, y, pw, "Y", p.size.y, gridStep, 0.25f, true); y += 29;
DrawStepperRow(px, y, pw, "Z", p.size.z, gridStep, 0.25f, true); y += 34;
DrawText("Angle (deg)", (int)px, (int)y, 13, Color{150, 158, 174, 255});
y += 17;
DrawStepperRow(px, y, pw, "Y", p.rotY, 15.0f, 0.0f, false); y += 34;
if (UiButton({px, y, rightW - 32, 28}, TextFormat("Material: %s", MATERIALS[p.matIndex].name))) {
p.matIndex = (p.matIndex + 1) % MATERIAL_COUNT;
UpdateMass(p);
}
y += 34;
if (UiButton({px, y, rightW - 32, 28}, p.anchored ? "Anchored: ON (Fixed)" : "Anchored: OFF (Gravity)", p.anchored)) {
p.anchored = !p.anchored;
}
y += 36;
DrawText(TextFormat("Mass: %.1f t | Max: %.0f t", p.mass, MATERIALS[p.matIndex].maxLoad),
(int)px, (int)y, 13, Color{182, 190, 206, 255});
y += 18;
DrawText(TextFormat("Load: %.1f t (%.0f%%)%s",
p.load, p.stress * 100.0f, p.broken ? " BROKEN" : ""),
(int)px, (int)y, 13,
p.broken ? Color{255, 84, 84, 255} : Color{134, 239, 172, 255});
}
// Нижняя строка статуса
DrawRectangle(0, sh - (int)bottomH, sw, (int)bottomH, Color{24, 27, 34, 255});
DrawLine(0, sh - (int)bottomH, sw, sh - (int)bottomH, Color{56, 62, 76, 255});
DrawText(simRunning
? "TEST RUNNING — Green: OK | Orange: High Load | Red: Broken | Click Stop to restore"
: "LMB Drag: Orbit Camera | LMB Click: Select | Wheel: Move Part Closer/Farther (Shift+Wheel: Zoom)",
14, sh - 22, 14, simRunning ? Color{86, 222, 146, 255} : Color{172, 180, 196, 255});
EndDrawing();
}
CloseWindow();
return 0;
}