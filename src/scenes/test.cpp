#include <scenes/test.hpp>

#include <pad.hpp>
#include <game.hpp>
#include <render.hpp>
#include <geometry.hpp>
#include <scene.hpp>
#include <registry/registry.hpp>
#include <parser.hpp>
#include <storage.hpp>

TestScene::TestScene() : Scene() {
    velocity.vector = {0, 0, 0};
}

int TestScene::Initialize() {
    if (Scene::Initialize()) return -1;
    onClick = 1;

    // 1. CD-ROM начинает читать в фоне
    Parser::ReadFile("BALL.TIM");

    // 2. Инициализируем спрайт мяча
    objId = Registry::CreateEntity();
    Registry::SetPosition(objId, 100, 100, 2);
    Registry::SetSize(objId, 32, 32);
    Registry::SetColor(objId, 204, 204, 0);
    Registry::SetGeometryType(objId, SPRITE);
    Registry::SetBasicFlag(objId, ACTIVE | VISIBLE | TRANSPARENT);

    // 3. Создаем сущность куба
    testId = Registry::CreateEntity();

    static const Polygon CUBE_DATA[12] = {
        // Передняя грань
        {{ {-50, -50,  50}, { 50, -50,  50}, { 50,  50,  50} }, {0, 15, 15}, {0, 0, 15}},
        {{ {-50, -50,  50}, { 50,  50,  50}, {-50,  50,  50} }, {0, 15, 0}, {0, 15, 15}},
        // Задняя грань
        {{ { 50, -50, -50}, {-50, -50, -50}, {-50,  50, -50} }, {0, 15, 15}, {0, 0, 15}},
        {{ { 50, -50, -50}, {-50,  50, -50}, { 50,  50, -50} }, {0, 15, 0}, {0, 15, 15}},
        // Верхняя грань
        {{ {-50,  50,  50}, { 50,  50,  50}, { 50,  50, -50} }, {0, 15, 15}, {0, 0, 15}},
        {{ {-50,  50,  50}, { 50,  50, -50}, {-50,  50, -50} }, {0, 15, 0}, {0, 15, 15}},
        // Нижняя грань
        {{ {-50, -50, -50}, { 50, -50, -50}, { 50, -50,  50} }, {0, 15, 15}, {0, 0, 15}},
        {{ {-50, -50, -50}, { 50, -50,  50}, {-50, -50,  50} }, {0, 15, 0}, {0, 15, 15}},
        // Правая грань
        {{ { 50, -50,  50}, { 50, -50, -50}, { 50,  50, -50} }, {0, 15, 15}, {0, 0, 15}},
        {{ { 50, -50,  50}, { 50,  50, -50}, { 50,  50,  50} }, {0, 15, 0}, {0, 15, 15}},
        // Левая грань
        {{ {-50, -50, -50}, {-50, -50,  50}, {-50,  50,  50} }, {0, 15, 15}, {0, 0, 15}},
        {{ {-50, -50, -50}, {-50,  50,  50}, {-50,  50, -50} }, {0, 15, 0}, {0, 15, 15}}
    };

    MeshData mesh = Geometry::LoadMesh(CUBE_DATA, 12);
    Registry::SetMeshData(testId, mesh);
    Registry::SetPosition(testId, 0, 0, 7500);
    Registry::SetRotation(testId, 0, 0, 0);
    Registry::SetGeometryType(testId, MESH);
    Registry::SetBasicFlag(testId, ACTIVE | VISIBLE);

    Parser::CheckCard(0);
    uint32_t buf = 0;
    Parser::LoadCard(0, 0, &buf, 4);
    if (buf == 1234) {
        Registry::SetColor(testId, 200, 200, 0);
    } else {
        Registry::SetColor(testId, 200, 0, 200);
    }

    // Ждем CD-ROM и грузим текстуру
    Parser::CheckRead(0);
    uint32_t* ball_data = Parser::LoadFile();
    uint16_t tex_id = Render::LoadTexture(ball_data);
    Registry::SetTextureID(objId, tex_id, 0, 0, 16, 16, 1, 1);
    Registry::SetTextureID(testId, tex_id, 0, 0, 16, 16, 0, 0);

    Parser::Play(2);
    return 0;
}

void TestScene::Update() {
    Rotation rot = Registry::GetRotation(testId);
    rot.x += 16;
    rot.y += 16;
    rot.z += 16;
    Registry::SetRotation(testId, rot);

    Position pos = Registry::GetPosition(objId);

    if (Pad::pad[0] & PAD_START) {
        if (Pad::pad[0] & PAD_UP)    velocity.y -= 16;
        if (Pad::pad[0] & PAD_DOWN)  velocity.y += 16;
        if (Pad::pad[0] & PAD_LEFT)  velocity.x -= 16;
        if (Pad::pad[0] & PAD_RIGHT) velocity.x += 16;
    } else {
        // Двигаем 3D-камеру (или Pos2D, если хочешь двигать 2D-слой)
        if (Pad::pad[0] & PAD_UP)    camera.Pos3D.y -= 16;
        if (Pad::pad[0] & PAD_DOWN)  camera.Pos3D.y += 16;
        if (Pad::pad[0] & PAD_LEFT)  camera.Pos3D.x -= 16;
        if (Pad::pad[0] & PAD_RIGHT) camera.Pos3D.x += 16;
    }

    if (Pad::pad[0] & PAD_R1) Game::SetScene("TEST.SCN", 2, 3);
    if (Pad::pad[0] & PAD_CROSS && onClick) {
        Parser::Pause();
        onClick = 0;
    }
    if (Pad::pad[0] & PAD_CIRCLE && onClick) {
        Parser::Resume();
        onClick = 0;
    }
    if (!(Pad::pad[0] & PAD_CROSS) && !(Pad::pad[0] & PAD_CIRCLE)) onClick = 1;

    if (!Parser::IsPlaying()) Parser::Play(2);

    if (Pad::pad[0] & PAD_TRIANGLE) Game::SetScene("MENU.SCN", 2, 3);

    velocity.x = SIGN(velocity.x) > 0 ? MIN(velocity.x, 32) : MAX(velocity.x, -32);
    velocity.y = SIGN(velocity.y) > 0 ? MIN(velocity.y, 32) : MAX(velocity.y, -32);

    pos.x += velocity.x ? (velocity.x >> 4) + SIGN(velocity.x) : 0;
    pos.y += velocity.y ? (velocity.y >> 4) + SIGN(velocity.y) : 0;
    Registry::SetPosition(objId, pos);

    velocity.x = (ABS(velocity.x) <= 8) ? 0 : velocity.x - 4 * SIGN(velocity.x);
    velocity.y = (ABS(velocity.y) <= 8) ? 0 : velocity.y - 4 * SIGN(velocity.y);
}

void TestScene::Shutdown() {
    Registry::Clear();
    Render::ClearTextures();
    Geometry::ClearMeshes();
}
