#ifndef GLOBALS_H
#define GLOBALS_H

#include "common.h"
#include "shader_util.h"
#include "objects.h"
#include <queue>

extern unsigned int shaderProgram;
extern int windowWidth;
extern int windowHeight;

// 카메라
extern glm::vec3 cameraPos;
extern glm::vec3 cameraFront;
extern glm::vec3 cameraUp;
extern float cameraYaw;
extern float cameraPitch;
extern bool isCameraMode;

// 카메라 인트로 애니메이션
extern bool isIntroAnimation;
extern float introAnimationTime;
extern const float INTRO_DURATION;

// 다트 발사
extern bool isFired;
extern float dartTime;
extern glm::vec3 dartStartPos;
extern glm::vec3 dartWorldPos;
extern glm::vec3 dartLaunchPos;
extern glm::vec3 dartInitialVel;
extern glm::vec3 currentDartAim;

extern bool isResetting;
extern float resetTimer;

// 조명
extern float lightSwingAngle;
extern glm::vec3 swingingLightPos;

// 객체 포인터
extern Shader* g_Shader;
extern Plane* g_Plane;
extern ObjMesh* g_DartShape;
extern Dartboard* g_Board;
extern Cube* g_LightObj;
extern Cube* g_Machine; // optional housing

// 텍스처 ID
extern GLuint texFloor, texFloorNormal;
extern GLuint texWall, texWallNormal;
extern GLuint texDart;      // 1P 다트
extern GLuint texDartBlue;  // 2P 다트 (파란색)
extern GLuint texBoard;         // 다트판 컬러 텍스처
extern GLuint texBoardNormal;   // 다트판 표면 노말 텍스처 (있다면)
extern GLuint texDefaultNormal; // 기본 노말 맵
extern GLuint texMachine;       // optional

// UI 리소스 (이미지 PNG)
extern GLuint tex_player1_turn;
extern GLuint tex_player2_turn;
extern GLuint tex_player1_set_win;
extern GLuint tex_player2_set_win;
extern GLuint tex_player1_game_win;
extern GLuint tex_player2_game_win;

// 현재 표시중인 UI 텍스처와 타이머 (런 타임)
extern GLuint uiTexture;
extern float uiTimer;

// UI 큐 시스템
struct UIQueueItem {
    GLuint texture;
    float duration;
};
extern std::queue<UIQueueItem> uiQueue;

// 시간/회전
extern float lastFrameTime;
extern float deltaTime;
extern float boardRotAngle;
extern float machineRotAngle;

// 멀티플레이어 상태
extern int currentPlayer;         // 1 또는 2 (현재 차례)
extern int activeThrowPlayer;     // 날아가는 다트의 주인 플레이어 (0 = 없음)
extern int player1SetPoints;      // 현재 세트 내 누적 점수 (1P)
extern int player2SetPoints;      // 현재 세트 내 누적 점수 (2P)
extern int player1Throws;         // 현재 세트에서 1P가 던진 횟수 (<=5)
extern int player2Throws;         // 현재 세트에서 2P가 던진 횟수 (<=5)
extern int player1SetsWon;        // 세트 승수
extern int player2SetsWon;        // 세트 승수
extern int currentSetNumber;      // 1..5
extern bool matchOver;            // 매치가 끝났는가

extern int gameScore; // 단순 점도 표시
extern char scoreMessage[100];

// ========== Stuck darts (다트 판에 꽂혀있는 다트) ==========
// 구조: 충돌 당시의 worldPos/worldDir 저장 + 보드 붙은 경우 로컬(localPos/localDir)
// scored == true 인 경우(점수 획득)는 보드 로컬 좌표를 저장하여 보드와 함께 회전
// scored == false 인 경우(보드 외부/벽/바닥)는 월드 위치로 고정 렌더
struct StuckDart {
    bool attachedToBoard;    // true: 보드에 붙음(점수 시도), false: 벽/땅
    glm::vec3 worldPos;      // 충돌 당시 월드 좌표 (고정용 저장)
    glm::vec3 worldDir;      // 충돌 당시 월드 방향 (orientation)
    glm::vec3 localPos;      // 보드 로컬 좌표 (scored == true 일 때만 유효)
    glm::vec3 localDir;      // 보드 로컬 방향 (scored == true 일 때만 유효)
    bool scored;             // true: 점수 획득(보드 내부), 보드와 함께 회전시킬 그림
    int player;              // 1 또는 2 (다트 색상/텍스처 선택)
};

extern std::vector<StuckDart> g_StuckDarts;
void clearStuckDarts();

void initGlobalObjects();

// UI 표시 트리거 (게임 로직에서 호출)
void showPlayerTurn(int player);   // player = 1 or 2
void showPlayerSetWin(int player); // player = 1 or 2
void showPlayerGameWin(int player);// player = 1 or 2
void showUIImage(const char* path, float duration);

// UI 큐 처리 함수
void queueUI(GLuint texture, float duration);
void updateUIQueue(float deltaTime);

#endif