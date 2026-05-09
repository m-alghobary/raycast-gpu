#include <math.h>
#include <raylib.h>
#include <rlgl.h>
#include <raymath.h>

#define W_WIDTH 1200
#define W_HEIGHT 720

typedef struct {
    Vector3 position;
    Vector3 forward;
    Vector3 right;
    Vector3 up;
    float fovy;
} MainCamera;

MainCamera camera = {
    .position = (Vector3){0.0f, 3.5f, 15.0f},
    .fovy = 60.0f,
    .forward = (Vector3){0.0f, 0.0f, -1.0f},
    .right = (Vector3){1.0f, 0.0f, 0.0f},
    .up = (Vector3){0.0f, 1.0f, 0.0f},
};

bool mouseActive = false;
float yaw = 0, pitch = 0;
bool update_camera(float dt, MainCamera* camera) {
    float speed = 1.5f * dt;
    float rotationSpeed = 0.002f;
    bool cameraMoved = false;

    Vector3 forward = camera->forward;
    Vector3 right = camera->right;

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        if (!mouseActive) DisableCursor();
        mouseActive = true;
    } else {
        if (mouseActive) EnableCursor();
        mouseActive = false;
    }
    
    if (IsKeyDown(KEY_W)) {
        camera->position = Vector3Add(camera->position, Vector3Scale(forward, speed));
        cameraMoved = true;
    }

    if (IsKeyDown(KEY_S)) {
        camera->position = Vector3Add(camera->position, Vector3Scale(forward, -speed));
        cameraMoved = true;
    }

    if (IsKeyDown(KEY_D)) {
        camera->position = Vector3Add(camera->position, Vector3Scale(right, speed));
        cameraMoved = true;
    }

    if (IsKeyDown(KEY_A)) {
        camera->position = Vector3Add(camera->position, Vector3Scale(right, -speed));
        cameraMoved = true;
    }

    if (IsKeyDown(KEY_E)) {
        camera->position = Vector3Add(camera->position, Vector3Scale(camera->up, speed));
        cameraMoved = true;
    }

    if (IsKeyDown(KEY_Q)) {
        camera->position = Vector3Add(camera->position, Vector3Scale(camera->up, -speed));
        cameraMoved = true;
    }

    if (mouseActive) {
        Vector2 mouseDelta = GetMouseDelta();
        if (mouseDelta.x != 0 || mouseDelta.y != 0) {
            pitch += mouseDelta.y * rotationSpeed;
            yaw -= mouseDelta.x * rotationSpeed;

            // clamp pitch to avoid flipping
            if (pitch >  1.5f) pitch =  1.5f; // ~85 degrees
            if (pitch < -1.5f) pitch = -1.5f;
            
            Vector3 newForward = {
                cosf(pitch) * sinf(yaw),
                sinf(pitch),
                -cosf(pitch) * cosf(yaw)
            };

            camera->forward = Vector3Normalize(newForward);
            camera->right = Vector3Normalize(Vector3CrossProduct(camera->forward, (Vector3){0.0f, 1.0f, 0.0f}));
            camera->up = Vector3CrossProduct(camera->right, camera->forward);

            cameraMoved = true;
        }
    }

    return cameraMoved;
}

int main() {
    InitWindow(W_WIDTH, W_HEIGHT, "Raycast GPU");
    SetTargetFPS(120);

    int frameIndex = 0;
    RenderTexture2D frameA = LoadRenderTexture(W_WIDTH, W_HEIGHT);
    RenderTexture2D frameB = LoadRenderTexture(W_WIDTH, W_HEIGHT);
    
    SetTextureFilter(frameA.texture, TEXTURE_FILTER_POINT);
    SetTextureFilter(frameB.texture, TEXTURE_FILTER_POINT);

    Shader shader = LoadShader(0, "shaders/fragment.glsl");

    int resLoc = GetShaderLocation(shader, "resolution");
    Vector2 res = {W_WIDTH, W_HEIGHT};
    SetShaderValue(shader, resLoc, &res, SHADER_UNIFORM_VEC2);

    int camPosLoc = GetShaderLocation(shader, "cameraPos");
    SetShaderValue(shader, camPosLoc, &camera.position, SHADER_UNIFORM_VEC3);

    int camForwardLoc = GetShaderLocation(shader, "cameraForward");
    SetShaderValue(shader, camForwardLoc, &camera.forward, SHADER_UNIFORM_VEC3);

    int camRightLoc = GetShaderLocation(shader, "cameraRight");
    SetShaderValue(shader, camRightLoc, &camera.right, SHADER_UNIFORM_VEC3);

    int camUpLoc = GetShaderLocation(shader, "cameraUp");
    SetShaderValue(shader, camUpLoc, &camera.up, SHADER_UNIFORM_VEC3);

    int focalLoc = GetShaderLocation(shader, "focalLength");
    float focalLength = 1.0 / tanf(camera.fovy * DEG2RAD * 0.5);
    SetShaderValue(shader, focalLoc, &focalLength, SHADER_UNIFORM_FLOAT);

    int frameIndexLoc = GetShaderLocation(shader, "frameIndex");
    SetShaderValue(shader, frameIndexLoc, &frameIndex, SHADER_UNIFORM_INT);

    int prevFrameLoc = GetShaderLocation(shader, "prevFrame");

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if(update_camera(dt, &camera)) {
            frameIndex = 0;
            SetShaderValue(shader, camPosLoc, &camera.position, SHADER_UNIFORM_VEC3);
            SetShaderValue(shader, camForwardLoc, &camera.forward, SHADER_UNIFORM_VEC3);
            SetShaderValue(shader, camRightLoc, &camera.right, SHADER_UNIFORM_VEC3);
            SetShaderValue(shader, camUpLoc, &camera.up, SHADER_UNIFORM_VEC3);
        }

        RenderTexture2D *src = (frameIndex % 2 == 0) ? &frameA : &frameB;
        RenderTexture2D *dst = (frameIndex % 2 == 0) ? &frameB : &frameA;

        // pass the source texture as the prev frame.
        SetShaderValue(shader, frameIndexLoc, &frameIndex, SHADER_UNIFORM_INT);
        SetShaderValueTexture(shader, prevFrameLoc, src->texture);
        rlActiveTextureSlot(1);
        rlEnableTexture(src->texture.id);
        // Use the shader to draw into the render texture.
        BeginTextureMode(*dst);

        BeginShaderMode(shader);
        DrawRectangle(0, 0, W_WIDTH, W_HEIGHT, WHITE);
        EndShaderMode();

        EndTextureMode();

        // draw the dst render texture to the screen.
        BeginDrawing();
        ClearBackground(RAYWHITE);

        DrawTextureRec(dst->texture, (Rectangle){0, 0, W_WIDTH, -W_HEIGHT}, (Vector2){0, 0}, WHITE);

        DrawFPS(10, 10);
        EndDrawing();

        frameIndex++;
    }

    CloseWindow();
    return 0;
}
