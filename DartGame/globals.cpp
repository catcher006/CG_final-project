#include "globals.h"
#include "texture_util.h" 

unsigned int shaderProgram = 0;
int windowWidth = 800;
int windowHeight = 600;

glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 15.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
float cameraYaw = -90.0f;
float cameraPitch = 0.0f;
bool isCameraMode = false;

// 카메라 인트로 애니메이션
bool isIntroAnimation = true;
float introAnimationTime = 0.0f;
const float INTRO_DURATION = 5.0f; // 5초 동안 한 바퀴 회전

bool isFired = false;
float dartTime = 0.0f;
glm::vec3 dartStartPos = glm::vec3(0.0f, -1.0f, 12.0f);
glm::vec3 dartWorldPos = dartStartPos;
glm::vec3 dartLaunchPos = dartStartPos;
glm::vec3 dartInitialVel = glm::vec3(0.0f);
glm::vec3 currentDartAim = glm::vec3(0.0f);

bool isResetting = false;
float resetTimer = 0.0f;

float lightSwingAngle = 0.0f;
glm::vec3 swingingLightPos = glm::vec3(0.0f, 4.0f, 5.0f);

Shader* g_Shader = nullptr;
Plane* g_Plane = nullptr;
ObjMesh* g_DartShape = nullptr;
Dartboard* g_Board = nullptr;
Cube* g_LightObj = nullptr;
Cube* g_Machine = nullptr; // optional

// 텍스처 ID 초기화
GLuint texFloor = 0, texFloorNormal = 0;
GLuint texWall = 0, texWallNormal = 0;
GLuint texDart = 0;
GLuint texDartBlue = 0;
GLuint texBoard = 0; // 다트판 컬러
GLuint texBoardNormal = 0; // 다트판 노말
GLuint texDefaultNormal = 0;
GLuint texMachine = 0;
// UI 리소스
GLuint tex_player1_turn = 0;
GLuint tex_player2_turn = 0;
GLuint tex_player1_set_win = 0;
GLuint tex_player2_set_win = 0;
GLuint tex_player1_game_win = 0;
GLuint tex_player2_game_win = 0;

// 현재 UI (런타임)
GLuint uiTexture = 0;
float uiTimer = 0.0f;

// UI 큐
std::queue<UIQueueItem> uiQueue;

float lastFrameTime = 0.0f;
float deltaTime = 0.0f;
float boardRotAngle = 0.0f;
float machineRotAngle = 0.0f;

int currentPlayer = 1;
int activeThrowPlayer = 0;
int player1SetPoints = 0;
int player2SetPoints = 0;
int player1Throws = 0;
int player2Throws = 0;
int player1SetsWon = 0;
int player2SetsWon = 0;
int currentSetNumber = 1;
bool matchOver = false;

int gameScore = 0;
char scoreMessage[100] = "Ready";

// Stuck darts 저장소
std::vector<StuckDart> g_StuckDarts;

void clearStuckDarts() {
    g_StuckDarts.clear();
}

