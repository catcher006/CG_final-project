#define _CRT_SECURE_NO_WARNINGS
#include "globals.h"

namespace Game {
    void mouse(int button, int state, int x, int y) {
        if (isCameraMode) return;
        if (matchOver) return; // 매치 종료 시 발사 금지
        if (isIntroAnimation) return; // 인트로 애니메이션 중 발사 금지

        // UI가 표시 중이거나 UI 큐에 항목이 있으면 다트 발사 금지
        if (uiTimer > 0.0f || uiTexture != 0 || !uiQueue.empty()) {
            return;
        }

        if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
            if (!isFired && !isResetting) {
                // 각 플레이어 세트 당 던질 수 있는 최대 횟수(5회) 체크
                if ((currentPlayer == 1 && player1Throws >= 5) ||
                    (currentPlayer == 2 && player2Throws >= 5)) {
                    snprintf(scoreMessage, sizeof(scoreMessage), "Player %d has no throws left this set.", currentPlayer);
                    return;
                }

                isFired = true;
                dartTime = 0.0f;
                dartLaunchPos = dartWorldPos;
                float pitch = glm::radians(currentDartAim.x);
                float yaw = glm::radians(currentDartAim.y);
                glm::vec3 dir;
                dir.x = sin(yaw) * cos(pitch);
                dir.y = sin(pitch);
                dir.z = -cos(yaw) * cos(pitch);
                float power = 25.0f;
                dartInitialVel = glm::normalize(dir) * power;

                activeThrowPlayer = currentPlayer; // 현재 플레이어 저장
                snprintf(scoreMessage, sizeof(scoreMessage), "Player %d Flying...", activeThrowPlayer);
            }
        }
    }
}