// 기존 init 함수 (텍스처/오브젝트 초기화)
void initGlobalObjects() {
    glEnable(GL_DEPTH_TEST);

    g_Shader = new Shader("vertex.glsl", "fragment.glsl");
    shaderProgram = g_Shader->ID;

    // 객체 생성
    g_Plane = new Plane(10.0f);

    // [경로 확인] resource 폴더 안의 파일명으로 설정 (한글->영어 변경 필수)
    g_DartShape = new ObjMesh("resource/dart.obj");

    g_Board = new Dartboard();
    g_LightObj = new Cube();
    g_Machine = new Cube();

    // 텍스처 로드
    texFloor = loadTexture("resource/uvMap.png");
    texFloorNormal = loadTexture("resource/normalMap.png");

    texWall = loadTexture("resource/wallUV.png");
    texWallNormal = loadTexture("resource/wallNormal.png");

    texDart = loadTexture("resource/dart.png"); // 1P 다트 텍스처
    texDartBlue = loadTexture("resource/dart_blue.png");
    if (texDartBlue == 0) texDartBlue = createColorTexture(0, 120, 255); // 폴백 파랑

    texBoard = createDartboardTexture(1024);
    texBoardNormal = createDartboardNormalTexture(512);

    texMachine = createColorTexture(30, 30, 30);

    texDefaultNormal = createFlatNormalTexture();
    // UI 리소스 로드 (파일명/경로는 프로젝트 리소스에 맞게 변경)
    tex_player1_turn      = loadTexture("resource/player1_turn.png");
    if (tex_player1_turn == 0) {
        std::cout << "Warning: player1_turn.png failed to load. Using placeholder.\n";
        tex_player1_turn = createColorTexture(200, 50, 50);
    }
    tex_player2_turn      = loadTexture("resource/player2_turn.png");
    if (tex_player2_turn == 0) {
        std::cout << "Warning: player2_turn.png failed to load. Using placeholder.\n";
        tex_player2_turn = createColorTexture(50, 50, 200);
    }
    tex_player1_set_win   = loadTexture("resource/player1_set_win.png");
    if (tex_player1_set_win == 0) {
        std::cout << "Warning: player1_set_win.png failed to load. Using placeholder.\n";
        tex_player1_set_win = createColorTexture(220, 180, 50);
    }
    tex_player2_set_win   = loadTexture("resource/player2_set_win.png");
    if (tex_player2_set_win == 0) {
        std::cout << "Warning: player2_set_win.png failed to load. Using placeholder.\n";
        tex_player2_set_win = createColorTexture(50, 220, 180);
    }
    tex_player1_game_win  = loadTexture("resource/player1_game_win.png");
    if (tex_player1_game_win == 0) {
        std::cout << "Warning: player1_game_win.png failed to load. Using placeholder.\n";
        tex_player1_game_win = createColorTexture(180, 220, 80);
    }
    tex_player2_game_win  = loadTexture("resource/player2_game_win.png");
    if (tex_player2_game_win == 0) {
        std::cout << "Warning: player2_game_win.png failed to load. Using placeholder.\n";
        tex_player2_game_win = createColorTexture(80, 180, 220);
    }
}

// UI 큐에 추가
void queueUI(GLuint texture, float duration) {
    UIQueueItem item;
    item.texture = texture;
    item.duration = duration;
    uiQueue.push(item);
}

// UI 큐 업데이트 (매 프레임 호출)
void updateUIQueue(float dt) {
    // 현재 UI가 표시 중이면 타이머 감소
    if (uiTimer > 0.0f) {
        uiTimer -= dt;
        if (uiTimer <= 0.0f) {
            uiTimer = 0.0f;
            uiTexture = 0;
            
            // 다음 UI가 있으면 표시
            if (!uiQueue.empty()) {
                UIQueueItem next = uiQueue.front();
                uiQueue.pop();
                uiTexture = next.texture;
                uiTimer = next.duration;
            }
        }
    }
    // 현재 UI가 없고 큐에 항목이 있으면 다음 UI 표시
    else if (uiTexture == 0 && !uiQueue.empty()) {
        UIQueueItem next = uiQueue.front();
        uiQueue.pop();
        uiTexture = next.texture;
        uiTimer = next.duration;
    }
}

// UI 표시 트리거 구현
void showPlayerTurn(int player) {
    GLuint tex = (player == 1) ? tex_player1_turn : tex_player2_turn;
    queueUI(tex, 2.0f);
}

void showPlayerSetWin(int player) {
    GLuint tex = (player == 1) ? tex_player1_set_win : tex_player2_set_win;
    queueUI(tex, 2.0f);
}

void showPlayerGameWin(int player) {
    GLuint tex = (player == 1) ? tex_player1_game_win : tex_player2_game_win;
    queueUI(tex, 2.0f);
}

void showUIImage(const char* path, float duration) {
    if (!path || duration <= 0.0f) return;
    // 새 텍스처 로드
    GLuint t = loadTexture(path);
    if (t == 0) return; // 로드 실패 시 무시

    // 기존 uiTexture가 동적으로 로드된 텍스처(= 새로 로드한 것과 다른 값)라면 삭제하여 메모리 누수 방지
    // 단, 기존 uiTexture가 globals의 영구 리소스(tex_player1_turn 등)인 경우 삭제하면 안 됨.
    // 여기서는 간단히: 만약 기존 uiTexture이 위 목록 중 하나면 삭제하지 않음.
    bool isPersistent =
        (uiTexture != 0) && 
        (uiTexture == tex_player1_turn || uiTexture == tex_player2_turn ||
            uiTexture == tex_player1_set_win || uiTexture == tex_player2_set_win ||
            uiTexture == tex_player1_game_win || uiTexture == tex_player2_game_win);

    if (uiTexture != 0 && !isPersistent) {
        glDeleteTextures(1, &uiTexture);
    }

    queueUI(t, duration);
}